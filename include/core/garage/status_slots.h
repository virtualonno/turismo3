#ifndef CORE_GARAGE_STATUS_SLOTS_H
#define CORE_GARAGE_STATUS_SLOTS_H

#include "gt3/edition.h"

#if GT3_REVISED_CONTROLLER_AXES
#define STATUS_CODES_TAIL { -1, -1, -1 }, { 1024, -1, -1 }, { 2048, -1, -1 }, { 4096, -1, -1 }, { 8192, -1, -1 }
#else
#define STATUS_CODES_TAIL { -1, -1, -1 }
#endif

struct GarageCarEntry;

int statusGridPackedSize();

struct StatusSlot {
    unsigned char data[552];
    int state;
    int reserved;
};

/* The cars entered in the current session. A slot either refers to an entry
   owned elsewhere or to the copy kept here. */
struct StatusSlots {
    unsigned char prefix[68];
    char name[64];
    char secondaryName[64];
    int reserved[3];
    int external[2];
    StatusSlot storage[2];
    StatusSlot *active;
    int mode;
    StatusSlot *slots[2];
    unsigned char statusTail[148];
    int arcadeMode;

    StatusSlot *firstSlot() const { return slots[0]; }
    void attach(StatusSlot *slot, int first);
    void copy(const StatusSlot *slot, int first);
    void copyEntry(const GarageCarEntry *entry, int first);
    void setName(const char *text);
    void resetActive();
};

/* The saved garage status owner embeds the live session slots after its records. */
struct StatusSlotOwner {
    unsigned char prefix[52];
    int selected;
    unsigned char data[0x307c8 - 56];
    StatusSlots records;

    StatusSlot *firstSlot() const;
    void attachSecond(StatusSlot *slot);
    void copyFirst(const StatusSlot *slot);
    void copySecond(const StatusSlot *slot);
};

#endif
