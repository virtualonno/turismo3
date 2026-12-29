# Course acoustics and the audio worker

Course ambience, music streaming and tunnel reverb separate into two EE execution paths:
the interrupt-driven audio worker (`streamLoop` in [stream_bank.cpp](../../src/core/system/stream_bank.cpp))
that ticks SPU2 voices and BGM polling, and the per-race-frame view evaluator `EngineVoices::update()`
([engine_voices.cpp](../../src/core/race/engine_voices.cpp)) that mixes trackside
`TransformTrackSet` groups ([transform_channels.cpp](../../src/core/graphics/transform_channels.cpp))
and ramps SPU2 reverb. IOP-side driver internals remain outside this EE source tree.

## Worker thread, interrupts and bank buffer

`initializeStream()` loads `music/music.inf`, passes `VideoFrameRate` to the mixer/sequencer,
starts `streamLoop` on a 4,096-byte stack (`streamStack`) at EE thread priority 6, and installs
`streamTick` on EE interrupt handler 3 (`AddIntcHandler`). Separately, `loadStreamBuffer()`
([stream_bank.cpp](../../src/core/system/stream_bank.cpp)) allocates a 16,384-byte instrument-bank
buffer for `streamGroups` — distinct from the 4,096-byte worker stack.

## Scheduling and per-view course audio flow

```mermaid
flowchart TD
  A["initializeStream: music/music.inf and VideoFrameRate"] --> B["startWorkerThread: streamLoop at priority 6"]
  A --> C["AddIntcHandler 3: streamTick"]
  C -->|streamTickSema| D["streamLoop: WaitSema"]
  B --> D
  D --> E["updateVoices then updateMixerIfActive"]
  E --> F["pdibgm::pollStatus then gameClock::update"]
  G["EngineVoices::update: surface AND 0x18"] --> H["Depth target 0.125, 0.25 or 0.5"]
  H --> I["Limit change by FrameSeconds divided by 0.6"]
  I --> J["setReverbVolume: integer level times 32767 before truncation"]
```

Each interrupt tick signals `streamTickSema`, waking `streamLoop` to run `updateVoices()`,
`updateMixerIfActive()`, `pdibgm::pollStatus()` and `gameClock::update()`.

On race frames, `EngineVoices::update()` exits early if `course->tracks` is null. Otherwise it
sorts the race grid by rank, iterates across every active camera view (`shots->previous`),
evaluates 3D trackside distance and velocity through `TransformTrackSet::evaluate()`, queries
`CourseInfo::intersect()` under each camera origin for tunnel surface bits `0x18`, updates SPU2
reverb volume, and updates five channel groups plus four stereo tunnel voices (`slide`, `engine`,
`intake`, `exhaust`). When `views > 1` (split-screen), trackside channels drop directional panning
and Doppler pitch (`left = right = loudest`, `rate = 1.0f`) and reverb forces depth 0.

## Tunnel reverb masks and trackside crowd weights

### Tunnel surface bits and reverb ramp discretization

Masking the intersected camera surface with `0x18` selects both the tunnel voices and target
reverb depth:

| `surface & 0x18` | `depth` | Reverb target | Tunnel voices raised |
| --- | ---: | ---: | --- |
| `0x00` (open) or `views > 1` | 0 | `0.125` | neither (`0.0f`) |
| `0x08` (`SurfaceA`) | 2 | `0.500` | `slideLevel = 1.0f` |
| `0x10` (`SurfaceB`) | 1 | `0.250` | `intakeLevel = 1.0f` |
| `0x18` (`SurfaceA \| SurfaceB`) | 1 | `0.250` | neither (`0.0f`) |

At rest (`0.125`), `setReverbVolume` receives `int(0.125 * 32767.0) = 4,095` on both channels.
Each frame clamps `target - reverb` to `±RaceDisplayTiming::FrameSeconds / 0.6f`. Moving from
`0.125` to `0.500` covers a `0.375` span (0.225 s continuous slope):

- At 60 Hz NTSC: `ceil(0.375 * 0.6 * 60) = ceil(13.5) = 14` updates.
- At 50 Hz PAL: `ceil(0.375 * 0.6 * 50) = ceil(11.25) = 12` updates.

### Trackside crowd weights and wrapping segments

Unlike the car panner's horizontal 2D distance, `TransformTrack::evaluate()` uses 3D length and
inclusive/wrapped course ranges. For a track segment wrapping across the lap seam `[950, 25]`,
positions `950` and `25` both count inside the segment. Crowd contribution weights each ranked car
by `0.8^(rank)`: leader contributes `1.0`, second `0.8`, third `0.64`, sixth `0.8^5 ≈ 0.32768`.
If second and third place occupy the segment together, the desired share is
`min(1.0, 0.8 + 0.64) = 1.0`; starting from silence (`0.0`), the crowd envelope rises by at most
`1 / raceFramesPerSecond` per frame.

Proof: `src/core/system/stream_bank.cpp`, `initializeStream()`, `streamTick()`, `streamLoop()`, `streamStack`; `src/core/system/stream_bank.cpp`, `loadStreamBuffer()`, `streamGroups`; `src/core/race/engine_voices.cpp`, `EngineVoices::update()`, `EngineVoices::stop()`; `src/core/graphics/transform_channels.cpp`, `TransformTrack::evaluate()`, `TransformTrackSet::evaluate()`; `src/core/hud/race_display_timing.h`, `FrameSeconds`.
