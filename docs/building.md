# Building and verifying the six EE programs

The three boot loaders (`PBPX_955.03`, `SCPS_150.09`, `SCES_502.94`) build and link into whole-file
byte-exact ELFs from reconstructed source and extracted retail content. The three CORE targets
(`CORE_US`, `CORE_JP`, `CORE_EU`) currently verify at the compiled object and routine level; whole-image
reproduction of the three initialized flat CORE images remains open. A complete build must
reproduce all six [executable identities](build-identities.md) independently.

There is no standalone build script or hosted CI workflow checked into this repository. Building
and verification run through the configured recipes and extracted content manifests in the target
configuration.

## Reference inputs and compiler environment

Each regional release supplies two on-disc program files (the boot ELF and packed `CORE.GT3`), an
original disc image, and the separately derived initialized flat CORE image loaded at `0x00100000`.
Original discs, executables, compiler binaries, SDK archives and extracted binary content stay
outside this repository. Checking input digests verifies source media before running any
compilation, not the result of a build:

```sh
sha256sum PBPX_955.03 CORE.GT3 CORE.GT3.bin
```

All six executables target little-endian R5900 with EABI64 using Sony EE GCC `2.9-ee-991111-01`
(Tool Chain 2.0 / DTL-S13010), the matching `ee-as` assembler (default flags `-mabi=eabi -g`) and
Sony PS2 SDK 2.2.2–2.2.4, C++, GCC and newlib headers. Each loader and companion CORE define one
edition guard (`VERSION_US`, `VERSION_JP` or `VERSION_EU`).

## Per-unit compiler recipes

Replacing per-unit flags with a single global flag set alters delay-slot scheduling, small-data
addressing, debug line boundaries and strength reduction. The build recipes group translation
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
| Common RTTI record (`loader-conserve-space`) | `-O2 -G8 -fconserve-space` | `src/loader/printf.cpp`; emits explicit `printTargetType` in common storage |
| Frame hooks (`loader-frames`) | `-O0 -G8` | `src/loader/frames.c`, `src/core/lib/frames.c`; retains unoptimized `collect2` frame pointers |
| Runtime C++ support (`libgcc-eh`, `libgcc-cxx`, `libgcc-cxx-keep`) | `-O2 -G0` with `-fexceptions` or `-fkeep-inline-functions` | `_eh.c`, `exception.cc`, `tinfo.cc`, `tinfo2.cc`, `opnew.cc` |

## Extracted binary content

Binary payloads extracted from the original executables are declared in the content manifest
and included at compile time; their exact lengths, addresses and SHA-256 digests are listed in
[build identities](build-identities.md#extracted-retail-content).

- **Boot loaders:** regional gzip startup picture in [startup_image.cpp](../src/loader/startup_image.cpp),
  shared VU1 (15,784 bytes) and VU0 (920 bytes) vector programs in
  [display_microcode.cpp](../src/loader/display_microcode.cpp), and two kernel patch payloads
  (`1,856` and `32` bytes) in [kpatch.c](../src/loader/lib/libkernl/kpatch.c).
- **CORE:** the matching VU1 (`pglMicrocode`) and VU0 (`pglVu0Microcode`) programs in
  [pgl_display.cpp](../src/core/graphics/pgl_display.cpp), the 11,504-byte reflection model
  (`envmapModel`) in [envmap_render.cpp](../src/core/camera/envmap_render.cpp), and the two kernel
  patch payloads (`kernelPatchImage` and `kernelPatchVector`) in
  [thread_queue.c](../src/core/lib/libkernl/thread_queue.c).

Builds that include these units remain dependent on original retail media for those payloads.

## Loader link layout

The owned boot-loader link plan reproduces the stripped ELF32 output
using 4,096-byte (`0x1000`) segment alignment, zero fill words (`fill_word = 0`), GNU cyclic
archive search (`gnu_cyclic_group`), an explicit 23-entry RTTI `commons_order`, and a single
`.data` output fold combining `.data`, `.eh_frame`, `.ctors` and `.dtors`.

Sections start at `0x01000000` in order: `.text`, `.text.sceGsGetGParam`, `.text.sceGsResetGraph`,
the folded `.data` group (after a 24-byte gap for `.reginfo` placement), `.rodata`, `.rdata`,
`.gcc_except_table`, `.lit4`, `.sdata`, `.sbss` and `.bss`. Linker symbols place `_gp` at
`.lit4 + 0x7ff0`, `_stack` at `0x01f00000` (`_stack_size = 0x00100000`) and `_heap_size = 0xffffffff`.
Whole-file verification compares every byte of the output ELF, including non-loadable `.reginfo`,
section headers and `.shstrtab` ordering. Raw byte differences can be inspected with
`cmp -l PBPX_955.03 PBPX.elf` (noting `cmp` prints 1-based byte offsets).

Compiling [the kernel glue](../src/lib/libkernl/glue.c) with `-O2 -G0 -g0` illustrates why per-unit
debug settings change section placement even in stripped binaries: without `-g0`, `ee-as` leaves a
four-byte `nop` in the return delay slot of `VSync`, moving the acknowledgement store ahead of the
return and shifting subsequent section sizes and alignments across all three loaders.

## Verification domains

Three distinct comparison layers establish different properties:

1. **Routine and object comparison:** compiles each translation unit with its declared recipe and
   compares instruction streams, relocation symbols and addends against each target executable
   containing that unit. Object agreement does not by itself establish link order, cross-unit
   padding or static data ownership.
2. **Whole-program image comparison:** links the complete executable from compiled units and
   extracted content, then compares whole-file SHA-256 digests for the three boot ELFs and exact
   initialized flat-image bytes (`0x00100000` through initialized `.data` end, excluding post-file
   gaps and BSS) for the three CORE images. Whole-file ELF reproduction is complete for all three
   boot loaders; whole-image CORE reproduction remains open.
3. **Bounded runtime comparison:** executes original and rebuilt executables under the same disc,
   video standard, cache configuration and step cap (180 steps declared in the rebuilt-vs-retail
   emulator parity scenarios), comparing program counter, display hash, graphics counters, module loads, console
   log, dirty memory and memory diagnostics. Recorded runs cover early loader execution only and
   do not verify CORE execution or gameplay (see
   [observed loader execution](history.md#observed-loader-execution)).
