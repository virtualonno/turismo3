# Card commands and saved records

Memory-card persistence separates three distinct layers: the serialized blocking transport wrapper
`McBlocking` ([memory_card.cpp](../../src/core/save/memory_card.cpp)), the sequential in-memory
record serializer `SavedGarage::save()` ([game_status_obj.cpp](../../src/core/garage/game_status_obj.cpp)),
and the timestamp and regional directory naming logic
([file.cpp](../../src/core/menu/memorycard/file.cpp),
[race_iop_load_modules.cpp](../../src/core/system/race_iop_load_modules.cpp)). The in-memory serialization order
does not by itself establish every wrapper header byte on the memory card.

## Regional directories and option layout

| Property | Japan | North America | Europe |
| --- | --- | --- | --- |
| CORE save directory | `BISCPS-15009` | `BASCUS-97102` | `BESCES-50294` |
| Loader directory code | `SCPS-15009` | `PBPX-95503` | `SCES-50294` |
| Passcode region field (`passcode.h`) | 0 | 0 | 1 |
| Trailing option reserved bytes | 112 | 108 | 100 (+8 B screen position) |
| Clock source (`CardDates::setCurrentTime()`) | `sceCdReadClock` | `readSystemClock()` | `readSystemClock()` |

Note that North America uses `PBPX-95503` in the boot loader ([filename.h](../../include/loader/filename.h))
and `BASCUS-97102` in CORE ([race_iop_load_modules.cpp](../../src/core/system/race_iop_load_modules.cpp)). The
replay camera option sits 4 bytes later in Japan than in North America and Europe
([replay_settings.h](../../include/core/race/replay_settings.h)).

## Blocking command adapter

`McBlocking` serializes every PlayStation 2 `libmc` operation behind a single `commandSema` held
from submission until asynchronous completion returns:

```mermaid
sequenceDiagram
  participant C as McBlocking::sceMcWrite
  participant S as commandSema
  participant M as SDK sceMcWrite
  C->>S: WaitSema
  C->>M: Submit fd, buffer, size
  loop submission result nonzero
    C->>C: yieldThread
    C->>M: Retry same request
  end
  C->>C: waitForMcCompletion obtains command and result
  C->>S: release for sceMcFuncNoWrite
  C->>C: Return completion result
```

If the SDK submission call returns nonzero (queue busy), the wrapper calls `yieldThread()` and
retries the exact same request until submission returns 0. Only after submission succeeds does
`waitForMcCompletion()` block for the IOP completion command and status, release `commandSema`,
and return the completion code.

## Garage cursor serialization

`SavedGarage::save()` advances a single byte cursor sequentially across six domains:

1. Game status and options (including Europe's horizontal and vertical display offsets from
   [garage_records.h](../../include/core/garage/garage_records.h)).
2. Car inventory (up to `GARAGE_CAPACITY = 200` vehicles).
3. Wheel inventory.
4. License test records (`LicenseRecords::save()` in
   [license_record.cpp](../../src/core/garage/license_record.cpp)).
5. Event, arcade, time-trial, free-run and machine-test records.
6. Championship grid and series state.

## Submission retries, BCD dates, and Japanese clock zeroing

### Submission retries versus completion status

Suppose `McBlocking::sceMcWrite()` submits a write and receives SDK submission return values
`[1, 1, 0]` followed by a completion result of `−2`:

1. Call 1 returns `1` (busy): the wrapper calls `yieldThread()` and retries.
2. Call 2 returns `1` (busy): the wrapper yields a second time and retries.
3. Call 3 returns `0` (accepted): `waitForMcCompletion()` executes once, releases `commandSema`
   for `sceMcFuncNoWrite`, and returns `−2` — never the `0` acceptance code from submission.

### BCD decoding and Japanese clock zeroing

`decodeBcd()` ([file.cpp](../../src/core/menu/memorycard/file.cpp)) converts packed BCD bytes as
`(byte & 0x0f) + (byte >> 4) * 10`. Input `0x21` decodes to `1 + 2 * 10 = 21`, which
`CardDates::setCurrentTime()` stores as year `2000 + 21 = 2021` (a decoded year of `1` becomes
`2001`), writing the identical timestamp to both creation and modification fields.

In Japan, `CardDates::setCurrentTime()` polls `sceCdReadClock` up to four times, requesting page
mode 20 on each failed read. Even when `sceCdReadClock` succeeds on an attempt, a nonzero clock
status byte still falls into the failure branch, zeroing every creation field, copying the zeroed
struct to the modification timestamp and returning 0 (see
[Japan timestamp zeroing](../findings/regional-revisions.md#japan-can-zero-both-save-timestamps-after-a-successful-clock-call)).

Proof: `src/core/save/memory_card.cpp`, `McBlocking::sceMcWrite()`, `commandSema`; `src/core/garage/game_status_obj.cpp`, `SavedGarage::save()`; `src/core/garage/license_record.cpp`, `LicenseRecords::save()`; `src/core/menu/memorycard/file.cpp`, `CardDates::setCurrentTime()`, `decodeBcd()`.
