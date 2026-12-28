# Assembly provenance

GT3 retains 58 `.s`/`.S` source units across EE and IOP: 11 EE game units, 2 IOP Polyphony Digital driver units, and 45 Sony Tool Chain 2.0, newlib, and EE runtime units. The source tree has 1,145 compiled/assembled code units in total: 1,087 C or C++ (`986` EE — `237` `.c`, `24` `.cc`, `725` `.cpp` — and `101` IOP `.c`), 11 EE game assembly, 2 IOP driver assembly, and 45 EE library or runtime assembly (plus 2 `.vsm` vector microcode units). No retained assembly unit is a data-only microcode split. Both shared vector microprograms are assembled directly from reviewed, semantically labeled `.vsm` sources (`0` `.raw` instructions) in [`src/shared/vu0_microcode.vsm`](../src/shared/vu0_microcode.vsm) (920 bytes, 115 pairs) and [`src/shared/vu1_microcode.vsm`](../src/shared/vu1_microcode.vsm) (15,784 bytes, 1,973 pairs, LCG-scrambled at build time for `Display::decodeMicrocode()` / `pglDecodeMicrocode()`); the `libkernl` Timer 3 alarm kernel patch (`0x80076000` resident image and `0x00082000` user-mode callback trampoline) is assembled directly from reviewed R5900 assembly source in [`src/core/lib/libkernl/kpatch_alarm.S`](../src/core/lib/libkernl/kpatch_alarm.S).

A byte match proves the emitted bytes. It does not by itself prove that the original source was assembly. The category column therefore separates machine-contract evidence from an unverified claim about original authoring.

## Provenance taxonomy

| Category | Use when | Evidence required |
| --- | --- | --- |
| `hardware_isa_only` | The unit needs VU0, MMI, COP0, or another target state contract that ordinary C cannot express. | Name the instruction or state contract and the narrow intrinsic boundary. |
| `abi_trampoline_or_crt` | The unit provides startup, exception, syscall, termination, or another ABI entry/exit fragment. | State the ABI action and entry/exit contract. |
| `handwritten_asm_proven` | The binary contains a witness that ordinary target C/C++ cannot reproduce under the pinned compiler. | Give a cross-entry edge, mid-function entry, persistent callee-saved or coprocessor state, or an equivalent non-compiler contract. |
| `compiler_unresolved` | Exact C/C++ matching remains open and the origin is not proved. | Disclose the failed boundary or remaining comparison without relabeling the unit as handwritten. |

## EE game assembly ledger

