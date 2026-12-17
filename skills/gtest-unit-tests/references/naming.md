# Naming conventions

All identifiers are PascalCase with **no underscores** except where GoogleTest requires them
(`TEST_F`, `TEST_P`, `SetUp`). GoogleTest itself forbids underscores in suite and test names,
so this is also the safe choice.

## Files

| Artefact | Location | Example |
|---|---|---|
| Test file | `test/<same sub-path as src>/<ClassName>Test.cpp` | `src/core/Inventory.h` → `test/core/InventoryTest.cpp` |
| Mock header | `test/utils/Mock<InterfaceName>.h` | `src/IStorage.h` → `test/utils/MockStorage.h` |
| Fake (stateful double, only when justified) | `test/utils/Fake<InterfaceName>.h` | `test/utils/FakeClock.h` |
| Shared test helpers | `test/utils/<Topic>Helpers.h` | `test/utils/MatcherHelpers.h` |

If the project already has a different layout (e.g. `tests/unit/`), follow the project.

## Fixture / suite

- Fixture class and suite name: `<ClassName>Test`.
  `class InventoryTest : public ::testing::Test` → `TEST_F(InventoryTest, ...)`.
- Parameterised suite: `<ClassName><Topic>ParamTest`.
  `class InventoryCapacityParamTest : public ::testing::TestWithParam<int>` →
  `TEST_P(InventoryCapacityParamTest, ...)` and
  `INSTANTIATE_TEST_SUITE_P(Capacities, InventoryCapacityParamTest, Values(1, 2, 64))`.
  The instantiation prefix names the *data set*, not the test.
- Typed suites: `<ClassName><Topic>TypedTest`.
- A second fixture for a distinct precondition family is allowed and named
  `<ClassName><State>Test`, e.g. `InventoryWhenFullTest`. Use this when more than ~3 tests
  share a non-trivial arrange.
- Death tests: `<ClassName>DeathTest`, an alias of the fixture
  (`using InventoryDeathTest = InventoryTest;`). GoogleTest runs `*DeathTest` suites first.

## Test names

Pattern: `<Method><Condition><Expectation>`

- `<Method>`: the public method under test, exactly as named in the class (`AddItem`,
  `Pop`, `TryReserve`). For constructors use `Construct`; for destructors `Destroy`;
  for operators use a word (`Equals`, `LessThan`, `Subscript`, `StreamOut`).
- `<Condition>`: starts with `When`, `Given`, `With`, `On`, or `After` and describes the
  state or input. Omit only for the plain happy path when no other condition is relevant.
- `<Expectation>`: a verb phrase stating the observable outcome: `Returns...`, `Throws...`,
  `Calls...`, `DoesNotCall...`, `Leaves...Unchanged`, `Emits...`, `Stores...`.

Examples:

| Good | Why |
|---|---|
| `AddItemWhenFullThrowsOverflowError` | method, condition, exact outcome |
| `AddItemWhenFullLeavesCountUnchanged` | strong exception guarantee as separate behaviour |
| `PopWhenEmptyReturnsNullopt` | precise expected value |
| `SaveWithValidItemsWritesEachItemOnce` | contractual interaction |
| `SaveWhenStorageFailsPropagatesError` | dependency failure path |
| `ConstructWithZeroCapacityThrowsInvalidArgument` | constructor contract |
| `FindWithUnknownIdReturnsNullopt` | boundary input |

Anti-patterns:

| Bad | Problem |
|---|---|
| `TestAddItem` | no condition, no expectation |
| `AddItem_Full_Throws` | underscores |
| `AddItemWorks` | "works" is not an observable outcome |
| `AddItemWhenFullThrowsAndCountUnchangedAndLogs` | three behaviours, split it |
| `Bug1234` | describe the behaviour, mention the ticket in a comment if needed |

## Inside the test body

| Thing | Name |
|---|---|
| System under test (fixture member) | `sut_` |
| Mocks (fixture members) | `mock<Name>_` e.g. `mockStorage_` |
| Named constants | `k` prefix: `kCapacity`, `kItemId` |
| Result of the act | `result` (or `actual` when compared against `expected`) |
| Expected value when non-trivial | `expected` |
| Fixture helper that builds data | `Make<Thing>(...)` e.g. `MakeItem("apple", 3)` |

## Mock classes

- Class: `Mock<Name>` where `<Name>` is the interface name with a single leading `I` removed
  if present and followed by an uppercase letter: `IStorage` → `MockStorage`,
  `Storage` → `MockStorage`, `Interface` → `MockInterface`.
- Namespace: same namespace as the interface, nested `::testing` is **not** added.
- Header guard: `#pragma once`.
