# Building and verifying the full-disc EE and IOP programs

All 29 unique executables covering all 54 retail disc executables — the three Emotion Engine boot
loaders (`PBPX_955.03`, `SCPS_150.09`, `SCES_502.94`), the three initialized flat `CORE.GT3`
images (`CORE_US`, `CORE_JP`, `CORE_EU`), and all 16 on-disc IOP `.IRX` modules (`23` unique
regional binaries covering all `48` disc `.IRX` slots) — build and link into whole-image byte-exact
outputs from reconstructed source and extracted retail content (`39,435` exact routines across
all 29 binaries, `0` archive members, `0` differing bytes), and pass the 256-byte relocation shift
check (`29/29`). A complete build reproduces all 29 [executable identities](build-identities.md)
independently.

A standalone POSIX build script (`build.sh` paired with its C99 `build_tool.c` helper) ships in the
public repository to extract declared retail assets (`config/gt3/assets.tsv`), compile, assemble,
link (including declarative `sony_iopfixup` `ET_MIPS_IOP` linking for all 23 unique IOP `.IRX`
binaries) and SHA-256-verify all 29 unique executables using reader-supplied toolchain binaries,
SDK headers and original executables (`sh build.sh --help`). `.github/workflows/verify.yml`
publishes the committed match reports exported from verified local builds without compiling
proprietary SDK headers in CI. Building and verification run through the configured recipes and
extracted content manifests in the target configuration.

## Reference inputs and compiler environment

Each regional release supplies two on-disc EE program files (the boot ELF and packed `CORE.GT3`),
an original disc image, the separately derived initialized flat CORE image loaded at `0x00100000`,
and 16 on-disc `.IRX` modules. Original discs, executables, compiler binaries, SDK archives and
extracted binary content stay outside this repository. Checking input digests verifies source media
before running any compilation, not the result of a build:

```sh
sha256sum PBPX_955.03 CORE.GT3 CORE.GT3.bin ILINK.IRX MCMAN.IRX
```

- **Emotion Engine (6 builds):** little-endian R5900 with EABI64 using Sony EE GCC
  `2.9-ee-991111-01` (Tool Chain 2.0 / DTL-S13010), the matching `ee-as` assembler (default flags
  `-mabi=eabi -g`) and Sony PS2 SDK 2.2.2–2.2.4, C++, GCC and newlib headers. Each loader and
  companion CORE define one edition guard (`VERSION_US`, `VERSION_JP` or `VERSION_EU`).
- **I/O Processor (23 unique builds covering 48 disc `.IRX` slots):** little-endian MIPS I R3000A
  with O32 ABI using Sony IOP GCC `2.8.1` (`mipsel-scei-elfl`, Tool Chain 2.0 / DTL-S13010) and
  `iop-as` (base C flags `-G0 -fno-pic -Wall`, assembler `-EL`) with clean-room IOP headers under
  [`include/iop/`](../include/iop/). Nine `.IRX` modules are byte-identical across US, Japan and
  Europe; the seven modules that diverge in Japan (`ILINK`, `MCMAN`, `USBD`, `PDISPU2`, `PDIUSB`,
  `PDISTR`, `MCSERV`) compile both regional binaries from one source tree via `#ifdef VERSION_JP`.

## Per-unit EE compiler recipes

Replacing per-unit flags with a single global flag set alters delay-slot scheduling, small-data
addressing, debug line boundaries and strength reduction. The EE build recipes group translation
units by observable compiler behavior:

