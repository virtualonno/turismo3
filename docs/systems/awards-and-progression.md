# Award models, garage limits and championship draws

Post-race prize presentation sizes one shared model buffer from the **largest** single candidate
set across pending award events, validates garage capacity against `GARAGE_CAPACITY = 200`, and
resolves regional car substitutions and paint indices before launching the award page
([car_get_control.cpp](../../src/core/rewards/car_get_control.cpp),
[car_get_control.h](../../src/core/rewards/car_get_control.h)). Trophy selection and credit
roll-up operate independently in [trophy_item.cpp](../../src/core/rewards/trophy_item.cpp) and
[prize_counter.cpp](../../src/core/rewards/prize_counter.cpp).

## Memory sizing and award admission constants

| Constant | Value | Owner |
| --- | ---: | --- |
| `MAX_AWARD_CARS` | 4 | `src/core/rewards/car_get_control.h` |
| `CAR_BLOCK_SIZE` | `0xc8000` (819,200 bytes per slot) | `src/core/rewards/car_get_control.cpp` |
| `PRIZE_IMAGE_SIZE` | `0x19000` (102,400 bytes) | `src/core/rewards/car_get_control.cpp` |
| `PAGE_HEAP_SIZE` | `0x80000` (524,288 bytes) | `src/core/rewards/car_get_control.cpp` |
| `GARAGE_CAPACITY` | 200 cars | `src/core/rewards/car_get_control.cpp` |

## Award sequence flow

```mermaid
flowchart TD
  A["playRaceEndingTrigger: collectAwards"] --> B["Scan eventCount for maximum"]
  B -->|outside 1 through 4| C["Return 0"]
  B -->|accepted| D["memalign 64: maximum times 0xc8000 plus 0x19000"]
  D -->|success| E["Allocate 0x80000 page heap"]
  E -->|failure| F["Free model memory and return 0"]
  E -->|success| G["Read menu/prize_get.img then test garageCarCount"]
  G -->|at least 200| H["launchNotCarGet then continue"]
  G -->|room and accepted reason| I["loadAwardCar: code, model block and color"]
```

Memory allocation and loading `menu/prize_get.img` run **before** per-award garage capacity
checks. If any event reports a candidate count outside `1..4`, `playRaceEndingTrigger()` returns
`0` immediately without allocating. If the page heap allocation fails after the model buffer
succeeds, the model buffer is freed before returning `0`.

## Staging budgets, paint wrapping, and trophy scaling

### Bank sizing and garage ceiling

- Given two pending award events offering candidate sets of `2` and `4` cars, the scanner takes
  `maximum = 4` (not the sum `6`), allocating `4 * 0xc8000 + 0x19000 = 0x339000` (3,379,200)
  bytes on a 64-byte boundary plus `0x80000` (524,288) bytes for the page heap, totaling
  `0x3b9000` (3,903,488) bytes before allocator overhead.
- Any event with `5` candidates exceeds `MAX_AWARD_CARS = 4` and triggers the early return `0`.
- A garage with `199` cars passes the `garageCarCount < 200` check; a garage with `200` cars
  branches to `launchNotCarGet()` before any paint or prize draw executes.

### Regional substitution paint discard and overflow wrap

Outside Japan, `regionalCarCode()` ([car_database_open.cpp](../../src/core/garage/car_database_open.cpp))
matches eight substitution rows covering six car codes (`RegionalCarName::match()`). When an
award car is substituted (change flag 1), `playRaceEndingTrigger()` leaves its paint index at
`~0U`, causing `loadAwardCar()` to draw a random paint slot via `int(count * draw + 0.5)` and
wrap any result `>= count` to `0`. With `4` paint slots and draw `0.875`, `int(4 * 0.875 + 0.5) = 4`,
wrapping to slot `0` rather than `3` (see
[prize paint discard](../findings/rng-and-prize-cars.md#replacing-a-prize-car-can-discard-its-specified-paint)).

### Championship trophy weights and prize counter ceiling

1. **Random trophy weights (`TrophySelection::selectRandom()`):** unsigned indices `0–9` select
   directly. Otherwise `trophyWeightTable` starts at base sum `2,258`, and
   `TrophyWeight::weightAt()` adds `165.333 * completion^3` uniformly to every row (at `0.5`
   completion, `+20.666625` per row, raising `champ_06` from `1 / 2,258` to
   `21.666625 / 2,464.66625`), breaking cumulative ties with `>=` in favor of the earlier row (see
   [cubic trophy weight](../findings/rng-and-prize-cars.md#championship-completion-adds-the-same-cubic-weight-to-every-random-trophy)).
2. **Credit roll-up (`PrizeCounter::update()`):** `setScale(4)` clamps scale to `3`. After
   `START_FRAMES` (`90` NTSC / `75` PAL; entering `Running` on call `92` / `77` if target is not
   already met), `TOP_SPEED = 142345.13f` clamps speed **before** multiplying by scale, giving up
   to `427,035.39` per frame at scale `3` (see
   [prize counter speed ceiling](../findings/rng-and-prize-cars.md#the-prize-counters-speed-ceiling-is-applied-before-its-scale)).

Proof: `src/core/rewards/car_get_control.cpp`, `playRaceEndingTrigger()`, `loadAwardCar()`, `GARAGE_CAPACITY`, `CAR_BLOCK_SIZE`, `PRIZE_IMAGE_SIZE`, `PAGE_HEAP_SIZE`; `src/core/rewards/car_get_control.h`, `MAX_AWARD_CARS`; `src/core/garage/car_database_open.cpp`, `RegionalCarName::match()`, `regionalCarCode()`; `src/core/rewards/trophy_item.cpp`, `TrophySelection::selectRandom()`, `sumTrophyWeights()`, `TrophyWeight::weightAt()`, `trophyWeightTable`; `src/core/rewards/prize_counter.cpp`, `PrizeCounter::PrizeCounter()`, `PrizeCounter::update()`, `PrizeCounter::setScale()`, `START_FRAMES`, `TOP_SPEED`.
