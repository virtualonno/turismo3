# Arena ownership and free space

CORE manages dedicated memory arenas such as the `0x22000`-byte (139,264-byte) race pool with
`pdistd::Allocator` ([pdistd_allocator.h](../../include/core/system/pdistd_allocator.h),
[pdistd_allocator.cpp](../../src/core/system/pdistd_allocator.cpp)). Because block headers,
alignment prefixes and split thresholds consume arena bytes, total backing size, requested
payload and recoverable free space are three separate quantities.

## Block header layout and interrupt safety

Each `pdistd::Allocator::Block` starts with four 32-bit EE pointers (16 bytes total): previous
and next physical neighbors plus previous and next free-list links. An allocated block marks
itself in use by setting both free-list links to `-1` (`isInUse()`), so no separate flag word is
needed.

Every free-list mutation disables EE interrupts and restores them only if interrupts were already
enabled on entry, allowing safe calls from contexts with interrupts masked or unmasked. All
allocations and arena boundaries align to at least 16 bytes (`alignUp()`), matching R5900
quadword load/store requirements.

| Constant or span | Value | Role |
| --- | ---: | --- |
| Race pool backing request | `0x22000` (139,264 bytes) | `malloc` in `RaceIOPLoadModules::initialize()` |
| Block header size | 16 bytes (4 pointers) | `pdistd::Allocator::Block` |
| Minimum alignment | 16 bytes | `Allocator::init()`, `alignUp()` |
| Split threshold | 32 bytes (header + 16-byte payload) | `Allocator::split()`, `Allocator::align()` |
| Initial usable payload at 16-byte alignment | `0x22000 - 16 = 139,248` bytes | One root free block covering the aligned span |

## Allocation, alignment and split flow

```mermaid
flowchart TD
  A["RaceIOPLoadModules::initialize: malloc 0x22000"] --> B["setRaceHeap: raceHeapStorage.init"]
  B --> C["Allocator::init: align start up and end down to 16"]
  C -->|freeList| D["Allocator::allocate: round payload and add 16"]
  D -->|no fit| E["Return null"]
  D -->|fit| F["unlinkFree then Allocator::align"]
  F -->|tail at least 32 bytes| G["split then linkFree"]
  G --> H["Set both free links to minus one, return payload"]
  F -->|smaller tail| H
```

`setRaceHeap()` ([race_heap.cpp](../../src/core/race/race_heap.cpp)) initializes
`raceHeapStorage` in mode 0 (best fit). `Allocator::init()` rounds the backing start pointer up
to 16 bytes and the end pointer down to 16 bytes, placing a single free block across the interior.
`Allocator::release()` resets the allocator bookkeeping and returns the original backing pointer
to its caller; `release()` never calls `free()` on the backing buffer itself.

## Free-list tie-breaking, splitting, and alignment gaps

### Best-fit tie-breaking and tail split threshold

In best-fit mode, `Allocator::allocate()` updates its chosen candidate whenever a free block is
`<=` the current best span (not strictly `<`). Given two eligible 96-byte free blocks with zero
alignment gap, the allocator therefore picks the **later** block in free-list order (see
[race pool equal-size ties](../findings.md#the-race-pool-breaks-equal-size-ties-in-favor-of-the-later-free-block)).

Now trace a 33-byte request aligned to 16 bytes:

1. `alignUp(33, 16)` rounds the payload to 48 bytes.
2. Adding the 16-byte `Block` header requires 64 bytes total.
3. Inside a 96-byte free block, the remainder is `96 - 64 = 32` bytes, which meets the 32-byte
   minimum split size (`16` header + `16` payload), so `Allocator::split()` creates a new 32-byte
   free block and inserts it via `linkFree()`.
4. Inside an 80-byte free block, the remainder is `80 - 64 = 16` bytes (`< 32`), so no split
   occurs and the extra 16 bytes remain attached to the allocated block until freed.

### Prefix alignment gaps

When a request requires alignment stricter than 16 bytes, `Allocator::align()` checks the leading
gap between the candidate block's payload address and the next aligned address:

- If a free block's payload begins at `16 mod 64` and the caller requests 64-byte alignment, the
  leading gap is 48 bytes (`>= 32`). `align()` carves that 48-byte prefix into a standalone free
  block ahead of the aligned allocation.
- If the leading gap is only 16 bytes (`< 32`), `align()` cannot form a valid prefix block and
  shifts the block header forward instead, absorbing the 16-byte gap into the preceding neighbor's
  boundary.

Proof: `src/core/system/race_iop_load_modules.cpp`, `RaceIOPLoadModules::initialize()`; `src/core/race/race_heap.cpp`, `raceHeapStorage`, `setRaceHeap()`; `include/core/system/pdistd_allocator.h`, `pdistd::Allocator::Block`, `isInUse()`; `src/core/system/pdistd_allocator.cpp`, `Allocator::init()`, `Allocator::allocate()`, `Allocator::align()`, `Allocator::split()`, `Allocator::linkFree()`, `Allocator::release()`, `alignUp()`.