| Recipe family | Flags | Representative units and observable effect |
| --- | --- | --- |
| Default game C++ | `-O2 -G8` | Small objects address relative to `$gp` |
| SDK and runtime C (`sdk-2-0`) | `-O2 -G0` | Absolute HI16/LO16 addressing; no `$gp` small-data assumptions |
| Kernel glue (`loader-kernel-glue`) | `-O2 -G0 -g0` | `src/core/lib/libkernl/glue.c` and `src/loader/lib/libkernl/glue.c` (which includes `src/lib/libkernl/glue.c`); optimized scheduling places the VBLANK acknowledgement store in the return delay slot of `VSync` |
| Newlib and movie C (`tc20-newlib-g`) | `-O2 -G0 -g` | `src/core/movie/block_prediction.c`, `strtod.c`, `callocr.c`, `libm` units; preserves debug line boundaries under `-G0` |
| CD/DVD and SCF RPC (`loader-cdvd`) | `-O2 -G0 -g0 -fno-strict-aliasing` | `src/core/lib/libcdvd/eecdvd.c`, `src/loader/lib/libcdvd/eecdvd.c`, `src/core/lib/libscf/libscf.c`; preserves RPC buffer write ordering |
| Loader GS wait (`loader-gs-wait`) | `-O2 -G8 -g -fno-exceptions` | `src/loader/prepare.cpp`; keeps the final volatile `GS_CSR` acknowledgement ahead of the return |
| Scene axes (`core-scene-axes-debug`) | `-O2 -G8 -g3` | `src/core/graphics/scene_axes.cpp`; keeps view-vector components out of call delay slots |
| Core debug-scheduled C++ (`core-hud-debug`, `core-movie-debug`, `core-no-exceptions-debug`) | `-O2 -G8 -g` (with `-fno-exceptions` on leaf sets) | `mpegif.cpp`, `pgl_display.cpp`, `pgl_dma.cpp`, `engine_sound.cpp`, `car_params_setup.cpp`, `display.cpp`; keeps float conversions and flags out of delay slots |
| Texture and emitter optimized gas (`loader-texture`) | `-O2 -G8 -g0` | `splash.cpp`, `pgl_tables.cpp`, `scene_emitter.cpp`; allows vector stores and moves in return/branch delay slots |
| Indexed palette loops (`loader-indexed`, `loader-indexed-no-exceptions`) | `-O2 -G8 -fno-strength-reduce` | `texture_channels.cpp`, `texture_animation.cpp`; preserves indexed record stepping |
| Register packets and title codec (`loader-packet`, `loader-packet-no-exceptions`) | `-O1 -G8` (optional `-fno-exceptions`) | `pgl_registers.cpp`, `title_codec.cpp`, `display_registers.cpp`; retains pointer increment and shift order |
| Exception-free leaf wrappers (`loader-no-exceptions`, `core-no-exceptions`, `core-kernel-cxx`) | `-O2 -G8 -fno-exceptions` (or `-G0`) | Enables sibling tail calls without C++ exception frames |
| Anonymous-namespace `pdistd` drivers (`anon_seed` / `anon_source_path`) | `-O2 -G8` with deterministic GCC 2.95 seeding | `src/loader/printf.cpp`, `src/core/audio_rpc.cpp`, `src/core/system/pdi_{bgm,cdvd,mpeg,pipe}_rpc.cpp`, `src/core/system/pdistd_{printf,vsprintf}.cpp`; emits native `namespace { ... }` RTTI, vtables, and `.eh_frame` entries directly |
| Frame hooks (`loader-frames`) | `-O0 -G8` | `src/loader/frames.c`, `src/core/lib/frames.c`; slim registration hooks paired with native `collect2` table synthesis |
| Runtime C++ support (`libgcc-eh`, `libgcc-cxx`, `libgcc-cxx-keep`) | `-O2 -G0` with `-fexceptions` or `-fkeep-inline-functions` | `_eh.c`, `exception.cc`, `tinfo.cc`, `tinfo2.cc`, `opnew.cc` |

## IOP compiler recipes and `sony_iopfixup` IRX linking

All 16 IOP `.IRX` modules compile with `iop-gcc 2.8.1` (`-G0 -fno-pic -Wall`) across five recipes:

