# Boot image selection and display

The boot ELF (`PBPX_955.03`, `SCPS_150.09`, `SCES_502.94`, loaded at `0x01000000`, entry
`0x01000008`) selects, inflates, verifies and copies `CORE.GT3` into lower Emotion Engine RAM
(`0x00100000`) while a second thread owns the Graphics Synthesizer. Both threads synchronize on a
single binary semaphore before device shutdown, display teardown and the `_ExecPS2` transfer to
CORE (`0x00100008`).

## Hardware and thread budgets

`Boot::startDisplay()` ([splash.cpp](../../src/loader/splash.cpp)) allocates a 16,384-byte,
64-byte-aligned thread stack and an 8,192-byte (512-quadword) GS packet buffer. It creates a
binary semaphore with initial count 1, immediately takes that semaphore on the main thread, and
launches `Boot::displayThread()` at EE thread priority 2.

| Resource | NTSC (US / JP) | PAL (EU) |
| --- | ---: | ---: |
| Display window | 640 × 448 | 640 × 512 |
| Inflated startup texture allocation | 256 KiB | 512 KiB |
| GS frame buffer pages | `0x00000` and `0x50000` | `0x00000` and `0x50000` |
| Texture VRAM base | `0xa0000` | `0xa0000` |
| Display thread stack / packet buffer | 16,384 B / 8,192 B | 16,384 B / 8,192 B |
| Fade / hold / inclusive end step | 15 / 120 / 150 | 12 / 100 / 124 |

## Loader-to-CORE handoff sequence

```mermaid
sequenceDiagram
  participant M as Loader main
  participant D as Boot::displayThread
  participant G as Display
  participant K as CORE startRaceModules
  M->>D: Boot::startDisplay takes semaphore and starts priority 2
  M->>M: Boot::initDevices then Boot::selectImage
  M->>M: Save path and call Boot::CoreImage::load
  D->>G: drawSlide, waitVBlank 2, setDisplayBuffer per slide step
  D->>G: Clear page 0, select it, draw texture 2 at 0x50000
  D-->>M: SignalSema releases Boot::waitForDisplay
  M->>M: Boot::endDisplay then Boot::endDevices
  M->>G: Display::shutdown
  alt null entry
    M->>M: Remain in failure loop
  else nonzero entry
    M->>M: loader::prepareExec and loader::execProgram
    M->>K: _ExecPS2 via CORE _start and main, argc 2, path and hot
  end
```

Even when `Boot::CoreImage::load()` returns a valid entry address, `main()`
([main.cpp](../../src/loader/main.cpp)) never jumps immediately into CORE. It always executes
`Boot::waitForDisplay()`, `Boot::endDisplay()`, `Boot::endDevices()` and `Display::shutdown()` in
that fixed order. Before signaling the completion semaphore and exiting, `Boot::displayThread()`
clears GS page 0, selects page 0 for display and draws texture 2 at full brightness into GS VRAM
page `0x50000`.

When `entry` is non-null, `loader::prepareExec()` ([prepare.cpp](../../src/loader/prepare.cpp))
writes `0x8` to `GS_CSR`, polls up to 240,000 iterations for the finish bit, and writes `0x8`
again unconditionally — even if polling times out, no boolean error stops the next call.
`loader::execProgram()` ([exec.cpp](../../src/loader/exec.cpp)) removes all 16 SBUS interrupt
handlers and invokes `_ExecPS2` with `argc = 2`, `argv[0]` holding the saved image path, `argv[1]`
holding `"hot"` and a trailing null terminator. Inside CORE, `startRaceModules()`
([race_iop_load_modules.cpp](../../src/core/system/race_iop_load_modules.cpp)) detects `"hot"` and binds GS VRAM
base `0x50000` as the texture for its own startup fade (`showStartupFrame()` in
[game_object.cpp](../../src/core/race/game_object.cpp)).

## Candidate selection and failure paths

`Boot::selectImage()` maintains four candidate slots in order: disc (index 0), memory card 0
(index 1), memory card 1 (index 2) and host (index 3). The loop probes both memory cards unless
Start is held, and probes the disc; the host slot has a name entry in `sourceNames` but is not
probed for a version in this loop.

Version selection scans forward with `>=`:

- With version vector `[3, 3, 2, 0]`, card 0 ties the disc and wins; card 1 loses.
- With `[3, 3, 3, 0]`, card 1 wins.
- With Start held from the initial entry, neither card is probed, yielding `[3, 0, 0, 0]` and
  selecting the disc.

Two distinct failure boundaries govern recovery:

1. **Source load failure:** If reading the chosen source fails, the loop calls
   `Boot::ImageChoice::clear()` on that slot and retries selection. `clear()` calls the source
   object's `clear()` method without zeroing the stored version number, and `MCardSource::clear()`
   is empty, so a failed memory card retains its last nonzero version on subsequent retries
   (see [failed card version retention](../findings.md#boot-selection-retains-a-failed-cards-last-nonzero-version)).
   Only a successful read transfers ownership of the source buffer out of the slot.
2. **Verification failure:** Once a source buffer loads, `Boot::CoreImage::load()`
   ([core.cpp](../../src/loader/core.cpp)) calls `Boot::CoreImage::verify()`. If the RSA/SHA-512
   check fails, `load()` returns null rather than retrying selection; `main()` completes display
   and device teardown and enters its failure loop.

## Brightness at the boundaries

Each slide step waits two vertical blanks (`waitVBlank(2)`). In NTSC (`StartupFadeFrames = 15`,
`StartupHoldFrames = 120`), `Boot::drawSlide()` evaluates counter 0 at brightness 0, counter 14 at
`14 / 15`, counters 15 through 134 at `1.0`, counter 135 on the falling ramp at `15 / 15`, and
counter 150 at `0`. Because the loop terminates only on strict `counter > 150`, an uninterrupted
NTSC slide issues 151 draws (125 in PAL, counters 0 through 124 inclusive).

By contrast, CORE's `showStartupFrame()` loops while the frame index is strictly below 150 (NTSC)
or 124 (PAL), ending at brightness `1 / 15` on index 149 (NTSC) or `1 / 12` on index 123 (PAL)
before clearing the screen separately (see
[boot display handoff](../findings.md#boot-display-leaves-a-different-picture-on-the-page-core-reads)).
Both traces count GS drawing loop iterations rather than measured wall-clock time.

Proof: `src/loader/main.cpp`, `Boot::selectImage()`, `Boot::ImageChoice::clear()`, `Boot::arguments`; `src/loader/splash.cpp`, `Boot::startDisplay()`, `Boot::displayThread()`, `Boot::drawSlide()`, `Boot::waitForDisplay()`, `Boot::endDisplay()`; `src/loader/core.cpp`, `Boot::CoreImage::load()`, `Boot::CoreImage::verify()`; `src/loader/prepare.cpp`, `loader::prepareExec()`; `src/loader/exec.cpp`, `loader::execProgram()`; `src/core/system/race_iop_load_modules.cpp`, `startRaceModules()`; `src/core/race/game_object.cpp`, `showStartupFrame()`.
