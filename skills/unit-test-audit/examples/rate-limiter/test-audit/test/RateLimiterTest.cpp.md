# Unit test audit: `test/RateLimiterTest.cpp`

| Field | Value |
|---|---|
| Test file | `test/RateLimiterTest.cpp` |
| Class under test | `ratelimit::RateLimiter` |
| CUT sources | `src/RateLimiter.h`, `src/RateLimiter.cpp` |
| Framework | GoogleTest with GoogleMock |
| Method | static: nothing was built or run |
| Tests audited | 10 |
| Verdict | unreliable |
| Findings | 5 critical, 18 major, 3 minor, 1 info |

## Summary

Run in declaration order on a fast machine, the tests show that one token can be taken
from a full bucket, that two takes leave three of five, and that 250 ms on a 100 ms
interval adds two tokens. They can be trusted for nothing else: five of the ten tests pass
whether or not the behaviour they name works, or pin behaviour the documentation forbids,
and no row of the contract map is `covered` (9 `weak`, 17 `missing`). Fix `BENT-02` first,
because it keeps the suspected production bug `CUT-01` green; then give every test its own
limiter on a `MockClock` (`ISOLATION-01`, `FLAKY-01`), which the other repairs build on.

## Findings

| ID | Severity | Confidence | Axis | Smell | Test | Location | Finding |
|---|---|---|---|---|---|---|---|
| VACUOUS-01 | critical | high | VACUOUS | rotten-green | `RateLimiterTest.TryAcquireWhenEmptyReturnsFalse` | `test/RateLimiterTest.cpp:51` | The only assertion on "empty bucket returns false" sits in a loop bounded by `Available()`, which is 0 exactly when the bucket is empty, so it never runs. |
| VACUOUS-02 | critical | high | VACUOUS | no-assertion | `RateLimiterTest.ResetWorks` | `test/RateLimiterTest.cpp:91` | The only test of `Reset` calls it and asserts nothing, so "refills to capacity" is unchecked. |
| VACUOUS-03 | critical | high | VACUOUS | swallowed-failure | `RateLimiterTest.ConstructWithZeroCapacityThrowsInvalidArgument` | `test/RateLimiterTest.cpp:96` | The rejection of capacity 0 is written as try/catch with nothing after the constructor call, so the test passes when nothing is thrown. |
| BENT-02 | critical | high | BENT | pins-violation | `RateLimiterTest.TryAcquireMoreThanCapacityReturnsFalse` | `test/RateLimiterTest.cpp:88` | The test expects `false` for `tokens > capacity`, which is what the implementation does, where the documentation says `std::invalid_argument` is thrown. |
| DOUBLE-01 | critical | high | DOUBLE | tests-the-double | `RateLimiterTest.ConstructReadsClock` | `test/RateLimiterTest.cpp:81` | The test of the constructor's clock reading asserts the value it stubbed on the mock and never examines the limiter. |
| ORACLE-01 | major | high | ORACLE | recomputed-oracle | `RateLimiterTest.AvailableAfterElapsedTimeAddsOneTokenPerInterval` | `test/RateLimiterTest.cpp:71` | The expected token count is recomputed in the test with the CUT's own refill formula instead of being stated. |
| ASSERT-01 | major | high | ASSERT | unchecked-outcome | `RateLimiterTest.Test1`, `RateLimiterTest.TryAcquireSingleTokenSucceeds` | `test/RateLimiterTest.cpp:37` | Both single-token tests check the returned `true` and never that a token was taken. |
| BENT-01 | major | high | BENT | weakened-check | `RateLimiterTest.AvailableAfterTwoIntervalsReturnsTwo` | `test/RateLimiterTest.cpp:59` | The exact check for two gained tokens is commented out as failing on the build server and replaced by "at least one". |
| FLAKY-01 | major | high | FLAKY | real-clock | `RateLimiterTest.AvailableAfterAcquiringReturnsRemainingTokens`, `RateLimiterTest.TryAcquireWhenEmptyReturnsFalse`, `RateLimiterTest.AvailableAfterTwoIntervalsReturnsTwo` | `test/RateLimiterTest.cpp:26` | The fixture hands the shared limiter a `SystemClock`, so the token counts three tests assert depend on how fast the suite runs. |
| FLAKY-02 | major | high | FLAKY | sleepy-test | `RateLimiterTest.AvailableAfterTwoIntervalsReturnsTwo` | `test/RateLimiterTest.cpp:57` | The test sleeps 250 ms of real time to let two intervals pass, and whether two or three have passed depends on 50 ms of scheduling slack. |
| ISOLATION-01 | major | high | ISOLATION | shared-mutable-state | `RateLimiterTest.Test1`, `RateLimiterTest.TryAcquireSingleTokenSucceeds`, `RateLimiterTest.AvailableAfterAcquiringReturnsRemainingTokens`, `RateLimiterTest.TryAcquireWhenEmptyReturnsFalse`, `RateLimiterTest.AvailableAfterTwoIntervalsReturnsTwo`, `RateLimiterTest.ResetWorks` | `test/RateLimiterTest.cpp:26` | Six tests act on one `RateLimiter` built once in `SetUpTestSuite`, so each starts with the tokens the previous ones left. |
| ISOLATION-02 | major | high | ISOLATION | order-dependent | `RateLimiterTest.AvailableAfterAcquiringReturnsRemainingTokens`, `RateLimiterTest.TryAcquireWhenEmptyReturnsFalse`, `RateLimiterTest.AvailableAfterTwoIntervalsReturnsTwo` | `test/RateLimiterTest.cpp:45` | Three tests assert bucket levels they never arranged: the values presume the calls made by the tests declared above them. |
| NEGATIVE-01 | major | high | NEGATIVE | missing-rejection | - | `src/RateLimiter.h:14` | No test sends the constructor a `refillInterval` of zero or less (B05). |
| NEGATIVE-02 | major | high | NEGATIVE | missing-rejection | - | `src/RateLimiter.h:19` | No test sends `TryAcquire` a token count below 1 (B12). |
| COVERAGE-01 | major | high | COVERAGE | untested-partition | - | `src/RateLimiter.h:14` | No test reads a freshly constructed limiter to check that it starts full (B01). |
| COVERAGE-02 | major | high | COVERAGE | untested-boundary | - | `src/RateLimiter.h:14` | The last accepted constructor values, capacity 1 and `refillInterval` 1 ms, have no test (B02, B04). |
| COVERAGE-03 | major | high | COVERAGE | untested-partition | - | `src/RateLimiter.h:19` | Taking several tokens, fewer than are available, appears only as arrange with the result dropped (B08). |
| COVERAGE-04 | major | high | COVERAGE | untested-boundary | - | `src/RateLimiter.h:19` | Taking exactly what is available, from a full and from a partly drained bucket, has no test (B09, B10). |
| COVERAGE-05 | major | high | COVERAGE | untested-state | - | `src/RateLimiter.h:19` | No test acquires a token gained by elapsed time, reads the state after a rejected call, or acquires across a partial interval (B15, B16, B17). |
| COVERAGE-06 | major | high | COVERAGE | untested-boundary | - | `src/RateLimiter.h:23` | The refill limits of `Available` have no test: one millisecond short of an interval, exactly one interval, the cap at capacity, the `int` extremes (B20, B21, B22, B23). |
| COVERAGE-07 | major | high | COVERAGE | untested-state | - | `src/RateLimiter.h:26` | `Reset` on a full bucket or twice, and the refill timeline after `Reset`, have no test (B25, B26). |
| CUT-01 | major | high | CUT | suspected-bug | - | `src/RateLimiter.cpp:24` | `TryAcquire` checks only `tokens < 1`, so `tokens > capacity` returns `false` where the header documents `std::invalid_argument`. |
| CUT-02 | major | medium | CUT | suspected-bug | - | `src/RateLimiter.cpp:29` | The refill arithmetic is done in `int` and can overflow or truncate, where the header promises a result that never exceeds capacity. |
| DUPLICATE-01 | minor | high | DUPLICATE | duplicate-test | `RateLimiterTest.Test1`, `RateLimiterTest.TryAcquireSingleTokenSucceeds` | `test/RateLimiterTest.cpp:41` | Both tests take one token from the shared limiter and expect `true`; the default argument makes the two calls the same input. |
| DUPLICATE-02 | minor | high | DUPLICATE | same-partition | `RateLimiterTest.AvailableAfterTwoIntervalsReturnsTwo`, `RateLimiterTest.AvailableAfterElapsedTimeAddsOneTokenPerInterval` | `test/RateLimiterTest.cpp:57` | Both refill tests use 250 ms on a 100 ms interval below capacity, and neither sits on a refill boundary. |
| MAINTAIN-01 | minor | high | MAINTAIN | unclear-name | `RateLimiterTest.Test1`, `RateLimiterTest.ResetWorks` | `test/RateLimiterTest.cpp:36` | Two test names state neither the condition nor the expected outcome. |
| CUT-03 | info | high | CUT | contract-gap | - | `src/RateLimiter.h:21` | The header does not say from which instant refill intervals are counted, nor whether a partial interval survives `TryAcquire`, `Reset`, or a full bucket. |

