# C++ / GoogleTest dialect

How the contract sources of `contract.md` and the smells of `smells.md` look in C++ with
GoogleTest and GoogleMock. A smell absent from this file looks the same in every language.

## Contract sources

- **Documentation**: the comments above the class and above each member in the header.
- **Declarations**:
  - `noexcept` promises that no error leaves the member.
  - `std::optional` and `std::expected` returns give two rows, present and absent.
  - A pointer parameter admits `nullptr`; a reference does not.
  - A signed parameter with a non-negative domain admits negatives.
  - An `enum` parameter admits a value outside its enumerators where the member switches on it.
  - `[[nodiscard]]` makes the return value part of the outcome.
- **Enforcement**: `throw` sites, `assert`, contract macros, early returns on bad input.
- A documented precondition whose violation is undefined behaviour yields no `negative`
  row: no test can check it.

## Test cases

- A test case is a `TEST`, `TEST_F`, `TYPED_TEST`, or one `TEST_P` per row of each
  `INSTANTIATE_TEST_SUITE_P`. Report it as `Suite.Name`, a parameterised row as
  `Prefix/Suite.Name/N`.
- A `DISABLED_` prefix on the suite or test name disables it.
- GoogleTest builds a new fixture object for every test, so non-static fixture members are
  isolated. Shared between tests: `static` members, whatever `SetUpTestSuite` builds,
  namespace-scope variables, a `::testing::Environment`.
- Tests run in declaration order unless shuffled, which hides order dependence. Where an
  `ISOLATION` finding needs a **Confirm** step, it is each test alone with
  `--gtest_filter=Suite.Name`, then `--gtest_shuffle --gtest_repeat=3`.

## Smells

