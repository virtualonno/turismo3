#include "core/garage/grouped_records.h"

// The cars of the arcade garage, listed by class.

WideRecord *WideRecord::fixup() {
    key = (int)((char *)this + key);
    long offset = value;
    value = (int)((char *)this + offset);
    return this;
}

WideGroup *WideGroup::fixup() {
    long offset = (int)entries;
    key = (int)((char *)this + key);
    entries = (WideRecord **)((char *)this + offset);
    for (int i = 0; i < count; ++i) {
        offset = (int)entries[i];
        entries[i] = ((WideRecord *)((char *)this + offset))->fixup();
    }
    return this;
}

WideDirectory *WideDirectory::fixup() {
    groups = (WideGroup **)((char *)this + (int)groups);
    for (int i = 0; i < count; ++i) {
        long offset = (int)groups[i];
        groups[i] = ((WideGroup *)((char *)this + offset))->fixup();
    }
    return this;
}
