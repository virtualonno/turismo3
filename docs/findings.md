# Preservation findings

Scope: code-read analysis of the Japanese v1.01 (`SCPS_150.09` / `CORE_JP`), North American v1.10
(`PBPX_955.03` / `CORE_US`), and European v2.00 (`SCES_502.94` / `CORE_EU`) Emotion Engine loader
and CORE sources. Unless stated otherwise, every numeric input below is a constructed boundary
example tracing the compiled control flow rather than an observed retail save, disc table, or
hardware capture. Decimal figures show nominal values, and integer truncations are shown where
they decide a branch or output. No unexamined IOP driver behavior, missing caller, or original
author motive is inferred.

## Investigation dossiers

Deep, topic-scoped investigations with formal equations, register/wire diagrams, and cross-build comparison tables live in dedicated dossiers:

| Dossier | Kind | Focus |
| --- | --- | --- |
| [RNG, prize-car roulette, and reward draws](findings/rng-and-prize-cars.md) | `mechanics` | `pdistd` LCG + IEEE-754 mantissa splice, JP vs US/EU `GarageRandomSet` + COP0 Random shuffle, predetermined roulette kinematics, 8-row regional car substitution & paint wrap, 10-row championship trophy cubic table, and prize counter scaling |
| [Regional revision deltas (Japan v1.01, North America v1.10, Europe v2.00)](findings/regional-revisions.md) | `regional-delta` | `pdi1394` link ID truncation, PAL/NTSC attract and stopping boundaries, `SETTING_UNIT_LAPS` language retention, JP clock-status timestamp zeroing, EU license tie rejection, showroom torque misconversion, US/EU preset grid exhaustion, collinear pit friction, and movie audio windows |

## Boot and runtime startup

### Boot selection retains a failed card's last nonzero version

`Boot::selectImage()` initializes its four candidate slots once before entering the retry loop,
not once per iteration. Only a nonzero version probe overwrites a slot's stored version. The scan
picks the winning index using `>=`, so a version vector `[3, 3, 3, 0]` selects card 1. When
loading that source fails, the loop calls `clear()` on the source object without clearing the
recorded version, and `MCardSource::clear()` is an empty function. If both memory cards return 0
on the next retry while the disc still returns 3, the retained vector still selects card 1.
Holding Start skips the card probes rather than erasing entries already stored; only a fresh
selection with Start held from the start produces `[3, 0, 0, 0]`.

Basis: source
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/loader/main.cpp`, `Boot::selectImage()`, `Boot::ImageChoice::clear()`, `CHECK_IMAGE`, `sourceNames`; `src/loader/card_source.cpp`, `MCardSource::version()`, `MCardSource::clear()`; `src/loader/disk_source.cpp`, `DiskSource::version()`.

### Boot display leaves a different picture on the page CORE reads

After finishing its slide loop, the loader's display thread clears and selects GS page 0, then
draws texture 2 at full brightness into VRAM page `0x50000` before signaling the completion
semaphore. When CORE boots with the `"hot"` argument, it binds `0x50000` as its startup logo
texture. The loader's NTSC slide loop executes counters 0 through 150 inclusive, whereas CORE
loops while the frame index is strictly below 150 (`StartupHoldFrames + 2 * StartupFadeFrames`),
so CORE's last NTSC fade sample is `(150 - 149) / 15 = 1/15` rather than 0. PAL ends at `1/12` on
index 123, after which CORE performs a separate screen clear. These counts describe GS surface
submissions rather than measured transition time.

Basis: source, build-diff
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/loader/splash.cpp`, `Boot::displayThread()`, `Boot::drawSlide()`, `slides`; `src/core/system/race_iop_load_modules.cpp`, `startRaceModules()`, `RaceIOPLoadModules::initialize()`; `src/core/race/game_object.cpp`, `gameObjectThread()`, `showStartupFrame()`; `include/core/system/video_mode.h`, `StartupHoldFrames`, `StartupFadeFrames`.

