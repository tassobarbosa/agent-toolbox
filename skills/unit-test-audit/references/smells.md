# Smell catalogue

Twelve axes, each a question about the test file. The axis codes and smell names are the
report's vocabulary: use them verbatim.

Recording a hit:

- One finding per defect. A smell with one cause across several tests (a shared fixture,
  a helper, a repeated habit) is one finding listing every affected test.
- `NEGATIVE` and `COVERAGE` findings group by member: one finding per public member per
  smell, listing its rows.
- When two smells fit one defect, `BENT` wins where its accommodation is shown; otherwise
  the smell with the higher default severity, and between equals the one listed first in
  this file.

The `Default` column is the starting severity; `report.md` defines the levels and when a
finding moves off its default.

## ORACLE: oracle independence

Where does each expected value come from? An independent oracle is worked out from the
contract and the inputs, by hand, so it stays right when the CUT is wrong. Trace every
expected value to its source.

| Smell | Sign | Default |
|---|---|---|
| `sut-as-oracle` | the expected value is produced by the CUT, or by production code sharing its implementation: two calls compared with each other, a result compared with part of itself. Sound where the contract promises that very relation (idempotence, symmetry, equal results for equal input) | critical |
| `recomputed-oracle` | the test recomputes the expected value with the CUT's own formula, loop, or branching: a second copy of the algorithm, in the test or a helper | major |
| `round-trip-only` | an inverse pair (encode/decode, save/load) whose contract fixes the encoded form, checked only against each other, no literal anchoring either direction | major |
| `copied-output` | an expected literal that only the output could have supplied: no rule of the contract yields it from the inputs (an opaque number, hash, serialised blob, snapshot of unstated origin) | major |
| `shared-constant` | the expected value is read from the production constant, table, or configuration the CUT reads, where the contract fixes the value itself | minor |

## ASSERT: assertion strength

Is each check as strong as the contract? Try it against a *mutant*: the smallest fault in
the CUT that breaks the behaviour the test names (a boundary shifted by one, a negated
condition, a removed call, a constant return). A sound test goes red on its mutant.

| Smell | Sign | Default |
|---|---|---|
| `weak-assertion` | checks presence, truthiness, type, size, or non-emptiness where the contract states the value | major |
| `loose-match` | wildcard argument, range, substring, tolerance, or base error type where the contract names the exact one | major |
| `unchecked-outcome` | an outcome the contract defines for the act (returned value, state change, state after a failure, call on a dependency) that the test of that behaviour never examines | major |
| `insensitive-input` | the arranged input cannot tell the right behaviour from its mutant: one element where order matters, zero where a sum is checked, equal values where the larger must win | major |
| `name-overpromises` | the test name states an outcome the body does not assert | major |

## VACUOUS: vacuous and dead tests

Can the test fail at all? A vacuous test stays green under every mutant.

| Smell | Sign | Default |
|---|---|---|
| `no-assertion` | no assertion and no verified expectation: the test shows only that the act does not crash, where the contract promises more | critical |
| `tautology` | an assertion true by construction: a constant, a value against itself, a value the test just assigned | critical |
| `rotten-green` | assertions that the test's own inputs keep execution from reaching: in a loop over an empty range, behind a condition false for these inputs, in a callback never invoked, after an early return | critical |
| `swallowed-failure` | a catch-all or broad handler around the act or the assertions; an expected error written as try/catch that passes when nothing is raised | critical |
| `never-collected` | the runner does not pick the test up: a parameterised test without data, an abstract test class nobody extends, a test function lacking the framework's marker | critical |
| `disabled` | a disabled, skipped, ignored, or commented-out test, with nothing showing that it fails | major |

## BENT: bent to pass

Was the test shaped so that the code passes? Look for *accommodation*: the test siding
with the implementation against the contract, or a *scar* where a check was softened or
switched off. Without accommodation the same sign belongs to `ASSERT`, `VACUOUS`, or
`ORACLE`.