## Details

### VACUOUS-01

- **Evidence**: `test/RateLimiterTest.cpp:49-53`

  ```cpp
  49:     shared_->TryAcquire(3);
  50:
  51:     for (int i = 0; i < shared_->Available(); ++i) {
  52:         EXPECT_FALSE(shared_->TryAcquire());
  53:     }
  ```

- **Contract**: `src/RateLimiter.h:16-17` "Returns false and takes nothing when fewer than
  `tokens` are available." Row B11.
- **Risk**: when the bucket is empty, `Available()` is 0 and line 52 is never reached.
  Mutant: `src/RateLimiter.cpp:32` changed so that an empty bucket still grants the token.
  The test stays green. When the bucket is not empty the loop does run, and line 52 then
  fails on a correct CUT: the assertion can only run where it is wrong.
- **Recommendation**: build a limiter of capacity 5 on a `MockClock` held at one time,
  take all five tokens, then assert unconditionally that `TryAcquire()` returns `false`
  and that `Available()` is still 0 ("takes nothing"). Add the partial case of the same
  sentence: with 2 tokens left, `TryAcquire(3)` returns `false` and `Available()` stays 2.

### VACUOUS-02

- **Evidence**: `test/RateLimiterTest.cpp:91-93`

  ```cpp
  91: TEST_F(RateLimiterTest, ResetWorks) {
  92:     shared_->Reset();
  93: }
  ```