### Kernel startup clears a quadword even at the end comparison

Both the loader and CORE `_start` entry points issue `sq` to clear memory before comparing the
current pointer against `_end`, advancing the pointer by 16 in the branch delay slot. In relative
offsets with `_fbss = 0` and `_end = 32`, the loop executes `sq` at offsets 0, 16, and 32 because
the third store precedes the failing exit test. Even an empty interval where `_fbss == _end`
executes one 16-byte store. This describes the exact instruction sequence rather than an observed
overwrite of an adjacent allocation.

Basis: source
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/loader/lib/libkernl/crt0.s`, `src/core/lib/crt0.s`, `_start`, `.Lclear`, `_fbss`, `_end`.

### The busy wait executes twice for a zero argument

Both the loader inline assembly and the CORE standalone assembly initialize the loop counter to
75 times the input argument. Each iteration executes six `nop` instructions, branches with `bgez`
on the pre-decrement signed counter, and decrements the counter by 1 in the branch delay slot. An
argument of 0 takes the back edge once (at 0) and falls through on −1, executing two iterations
and 12 `nop` instructions. An argument of 1 executes 77 iterations rather than 75; any negative
starting count executes one iteration.

Basis: source
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/loader/io.cpp`, `spinDelay()`; `src/core/system/spin_delay.s`, `spinDelay`, `.Lspin`.

## Storage, memory and I/O

### Cancelling a volume read does not always return a null pointer

The raw volume reader in `loadWorkerMain()` reads at most `0x40000` (262,144) bytes per loop
iteration and checks the cancellation flag between chunks. A 262,145-byte request reads 262,144
bytes and then 1 byte. Cancellation observed after the first chunk sets completion status 2, while
normal completion sets status 3. The completion path frees and nulls the output pointer only when
`ownsMemory` is set; a caller-supplied buffer can therefore be returned non-null alongside status
2, so a non-null pointer alone does not establish a completed read.

Basis: source
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/system/load_requests.cpp`, `loadWorkerMain()`, `LoadJob`, `LoadRequest`, `loadWorker`, `waitLoadRequest()`.

### The race pool breaks equal-size ties in favor of the later free block

`raceHeapStorage` initializes mode 0 (best fit). During free-list traversal, `Allocator::allocate()`
replaces its best candidate on `<=` rather than `<`. Given two eligible 96-byte free blocks with
zero alignment gap, the allocator picks the second block in free-list order. A 33-byte request
aligned to 16 bytes rounds its payload to 48 bytes and adds a four-pointer, 16-byte block header
(64 bytes total); subtracting from 96 leaves exactly 32 bytes, which satisfies the split threshold,
whereas an 80-byte block leaves 16 bytes and does not split.

Basis: source
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/race/race_heap.cpp`, `raceHeapStorage`, `setRaceHeap()`; `include/core/system/pdistd_allocator.h`, `pdistd::Allocator::Block`; `src/core/system/pdistd_allocator.cpp`, `Allocator::allocate()`, `Allocator::split()`, `alignUp()`.

### A one-motor pad treats 96 and 97 differently

For DualShock report IDs `0x41`, `0x53`, `0x73`, and `0x79`, a pad reporting a single actuator
substitutes `large > 96` into the first actuator byte only when the small-motor request is zero,
and unconditionally writes `0x40` into the second actuator byte. Inputs `(0, 96)` therefore emit
`(0, 64)` while `(0, 97)` emit `(1, 64)`. Any nonzero small-motor request passes through intact.
`PadWorkerSlot::stepMotors()` transmits an actuator command only when the computed record differs
from `sentActuators`.

