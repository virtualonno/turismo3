#ifndef CORE_RACE_RACE_INFO_PLAYERS_H
#define CORE_RACE_RACE_INFO_PLAYERS_H

#include "core/race/race_info_header.h"
#include "core/race/replay_header.h"

extern "C" RaceInfoHeader *initializeRaceInfo(RaceInfoHeader *);
extern "C" void destroyRaceInformation(RaceInfoHeader *, int);
extern "C" void constructCarEquipments(void *);
extern "C" void destroyCarEquipments(void *, int);

enum RaceInfoCategory {
    MachineTestCategory = 2,
    EquippedRaceCategory = 6
};

struct InfoLifetime {
    int fields[10];
    RecordedRaceSettings settings;
    int raceId[2];
    RaceInfoCategory category;
    int reserved[2];
    InfoLifetime() { initializeRaceInfo((RaceInfoHeader *)this); }
    ~InfoLifetime() { destroyRaceInformation((RaceInfoHeader *)this, 0); }
};

struct PlayerEquipment {
    unsigned char data[488];
    PlayerEquipment() { constructCarEquipments(this); }
    ~PlayerEquipment() { destroyCarEquipments(this, 2); }
};

struct PlayerRecord {
    long long id;
    int index;
    int fields[3];
    PlayerEquipment equipment;

    void clear() {
        id = 0;
        index = -1;
        fields[0] = 0;
        fields[1] = 0;
        fields[2] = 0;
    }
};

#endif
