---
schema: monograph.findings.v1
slug: regional-revisions
title: Regional revision deltas (Japan v1.01, North America v1.10, Europe v2.00)
kind: regional-delta
status: evidenced
basis: [source, build-diff, runtime]
builds: [japan-v1.01, usa-v1.10, europe-v2.00]
order: 20
---

# Regional revision deltas (Japan v1.01, North America v1.10, Europe v2.00)

> **Abstract.** Across its three retail masters, Gran Turismo 3: A-Spec evolves linearly from Japan v1.01 (`CORE_JP`) to North America v1.10 (`CORE_US`) to Europe v2.00 (`CORE_EU`). North America fixes Japan's save-clock timestamp zeroing, collinear pit-friction `eeRsqrtf(0)` call, and `"All manufactures"` boot typo while introducing localized unit conversion (with a showroom measured-torque bug), regional hidden-car filtering, and hardware-seeded garage RNG; Europe then adapts timing and display bounds to 50 Hz / 512-line PAL, fixes the hidden-preset exhaustion counter, adds the sixth `SETTING_UNIT_LAPS` translation key, and changes full license-table tie insertion from `<=` to strict `<`.

Compile-time capability flags live in `include/gt3/edition.h`; reward-RNG and regional prize-car substitution deltas live in the companion [RNG, prize-car roulette, and reward draws](rng-and-prize-cars.md) dossier.

## Functional verdict

| Question | Practical outcome across regions | Scope |
| --- | --- | --- |
| Can i.LINK multiplayer transmit the upper version byte of `pdi1394::id`? | **No in any region.** Cumulative right-shifts drop byte 2 before transmission (`01 00 00 00` JP, `02 00 00 00` US, `03 00 00 00` EU instead of `03 00 02 00`). | All three releases |
| Does switching to a language with an empty `SETTING_UNIT_LAPS` entry fall back to English? | **No in Europe.** `updateLanguagePaths()` leaves the previous language's string pointer active instead of restoring the built-in `%d lap(s)` default. | EU v2.00 (`SETTING_UNIT_LAPS` absent in JP/US) |
| Can a successful save-clock read still zero out both save timestamps? | **Only in Japan v1.01.** Nonzero `sceCdReadClock` status clears creation and modification timestamps; US and EU call `readSystemClock()` without that zeroing path. | JP v1.01 vs US v1.10, EU v2.00 |
| Does tying the 6th-place time on a full license table record your run? | **Yes in JP and US; rejected in EU.** JP/US test `<=` (inserting at index 5); EU tests strict `<` and returns `-1`. | JP v1.01, US v1.10 vs EU v2.00 |
| Does the showroom display measured peak torque accurately in `ft.lb`? | **No in US and EU.** `ShowRoomCar::peakTorque()` routes measured torque through `RaceUnits::power()` while printing `torqueLabel()`, turning `30 kgf.m` into `29.5 ft.lb` instead of `217.0 ft.lb`. | US v1.10, EU v2.00 (JP returns `300` directly) |
| Is the license stopping test more forgiving in Europe? | **Yes in speed limit, with slightly coarser finish ticks.** EU allows `1.5 / 3.6` m/s (`+60` ticks -> `1,020`) versus `1.0 / 3.6` m/s (`+50` ticks -> `1,016`) in JP/US. | EU v2.00 vs JP v1.01, US v1.10 |
| Did the retail boot disclaimer screen change visually between regions? | **Yes, confirmed by live EE framebuffer captures.** JP prints `"All manufactures"` (640×448 NTSC); US fixes `"All manufacturers"` and adds the SCEA trademark line; EU switches to `"colours"`, SCEE attribution, and 640×512 PAL. | All three releases (runtime-verified) |

## Edition capability summary

