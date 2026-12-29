# Springs, tires and grip

Each car stores four `WheelState` records mapped onto two axles by shifting the wheel index right
one bit (`wheel >> 1`). Vertical wheel load comes from suspension spring, damping and anti-roll
equations in [suspension.cpp](../../src/core/race/suspension.cpp), while longitudinal and lateral
grip scale that load through tire wear curves (`FreshTireState` in
[dynamics_conductor.h](../../include/core/race/dynamics_conductor.h),
[tire_state.cpp](../../src/core/race/tire_state.cpp)) and surface floors inside
[wheel_grip.cpp](../../src/core/race/wheel_grip.cpp).

## Suspension and wear-grip flow

```mermaid
flowchart TD
  A["CarStateSub::applySpring: compare travel to upperLimit"] -->|above| B["Zero load, return negative preload"]
  A -->|otherwise| C["SuspensionParams::damping then clamp load at zero"]
  D["initFreshTireState: clearTenWords and validate limits"] -->|wear thresholds times 10000| E["FreshTireState"]
  E --> F["applyWearGrip: disabled if maxWear zero or pitFlags AND 0x10"]
  F -->|active| G["Four wear multipliers floored by surfaceGrip index 11"]
  G --> H["updateWheelGrip: load curve, wear, ride height, surface and angle"]
  C -->|wheel load| H
```

`initFreshTireState()` clears the 10-word `FreshTireState` block (`clearTenWords()`), validates
its threshold limits, and scales the preset wear breakpoints by 10,000. `applyWearGrip()` exits
immediately if `maxWear == 0` or pit flag `0x10` is set; otherwise it evaluates the piecewise wear
curve, updates the signed progression code used for HUD tire temperature/wear display, and floors
the multiplier against surface grip entry 11 before `updateWheelGrip()` combines load curve, wear,
ride height, surface and slip angle.

## Suspension travel stops, anti-roll symmetry, and tire wear

### Full extension and anti-roll symmetry

1. **Extension stop (`CarStateSub::applySpring()`):** the early return triggers only on strict
   `travel > upperLimit`. For `upperLimit = 1.0`, `travel = 1.25` and `preload = 40`, stored
   travel clamps to `1.0`, damper velocity and force zero out, spring force and return value equal
   `−40`, and wheel load is `0`. At exact `travel == 1.0`, the full spring and
   `SuspensionParams::damping()` equations still execute. At the compression stop, height clamps
   while velocity still subtracts the unclamped requested travel (see
   [full extension return](../findings.md#full-suspension-extension-returns-negative-preload-with-zero-wheel-load)).
2. **Anti-roll (`antiRollForce()`):** given left/right travel `0.25` and `0.75` with anti-roll
   coefficient `8`, the difference is `−0.5` and `antiRollForce()` returns `-8 * 0.5^2 = -2`.
   Swapping left and right travels (`0.75` and `0.25`) negates the result to `+2`.

### Tire wear presets, progression codes and surface floors

| Signed wear coordinate | Preset 1 | Preset 2 | Multiplier before floor | Signed code |
| --- | ---: | ---: | ---: | ---: |
| Synthetic below fresh (`initial - 1`) | −20,001 | −20,001 | `1.00` | `−128` |
| Fresh start | −20,000 | −20,000 | `0.94` | `−63` |
| Peak grip reached | 0 | 0 | `1.00` | `0` |
| Warm plateau end | 80,000 | 40,000 | `1.00` | — |
| 5% loss mark | 300,000 | 150,000 | `0.95` | `64` |
| Maximum wear (30% loss) | 420,000 | 210,000 | `0.70` | `127` |

Trace preset 2 at wear coordinate `180,000` (halfway between worn `150,000` and maximum
`210,000`, fraction `0.5`):

- Raw wear multiplier: `1 - 0.05 - 0.5 * (0.30 - 0.05) = 0.825`.
- Signed progression code: `int(0.5 * 63.9) + 64 = 31 + 64 = 95`.
- If surface grip index 11 is `0.90`, `applyWearGrip()` raises the grip multiplier from `0.825` to
  `0.90` while leaving the signed progression code at `95`.

For the synthetic below-range discontinuity at `−20,001` versus `−20,000`, see
[below-range tire grip](../findings.md#a-tire-below-the-fresh-range-gets-a-different-grip-value-from-a-fresh-tire).

Proof: `src/core/race/suspension.cpp`, `CarStateSub::applySpring()`, `SuspensionParams::damping()`, `antiRollForce()`; `src/core/race/battle_assist.cpp`, `configureRaceAssist()`; `src/core/race/tire_state.cpp`, `clearTenWords()`, `initFreshTireState()`; `src/core/race/wheel_grip.cpp`, `applyWearGrip()`, `updateWheelGrip()`; `include/core/race/dynamics_conductor.h`, `FreshTireState`.