- **Contract**: `src/RateLimiter.h:25` "Refills to capacity." Row B24.
- **Risk**: the test shows only that `Reset` does not crash. Mutant: the body of `Reset`
  (`src/RateLimiter.cpp:44-45`) emptied. The test stays green, and `Reset` has no other
  test.
- **Recommendation**: on a limiter of capacity 5 with a `MockClock` held at one time, take
  3 tokens, call `Reset()`, and assert `Available()` is 5. Rename per `MAINTAIN-01`.

### VACUOUS-03

- **Evidence**: `test/RateLimiterTest.cpp:96-99`

  ```cpp
  96:     try {
  97:         RateLimiter limiter(systemClock_, 0, 100ms);
  98:     } catch (const std::invalid_argument&) {
  99:     }
  ```

- **Contract**: `src/RateLimiter.h:13` "Throws std::invalid_argument when capacity < 1 or
  refillInterval <= 0." Row B03.
- **Risk**: nothing follows line 97 inside the `try`, so construction succeeding is a
  pass. Mutant: the check at `src/RateLimiter.cpp:15-17` removed. The test stays green.
- **Recommendation**: replace the try/catch with
  `EXPECT_THROW(RateLimiter(clock, 0, 100ms), std::invalid_argument)`, with a `MockClock`
  in place of `systemClock_`.

### BENT-02

- **Evidence**: `test/RateLimiterTest.cpp:86-88`

  ```cpp
  86:     RateLimiter limiter(clock, 5, 100ms);
  87:
  88:     EXPECT_FALSE(limiter.TryAcquire(6));
  ```

- **Contract**: `src/RateLimiter.h:18` "Throws std::invalid_argument when tokens < 1 or
  tokens > capacity." Row B13. The implementation returns `false` instead
  (`src/RateLimiter.cpp:32-34`): see `CUT-01`.
- **Risk**: the expected value is the implementation's behaviour, and the test name
  (`...ReturnsFalse`) records it as intended. The test is green while the CUT breaks its
  documented contract and goes red the day the CUT is corrected: it protects the defect.
- **Recommendation**: expect `std::invalid_argument` from `TryAcquire(6)` on the
  capacity-5 limiter, assert `Available()` is still 5 afterwards, and rename the test to
  `...ThrowsInvalidArgument`. It will then fail until `CUT-01` is settled; leave it
  failing. If the owner decides that `false` is intended, the header comment changes first
  and the test follows it.

### DOUBLE-01

- **Evidence**: `test/RateLimiterTest.cpp:78-81`

  ```cpp
  78:     ON_CALL(clock, Now()).WillByDefault(Return(42ms));
  79:     RateLimiter limiter(clock, 5, 100ms);
  80:
  81:     EXPECT_EQ(42ms, clock.Now());
  ```

- **Contract**: `src/RateLimiter.cpp:14` `lastRefill_(clock.Now())`: the refill timeline
  starts at the clock reading taken at construction. Row B06 (`inferred`: no documentation
  states it, see `CUT-03`).
- **Risk**: the act of line 81 is a call on the mock, which returns what line 78 told it
  to. The test passes with line 79 deleted. Mutant: `lastRefill_` initialised to zero
  instead of the clock reading. The test stays green.
- **Recommendation**: assert on the limiter. Construct it while the stubbed clock reads
  1050 ms, take all five tokens at that time, and assert `Available()` is 0 at 1100 ms
  (50 ms since construction) and 1 at 1150 ms. Rename the test for that outcome.

### ORACLE-01

- **Evidence**: `test/RateLimiterTest.cpp:71-73`

  ```cpp
  71:     const int expected = std::min(5, 1 + static_cast<int>(elapsed / 100ms));
  72:
  73:     EXPECT_EQ(expected, limiter.Available());
  ```

  The CUT computes `std::min(capacity_, tokens_ + Gained())` with
  `static_cast<int>((clock_.Now() - lastRefill_) / refillInterval_)`
  (`src/RateLimiter.cpp:40`, `src/RateLimiter.cpp:49`).
- **Contract**: `src/RateLimiter.h:21-22` "one is gained per full refillInterval elapsed,
  never exceeding capacity." Row B19.
- **Risk**: line 71 is a second copy of the algorithm, cast and truncating division
  included. A misreading of the rule shared by both copies (rounding, the cap) stays
  green, and whoever changes the production formula can change the copy the same way.
- **Recommendation**: replace line 71 with the literal the contract gives for these
  inputs: 3, being the 1 token left after taking 4 of 5 (`src/RateLimiter.h:16`) plus 2
  for the two full 100 ms intervals in 250 ms (`src/RateLimiter.h:21`).

### ASSERT-01

- **Evidence**: `test/RateLimiterTest.cpp:37` `EXPECT_TRUE(shared_->TryAcquire());` and
  line 41 `EXPECT_TRUE(shared_->TryAcquire(1));` are the whole of each test.
- **Contract**: `src/RateLimiter.h:16` "Takes `tokens` tokens and returns true." Row B07.
- **Risk**: mutant: line 35 of `src/RateLimiter.cpp` removed, so `true` is returned and
  nothing is taken. Both tests stay green. The fault shows only indirectly, through tests
  that carry `ISOLATION-02`, `VACUOUS-01`, or `ORACLE-01`.