Basis: source
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/system/pad_poll.cpp`, `PadWorkerSlot::updateActuators()`, `PadWorkerSlot::stepMotors()`, `workerReport`, `sentActuators`.

## Menus and debug hooks

### The second menu controller can pause the renderer without a menu item

Both `GtmodeControl::onUpdate()` and `ArcadeUpdate::updatePage()` invoke
`ControlBase::handlePauseCombo()`. The trigger requires controller port 1 to hold bitmask
`0x20000 | 0x4000 | 0x4 = 0x24004` while newly pressing bit `0x200`. A held mask of `0x24204`
with a zero pressed mask does not match. When the conjunction succeeds, the handler calls
`setPaused()` with 1, advances the page mode, and waits for the same conjunction again before
calling `setPaused()` with 0. This is a renderer pause toggle rather than a progression cheat.

Basis: source
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/menu/control_base.cpp`, `held()`, `pushed()`, `ControlBase::handlePauseCombo()`; `src/core/menu/gtmode_event_conditions.cpp`, `GtmodeControl::onUpdate()`; `src/core/menu/ipic_control.cpp`, `ArcadeUpdate::updatePage()`.

### The page loader can report a missing resource and still return success

`gt2k_menu::loadControlPage()` tests loading the page directory and loading the first resource
independently and unconditionally returns 1. When the directory opens but the first resource fails,
it calls `setDebugText()` once and still returns 1 to its caller. `setDebugText()` formats its
message into a 1,040-byte local stack array, publishes the pointer to `g_debugText`, and requests
page mode 10; `endMenuOrthoSetup()` later reads `g_debugText` to place text at `(32, 96)`. Because
the formatted buffer has automatic storage duration, the source does not guarantee that later
frames still see intact text.

Basis: source
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/menu/page_manager.cpp`, `gt2k_menu::loadControlPage()`; `src/core/menu/logger_render.cpp`, `setDebugText()`, `endMenuOrthoSetup()`, `g_debugText`.

## Vehicle dynamics, AI and race rules

### The limiter keeps cutting at exactly 500 rpm below the threshold

`CarPhysics::throttleTorque()` latches its rev-cut flag when `engineRpm >= revLimit` and clears it
only when `engineRpm < revLimit - 500`. With an example 8,000 rpm limit, 8,000 trips the limiter,
7,500 leaves it latched, and 7,499 clears it. For drive torque 100, drag torque 10, full throttle 1,
and no power cap, the routine outputs −10 while cut and `1 * (100 + 10) - 10 = 100` once cleared.

Basis: source
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/race/turbo_throttle.cpp`, `CarPhysics::throttleTorque()`; `src/core/race/engine_params.cpp`, `EngineParams::limitTorque()`; `include/core/race/car_physics.h`.

### Differential types 6 and 7 remove more than they redistribute

Inside the active forward-speed window of 10–180 km/h, `scaleWheelForces()` multiplies the
absolute yaw-control magnitude by `3.8197186f` and clamps the product to 1. With positive
saturated control and `diffInitial = 16`, the transfer quantity is 16. When both driven wheels
turn at speed 8, the biased target speed is `8 + 8 / 8 = 9`; the right wheel gains
`16 * 0.4375 = 7` while the left wheel loses `16 * 0.5625 = 9`, reducing the summed wheel force by
2. When right wheel speed already equals the target, neither wheel is adjusted.

Basis: source
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/race/drive_distribution.cpp`, `scaleWheelForces()`, `TransmissionParams::diffType`, `diffInitial`, `TireForces::total`.

### Full suspension extension returns negative preload with zero wheel load

`CarStateSub::applySpring()` takes its full-extension early return only on strict
`travel > upperLimit`. With upper limit 1, requested travel 1.25, and preload 40, the routine
clamps stored travel to 1, zeros suspension speed and damping, sets spring force and return value
to −40, and zeroes wheel load. At exact `travel == 1`, the normal spring and damping equations
still run. At the opposite compression stop, stored height is clamped, but velocity is computed
from the unclamped requested travel.

Basis: source
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/race/suspension.cpp`, `CarStateSub::applySpring()`, `SuspensionParams::damping()`, `WheelState`.

### A zero drag-area field selects a geometric estimate rather than zero drag

