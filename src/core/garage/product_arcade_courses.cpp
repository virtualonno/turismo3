#include "core/garage/grouped_records.h"

// The courses of the arcade modes, listed by mode.

CompactRecord *CompactRecord::fixup() {
    key = (int)((char *)this + key);
    return this;
}

CompactGroup *CompactGroup::fixup() {
    long offset = (int)entries;
    key = (int)((char *)this + key);
    entries = (CompactRecord **)((char *)this + offset);
    for (int i = 0; i < count; ++i) {
        offset = (int)entries[i];
        entries[i] = ((CompactRecord *)((char *)this + offset))->fixup();
    }
    return this;
}

CompactDirectory *CompactDirectory::fixup() {
    groups = (CompactGroup **)((char *)this + (int)groups);
    for (int i = 0; i < count; ++i) {
        long offset = (int)groups[i];
        groups[i] = ((CompactGroup *)((char *)this + offset))->fixup();
    }
    return this;
}
