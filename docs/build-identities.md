# Disc and executable identities

Each regional release supplies two on-disc program files — the boot ELF and the compressed
`CORE.GT3` container — plus one separately derived initialized flat image placed at EE address
`0x00100000` when the loader unpacks and copies `CORE.GT3`. Boot-ELF digests cover the entire
stripped ELF file including section headers and `.shstrtab`. Loaded CORE digests cover the exact
initialized extent from `0x00100000` through the end of initialized data, excluding the post-file
alignment gap and zero-initialized BSS (see [program map](program-map.md#address-ranges-and-post-file-gaps)).

In the target configuration, all six target executable digests, the compiler and assembler
digests, the four Tool Chain 2.0 archive digests and the North American ISO digest are directly
pinned. The Japanese and European ISO digests and the three packed `CORE.GT3` disc-file digests
below are retained as inventory entries pending independent whole-media verification.

## North America v1.10 · PBPX-95503

| Artifact | Class | Bytes | SHA-256 |
| --- | --- | ---: | --- |
| Retail disc ISO | Pinned media | 3,878,649,856 | `0946bb943a766d0afe057fbff5aa96132b16a797f3e3edc985a3b6d2f3afee0e` |
| `PBPX_955.03` | On-disc boot ELF (target) | 274,836 | `00a9bec4b54ff2557c3f362de935d4416456f6a979bcd15db94ca500720c7d3b` |
| `CORE.GT3` on disc | On-disc compressed container (inventory) | 887,311 | `fdcea2aa43231873592adee0fb96499f2e40979e0269191af1eafcf95da12b0b` |
| Loaded `CORE_US` image | Derived flat image at `0x00100000` (target) | 2,437,603 | `e7a00af1e924711e2441c9c0c00ad3a1f4b3f8b251cafac644a94d059abf3645` |

## Japan v1.01 · SCPS-15009

| Artifact | Class | Bytes | SHA-256 |
| --- | --- | ---: | --- |
| Retail disc ISO | Media (inventory) | 2,541,748,224 | `39f17e555e0eb4b5b4f211cb513f7cfc5e0f2cf11ac2ec9a3ec5159dea76c330` |
| `SCPS_150.09` | On-disc boot ELF (target) | 276,244 | `1e062b6f1a304f3920c259216841bd59de59187ff999b2ab2cdee89e7651eca2` |
| `CORE.GT3` on disc | On-disc compressed container (inventory) | 880,555 | `d37e92a6c306364c59befe6cdc98dd32c801aaf2d1fa827de718ab29327e7b1a` |
| Loaded `CORE_JP` image | Derived flat image at `0x00100000` (target) | 2,413,379 | `c6751d29f32ba9f87372fd75b54573c1f9686727e423375ea01ed1de6dd98536` |

## Europe v2.00 · SCES-50294

| Artifact | Class | Bytes | SHA-256 |
| --- | --- | ---: | --- |
| Retail disc ISO | Media (inventory) | 3,687,022,592 | `2ff5163568790d302a15b3e283cb710514d71ddc0caf6fefd8f887b0120f21b7` |
| `SCES_502.94` | On-disc boot ELF (target) | 273,172 | `1d3a9010cda8f7b483b376ae6cfe08192f966246bfe2447024c1112f4219d8ee` |
| `CORE.GT3` on disc | On-disc compressed container (inventory) | 889,927 | `95dc8d13f90e4c0f2a5cfc32eb50d9fd41393ae2bd31bf12e9b00635466008be` |
| Loaded `CORE_EU` image | Derived flat image at `0x00100000` (target) | 2,444,163 | `5c685f61acc0033003ca70ea3d5bcf87e86d0b61a4ebbb99c1376596a0649ade` |

## Extracted retail content

The content manifest pins the binary payloads extracted from the six retail executables and
included by source units during compilation. Shared payloads carry identical digests across the
loader and CORE (`display_vu1`/`pgl_vu1`, `display_vu0`/`pgl_vu0`, and the kernel patch images).

| Asset ID | Owning source unit | Programs | Bytes | SHA-256 |
| --- | --- | --- | ---: | --- |
| `startup_image_us` | `src/loader/startup_image.cpp` | `PBPX` | 48,475 | `f10c3f064391d68d1a1bffa59baf15125353980b2cb73982effa0904a626de80` |
| `startup_image_jp` | `src/loader/startup_image.cpp` | `SCPS` | 49,371 | `1bff0dac501c701a012041332694b469fbb99abe0bc633edacba744f2f203872` |
| `startup_image_eu` | `src/loader/startup_image.cpp` | `SCES` | 46,774 | `0fbd506e9fe128da165cf33371a2c3a1d1cfcec6b5072e1fab368cc615b6c5b8` |
| `display_vu1` / `pgl_vu1` | `src/loader/display_microcode.cpp`, `src/core/graphics/pgl_display.cpp` | All 6 | 15,784 | `f3be431ef5e6b8db9dc58bfc35c81e439fa185da1f98709156590c4fbd520e34` |
| `display_vu0` / `pgl_vu0` | `src/loader/display_microcode.cpp`, `src/core/graphics/pgl_display.cpp` | All 6 | 920 | `f40e75cbaf66031bee6f8285b61d5bef3bd129ff1323efb39c33bfff3ec674c0` |
| `envmap_model` | `src/core/camera/envmap_render.cpp` | `CORE_US`, `CORE_JP`, `CORE_EU` | 11,504 | `7651b8f953c789a6db0d3924ea44721f70d7c8d838c88de2301a63937e5e7add` |
| `kernel_patch_80076000` / `core_kernel_patch_80076000` | `src/loader/lib/libkernl/kpatch.c`, `src/core/lib/libkernl/thread_queue.c` | `PBPX`, `SCES`, `CORE_US`, `CORE_EU` | 1,856 | `91fea21c5fbac87ffaa363b2810520e72a916b9dcd79f35033036a548e19c914` |
| `kernel_patch_80076000_jp` / `core_kernel_patch_80076000_jp` | `src/loader/lib/libkernl/kpatch.c`, `src/core/lib/libkernl/thread_queue.c` | `SCPS`, `CORE_JP` | 1,856 | `18e22c37f27983914a0602b768aa3ecfceff047a559f68e4c1202bcffe849075` |
| `kernel_patch_00082000` / `core_kernel_patch_00082000` | `src/loader/lib/libkernl/kpatch.c`, `src/core/lib/libkernl/thread_queue.c` | All 6 | 32 | `d47a999d39291b36c3dc88f5d1592309257244b14f28df195fdaafe5ce698a78` |

## Tool Chain 2.0 binaries and reference archives

The C and C++ drivers share the `ee-gcc` executable, while `ee-as` is checked independently. The
four Tool Chain 2.0 static archives below are reference libraries used for comparison and archive
resolution; listing a reference archive does not establish which individual members each
executable links.

| File | Role | SHA-256 |
| --- | --- | --- |
| `ee-gcc` (DTL-S13010) | C and C++ compiler driver | `56207e4adb2723fbad10d5c55d1787a842b90deb590d0eb3c204118a2d167ecd` |
| `ee-as` (Tool Chain 2.0) | R5900 assembler | `cb909465e826106e8ad11f11bb201476a0b64a5012829cd2a440ca3eaf732a03` |
| `libgcc.a` | Reference archive | `8e7b39e41372e1692e0e0e2675614d47314d27f54d2da0bbd26e8e27bad60667` |
| `libstdc++.a` | Reference archive | `4a0e3874e6a7794a5bf2f6a70a354ebdba4c8dced6be1c151242421c3487d62a` |
| `libc.a` | Reference archive | `f0f49fa28d9f9229cd3986caa9d6e02a3604c3a3c36877339eee986153de34e8` |
| `libm.a` | Reference archive | `fa0426ebc066cbebce42431e9017cb294b67c782597808090dacaeb06f315c4f` |
