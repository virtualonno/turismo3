# Car instruments and SPU2 voice selection

Each `CarSound::update()` call ([engine_sound.cpp](../../src/core/race/engine_sound.cpp)) consumes
one `CarSoundInput` record populated by `updateRaceEntrySound()` — carrying three continuous
speed/RPM instruments (engine, exhaust, wind), 32 continuous effects and four one-shot triggers —
and routes them into a 46-slot SPU2 voice mixer ([mixer_update.cpp](../../src/core/system/mixer_update.cpp)).
Course ambience and tunnel reverb are mixed separately by `EngineVoices`
([course sound and streaming](course-sound-and-streaming.md)).

## Bank addresses and SPU2 memory layout

`EngineSoundBank::reserveSamples()` reserves `0x25800` (153,600) bytes of SPU2 RAM per car from
`GTSOUNDINSTRUMENT::nextAddress`. `configureEngineSoundBank()` points both the engine instrument
(`sound/engine/%05d`) and the exhaust instrument (`sound/normal0..3/%05d` or `sound/turbo0..3/%05d`,
selected by muffler and turbo state in [equipment_construction.cpp](../../src/core/garage/equipment_construction.cpp))
to the same starting `baseAddress` with limit `0x25800`, linking `engine->next = pipe`. When the
engine sample finishes loading, `EngineSound::onLoaded()` advances `pipe->address` by
`engine->sampleSize` and reduces `pipe->limit` by `engine->sampleSize`: for an engine sample size
of `0x10000`, the exhaust instrument starts at `baseAddress + 0x10000` with `0x15800` bytes
remaining.

The third instrument is the shared wind bank (`sound/rn_01.es`). In Japan,
`configureEngineSoundBank()` assigns the base `GTSOUNDINSTRUMENT` descriptor directly
(`(GTSOUNDINSTRUMENT &)bank->channels[2].sound = gameAudio::engineInstruments[0]`); in North
America and Europe, `EngineSound::operator=` copies the sample bytes (`memcpy` or `Samples`
member assignment).

## Per-car audio pipeline

```mermaid
flowchart TD
  A["updateRaceEntrySound: project car and four wheel positions"] -->|frame| B["CarSound::update"]
  B --> C["updateChannel: 3 inputs, pitch times 4096"]
  B --> D["updateEffect: 32 inputs"]
  B --> E["oneShotEffects: 13, 15, 16, 17"]
  E -->|gain at least 1 divided by 16384| F["EffectPanner::play"]
  F -->|nonzero scaled gain| G["VoiceHandle::start with no owner"]
  G --> H["allocateVoice: scan slots 0 through 45"]
  H -->|index nonnegative| I["Mark state 1 then startVoice"]
```

## Sources, quantization and surface routing

`CarSound::CarSound()` binds the 32 continuous effects to common bank tones via
`gameAudio::instrumentTone()`: slots `0–3` map to tones `33`, `32`, `23` and `14`, followed by
four seven-effect wheel groups (indices `4–31`, tones `26, 29, 25, 31, 26, 28, 30`). The four
one-shot slots fire bank IDs `{13, 15, 16, 17}` (blow-off valve plus three contact types).

Source curves and gains are configured at runtime from external `WheelForceSettings` bytes inside
`initSpeedForces()` and evaluated in [wheel_forces.cpp](../../src/core/race/wheel_forces.cpp):

- **Chassis and engine levels (`updateChassisMotion()`):** clamp input load to `1.0f`, scale by
  table gains into integer levels truncated and capped at `127`, apply a `0.5f` gain when the
  clutch state is not 1, and smooth consecutive samples by `(prev + current) / 2`.
- **Speed forces (`frontSpeedForce()`, `rearSpeedForce()`, `wheelSpeedForce()`,
  `gearSpeedForce()`):** scale quadratic speed terms by drag/slipstream or tire width
  (`0.135f`–`0.35500002f`) and clamp to table maxima.
- **Wheel surfaces ([tire_surface.cpp](../../src/core/race/tire_surface.cpp)):** callers initialize
  effect outputs to zero and selectively populate grouped wheel writes by surface ID:
  `{0, 7, 8, 9}` (tarmac squeal and road noise), `{1, 13}` (rumble strip), `{2, 3, 4}` (soil),
  `{5}` (loose ground) and `{6, 12, 14}` (wet ground). Surfaces `10` and `11` match none of these
  surface scalers.
- **Contacts (`setContactVibration()`):** normalize type 0 (`strength / 50000.0f`), type 1
  (`strength * 2.0f`) and type 2 (`|strength / 50.0f|`), clamp above `1.0f`, drop values below
  `0.2f`, and retain the strongest hit per step. At submission, `updateRaceEntrySound()` gates
  contacts on whether the car is the followed car and not muted.
