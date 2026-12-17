# Example report (what the report phase of the skill produces)

## Files

- created `test/InventoryTest.cpp`
- created `test/utils/MockStorage.h`
- modified `test/CMakeLists.txt` (added `add_unit_test(InventoryTest InventoryTest.cpp)`)

## Test matrix

| Behaviour | Status |
|---|---|
| Construct: zero capacity throws `invalid_argument` | covered |
| Construct: positive capacity starts empty | covered |
| Add: valid item increments count / is findable | covered |
| Add: empty name throws, count unchanged | covered |
| Add: quantity 0 / -1 / INT_MIN throws | covered (param) |
| Add: duplicate id merges quantity, count unchanged | covered |
| Add: when full with new id throws `CapacityExceeded`, count unchanged | covered |
| Add: when full with existing id merges | covered |
| Remove: known id → true, not findable, others intact | covered |
| Remove: unknown id → false, count unchanged | covered |
| Find: empty / unknown id → nullopt | covered |
| Save: empty → 0 and storage untouched | covered |
| Save: writes each item once, returns count, flushes after writes | covered |
| Save: write failure counted correctly, still flushes | covered |
| Load: found → returned and added; missing → nullopt, count unchanged | covered |
| Load: when full and found throws `CapacityExceeded` | covered |
| IsFull: boundary at capacity and capacity−1 for 1/2/64 | covered (param) |
| Thread safety | n/a: class makes no thread-safety claim |

## Build / run

- `cmake --build build --target InventoryTest`: OK, 0 warnings
- `ctest -R Inventory`: 42 passed, 0 failed
- `InventoryTest --gtest_shuffle --gtest_repeat=3`: 3/3 passed

## Ambiguities

- Load when full and the item is found: it throws, but is the item lost or is storage
  unchanged? The contract does not say; behaviour is "throws before mutation" by evidence,
  flagged for the owner.

## Suspected bugs

None.

## Suggestions (not applied)

- `Inventory::Load` documents "throws when full" but not whether `Find` on the partially
  loaded id is affected; documenting the strong guarantee would let the ambiguity be tested.
