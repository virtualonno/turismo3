# Race cadence, boost and lap records

The main simulation and rendering loop executes inside `gameObjectThread()`
([game_object.cpp](../../src/core/race/game_object.cpp)) on a 32,768-byte stack (`gameObjectStack`),
alternating active GS packet buffers with `1 - active`. Race timing runs on a 3,000-tick-per-second
clock (`raceTicksPerFrame = 50` at 60 Hz NTSC, `60` at 50 Hz PAL in
[car_physics.h](../../include/core/race/car_physics.h)). Frame submission, per-car time scaling
(boost), and replay advancement are three distinct clocks.

## Frame loop and boost time-scaling flow

```mermaid
flowchart TD
  A["gameObjectThread: controlRegistry.poll and flip buffer"] -->|object and poll true| B["currentGameObject update"]
  A -->|object and poll false| C["pglBeginFrame"]
  B --> C
  C --> D["Lock pool, draw, pglWaitForPaths, flush and unlock"]
  D --> E["pglEndFrame then swap color and depth surfaces"]
  E -->|no waiting game thread| F["pglSubmitFrame with argument 0"]
  G["battle2PSettings"] --> H["configureBattle: preset bytes"]
  H -->|limits| I["loadBattleGaps: percentages and tens of metres"]
  I -->|boost settings| J["GapCompensation::gain used by compensateCar"]
  J -->|stored factor| K["updateCarStep: divide by raceFramesPerSecond"]
```

Notice that `controlRegistry.poll()` can suppress `currentGameObject` update while still executing
`pglBeginFrame()`, drawing, waiting for all DMA paths (`pglWaitForPaths()`), flushing, swapping
color/depth buffers and calling `pglSubmitFrame()` (when no game thread is blocked waiting).

## Boost presets and multi-car chaining

`battle2PSettings()` ([dynamics_conductor_battle_2p.cpp](../../src/core/race/dynamics_conductor_battle_2p.cpp))
and `configureBattle()` ([battle_assist.cpp](../../src/core/race/battle_assist.cpp)) load two boost
presets into `loadBattleGaps()` ([gap_compensation.cpp](../../src/core/race/gap_compensation.cpp)),
scaling distances in tens of metres and boosts as percentages:

- **Preset 1 (low):** ramps linearly from 20 m to 1,000 m up to `+15%` (factor `1.15`).
- **Preset 2 (high):** ramps linearly from 10 m to 200 m up to `+20%` (factor `1.20`). Japan maps
  every nonzero split-screen boost option to preset 2.

`compensateCar()` skips finished cars and cars with pit bit `0x10` set. Otherwise
`GapCompensation::gain()` evaluates the trailing distance and stores the time-step factor consumed
by `updateCarStep()` (`factor / raceFramesPerSecond`). With more than two cars, factors chain by
multiplying down the field: Europe caps the chained factor at `sharedBoostCap = 1.3` **before**
multiplying by the settings scale, North America caps link battles at `1 + preset`, and Japan has
no cap.

## Boost curves, timed-race expiry, and lap notices

### Boost factor and per-frame time step

Take a trailing car on the same lap, not finished, pit bit `0x10` clear, both scale inputs `1.0`,
and gap `510` m behind the leader:

- **Preset 1:** `(510 - 20) / (1000 - 20) = 490 / 980 = 0.5`, yielding boost factor
  `1 + 0.5 * 0.15 = 1.075`. At 60 Hz NTSC, `updateCarStep()` produces `1.075 / 60 ≈ 0.017917` s.
- **Preset 2 (or Japan nonzero split-screen):** `510 m >= 200 m` saturates at `1.20`, producing
  `1.20 / 60 = 0.020` s at 60 Hz.
- **Multi-car chain cap:** two chained factors of `1.2` multiply to `1.44`. Europe clamps that
  intermediate product to `1.3` before applying any settings multiplier.

### Timed-race expiration and lap notice forwarding

In `finishRaceLap()` ([pit_events.cpp](../../src/core/race/pit_events.cpp)), a 2-minute race
limit equals `2 * 60000 = 120,000` ms:

- Passing `time = 120,000` marks the timed session expired; `119,999` alone does not.
- `finishRaceLap()` forwards both its total-time and lap-time arguments to `sendLapNotice()`
  ([timing_time_diff.cpp](../../src/core/hud/timing_time_diff.cpp)), which records the latter. Inside
  `sendLapNotice()`, `improveTime()` executes ahead of Europe's early return for suppressed lap
  records, and `record == true` still appends a lap entry even for an invalid lap while gating
  best-lap and finish processing on lap validity (see [race notices](../history.md#race-notices)).

Proof: `src/core/race/game_object.cpp`, `gameObjectThread()`, `gameObjectStack`; `include/core/race/car_physics.h`, `raceTicksPerFrame`, `raceFramesPerSecond`, `sharedBoostCap`; `src/core/race/dynamics_conductor_battle_2p.cpp`, `battle2PSettings()`; `src/core/race/battle_assist.cpp`, `configureBattle()`; `src/core/race/gap_compensation.cpp`, `loadBattleGaps()`, `GapCompensation::gain()`, `compensateCar()`, `updateCarStep()`; `src/core/race/pit_events.cpp`, `finishRaceLap()`; `src/core/hud/timing_time_diff.cpp`, `sendLapNotice()`.
