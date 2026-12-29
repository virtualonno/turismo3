# Road samples, wall links and collision response

Course interaction divides into three separate geometries: four-wheel vertical road intersection
queries in `CarPhysics::sampleRoad()` ([suspension.cpp](../../src/core/race/suspension.cpp)),
linked boundary polylines in `CourseWallPoint` ([course_wall.h](../../include/core/race/course_wall.h)),
and tangential friction projection in `computePitFriction()`
([pit_solver.cpp](../../src/core/race/pit_solver.cpp)). Road sampling and contact solving use
distinct coordinate conventions and do not share one unified surface representation.

## Coordinate mapping and wall-link topology

`CarPhysics::sampleRoad()` adds each wheel's local offset to the car's world position `(x, y, z)`
and submits all four queries to the track collider in swapped course coordinates `(x, z, -y)`.
Course wall vertices form a doubly linked ring using signed 16-bit relative index offsets rather
than pointers, so closing a loop wraps by signed addition in `next()` and `previous()`.

## Sampling and collision friction flow

```mermaid
flowchart TD
  A["CarPhysics::sampleRoad: position plus four wheel offsets"] --> B["CourseContact coordinates x, z, negative y"]
  B --> C["track sampleWheels"]
  C -->|missed| D["Set wheel roadBump to 0 and continue"]
  C -->|hit| E["Copy height, surfaceType and secondary flags"]
  E -->|amplitude nonzero| F["roadBump: cosine plus sine, shape 1 signed square"]
  G["computePitFriction: squared normal length"] -->|US or EU, zero| H["Projection scale 0"]
  H -->|zero tangent squared| I["Write three zero components"]
```

When `sampleWheels()` hits the track under a wheel, `sampleRoad()` copies surface height,
`surfaceType` and secondary flags, and evaluates `roadBump()` whenever `bumpAmplitude` is nonzero
using `bumpFrequency`, `bumpShape` (shape 1 applies a signed square to the cosine-plus-sine
waveform) and `scaleBumps`. When a wheel misses the track, `sampleRoad()` sets `roadBump` to `0`
and advances to the next wheel without overwriting the previous road height.

## Coordinate swizzles, wall loops, and collinear pit friction

### Wheel coordinate swizzle and miss retention

For a summed world wheel coordinate `(2, 3, 5)`, the `CourseContact` query coordinates are
`(2, 5, -3)`. If that query reports a miss, `roadBump` becomes `0.0f` while the wheel's stored
road height retains its prior value rather than resetting to `0.0f`.

### Signed halfword wall-loop closure

On a four-corner closed wall polygon indexed `0, 1, 2, 3`, storing a negative link `−4` at vertex 3
and a positive link `+4` at vertex 0 closes both traversal directions:

- `next()` from vertex 3 applies `3 + 1 + (-4) = 0`.
- `previous()` from vertex 0 applies `0 - 1 + 4 = 3`.

Negative link offsets apply only in `next()` and positive link offsets apply only in `previous()`.

### Collinear pit friction across editions

`computePitFriction()` projects horizontal velocity onto the 2D contact normal (`PitVec2`) and
subtracts velocity to form the 3D tangent vector alongside `PitSlot::velocityZ`. Given normal
`(1, 0)`, horizontal velocity `(3, 0)` and `velocityZ = 0`:

1. Projection scale is `3`, producing tangent vector `(0, 0, 0)` with squared length `0`.
2. **North America and Europe:** test zero squared normal length (yielding scale `0`) and zero
   squared tangent length, writing `(0, 0, 0)` directly without calling reciprocal square root.
3. **Japan:** omits the zero guard and passes `0.0f` to `eeRsqrtf()` (see
   [collinear pit friction](../findings/regional-revisions.md#collinear-motion-bypasses-reciprocal-normalization-outside-japan)).

Proof: `src/core/race/suspension.cpp`, `CarPhysics::sampleRoad()`, `roadBump()`, `bumpAmplitude`, `bumpFrequency`, `bumpShape`, `scaleBumps`; `include/core/race/course_wall.h`, `CourseWallPoint::next()`, `CourseWallPoint::previous()`; `src/core/race/pit_solver.cpp`, `computePitFriction()`, `PitVec2`, `PitSlot::velocityZ`.
