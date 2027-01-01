# Turismo 3

A matching decompilation and disassembly of **Gran Turismo 3: A-Spec** (*グランツーリスモ3 A-spec*, Polyphony Digital / Sony Computer Entertainment, 2001) for PlayStation 2. One source tree reproduces all 54 retail disc executables across three retail releases — Japan v1.01, North America v1.10, and Europe v2.00 — as 29 unique binaries covering all 6 Emotion Engine executables (3 boot ELFs + 3 loaded flat `CORE.GT3` images) and all 16 on-disc IOP `.IRX` drivers (23 unique regional binaries across 48 disc `.IRX` slots) in C++, C, MIPS R5900/VU0 and R3000A assembly, and VU0/VU1 microcode assembly, including the linked Sony PS2 SDK 2.2.2–2.2.4, `libgcc`/`libstdc++`, and `newlib` runtime modules.

The full technical book and matching reference are published at [virtualonno.github.io/turismo3](https://virtualonno.github.io/turismo3/) ([read the book](https://virtualonno.github.io/turismo3/book/program-map.html) · [single-page / print edition](https://virtualonno.github.io/turismo3/book/complete.html)).

![Matching progress](https://github.com/virtualonno/turismo3/blob/pages/assets/progress.png?raw=true)

![Naming progress](https://github.com/virtualonno/turismo3/blob/pages/assets/naming.png?raw=true)

## Source composition and verification

| Measure | Result |
| --- | --- |
| Executables reproduced byte-exactly | `29/29` unique binaries covering all `54/54` retail disc executables: `6` EE (`SCPS_150.09`, `PBPX_955.03`, `SCES_502.94`, `CORE_JP`, `CORE_US`, `CORE_EU`) and `23` unique IOP `.IRX` binaries covering all `48` disc `.IRX` slots across Japan v1.01, North America v1.10, and Europe v2.00 (`7` Polyphony Digital + `9` Sony PS2 SDK modules; `9` byte-identical across all 3 releases, `7` unified with `-DVERSION_JP`) |
| Exact routines across all 29 binaries | `39,435 / 39,435` (`100%`: `36,944` EE + `2,491` IOP; `5,887,452 / 5,887,452` code bytes exact, `0` archive members, `0` differing bytes, `0` outside-routine bytes) |
| Compiled C/C++ source units | `1,087 / 1,145` (`94.9%`: `986` EE — `237` `.c`, `24` `.cc`, `725` `.cpp` — and `101` IOP `.c`) |
| Retained game and PDI driver `.s`/`.S` units | `13 / 1,145` (`11` EE game units with `0` numeric GPR operands + `2` IOP Polyphony Digital driver units `src/iop/pdi/libpdi/memcpy.s` and `src/iop/pdi/pdispu2/wait.s`; every unit classified with binary witness in [Assembly](docs/assembly.md)) |
| Sony SDK, newlib, and EE runtime `.s`/`.S` units | `45 / 1,145` (listed separately in [Assembly](docs/assembly.md), including the reviewed R5900 `libkernl` Timer 3 alarm kernel patch in `src/core/lib/libkernl/kpatch_alarm.S`) |
| VU0/VU1 microcode / synthetic `src/data/` | `0` data-only microcode assembly splits; `0` synthetic `src/data/` splits (VU0 and VU1 microprograms are assembled directly from reviewed `.vsm` sources in `src/shared/vu0_microcode.vsm` and `src/shared/vu1_microcode.vsm` with `0` `.raw` instructions; the `libkernl` Timer 3 alarm kernel patch is assembled from source in [Assembly](docs/assembly.md); the 16 IOP `.IRX` modules require `0` extracted retail binary payloads; only the regional startup images and reflection model remain extracted retail data in [Build identities](docs/build-identities.md)) |
| Relocation shift check | Passes 256-byte shift across all `29/29` unique executables with all relocations resolved |
| Runtime parity scope | `7/7` EE lockstep scenarios (`3,220` steps) agree between rebuilt and retail executables: 180 frames each across all 3 boot loaders (`boot_usa_v1_10`, `boot_japan_v1_01`, `boot_europe_v2_00`), 60 frames each across all 3 flat `CORE.GT3` main game engines (`boot_core_usa_v1_10`, `boot_core_japan_v1_01`, `boot_core_europe_v2_00`) through full 16-module IOP initialization, and 2,500 frames of live Super Speedway 3D arcade racing on USA v1.10 (`arcade_race_3d_usa`, cold boot through menus into acceleration, analog steering sweeps, braking, and active 3D rendering; `4,102 / 36,944` live EE routines exercised); complete championships, regional race parity beyond USA v1.10, and standalone IOP emulation parity remain outside this runtime suite |

All 29 unique executables (covering all 54 retail disc executables) relink **100% byte-exactly** from compiled source objects and extracted retail inputs (`0` differing bytes, `0` outside-routine bytes, `0` prebuilt archive members). Matching proves the emitted bytes under the pinned Sony EE GCC `2.9-ee-991111-01` and IOP GCC `2.8.1` (Tool Chain 2.0) toolchains, not recovery of original source text or every identifier spelling: where the compiler does not uniquely decide a construct, the source is a reconstruction, and descriptive names are chosen where RTTI, strings, or published libraries do not supply them ([Names](docs/names.md), [Compiler constructs](docs/kept-constructs.md)).

## Builds

### Emotion Engine executables (6 / 6)

| Program | File | Disc serial | Region / release | Role | Size (bytes) | Routines | SHA-256 |
| --- | --- | --- | --- | --- | ---: | ---: | --- |
| `SCPS` | `SCPS_150.09` | `SCPS-15009` | Japan v1.01 NTSC | Boot ELF | 276,244 | 941 | `1e062b6f1a304f3920c259216841bd59de59187ff999b2ab2cdee89e7651eca2` |
| `PBPX` | `PBPX_955.03` | `PBPX-95503` | North America v1.10 NTSC | Boot ELF | 274,836 | 913 | `00a9bec4b54ff2557c3f362de935d4416456f6a979bcd15db94ca500720c7d3b` |
| `SCES` | `SCES_502.94` | `SCES-50294` | Europe v2.00 PAL | Boot ELF | 273,172 | 913 | `1d3a9010cda8f7b483b376ae6cfe08192f966246bfe2447024c1112f4219d8ee` |
| `CORE_JP` | `CORE.GT3.bin` | `SCPS-15009` | Japan v1.01 NTSC | Loaded CORE image | 2,413,379 | 11,319 | `c6751d29f32ba9f87372fd75b54573c1f9686727e423375ea01ed1de6dd98536` |
| `CORE_US` | `CORE.GT3.bin` | `PBPX-95503` | North America v1.10 NTSC | Loaded CORE image | 2,437,603 | 11,414 | `e7a00af1e924711e2441c9c0c00ad3a1f4b3f8b251cafac644a94d059abf3645` |
| `CORE_EU` | `CORE.GT3.bin` | `SCES-50294` | Europe v2.00 PAL | Loaded CORE image | 2,444,163 | 11,444 | `5c685f61acc0033003ca70ea3d5bcf87e86d0b61a4ebbb99c1376596a0649ade` |

### IOP `.IRX` modules (23 unique binaries / 48 disc slots)

All 16 on-disc `.IRX` modules are byte-identical between North America v1.10 and Europe v2.00; 9 are byte-identical across all three releases (`PADMAN`, `LIBSD`, `PDI1394`, `LIBPDI`, `MTAPMAN`, `PDICDVD`, `SIO2MAN`, `MEM2MB`, `MEMCLEAR`), and 7 diverge in Japan v1.01 (`ILINK`, `MCMAN`, `USBD`, `PDISPU2`, `PDIUSB`, `PDISTR`, `MCSERV`, built from the same source tree via `-DVERSION_JP`). Every module's per-release size and SHA-256 digest are pinned in [Build identities](docs/build-identities.md#iop-relocatable-modules-irx).

| Module group | Modules | Unique binaries / disc slots | Exact routines |
| --- | --- | ---: | ---: |
| 7 Polyphony Digital IOP `.IRX` drivers | `LIBPDI`, `PDICDVD`, `PDI1394`, `PDISPU2`, `PDIUSB`, `PDISTR`, `MEMCLEAR` | 10 / 21 | 606 |
| 9 Sony PS2 SDK IOP `.IRX` drivers | `ILINK`, `MCMAN`, `PADMAN`, `USBD`, `LIBSD`, `MTAPMAN`, `MCSERV`, `SIO2MAN`, `MEM2MB` | 13 / 27 | 1,885 |
| **IOP total** | **All 16 on-disc `.IRX` modules** | **23 / 48** | **2,491** |

Each boot loader enters at `0x01000008`, shows its startup sequence on GS page `0x50000`, selects and RSA/SHA-512-verifies `CORE.GT3`, inflates and copies its flat load records into lower Emotion Engine RAM starting at `0x00100000`, shuts down its devices, and hands control to CORE at `0x00100008` through `_ExecPS2` with `"hot"` in `argv`. CORE loads its 16 IOP `.IRX` drivers, mounts `gt3.vol`, and drives race physics, AI, vehicle and course sound, PGL/GS/VU graphics, menus, garage and progression state, movie playback, controllers, i.LINK, memory cards, and the linked Sony runtime libraries. Conditional source blocks express only evidenced regional differences; an `#else` arm does not denote a fixed default region.

All 6 Emotion Engine executables and all 16 on-disc `.IRX` modules are reconstructed byte-exact from source. Disc archives (`GT3.VOL`), IOP replacement images (`IOPRP222.IMG`/`IOPRP224.IMG`), courses, cars, movies, and extracted retail binary payloads remain on the reader's own media and are excluded from this repository. Run `sh build.sh --help` (using `config/gt3/assets.tsv`, `config/gt3/builds.tsv`, and the per-unit tables under `config/gt3/`) to reproduce both EE ELFs/`CORE.GT3` images and all 23 unique IOP `.IRX` binaries from reader-supplied `ee-gcc 2.9-ee-991111-01` and `iop-gcc 2.8.1` (Tool Chain 2.0) binaries and SDK headers; see [Build and verification](docs/building.md) and [Build identities](docs/build-identities.md) for standalone inputs, SHA-256 digests, period compiler recipes, and linker layout rules. `.github/workflows/verify.yml` publishes the committed objdiff match reports from verified local builds without compiling in CI.

## Technical Book & Documentation

Read the full 31-chapter technical book online at [virtualonno.github.io/turismo3](https://virtualonno.github.io/turismo3/) ([start at the Program Map](https://virtualonno.github.io/turismo3/book/program-map.html) or open the [single-page / print edition](https://virtualonno.github.io/turismo3/book/complete.html)), or browse the Markdown chapters directly in [`docs/`](docs/program-map.md). The book traces control from the boot ELF handoff through every CORE subsystem alongside 38 source-verified and emulator-backed preservation findings, dedicated RNG/prize-car and regional revision dossiers, and full cross-edition behavior tables.

- [Program map](docs/program-map.md)
- [Build and verification](docs/building.md)
- [Build identities](docs/build-identities.md)
- [Formats](docs/formats.md)
- [Regional behavior](docs/history.md)
- [Preservation findings](docs/findings.md)
  - [RNG, prize-car roulette, and reward draws](docs/findings/rng-and-prize-cars.md)
  - [Regional revision deltas (Japan v1.01, North America v1.10, Europe v2.00)](docs/findings/regional-revisions.md)
- [Names](docs/names.md)
- [Assembly](docs/assembly.md)
- [Compiler constructs](docs/kept-constructs.md)
- [Loader instruction comparisons](docs/loader-instruction-witnesses.md)

### Subsystem chapters

- [Boot and display](docs/systems/boot-and-display.md)
- [Volume and streaming](docs/systems/volume-and-streaming.md)
- [Allocation and lifetimes](docs/systems/allocation-and-lifetimes.md)
- [Controllers and link](docs/systems/controllers.md)
- [Memory card and garage save](docs/systems/memory-card-and-garage-save.md)
- [Edition selection](docs/systems/edition-selection.md)
- [PGL, GS and vector units](docs/systems/pgl-gs-and-vector-units.md)
- [Environment maps](docs/systems/environment-maps.md)
- [Course and collision](docs/systems/course-and-collision.md)
- [Engine and drivetrain](docs/systems/engine-and-drivetrain.md)
- [Wheel load and wear](docs/systems/wheel-load-and-wear.md)
- [Race clock and rules](docs/systems/race-clock-and-rules.md)
- [Driver lines and pits](docs/systems/driver-lines-and-pits.md)
- [Replay, camera and logger](docs/systems/replay-camera-and-logger.md)
- [Car sound](docs/systems/car-sound.md)
- [Course sound and streaming](docs/systems/course-sound-and-streaming.md)
- [Menu pages and arcade](docs/systems/menu-pages-and-arcade.md)
- [Awards and progression](docs/systems/awards-and-progression.md)
- [Movie playback](docs/systems/movie-playback.md)

## Licence

Original software: **Gran Turismo 3: A-Spec** © 2001 Sony Computer Entertainment, developed by Polyphony Digital. No retail disc images, executables, Sony SDK archives, or compiler binaries are in this repository; original software and Sony's PlayStation SDK remain their respective owners'.

The material authored here (reconstructed source text, names, comments, documentation, and build configuration) is licensed under both the Viral Public License ([LICENSE-VPL](LICENSE-VPL)) and the Source Seppuku License ([LICENSE-SSL](LICENSE-SSL)). That grant covers only what is authored here; the original software and Sony's PlayStation SDK remain their respective owners'.
