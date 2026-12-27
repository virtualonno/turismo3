# From the boot ELF to CORE

The Emotion Engine runs two independent programs at non-overlapping addresses. Both compile to
little-endian R5900 EABI64 with 32-bit pointers, 64-bit `long` and 16-byte stack alignment. Each
program establishes its own global pointer (`$gp`), thread stack and heap; a small-data
displacement identifies an object only relative to the active program's `$gp`. The Emotion Engine
changes program identity at execution (`_ExecPS2`), not when the loader first copies CORE's load
records into lower memory.

```mermaid
flowchart TD
  L["Loader _start at 0x01000008"] --> M["loader main: Display::init and Boot::startDisplay"]
  M --> S["Boot::selectImage: disc and two card probes"]
  S --> C["Boot::CoreImage::load: verify then copy records"]
  C --> J["Boot::waitForDisplay then Boot::endDisplay"]
  J --> E["Boot::endDevices then Display::shutdown"]
  E --> P["loader::prepareExec: GS_CSR bit 0x8"]
  P --> X["loader::execProgram: remove 16 SBUS handlers and call _ExecPS2"]
  X --> K["CORE _start at 0x00100008: syscalls 60 and 61"]
  K --> A["CORE main: startRaceModules with argc and argv"]
  A --> H["RaceIOPLoadModules::initialize: hot selects game object thread"]
  H --> V["initializeLoadWorker: gt3.vol"]
```

This flowchart traces the successful handoff read from
[loader startup](../src/loader/lib/libkernl/crt0.s), [loader main](../src/loader/main.cpp),
[CORE image loading](../src/loader/core.cpp), [execution preparation](../src/loader/prepare.cpp),
[execution handoff](../src/loader/exec.cpp), [CORE startup](../src/core/lib/crt0.s),
[CORE main](../src/core/main.cpp) and [IOP and module startup](../src/core/system/race_iop_load_modules.cpp).
The failure and retry branches live in [boot and display](systems/boot-and-display.md). Recorded
loader execution comparisons stop inside the boot program and have not verified the live handoff
to CORE.

## Address ranges and post-file gaps

All end addresses below are exclusive. The initialized flat image starts at `0x00100000` and
includes internal alignment padding between `.text` and `.data`. Zero-initialized storage (`.sbss`
and `.bss`) starts at the aligned boundary beyond the stored file bytes; the alignment gap between
the end of initialized data and the start of BSS is not part of the hashed flat image.

| Release | Loader `$gp` | CORE `$gp` | CORE `.text` | CORE initialized data | CORE BSS | Post-file gap |
| --- | --- | --- | --- | --- | --- | ---: |
| North America (`PBPX_955.03` / `CORE_US`) | `01049cf0` | `003579f0` | `00100000–0028e760` | `0028e780–003531e3` | `00353200–004b2c0c` | 29 bytes |
| Japan (`SCPS_150.09` / `CORE_JP`) | `0104a270` | `00351c70` | `00100000–0028c148` | `0028c180–0034d343` | `0034d380–004ade2c` | 61 bytes |
| Europe (`SCES_502.94` / `CORE_EU`) | `01049670` | `00359370` | `00100000–0028f9a0` | `0028fa00–00354b83` | `00354c00–004b461c` | 125 bytes |

For North America, subtracting the load address from the end of initialized data gives
`0x003531e3 - 0x00100000 = 0x2531e3 = 2,437,603` bytes, leaving `0x00353200 - 0x003531e3 = 0x1d`
(29 bytes) before BSS. Japan's gap is `0x0034d380 - 0x0034d343 = 61` bytes and Europe's is
`0x00354c00 - 0x00354b83 = 125` bytes. Whole-image digests in [build identities](build-identities.md)
cover only the initialized extents (`2,437,603`, `2,413,379` and `2,444,163` bytes), never the
post-file gaps or BSS.

