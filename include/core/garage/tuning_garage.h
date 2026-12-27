#ifndef CORE_GARAGE_TUNING_GARAGE_H
#define CORE_GARAGE_TUNING_GARAGE_H

#include "core/garage/car_information_flags.h"
#include "core/race/engine_condition.h"
#include "core/garage/game_status_view.h"

struct GarageCarEntry;
struct StatusSlots;

struct GarageCarRecord {
    void *links[4];
    unsigned char info[0x204 - 0x10];
    EngineCondition engine;
};

struct GarageSession {
    unsigned char pad00[0x44];
    char raceName[0xc4 - 0x44];
    int nextMode;
    int raceMode;
    unsigned char padcc[0x538 - 0xcc];
    GarageCarRecord *currentCar;
    void *currentCarBody;
    GarageCarEntry *settingCar; // the garage car whose settings are open
    unsigned char pad544[0x548 - 0x544];
    char focusedWheelCode[0x588 - 0x548];
    int buyColor;
    int focusedGarageCar;
    int focusedWheel;
    unsigned char pad594[0x5d8 - 0x594];
    int focusedPart;
};

struct TuningGarage {
    unsigned char pad00[0x08];
    int days;
    int starts;
    CarInformationFlags ownedParts;
    int wins;
    long long money;
    long long prizeMoney;
    unsigned mileage;
    unsigned char pad2c[0x30 - 0x2c];
    unsigned selectedCar;
    unsigned char pad34[0xb8 - 0x34];
    int trophies;
    unsigned char padbc[0xc4 - 0xbc];
    int prizeCars;
    unsigned char padc8[0xf8 - 0xc8];
    long long wheelValue;
    unsigned char pad100[0x1f550 - 0x100];
    LicenseRecords licenses;
    unsigned char padLicenses[0x307c8 - 0x1f550 - sizeof(LicenseRecords)];
};

static inline StatusSlots *getGarageStatusSlots(TuningGarage *garage) {
    return reinterpret_cast<StatusSlots *>(reinterpret_cast<unsigned char *>(garage) + 0x307c8);
}

static inline TuningGarage *getGarage() {
    return reinterpret_cast<TuningGarage *>(gt2k_game::getGameStatus());
}

static inline GarageSession *getSession() {
    unsigned char *base = reinterpret_cast<unsigned char *>(getGarage());
    return (GarageSession *)(base + 0x307c8);
}

#endif