- **Recommendation**: in the single-token test that remains after `DUPLICATE-01`, assert
  `Available()` of 4 after the act on a fresh capacity-5 limiter: 5 by
  `src/RateLimiter.h:12` minus 1 by `src/RateLimiter.h:16`.

### BENT-01

- **Evidence**: `test/RateLimiterTest.cpp:59-60`

  ```cpp
  59:     // EXPECT_EQ(2, shared_->Available());  // fails on the build server
  60:     EXPECT_GE(shared_->Available(), 1);
  ```

- **Contract**: `src/RateLimiter.h:21-22` "one is gained per full refillInterval elapsed":
  an empty bucket after two full intervals holds exactly 2. Row B19. The test name states
  the same (`...ReturnsTwo`).
- **Risk**: the exact check was switched off when it failed and replaced by a range that
  admits 1 to 5. Mutants: a refill of one token per 250 ms, or a refill to capacity after
  the first interval. Both pass.
- **Recommendation**: build the test on a `MockClock`: empty a capacity-5 limiter at
  time 0, set the clock to 250 ms, and assert `Available()` equals 2. Delete lines 59
  and 60. The cause of the build-server failure is `FLAKY-02`.

### FLAKY-01

- **Evidence**: `test/RateLimiterTest.cpp:26`
  `shared_ = new RateLimiter(systemClock_, 5, 100ms);` with `SystemClock` reading
  `std::chrono::steady_clock::now()` (`src/SystemClock.h:14`). Line 45
  `EXPECT_EQ(3, shared_->Available());` and lines 49-52 assume no interval has passed
  since the tokens were taken.
- **Contract**: `src/RateLimiter.h:21` "one is gained per full refillInterval elapsed":
  with a real clock the expected count is a function of wall time. `RateLimiter` takes an
  `IClock` (`src/RateLimiter.h:14`) so that a test can control it. Rows B11, B14, B18,
  B19.
- **Risk**: a 100 ms refill boundary, counted from line 26, that falls between line 37
  and line 45 makes `Available()` return 4, and line 45 fails. One that falls between
  line 45 and line 49 leaves a token after `TryAcquire(3)`, the loop runs, and line 52
  fails. Both happen on a correct CUT: on a loaded machine, under a sanitizer, in a
  debugger.
- **Recommendation**: use a `MockClock` with stubbed times in every test, as lines 64-69
  already do, and remove `systemClock_` and the `SystemClock.h` include from the test
  file.

### FLAKY-02

- **Evidence**: `test/RateLimiterTest.cpp:57` `std::this_thread::sleep_for(250ms);` and
  line 59 `// EXPECT_EQ(2, shared_->Available());  // fails on the build server`.
- **Contract**: `src/RateLimiter.h:21` "one is gained per full refillInterval elapsed".
  The intervals are counted from the clock reading at construction
  (`src/RateLimiter.cpp:14`), which here is line 26, not the start of the sleep. Row B19.
- **Risk**: `sleep_for` guarantees at least 250 ms. The count read at line 60 is 2 only
  while the time from line 26 to line 57 plus the oversleep stays under 50 ms; beyond
  that it is 3 or more. That margin explains the failure recorded at line 59 and why the
  check was weakened (`BENT-01`). The sleep also adds 250 ms to every run.
- **Recommendation**: remove the sleep and advance a stubbed `MockClock` to 250 ms, as
  described under `BENT-01`.

### ISOLATION-01

- **Evidence**: `test/RateLimiterTest.cpp:26-30`

  ```cpp
  26:     static void SetUpTestSuite() { shared_ = new RateLimiter(systemClock_, 5, 100ms); }
  27:     static void TearDownTestSuite() { delete shared_; }
  28:
  29:     static SystemClock systemClock_;
  30:     static RateLimiter* shared_;
  ```

  Lines 37, 41, 49, 52, and 92 change its state; lines 45, 51, and 60 read it.
- **Contract**: `src/RateLimiter.h:12` "Starts full": the starting state every row of the
  map assumes holds for a fresh object only. Rows B07, B11, B14, B18, B19, B24.
- **Risk**: no test controls the state it acts on. Under `--gtest_shuffle` or a filter,
  the outcome of each of the six depends on which ran before it: `ResetWorks` between
  line 41 and line 45 makes line 45 read 5, and a bucket drained by earlier tests makes
  line 37 or line 41 return `false` on a correct CUT.
- **Recommendation**: remove `SetUpTestSuite`, `TearDownTestSuite`, and both static
  members. Give each test its own `RateLimiter` on a `MockClock`, as a non-static fixture
  member or a local, and let each test arrange the token level it needs
  (`ISOLATION-02`).

### ISOLATION-02

- **Evidence**: `test/RateLimiterTest.cpp:45` `EXPECT_EQ(3, shared_->Available());` with
  no arrange: 3 is 5 minus the tokens taken at lines 37 and 41. Line 49
  `shared_->TryAcquire(3);` presumes exactly 3 are left. Line 60
  `EXPECT_GE(shared_->Available(), 1);` presumes the bucket was emptied at line 49.
- **Contract**: `src/RateLimiter.h:12` "Starts full" and `src/RateLimiter.h:16` "Takes
  `tokens` tokens". Rows B14, B18 (line 45), B11 (line 49), B19 (line 60).
