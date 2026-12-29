# IPU playback, scratchpad and presentation

MPEG-2 movie decoding places its active hot structures inside Emotion Engine scratchpad RAM
(`0x70000000`, 16 KiB) while storing compressed bitstream DMA rings, reference pictures and
decoded RGBA frame queues in 128-byte-aligned main RAM
([decoder_buffers.cpp](../../src/core/movie/decoder_buffers.cpp),
[frame_queue.h](../../include/core/movie/frame_queue.h)). Presentation and audio synchronization
run on the GS field callback inside [mpeg_surface.cpp](../../src/core/menu/mpeg_surface.cpp) and
[menu_movie_play.cpp](../../src/core/menu/menu_movie_play.cpp).

## EE scratchpad and main-RAM buffer budgets

| Structure | Address or allocation rule | Edition difference |
| --- | --- | --- |
| Decoder stack | `0x70000000 + 0x0b00` (`0xc00` = 3,072 bytes) | Shared |
| `InputBuffer` descriptor | `0x70000000 + 0x2300` | Shared |
| `Decoder` state | `0x70000000 + 0x2344` | Shared |
| Input bitstream buffer | 64 × 16 KiB (JP/EU) or 32 × 16 KiB (US; 16 above 480 lines) | EU uses persistent `getDecoderBuffer(1, 2)` |
| Reference pictures (3 buffers) | 128-byte aligned `memalign` | EU uses persistent `getDecoderBuffer(3..5)` |
| Decoded `FrameQueue` (`width * height * 4` per frame) | Capacity `2` in EU, `3` in JP and US | EU uses persistent `getDecoderBuffer(6)`; JP/US call `allocDmaBuffer()` |

Japan and North America allocate and free all seven DMA buffers around each movie session; Europe
allocates them once through `mpegInitEu()` and reuses them across movies.

## Decoding, queue commit and presentation flow

```mermaid
flowchart TD
  A["mpeg::createDecoder: state at 0x70002344"] --> B["createInput: descriptor at 0x70002300"]
  A --> C["createFrames: width times height times 4 per frame"]
  C -->|EU capacity 2| D["getDecoderBuffer index 6"]
  C -->|JP or US capacity 3| E["allocDmaBuffer: 128-byte alignment"]
  A --> F["runDecoder: clear queue, startInput, decodeStream"]
  G["FrameQueue::commit: increment count"] --> H["Set queueFilled at capacity and wrap index"]
  I["MovieRender::draw"] --> J["loadGtmodeRenderAssets: active field 4"]
  J -->|nonnegative active frame outside Japan| K["pdimpeg::sendAudio on second RPC"]
```

`FrameQueue::commit()` locks `mutex`, increments `count`, sets `queueFilled = 1` the first time
`count == capacity`, and wraps `index = (index + 1) % capacity`.

## Frame-queue footprints, macroblock saturation, and audio sync

### Frame queue footprint and fill boundary

For a synthetic `640 × 448` RGBA movie frame, each frame occupies `640 * 448 * 4 = 1,146,880`
bytes:

- **Europe (capacity 2):** total queue storage is `2,293,760` bytes. Starting from
  `(count, index) = (0, 0)`, two `FrameQueue::commit()` calls produce `(2, 0)` and set
  `queueFilled = 1`.
- **Japan and North America (capacity 3):** total queue storage is `3,440,640` bytes. After two
  commits, `(count, index) = (2, 2)` and `queueFilled` remains `0` until the third commit.

### Macroblock saturation (`write_block.s`)

`writeBlock__4mpegPUcPvi` ([write_block.s](../../src/core/movie/write_block.s)) reads 768 bytes of
signed 16-bit samples in `768 / 64 = 12` iterations and packs `12 * 32 = 384` clamped unsigned
bytes into `[0, 255]`. On its prediction-add path:

- Prediction `250` plus residual `+10` sums to `260` and saturates to `255`.
- Prediction `4` plus residual `−7` sums to `−3` and saturates to `0`.

### Field-4 audio synchronization window (outside Japan)

Outside Japan, `MpegSurface::open()` initializes `m_frame = -1`. On GS field 4,
`loadGtmodeRenderAssets()` reads `m_frame` and post-increments it, skipping `pdimpeg::sendAudio()`
([pdi_mpeg_rpc.cpp](../../src/core/system/pdi_mpeg_rpc.cpp)) on the initial `−1`. On active
nonnegative frames:

- **Europe (`40,000` µs/frame, margin `20,000` µs):** frame `0` computes `start = 0`, skips
  subtracting `20,000` because `start < margin`, and sends `[0, 60,000]` µs; frame `1` sends
  `[20,000, 100,000]` µs; frame `9` sends `[340,000, 420,000]` µs.
- **North America (margin `16,685` µs):** frame `0` computes integer division
  `floor(2000000000 / 59933) + 16685 = 50,055` µs, sending `[0, 50,055]` µs.

These bounds trace the EE RPC arguments rather than IOP playback latency (see
[asymmetric movie audio window](../findings/regional-revisions.md#movie-audio-starts-with-an-asymmetric-time-window)).

Proof: `src/core/movie/decoder_buffers.cpp`, `mpeg::createDecoder()`, `mpeg::createInput()`, `mpeg::createFrames()`, `mpeg::FrameQueue::commit()`, `mpeg::runDecoder()`, `mpegInitEu()`; `include/core/movie/frame_queue.h`, `FrameCapacity`; `src/core/movie/write_block.s`, `writeBlock__4mpegPUcPvi`; `src/core/menu/menu_movie_play.cpp`, `MovieRender::draw()`; `src/core/menu/mpeg_surface.cpp`, `MpegSurface::open()`, `loadGtmodeRenderAssets()`; `src/core/system/pdi_mpeg_rpc.cpp`, `pdimpeg::sendAudio()`.
