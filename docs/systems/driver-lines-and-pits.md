# Automatic driving, track limits and pits

AI cornering targets, off-track penalties and pit-lane geometry operate on discrete course
structures: the fifth run-line array (`lines[4]`, requiring at least six points), four-wheel
contact counts out of four, and lap-wrapped longitudinal coordinates along the course seam.

## Track-limit, cornering and pit pipeline

```mermaid
flowchart TD
  A["updateTrackLimits: after early state guards"] -->|flagged equals 4| B["isInMainRunLineRange: lines index 4, minimum 6 points"]
  B -->|strictly inside| C["Take larger of current penalty and line response"]
  A -->|offTrack equals 4| D["Take larger of current penalty and off-track response"]
  C --> E["updateTrackLimits: 2 sets 255, 1 increments, other clears"]
  D --> E
  F["driverCurveSpeed: front and rear grip"] --> G["cornerRoot: three iterations"]
  G --> H["withOffsets: line adjustment in tens of km per hour"]
  H --> I["Top speed first, else floor 5.555556"]
```

Track-limit enforcement in `updateTrackLimits()`
([contact_notifications.cpp](../../src/core/race/contact_notifications.cpp)) evaluates discrete
whole-wheel counts rather than continuous overlap area:

- **All four wheels flagged:** calls `isInMainRunLineRange()`
  ([course_line_range.cpp](../../src/core/ai/course_line_range.cpp)) against `lines[4]`. Any run
  line with fewer than 6 points fails before reading bounds.
- **All four wheels off-track:** queries the separate off-track response.
- **Response arbitration:** when both queries fire (for example returning `1` and `2`), the
  routine selects the larger response (`2`), not their sum. Response `2` sets the penalty counter
  to `255`, response `1` increments it, and any other response clears it.

## Lap-seam wrapping, curve speeds, and license stops

### Lap-seam wrapping and strict vs inclusive pit endpoints

Both `CarPhysics::inPitLane()` ([pit_events.cpp](../../src/core/race/pit_events.cpp)) and
`isInMainRunLineRange()` normalize coordinates near the start/finish seam by adding one course
length when progress is strictly below half the course length:

- On a `1,000`-unit course, distance `499` wraps to `1,499`, whereas `500` stays `500`.
- At progress `20`, the wrapped comparison coordinate is `1,020`. With pit state 2 and bounds
  `[980, 1020]`, `inPitLane()` uses inclusive bounds and returns true. With six run-line points,
  zero margin and the same bounds at points 1 and 4, `isInMainRunLineRange()` uses strict
  inequalities and returns false (see
  [pit vs main-line endpoints](../findings.md#pit-membership-includes-endpoints-that-the-main-line-penalty-test-excludes)).
- Separately, inside `CarPhysics::updatePitState()`, a pit-entry request under bit 1 with state 0
  and pit bit `0x10` set requires strict `curV > pitPointDistance(3)` and
  `curV < pitPointDistance(-2)`, returning without entry at either exact endpoint.

### AI curve speed upper-vs-lower branch

`driverCurveSpeed()` ([driver_line_speed.cpp](../../src/core/race/driver_line_speed.cpp)) runs
`cornerRoot()` across three square-root passes and applies `withOffsets()` (line offsets in tens
of km/h):

- With effective force `16`, downforce `0`, multiplier `1` and zero offsets, each pass evaluates
  to `4`.
- If top speed is `40`, the upper-bound branch does not fire and the `else` branch clamps up to
  the floor `5.555556` m/s (`20` km/h).
- If top speed is synthetically `3`, the top-speed branch returns `3` immediately without entering
  the `else` floor check (see
  [AI speed floor branch](../findings.md#the-ai-speed-floor-is-an-alternative-to-the-top-speed-test)).

### License stopping test

In license mode 1, `checkLowSpeedContacts()`
([low_speed_contacts.cpp](../../src/core/race/low_speed_contacts.cpp)) requires bit 4 set on all
four wheel contact bytes and speed **at or below** `contactSpeedLimit` (`1.5 / 3.6` m/s in Europe,
`1.0 / 3.6` m/s in Japan and North America). At exact limit speed (ratio `1`),
`DynamicsConductor::onLicenseCarFinish()` ([license_finish.cpp](../../src/core/race/license_finish.cpp))
adds `3000 / 50 = 60` ticks in Europe or `3000 / 60 = 50` ticks elsewhere to the base clock before
dividing by 3 (`3060 / 3 = 1020` vs `3050 / 3 = 1016` from base `3,000`; see
[stopping test limit](../findings/regional-revisions.md#the-stopping-test-accepts-its-speed-limit-and-uses-it-to-time-the-finish)).

Proof: `src/core/ai/course_line_range.cpp`, `isInMainRunLineRange()`; `src/core/race/contact_notifications.cpp`, `updateTrackLimits()`; `src/core/race/driver_line_speed.cpp`, `driverCurveSpeed()`, `cornerRoot()`, `withOffsets()`; `src/core/race/pit_events.cpp`, `CarPhysics::updatePitState()`, `CarPhysics::inPitLane()`; `src/core/race/low_speed_contacts.cpp`, `checkLowSpeedContacts()`; `src/core/race/license_finish.cpp`, `updateLicenseCar()`, `DynamicsConductor::onLicenseCarFinish()`.
