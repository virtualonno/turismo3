#include "gt3/compiler.h"
#include "core/garage/garage_cell_shared.h"
#include "core/garage/garage_entries.h"
#include "core/garage/parameter_database.h"
#include "core/system/port_signal.h"
#include "core/system/virtual_slot.h"
#include "core/system/rtti_runtime.h"

__asm__(".comm __ti11GarageWheel,12,8");
__asm__(".comm __tiQ29gt2k_menut4Cell1Z11GarageWheel,12,8");

extern "C" {
void *__tfQ29gt2k_menu5pCell(void);
void destroyCell(void *cell, int flags) __asm__("_$_Q29gt2k_menu5pCell");
extern int __tiQ29gt2k_menu5pCell[2];
extern int __tiQ29gt2k_menut4Cell1Z11GarageWheel[3];
extern int __ti11GarageWheel[3];
extern const char wheelCellDispatch[];
extern const char wheelCellVtable[];
extern const char garageWheelRttiName[] __asm__(".L_garage_wheel_rtti_name");
extern const char garageWheelCellRttiName[] __asm__(".L_garage_wheel_cell_rtti_name");

GarageWheelCell *initializeWheelCell(GarageWheelCell *cell) {
    cell->next = 0;
    cell->dispatch = wheelCellDispatch;
    cell->previous = 0;
    cell->present = 0;
    cell->name[0] = 0;
    return cell;
}
}

void resetWheelEntry(WheelEntry *wheel) {
    wheel->data.present = 0;
    wheel->data.name[0] = 0;
}

void setWheelEntry(WheelEntry *wheel, const char *name) {
    if (name)
        strcpy(wheel->data.name, name);
    else
        wheel->data.name[0] = 0;
    wheel->data.present = 1;
}

const char *wheelEntryName(const WheelEntry *wheel) {
    if (!wheel->data.name[0])
        return 0;
    return wheel->data.name;
}

unsigned long wheelEntryKey(const WheelEntry *wheel) {
    return carDatabaseKey(wheel->data.name);
}

int serializedWheelEntrySize(void) {
    return 68;
}

static inline void copyBytes(void *dest, const void *src, unsigned int size) {
    void *(*copy)(void *, const void *, unsigned int) = memcpy;
    copy(dest, src, size);
}

const unsigned char *readWheelEntry(WheelEntry *wheel, const unsigned char *src) {
    copyBytes(&wheel->data, src, sizeof(wheel->data));
    return src + sizeof(wheel->data);
}

unsigned char *writeWheelEntry(const WheelEntry *wheel, unsigned char *dest) {
    copyBytes(dest, &wheel->data, sizeof(wheel->data));
    return dest + sizeof(wheel->data);
}

extern "C" void *__tfQ29gt2k_menut4Cell1Z11GarageWheel(void);

void *garageWheelTypeInfo(void) {
    if (!__ti11GarageWheel[0]) {
        __tfQ29gt2k_menut4Cell1Z11GarageWheel();
        __rtti_si(__ti11GarageWheel, garageWheelRttiName, __tiQ29gt2k_menut4Cell1Z11GarageWheel);
    }
    return __ti11GarageWheel;
}

void destroyGarageWheel(void *obj, int flags) {
    ((GarageCellHeader *)obj)->vtable = wheelCellVtable;
    destroyCell(obj, flags);
}

extern "C" void *__tfQ29gt2k_menut4Cell1Z11GarageWheel(void) {
    if (!__tiQ29gt2k_menut4Cell1Z11GarageWheel[0]) {
        __tfQ29gt2k_menu5pCell();
        __rtti_si(__tiQ29gt2k_menut4Cell1Z11GarageWheel, garageWheelCellRttiName, __tiQ29gt2k_menu5pCell);
    }
    return __tiQ29gt2k_menut4Cell1Z11GarageWheel;
}

void destroyGarageWheelCell(void *obj, int flags) {
    ((GarageCellHeader *)obj)->vtable = wheelCellVtable;
    destroyCell(obj, flags);
}

__asm__(
        ".section .rodata\n"
        ".balign 16\n"
        ".globl wheelCellDispatch\n"
        "wheelCellDispatch:\n"
        ".long 0x00000000\n"
        ".long garageWheelTypeInfo__Fv\n"
        ".long 0x00000000\n"
        ".long destroyGarageWheel__FPvi\n"
        ".long 0x00000000\n"
        ".long __lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell\n"
        ".long 0x00000000\n"
        ".long __ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell\n"
        ".long 0x61473531\n"
        ".long 0x65676172\n"
        ".long 0x65656857\n"
        ".long 0x73694c6c\n"
        ".long 0x00000074\n"
        ".long 0x00000000\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x694c3474\n"
        ".long 0x5a317473\n"
        ".long 0x61473131\n"
        ".long 0x65676172\n"
        ".long 0x65656857\n"
        ".long 0x0000006c\n"
        ".long 0x00000000\n"
        ".L_garage_wheel_rtti_name:\n"
        ".long 0x61473131\n"
        ".long 0x65676172\n"
        ".long 0x65656857\n"
        ".long 0x0000006c\n"
        ".L_garage_wheel_cell_rtti_name:\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x65433474\n"
        ".long 0x5a316c6c\n"
        ".long 0x61473131\n"
        ".long 0x65676172\n"
        ".long 0x65656857\n"
        ".long 0x0000006c\n"
        ".long 0x00000000\n"
        ".size wheelCellDispatch, . - wheelCellDispatch\n"
        ".balign 8\n"
        ".globl wheelCellVtable\n"
        ".globl _vt$Q29gt2k_menut4Cell1Z11GarageWheel\n"
        "wheelCellVtable:\n"
        "_vt$Q29gt2k_menut4Cell1Z11GarageWheel:\n"
        ".long 0x00000000\n"
        ".long __tfQ29gt2k_menut4Cell1Z11GarageWheel\n"
        ".long 0x00000000\n"
        ".long destroyGarageWheelCell__FPvi\n"
        ".long 0x00000000\n"
        ".long __lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell\n"
        ".long 0x00000000\n"
        ".long __ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell\n"
        ".size wheelCellVtable, . - wheelCellVtable\n"
        ".previous\n");