Both `_start` routines clear `_fbss` through `_end` with 16-byte `sq` stores before testing the
old pointer against `_end`, so the clearing loop writes one additional quadword at the boundary
comparison (see [kernel startup clearing](findings.md#kernel-startup-clears-a-quadword-even-at-the-end-comparison)).

## Startup handoff and shutdown sequence

The loader saves the selected image path before loading `CORE.GT3`. Regardless of whether
`Boot::CoreImage::load()` returns a valid entry point or null, `main()` runs the shutdown steps
in fixed order: `Boot::waitForDisplay()`, `Boot::endDisplay()`, `Boot::endDevices()` and
`Display::shutdown()`. A null entry leaves the loader in its failure loop after display shutdown.
When the entry is nonzero, `loader::prepareExec()` polls `GS_CSR` finish bit `0x8` and
`loader::execProgram()` removes all 16 SBUS interrupt handlers before calling `_ExecPS2` with
`argc = 2`, `argv[0]` holding the saved image path, `argv[1]` set to `"hot"` and a null
terminator.

On entry at `0x00100008`, CORE's `_start` initializes `$gp`, clears BSS in quadwords, calls kernel
syscalls 60 (`RFU060` / `SetupThread`) and 61 (`RFU061` / `SetupHeap`), initializes kernel
services, flushes caches, enables interrupts and reads `argc` immediately ahead of `argv`.
`startRaceModules()` in `src/core/system/race_iop_load_modules.cpp` checks `argv` for `"hot"`, selects
GS page `0x50000` as the startup texture left behind by the loader, starts the game-object thread
and mounts `gt3.vol`.

## Edition guards and directory layout

Each loader and CORE pair compiles with one edition guard: `VERSION_US`, `VERSION_JP` or
`VERSION_EU`. Source files test whichever edition diverges at a given site, so the `#else` branch
is local to each conditional rather than a fixed default region.

The source tree organizes CORE into domain subdirectories (`src/core/system/`, `src/core/race/`,
`src/core/ai/`, `src/core/camera/`, `src/core/graphics/`, `src/core/hud/`, `src/core/logger/`,
`src/core/menu/`, `src/core/garage/`, `src/core/rewards/`, `src/core/options/`,
`src/core/save/`, `src/core/movie/`, `src/core/gzip/`, `src/core/rtti/`, `src/core/shared/`) and
library directories (`src/core/lib/`, `src/loader/lib/`, `src/lib/`). Directory grouping reflects
reconstructed ownership and does not by itself prove original link order or object boundaries.

## Subsystem index

Each subsystem chapter traces one architectural boundary from hardware and buffer constraints
through named routines and worked numerical edge cases. Cross-edition tables live in
[regional behavior](history.md); isolated behavioral quirks and arithmetic anomalies live in
[preservation findings](findings.md).

### Platform and runtime

- [Boot image selection and display](systems/boot-and-display.md) — candidate version probes,
  splash display thread, GS VRAM page `0x50000`, semaphore join, failure paths and `_ExecPS2`
  handoff.
- [From DVD sectors to inflated files](systems/volume-and-streaming.md) — `gt3.vol` RoFS header
  probe, sector rounding, `loadWorkerMain()` chunked pipe reads and `GZIP::InflateLoader`.
- [Arena ownership and free space](systems/allocation-and-lifetimes.md) — `pdistd::Allocator`
  16-byte block headers, free-list search, alignment gaps, splits and the `0x22000`-byte race pool.
- [Pad negotiation and feedback](systems/controllers.md) — 8-row pad DMA buffer, DualShock 2 mode
  and pressure negotiation, actuator mapping, USB wheel input and i.LINK `pdi1394` negotiation.
- [Card commands and saved records](systems/memory-card-and-garage-save.md) — `McBlocking`
  semaphore transport, `SavedGarage::save()` serialization cursor, BCD clock decoding and save
  directory layout.
- [Edition, language and physical units](systems/edition-selection.md) — NTSC/PAL video constants,
  `text/realtime.dat` binary search, course directory selection and `RaceUnits` conversions.

### Rendering and environment

- [Graphics paths and vector uploads](systems/pgl-gs-and-vector-units.md) — three PGL DMA paths,
  VU1 microcode decoding, VIF MPG chunk construction and GS interrupt handlers.
- [Three views make the reflection target](systems/environment-maps.md) — `128 × 256` color/depth
  reflection captures, three-pass `120°` rotation compositing onto `envmapModel` and empty-list
  fallback.

### Simulation, AI and rules

- [Road samples, wall links and collision response](systems/course-and-collision.md) — four-wheel
  `(x, z, -y)` road queries, sinusoidal road bumps, signed wall links and `computePitFriction()`.
- [Engine setup, drag and torque delivery](systems/engine-and-drivetrain.md) — raw aero and drag
  coefficient setup, engine and oil correction curves, turbo hysteresis, power cap and differential
  torque split.
- [Springs, tires and grip](systems/wheel-load-and-wear.md) — spring travel clamps, anti-roll
  forces, `FreshTireState` wear presets, signed wear codes and `updateWheelGrip()`.
- [Race cadence, boost and lap records](systems/race-clock-and-rules.md) — `gameObjectThread()`
  packet double-buffering, 3,000-tick race clock, `GapCompensation` boost curves and lap notices.
- [Automatic driving, track limits and pits](systems/driver-lines-and-pits.md) — three-pass
  `driverCurveSpeed()` cornering solver, track-limit penalty selection, pit lane entry and license
  stopping tests.
- [Replay images, camera distance and logger channels](systems/replay-camera-and-logger.md) —
  `restoreCarReplay()` 36-pair curve rebinding, fractional replay stepping, `LapShot` distance and
  data-logger channel selection.

### Audio and streaming

- [Car instruments and SPU2 voice selection](systems/car-sound.md) — `0x25800` instrument bank
  handoff, chassis and wheel surface mixes, five view mixes, horizontal panner, Doppler and
  46-slot voice allocation.
- [Course acoustics and the audio worker](systems/course-sound-and-streaming.md) — interrupt-driven
  `streamLoop` worker, 16,384-byte instrument bank buffer, trackside crowd weights and tunnel
  reverb ramps.

### Menus, progression and media

- [Scripted pages, GT Mode and Arcade](systems/menu-pages-and-arcade.md) — Arcade shortmenu heap
  budgets, page directory loader, GT Mode callback registration, attract timeout and second-pad
  pause trigger.
- [Award models, garage limits and championship draws](systems/awards-and-progression.md) —
  `0xc8000` award slot bank sizing, 200-car garage ceiling, regional prize substitution, cubic
  trophy weights and `PrizeCounter` scaling.
- [IPU playback, scratchpad and presentation](systems/movie-playback.md) — EE scratchpad decoder
  addresses (`0x70000b00`–`0x70002344`), 2-frame vs 3-frame `FrameQueue`, `write_block.s`
  saturation and field-4 audio sync windows.
