# Constructs the original's bytes need

The original's code has constructs that plain C would not write: a local it declares and never uses, two arms of a test that are the same, a jump where no loop compiles alike. Each one below is in the source because the original's bytes need it; the first list says what each is and why, the second keeps the few whose cause is not established.

2 constructs in 1 routines: 2 whose cause is established and 0 whose cause is not.

## What the original has, and why

A statement or declaration that leaves no instruction of its own but decides which registers hold the routine's values or the order of its instructions. (2)

- `src/core/race/race_entry.cpp`, `updateRaceEntrySound`: `split && splitPlacement` (2 places)
  The splitPlacement guard is required for the original 1296-byte stack frame and both post-projection split branches in updateRaceEntrySound.