| Unit | Broad class | Provenance category | Exact binary witness and status |
| --- | --- | --- | --- |
| [`src/core/graphics/copy_matrix.s`](../src/core/graphics/copy_matrix.s) | Hardware and coprocessor hot loop | `hardware_isa_only` | Uses R5900 quadword and MMI operations (`lq`, `sq`, `ldr`, `ldl`, `pcpyld`, `pcpyud`) to copy matrices at unaligned addresses. `copyUnalignedMatrix` branches into the shared store path, and `copyMatrix` branches back into the unaligned entry, so the two exported entries share internal control flow. The instruction contract is genuine; the binary does not prove that the surrounding source was a standalone assembly file. |
| [`src/core/graphics/pgl_matrix.S`](../src/core/graphics/pgl_matrix.S) | Hardware and coprocessor hot loop | `hardware_isa_only` | Uses VU0 macro mode (`lqc2`, `sqc2`, `qmtc2`, `qmfc2`, `vcallms`, `vmul*`, `vmadd*`) and keeps the active matrix in `vf28`–`vf31` across calls. `pglMultiplyMatrix`, `applyReflectionMatrix`, and `projectParticle` branch into shared internal entries; `pglAspectRatio` falls into the following scale setup. These cross-entry edges and persistent coprocessor registers are binary witnesses, while original source authorship remains a separate question. |
| [`src/core/graphics/text_measure_glyph.s`](../src/core/graphics/text_measure_glyph.s) | Hardware and coprocessor hot loop | `hardware_isa_only` | The 712-byte `measureTextGlyph__Fi` body uses MMI row processing (`mtsab`, `qfsrv`, `pcpyld`, `paddsb`, `pminh`, `prevh`, `ppacb`) over packed glyph strips. Ordinary C has no operator for this packed horizontal-alignment and minimum-reduction contract. The unit is not described as hand-written merely because it has an `.s` suffix; its hard witness is the MMI instruction/state contract. |
| [`src/core/movie/write_block.s`](../src/core/movie/write_block.s) | Hardware and coprocessor hot loop | `hardware_isa_only` | `writeBlock__4mpegPUcPvi` reads 768 bytes of signed halfwords in 12 quadword iterations, optionally widens and adds prediction bytes, clamps with `pmaxh`/`pminh`, packs with `ppacb`, and writes 384 bytes. The sequence uses `lq`, `sq`, `pextlb`, `pextub`, `paddh`, `pmaxh`, `pminh`, and `ppacb`; the packed lane operations have no faithful plain-C representation. |
| [`src/core/system/interrupt.s`](../src/core/system/interrupt.s) | Startup and runtime hardware interface | `hardware_isa_only` | `disableInterrupts` reads COP0 Status with `mfc0`, executes `di` and `sync.p`, polls Status.EIE, and returns the pre-entry EIE bit. The CPU-control and ordering contract is not expressible as ordinary C. The same 44-byte body is used by the loader counterpart. |
| [`src/core/system/pdi_math.s`](../src/core/system/pdi_math.s) | Hardware and coprocessor hot loop | `compiler_unresolved` | `arcTangent`, `raceSine__Ff`, `expf__6pdistdf`, and `logf__6pdistdf` use single-precision FPU accumulator instructions (`adda.s`, `madda.s`, `madd.s`, `msub.s`) and inline 32-bit coefficient materialization. Those instructions are target FPU instructions, but the file has no VU0, COP0, MMI-only, cross-entry, or non-ABI contract that proves standalone assembly authorship. These four routines are honest candidates for a C/C++ lift with a narrow FPU intrinsic boundary; no such lift is claimed here. |
| [`src/core/system/pdi_trig.s`](../src/core/system/pdi_trig.s) | Hardware and coprocessor hot loop | `compiler_unresolved` | `sinCosPair`, `raceCosine__Ff`, and `raceTangent` use the same ordinary R5900 FPU accumulator and coefficient schedule. Exact order and `noreorder` preserve the retail bytes, but a compiler schedule alone is not a handwriting witness. These routines are candidates for a C/C++ lift; their current assembly source remains the conservative exact-byte form. |
| [`src/core/system/spin_delay.s`](../src/core/system/spin_delay.s) | C/inline-asm lift candidate | `compiler_unresolved` | The loop keeps a 64-bit counter in the assembler temporary `$at`, emits six explicit `nop` instructions per pass, tests the old count with `bgez`, and decrements in the branch delay slot. The loader already carries the same loop in `spinDelay()` in [`src/loader/io.cpp`](../src/loader/io.cpp), so the bytes do not prove standalone game assembly authorship. |
| [`src/core/system/vu0_math.S`](../src/core/system/vu0_math.S) | Hardware and coprocessor hot loop | `hardware_isa_only` | `cameraAtan2` moves values with `qmtc2`, calls VU0 microprogram `0x2d0`, and reads the result with `qmfc2`; `vu0Random` steps the VU0 `R` register with `vrnext.x`; `vu0RandomSeed` writes `vrinit R` and has no return instruction before the following `seedMenuRandom` entry. The Japan `vu0Random` body is 36 bytes, while US and EU are 28 bytes because Japan retains an extra argument handover pair. |
| [`src/loader/display_identity.s`](../src/loader/display_identity.s) | Startup and runtime hardware interface | `hardware_isa_only` | `loadDisplayIdentity` writes the identity rows into VU0 `vf28`–`vf31` with `vsub`, `vmove`, `vmr32`, and `vaddw`, then marks the display context at scratchpad `0x70003000`. The VU0 state contract is genuine. The routine is also a plausible narrow intrinsic-wrapper candidate; the `.s` suffix alone does not establish original standalone assembly authorship. |
| [`src/loader/interrupt.s`](../src/loader/interrupt.s) | Startup and runtime hardware interface | `hardware_isa_only` | `disableLoaderInterrupts` is the loader copy of the CORE interrupt helper: `mfc0 $a1,$12`, `di`, `sync.p`, Status re-read, EIE polling, and the prior-EIE return in the final delay slot. The COP0 and ordering contract is the binary witness. |

### Hostile source-language check

`spin_delay.s` is a C/inline-asm lift candidate: its short busy-wait loop is mechanically reproduced by the loader's `spinDelay()` and its current bytes do not prove standalone game assembly authorship. The four MMI/VU0 units (`copy_matrix.s`, `text_measure_glyph.s`, `write_block.s`, and `display_identity.s`) have hard hardware instruction contracts and should only be lifted through narrow target intrinsics, not rewritten as ordinary scalar C. `pdi_math.s` and `pdi_trig.s` also remain compiler-unresolved because their evidence proves exact scheduling, not original assembly authorship. No candidate lift is claimed to be byte-exact.