In `CarParamsSub::configure()`, a zero `dragAreaRaw` field substitutes the geometric estimate
`width * height * draftRange * 0.5`. With width 2, height 1.5, and `draftRange = 1`, that estimate
is 1.5; combined with `dragPercent` 40% and front/rear `liftPercent` 10% and 20%, the configured
drag coefficient is `1.5 * 0.4 + (0.15 + 0.30) * 0.1 = 0.645`. A nonzero `dragAreaRaw` of 10,000
instead yields area 0.5 and coefficient 0.215. This describes configured aerodynamic coefficients
rather than live force integration.

Basis: source
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/race/car_params_setup.cpp`, `CarParamsSub::configure()`, `CarEngineSpec::dragAreaRaw`, `dragPercent`, `liftPercent`, `downforceDrag`.

### A tire below the fresh range gets a different grip value from a fresh tire

Tire wear preset 1 sets initial wear to `−2 * 10000 = −20,000` with 6% initial loss, maximum wear
to `42 * 10000 = 420,000`, and final loss to 30%. With wear enabled, pit bit `0x10` clear, and a
surface grip floor below 0.70, a synthetic wear value of −20,001 yields multiplier 1.0 and signed
wear code −128. At −20,000 it yields multiplier 0.94 and code −63; at 0 it reaches multiplier 1.0
and code 0. At 420,001, wear clamps to 420,000 and the multiplier clamps to 0.70 before applying
the surface floor. The below-range input is a boundary vector rather than a normal wear trajectory.

Basis: source
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/race/battle_assist.cpp`, `configureRaceAssist()`; `src/core/race/tire_state.cpp`, `initFreshTireState()`; `include/core/race/dynamics_conductor.h`, `FreshTireState`; `src/core/race/wheel_grip.cpp`, `applyWearGrip()`.

### The AI speed floor is an alternative to the top-speed test

`driverCurveSpeed()` evaluates `cornerRoot()` across three square-root passes. With effective
input force 16 and zero downforce, each pass evaluates to 4; with speed multiplier 1 and zero line
offsets, the candidate speed is 4. If the car's top speed is 40, the top-speed check falls through
to the `else` branch, which raises the speed to the floor `5.555556` (20 km/h). If top speed is
synthetically 3, the first branch returns 3 immediately without applying the floor. The upper and
lower limits are mutually exclusive branches rather than two independent clamps.

Basis: source
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/race/driver_line_speed.cpp`, `cornerRoot()`, `withOffsets()`, `driverCurveSpeed()`, `LineTuning`.

### Pit membership includes endpoints that the main-line penalty test excludes

Both `CarPhysics::inPitLane()` and `isInMainRunLineRange()` add one lap length when progress is
below half the course length. On a 1,000-unit course at progress 20, the comparison coordinate is
1,020. With pit state 2 and endpoints 980 and 1,020, `inPitLane()` returns true on the inclusive
boundary. With six run-line points, zero margin, and identical bounds at points 1 and 4,
`isInMainRunLineRange()` fails on equality because its inequalities are strict. Inside
`updateTrackLimits()`, the four-flagged-wheel path therefore skips its penalty query at that
endpoint, while the separate four-off-track-wheel path still runs; if both paths return 1 and 2,
the routine takes the maximum (2) rather than summing them.

Basis: source
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/race/pit_events.cpp`, `CarPhysics::inPitLane()`; `src/core/ai/course_line_range.cpp`, `isInMainRunLineRange()`; `src/core/race/contact_notifications.cpp`, `updateTrackLimits()`.

## Replays, graphics and audio

### A replay can advance its clock without stepping any car

`updateReplayCars()` subtracts `stepsPerFrame` from every car's `timeOffset` and treats strictly
negative values as due; exact zero is not due. Given two offsets `[0.5, 0.75]` and scale 0.5, the
updated offsets are `[0, 0.25]`: the replay clock and pair history advance, yet `updateCarFrame()`
runs for neither car. The next call produces negative offsets and adds 1 to each, restoring
`[0.5, 0.75]` and stepping the group. A single due car is sufficient to enter the simulation loop;
`skipFirst` shifts the loop's starting car index without altering the initial due scan.