| Subsystem behavior | Japan v1.01 (`CORE_JP`) | North America v1.10 (`CORE_US`) | Europe v2.00 (`CORE_EU`) |
| --- | --- | --- | --- |
| Video timing (`VideoFrameRate` / height) | 60 Hz / 448 (`NTSC`) | 60 Hz / 448 (`NTSC`) | 50 Hz / 512 (`PAL`) |
| `pdi1394` nominal ID -> wire bytes | `0x10001` -> `01 00 00 00` | `0x20002` -> `02 00 00 00` | `0x20003` -> `03 00 00 00` |
| Arcade idle expiry (`AttractFrames`) | Update 3,601 (`3,600` limit) | Update 3,601 (`3,600` limit) | Update 3,001 (`3,000` limit) |
| Sixth setting key (`SETTING_UNIT_LAPS`) | Absent | Absent | Present (empty entry retains prior string) |
| Save clock timestamp zeroing | Nonzero `sceCdReadClock` status zeros dates | Uses `readSystemClock()` (no zeroing) | Uses `readSystemClock()` (no zeroing) |
| Full license table tie insertion | Inserts (`<=`) | Inserts (`<=`) | Rejects (`<`, returns `-1`) |
| Showroom measured torque path | Direct `kgf.m` return | Calls `RaceUnits::power()` + `torqueLabel()` | Calls `RaceUnits::power()` + `torqueLabel()` |
| Hidden preset grid exhaustion | Leaves hidden unused | Marks hidden used, `remaining` unchanged | Marks hidden used and decrements `remaining` |
| Collinear pit friction normalizer | Calls `eeRsqrtf(0)` | Guards zero squared length -> `(0, 0, 0)` | Guards zero squared length -> `(0, 0, 0)` |
| License stopping speed limit / ticks | `1.0 / 3.6` m/s (`+50` ticks -> `1,016`) | `1.0 / 3.6` m/s (`+50` ticks -> `1,016`) | `1.5 / 3.6` m/s (`+60` ticks -> `1,020`) |
| Movie audio frame-0 RPC window | Single MPEG RPC path | `0–50,055` µs (`margin = 16,685` µs) | `0–60,000` µs (`margin = 20,000` µs) |

## Network and link layer

### A link identifier loses the upper version byte before transmission

**Effect.** Although each region passes a distinct major/minor link identifier (`0x10001` JP, `0x20002` US, `0x20003` EU), only the low byte survives onto the wire (`01 00 00 00`, `02 00 00 00`, `03 00 00 00`); the major-version byte `0x01` or `0x02` is always zeroed before transmission.

**Mechanism.** The `pdi1394` constructor packs its four-byte wire ID by shifting the already shifted unsigned value right by `0`, `8`, `16`, and `24` bits on successive stores instead of shifting the original value. In Europe (`0x20003`), byte 0 receives `0x03`, the variable shifts right by 8 to `0x200` so byte 1 receives `0x00`, and shifting `0x200` right by 16 yields `0x00` for bytes 2 and 3.

```bytefield
v1
bytes 4 endian=little title="pdi1394::id wire bytes for Europe (0x20003): cumulative shift drops byte 2"
field name="id[0] = v >> 0" offset=0 size=1 value="0x03"
field name="id[1] = (v >>= 8)" offset=1 size=1 value="0x00"
field name="id[2] = (v >>= 16)" offset=2 size=1 value="0x00 (was 0x02)"
field name="id[3] = (v >>= 24)" offset=3 size=1 value="0x00"
```

**Boundary cases.** `checkIds()` compares the four bytes only for packets tagged `64`, so an absent tag does not by itself register a version mismatch.

Basis: source, build-diff
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/system/port_startup.cpp`, `initializeLinkLayer()`; `include/core/system/link_protocol.h`, `pdi1394::id`; `src/core/system/pdi1394.cpp`, `pdi1394::pdi1394()`, `sendId()`, `checkIds()`.

## Menus, localization, saves, and license records

### Arcade idle expiry is one update later than the nominal minute

**Effect.** Leaving the arcade menu untouched expires one update past one full minute (update 3,601 at 60 Hz NTSC; update 3,001 at 50 Hz PAL).

**Mechanism.** `AttractControl::begin()` sets `AttractFrames` to `3,600` (60 Hz) or `3,000` in Europe (50 Hz) and resets the idle counter to `0`. On each update without input or forced expiry, the routine increments the counter before testing strict `>`.

**Boundary cases.** Pressing a button resets the counter to `0` before the same update increments it to `1`. Inside `pushStart()`, the confirm-button check executes ahead of cancel.

Basis: source, build-diff
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/menu/arcade_attract.cpp`, `AttractFrames`, `AttractControl::begin()`, `ArcadeControl::pushStart()`, `ArcadeControl::runAttract()`; `src/core/menu/control_base.cpp`, `ControlBase::onUpdate()`.

