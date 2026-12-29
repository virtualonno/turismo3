# Replay images, camera distance and logger channels

Replay restoration, camera shot distance and data-logger channel counting operate on distinct
in-memory structures. Copying a `CarReplayImage` copies embedded EE pointer values, so restoration
must preserve live header pointers and redirect all parameter curve tables to local storage before
physics resumes. These in-memory structures are separate from serialized memory-card replay files.

## Replay restoration and camera distance flow

```mermaid
flowchart TD
  A["restoreCarReplay: saveRaceHeader, four words"] --> B["Assign CarReplayImage"]
  B --> C["restoreRaceHeader restores live words"]
  C --> D["rebindCarParamsTables: engine and three steering curves"]
  D --> E["Six tire surfaces with five curves each, two aero tables"]
  E --> F["DriverLine::bind with live conductor and car"]
  G["LapShot::configure: store lap, duration 30 s, delay 3 s"] -->|lap field| H["shotDistance"]
  H -->|negative lap| I["Return progress total"]
  H -->|nonnegative lap| J["Return distance plus lap times course length"]
```

`restoreCarReplay()` ([replay_events.cpp](../../src/core/race/replay_events.cpp)) saves four live
header words via `saveRaceHeader()`, copies the `CarReplayImage` struct, restores those four words
via `restoreRaceHeader()`, calls `rebindCarParamsTables()`, and rebinds `DriverLine::bind()` to
the active conductor and car.

`rebindCarParamsTables()` redirects `1 + 3 + 6 * 5 + 2 = 36` pairs of interpolation curve pointers
inside the copied car:

| Parameter group | Curve pairs rebound | Notes |
| --- | ---: | --- |
| Engine torque curve | 1 | Rebound to local engine arrays |
| Steering curves | 3 | Rebound to local steering arrays |
| Tire surface tables (6 surfaces × 5 curves) | 30 | Resistance and grip share one force-abscissa array |
| Aerodynamic tables | 2 | Front and rear tables |
| **Total** | **36** | All redirected to the destination car instance |

## Camera shot distances, fractional replay steps, and logger limits

### Camera shot distance and regional duration

`LapShot::configure()` ([shake_camera.cpp](../../src/core/camera/shake_camera.cpp)) stores the
target lap, a 30 s duration (`30 * raceFramesPerSecond`: 1,500 frames in 50 Hz PAL or 1,800 frames
in 60 Hz NTSC) and a 3 s delay. Given course length `1,000`, current lap distance `25` and
cumulative progress `3,025`:

- `lap = -1` (negative): `shotDistance()` returns cumulative progress `3,025`.
- `lap = 2` (nonnegative): `shotDistance()` returns `25 + 2 * 1000 = 2,025`.

### Fractional replay stepping

`updateReplayCars()` subtracts `stepsPerFrame` from every car's `timeOffset` and considers a car
due only when its offset becomes strictly negative (`< 0.0f`; zero is not due). With two offsets
`[0.5, 0.75]` and `stepsPerFrame = 0.5`:

1. Call 1 produces `[0.0, 0.25]`: the replay clock and pair history advance, while neither car
   triggers `updateCarFrame()`.
2. Call 2 produces `[−0.5, −0.25]`, adds `1.0` to each negative result to yield `[0.5, 0.75]`,
   and runs the simulation step.

A single due car suffices to enter the group loop; `skipFirst` shifts the loop's starting car
index without changing the initial due scan (see
[replay clock advance without stepping](../findings.md#a-replay-can-advance-its-clock-without-stepping-any-car)).

### Data-logger channel lap limit

`replayLapCount()` ([logger_graph.cpp](../../src/core/menu/logger_graph.cpp)) caps both channel
scans at `secondChannelState + 1`. Japan returns channel 0's lap count directly. Outside Japan,
the minimum calculation ignores zero counts, so if both channels hold 0 valid laps, the initial
limit survives: with limit `4` and channel counts `(0, 0)`, Japan returns `0` while North America
and Europe return `4`. Regional logger grid spacing (`25.145937f` / `100.58375f` m in US vs
25 / 100 m elsewhere) is tabulated in [regional behavior](../history.md#data-logger).

Proof: `src/core/race/replay_events.cpp`, `restoreCarReplay()`, `saveRaceHeader()`, `copyRaceHeader()`, `restoreRaceHeader()`, `rebindCarParamsTables()`; `src/core/camera/shake_camera.cpp`, `LapShot::configure()`, `shotDistance()`; `include/core/race/car_physics.h`, `raceFramesPerSecond`; `src/core/menu/logger_graph.cpp`, `replayLapCount()`; `src/core/race/wheel_grip.cpp`, `updateCarFrame()`; `src/core/race/conductor.cpp`, `updateReplayCars()`.