At every `suspected-bug` of the `CUT` axis, read what the tests do at that spot: pin it,
dodge it, or miss it (a miss is a `COVERAGE` or `NEGATIVE` finding).

| Smell | Sign | Default |
|---|---|---|
| `pins-violation` | the expected value is what the implementation does, where a higher source of the contract says otherwise | critical |
| `silenced-test` | a disabled, skipped, or commented-out test whose stated reason or comment says it fails, or which the CUT as written would fail | critical |
| `conditional-pass` | the assertion runs only when the CUT's result already looks right (a guard on the result, an early return on a surprise, a platform switch around a check the contract makes on every platform), so wrong behaviour passes | critical |
| `weakened-check` | a check softened just enough to admit the implementation's deviation, or carrying a scar: a commented-out assertion, a TODO or FIXME admitting failure, a tolerance or range beside siblings that check exactly | major |
| `dodges-defect` | inputs on both sides of the spot where the implementation deviates from the contract, never on it | major |
| `retry-until-green` | the act or the assertion repeated on failure until it passes. Polling for an asynchronous result is a wait, judged under `FLAKY` | major |
| `test-only-branch` | production code special-cases the test (a test flag, a compile-time test switch, a back door into a state the public API cannot reach), so the test exercises a path production never takes. An injected collaborator is a seam, not a branch | major |

## FLAKY: flakiness and timing

Can the result change while the code stays the same? Reading proves a source of
nondeterminism that is plain in the code (the sleep, the real clock). Where reading shows
only the possibility (a suspected race), the finding is `low` and says how to confirm.

| Smell | Sign | Default |
|---|---|---|
| `sleepy-test` | a fixed delay standing in for synchronisation: a sleep before the assertion, a timed wait whose expiry is the passing path. A deadline that only bounds the wait for a signalled or polled result is sound | major |
| `real-clock` | reads the real clock, today's date, or the time zone; asserts on elapsed time | major |
| `race` | threads, tasks, or timers started and their effect asserted without a deterministic join, latch, or future; data shared between test and worker unsynchronised | major |
| `unseeded-random` | random input seeded from time or entropy, or with a seed that a failure would not report | major |
| `unspecified-behaviour` | asserts what the language or library leaves open: iteration order of an unordered collection, order of concurrent events, a hash value, an address | major |
| `environment-dependent` | the outcome depends on locale, time zone, environment variables, working directory, host, free ports, network, or files the test did not create | major |
| `float-exact` | exact equality on a computed floating-point value | minor |

## ISOLATION: isolation and order dependence

Does each test pass alone, in any order, and beside the others in parallel?

| Smell | Sign | Default |
|---|---|---|
| `shared-mutable-state` | static, global, class-level, or suite-level state (a shared CUT or double, a singleton, a cache, a registry) written by a test and not rebuilt for the next | major |
| `order-dependent` | a test asserts state it never arranged: it relies on what an earlier test left behind | major |
| `leaked-side-effect` | a test changes something outside itself (file, environment variable, working directory, global setting, registered handler) and no teardown that runs on failure restores it | major |
| `resource-collision` | fixed file names, ports, or temporary paths that collide when tests run in parallel | minor |

## DUPLICATE: duplicate and redundant tests

Does each test add a behaviour? In the contract map, the candidates are tests sharing a row.

| Smell | Sign | Default |
|---|---|---|
| `duplicate-test` | the same act, the same equivalence class of input, and the same expectation as another test | minor |
| `subsumed-test` | every assertion is also made by another test with the same arrange and act | minor |
| `same-partition` | several tests or table rows drawing inputs from one equivalence class, none at a boundary | minor |
| `repeated-assertion` | one outcome re-asserted as a side check across many tests, so a single fault turns them all red | minor |

## NEGATIVE: negative tests for out-of-contract input

Is every way of breaking the contract tested? The `negative` rows of the map are the list:
each needs a test that sends the offending input and checks the rejection. A row whose
outcome the contract leaves `unspecified` belongs to the `CUT` axis.

