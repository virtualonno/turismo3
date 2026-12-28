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

This dossier catalogs the source-verified behavioral divergences between the three retail releases of Gran Turismo 3: A-Spec: Japan v1.01 (`SCPS_150.09` / `CORE_JP`), North America v1.10 (`PBPX_955.03` / `CORE_US`), and Europe v2.00 (`SCES_502.94` / `CORE_EU`). Compile-time capability flags live in `include/gt3/edition.h`; reward-RNG and regional prize-car substitution deltas live in the companion [RNG, prize-car roulette, and reward draws](rng-and-prize-cars.md) dossier.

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
| Movie audio frame-0 RPC window | Single MPEG RPC path | `0..50,055` µs (`margin = 16,685` µs) | `0..60,000` µs (`margin = 20,000` µs) |

## Network and link layer

### A link identifier loses the upper version byte before transmission

The `pdi1394` constructor packs its four-byte wire ID by shifting the already shifted unsigned value right by `0`, `8`, `16`, and `24` bits on successive stores instead of shifting the original value. In Europe, where the identifier starts at `0x20003`, byte 0 receives `0x03`, the variable shifts right by 8 to `0x200` so byte 1 receives `0x00`, and shifting `0x200` right by 16 yields `0x00` for bytes 2 and 3. The transmitted ID bytes are `03 00 00 00` instead of `03 00 02 00`; North America (`0x20002`) and Japan (`0x10001`) similarly emit `02 00 00 00` and `01 00 00 00`. `checkIds()` compares the four bytes only for packets tagged `64`, so an absent tag does not by itself register a version mismatch.

```bytefield
v1
bytes 4 endian=little title="pdi1394::id wire bytes for Europe (0x20003): cumulative shift drops byte 2"
field name="id[0] = v >> 0" offset=0 size=1 value="0x03"
field name="id[1] = (v >>= 8)" offset=1 size=1 value="0x00"
field name="id[2] = (v >>= 16)" offset=2 size=1 value="0x00 (was 0x02)"
field name="id[3] = (v >>= 24)" offset=3 size=1 value="0x00"
```

Basis: source, build-diff
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/system/port_startup.cpp`, `initializeLinkLayer()`; `include/core/system/link_protocol.h`, `pdi1394::id`; `src/core/system/pdi1394.cpp`, `pdi1394::pdi1394()`, `sendId()`, `checkIds()`.

## Menus, localization, saves, and license records

### Arcade idle expiry is one update later than the nominal minute

`AttractControl::begin()` sets `AttractFrames` to `3,600` (60 Hz) or `3,000` in Europe (50 Hz) and resets the idle counter to `0`. On each update without input or forced expiry, the routine increments the counter before testing strict `>`. At `3,000` European updates the timer has not yet expired; update `3,001` sets the expiry flag, while NTSC builds cross on update `3,601`. Pressing a button resets the counter to `0` before the same update increments it to `1`. Inside `pushStart()`, the confirm-button check executes ahead of cancel.

Basis: source, build-diff
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/menu/arcade_attract.cpp`, `AttractFrames`, `AttractControl::begin()`, `ArcadeControl::pushStart()`, `ArcadeControl::runAttract()`; `src/core/menu/control_base.cpp`, `ControlBase::onUpdate()`.

### An empty translation can preserve the previous language

Outside Japan, `updateLanguagePaths()` constructs each `catalogue_key` lookup against `text/realtime.dat` and replaces the current table pointer only when the entry exists and has nonzero length; it never restores the built-in English defaults beforehand. For Europe's sixth setting key `SETTING_UNIT_LAPS` (built-in default `%d lap(s)`), installing one nonempty translation and then switching to a language block whose entry has length `0` leaves the earlier translation active. Japan and North America do not include that sixth setting key.

