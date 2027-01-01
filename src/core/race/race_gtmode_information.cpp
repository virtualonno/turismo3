#include "core/garage/car_color_database.h"
#include "core/race/grid_setup.h"
#include "core/race/race_entry.h"
#include "core/race/race_info_header.h"
#include "core/race/race_info_players.h"
#include "core/race/race_information_slots.h"
#include "core/system/virtual_slot.h"
#include "game/RaceEntryPS2.h"
#include "game/RaceGTmodeInformation.h"
#include "race_organization.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/hud/race_display_types.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include "core/hud/race_hud_types.h"
#include <new>
#include "core/system/rtti_runtime.h"

struct CarEquipmentState;
extern CarEquipmentState *copyEquipment(CarEquipmentState *dest, const CarEquipmentState *src);

extern "C" {
int copyCarEquipmentState(...) __asm__("copyEquipment__FP17CarEquipmentStatePC17CarEquipmentState");
void *raceInformationTypeInfo() __asm__("__tf15RaceInformation");
extern int raceInformationTypeInfoObj[2] __asm__("__ti15RaceInformation");
}

struct GTModeInfo : InfoLifetime {
    const unsigned int *dispatch;
    int state[2];
    PlayerEquipment equipment;

    GTModeInfo();
};

struct GtModeInfo {
    unsigned char raceInfoPrefix[0x58];
    int options[2];
    unsigned char equipment[1];
};

struct GtModeEquipment {
    unsigned char data[0x1e8];
    int mode;
};

struct GtModeCar {
    unsigned char linkHeader[0x14];
    int flag;
    unsigned char carHeader[0x20 - 0x18];
    GtModeEquipment equipment;
};

extern const VirtualSlot GTModeInfoDispatch[] = {
    VIRTUAL_SLOT(__tf21RaceGTmodeInformation),
    VIRTUAL_SLOT(destroyGTModeInfo__FP14RaceInfoHeaderi),
    VIRTUAL_SLOT(getEventId__C15RaceInformation),
    VIRTUAL_SLOT(raceInformationResolvedId__FPv),
    VIRTUAL_SLOT(setRaceInformationOverrideId__FPvUl),
    VIRTUAL_SLOT(createGTModeEntries__Fv),
    VIRTUAL_SLOT(informationLastQuery),
    VIRTUAL_SLOT(secondOverride__C15RaceInformation),
    VIRTUAL_SLOT(raceInfoSetWord48__FUiUi),
    VIRTUAL_SLOT(getEntryLimit__C15RaceInformation),
    VIRTUAL_SLOT(raceInformationQuery9__FPC15RaceInformation),
    VIRTUAL_SLOT(applyGTModeEquipment__FPvT0),
    VIRTUAL_SLOT(prepareGTGrid__FP13GridSetupInfoP16RaceOrganization),
    VIRTUAL_SLOT(choosePresets__14PresetSelectorP10PresetRacePii),
    VIRTUAL_SLOT(chooseRange__14PresetSelectorP10PresetRaceii),
    VIRTUAL_SLOT(identityRaceInformation),
};

__asm__(".comm __ti21RaceGTmodeInformation,12,8");

extern int raceGTmodeInfoTypeInfoObj[3] __asm__("__ti21RaceGTmodeInformation");

GTModeInfo::GTModeInfo() : dispatch(reinterpret_cast<const unsigned int *>(GTModeInfoDispatch)) {
    state[1] = 0;
    category = EquippedRaceCategory;
}

void destroyGTModeInfo(RaceInfoHeader *object, int flags) {
    object->dispatch = reinterpret_cast<const unsigned int *>(GTModeInfoDispatch);
    destroyCarEquipments(reinterpret_cast<unsigned char *>(object) + 96, 2);
    destroyRaceInformation(object, flags);
}

RaceEntryBase *createGTModeEntries() {
    return new RaceEntryPS2();
}

void applyGTModeEquipment(void *info, void *car) {
    GtModeCar *c = static_cast<GtModeCar *>(car);
    if (c->flag == 0) {
        GtModeEquipment *dst = &c->equipment;
        copyEquipment(reinterpret_cast<CarEquipmentState *>(dst),
                      reinterpret_cast<const CarEquipmentState *>(static_cast<GtModeInfo *>(info)->equipment));
        dst->mode = 256;
    }
}

void prepareGTGrid(GridSetupInfo *info, RaceOrganization *org) {
    preparePlayerGrid(info, org);
}

void copyRaceCourseEntryEquipment(unsigned int info, unsigned long sourceEquipment) {
    copyCarEquipmentState((unsigned long)(int)reinterpret_cast<GtModeInfo *>(info)->equipment, sourceEquipment);
}

void RaceGTmodeInformation::selectCar(unsigned long id) {
    car.setCarId(id);
    car.setColorId(g_carColorDatabase.getColorId(car.carId(), 0));
}

unsigned long courseWord92(unsigned int info) {
    return reinterpret_cast<const GtModeInfo *>(info)->options[1];
}

void setCourseWord92(unsigned int info, unsigned int value) {
    reinterpret_cast<GtModeInfo *>(info)->options[1] = value;
}

unsigned long courseWord88(unsigned int info) {
    return reinterpret_cast<const GtModeInfo *>(info)->options[0];
}

void setCourseWord88(unsigned int info, unsigned int value) {
    reinterpret_cast<GtModeInfo *>(info)->options[0] = value;
}

extern "C" void *raceGTmodeInfoTypeInfo() __asm__("__tf21RaceGTmodeInformation");
extern "C" void *raceGTmodeInfoTypeInfo() {
    if (!raceGTmodeInfoTypeInfoObj[0]) {
        raceInformationTypeInfo();
        __rtti_si(raceGTmodeInfoTypeInfoObj, "21RaceGTmodeInformation", raceInformationTypeInfoObj);
    }
    return raceGTmodeInfoTypeInfoObj;
}
