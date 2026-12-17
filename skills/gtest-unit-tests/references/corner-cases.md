# Corner-case checklist

Walk this list for **every public method**. For each item either write a test or note
`n/a: <reason>` in the plan. The categories are keyed by parameter type, return type, and
class role.

Derive every input set from the contract in two passes:

- **Partition**: split each parameter's domain into equivalence classes (each valid range,
  each distinct kind of invalid input) and take one representative per class, a typical
  mid-range value included. Limits alone are not input diversity.
- **Boundary**: at every edge between two classes test both neighbours, the last accepted
  value and the first rejected one. A limit probed from one side only is not covered.

Inputs that share one expectation become rows of a single `TEST_P` table.

## Any method

- Called on a freshly constructed object (default state).
- Called twice in a row (idempotency or accumulation — which one is the contract?).
- Called after a failed call: state matches the documented guarantee (strong → unchanged,
  basic → still usable).
- Called on a `const` object when the method is `const` (compiles & same result).
- Two preconditions violated at once: which error is reported, when the contract ranks them.
- Inverse pairs (add/remove, push/pop, encode/decode) restore the starting observable state.

## Integers / sizes / indices

- `min - 1`, `min`, `min + 1` and `max - 1`, `max`, `max + 1` for every documented limit;
  `0` and `1` for counts and capacities.
- Negative values when the type is signed but the domain is non-negative.
- `std::numeric_limits<T>::max()` / `min()` wherever arithmetic could overflow: sums,
  products, and counters accumulated across calls; unsigned wrap below `0`; narrowing
  conversions (`size_t` → `int`).
- Index exactly at `size()` and at `size() - 1`.

## Floating point

- `0.0`, `-0.0`, very small (`1e-300`), very large, `NaN`, `±infinity`.

## Enums / flags / bool

- Every enumerator, plus a value outside them (`static_cast<E>(last + 1)`) when the method
  switches on it.
- Bit flags: none, each alone, all, and any contradictory pair.
- Each `bool` parameter in both states.

## Strings / string_view

- Empty string.
- Single character.
- Leading/trailing/embedded whitespace if the method trims or parses.
- Non-ASCII / multi-byte UTF-8 if the method counts, slices, or upper/lower-cases.
- Embedded `'\0'` if the method could stop at a terminator.
- Very long string (e.g. 10 000 chars) only if length is part of the contract.

## Containers / ranges / spans / buffers

- Empty.
- Exactly one element.
- Duplicates when uniqueness matters.
- Already sorted / reverse sorted / all-equal when ordering matters.
- Input aliasing output (same container passed as source and destination) if the signature
  allows it.
- Pointer + length buffers: (`nullptr`, 0), (valid pointer, 0), (`nullptr`, n > 0); a length
  exactly at, and one past, the destination's capacity.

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

## Time / durations (through an injected clock)

- Zero and negative durations or timeouts.
- One tick before the deadline, exactly at it, one tick after.

## State machines / lifecycle

- Every valid transition from every state.
- Every *invalid* transition from every state (e.g. `Stop` before `Start`).
- Re-entry into the initial state after a full cycle.
- Destruction while in each non-initial state (no leaks/hangs — at least compiles and runs).

## Exceptions and error reporting

- Each `throw` site in the implementation has a test that reaches it.
- Exception type is the most specific one documented.
- `noexcept` methods are never tested with `EXPECT_THROW`.
- Termination (`abort`, `std::terminate`, a contract `assert`) is tested with `EXPECT_DEATH`
  in a `<ClassName>DeathTest` suite only when termination is the documented contract; keep
  these few, each one forks. Undefined behaviour on a violated precondition is `n/a`.

## Concurrency (only if the class claims thread safety)

- Do not write real multi-threaded tests in a unit file unless asked; instead verify the
  synchronous contract and report "thread-safety not covered by unit tests".

## Resource management

- Object owning a dependency via `unique_ptr`: destruction releases it (observable through a
  mock destructor hook only if the project already has one; otherwise `n/a`).
- Copy/move semantics, when the class is copyable/movable: copies are independent; the
  moved-to object behaves as the source did; the moved-from object is at least destructible.
