#include "core/menu/car_preview_color_manager.h"
#include "core/garage/car_color_database.h"
#include "core/race/engine_condition.h"
#include "core/race/race_entry.h"
#include "core/race/show_room_car.h"

struct EquipmentStringTables;

extern "C" {
unsigned long carDatabaseKey(const char *code);
}

extern "C" void constructCarEquipments(EntryCarSpec *spec);
extern CarEquipmentState *copyEquipment(CarEquipmentState *dst, const CarEquipmentState *src);
extern const char *equipmentCarRecordString232(const EquipmentStringTables *tables);
extern const char *queryEquipmentValueA(const EntryCarSpec *spec);
extern const char *queryEquipmentValueB(const EntryCarSpec *spec);

CarPreviewColorManager *g_carPreviewManager;

CarPreviewColorManager::CarPreviewColorManager() {
    constructCarEquipments(&spec);
    active = 0;
}

void CarPreviewColorManager::clearActive() {
    active = 0;
}

void selectCarPreviewCode(void *mgr, const char *code) {
    CarPreviewColorManager *self = static_cast<CarPreviewColorManager *>(mgr);
    unsigned long id = carDatabaseKey(code);
    if (self->spec.setCarId(id)) {
        EngineCondition condition;
        reinterpret_cast<ShowRoomCar *>(self->showRoom)->setup(
            reinterpret_cast<CarEquipments *>(&self->spec), &condition);
        self->active = &self->spec;
    }
}

void CarPreviewColorManager::setEquipment(const CarEquipmentState *src) {
    copyEquipment(reinterpret_cast<CarEquipmentState *>(&spec), src);
    active = &spec;
    reinterpret_cast<ShowRoomCar *>(showRoom)->setup(
        reinterpret_cast<CarEquipments *>(const_cast<CarEquipmentState *>(src)),
        reinterpret_cast<EngineCondition *>(const_cast<unsigned char *>(
            reinterpret_cast<const unsigned char *>(src) + 500)));
}

const char *CarPreviewColorManager::recordString() {
    return equipmentCarRecordString232(reinterpret_cast<const EquipmentStringTables *>(active));
}

unsigned long CarPreviewColorManager::carId() {
    return active->carId();
}

int CarPreviewColorManager::valueA() {
    return reinterpret_cast<int>(queryEquipmentValueA(active));
}

int CarPreviewColorManager::valueB() {
    return reinterpret_cast<int>(queryEquipmentValueB(active));
}

int CarPreviewColorManager::getColorList() {
    return g_carColorDatabase.getColorCount(carId());
}

void CarPreviewColorManager::setColorBox(void *outColors, int flags) {
    int *dst = static_cast<int *>(outColors);
    int count = getColorList();
    for (int i = 0; i < count; ++i) {
        unsigned int colorId = g_carColorDatabase.getColorId(carId(), i);
        const CarColorNameEntry *entry = g_carColorDatabase.findColorNameEntry(colorId);
        dst[i] = entry->pad | flags;
    }
}

const char *CarPreviewColorManager::getColorName(int index) {
    if (index < 0 || index >= getColorList())
        return 0;
    unsigned int colorId = g_carColorDatabase.getColorId(carId(), index);
    return g_carColorDatabase.getColorName(colorId);
}

int CarPreviewColorManager::isFirstSettingSpecial() {
    return active->firstSetting() == 0x42;
}

EntryCarSpec *CarPreviewColorManager::getActive() {
    return active;
}

void createCarPreviewManager() {
    g_carPreviewManager = new CarPreviewColorManager();
}

CarPreviewColorManager *getCarPreviewManager() {
    return g_carPreviewManager;
}