- **Risk**: run alone, the limiter is full. Line 45 then compares 3 with 5 and fails;
  line 49 leaves 2 tokens, the loop runs, and line 52 fails; line 60 sees 5 and passes
  with no refill at all. Two tests fail and one passes for reasons unrelated to the CUT.
- **Recommendation**: arrange in each test. For line 45: on a fresh capacity-5 limiter
  take one token twice, then expect `Available()` of 3. The other two tests are rewritten
  under `VACUOUS-01` and `BENT-01`.

### NEGATIVE-01

- **Evidence**: no test in `test/RateLimiterTest.cpp` passes a `refillInterval` other
  than `100ms`; the only constructor rejection test is line 97, for capacity.
- **Contract**: `src/RateLimiter.h:13` "Throws std::invalid_argument when capacity < 1 or
  refillInterval <= 0." Row B05.
- **Risk**: mutant: the check at `src/RateLimiter.cpp:18-20` removed. Every test stays
  green, and an interval of zero then divides by zero in `Gained()`
  (`src/RateLimiter.cpp:49`).
- **Recommendation**: add a test that constructs with `0ms`, the first rejected value, and
  expects `std::invalid_argument`; add `-1ms` for the negative side.

### NEGATIVE-02

- **Evidence**: the `TryAcquire` arguments in the file are the default, 1, 3, 4, and 6
  (lines 37, 41, 49, 52, 67, 88); none is below 1.
- **Contract**: `src/RateLimiter.h:18` "Throws std::invalid_argument when tokens < 1 or
  tokens > capacity." Row B12.
- **Risk**: mutant: the check at `src/RateLimiter.cpp:24-26` removed. Every test stays
  green, and `TryAcquire(-1)` then adds a token to the bucket.
- **Recommendation**: add a test that calls `TryAcquire(0)`, the first rejected value, and
  expects `std::invalid_argument`; add `-1` for the negative side. Assert in the same
  tests that `Available()` is unchanged afterwards (row B16, `COVERAGE-05`).

### COVERAGE-01

- **Evidence**: no test calls `Available()` on a limiter before taking from it: lines 45,
  51, 60, and 73 all follow a `TryAcquire`.
- **Contract**: `src/RateLimiter.h:12` "Starts full." Row B01.
- **Risk**: no test is aimed at the starting level. A constructor that starts the bucket
  elsewhere shows only indirectly, through tests that carry `ISOLATION-02`.
- **Recommendation**: add a test that constructs a capacity-5 limiter and expects
  `Available()` of 5 before any other call.

### COVERAGE-02

- **Evidence**: every construction in the file uses capacity 5 or 0 and interval `100ms`
  (lines 26, 66, 79, 86, 97).
- **Contract**: `src/RateLimiter.h:13`: capacity 1 and `refillInterval` 1 ms are the last
  accepted values. Rows B02, B04.
- **Risk**: mutants: `capacity < 1` shifted to `capacity <= 1`, or `refillInterval <= 0`
  shifted to reject 1 ms. Both stay green.
- **Recommendation**: add a test with capacity 1: construction succeeds, `Available()` is
  1, `TryAcquire()` returns `true` and a second call returns `false`. Add a test with
  `1ms`: construction succeeds, and an emptied bucket shows `Available()` of 1 once the
  stubbed clock has advanced by 1 ms.

### COVERAGE-03

- **Evidence**: `test/RateLimiterTest.cpp:49` `shared_->TryAcquire(3);` and line 67
  `limiter.TryAcquire(4);` are arrange steps: neither result is asserted.
- **Contract**: `src/RateLimiter.h:16` "Takes `tokens` tokens and returns true." Row B08.
- **Risk**: no test names the multi-token take. A `TryAcquire(n)` that takes the wrong
  amount shows only indirectly, through a test that carries `ORACLE-01`.
- **Recommendation**: add a test that takes 2 from a fresh capacity-5 limiter and expects
  `true` and `Available()` of 3.

### COVERAGE-04

- **Evidence**: `test/RateLimiterTest.cpp:49` `shared_->TryAcquire(3);` is the only call
  that asks for exactly what is left, and it is an arrange step whose result is dropped.
  No test asks a full bucket for its whole capacity.
- **Contract**: `src/RateLimiter.h:16-17` "Returns false and takes nothing when fewer than
  `tokens` are available": a request equal to what is available succeeds. Rows B09
  (tokens equal to capacity on a full bucket) and B10 (tokens equal to what is left).
- **Risk**: mutant: `tokens > tokens_` at `src/RateLimiter.cpp:32` changed to
  `tokens >= tokens_`. No assertion is aimed at it.
- **Recommendation**: add a test that takes 5 from a fresh capacity-5 limiter and expects
  `true` with `Available()` of 0, and one that takes 2, then 3, expecting `true` for both
  and `Available()` of 0.

### COVERAGE-05

- **Evidence**: no test calls `TryAcquire` after stubbed time has advanced: the only
  advance of a controlled clock (line 69) is followed by `Available()` (line 73). No test
  reads the limiter after a throwing call.
