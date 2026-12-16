---
name: gtest-unit-tests
description: Generate a reliable GoogleTest/GoogleMock unit test file for a C++ class. Use when asked to write, create, or generate unit tests, gtests, or a test file for a C++ header/class, or to add missing test coverage for a class. Produces test/<Name>Test.cpp, mocks in test/utils, registers the test in CMake, builds and runs it with CTest, and reports suspected bugs instead of bending tests to pass.
---

# GoogleTest unit test generator

Generate behaviour-driven unit tests for one C++ class. The output is a test file that a
senior reviewer would merge without edits: AAA-structured, named by behaviour, covering
corner cases, using gmock for injected interfaces, and verified by actually building and running.

## Inputs

- **Required**: path to the class header (and `.cpp` if it exists).
- **Optional**: list of methods or behaviours to focus on; existing test file to extend.

If the input is a `.cpp` only, locate its header first. If the file contains several
classes, ask which one to test (one fixture per class).

## Workflow

Follow these phases in order. Do not write test code before phase 2 is complete.

### 1. Analyse the class under test (CUT)

Read the header, the implementation, and every interface the constructor takes. Record:

- Public API: each method's signature, return type, `noexcept`, `const`, exceptions thrown.
- Constructor dependencies: which parameters are pure-virtual interfaces (→ mocks, see
  `references/gmock-patterns.md`) and which are values.
- Invariants and state machine: what must always hold; what transitions exist.
- Error paths: exceptions, error codes, `std::optional`/`std::expected` empties, asserts.
- Observable outputs: return values, out-params, calls on dependencies, state visible via getters.

Also discover project conventions: look for an existing `test/` dir, existing `*Test.cpp`
files, existing mocks in `test/utils/`, and the test `CMakeLists.txt`. Match what exists.

### 2. Plan the test matrix

Produce the matrix as a bullet list **before** writing code. For each public method list:

- The happy path(s).
- Every boundary from `references/corner-cases.md` that applies to its parameter/return types.
- Every failure mode and how it is signalled.
- Every interaction with a dependency that is part of the contract (call made / not made,
  arguments, order when order matters).

Each bullet becomes exactly one test named per `references/naming.md`. If a bullet cannot
be tested without modifying production code, keep it in the matrix tagged `[untestable: reason]`
— it goes in the final report, not in the test file.

### 3. Mocks

For each interface dependency: reuse `test/utils/Mock<Name>.h` if present; otherwise create
it from `templates/MockInterface.h.tmpl`. One mock per interface, mock every virtual method,
never add behaviour to a mock beyond `MOCK_METHOD` and an optional `DelegateToFake` helper.

### 4. Generate the test file

Create `test/<ClassName>Test.cpp` mirroring the `src/` sub-path from
`templates/ClassTest.cpp.tmpl`. Every test must satisfy `references/practices.md`.
Use `examples/inventory/` as the reference for tone, density, and structure.

### 5. Register in CMake

Follow `references/cmake-integration.md`: detect the project's registration style from
`test/CMakeLists.txt` and follow it; fall back to one executable per test file with
`gtest_discover_tests`.

### 6. Build, run, diagnose

Configure, build, and run **only the new test target** (`ctest -R <ClassName>` without a
`^` anchor so secondary fixtures and parameterised suites are included, or run the
executable directly). Then run it once more with `--gtest_shuffle --gtest_repeat=3` to
prove order independence.
For every failure decide, with evidence from the source, which of these it is:

| Cause | Action |
|---|---|
| Test misreads the contract (wrong expected value, wrong mock setup, wrong fixture) | Fix the test |
| Test relies on unspecified behaviour (ordering of unordered containers, uninitialised data, timing) | Rewrite the test to assert only on specified behaviour |
| Production code violates its documented or evident contract | **Keep the test as written**, mark it with `// SUSPECTED BUG: <one line>` above the `TEST_F`, and list it in the report |
| Compile error in the test | Fix the test |

Never do any of the following to get green: loosen a matcher, change an expected value to
whatever the code returned, delete a test, add `GTEST_SKIP`, `DISABLED_`, or comment out an
assertion. A failing test that exposes a real defect is a successful outcome.

### 7. Report

End with a short report:

- Files created/modified.
- Test matrix with each item marked `covered`, `suspected bug`, or `untestable: <reason>`.
- Build/run result (counts of passed/failed).
- Suggested production-code changes that would unlock `untestable` items (suggest only —
  never apply them).

## Hard rules

1. **Never modify production code** (`src/`). Only `test/` and build files that register tests.
2. **Test behaviour, not implementation**: assert on return values, observable state, and
   contractual calls to dependencies. Never assert on private members, call counts that the
   contract does not specify, or internal helper ordering.
3. **AAA** in every test: arrange, act, assert, separated by one blank line each, no section
   comments. One act per test. Assertions may be several only when they verify one behaviour.
4. **Naming**: `TEST_F(<ClassName>Test, <Method><Condition><Expectation>)`, PascalCase,
   no underscores. See `references/naming.md`.
5. **Determinism**: no sleeps, no wall-clock, no real filesystem/network, no shared mutable
   state between tests, no dependence on test execution order.
6. **Mocks**: `NiceMock` by default; `StrictMock` only when "no other call happens" is part
   of the contract. `EXPECT_CALL` for contractual interactions, `ON_CALL` for plumbing.
7. **Verify before reporting**: a test file that has not been compiled and run is not done.
8. **Ask, don't guess**, when the contract is ambiguous (e.g. undocumented behaviour on
   `nullptr`); if the user is unavailable, write the test for the behaviour that the
   implementation evidently intends and flag the ambiguity in the report.

## References

- `references/practices.md` — the review checklist each test must pass.
- `references/naming.md` — names for files, fixtures, tests, mocks, parameterised suites.
- `references/corner-cases.md` — boundary checklist by type/category.
- `references/gmock-patterns.md` — mocks, matchers, actions, sequences, pitfalls.
- `references/cmake-integration.md` — detecting and following the project's CMake test layout.
- `templates/` — skeletons for the test file and the mock header.
- `examples/inventory/` — a complete, building, passing reference project.
