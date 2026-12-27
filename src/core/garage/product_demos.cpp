#include "core/garage/course_catalog.h"

// The races that the title page shows by itself.

DemoRow *DemoRow::fixup() {
    event = (char *)this + (int)event;
    long offset = (int)course;
    course = (char *)this + offset;
    offset = (int)car;
    car = (char *)this + offset;
    return this;
}

template<> CatalogTable<DemoRow> *CatalogTable<DemoRow>::fixup() {
    rows = (DemoRow **)((char *)this + (int)rows);
    for (int i = 0; i < count; ++i) {
        long offset = (int)rows[i];
        rows[i] = ((DemoRow *)((char *)this + offset))->fixup();
    }
    return this;
}