All eleven audited EE game assembly units use ABI register names rather than raw numeric GPR or FPR operands.

## IOP assembly

Across all 16 on-disc IOP `.IRX` modules (`103` source units total: `101` C and `2` MIPS I R3000A `.s`), only two Polyphony Digital driver routines are retained as standalone assembly units:

| Unit | Broad class | Provenance category | Exact binary witness and status |
| --- | --- | --- | --- |
| [`src/iop/pdi/libpdi/memcpy.s`](../src/iop/pdi/libpdi/memcpy.s) | Unaligned MIPS I memory copy hot loop | `handwritten_asm_proven` | 608-byte `pdiMemcpy` (`LIBPDI.IRX`) uses explicit unaligned load/store pairs (`lwr`/`lwl`/`swr`/`swl`), 16-byte unrolled aligned and misaligned word loops, direct use of `$at` under `.set noat`/`.set noreorder`, and a computed `jr` jump into the 3-instruction short-tail store ladder ahead of `.Ldone`. `iop-gcc 2.8.1` cannot emit this jump-table tail or unaligned `lwr`/`lwl`/`swr`/`swl` pipeline from plain C. |
| [`src/iop/pdi/pdispu2/wait.s`](../src/iop/pdi/pdispu2/wait.s) | Cycle-counted hardware busy-wait | `handwritten_asm_proven` | 36-byte `pdiSpuWaitSamples` (`PDISPU2.IRX` US/EU and JP) computes `samples * 384 - 2` into `$at` under `.set noat`/`.set noreorder` and executes a tight two-instruction `bgez` / `addiu` delay-slot countdown matching the IOP/SPU2 sample clock ratio. Ordinary C under `iop-gcc 2.8.1` does not pin the counter in `$at` or guarantee the exact cycle-counted two-instruction loop. |

## Sony SDK, newlib, and runtime assembly

The 45 EE library/runtime units are retained as vendor or runtime assembly, separate from the 11 EE game units and 2 IOP driver units above. Their provenance is Tool Chain 2.0 and Sony/newlib machine support, not a claim about Polyphony Digital game source.

| Group | Exact units | Class and witness |
| --- | --- | --- |
| Shared newlib / TC20 machine support, 12 units | [`src/lib/c-tc20/machine/memchr.s`](../src/lib/c-tc20/machine/memchr.s), `memcmp.s`, `memcpy.s`, `memmove.s`, `memset.s`, `strcat.s`, `strchr.s`, `strcmp.s`, `strcpy.s`, `strlen.s`, `strncmp.s`, `strncpy.s` | Standard-library machine routines. The implementations use the Sony R5900 MMI and quadword memory contract where applicable and are tracked as library provenance, not game-unit handwriting. |
| CORE newlib / TC20 machine support, 12 units | [`src/core/lib/c-tc20/machine/memchr.s`](../src/core/lib/c-tc20/machine/memchr.s), `memcmp.s`, `memcpy.s`, `memmove.s`, `memset.s`, `strcat.s`, `strchr.s`, `strcmp.s`, `strcpy.s`, `strlen.s`, `strncmp.s`, `strncpy.s` | The same Sony TC20 machine-library set linked into CORE. |
| Loader newlib / TC20 machine support, 9 units | [`src/loader/lib/c-tc20/machine/memcmp.s`](../src/loader/lib/c-tc20/machine/memcmp.s), `memcpy.s`, `memmove.s`, `memset.s`, `strcat.s`, `strcmp.s`, `strcpy.s`, `strlen.s`, `strncpy.s` | Loader subset of the Sony TC20 machine-library set. `memchr.s`, `strchr.s`, and `strncmp.s` are not linked by the loader. |
| CORE and shared `libkernl` runtime, 5 units | [`src/core/lib/crt0.s`](../src/core/lib/crt0.s), [`src/core/lib/thread_exit.s`](../src/core/lib/thread_exit.s), [`src/core/lib/libkernl/crtend.s`](../src/core/lib/libkernl/crtend.s), [`src/core/lib/libkernl/kpatch_alarm.S`](../src/core/lib/libkernl/kpatch_alarm.S), [`src/core/lib/libkernl/sif_cache.s`](../src/core/lib/libkernl/sif_cache.s) | Startup, non-returning thread termination, end padding, the Timer 3 alarm kernel patch copied from `.data` to `0x80076000` and `0x00082000` via `_kCopy` (COP0 EPC/Status `eret` kernel-to-user bridge, `syscall -8` return trampoline, and kseg0 absolute entry table; linked into all six EE executables), and SIF cache writeback/invalidation. These are ABI/runtime contracts, not game algorithms. |
| Loader runtime, 7 units | [`src/loader/lib/libkernl/crt0.s`](../src/loader/lib/libkernl/crt0.s), [`src/loader/lib/libkernl/crtend.s`](../src/loader/lib/libkernl/crtend.s), [`src/loader/lib/libkernl/get_syscall.s`](../src/loader/lib/libkernl/get_syscall.s), [`src/loader/lib/libkernl/init_syscall.s`](../src/loader/lib/libkernl/init_syscall.s), [`src/loader/lib/libkernl/patch_syscalls.s`](../src/loader/lib/libkernl/patch_syscalls.s), [`src/loader/lib/libkernl/sif_cache.s`](../src/loader/lib/libkernl/sif_cache.s), [`src/loader/lib/libkernl/thread_exit.s`](../src/loader/lib/libkernl/thread_exit.s) | Loader startup, syscall installation and patching, SIF cache maintenance, and thread termination. `syscall`, `cache`, and entry/exit delay-slot contracts are the machine witnesses. |

