# Environment maps and reflection rendering

Car body reflections are synthesized at run time into a `128 × 256` GS surface by rendering the
surrounding sky and course three times at 120° azimuth intervals and compositing each capture
onto the 11,504-byte reflection mesh `envmapModel` ([envmap_render.cpp](../../src/core/camera/envmap_render.cpp)).

## Surface allocation and GS memory units

`renderEnvmap()` pairs a `128 × 256` color surface (GS format `0`, `PSMCT32`) with a `128 × 256`
depth surface (GS format `49`, `PSMZ24`):

- When the caller passes a negative VRAM base, both surfaces allocate GS VRAM dynamically.
- When the caller supplies a nonnegative base, color binds at `base` and depth binds immediately
  after it at `base + colorSurface.size()`. GS surface base and size units are Graphics
  Synthesizer block/page coordinates rather than CPU byte counts.

`envmapModel` is a separate 11,504-byte binary model asset declared in the extracted content
manifest whose internal pointers start as relative offsets until fixed up in place by
`fixupMenuModel()`.

## Three-pass capture and composite pipeline

```mermaid
flowchart TD
  A["renderShotEnvmap: captureShotEnvmap"] --> B["renderEnvmap: push attributes 0x887"]
  B --> C["Surface pair: 128 by 256, formats 0 and 49"]
  C --> D["Three passes: pglRotateX 79.97501 then pglRotateZ minus 120 times i"]
  D --> E["drawEnvmapScene: applyView and draw sky"]
  E -->|parts list| F["beginDraw, drawParts by count, endDraw"]
  E -->|null list| G["drawAllModelPasses for course"]
  F --> H["pglTexFlush then bind target and color texture"]
  G --> H
  H --> I["pglRotateZ 240 minus 120 times i, drawAllModelPasses on envmapModel"]
```

`renderShotEnvmap()` delegates to `captureShotEnvmap()` and `renderEnvmap()`, which pushes PGL
attribute bits `0x887` before running loop index `i = 0, 1, 2`. In each pass:

1. The capture camera tilts by `pglRotateX(79.97501f)` and rotates about Z by `-120 * i` degrees.
2. `drawEnvmapScene()` applies the view matrix, draws the sky dome, and draws course geometry.
3. `pglTexFlush()` synchronizes the texture cache, binds the final reflection render target and
   the freshly rendered color surface as a texture, rotates about Z by `240 - 120 * i` degrees,
   and draws `envmapModel` via `drawAllModelPasses()`.

## Capture rotations and visibility list fallbacks

### Pass rotation angle pairs

Across the three iterations `i = 0, 1, 2`, the `(capture Z, composite Z)` degree pairs are:

| Pass `i` | Capture `pglRotateZ` | Composite `pglRotateZ` |
| ---: | ---: | ---: |
| 0 | `0°` | `240°` |
| 1 | `−120°` | `120°` |
| 2 | `−240°` | `0°` |

### Null versus empty visibility parts list

Inside `drawEnvmapScene()`, the branch between culled drawing and whole-course drawing tests only
whether the parts list pointer is null:

- **Non-null pointer whose first count word is `0`:** enters the parts-list path, calls
  `beginDraw()`, invokes `drawParts()` zero times, and calls `endDraw()`. An empty visibility cell
  therefore draws sky only with zero course geometry.
- **Null pointer:** takes the fallback path and calls `drawAllModelPasses()` on the entire course.

Proof: `src/core/camera/envmap_render.cpp`, `renderShotEnvmap()`, `captureShotEnvmap()`, `renderEnvmap()`, `drawEnvmapScene()`, `fixupMenuModel()`, `envmapModel`.