| IOP recipe | Additional flags | Modules |
| --- | --- | --- |
| `iop_o0_soft` | `-O0 -msoft-float -Werror` | `MEM2MB` |
| `iop_o2_soft` | `-O2 -msoft-float -Werror` | `LIBPDI`, `PDICDVD`, `PDISPU2` (`US/EU`, `JP`), `PDIUSB` (`US/EU`, `JP`), `MEMCLEAR` |
| `iop_o2_hard` | `-O2 -mhard-float -Werror` | `LIBSD`, `PDISTR` (`US/EU`, `JP`), `PDI1394`, `MCSERV` (`US/EU`, `JP`) |
| `iop_o2_g_hard` | `-O2 -g -mhard-float -Werror` | `MCMAN` (`US/EU`, `JP`), `PADMAN`, `USBD` (`US/EU`, `JP`), `MTAPMAN`, `SIO2MAN` |
| `iop_o2_hard_ilink` | `-O2 -mhard-float` | `ILINK` (`US/EU`, `JP`) |

Each IOP module links declaratively under the `sony_iopfixup` layout into a stripped `ET_MIPS_IOP`
relocatable image (reproduced standalone by `build.sh` via its C99 `build_tool.c` helper). From the
compiled unit objects and each module's declared export/import tables, the linker synthesizes the
`.iopmod` header (`Module` metadata, entry point, `_gp`, section sizes), `_retonly` lifecycle stub,
IRX export table(s), IRX import stub tables, `R_MIPS_32`/`R_MIPS_26`/`R_MIPS_HI16`/`R_MIPS_LO16`
relocation stream, and post-import helper placement (`src/iop/pdi/pdispu2/divdi3.c` in `PDISPU2`).
All 23 unique `.IRX` images link from `103` compiled/assembled IOP source units (`0` archive
members, `0` extracted binary payloads) with `0` differing bytes against the retail disc modules.

## Extracted binary content and generated VU includes

