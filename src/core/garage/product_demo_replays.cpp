#include "core/garage/course_catalog.h"

// The replays that the memory card page offers.

DemoReplayRow *DemoReplayRow::fixup() {
    name = (char *)this + (int)name;
    return this;
}

template<> CatalogTable<DemoReplayRow> *CatalogTable<DemoReplayRow>::fixup() {
    rows = (DemoReplayRow **)((char *)this + (int)rows);
    for (int i = 0; i < count; ++i) {
        long offset = (int)rows[i];
        rows[i] = ((DemoReplayRow *)((char *)this + offset))->fixup();
    }
    return this;
}
