# Engine setup, drag and torque delivery

Vehicle propulsion separates load-time parameter normalization (`CarParamsSub::configure()` in
[car_params_setup.cpp](../../src/core/race/car_params_setup.cpp)) from per-frame torque,
turbocharger, rev-limiter, power-cap and differential evaluation (`updateCarFrame()` in
[wheel_grip.cpp](../../src/core/race/wheel_grip.cpp),
[engine_params.cpp](../../src/core/race/engine_params.cpp),
[engine_correction.cpp](../../src/core/race/engine_correction.cpp),
[turbo_throttle.cpp](../../src/core/race/turbo_throttle.cpp) and
[drive_distribution.cpp](../../src/core/race/drive_distribution.cpp)). Angular speed (rad/s),
integer rpm and forward road speed (m/s or km/h) are separate quantities converted explicitly at
each boundary.

## Parameter conversion and torque pipeline

```mermaid
flowchart TD
  A["CarParamsSub::configure: axle millimetres times 0.001"] --> B["Reverse two aero tables: force divided by 200"]
  B --> C["Compute dragCoeff from area and both lift entries"]
  D["updateCarFrame"] --> E["EngineParams::torque: evaluate curve"]
  E --> F["EngineCorrection::factor: engine factor times oil factor"]
  G["updateTurboThrottle: two response channels"] --> H["CarPhysics::throttleTorque: revCut hysteresis 500 rpm"]
  H --> I["EngineParams::limitTorque: compare torque times speed"]
```

During setup, `CarParamsSub::configure()` converts axle geometry from millimetres to metres
(`* 0.001f`), reverses both aerodynamic curve tables while dividing raw force by 200, and derives
the aerodynamic drag coefficient from frontal area, drag percentage and front/rear lift
percentages. During each frame, `EngineParams::torque()` samples the torque curve,
`EngineCorrection::factor()` multiplies engine wear and oil condition factors,
`updateTurboThrottle()` advances the two turbo response channels configured by
`CarEngineSpec::configureBoost()`, `CarPhysics::throttleTorque()` applies throttle and rev-cut
hysteresis, `EngineParams::limitTorque()` enforces any active power ceiling, and
`scaleWheelForces()` distributes torque across driven wheels by `TransmissionParams::diffType`.

## Aero curves, rev-limiter hysteresis, and yaw differentials

### Aero table reversal and zero drag-area fallback

1. **Aero curve reversal:** given two raw `(angle, force)` pairs `(128, 100)` and `(96, 200)`,
   `CarParamsSub::configure()` writes the first pair into index 1 with angle `0` and force
   `100 / 200 = 0.5`, and writes the second pair into index 0 with angle
   `(128 - 96) * 0.06981317 / 32 = 0.06981317` rad and force `200 / 200 = 1.0`.
2. **Drag area fallback:** when `CarEngineSpec::dragAreaRaw == 0`, the setup substitutes
   `width * height * draftRange * 0.5`. With width `2`, height `1.5`, `draftRange = 1`,
   `dragPercent = 40%` and lift percentages `10%` and `20%`, the geometric area is `1.5` and
   `dragCoeff = 1.5 * 0.4 + (0.15 + 0.30) * 0.1 = 0.645`. Providing `dragAreaRaw = 10,000`
   instead gives area `0.5` and `dragCoeff = 0.215` (see
   [zero drag-area fallback](../findings.md#a-zero-drag-area-field-selects-a-geometric-estimate-rather-than-zero-drag)).

### Rev-limiter hysteresis and power cap

- **Rev cut (`CarPhysics::throttleTorque()`):** latches when `engineRpm >= revLimit` and releases
  only when `engineRpm < revLimit - 500`. At an 8,000 rpm limit, 8,000 latches cut, 7,500 keeps
  it latched and 7,499 clears it. With drive torque 100, drag torque 10 and full throttle 1, output
  is `−10` while cut and `1 * (100 + 10) - 10 = 100` once cleared (see
  [rev-limiter 500 rpm band](../findings.md#the-limiter-keeps-cutting-at-exactly-500-rpm-below-the-threshold)).
- **Power cap (`EngineParams::limitTorque()`):** independently of rev cut, with maximum power
  `100`, loss `0.2` and angular speed `10`, torque `8` yields power `80 < 100` and passes through
  unchanged, whereas torque `10` reaches power `100` and clamps to `100 * (1 - 0.2 / 2) / 10 = 9`.

### Non-conservative yaw differential (types 6 and 7)

In `scaleWheelForces()` for `diffType` 6 or 7 inside the 10–180 km/h speed window,
`|control| * 3.8197186f` clamps at `1.0`. With saturated positive control and `diffInitial = 16`,
transfer magnitude is `16`. For equal wheel speeds of `8`, the biased target speed is
`8 + 8 / 8 = 9`: the right wheel gains `16 * 0.4375 = 7` while the left wheel loses
`16 * 0.5625 = 9`, removing `2` units from the combined axle force. Equal right wheel speed and
target leaves both wheels unmodified (see
[differential types 6 and 7](../findings.md#differential-types-6-and-7-remove-more-than-they-redistribute)).

Proof: `src/core/race/car_params_setup.cpp`, `CarParamsSub::configure()`; `src/core/race/wheel_grip.cpp`, `updateCarFrame()`; `src/core/race/engine_params.cpp`, `EngineParams::torque()`, `EngineParams::limitTorque()`, `CarEngineSpec::configureBoost()`; `src/core/race/engine_correction.cpp`, `EngineCorrection::factor()`; `src/core/race/turbo_throttle.cpp`, `updateTurboThrottle()`, `CarPhysics::throttleTorque()`; `src/core/race/drive_distribution.cpp`, `scaleWheelForces()`.
