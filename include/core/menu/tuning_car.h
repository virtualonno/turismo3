#ifndef GT3_CORE_MENU_TUNING_CAR_H
#define GT3_CORE_MENU_TUNING_CAR_H

#ifdef __GNUG__
#pragma interface
#endif

#include "core/garage/car_information_flags.h"
#include "core/garage/car_part_ids.h"
#include "core/garage/equipment_records.h"
#include "core/menu/records_menu_arg.h"

struct TuningCar {
    char reserved[16];
    char parts[1];
};

// The saved menu selection: the race the player picked and the car being tuned.
struct TuningSelection {
    char reserved[0x44];
    char raceCode[0x540 - 0x44];
    TuningCar *car;
};

static inline TuningCar *selectedTuningCar() {
    TuningSelection *selection = (TuningSelection *)((char *)gt2k_game::getGameStatus() + 0x307c8);
    return selection->car;
}

// Whether the car being tuned owns a part.
static inline bool ownsTuningPart(CarPartId part) {
    TuningCar *car = selectedTuningCar();
    if (!car)
        return false;
    return ((const CarInformationFlags *)car->parts)->test(part) != 0;
}

#endif