Basis: source, build-diff
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/system/language_info.cpp`, `setLanguage()`; `src/core/menu/message_catalog.cpp`, `updateLanguagePaths()`, `messageCatalogs`; `src/core/menu/setting_messages.cpp`, `SettingKeys`, `SettingTranslations`, `SETTING_LAPS`.

### Japan can zero both save timestamps after a successful clock call

In Japan, `CardDates::setCurrentTime()` loops up to four times polling the CD/DVD clock (`sceCdReadClock`), requesting page mode `20` on each failed read. A successful return exits the retry loop, but if the returned clock status byte is nonzero, the routine still zeros every creation timestamp field, copies the zeroed creation timestamp to the modification timestamp, and returns `0`. Four failed reads take the same zeroing path. North America and Europe call `readSystemClock()` without that status check. On a normal read, a decoded BCD year of `1` becomes `2001`.

Basis: source, build-diff
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/menu/memorycard/file.cpp`, `CardDates::setCurrentTime()`, `CardClock`, `CardTimestamp`.

### A full license table can reject a tie in Europe alone

The six-slot license table uses `0x157529ff` as its empty sentinel. Given a full ascending table `[10, 20, 30, 40, 50, 60]`, inserting a tied time of `60` breaks at zero-based index `5` in Japan and North America because they test `<=`. Europe tests strict `<`, advances to index `6`, and returns `-1` without inserting. A new time of `30` lands at index `3` in Europe and index `2` elsewhere. `LicenseResults::insertTime()` shifts only the time array; driver names and car codes are inserted by separate routines.

Basis: source, build-diff
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/garage/license_record.cpp`, `LicenseResults::clear()`, `LicenseResults::insertTime()`, `insertDriverName()`, `insertCarCode()`; `include/core/garage/license_records.h`.

## Showroom, event grids, and race timing

### Showroom measured torque takes the power conversion path

In North America and Europe, `ShowRoomCar::peakTorque()` converts the measured peak of the engine curve through `RaceUnits::power()` rather than `RaceUnits::torque()`, while formatting it with `RaceUnits::torqueLabel()`. Under region 2 (North American units), a measured peak of `30 kgf.m` evaluates `295` (displayed as `29.5 ft.lb`), whereas a rated database input of `300` passes through the torque path as `2170` (`217.0 ft.lb`). Japan returns `300` directly for the measured case.

```math
v1
measured: t_us = int(30 * 10 * 0.98619)
rated: t_rated = int(300 * 7.2329 + 0.1)
```

Basis: source, build-diff
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/race/show_room_car.cpp`, `ShowRoomCar::peakTorque()`; `src/core/race/race_units.cpp`, `RaceUnits::setRegion()`, `power()`, `torque()`, `torqueLabel()`; `src/core/menu/race_units_dispatch.cpp`, `setRaceUnitsRegionForIndex()`.

### A hidden preset can exhaust the US grid search before its counter reaches zero

Consider a two-car preset pool with visibility `[visible, hidden]` when two grid slots are requested. In North America, `PresetSelector::choosePresets()` marks hidden entries as used (`[0, 1]`) while leaving `remaining` at `2`. Picking the visible car produces `[1, 1]` with `remaining = 1`, leaving no free index for the next modulo-2 scan. Europe decrements `remaining` for hidden entries (`GT3_PRESET_GRID_TRACKS_HIDDEN = 1`, starting at `1`), so once `remaining` hits `0` the routine bypasses the scan and takes a raw draw that can select the hidden car. Japan leaves both entries unused. This is a conditional input analysis; no retail event table is claimed to trigger the exhaustion.

Basis: source, build-diff
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `include/gt3/edition.h`, `GT3_PRESET_GRID_TRACKS_HIDDEN`; `src/core/race/race_information.cpp`, `PresetSelector::choosePresets()`, `chooseRange()`, `raceGridSeed`; `src/core/garage/regulation_database.cpp`, `isCarHiddenByRegion()`.

### Collinear motion bypasses reciprocal normalization outside Japan

`computePitFriction()` projects horizontal velocity onto the contact normal and subtracts velocity to obtain the tangent vector. For normal `(1, 0)`, horizontal velocity `(3, 0)`, and `velocityZ = 0`, the projection scale is `3` and the tangent vector is `(0, 0, 0)`. North America and Europe detect the zero squared length and write three zeros directly; Japan still passes zero squared length into `eeRsqrtf()`. This documents the divergent EE code path without predicting a host IEEE result.