- **Contract**: `src/RateLimiter.h:9` "gains one token per `refillInterval`" with
  `src/RateLimiter.h:16`: gained tokens can be taken. Row B15 (`documented`). Rows B16
  (state unchanged after a throw, `src/RateLimiter.cpp:24-26`) and B17 (a partial interval
  carries across a call, `src/RateLimiter.cpp:30`) are `inferred`: settle `CUT-03` before
  pinning B17.
- **Risk**: mutant: lines 28-30 of `src/RateLimiter.cpp` removed, so `TryAcquire` never
  credits gained tokens. Every test stays green, because refill is only ever observed
  through `Available()`. Mutant for B17: line 30 changed to restart the timeline at the
  current time. Also green.
- **Recommendation**: add a test that empties the bucket, advances the stubbed clock by
  100 ms, and expects `TryAcquire()` to return `true` and `Available()` to be 0 after it.
  For B17, once the owner confirms it: empty the bucket at time 0, expect `TryAcquire()`
  to succeed at 150 ms, and expect `Available()` of 1 at 200 ms. B16 belongs in the tests
  of `NEGATIVE-02`.

### COVERAGE-06

- **Evidence**: the only elapsed times in the file are a real 250 ms (line 57) and a
  stubbed 250 ms (line 68), both against a 100 ms interval and below capacity.
- **Contract**: `src/RateLimiter.h:21-22` "one is gained per full refillInterval elapsed,
  never exceeding capacity." Rows B20 (99 ms: nothing gained), B21 (100 ms: one gained),
  B22 (gain capped at capacity), B23 (sums beyond `int`: see `CUT-02`).
- **Risk**: mutants: the division at `src/RateLimiter.cpp:49` rounding up, or `std::min`
  removed at line 40 so that the count exceeds capacity. Both stay green: 250 ms is
  mid-interval and both tests stay below capacity.
- **Recommendation**: with a `MockClock`, empty a capacity-5 limiter at time 0 and assert
  `Available()` of 0 at 99 ms and 1 at 100 ms. Take one token, advance ten intervals, and
  assert 5; leave a full bucket idle for ten intervals and assert 5. Add the B23 case
  (capacity `INT_MAX`, one interval elapsed, expecting `INT_MAX`) once `CUT-02` is
  answered.

### COVERAGE-07

- **Evidence**: `test/RateLimiterTest.cpp:92` is the only call of `Reset` in the file.
- **Contract**: `src/RateLimiter.h:25` "Refills to capacity." Row B25 (on a full bucket or
  called twice: still capacity, `documented`). Row B26 (`Reset` restarts the refill
  timeline, `src/RateLimiter.cpp:45`) is `inferred`: settle `CUT-03` before pinning it.
- **Risk**: mutant for B25: `Reset` adds capacity instead of setting it. Green, and the
  cap in `Available()` hides the surplus until tokens are taken. Mutant for B26: line 45
  of `src/RateLimiter.cpp` removed. Also green.
- **Recommendation**: add a test that calls `Reset()` twice on a fresh capacity-5 limiter,
  expects `Available()` of 5, then takes 5 and expects `Available()` of 0. For B26, once
  confirmed: construct at time 0, call `Reset()` and take one token at 50 ms, and expect
  `Available()` of 4 at 100 ms and 5 at 150 ms.

### CUT-01

- **Evidence**: `src/RateLimiter.cpp:24-34`

  ```cpp
  24:     if (tokens < 1) {
  25:         throw std::invalid_argument("tokens must be at least 1");
  26:     }
  ...
  32:     if (tokens > tokens_) {
  33:         return false;
  34:     }
  ```

- **Contract**: `src/RateLimiter.h:18` "Throws std::invalid_argument when tokens < 1 or
  tokens > capacity." Row B13. Documentation outranks the implementation, so the throw is
  the contract.
- **Risk**: a caller asking for more than the bucket can ever hold gets `false`, the same
  answer as "not yet", and may retry forever where the documentation promises an error.
  The tests pin this behaviour (`BENT-02`).
- **Recommendation**: for the owner of `RateLimiter`: either reject `tokens > capacity_`
  alongside the existing check at line 24, or change the comment at
  `src/RateLimiter.h:18` to say that such a request returns `false`. `BENT-02` follows
  whichever is chosen.

### CUT-02

- **Evidence**: `src/RateLimiter.cpp:29`, `src/RateLimiter.cpp:40`,
  `src/RateLimiter.cpp:49`

  ```cpp
  29:     tokens_ = std::min(capacity_, tokens_ + gained);
  40:     return std::min(capacity_, tokens_ + Gained());
  49:     return static_cast<int>((clock_.Now() - lastRefill_) / refillInterval_);
  ```

- **Contract**: `src/RateLimiter.h:21-22` "one is gained per full refillInterval elapsed,
  never exceeding capacity", and `src/RateLimiter.h:13`, which accepts every capacity of
  1 or more. Row B23.
- **Risk**: `tokens_ + gained` is a signed `int` sum formed before the cap is applied.
  With capacity `INT_MAX`, a full bucket, and one interval elapsed, it overflows, which is
  undefined behaviour. Line 49 narrows a 64-bit interval count to `int`: a limiter with a
  1 ms interval left untouched for about 24.9 days exceeds `INT_MAX` intervals. No test
  goes near either case (`COVERAGE-06`).
- **Recommendation**: for the owner of `RateLimiter`: compute the gain in the 64-bit type
  of the division and clamp it to `capacity_ - tokens_` before narrowing.