- **View mix tables:** apply five
  camera-role gain columns (onboard own car, onboard other car, chase own car, chase other car,
  trackside) to each car source category. In split-screen, the two-view selection path is separate
  from the earlier channel mix predicates.

## Spatial panning, Doppler model and voice stealing

`EffectPanner::locate()` computes **horizontal** distance `sqrt(x * x + z * z)` (ignoring vertical
`y`) rather than full 3D distance. If horizontal length is below `0.25f`, it shifts `z` by
`length - 0.25f` and recomputes length so the source sits at least 0.25 units from the origin,
then returns distance scale `32.0f / length`. `EffectPanner::pan()` computes constant-power
sine/cosine speaker weights and flips speaker phase signs (`mirrorLeft`, `mirrorRight`) when the
source passes behind the listener.

Channel and effect updates (`updateChannel()`, `updateEffect()`) differ from one-shots
(`EffectPanner::play()`):

- **Channels and effects:** clamp `scale * input->body.volume` into `[−1, 1]` through
  `limitGain()` **before** multiplying by `source->volume * (engineGain * engineVolume)`.
  Channel pitch multiplies `source->pitch * 4096.0f` and clamps into `[0, 16383]` via
  `limitPitch()`.
- **One-shots (`oneShotEffects`):** trigger when `gain >= 1.0f / 16384.0f`; slots 1, 2 and 3
  (contacts) take `max(|left|, |right|)` equally on both channels. `EffectPanner::play()`
  multiplies `gain * scale * (engineGain * engineVolume)` directly without `limitGain()`, then
  passes a null `VoiceHandle *` to `VoiceHandle::start()` ([spu_voice.cpp](../../src/core/system/spu_voice.cpp)).

Doppler pitch scaling uses speed-of-sound model constant `331.45f` m/s divided by the compiled
video frame rate (60 Hz NTSC or 50 Hz PAL). For radial velocities of `±50` m/s (`180` km/h) toward
and away from a stationary camera, the model ratio evaluates `331.45 / (331.45 - 50) ≈ 1.178`
approaching and `331.45 / (331.45 + 50) ≈ 0.869` receding.

## Distance attenuation, pitch clamping, and voice tie-breaking

### Horizontal panner, near-origin clamp and pitch ceiling

1. **Position `(0, 100, 64)`:** `locate()` uses horizontal length `sqrt(0^2 + 64^2) = 64`
   (ignoring `y = 100`), returning `scale = 32 / 64 = 0.5`. With unit body, source and master
   gains, `fadePriority(0.5)` computes `int((1.0 - 0.5) * 255.0) = 127`.
2. **Position `(0, 0, 0)`:** initial length `0 < 0.25f` adjusts `z = -0.25f`, yielding length
   `0.25f` and raw `scale = 32 / 0.25 = 128` before `limitGain()` clamps channel/effect gain to
   `1.0` (one-shots keep the unclamped `scale = 128` until volume clamping in `toneVolume()`).
3. **Pitch `4.0`:** `int(4.0 * 4096.0) = 16,384`, which `limitPitch()` clamps to `16,383`.

### 46-slot voice allocation and tie-breaking

`fadePriority()` maps louder gains to smaller numeric priority values (`gain >= 1.0` gives `0`;
silence gives `255`). `pdispu2::allocateVoice()` scans slots `0` through `45` in order:

- Any idle slot (state 0) wins immediately.
- If every slot is busy, a state-1 slot is eligible only if its numeric priority is `>=` the
  requested priority, preferring larger numeric priority values and breaking equal-priority ties
  by `>=` elapsed age. With no free slots, request `100`, and slots `4` and `9` both at
  `(priority 120, age 30)`, slot `9` wins and invalidates its old handle to `−1`. A request with
  numeric priority above every busy slot returns `−1` (see
  [voice tie-breaking](../findings.md#an-equal-priority-equal-age-voice-tie-favors-the-last-eligible-slot)).

Proof: `src/core/race/engine_sound.cpp`, `configureEngineSoundBank()`, `EngineSound::onLoaded()`, `CarSound::update()`, `CarSound::updateChannel()`, `CarSound::updateEffect()`, `EffectPanner::locate()`, `EffectPanner::pan()`, `EffectPanner::play()`, `fadePriority()`, `limitPitch()`, `oneShotEffects`; `include/game/EngineSound.h`; `src/core/garage/equipment_construction.cpp`, `exhaustVariant()`; `src/core/race/wheel_forces.cpp`, `initSpeedForces()`, `updateChassisMotion()`, `setContactVibration()`; `src/core/race/tire_surface.cpp`; `src/core/system/spu_voice.cpp`, `VoiceHandle::start()`; `src/core/system/mixer_update.cpp`, `pdispu2::allocateVoice()`; `src/core/race/race_entry.cpp`, `updateRaceEntrySound()`.
