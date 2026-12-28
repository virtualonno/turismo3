#define GT3_EMIT_GARAGE_CAR_VTABLES
#include "core/garage/garage_car.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/game_status_layout.h"
#include "core/garage/garage_records.h"
#include "gt3/edition.h"
#include "core/garage/session_profile.h"
#include "core/garage/status_slots.h"
#include "core/garage/tuning_garage.h"
#include "core/menu/car_preview_color_manager.h"
#include "core/system/serialize.h"
#include <string.h>

GarageSessionState::GarageSessionState()
    : modeIndex(0),
      nextMode(0),
      raceMode(0),
      arcadeMode(8),
      firstCarSource(3),
      secondCarSource(3),
      currentCar(&carA),
      currentCarBody(0),
      primaryBattleCar(0),
      secondaryBattleCar(0),
      buyColor(0),
      focusedGarageCar(0),
      focusedWheel(0),
      focusedPart(88),
      arcadeChoiceMode(0),
      arcadeChoiceLevel(0),
      arcadeChoiceCourse(0),
      arcadeChoiceClass(0),
      arcadeChoiceCar(0),
      gameCardPort(0),
      replayCardPort(1),
      ghostCardPort(1) {
    modeName[0] = 0;
    raceName[0] = 0;
    focusedWheelCode[0] = 0;
}

void GarageSessionState::reset() {
    modeName[0] = 0;
    modeIndex = 0;
    raceName[0] = 0;
    nextMode = 0;
    raceMode = 0;
    arcadeMode = 8;
    firstCarSource = 3;
    secondCarSource = 3;
    currentCar = &carA;
    currentCarBody = 0;
    primaryBattleCar = 0;
    secondaryBattleCar = 0;
    focusedWheelCode[0] = 0;
    buyColor = 0;
    focusedGarageCar = 0;
    focusedWheel = 0;
    focusedPart = 88;
    demoLastCategory = -1;
    demoRepeats = 0;
    arcadeChoiceMode = 0;
    arcadeChoiceLevel = 0;
    arcadeChoiceCourse = 0;
    arcadeChoiceClass = 0;
    arcadeChoiceCar = 0;
}

void SessionProfile::set(const char *text, int slot) {
    if (text) {
        strcpy(name, text);
        index = slot;
    } else {
        name[0] = 0;
        index = -1;
    }
}

SessionProfile *SessionProfile::getName(char *out) {
    if (!name[0]) strcpy(out, "root");
    else strcpy(out, name);
    return this;
}

void StatusSlots::copy(const StatusSlot *slot, int first) {
    StatusSlot *dest = first ? &storage[0] : &storage[1];
    StatusSlot **target = first ? &slots[0] : &slots[1];
    int *flag = first ? &external[0] : &external[1];
    populateCarEntry((GarageCarEntry *)dest, (const char *)slot);
    *target = dest;
    *flag = 0;
}

void StatusSlots::attach(StatusSlot *slot, int first) {
    StatusSlot **target = first ? &slots[0] : &slots[1];
    int *flag = first ? &external[0] : &external[1];
    *target = slot;
    *flag = 1;
}

void StatusSlots::copyEntry(const GarageCarEntry *entry, int first) {
    StatusSlot *dest = first ? &storage[0] : &storage[1];
    StatusSlot **target = first ? &slots[0] : &slots[1];
    int *flag = first ? &external[0] : &external[1];
    copyCarEntry((GarageCarEntry *)dest, entry);
    *target = dest;
    *flag = 2;
}

void StatusSlots::setName(const char *text) {
    if (text)
        strcpy(name, text);
    else
        name[0] = 0;
}

void setStatusSlotsSecondaryName(unsigned int slotsAddr, const char *text) {
    StatusSlots *slots = reinterpret_cast<StatusSlots *>(slotsAddr);
    if (text != 0) {
        strcpy(slots->secondaryName, text);
    } else {
        slots->secondaryName[0] = 0;
    }
}

void setActiveStatusSlot(unsigned int slotsAddr, unsigned int slotAddr) {
    reinterpret_cast<StatusSlots *>(slotsAddr)->active = reinterpret_cast<StatusSlot *>(slotAddr);
    getCarPreviewManager()->setEquipment((const CarEquipmentState *)(slotAddr + 16));
}

void setSessionCarCode(GarageSession *session, const char *name) {
    StatusSlots *slots = (StatusSlots *)session;
    if (name) populateCarEntry((GarageCarEntry *)slots->storage, name);
    setActiveStatusSlot((unsigned)slots, (unsigned)slots->storage);
}

void StatusSlots::resetActive() {
    active = storage;
    active->state = 0;
}

// GarageSessionState embeds two GarageCar members in retail (represented here
// as SessionCarCell in game_status_layout.h), so ~GarageCar() is synthesized
// before finish_file() and inlines ~Cell<GarageCar>().
static inline void synthesizeGarageCarDtor(GarageCar *car) {
    car->~GarageCar();
}