Basis: source
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/race/conductor.cpp`, `updateReplayCars()`, `stepsPerFrame`, `timeOffset`; `src/core/race/wheel_grip.cpp`, `updateCarFrame()`.

### Unaligned matrix input repeats the first low half in every row

`copyMatrix` branches on the low four address bits of the source pointer. In the unaligned input
path (`.LcopyUnaligned`), each subsequent `pcpyld` instruction reads register `$8` as its low
doubleword instead of advancing to the new row's low half. For four rows with doubleword pairs
`(1, 2)`, `(3, 4)`, `(5, 6)`, `(7, 8)` written to an aligned destination, the output is `(1, 2)`,
`(1, 4)`, `(1, 6)`, `(1, 8)`. Independently, the unaligned destination path
(`.LcopyStoreUnaligned`) pairs the store at displacement 16 with `sdl` at displacement 167 instead
of 23, a 144-byte displacement offset. No runtime incidence of unaligned callers is asserted.

Basis: source
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/graphics/copy_matrix.s`, `copyMatrix`, `copyUnalignedMatrix`, `.LcopyUnaligned`, `.LcopyStoreUnaligned`.

### VU1 upload counts exceed the stored instruction count by one

The VU1 program `pglMicrocode` is 15,784 bytes long, or 1,973 eight-byte microinstructions.
`pglLoadMicrocode()` rounds byte length up to 16-byte DMA quadwords and doubles that count via
`((15784 + 15) >> 4) << 1 = 1974` instruction units. Splitting 1,974 into 256-instruction VIF
`MPG` packets produces seven full packets (each encoded with count byte 0) and a final packet of
182 instructions (`0xb6`). The DMA chain therefore transfers 15,792 bytes, eight bytes past the
declared array size, as a transport rounding artifact rather than an extra authored instruction.

Basis: source
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/graphics/pgl_display.cpp`, `pglInitDisplay()`, `pglMicrocode`; `src/core/graphics/pgl_dma.cpp`, `pglLoadMicrocode()`, `tags`.

### An equal-priority, equal-age voice tie favors the last eligible slot

`pdispu2::allocateVoice()` scans all 46 SPU2 mixer slots in ascending order. Any idle slot
(state 0) wins immediately. When every slot is busy, a state-1 slot is eligible if its numeric
priority is at least the requested priority, preferring larger numeric priority values (quieter
voices under `fadePriority()`) and breaking equal-priority ties by `>=` elapsed age. With no idle
slots, request priority 100, and only slots 4 and 9 eligible at `(priority 120, age 30)`, slot 9
replaces slot 4 and invalidates its previous handle to −1. An idle slot at index 11 would win
before either busy candidate; a request with numeric priority above every busy slot returns −1.

Basis: source
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/system/mixer_update.cpp`, `pdispu2::allocateVoice()`; `src/core/system/spu_voice.cpp`, `VoiceHandle::start()`; `src/core/race/engine_sound.cpp`, `fadePriority()`.

### Split-screen sound placement tests a zero guard after every projection

`updateRaceEntrySound()` initializes a local `splitPlacement` flag to 0 and tests
`if (split && splitPlacement)` twice: once immediately after projecting the car body position and
again inside the four-wheel loop after projecting each wheel contact position. Because
`splitPlacement` is never reassigned, both branches are dead at runtime and never overwrite
`position` with `atListener` and zeroed coordinates. The retail CORE binaries nevertheless keep
both post-projection split tests and a 1,296-byte stack frame; removing the guard, passing zero
through an inline helper, ternary selection, dead local reads, and self-assignment all cause EE
GCC to drop both branches and alter the stack frame (see also
[compiler constructs](kept-constructs.md)).

Basis: source
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/race/race_entry.cpp`, `updateRaceEntrySound()`, `atListener`, `projectParticle()`.