Basis: source, build-diff
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/race/pit_solver.cpp`, `computePitFriction()`, `PitVec2`, `PitSlot::velocityZ`.

### The stopping test accepts its speed limit and uses it to time the finish

In license mode 1, once finish and penalty guards pass, `checkLowSpeedContacts()` requires bit 4 set on all four wheel contact bytes and tests speed `<= contactSpeedLimit` (`1.5 / 3.6` m/s in Europe, `1.0 / 3.6` m/s elsewhere). Speed exactly equal to the limit passes with ratio `1`, adding `3000 / 50 = 60` ticks in Europe or `3000 / 60 = 50` ticks elsewhere inside `DynamicsConductor::onLicenseCarFinish()`. From a `3,000`-tick base with zero prior offset, integer division by `3` yields `3060 / 3 = 1020` in Europe and `3050 / 3 = 1016` elsewhere. Only three marked wheels fail even at rest.

Basis: source, build-diff
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/race/low_speed_contacts.cpp`, `checkLowSpeedContacts()`; `src/core/race/license_finish.cpp`, `updateLicenseCar()`, `DynamicsConductor::onLicenseCarFinish()`; `include/core/race/car_physics.h`, `contactSpeedLimit`, `raceTicksPerFrame`.

## Video playback and startup timing

### Boot splash text fixes Japan's "manufactures" typo and shifts from 640x448 NTSC to 640x512 PAL

Direct framebuffer captures of the three boot loaders (`SCPS_150.09`, `PBPX_955.03`, and `SCES_502.94`) running `Boot::drawSlide()` in the deterministic Emotion Engine emulator confirm three distinct retail splash screens across regions:

- **Japan v1.01 (`SCPS_150.09`, 640×448 NTSC, frame 149):** uses `GT3_STARTUP_IMAGE_SCEI = 1`, prints `"shapes, colors and performance"` and `"© 2001 Sony Computer Entertainment Inc."`, omits the regional trademark sentence, and misspells `"manufacturers"` as `"All manufactures"`.
- **North America v1.10 (`PBPX_955.03`, 640×448 NTSC, frame 149):** keeps American spelling (`"colors"`), inserts `"Gran Turismo is a trademark of Sony Computer Entertainment America Inc."`, and corrects the typo to `"All manufacturers"`.
- **Europe v2.00 (`SCES_502.94`, 640×512 PAL, frame 123):** uses `GT3_STARTUP_IMAGE_SCEE = 1` and `GT3_PAL_VIDEO = 1`, switches to 512-line PAL framing (`VideoHeight = 512`), adopts British spelling (`"colours"`), and attributes `"Sony Computer Entertainment Europe."`.

Basis: source, build-diff, runtime
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `include/gt3/edition.h`, `GT3_STARTUP_IMAGE_SCEI`, `GT3_STARTUP_IMAGE_SCEE`, `GT3_PAL_VIDEO`; `include/core/system/video_mode.h`, `VideoHeight`; `src/loader/splash.cpp`, `Boot::displayThread()`, `Boot::drawSlide()`, `slides`.
Figure: (a) gt3-boot-jp-f149; (b) gt3-boot-us-f149; (c) gt3-boot-eu-f123

### Movie audio starts with an asymmetric time window

Outside Japan, `loadGtmodeRenderAssets()` handles GS field 4 by reading `m_frame` and then post-incrementing it. `MpegSurface::open()` initializes `m_frame` to `-1`, so the first active call skips sending an audio window. In Europe (`40,000` µs per frame, `20,000` µs margin), frame 0 computes `start = 0` and skips subtracting the margin because `start < margin`, sending `0–60,000` µs instead of `-20,000–60,000` µs; frame 1 sends `20,000–100,000` µs. In North America (margin `16,685` µs), integer division gives frame 0 an end of `50,055` µs (`2000000000 / 59933 + 16685`, sending `0–50,055` µs). These bounds describe the EE RPC arguments passed to `pdimpeg::sendAudio()`, not measured IOP playback latency.

Basis: source, build-diff
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/menu/mpeg_surface.cpp`, `MpegSurface::open()`, `loadGtmodeRenderAssets()`, `playPageMovie()`; `src/core/system/pdi_mpeg_rpc.cpp`, `pdimpeg::sendAudio()`; `src/core/menu/menu_movie_play.cpp`, `MovieRender::draw()`.
