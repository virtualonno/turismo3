#ifndef CORE_GARAGE_RECORD_ENTRY_ARRAY_H
#define CORE_GARAGE_RECORD_ENTRY_ARRAY_H

#include "core/garage/entry_list.h"

extern "C" {
void constructCarEquipments(void *entry);
void destroyCarEquipments(void *entry, int flags);
}

struct RecordEntryItem : EntryList::Entry {
    RecordEntryItem() { constructCarEquipments(this); }
    ~RecordEntryItem() { destroyCarEquipments(this, 2); }
};

struct RecordEntryArray {
    unsigned char header[0x90];
    RecordEntryItem entries[8];
    RecordEntryArray();
};

#endif
