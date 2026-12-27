#include "core/garage/course_catalog.h"

// The prices.

PriceRow *PriceRow::fixup() {
    name = (char *)this + (int)name;
    return this;
}

template<> CatalogTable<PriceRow> *CatalogTable<PriceRow>::fixup() {
    rows = (PriceRow **)((char *)this + (int)rows);
    for (int i = 0; i < count; ++i) {
        long offset = (int)rows[i];
        rows[i] = ((PriceRow *)((char *)this + offset))->fixup();
    }
    return this;
}