### An empty translation can preserve the previous language

**Effect.** In Europe, switching from a language that translates `SETTING_UNIT_LAPS` to a language whose entry has length `0` keeps displaying the previous language's string instead of reverting to the built-in English default (`%d lap(s)`).

**Mechanism.** Outside Japan, `updateLanguagePaths()` constructs each `catalogue_key` lookup against `text/realtime.dat` and replaces the current table pointer only when the entry exists and has nonzero length; it never restores the built-in English defaults beforehand.

**Boundary cases.** Japan and North America do not include that sixth setting key (`SETTING_UNIT_LAPS`).

Basis: source, build-diff
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/system/language_info.cpp`, `setLanguage()`; `src/core/menu/message_catalog.cpp`, `updateLanguagePaths()`, `messageCatalogs`; `src/core/menu/setting_messages.cpp`, `SettingKeys`, `SettingTranslations`, `SETTING_LAPS`.

### Japan can zero both save timestamps after a successful clock call

**Effect.** In Japan v1.01, a save written when `sceCdReadClock` returns success with a nonzero clock status byte stores all-zero creation and modification dates; North America and Europe do not clear timestamps on that path.

**Mechanism.** In Japan, `CardDates::setCurrentTime()` loops up to four times polling `sceCdReadClock`, requesting page mode `20` on each failed read. A successful return exits the retry loop, but if the returned clock status byte is nonzero, the routine zeros every creation timestamp field, copies it to the modification timestamp, and returns `0`.

**Boundary cases.** Four failed reads take the same zeroing path. North America and Europe call `readSystemClock()` without that status check. On a normal read, a decoded BCD year of `1` becomes `2001`.

Basis: source, build-diff
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/menu/memorycard/file.cpp`, `CardDates::setCurrentTime()`, `CardClock`, `CardTimestamp`.

### A full license table can reject a tie in Europe alone

**Effect.** Matching the slowest recorded time on a full six-entry license leaderboard inserts the new run at slot 6 (index 5) in Japan and North America, but discards the run in Europe.

**Mechanism.** The six-slot license table uses `0x157529ff` as its empty sentinel. Given a full ascending table `[10, 20, 30, 40, 50, 60]`, inserting a tied time of `60` breaks at zero-based index `5` in Japan and North America because they test `<=`. Europe tests strict `<`, advances to index `6`, and returns `-1` without inserting.

**Boundary cases.** A new time of `30` lands at index `3` in Europe and index `2` elsewhere. `LicenseResults::insertTime()` shifts only the time array; driver names and car codes are inserted by separate routines.

Basis: source, build-diff
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/garage/license_record.cpp`, `LicenseResults::clear()`, `LicenseResults::insertTime()`, `insertDriverName()`, `insertCarCode()`; `include/core/garage/license_records.h`.

## Showroom, event grids, and race timing

### Showroom measured torque takes the power conversion path

**Effect.** In North America and Europe under imperial (`ft.lb`) units, showroom peak torque read from a measured engine curve under-reports by roughly 7.3× (`30 kgf.m` displays as `29.5 ft.lb` instead of `217.0 ft.lb`), because the value is converted as horsepower while still labelled as torque.

**Mechanism.** Outside Japan, `ShowRoomCar::peakTorque()` converts the measured peak of the engine curve through `RaceUnits::power()` rather than `RaceUnits::torque()`, while formatting it with `RaceUnits::torqueLabel()`. Under region 2 (North American units), a measured peak of `30 kgf.m` evaluates `295` (`29.5 ft.lb`), whereas a rated database input of `300` passes through the torque path as `2170` (`217.0 ft.lb`).

```math
v1
measured: t_us = int(30 * 10 * 0.98619)
rated: t_rated = int(300 * 7.2329 + 0.1)
```

**Boundary cases.** Japan returns `300` directly in `kgf.m` for the measured case without passing through `RaceUnits::power()`.

Basis: source, build-diff
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/race/show_room_car.cpp`, `ShowRoomCar::peakTorque()`; `src/core/race/race_units.cpp`, `RaceUnits::setRegion()`, `power()`, `torque()`, `torqueLabel()`; `src/core/menu/race_units_dispatch.cpp`, `setRaceUnitsRegionForIndex()`.

