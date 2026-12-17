# Practices checklist

Every generated test must pass this list. Treat it as the review a senior engineer performs
before approving the file. Items are grouped; each is a yes/no check.

## Behaviour over implementation

- [ ] The test would still pass if the class were re-implemented with a different internal
      design but the same public contract.
- [ ] Assertions target: return values, exceptions, observable state through public getters,
      and calls to injected dependencies that are part of the contract.
- [ ] No `friend` declarations, no `#define private public`, no testing of private methods.
      If private logic is complex enough to need direct tests, report it as a design signal.
- [ ] No assertion on *how many times* a dependency is called unless the count is part of the
      contract (e.g. "writes exactly once", "never calls delete on failure").
- [ ] No assertion on call *order* unless order is part of the contract (then use `InSequence`).

## One behaviour per test

- [ ] The name describes exactly one behaviour and the body verifies exactly that.
- [ ] Exactly one *act* step. If two acts are needed, the first one is *arrange*.
- [ ] Multiple `EXPECT_*` only when they jointly describe one outcome (e.g. `size()` and
      `front()` after a push). Prefer a single matcher (`ElementsAre`, `Optional`, `Field`,
      `AllOf`) over several assertions when possible.

## AAA structure

- [ ] Arrange, act, assert separated by exactly one blank line each. No `// Arrange` comments.
- [ ] Common arrange goes in the fixture (`SetUp` or member initialisers); test-specific
      arrange stays in the test so it is visible where it matters.
- [ ] The act line is identifiable at a glance (`const auto result = sut_.Method(...)`).
- [ ] Sections fuse in two shapes only: `EXPECT_THROW(<act>, Type)` is act and assert in one
      statement, and an interaction test sets its `EXPECT_CALL` in arrange and ends on the act.
- [ ] No logic (loops, branches) in the test body. If a loop is needed, it is a sign for a
      parameterised test.

## Assertions

- [ ] `ASSERT_*` only for preconditions whose failure makes the remaining assertions
      meaningless or unsafe (null checks, size before indexing, `has_value()` before `*opt`).
      Everything else is `EXPECT_*` so that all failures are reported at once.
- [ ] Use the most specific assertion: `EXPECT_EQ` over `EXPECT_TRUE(a == b)`;
      `EXPECT_THAT(v, ElementsAre(...))` over index-by-index; `EXPECT_THROW(expr, Type)` over
      try/catch; `EXPECT_DOUBLE_EQ` / `EXPECT_NEAR` for floating point; `EXPECT_THAT(opt,
      Optional(Eq(x)))` for optionals.
- [ ] When the exception *message* or *payload* is part of the contract, assert it with the
      `ThrowsMessage` / `Throws` matchers (see `gmock-patterns.md`); otherwise `EXPECT_THROW`.
- [ ] Expected values are literals or named constants derived from the *specification*, never
      computed by re-running the algorithm under test, and never copied from the test's output.
- [ ] Every assertion that compares two values puts the expected value first (`EXPECT_EQ(expected, actual)`)
      consistently across the file.

## Corner cases

- [ ] Each applicable item of `corner-cases.md` for every public method appears as a test or
      is tagged `n/a: <reason>` in the plan.
- [ ] Each error path has a test that proves the error *and* a test that proves the object is
      still usable / unchanged afterwards (strong exception guarantee) when that is the contract.

## Mocks and doubles

- [ ] A mock is used for every constructor interface dependency; real collaborators are never
      instantiated unless they are pure value types.
- [ ] `NiceMock<T>` by default. `StrictMock<T>` only when the behaviour under test is "nothing
      else is called". Plain `Mock` (warnings on uninteresting calls) is never used.
- [ ] `EXPECT_CALL` is placed in *arrange* (before the act), never after.
- [ ] `ON_CALL` + `WillByDefault` for return values the test needs but does not verify.
- [ ] Matchers are as specific as the contract: `Eq(42)` when the value is specified, `_`
      when it is not. Never `_` for an argument the behaviour is about.
- [ ] Mocks are not given logic. If a fake with state is needed, write an explicit `Fake*`
      class in `test/utils/` and say so in the report.

## Determinism, isolation, and speed

- [ ] No `sleep`, no `std::chrono::system_clock::now()`, no random without a seeded injected
      generator, no real files/sockets/env vars. Time and randomness come through interfaces.
- [ ] No static/global mutable state touched; no singletons. If the class itself reaches for
      one, or for the wall clock, file system, or network, report it as `untestable` with
      the reason.
- [ ] Each test constructs its own SUT (through the fixture). Tests share no objects: no
      `SetUpTestSuite` state, no mutable `static` fixture members.
- [ ] Tests pass when run alone (`--gtest_filter=Suite.Name`), shuffled
      (`--gtest_shuffle`), and repeated (`--gtest_repeat=3`).
- [ ] Every test finishes within a few milliseconds (gtest prints each test's time).
      Timeouts, retries, and delays are exercised by advancing an injected fake clock.

## Clarity (DAMP over DRY)

- [ ] The test reads top to bottom without opening a helper: every value the assertion
      depends on appears in the test body, passed explicitly to its builder
      (`MakeItem(kAppleId, 2)`) rather than left to a helper's default argument.
- [ ] Helpers remove mechanical boilerplate only (construction, wiring, reaching a state).
      The rule under test stays in the test body, even when that repeats a line across tests.
- [ ] Test data is minimal: the smallest input that exercises the behaviour.
- [ ] Magic numbers that carry meaning are named (`constexpr int kCapacity = 3;`).
- [ ] Helper builders live in the fixture or an anonymous namespace at the top of the file,
      not inline in several tests.
- [ ] No commented-out code, no `TODO`, no `DISABLED_` tests. Use `[untestable]` in the
      report instead.
- [ ] Header includes: the CUT header first, then gtest/gmock, then mocks, then std.

## Honesty

- [ ] A test that fails because production code is wrong stays failing and is marked
      `// SUSPECTED BUG:`.
- [ ] No test asserts the *current* output merely because it is the current output
      (characterisation tests) unless the user explicitly requested characterisation tests
      for legacy code — then label the file section clearly.
