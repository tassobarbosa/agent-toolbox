# GoogleMock patterns

Target: GoogleTest ≥ 1.11 (`MOCK_METHOD` macro, `gtest_discover_tests`), C++20.

## Declaring a mock

```cpp
#pragma once

#include "IStorage.h"

#include <gmock/gmock.h>

namespace inventory {

class MockStorage : public IStorage {
public:
    MOCK_METHOD(bool, Write, (const Item& item), (override));
    MOCK_METHOD(std::optional<Item>, Read, (ItemId id), (const, override));
    MOCK_METHOD(void, Flush, (), (noexcept, override));
};

} // namespace inventory
```

Rules:

- Mock **every** virtual method, even unused ones, so the class is not abstract and future
  tests can rely on the header.
- Qualifiers go in the fourth argument in this order: `const`, `noexcept`, `override`,
  `ref(&)`, `Calltype(...)`.
- Types containing commas (`std::map<K, V>`, `std::pair<A, B>`) must be wrapped in extra
  parentheses: `MOCK_METHOD((std::pair<int, int>), GetRange, (), (const, override));`
- An interface without a virtual destructor is a production-code issue: report it and
  leave `src/` unchanged.

## Injecting into the SUT

Constructor takes `IStorage&` or `std::shared_ptr<IStorage>` or `std::unique_ptr<IStorage>`:

```cpp
class InventoryTest : public ::testing::Test {
protected:
    ::testing::NiceMock<MockStorage> mockStorage_;
    Inventory sut_{mockStorage_, kCapacity};          // by reference
};
```

```cpp
    std::shared_ptr<::testing::NiceMock<MockStorage>> mockStorage_ =
        std::make_shared<::testing::NiceMock<MockStorage>>();
    Inventory sut_{mockStorage_, kCapacity};          // shared_ptr
```

```cpp
    // unique_ptr: keep a raw observer before handing ownership over.
    std::unique_ptr<::testing::NiceMock<MockStorage>> owned =
        std::make_unique<::testing::NiceMock<MockStorage>>();
    ::testing::NiceMock<MockStorage>* mockStorage_ = owned.get();
    Inventory sut_{std::move(owned), kCapacity};
```

Declare members in dependency order (mocks before `sut_`): members are constructed in
declaration order and destroyed in reverse, so the SUT dies before the mock.

## NiceMock vs StrictMock

| Use | When |
|---|---|
| `NiceMock<T>` | Default. Uninteresting calls are silently allowed; the test only talks about what it verifies. |
| `StrictMock<T>` | The behaviour under test *is* "nothing else happens" (e.g. "on validation failure, storage is never touched"). Alternatively use `EXPECT_CALL(mock, Write).Times(0)` on a `NiceMock` — preferred because it names the specific forbidden call. |
| `T` (naggy) | Never. Warnings are noise. |

## ON_CALL vs EXPECT_CALL

- `ON_CALL(mock, Read).WillByDefault(Return(std::nullopt));` — plumbing: the SUT needs an
  answer, the test does not care whether the call happens. Put common ones in `SetUp`.
- `EXPECT_CALL(mock, Write(ItemWithId(kItemId))).WillOnce(Return(true));` — this call is the
  behaviour being verified.
- Always arrange `EXPECT_CALL` **before** the act. Setting an expectation after the mock
  has been called is undefined behaviour in gMock.
- An `EXPECT_CALL` without `.Times` and with `WillOnce` implies `Times(1)`; with
  `WillRepeatedly` implies `Times(AtLeast(0))`... write `.Times(...)` explicitly when the
  count is the point.

## Matchers worth knowing

| Need | Matcher |
|---|---|
| exact value | `Eq(x)` or just `x` |
| don't care | `_` |
| struct field | `Field(&Item::id, Eq(kItemId))`, `Property(&Item::Id, kItemId)` |
| several conditions | `AllOf(Ge(0), Lt(10))`, `AnyOf(...)`, `Not(...)` |
| strings | `StrEq`, `HasSubstr`, `StartsWith`, `EndsWith`, `MatchesRegex`, `IsEmpty` |
| containers | `ElementsAre(...)`, `UnorderedElementsAre(...)`, `Contains(...)`, `SizeIs(n)`, `IsEmpty()`, `Each(...)`, `Pointwise(...)` |
| optional | `Optional(Eq(x))`, `Eq(std::nullopt)` |
| pointers | `IsNull()`, `NotNull()`, `Pointee(Eq(x))` |
| floating point | `DoubleEq(x)`, `DoubleNear(x, eps)`, `FloatEq(x)` |
| variant | `VariantWith<T>(matcher)` |
| exception message | `EXPECT_THAT([&] { sut_.Foo(); }, ThrowsMessage<std::out_of_range>(HasSubstr("x")))` |
| exception payload | `EXPECT_THAT([&] { sut_.Foo(); }, Throws<MyError>(Property(&MyError::Code, Eq(42))))` |

Custom matcher for repeated struct checks:

```cpp
MATCHER_P(ItemWithId, id, "") { return arg.id == id; }
```

Place it in an anonymous namespace in the test file; move to `test/utils/MatcherHelpers.h`
when two files need it.

## Actions

| Need | Action |
|---|---|
| return value | `Return(x)`, `ReturnRef(ref)` (only for lvalues that outlive the test) |
| throw | `Throw(std::runtime_error{"disk full"})` |
| set out-param | `SetArgReferee<N>(value)`, `SetArgPointee<N>(value)` |
| capture arg | `SaveArg<N>(&captured)` |
| run callback arg | `InvokeArgument<N>(args...)` |
| sequence of answers | `.WillOnce(Return(a)).WillOnce(Return(b)).WillRepeatedly(Return(c))` |
| custom | `.WillOnce([](const Item& i) { return i.id > 0; })` |
| combine | `DoAll(SaveArg<0>(&captured), Return(true))` |

## Order

Only when order is part of the contract:

```cpp
::testing::InSequence seq;
EXPECT_CALL(mockStorage_, Write(_));
EXPECT_CALL(mockStorage_, Flush());
```

For partial ordering use `Sequence` objects or `After(...)`.

## Verifying before the end of the test

`Mock::VerifyAndClearExpectations(&mock)` lets a test check expectations mid-test. Use it
only when the act has an observable effect that must be verified before another step that
would otherwise be a second act — this is rare; prefer splitting the test.

## Common pitfalls

- Passing a `NiceMock` object by value: mocks are non-copyable; pass by reference or pointer.
- `EXPECT_CALL` on an overloaded method needs a disambiguation:
  `EXPECT_CALL(mock, Read(An<ItemId>()))` or
  `EXPECT_CALL(mock, Read(Matcher<std::string_view>(_)))`.
- `ReturnRef` of a temporary → dangling. Keep the referenced object as a fixture member.
- Leaked mocks (`new NiceMock` without delete) produce "mock object should be deleted but
  never is" failures. Use RAII / `unique_ptr`.
- Expectations are matched **newest first**; a general `EXPECT_CALL(mock, Read(_))` placed
  *after* a specific one shadows it. Put general ones first.
- `WillOnce(Return(x))` where the method returns `const T&` needs `ReturnRef`.
- A mock method that returns a move-only type (`unique_ptr`) needs `Return(ByMove(std::move(p)))`
  and `WillOnce`, not `WillRepeatedly`.
