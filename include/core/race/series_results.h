#ifndef GT3_CORE_RACE_SERIES_RESULTS_H
#define GT3_CORE_RACE_SERIES_RESULTS_H

#include "core/system/virtual_slot.h"

struct CarEquipmentState;
CarEquipmentState *copyEquipment(CarEquipmentState *, const CarEquipmentState *);
extern "C" void constructCarEquipments(void *);
extern "C" void destroyCarEquipments(void *, int);
extern const int equipmentDispatch[];
extern const VirtualSlot equipmentDatabaseDispatch[];

namespace gt2k_race {

enum EntryFlag { FlagClear, FlagSet };

struct SeriesSavedEquipment {
    unsigned long key;
    unsigned char settings[456];
};

struct SeriesEquipmentDatabase {
    void *tables;
    const char *names, *descriptions;
    const int *dispatch;
    SeriesEquipmentDatabase() {}
    SeriesEquipmentDatabase(const SeriesEquipmentDatabase &source) {
        dispatch = reinterpret_cast<const int *>(equipmentDatabaseDispatch);
        tables = source.tables;
        names = source.names;
        descriptions = source.descriptions;
    }
};

struct SeriesEquipment : SeriesSavedEquipment, SeriesEquipmentDatabase {
    EntryFlag selected;

    SeriesEquipment() { constructCarEquipments(this); }
    SeriesEquipment(const SeriesEquipment &source)
        : SeriesSavedEquipment(source), SeriesEquipmentDatabase(source), selected(source.selected) {
        dispatch = equipmentDispatch;
    }
    ~SeriesEquipment() { destroyCarEquipments(this, 2); }
    SeriesEquipment &operator=(const SeriesEquipment &source) {
        copyEquipment(reinterpret_cast<CarEquipmentState *>(this), reinterpret_cast<const CarEquipmentState *>(&source));
        return *this;
    }
};

struct SeriesResultCar {
    SeriesEquipment equipment;
    int points, gridPosition;
    EntryFlag player;
};

struct ChampionshipProgress {
    unsigned char event[664];
    SeriesResultCar competitors[8];
    SeriesResultCar competitor(int position);
};

} // namespace gt2k_race

#endif
