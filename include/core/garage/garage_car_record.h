#ifndef CORE_GARAGE_GARAGE_CAR_RECORD_H
#define CORE_GARAGE_GARAGE_CAR_RECORD_H

#include "core/garage/garage_car_info.h"

/* A car on the garage list, or one kept in the session. */
struct GarageCarRecord {
    void *links[4];
    GarageCarInfo spec;

    EntryCarSpec *entry() { return &spec; }
};

#endif
