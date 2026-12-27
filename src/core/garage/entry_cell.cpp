/* joined from src/core/garage/garage_entries.cpp */

#define GT3_EMIT_GARAGE_CAR_VTABLES
#include "core/garage/car_color_database.h"
#include "core/garage/car_information_flags.h"
#include "core/garage/garage_car_base_info.h"
#include "core/garage/garage_car_cell.h"
#include "core/garage/garage_cell_shared.h"
#include "core/garage/garage_entries.h"
#include "core/garage/parameter_database.h"
#include "core/garage/reguration_result.h"
#include "core/garage/garage_car.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/status_slots.h"
#include "core/menu/plist.h"
#include "core/race/race_entry.h"
#include "core/race/show_room_car.h"
#include "core/system/serialize.h"
#include "gt3/compiler.h"

extern "C" {
void _$_Q29gt2k_menu5pCell(void *, int);
extern char garageCarCellVt[] __asm__("_vt$Q29gt2k_menut4Cell1Z9GarageCar");
extern char garageCarVt[] __asm__("_vt$9GarageCar");
extern char garageCarInfoVt[] __asm__("_vt$9GarageCar$14CarInformation");
}

struct EquipmentStringTables;
const char *equipmentCarRecordString232(const EquipmentStringTables *car);
const char *carProfileName(unsigned long key);
int garageCarProfileName(unsigned int);
int getCarPrice(void *spec);

struct GarageEntryView {
    void *links[4];
    EntryCarSpec spec;
};

struct CarCellLinks {
    CarCellLinks *next, *previous;
    char *dispatch;

    CarCellLinks() {
        next = previous = 0;
        dispatch = garageCarCellVt;
    }
    ~CarCellLinks() {
        dispatch = garageCarCellVt;
        _$_Q29gt2k_menu5pCell(this, 0);
    }
};

struct GarageCarInfoInit {
    unsigned long equipment[58];
    unsigned database[3];
    char *dispatch;
    unsigned char condition[56];
    GarageCarInfoInit();
    ~GarageCarInfoInit() {}
};

struct SessionCarCell : CarCellLinks {
    GarageCarInfoInit car;
    int present, index;
    SessionCarCell();
};

static inline void copyBytes(void *dest, const void *src, unsigned int size) {
    void *(*copy)(void *, const void *, unsigned int) = memcpy;
    copy(dest, src, size);
}

SessionCarCell::SessionCarCell() {
    car.dispatch = garageCarInfoVt;
    dispatch = garageCarVt;
    present = 0;
    index = -1;
}

void resetCarEntry(GarageCarEntry *entry) {
    resetCarInfo(entry->car());
    entry->state.present = 0;
    entry->state.index = -1;
}

void populateCarEntry(GarageCarEntry *entry, const char *name) {
    ((CarInformationFlags *)entry->info)->load(carDatabaseKey(name));
    entry->state.present = 1;
}

ee_u64 garageCarCellName(unsigned int param_0) {
    struct GarageCarCellState *val_1;
    ee_u64 val_2;

    val_1 = (struct GarageCarCellState *)param_0;
    if (val_1->hasCarSpec == 0) {
        val_2 = 0;
    } else {
        val_2 = (int)equipmentCarRecordString232((const EquipmentStringTables *)((unsigned int)val_1 + 16));
    }
    return val_2;
}

unsigned carEntryColorFlags(GarageEntryView *entry, unsigned flags) {
    unsigned long id = entry->spec.carId();
    int index = entry->spec.colorIndex;
    unsigned color = g_carColorDatabase.getColorId(id, index);
    return flags | g_carColorDatabase.findColorNameEntry(color)->pad;
}

int garageCarProfileName(unsigned int param_0) {
    return (int)carProfileName(((EntryCarSpec *)(param_0 + 16))->carId());
}

int carEntrySetting(GarageEntryView *entry) {
    EntryCarSpec *car = &entry->spec;
    if (car->hasOverride())
        return garageCarProfileName((unsigned)entry);
    return car->defaultSetting();
}

GarageCarEntry *copyCarEntry(GarageCarEntry *dest, const GarageCarEntry *src) {
    *reinterpret_cast<CarInformationFlags *>(dest->car()) = *reinterpret_cast<const CarInformationFlags *>(src->car());
    int present = src->state.present;
    int index = src->state.index;
    dest->state.present = present;
    dest->state.index = index;
    return dest;
}

void carEntryPower(GarageCarEntry *entry, int *power, int *rpm) {
    ShowRoomCar car;
    car.setup(reinterpret_cast<CarEquipments *>(entry->info),
              reinterpret_cast<EngineCondition *>(entry->info + 500));
    *power = car.peakPower(rpm, 0x7073, 0);
}

int serializedCarEntrySize() {
    return carInfoPackedSize() + 8;
}

const unsigned char *readCarEntry(GarageCarEntry *entry, const unsigned char *src) {
    src = reinterpret_cast<CarInformationFlags *>(entry->car())->read(src);
    copyBytes(&entry->state, src, sizeof(entry->state));
    return src + sizeof(entry->state);
}

unsigned char *writeCarEntry(const GarageCarEntry *entry, unsigned char *dest) {
    dest = reinterpret_cast<const CarInformationFlags *>(entry->car())->write(dest);
    copyBytes(dest, &entry->state, sizeof(entry->state));
    return dest + sizeof(entry->state);
}
