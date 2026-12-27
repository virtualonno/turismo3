#include "core/garage/course_catalog.h"

// The courses that keep a best time.

CourseBestRow *CourseBestRow::fixup() {
    name = (char *)this + (int)name;
    return this;
}

template<> CatalogTable<CourseBestRow> *CatalogTable<CourseBestRow>::fixup() {
    rows = (CourseBestRow **)((char *)this + (int)rows);
    for (int i = 0; i < count; ++i) {
        long offset = (int)rows[i];
        rows[i] = ((CourseBestRow *)((char *)this + offset))->fixup();
    }
    return this;
}
