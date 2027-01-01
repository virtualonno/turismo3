# Disc files, containers and binary records

`SYSTEM.CNF` selects each release's boot ELF. On the North American v1.10 disc, the root directory
holds 21 files: `PBPX_955.03`, `CORE.GT3`, `IOPRP224.IMG`, 16 IRX modules, `SYSTEM.CNF` and the
3,876,222,976-byte volume `GT3.VOL`. Japanese and European disc root counts were not independently
counted here. `GT3.VOL` is mounted by CORE after handoff and is separate from the boot ELF and
`CORE.GT3`.

## CORE.GT3 container

[Boot::CoreImage](../src/loader/core.cpp) reads `CORE.GT3` as little-endian bytes. Its first two
bytes hold a little-endian unsigned version number inspected by `DiskSource::version()`
([disk_source.cpp](../src/loader/disk_source.cpp)) and `MCardSource::version()`
([card_source.cpp](../src/loader/card_source.cpp)) before any inflation occurs (across all three
retail discs, bytes `01 01` decode to `0x0101 = 257`).

| On-disc offset | Width | Field and use |
| --- | ---: | --- |
| 0 | 2 | Little-endian unsigned version probed by `DiskSource::version()` and `MCardSource::version()` |
| 2 | 4 | Unpacked envelope allocation size (`unpacked.resize(read32(source->begin() + 2))`) |
| 6 | Remainder | Raw DEFLATE stream inflated via `GZIP::InflateBase::inflate(1)` |

`Boot::CoreImage::unpack()` parses two consecutive 16-bit length-prefixed cryptographic fields at
the start of the inflated buffer:

| Inflated envelope offset | Width | Field name in `src/loader/core.cpp` |
| --- | ---: | --- |
| 0 | 2 | `modulusSize` |
| 2 | `modulusSize` | `modulus` |
| `2 + modulusSize` | 2 | `signatureSize` |
| `4 + modulusSize` | `signatureSize` | `signature` |
| `4 + modulusSize + signatureSize` | Remaining bytes (`payloadSize`) | `payload` |

Verification and record loading are separate steps. `Boot::CoreImage::verify()` computes
`modularPower(signature, publicExponent, modulus)` using the regional exponent from
[loader/core.h](../include/loader/core.h) (`0x10001` JP, `0x101d1` US, `0x105b9` EU) and compares
it against the 64-byte SHA-512 digest of `payload`. Only if `verify()` succeeds does
`Boot::CoreImage::load()` copy records into EE memory:

| Payload offset | Width | Use |
| --- | ---: | --- |
| 0 | 4 | Record `count` |
| 4 | 4 | Entry address (`entry`, `08 00 10 00` = `0x00100008`) |
| 8 | Variable | `count` consecutive `(address: u32, size: u32, data[size])` records copied with `memcpy` |

No alignment rounding occurs between records: a 12-byte record beginning at payload offset 8 places
its data at offset 16 and the next record header at offset 28. Loaded memory ranges live in the
[program map](program-map.md); hashes of the packed file and loaded image live in
[build identities](build-identities.md).

## Disc volume (`gt3.vol`) and streaming jobs

CORE mounts `gt3.vol` as a sector-addressed RoFS archive via `openArchiveContext()` and
`mountArchive()` ([archive_io.cpp](../src/core/system/archive_io.cpp)). `hasRoFSHeader()` probes
the initial 64 bytes and reads whole 2,048-byte sectors using `(headerBytes + 2047) >> 11` (2,048
bytes require 1 sector; 2,049 bytes require 2 sectors, or 4,096 bytes). `loadWorkerMain()`
([load_requests.cpp](../src/core/system/load_requests.cpp)) opens each read on a `0x40000`-byte
`pdipipe` and branches on `LoadJob` flags: zero reads raw chunks of at most `0x40000` bytes, while
nonzero feeds an 8,192-byte, 64-byte-aligned refill buffer into `GZIP::InflateLoader`
([volume and streaming](systems/volume-and-streaming.md)).

## Menu page directories, garage saves and movie queues