### A hidden preset can exhaust the US grid search before its counter reaches zero

**Effect.** If a preset pool has fewer visible entries than requested grid slots, North America's `PresetSelector::choosePresets()` can exhaust all free slots while `remaining` is still nonzero, whereas Europe decrements `remaining` for hidden entries so it exits cleanly and falls back to a raw draw.

**Mechanism.** Consider a two-car preset pool with visibility `[visible, hidden]` when two grid slots are requested. In North America, `choosePresets()` marks hidden entries as used (`[0, 1]`) while leaving `remaining` at `2`. Picking the visible car produces `[1, 1]` with `remaining = 1`, leaving no free index for the next modulo-2 scan. Europe decrements `remaining` for hidden entries (`GT3_PRESET_GRID_TRACKS_HIDDEN = 1`, starting at `1`), so once `remaining` hits `0` the routine bypasses the scan and takes a raw draw that can select the hidden car.

**Boundary cases.** Japan leaves both entries unused. This is a conditional input analysis; no retail event table is claimed to trigger the exhaustion.

Basis: source, build-diff
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `include/gt3/edition.h`, `GT3_PRESET_GRID_TRACKS_HIDDEN`; `src/core/race/race_information.cpp`, `PresetSelector::choosePresets()`, `chooseRange()`, `raceGridSeed`; `src/core/garage/regulation_database.cpp`, `isCarHiddenByRegion()`.

### Collinear motion bypasses reciprocal normalization outside Japan

**Effect.** When horizontal velocity is strictly collinear with the pit contact normal and vertical velocity is zero, North America and Europe short-circuit to `(0, 0, 0)`, whereas Japan invokes `eeRsqrtf(0)`.

**Mechanism.** `computePitFriction()` projects horizontal velocity onto the contact normal and subtracts velocity to obtain the tangent vector. For normal `(1, 0)`, horizontal velocity `(3, 0)`, and `velocityZ = 0`, the projection scale is `3` and the tangent vector is `(0, 0, 0)`. North America and Europe detect zero squared length and write three zeros directly; Japan passes zero squared length into `eeRsqrtf()`.

**Boundary cases.** This documents the divergent Emotion Engine code path without predicting a host IEEE result.

Basis: source, build-diff
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/race/pit_solver.cpp`, `computePitFriction()`, `PitVec2`, `PitSlot::velocityZ`.

### The stopping test accepts its speed limit and uses it to time the finish

**Effect.** License stopping tests register a stop at up to `1.5 km/h` (`1.5 / 3.6` m/s) in Europe versus `1.0 km/h` (`1.0 / 3.6` m/s) in Japan and North America, and a stop right at the threshold adds a full frame's worth of interpolation ticks (`60` ticks -> `1,020` in Europe vs `50` ticks -> `1,016` in NTSC).

**Mechanism.** In license mode 1, once finish and penalty guards pass, `checkLowSpeedContacts()` requires bit 4 set on all four wheel contact bytes and tests speed `<= contactSpeedLimit`. Speed equal to the limit passes with ratio `1`, adding `3000 / 50 = 60` ticks in Europe or `3000 / 60 = 50` ticks elsewhere inside `DynamicsConductor::onLicenseCarFinish()`.

**Boundary cases.** From a `3,000`-tick base with zero prior offset, integer division by `3` yields `3060 / 3 = 1020` in Europe and `3050 / 3 = 1016` elsewhere. Only three marked wheels fail even at complete rest.

Basis: source, build-diff
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/race/low_speed_contacts.cpp`, `checkLowSpeedContacts()`; `src/core/race/license_finish.cpp`, `updateLicenseCar()`, `DynamicsConductor::onLicenseCarFinish()`; `include/core/race/car_physics.h`, `contactSpeedLimit`, `raceTicksPerFrame`.