Media payloads extracted from the original EE executables are declared in the content manifest and
included at compile time; their exact lengths, addresses and SHA-256 digests are listed in
[build identities](build-identities.md#extracted-retail-content).

- **Boot loaders:** regional gzip startup picture in [startup_image.cpp](../src/loader/startup_image.cpp).
- **CORE:** 11,504-byte reflection model (`envmapModel`) in [envmap_render.cpp](../src/core/camera/envmap_render.cpp).

The shared VU0 (920 bytes, 115 pairs) and VU1 (15,784 bytes, 1,973 pairs, LCG XOR-scrambled with
seed `0x32277070`, multiplier `0x5d588b65`, addend `1`) microprograms are assembled directly from
reviewed `.vsm` assembly sources in [vu0_microcode.vsm](../src/shared/vu0_microcode.vsm) and
[vu1_microcode.vsm](../src/shared/vu1_microcode.vsm) via `[[vu_include]]` into generated
`vu0_microcode.inc` / `vu1_microcode.inc` headers included by both
[display_microcode.cpp](../src/loader/display_microcode.cpp) and
[pgl_display.cpp](../src/core/graphics/pgl_display.cpp).

The `libkernl` Timer 3 alarm kernel patch payloads (`1,856` bytes copied to `0x80076000` and `32`
bytes copied to `0x00082000`) are assembled directly from reviewed R5900 assembly source in
[kpatch_alarm.S](../src/core/lib/libkernl/kpatch_alarm.S) and linked ahead of
[kpatch.c](../src/loader/lib/libkernl/kpatch.c) and
[thread_queue.c](../src/core/lib/libkernl/thread_queue.c).

Builds that include the extracted media units remain dependent on original retail media for those payloads.

## Loader and CORE link layouts

The owned boot-loader link plan reproduces each stripped ELF32 output
using 4,096-byte (`0x1000`) segment alignment, zero fill words (`fill_word = 0`), GNU cyclic
archive search (`gnu_cyclic_group`), an explicit RTTI `commons_order`, native `collect2` table
synthesis (`frameTable`, `__CTOR_LIST__`, `__DTOR_LIST__`), and a single
`.data` output fold combining `.data`, `.eh_frame`, `.ctors` and `.dtors`.

Loader sections start at `0x01000000` in order: `.text`, `.text.sceGsGetGParam`, `.text.sceGsResetGraph`,
the folded `.data` group (after a 24-byte gap for `.reginfo` placement), `.rodata`, `.rdata`,
`.gcc_except_table`, `.lit4`, `.sdata`, `.sbss` and `.bss`. Linker symbols place `_gp` at
`.lit4 + 0x7ff0`, `_stack` at `0x01f00000` (`_stack_size = 0x00100000`) and `_heap_size = 0xffffffff`.
Whole-file verification compares every byte of the output ELF, including non-loadable `.reginfo`,
section headers and `.shstrtab` ordering. Raw byte differences can be inspected with
`cmp -l PBPX_955.03 PBPX.elf` (noting `cmp` prints 1-based byte offsets).

The owned CORE link plans (`CORE_US`, `CORE_JP`, `CORE_EU`) emit the initialized flat load images
starting at `0x00100000` (`_start` at `0x00100008`), linking `806` / `798` / `807` compiled source
objects (`0` archive members) with `small_common_limit = 8`, per-region `.sbss` `commons_order`
(`70` / `68` / `70` symbols), native `collect2` constructor/destructor/frame table synthesis, and
exact `.text`, `.data` (folded with `.eh_frame`, `.ctors`, `.dtors`), `.rodata`, `.rdata`,
`.gcc_except_table`, `.lit4`, `.sdata`, `.sbss`, and `.bss` placement. Five exact fail-closed
exception-table tuple omissions (`omit_eh_entries` in the CORE link plans: one in `CORE_US`
`instrument_draw.cpp`, one in `CORE_JP` `memorycard/file.cpp`, and three in `CORE_EU`
`instrument_draw.cpp`) reproduce the five dead exception-region entries that Sony's original
`ee-gcc 2.9-ee-991111-01` host build dropped through a pointer-comparison bug in GCC 2.9's
exception-handler pruning pass in `gcc/except.c`, while keeping the rebuilt host compiler
deterministic across runs.

Compiling [the kernel glue](../src/lib/libkernl/glue.c) with `-O2 -G0 -g0` illustrates why per-unit
debug settings change section placement even in stripped binaries: without `-g0`, `ee-as` leaves a
four-byte `nop` in the return delay slot of `VSync`, moving the acknowledgement store ahead of the
return and shifting subsequent section sizes and alignments across all three loaders.

## Verification domains

Three distinct comparison layers establish different properties:

1. **Routine and object comparison:** compiles each EE and IOP translation unit with its declared
   recipe and compares instruction streams, relocation symbols and addends against each target
   executable containing that unit (`39,435 / 39,435` exact routines: `36,944` EE + `2,491`
   IOP). Object agreement does not by itself establish link order, cross-unit padding or static data
   ownership.
2. **Whole-program image and shift comparison:** links each complete executable from compiled
   units and extracted content (`0` archive members), compares whole-file SHA-256 digests for all
   three boot ELFs and all 23 unique IOP `.IRX` modules plus exact initialized flat-image bytes
   (`0x00100000` through initialized image end, excluding BSS) for all three CORE images (`29/29`
   byte-exact covering all `54/54` disc executables, `0` differing bytes), and verifies that
   shifting all 29 images by `256` bytes resolves every relocation cleanly.
3. **Bounded runtime comparison:** executes original and rebuilt EE executables under the same disc,
   video standard, cache configuration and step cap — 180 frames across all three boot loaders
   (`boot_usa_v1_10`, `boot_japan_v1_01`, `boot_europe_v2_00`), 60 frames across all three flat
   `CORE.GT3` main game engines (`boot_core_usa_v1_10`, `boot_core_japan_v1_01`,
   `boot_core_europe_v2_00`), and 2,500 frames of live Super Speedway 3D arcade racing on USA v1.10
   (`arcade_race_3d_usa`, cold boot through menus into launch, analog steering sweeps, braking, and
   active 3D rendering) — comparing program counter, display hash, graphics counters, module loads,
   console log, dirty memory and memory diagnostics (`7/7` EE lockstep parity, `3,220` steps).
   Recorded runs exercise `4,102 / 36,944` live EE routines through full 16-module IOP
   initialization and live 3D racing; complete championships, regional race parity beyond USA
   v1.10, and standalone IOP emulation parity remain outside this runtime suite (see
   [observed loader execution](history.md#observed-loader-execution)).