| Smell | Sign | Default |
|---|---|---|
| `missing-rejection` | a `negative` row for an argument outside the domain (absent, empty, out of range, malformed, duplicate, unknown enumerator) has no test | major |
| `missing-invalid-state` | a `negative` row for a call the object's state forbids (before initialisation, twice, after close) has no test | major |
| `far-from-boundary` | a rejection tested only with an input far outside the domain, never with the first rejected value | minor |

## COVERAGE: gaps against the contract

Is every promised behaviour tested? The rows of the other kinds that no test aims at are
the list, except a row whose outcome is `unspecified` or that a `no-seam` finding
accounts for: those stay on the `CUT` axis.

| Smell | Sign | Default |
|---|---|---|
| `untested-member` | a public member with no test at all | major |
| `untested-partition` | a `happy` row with no test | major |
| `untested-boundary` | a `boundary` row with no test, or a limit probed from one side only | major |
| `untested-error-path` | an `error` row with no test | major |
| `untested-state` | a `state` row with no test | major |
| `untested-interaction` | an `interaction` row with no test | major |

## DOUBLE: test-double misuse

Do the doubles stand in for collaborators, and do nothing more?

| Smell | Sign | Default |
|---|---|---|
| `mocked-cut` | the CUT itself is mocked, partially mocked, spied on, or subclassed to replace the behaviour under test | critical |
| `tests-the-double` | the assertion checks what a double was told to do: it would still pass with the CUT removed from the test | critical |
| `unverified-expectation` | an expectation that cannot fail or is never checked: set after the act, on a double the CUT never receives, with a count that admits zero calls, or lacking the verification step the framework needs | major |
| `logic-in-double` | a double written for these tests whose branches or computation re-implement the collaborator: untested code deciding the outcome. A fake maintained and tested alongside the collaborator is sound | major |
| `overspecified-interaction` | an expectation on a call the contract leaves open (the count, order, or arguments of an incidental call; a strict double that fails on any unlisted call), so a correct change to the CUT turns the test red | minor |
| `unrealistic-stub` | a stub answering with values the real collaborator's contract cannot produce | minor |
| `mocked-value` | a double for a value type or data holder that is cheap to construct for real | minor |

## MAINTAIN: readability and maintainability

Can a reader tell from the test alone what broke? Logic that decides whether an assertion
runs is `VACUOUS` or `BENT`, not `logic-in-test`.

| Smell | Sign | Default |
|---|---|---|
| `unclear-name` | the name omits the member, the condition, or the outcome (`Test1`, `AddWorks`, `Bug1234`) | minor |
| `eager-test` | several behaviours or several acts in one test | minor |
| `logic-in-test` | loops, branches, or computation in the test body | minor |
| `mystery-guest` | the outcome depends on data out of sight: an external file, a distant fixture, a helper's default argument | minor |
| `assertion-roulette` | a failure that does not say which case broke: assertions in a loop or a shared helper with nothing naming the iteration or the caller, a boolean check hiding the values compared | minor |
| `general-fixture` | set-up builds far more than any one test uses | minor |
| `tangled-phases` | arrange, act, and assert interleaved; the act not identifiable at a glance | minor |
| `unguarded-precondition` | a check the later assertions depend on (non-null, has a value, size) lets the test run on when it fails, so the failure crashes or cascades | minor |
| `unparameterised-family` | copy-pasted tests differing in one value | minor |
| `dead-code` | unused helpers, doubles, stubbings, or commented-out code | minor |

## CUT: observations on the class under test

What did reading the CUT show that its owner should know? These findings describe
production code: they are reported for the owner and stay out of the verdict.

| Smell | Sign | Default |
|---|---|---|
| `suspected-bug` | the implementation contradicts a higher source of its contract | major |
| `hidden-dependency` | the CUT reaches for the clock, randomness, the file system, the network, the environment, or a singleton, or builds a collaborator itself, so a test cannot control it | minor |
| `no-seam` | a promised behaviour that the public API gives no way to drive or observe | minor |
| `contract-gap` | the contract is silent about an input the signature admits, or open to two readings on a behaviour | info |