## Video playback and startup timing

### Boot splash text fixes Japan's "manufactures" typo and shifts from 640x448 NTSC to 640x512 PAL

**Effect.** All three retail boot loaders render visibly distinct disclaimer screens: Japan ships with the misspelling `"All manufactures"`, North America corrects it and adds the SCEA trademark sentence, and Europe switches to British spelling (`"colours"`), SCEE attribution, and 512-line PAL framing.

**Mechanism.** Direct framebuffer captures of the three boot loaders (`SCPS_150.09`, `PBPX_955.03`, and `SCES_502.94`) running `Boot::drawSlide()` in the deterministic Emotion Engine emulator confirm:

- **Japan v1.01 (`SCPS_150.09`, 640×448 NTSC, frame 149):** uses `GT3_STARTUP_IMAGE_SCEI = 1`, prints `"shapes, colors and performance"` and `"© 2001 Sony Computer Entertainment Inc."`, omits the regional trademark sentence, and misspells `"manufacturers"` as `"All manufactures"`.
- **North America v1.10 (`PBPX_955.03`, 640×448 NTSC, frame 149):** keeps American spelling (`"colors"`), inserts `"Gran Turismo is a trademark of Sony Computer Entertainment America Inc."`, and corrects the typo to `"All manufacturers"`.
- **Europe v2.00 (`SCES_502.94`, 640×512 PAL, frame 123):** uses `GT3_STARTUP_IMAGE_SCEE = 1` and `GT3_PAL_VIDEO = 1`, switches to 512-line PAL framing (`VideoHeight = 512`), adopts British spelling (`"colours"`), and attributes `"Sony Computer Entertainment Europe."`.

Basis: source, build-diff, runtime
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `include/gt3/edition.h`, `GT3_STARTUP_IMAGE_SCEI`, `GT3_STARTUP_IMAGE_SCEE`, `GT3_PAL_VIDEO`; `include/core/system/video_mode.h`, `VideoHeight`; `src/loader/splash.cpp`, `Boot::displayThread()`, `Boot::drawSlide()`, `slides`.
Figure: (a) gt3-boot-jp-f149; (b) gt3-boot-us-f149; (c) gt3-boot-eu-f123

### Movie audio starts with an asymmetric time window

**Effect.** Outside Japan, the first active movie frame skips sending an audio RPC entirely, and frame 0 requests an asymmetric forward-only window (`0–50,055` µs in US NTSC; `0–60,000` µs in EU PAL) rather than a symmetric margin around zero.

**Mechanism.** `loadGtmodeRenderAssets()` handles GS field 4 by reading `m_frame` and then post-incrementing it. `MpegSurface::open()` initializes `m_frame` to `-1`, so the first active call skips sending an audio window. In Europe (`40,000` µs per frame, `20,000` µs margin), frame 0 computes `start = 0` and skips subtracting the margin because `start < margin`, sending `0–60,000` µs; frame 1 sends `20,000–100,000` µs. In North America (margin `16,685` µs), integer division gives frame 0 an end of `50,055` µs (`2000000000 / 59933 + 16685`).

**Boundary cases.** These bounds describe the EE RPC arguments passed to `pdimpeg::sendAudio()`, not measured IOP playback latency.

Basis: source, build-diff
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/menu/mpeg_surface.cpp`, `MpegSurface::open()`, `loadGtmodeRenderAssets()`, `playPageMovie()`; `src/core/system/pdi_mpeg_rpc.cpp`, `pdimpeg::sendAudio()`; `src/core/menu/menu_movie_play.cpp`, `MovieRender::draw()`.