- **Confirm**: ask the owner whether a capacity near `INT_MAX` and idle spans beyond
  2^31 intervals are supported inputs. If they are, a test on a `MockClock` (capacity
  `INT_MAX`, clock advanced by one interval, `Available()` expected to be `INT_MAX`) run
  under `-fsanitize=signed-integer-overflow` shows the overflow.

### DUPLICATE-01

- **Evidence**: `test/RateLimiterTest.cpp:37` `EXPECT_TRUE(shared_->TryAcquire());` and
  line 41 `EXPECT_TRUE(shared_->TryAcquire(1));`.
- **Contract**: `src/RateLimiter.h:19` `bool TryAcquire(int tokens = 1);`: the default
  argument is 1, so both calls are the same input. Row B07.
- **Risk**: one fault turns both tests red and neither adds a behaviour to the other.
- **Recommendation**: keep one test. If the default argument is worth its own case, keep
  the call without an argument and name it for that (`MAINTAIN-01`); delete the other.

### DUPLICATE-02

- **Evidence**: `test/RateLimiterTest.cpp:57` `std::this_thread::sleep_for(250ms);`
  against the 100 ms interval of line 26, and line 68 `const auto elapsed = 250ms;`
  against the 100 ms interval of line 66.
- **Contract**: `src/RateLimiter.h:21-22` "one is gained per full refillInterval elapsed,
  never exceeding capacity." Both tests sit in row B19; rows B20, B21, and B22 have none.
- **Risk**: two tests sample the same class (two full intervals and a half, below
  capacity) and none probes where the rule changes.
- **Recommendation**: keep one mid-range case and spend the other on the boundaries
  listed under `COVERAGE-06`.

### MAINTAIN-01

- **Evidence**: `test/RateLimiterTest.cpp:36` `TEST_F(RateLimiterTest, Test1) {` and
  line 91 `TEST_F(RateLimiterTest, ResetWorks) {`.
- **Contract**: the behaviours the two tests aim at: `src/RateLimiter.h:16` "Takes
  `tokens` tokens and returns true" (row B07) and `src/RateLimiter.h:25` "Refills to
  capacity" (row B24).
- **Risk**: a failure reported as `RateLimiterTest.Test1` or `RateLimiterTest.ResetWorks`
  does not say which behaviour broke.
- **Recommendation**: name member, condition, and outcome, for example
  `TryAcquireWithoutArgumentOnFullBucketTakesOneToken` and
  `ResetAfterAcquiringRefillsToCapacity`.

### CUT-03

- **Evidence**: `src/RateLimiter.h:21` "one is gained per full refillInterval elapsed"
  does not say elapsed since when. The implementation counts from the clock reading at
  construction (`src/RateLimiter.cpp:14`), advances by whole intervals on `TryAcquire`
  (`src/RateLimiter.cpp:30`), also while the bucket is full, and restarts at `Reset`
  (`src/RateLimiter.cpp:45`).
- **Contract**: rows B06, B17, and B26 are `inferred` from those three lines; no comment
  in `src/RateLimiter.h` states them.
- **Risk**: with a fixed grid of refill instants, a capacity-5 bucket emptied at 199 ms
  grants a sixth token at 200 ms: six tokens inside 1 ms. Whether that is intended decides
  what the tests for B06, B17, and B26 may pin.
- **Recommendation**: question for the owner of `RateLimiter`: are refill instants a fixed
  grid anchored at construction and `Reset()`, as implemented, or should a token taken
  from a full bucket take a whole `refillInterval` to return? The answer belongs in the
  header.

## Axes

| Axis | Result | Findings |
|---|---|---|
| ORACLE | findings | ORACLE-01 |
| ASSERT | findings | ASSERT-01 |
| VACUOUS | findings | VACUOUS-01, VACUOUS-02, VACUOUS-03 |
| BENT | findings | BENT-01, BENT-02 |
| FLAKY | findings | FLAKY-01, FLAKY-02 |
| ISOLATION | findings | ISOLATION-01, ISOLATION-02 |
| DUPLICATE | findings | DUPLICATE-01, DUPLICATE-02 |
| NEGATIVE | findings | NEGATIVE-01, NEGATIVE-02 |
| COVERAGE | findings | COVERAGE-01, COVERAGE-02, COVERAGE-03, COVERAGE-04, COVERAGE-05, COVERAGE-06, COVERAGE-07 |
| DOUBLE | findings | DOUBLE-01 |
| MAINTAIN | findings | MAINTAIN-01 |
| CUT | findings | CUT-01, CUT-02, CUT-03 |

## Contract map

