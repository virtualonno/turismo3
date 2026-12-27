# Names and evidence

All six retail executables are stripped of debug symbol tables. Reconstructed source therefore
carries four distinct naming classes: original strings embedded in RTTI or object constructors,
published Sony SDK and Tool Chain 2.0 library names, compiler/ABI aliases required by mangling or
relocations, and descriptive names chosen during reconstruction. Byte-exact compilation constrains
an object's size, layout, calling convention and control flow, but a verified behavioral role does
not by itself recover the original author's identifier spelling.

## Evidence classes

| Evidence source | What it establishes | Required corroboration |
| --- | --- | --- |
| Embedded C++ RTTI (`__ti*`, `__tf*`) and constructor strings | Exact original class spelling and single- or multi-base inheritance | Check vtable slot order, base adjustments and instance offsets |
| Published SDK header and matching library object | Routine spelling, argument widths and register ABI | Confirm linked SDK revision (2.2.2 vs 2.2.4), syscall numbers and relocations |
| Compiler or linker ABI alias | External linkage name required by cross-unit references | Verify exact target symbol and calling convention across all owning programs |
| Runtime string literals passed to item factories | Functional role of a child widget, bank entry or page key | Trace allocation loop, update path, draw path and destructor together |
| Hardware MMIO and coprocessor accesses | Register identity, bit index, mask and ordering | Confirm width, acknowledgement semantics and interrupt/cache guards |

## Structural corroboration examples

In [connect_status.h](../include/core/menu/connect_status.h) and
[connect_status.cpp](../src/core/menu/connect_status.cpp), `ConnectStatus::ConnectStatus()`
allocates eight child items formatted with `"entry_no_%d"` for indices 1 through 8, followed by
two separate children named `"entry"` and `"message"`. `ConnectStatus::onUpdate()`,
`ConnectStatus::onDraw()` and `ConnectStatus::~ConnectStatus()` each walk the same eight-element
array plus those two trailing pointers. Constructor keys, traversal bounds and teardown together
prove an eight-entry array with two sibling pointers, whereas a single field offset would not.

Hardware indices and masks are likewise kept distinct even when both fit in an `int`.
[include/eekernel.h](../include/eekernel.h) defines `INTC_VBLANK_S` as interrupt index 2, and
`VSync` in [src/lib/libkernl/glue.c](../src/lib/libkernl/glue.c) writes `1u << 2` (bitmask `4`)
to the interrupt status register to acknowledge vertical blank start. Naming the index and mask
separately preserves the hardware contract across callers.

## Cross-edition scope

A name applies across Japan, North America and Europe when callers, parameter widths, data layout
and relocated targets agree. Differing virtual addresses across builds are expected. Conversely,
two identical instruction sequences — such as empty virtual destructors or stub callbacks — can
belong to unrelated classes and require separate ownership proof from vtables and call sites.
Unresolved original spellings and descriptive names remain open to refinement whenever new
structural evidence emerges.
