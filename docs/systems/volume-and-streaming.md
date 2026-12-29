# Disc volumes and asset streaming

CORE loads game data from `gt3.vol`, a sector-addressed RoFS volume mounted through a dedicated
worker thread and a `0x40000`-byte pipe. Unlike the boot loader's six-byte-prefixed `CORE.GT3`
container ([formats](../formats.md)), `gt3.vol` is an indexed archive of individual raw or
DEFLATE-compressed files read on demand rather than one continuous stream.

## Buffers, thread priorities and sector granularity

`initializeLoadWorker()` ([load_requests.cpp](../../src/core/system/load_requests.cpp)) allocates
a 12,672-byte archive workspace and starts `loadWorkerMain()` on a `0x8000`-byte (32,768-byte)
stack at EE thread priority 4. `openArchiveContext()` ([archive_io.cpp](../../src/core/system/archive_io.cpp))
binds the `DATABASE_ARCHIVE` context starting at sector 0 and validates the archive signature with
`hasRoFSHeader()`.

| Buffer or parameter | Size or value | Owner |
| --- | ---: | --- |
| Archive workspace | 12,672 bytes | `initializeLoadWorker()` |
| Load worker thread stack | `0x8000` (32,768 bytes) | `loadWorkerMain()` |
| Pipe read buffer (`pdipipe::openRead()`) | `0x40000` (262,144 bytes) | `loadWorkerMain()` |
| Compressed refill buffer | 8,192 bytes, 64-byte aligned | `GZIP::InflateLoader` |
| Optical disc sector size | 2,048 bytes (`1 << 11`) | `mountArchive()` |
| Worker priority (raw vs inflating) | 4 (raw) / 9 during inflate, restored to 4 | `loadWorkerMain()` |

## Mount and request execution flow

```mermaid
flowchart TD
  A["RaceIOPLoadModules::initialize: gt3.vol"] --> B["initializeLoadWorker: archive workspace 12672 bytes"]
  B --> C["openArchiveContext: DATABASE_ARCHIVE, sectors 0"]
  C --> D["pdicdvd::readSync: probe 64 bytes then whole sectors"]
  B --> E["loadWorkerMain: WaitSema and snapshot LoadJob"]
  F["readDatabaseFile: queueLoadRequest accepted"] --> G["notifyLoadWorker then waitLoadRequest"]
  G -->|worker notification| E
  E --> H["pdipipe::openRead: 0x40000"]
  H -->|flags zero| I["pdipipe::read: at most 0x40000 bytes"]
  H -->|flags nonzero| J["GZIP::InflateLoader: refill 8192 and inflate mode 0"]
  I --> K["loadWorkerMain: close pipe before WakeupThread"]
  J --> K
```

Callers submit jobs through `readDatabaseFile()` and `queueLoadRequest()`, wake the worker via
`notifyLoadWorker()`, and block in `waitLoadRequest()`. After snapshotting the queued `LoadJob`,
`loadWorkerMain()` opens a `0x40000`-byte read pipe and branches on the job's flags:

- **Raw jobs (`flags == 0`):** loop calling `pdipipe::read()` in chunks of at most `0x40000`
  bytes, polling the cancellation flag between iterations.
- **Compressed jobs (`flags != 0`):** temporarily change the worker thread priority from 4 to 9,
  construct `GZIP::InflateLoader` ([inflate_loader.cpp](../../src/core/gzip/inflate_loader.cpp))
  with an 8,192-byte, 64-byte-aligned refill buffer, run inflate mode 0 (`refill()` feeding chunks
  from the pipe), and restore priority to 4 before closing the pipe and waking the waiting thread.

## RoFS sector rounding and chunked cancellation boundaries

### RoFS header sector rounding

`mountArchive()` reads an initial 64-byte probe through `pdicdvd::readSync()` to inspect the RoFS
header, sums header words 3 and 4, and rounds up to 2,048-byte DVD sectors via
`(total + 2047) >> 11`:

- If words 3 and 4 sum to 2,048 bytes: `(2048 + 2047) >> 11 = 1` sector (2,048 bytes allocated).
- If words 3 and 4 sum to 2,049 bytes: `(2049 + 2047) >> 11 = 2` sectors (4,096 bytes allocated).

### Chunk boundaries, cancellation and ownership

For a raw read of 262,145 bytes (`0x40001`), the first `pdipipe::read()` transfers `0x40000`
(262,144) bytes and the second transfers the remaining 1 byte. Normal completion records status 3.
If cancellation is flagged between the two chunks, the worker exits the loop with status 2 and
closes the pipe before waking the caller. Only when the job's `ownsMemory` flag is set does the
worker free and null the output pointer; a caller-provided buffer is returned non-null alongside
status 2, so callers must check completion status rather than pointer non-nullity (see
[cancelled volume read ownership](../findings.md#cancelling-a-volume-read-does-not-always-return-a-null-pointer)).

Proof: `src/core/system/race_iop_load_modules.cpp`, `RaceIOPLoadModules::initialize()`; `src/core/system/archive_io.cpp`, `openArchiveContext()`, `mountArchive()`, `hasRoFSHeader()`; `src/core/system/load_requests.cpp`, `initializeLoadWorker()`, `readDatabaseFile()`, `loadWorkerMain()`, `waitLoadRequest()`; `src/core/gzip/inflate_loader.cpp`, `InflateLoader::InflateLoader()`, `InflateLoader::refill()`.