| Row | Member | Kind | Behaviour | Source | Tests | Status | Findings |
|---|---|---|---|---|---|---|---|
| B01 | `RateLimiter(clock, capacity, refillInterval)` | happy | capacity of 1 or more and a positive interval: constructs and starts full, `Available()` equals capacity | documented | - | missing | COVERAGE-01 |
| B02 | `RateLimiter(clock, capacity, refillInterval)` | boundary | capacity 1, the last accepted value: constructs, `Available()` is 1 | documented | - | missing | COVERAGE-02 |
| B03 | `RateLimiter(clock, capacity, refillInterval)` | negative | capacity 0, the first rejected value: throws `std::invalid_argument` | documented | `RateLimiterTest.ConstructWithZeroCapacityThrowsInvalidArgument` | weak | VACUOUS-03 |
| B04 | `RateLimiter(clock, capacity, refillInterval)` | boundary | `refillInterval` 1 ms, the last accepted value: constructs, one token gained per millisecond | documented | - | missing | COVERAGE-02 |
| B05 | `RateLimiter(clock, capacity, refillInterval)` | negative | `refillInterval` 0, the first rejected value: throws `std::invalid_argument` | documented | - | missing | NEGATIVE-01 |
| B06 | `RateLimiter(clock, capacity, refillInterval)` | state | constructed while the clock reads a time other than zero: intervals are counted from that reading | inferred | `RateLimiterTest.ConstructReadsClock` | weak | DOUBLE-01, CUT-03 |
| B07 | `TryAcquire(tokens = 1)` | happy | one token (default argument or explicit 1) with at least one available: returns `true`, takes one | documented | `RateLimiterTest.Test1`, `RateLimiterTest.TryAcquireSingleTokenSucceeds` | weak | ASSERT-01, ISOLATION-01, DUPLICATE-01, MAINTAIN-01 |
| B08 | `TryAcquire(tokens = 1)` | happy | several tokens, fewer than are available: returns `true`, `Available()` drops by that number | documented | - | missing | COVERAGE-03 |
| B09 | `TryAcquire(tokens = 1)` | boundary | tokens equal to capacity on a full bucket, the last accepted value: returns `true`, `Available()` is 0 | documented | - | missing | COVERAGE-04 |
| B10 | `TryAcquire(tokens = 1)` | boundary | tokens equal to what is left in a partly drained bucket: returns `true`, `Available()` is 0 | documented | - | missing | COVERAGE-04 |
| B11 | `TryAcquire(tokens = 1)` | error | fewer than `tokens` available: returns `false`, `Available()` unchanged | documented | `RateLimiterTest.TryAcquireWhenEmptyReturnsFalse` | weak | VACUOUS-01, FLAKY-01, ISOLATION-01, ISOLATION-02 |
| B12 | `TryAcquire(tokens = 1)` | negative | tokens 0, the first rejected value: throws `std::invalid_argument` | documented | - | missing | NEGATIVE-02 |
| B13 | `TryAcquire(tokens = 1)` | negative | tokens equal to capacity plus 1, the first rejected value: throws `std::invalid_argument` | documented | `RateLimiterTest.TryAcquireMoreThanCapacityReturnsFalse` | weak | BENT-02, CUT-01 |
| B14 | `TryAcquire(tokens = 1)` | state | repeated calls accumulate: each call takes from what the previous one left | documented | `RateLimiterTest.AvailableAfterAcquiringReturnsRemainingTokens` | weak | FLAKY-01, ISOLATION-01, ISOLATION-02 |
| B15 | `TryAcquire(tokens = 1)` | state | empty bucket and one full interval elapsed: the gained token can be taken, returns `true` | documented | - | missing | COVERAGE-05 |
| B16 | `TryAcquire(tokens = 1)` | state | after a call that throws: `Available()` unchanged | inferred | - | missing | COVERAGE-05 |
| B17 | `TryAcquire(tokens = 1)` | state | a call during a partial interval: the part already elapsed still counts towards the next token | inferred | - | missing | COVERAGE-05, CUT-03 |
| B18 | `Available()` | happy | no interval elapsed since tokens were taken: returns capacity minus the tokens taken and takes nothing | documented | `RateLimiterTest.AvailableAfterAcquiringReturnsRemainingTokens` | weak | FLAKY-01, ISOLATION-01, ISOLATION-02 |
| B19 | `Available()` | happy | k full intervals elapsed, bucket more than k short of capacity: returns the tokens left plus k | documented | `RateLimiterTest.AvailableAfterTwoIntervalsReturnsTwo`, `RateLimiterTest.AvailableAfterElapsedTimeAddsOneTokenPerInterval` | weak | ORACLE-01, BENT-01, FLAKY-01, FLAKY-02, ISOLATION-01, ISOLATION-02, DUPLICATE-02 |
| B20 | `Available()` | boundary | 1 ms short of a full interval elapsed: nothing gained | documented | - | missing | COVERAGE-06 |
| B21 | `Available()` | boundary | exactly one interval elapsed: one token gained | documented | - | missing | COVERAGE-06 |
| B22 | `Available()` | boundary | the gain reaches or exceeds what is missing, or time passes on a full bucket: returns capacity | documented | - | missing | COVERAGE-06 |
| B23 | `Available()` | boundary | tokens plus gained intervals beyond the range of `int`: returns capacity | documented | - | missing | COVERAGE-06, CUT-02 |
| B24 | `Reset()` | happy | after tokens were taken: `Available()` equals capacity | documented | `RateLimiterTest.ResetWorks` | weak | VACUOUS-02, ISOLATION-01, MAINTAIN-01 |
| B25 | `Reset()` | state | on a full bucket, or called twice: `Available()` still equals capacity | documented | - | missing | COVERAGE-07 |
| B26 | `Reset()` | state | restarts the refill timeline: a partial interval elapsed before `Reset()` does not count towards the next token | inferred | - | missing | COVERAGE-07, CUT-03 |

## Unmapped tests

| Test | Location | Reason |
|---|---|---|