- **Menu pages:** `gt2k_menu::loadControlPage()`
  ([page_manager.cpp](../src/core/menu/page_manager.cpp)) loads a page directory
  and resolves the first resource path, whereas race menus select regional `.pmb` resources
  (`menu/JP/` in Japan, language-prefixed paths elsewhere) via `loadRaceMenuPmb()`
  ([race_menu_page.cpp](../src/core/menu/race_menu_page.cpp)).
- **Garage serialization:** `SavedGarage::save()`
  ([game_status_obj.cpp](../src/core/garage/game_status_obj.cpp)) advances an output cursor
  through game status, car inventory, wheel inventory, licenses, records and championship grid
  state ([memory card and garage save](systems/memory-card-and-garage-save.md)). In-memory record
  layouts do not by themselves establish the complete on-card container header.
- **Movie buffers:** `createFrames()` and `createInput()`
  ([decoder_buffers.cpp](../src/core/movie/decoder_buffers.cpp)) size decoded frame queues to
  `width * height * 4` bytes per frame across 2 slots in Europe or 3 slots in Japan and North
  America, paired with scratchpad descriptors at `0x70002300` and `0x70002344`
  ([movie playback](systems/movie-playback.md)).

## Embedded loader and CORE payloads

The startup picture is a complete gzip member through its 4-byte `ISIZE` trailer; the object
immediately after it in `.data` is separate. Vector programs and the reflection model are extracted
retail binary arrays (digests in [build identities](build-identities.md#extracted-retail-content));
the `libkernl` Timer 3 alarm kernel patch images (`0x80076000` and `0x00082000`) are assembled
directly into `.data` from
[`src/core/lib/libkernl/kpatch_alarm.S`](../src/core/lib/libkernl/kpatch_alarm.S).

| Payload | Loader VA (US / JP / EU) | CORE VA (US / JP / EU) | Stored bytes |
| --- | --- | --- | ---: |
| Startup picture (`.data`) | `01027f38` / `01029938` / `01027f38` | — | 48,475 / 49,371 / 46,774 |
| VU1 program (`.data`) | `01034730` / `010364b0` / `010340b0` | `002f7440` / `002f3980` / `002f8a80` | 15,784 |
| VU0 program (`.rdata`) | `01040c00` / `01041180` / `01040580` | `00349600` / `00343900` / `0034af00` | 920 |
| Reflection model `envmapModel` (`.data`) | — | `00339540` / `00333840` / `0033ae80` | 11,504 |
| Kernel patch `80076000` (`.data`, assembled) | `0103d288` / `0103d5a8` / `0103cc08` | `00307a18` / `00302430` / `00309098` | 1,856 |
| Kernel patch `00082000` (`.data`, assembled) | `0103d9c8` / `0103dce8` / `0103d348` | `00308158` / `00302b70` / `003097d8` | 32 |

Stored VU byte sizes differ from DMA upload spans: `pglLoadMicrocode()` rounds the 15,784-byte
VU1 array (1,973 eight-byte microinstructions) up to 16-byte DMA quadwords, transferring 1,974
instruction units (15,792 bytes) across eight VIF `MPG` chunks
([VU1 upload rounding](findings.md#vu1-upload-counts-exceed-the-stored-instruction-count-by-one)).
The Japanese `80076000` kernel patch differs from the US/EU image only in the four alarm syscall
numbers in `kpatch_entry_table` (`0x18`/`0x1e`/`0x19`/`0x1f` under SDK 2.2.2 vs.
`0xfc`/`0xfe`/`0xfd`/`0xff` under SDK 2.2.4).

## Inflate table entries

[include/loader/inflate.h](../include/loader/inflate.h) defines an eight-byte `Huft` entry holding
a subtable pointer or literal/length value, a bit count and an operation tag, and reserves a
1,536-entry `Huft` pool (`1,536 × 8 = 12,288` bytes, distinct from the remaining inflater state).
In [gzip_inflate.cpp](../src/shared/gzip_inflate.cpp), whole-entry structure copies replicate
terminal entries across multiple code prefixes, reading the union's pointer bytes even when
consumers read only the 16-bit value. The historical 32-frame memory traces in
[observed loader execution](history.md#observed-loader-execution) record those unaligned
doubleword reads in both retail and rebuilt loaders.
