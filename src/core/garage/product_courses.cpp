#include "core/garage/course_catalog.h"

// The courses.

CourseRow *CourseRow::fixup() {
    name = (char *)this + (int)name;
    return this;
}

template<> CatalogTable<CourseRow> *CatalogTable<CourseRow>::fixup() {
    rows = (CourseRow **)((char *)this + (int)rows);
    for (int i = 0; i < count; ++i) {
        long offset = (int)rows[i];
        rows[i] = ((CourseRow *)((char *)this + offset))->fixup();
    }
    return this;
}
