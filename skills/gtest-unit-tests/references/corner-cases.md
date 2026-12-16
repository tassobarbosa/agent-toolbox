# Corner-case checklist

Walk this list for **every public method**. For each item either write a test or note
`n/a` in the plan. The categories are keyed by parameter type, return type, and class role.

## Any method

- Called on a freshly constructed object (default state).
- Called twice in a row (idempotency or accumulation — which one is the contract?).
- Called after a failed call (object still usable? state unchanged?).
- Called on a `const` object when the method is `const` (compiles & same result).
- Called after move-construction/move-assignment of the SUT if the class is movable
  (moved-to object behaves; moved-from object is at least destructible).

## Integers / sizes / indices

- `0`, `1`, `max - 1`, `max`, `max + 1` for any capacity/limit.
- Negative values when the type is signed but the domain is non-negative.
- `std::numeric_limits<T>::max()` / `min()` for arithmetic that could overflow.
- Index exactly at `size()` and at `size() - 1`.

## Floating point

- `0.0`, `-0.0`, very small (`1e-300`), very large, `NaN`, `±infinity`.
- Results compared with `EXPECT_DOUBLE_EQ` / `EXPECT_NEAR`, never `EXPECT_EQ`.

## Strings / string_view

- Empty string.
- Single character.
- Leading/trailing/embedded whitespace if the method trims or parses.
- Non-ASCII / multi-byte UTF-8 if the method counts, slices, or upper/lower-cases.
- Embedded `'\0'` if the method could stop at a terminator.
- Very long string (e.g. 10 000 chars) only if length is part of the contract.

## Containers / ranges / spans

- Empty.
- Exactly one element.
- Duplicates when uniqueness matters.
- Already sorted / reverse sorted / all-equal when ordering matters.
- Input aliasing output (same container passed as source and destination) if the signature
  allows it.

## Pointers / references / optional / expected

- `nullptr` for raw pointer parameters: documented behaviour? If undocumented, ask or flag.
- Empty `std::optional` / error `std::expected` inputs.
- Return: `has_value()` true and false branches each have a test.

## Callbacks / std::function

- Callback invoked with the right arguments.
- Callback not invoked when the condition is not met.
- Callback that throws: is the exception propagated or swallowed? (contract)
- Empty `std::function` passed if allowed.

## Dependencies (mocks)

- Dependency returns a failure/empty/throws → method reacts per contract.
- Dependency is not called when a precondition fails (fail fast).
- Dependency is called exactly once when the contract says "exactly once".
- Order of calls across two dependencies when order is specified (`InSequence`).

## State machines / lifecycle

- Every valid transition from every state.
- Every *invalid* transition from every state (e.g. `Stop` before `Start`).
- Re-entry into the initial state after a full cycle.
- Destruction while in each non-initial state (no leaks/hangs — at least compiles and runs).

## Exceptions and error reporting

- Each `throw` site in the implementation has a test that reaches it.
- Exception type is the most specific one documented.
- State after the exception matches the guarantee (basic/strong/nothrow).
- `noexcept` methods are never tested with `EXPECT_THROW`.

## Concurrency (only if the class claims thread safety)

- Do not write real multi-threaded tests in a unit file unless asked; instead verify the
  synchronous contract and report "thread-safety not covered by unit tests".

## Resource management

- Object owning a dependency via `unique_ptr`: destruction releases it (observable through a
  mock destructor hook only if the project already has one; otherwise `n/a`).
- Copy/move semantics: copies are independent; moved-from object is valid-but-unspecified.
