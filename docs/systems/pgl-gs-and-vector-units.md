# Graphics paths and vector uploads

Polyphony's graphics layer (`PGL`) drives three PlayStation 2 DMA channels — VIF0 (`D0_CHCR`,
path 0), VIF1 (`D1_CHCR`, path 1) and GIF (`D2_CHCR`, path 2) — guarding each path with one
binary semaphore. Microcode uploads convert across three distinct units: byte-sized arrays in
`.data`/`.rdata`, 16-byte DMA quadwords in source-chain descriptors, and 8-byte VU instruction
units in VIF `MPG` packets.

## Hardware paths, interrupts and program inputs

On first initialization, `pglInitDisplay()` ([pgl_display.cpp](../../src/core/graphics/pgl_display.cpp))
initializes the three DMA paths via `pglInitDma()` ([pgl_dma.cpp](../../src/core/graphics/pgl_dma.cpp)),
decodes the 15,784-byte VU1 binary payload in place via `pglDecodeMicrocode()`
([pgl_decode.cpp](../../src/core/graphics/pgl_decode.cpp)), installs interrupt handlers for
`INTC_VBLANK_S`, `INTC_VIF1` and `INTC_GS`, initializes GS state (`pglInitState()`), and uploads
both vector programs:

| Path | DMA channel | Microcode symbol | Stored bytes | Eight-byte VU units | DMA quadwords uploaded |
| ---: | --- | --- | ---: | ---: | ---: |
| 0 | `D0_CHCR` (VIF0) | `pglVu0Microcode` (`.rdata`) | 920 | 115 stored / 116 uploaded | 58 |
| 1 | `D1_CHCR` (VIF1) | `pglMicrocode` (`.data`, decoded in place) | 15,784 | 1,973 stored / 1,974 uploaded | 987 |
| 2 | `D2_CHCR` (GIF) | Direct GS packets | — | — | — |

Both vector microprograms are assembled directly from reviewed, semantically labeled `.vsm` source
shared across the boot loader and CORE (`0` `.raw` instructions):

- [`src/shared/vu0_microcode.vsm`](../../src/shared/vu0_microcode.vsm) (`920` bytes, `115` pairs):
  post-multiply (`0x0000`), pre-multiply (`0x0090`), projection×modelview composition (`0x0120`),
  parallel minimax sine/cosine (`0x01d0`), legacy pipelined reflection (`0x0240`), and
  single-/two-argument minimax arctangent (`0x02b8` / `0x02d0`).
- [`src/shared/vu1_microcode.vsm`](../../src/shared/vu1_microcode.vsm) (`15,784` bytes, `1,973`
  pairs, LCG-scrambled at build time with seed `0x32277070`, multiplier `0x5d588b65`, addend `1`):
  short-vertex and morph-target pre-passes, 15 ITOP-dispatched shading/lighting/reflection/flare
  passes (using VU1 EFU `ERLENG` for sphere and cylindrical environment reflection + Fresnel
  modulation), the 12-mode MSCAL draw dispatch table (`800..910`), unclipped/clipped/culled strip
  pipelines, the 6-plane Sutherland-Hodgman frustum clipper, and two full-screen framebuffer
  post-process passes (`0x763` color matrix and `0x78d` indexed channel split).

## Initialization and VIF `MPG` upload flow

```mermaid
flowchart TD
  A["pglInitDisplay: first initialization"] --> B["pglInitDma: D0_CHCR, D1_CHCR, D2_CHCR"]
  B --> C["pglDecodeMicrocode: pglMicrocode 15784 bytes"]
  C --> D["Install INTC_VBLANK_S, INTC_VIF1 and INTC_GS handlers"]
  D --> E["pglInitState then pglLoadMicrocode: path 0, 920 bytes"]
  E --> F["pglLoadMicrocode: path 1, 15784 bytes"]
  G["pglLoadMicrocode: build MPG chunks up to 256"] --> H["FlushCache then pglAcquirePath"]
  H --> I["pglSendChain then pglWaitForPath"]
  I --> J["pglReleasePath"]
```

`pglLoadMicrocode()` constructs a local source-chain DMA tag array (`tags`, 64 words = 16
quadwords) on the stack, splits the upload into VIF `MPG` chunks of at most 256 eight-byte
microinstructions (128 quadwords per chunk), flushes data cache (`FlushCache`), acquires the path
semaphore (`pglAcquirePath()`), submits the chain (`pglSendChain()`), waits for DMA completion
(`pglWaitForPath()`), and releases the path (`pglReleasePath()`).

## Worked unit-conversion traces

### VU0 upload (920 bytes on path 0)

1. Quadword count rounds up to 16-byte granularity: `(920 + 15) >> 4 = 58` quadwords (928 bytes).
2. Eight-byte instruction count doubles the quadword count: `58 << 1 = 116` instructions (`0x74`),
   one eight-byte unit past the `920 / 8 = 115` stored instructions.
3. Because `116 <= 256`, the entire upload fits into one `MPG` descriptor at VU0 address `0x000`
   with count byte `0x74`, followed by a four-word DMA end tag.

### VU1 upload (15,784 bytes on path 1)

1. Stored instruction count is `15784 / 8 = 1,973`. Rounding to 16-byte DMA quadwords computes
   `((15784 + 15) >> 4) = 987` quadwords (`15,792` bytes) and `987 << 1 = 1,974` instruction units
   (see [VU1 upload rounding](../findings.md#vu1-upload-counts-exceed-the-stored-instruction-count-by-one)).
2. Chunking 1,974 instructions into groups of at most 256 yields seven full 256-instruction chunks
   (each encoding `0x00` in the 8-bit VIF `MPG` count field, covering VU1 addresses `0x000`
   through `0x6ff`) plus an eighth chunk starting at instruction `1,792` (`0x700`) with `182`
   instructions (`0xb6`, 91 quadwords).
3. Eight four-word descriptors plus one four-word terminator consume `9 × 4 = 36` of the 64 words
   reserved in the local `tags` buffer.

Proof: `src/core/graphics/pgl_display.cpp`, `pglInitDisplay()`, `pglMicrocode`, `pglVu0Microcode`; `src/core/graphics/pgl_decode.cpp`, `pglDecodeMicrocode()`; `src/core/graphics/pgl_dma.cpp`, `pglDmaChannels`, `pglInitDma()`, `pglInitPath()`, `pglLoadMicrocode()`, `pglAcquirePath()`, `pglSendChain()`, `pglWaitForPath()`, `pglReleasePath()`.
