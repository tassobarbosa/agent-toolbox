# Contract map

The contract is everything the CUT promises its callers. The contract map lists it one
behaviour per row; the audit measures the tests against the rows.

## Sources, by authority

1. **Documentation**: doc comments on the class and its members, and any specification the
   code cites.
2. **Declarations**: signatures, parameter and return types, nullability, declared errors,
   qualifiers, annotations, and names.
3. **Enforcement**: argument checks, assertions, and errors raised by the implementation.
4. **The remaining implementation**: what the code evidently intends.

Each row records the highest source that states it: `documented` (1 or 2), `enforced` (3),
or `inferred` (4).

- Two sources disagree: the higher one is the contract, and the disagreement is a
  `suspected-bug` finding on the `CUT` axis.
- No source handles an input the signature admits (an absent value the code would
  dereference, a size nothing limits): the row's status is `unspecified` and the silence
  is a `contract-gap` finding.
- The sources leave a behaviour open to two readings: the rows keep their source, and the
  ambiguity is a `contract-gap` finding.

A `contract-gap` finding states the question; the answer is the owner's.

## Rows

For each public member (constructors, methods, operators, properties) one row per
behaviour, numbered `B01`, `B02`, … in declaration order:

| Kind | One row for each |
|---|---|
| `happy` | equivalence class of valid input, and each documented mode or branch |
| `boundary` | limit of the valid domain: the last accepted value on each side |
| `error` | failure signalled for valid input: a dependency fails, nothing is found, a resource runs out |
| `negative` | way a caller can break the contract: an argument outside the domain (the first rejected value at each limit), a call in a state that forbids it |
| `state` | effect on later calls: a transition, a repeated call (idempotent or accumulating), the state guaranteed after a failed call |
| `interaction` | call on a dependency that the contract requires or forbids: made, not made, arguments, order |

Word each behaviour as condition and outcome: "`Add` when full with a new id: throws
`CapacityExceeded`, count unchanged". A `negative` row stands for one broken rule, worded
at its first rejected value; inputs further out that break the same rule belong to it.

## Checklist

Apply each entry to every parameter, return value, and dependency of every public member.
An entry that applies yields a row, unless a row already states that behaviour.

| For | Rows to look for |
|---|---|
| Any member | first call on a fresh object; called twice; called after a failed call; inverse pairs (add/remove, open/close) restoring the starting state |
| Numbers, sizes, indices | each documented limit from both sides; zero, one, negative; the type's extremes where arithmetic could overflow; index at the size and just below it |
| Floating point | zero, negative zero, NaN, infinities; the precision the contract states |
| Booleans, enums, flags | every value; a value outside the enumeration when the type admits one; contradictory flag pairs |
| Strings | empty; whitespace when parsed or trimmed; non-ASCII when counted, sliced, or case-mapped; the length limit when one exists |
| Collections, buffers | empty; one element; duplicates when uniqueness matters; order when ordering matters; exactly at capacity |
| Nullable, optional, result types | absent input; the present result and the absent one |
| Callbacks | invoked, and with which arguments; not invoked; a callback that fails |
| Dependencies | returns failure, returns nothing, raises; left untouched when a precondition fails; call count and order when the contract fixes them |
| Time | zero and negative durations; just before a deadline, at it, just after |
| Lifecycle | every valid transition; every invalid transition; use after close |
| Concurrency | what the class documents as thread-safe, and nothing more |

## Row status

Set in phase 5, once the findings are rated:

| Status | Meaning |
|---|---|
| `covered` | at least one test on the row carries no `critical` or `major` finding |
| `weak` | tested, but every test on the row carries a `critical` or `major` finding |
| `missing` | no test |
| `unspecified` | the contract is silent: see the row's `contract-gap` finding |
| `untestable` | the public API gives no way to drive or observe it: see the row's `CUT` finding |
