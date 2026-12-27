#ifndef CORE_SYSTEM_VIRTUAL_SLOT_H
#define CORE_SYSTEM_VIRTUAL_SLOT_H

// One entry of a compiler virtual table: the adjustment of "this", an index that is
// always zero here, and the routine. The first entry returns the type information.
struct VirtualSlot {
    short adjust, index;
    void (*function)();
};

// A slot refers to its routine by linkage name, declared as
//     void slot_NAME() __asm__("NAME");
// The prefix is needed because this compiler merges a plain C declaration with the C++
// routine of the same linkage name.
#define VIRTUAL_SLOT(name) { 0, 0, slot_##name }

#endif