| Smell | In C++ / GoogleTest |
|---|---|
| `shared-constant` | `EXPECT_EQ(Foo::kMax, sut.Max())` where the contract states the number |
| `weak-assertion` | `EXPECT_TRUE(result)`, `ASSERT_NE(nullptr, p)`, `EXPECT_TRUE(opt.has_value())`, `EXPECT_FALSE(v.empty())`, or `SizeIs(n)` alone, where the contract gives the value; `EXPECT_NO_THROW` as the only check on a member that returns or changes something |
| `loose-match` | `_` for the argument the behaviour is about; `EXPECT_ANY_THROW`, or `EXPECT_THROW(..., std::exception)` where the contract names the type; `EXPECT_NEAR` wider than the stated precision; `Ge`, `Le`, `AnyOf`, `HasSubstr`, `Contains` where the whole value is specified |
| `unchecked-outcome` | the result cast to `(void)` or dropped; `EXPECT_THROW` with no test reading the state afterwards, where the contract gives a strong guarantee |
| `no-assertion` | a body that reaches no `EXPECT_*`, `ASSERT_*`, or `EXPECT_CALL`, its fixture and helpers included |
| `tautology` | `EXPECT_TRUE(true)`, `SUCCEED()`, `EXPECT_EQ(x, x)` |
| `rotten-green` | `EXPECT_*` in a range-for over a container the arrange left empty; in a lambda handed to a mock or callback that never fires; after `return` or `GTEST_SKIP()` |
| `swallowed-failure` | `try { act; } catch (const X&) {}` with no `FAIL()` after the act; `catch (...) {}` |
| `never-collected` | a `TEST_P` suite without `INSTANTIATE_TEST_SUITE_P` (current GoogleTest fails the run for it unless `GTEST_ALLOW_UNINSTANTIATED_PARAMETERIZED_TEST` is present; old versions run nothing); a generator that yields no rows; a test function outside any `TEST*` macro |
| `disabled`, `silenced-test` | `DISABLED_` prefix, unconditional `GTEST_SKIP()`, `#if 0`, a commented-out `TEST` |
| `conditional-pass` | `if (result) { EXPECT_EQ(x, *result); }`; `if (!opt) return;`; a `GTEST_SKIP()` reached when the CUT misbehaves; `#ifdef` around an assertion the contract makes on every platform |
| `weakened-check` | `// EXPECT_EQ(...)`; `EXPECT_GE` or `EXPECT_NEAR` beside exact siblings; `.Times(AnyNumber())` or `.Times(AtLeast(0))` beside counted siblings |
| `retry-until-green` | `for (int i = 0; i < 5 && !ok; ++i)` around the act or the assertion |
| `test-only-branch` | `#ifdef UNIT_TEST` in the CUT; a `bool testMode` parameter; a `...ForTesting` member that sets state or skips a step |
| `sleepy-test` | `std::this_thread::sleep_for`, `sleep_until`, `usleep`, `sleep`; `condition_variable::wait_for` or `future::wait_for` that the test expects to time out |
| `real-clock` | `system_clock::now()`, `steady_clock::now()`, `high_resolution_clock`, `time(nullptr)`, `localtime`; a real clock class handed to a CUT that takes a clock interface |
| `race` | `std::thread`, `std::jthread`, or `std::async` with assertions before `join()` or `get()`; `detach()`; a non-atomic variable written by the worker and read by the test |
| `unseeded-random` | `std::random_device`, `srand(time(nullptr))`, an engine seeded from a clock. A literal seed or a default-constructed `std::mt19937` is deterministic |
| `unspecified-behaviour` | `ElementsAre` or indexing on the contents of an `unordered_map` or `unordered_set` (`UnorderedElementsAre` is the order-free form); `EXPECT_EQ` on two `const char*`, which compares addresses (`EXPECT_STREQ` compares text); `std::hash` values; reading uninitialised or moved-from objects |
| `environment-dependent` | `getenv`, `setlocale`, `std::locale("")`, `std::filesystem::current_path()`, absolute paths, sockets |
| `float-exact` | `EXPECT_EQ` or `==` on a computed `float` or `double` (`EXPECT_DOUBLE_EQ` allows 4 ULPs; `EXPECT_NEAR` takes the contract's tolerance) |
| `shared-mutable-state` | `static` fixture members; objects built in `SetUpTestSuite`; namespace-scope objects and mocks; `Instance()` singletons: each where a test writes to it |
| `order-dependent` | a test reading a `static` it did not set; a test whose expected value presumes calls made by the tests above it |
| `leaked-side-effect` | `setenv`, `std::filesystem::current_path(p)`, `GTEST_FLAG_SET`, created files; clean-up written after an `ASSERT_*` in the test body is skipped when that assertion fails, while `TearDown` and destructors still run |
| `resource-collision` | `/tmp/test.txt`, a literal port number |
| `same-partition` | `INSTANTIATE_TEST_SUITE_P(..., Values(2, 3, 5))` with every value mid-range |
| `mocked-cut` | `class MockFoo : public Foo` or `TestableFoo` overriding the member under test and used as the SUT |
| `tests-the-double` | `EXPECT_EQ(x, mock.Get())`: the act is a call on the mock |
| `unverified-expectation` | `EXPECT_CALL` after the act (undefined behaviour in gMock); `.Times(AnyNumber())`; `EXPECT_CALL(...).WillRepeatedly(...)` without `.Times`, which admits zero calls, on the call the test is about; `ON_CALL` alone in a test named for a call; a mock never handed to the SUT; `Mock::AllowLeak`, or a mock made with `new` and never deleted (expectations are verified in the destructor) |
| `logic-in-double` | a hand-written fake, or a lambda in `WillByDefault(Invoke(...))`, that branches on its arguments or computes the value the test asserts |
| `overspecified-interaction` | `StrictMock` where the contract forbids no call; `.Times(n)`, `InSequence`, or exact arguments on a call the contract does not fix; `EXPECT_CALL` on a query the test only needs answered, where `ON_CALL` does |
| `assertion-roulette` | `EXPECT_TRUE(a == b)`, whose failure prints neither value; `EXPECT_*` in a loop or a helper without `SCOPED_TRACE` or a `<<` message |
| `unguarded-precondition` | `EXPECT_TRUE(opt.has_value())` followed by `*opt`, `EXPECT_NE(nullptr, p)` followed by `p->`, `EXPECT_EQ(1u, v.size())` followed by `v[0]`: the guard has to be an `ASSERT_*` |
| `suspected-bug` | a `noexcept` member whose body can throw; a thrown type other than the documented one; an off-by-one against a documented limit |
| `hidden-dependency` | `system_clock::now()`, `Singleton::Instance()`, `getenv`, `std::ifstream`, or `new Collaborator` inside the CUT |
