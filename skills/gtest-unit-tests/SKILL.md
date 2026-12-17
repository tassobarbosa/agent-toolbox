---
name: gtest-unit-tests
description: Generate a reliable GoogleTest/GoogleMock unit test file for a C++ class. Use when asked to write unit tests or gtests for a C++ class or header, or to add missing test coverage to one. Builds and runs the tests, and reports suspected bugs instead of bending tests to pass.
---

# GoogleTest unit test generator

Generate behaviour-driven unit tests for one C++ class. The output is a test file that a
senior reviewer would merge without edits: AAA-structured, named by behaviour, covering
corner cases, using gmock for injected interfaces, and verified by actually building and running.

## Inputs

- **Required**: path to the class header (and `.cpp` if it exists).
- **Optional**: list of methods or behaviours to focus on; existing test file to extend;
  the `no-mull` flag, which skips phase 7 (mutation testing) and changes nothing else.

If the input is a `.cpp` only, locate its header first. If the file contains several
classes, ask which one to test (one fixture per class).

## Workflow

Follow these phases in order. Do not write test code before phase 2 is complete.

### 1. Analyse the class under test (CUT)

Read the header, the implementation, and every interface the constructor takes. Record:

- Public API: each method's signature, return type, `noexcept`, `const`, exceptions thrown.
- Constructor dependencies: which parameters are pure-virtual interfaces (→ mocks) and
  which are values.
- Invariants and state machine: what must always hold; what transitions exist.
- Error paths: exceptions, error codes, `std::optional`/`std::expected` empties, asserts.
- Observable outputs: return values, out-params, calls on dependencies, state visible via getters.

### 2. Plan the test matrix

Produce the matrix as a bullet list **before** writing code. For each public method list:

- The happy path(s): one representative input per equivalence class.
- Every boundary from `references/corner-cases.md` that applies to its parameter/return
  types, from both sides.
- Every failure mode and how it is signalled.
- Every interaction with a dependency that is part of the contract (call made / not made,
  arguments, order when order matters).

Each bullet becomes exactly one test named per `references/naming.md`, or one row of a
`TEST_P` table when several inputs share a single expectation. A bullet that yields no
test stays in the matrix with its tag and goes in the final report, not in the test file:
`[n/a: reason]` when a checklist item cannot apply, `[untestable: reason]` when it cannot
be tested without modifying production code.

### 3. Mocks

For each interface dependency: reuse `test/utils/Mock<Name>.h` if present; otherwise create
it from `templates/MockInterface.h.tmpl`. One mock per interface, mock every virtual method,
never add behaviour to a mock beyond `MOCK_METHOD` and an optional `DelegateToFake` helper.
Declaration, injection, and expectation patterns are in `references/gmock-patterns.md`.

### 4. Generate the test file

Create `test/<ClassName>Test.cpp` (mirroring the `src/` sub-path) from
`templates/ClassTest.cpp.tmpl`, or extend the existing test file in its own style.
Use `examples/inventory/` as the reference for tone, density, and structure.
The phase is complete when every test has been checked against every item of
`references/practices.md`.

### 5. Register in CMake

Follow `references/cmake-integration.md`: detect the project's registration style from
`test/CMakeLists.txt` and follow it; fall back to one executable per test file with
`gtest_discover_tests`.

### 6. Build, run, diagnose

Configure, build, and run **only the new test target** with the commands in
`references/cmake-integration.md` §3. The shuffled, repeated run there proves what only a
run can: order independence, and speed — every per-test time gtest prints stays within a
few milliseconds.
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

### 7. Mutation-test

With the `no-mull` flag this phase is skipped: go to the report.

Phase 6 proved the tests pass; this phase measures their fault-detection power, whether
they fail when the code is wrong. A mutation tool (Mull by default) plants one small fault
at a time, a *mutant*, in the CUT and re-runs the tests. A mutant that turns a test red is
*killed*; a *survivor* is a fault no test noticed.

Run the tool on the new test target, then triage every survivor, both per
`references/mutation-testing.md`. Each survivor ends one of two ways: killed, by a fixed
assertion or by a new test that enters the matrix, each passing phases 4 and 6 like any
other test; or tagged with the reason no test can kill it. Re-run after every round of
test changes. The phase is complete when a run leaves only tagged survivors.

### 8. Report

End with a short report:

- Files created/modified.
- Test matrix with each item marked `covered`, `suspected bug`, `untestable: <reason>`, or
  `n/a: <reason>`.
- Build/run result (counts of passed/failed).
- Mutation result: the mutation score and every survivor with its location and tag; or
  `skipped: no-mull`; or `not run: <reason>`.
- Contract ambiguities, each with the assumption its test makes.
- Suggested production-code changes that would unlock `untestable` items (suggest only —
  never apply them).

## Hard rules

1. **Never modify production code** (`src/` or the project's equivalent). Only the test
   directory and the build files that register tests.
2. **Every test passes `references/practices.md`** and is named per `references/naming.md`.
   Those two files own the style rules — public behaviour over implementation, one
   behaviour per test, AAA, DAMP, isolation, determinism, speed. A project's conventions
   are fitted by editing those files, leaving this one as is.
3. **Verify before reporting**: a test file that has not been compiled and run is not done.
4. **Ask, don't guess**, when the contract is ambiguous (e.g. undocumented behaviour on
   `nullptr`); if the user is unavailable, write the test for the behaviour that the
   implementation evidently intends and flag the ambiguity in the report.
