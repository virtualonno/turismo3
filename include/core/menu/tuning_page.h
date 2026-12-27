#ifndef GT3_CORE_MENU_TUNING_PAGE_H
#define GT3_CORE_MENU_TUNING_PAGE_H

#include "core/garage/car_part_records.h"
#include "core/race/race_entry.h"

// The setting page edits its own copy of the garage car, which it holds after its windows.
struct TuningPage {
    char windows[0xe40];
    char carHeader[16];
    EntryCarSpec car;
};

inline EntryCarSpec *tunedCar(char *context) {
    return &((TuningPage *)context)->car;
}

#endif