The 33 TC20/newlib machine units and 12 runtime units are not microcode or raw data. Their source notices and library identity remain separate from the game ledger.

## Owner-reviewed inline assembly in C and C++

The following seven named EE routines retain owner-reviewed inline assembly in otherwise compiled C or C++ units. The snippets are narrow hardware or schedule boundaries, not assembly translation units.

| Routine | Hardware instruction class |
| --- | --- |
| `pglColor()` | MMI packed-byte extraction, scaling, and alpha merge (`pextlb`, `ppacb`, packed shifts, `nor`). |
| `Display::setColor()` | The loader’s matching MMI packed-color sequence. |
| `pglPackColor()` | Four-lane FPU clamp and direct `cvt.w.s` conversion. |
| `uploadTintClut()` | FPU accumulator math plus explicit `cvt.s.w` and `cvt.w.s` boundaries; `bitsOfFloat()` supplies the `mfc1` boundary. |
| `PrintFormatTargetBase::vformat()` | `%F` float-bit widening through explicit GPR shifts, masks, and 64-bit constant construction. |
| `PrintFormatTargetBase::format()` | The loader copy of the `%F` GPR bit-manipulation sequence. |
| `spinDelay()` | A scheduled R5900 busy-wait loop with `$at`, six `nop` instructions, and a branch-delay decrement. |

Other inline-assembly declarations used for ABI names, RTTI slots, or shared hardware macros are not counted as additional owner-reviewed routine boundaries in this table. The narrow EE hardware headers are [`include/ee_hw.h`](../include/ee_hw.h), [`include/vu0_inline.h`](../include/vu0_inline.h), [`include/core/graphics/pgl_project.h`](../include/core/graphics/pgl_project.h), and [`include/core/graphics/pgl_vu.h`](../include/core/graphics/pgl_vu.h).

### Narrow IOP inline assembly sites

In the 101 compiled IOP C units, inline assembly is confined to two narrow machine/ABI boundaries (zero empty compiler barriers):

- **64-bit multiplication (`divdi3.c`):** [`src/iop/pdi/pdispu2/divdi3.c`](../src/iop/pdi/pdispu2/divdi3.c) retains GCC 2.8.1's `libgcc2.c` `umul_ppmm` macro (`multu %2,%3` reading `hi`/`lo`) inside `__divdi3`.
- **IOP `$gp` switching and bus flush (`LinkLk.c` and SDK peers):** [`src/iop/sdk/ilink/LinkLk.c`](../src/iop/sdk/ilink/LinkLk.c) captures `$gp` in `link_intr_connect()` (`move %0, $gp`) to register the i.LINK interrupt trampoline; companion Sony IOP SDK `$gp` save/restore helpers appear in [`src/iop/sdk/ilink/LinkCsr.c`](../src/iop/sdk/ilink/LinkCsr.c) (`GetGP`/`SetGP`), [`src/iop/sdk/ilink/vxcompat.c`](../src/iop/sdk/ilink/vxcompat.c) (`intr_trampoline`), and [`src/iop/sdk/usbd/usbd_internal.h`](../src/iop/sdk/usbd/usbd_internal.h) (`GetGp`/`SetGp`/`LoadOwnGp`/`ChangeGp`), alongside the OHCI uncached bus-flush load (`lw $0, 0xbfc00000`) in [`src/iop/sdk/usbd/hcd.c`](../src/iop/sdk/usbd/hcd.c).
