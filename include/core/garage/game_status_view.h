#ifndef GT3_CORE_GARAGE_GAME_STATUS_VIEW_H
#define GT3_CORE_GARAGE_GAME_STATUS_VIEW_H

#include "core/garage/license_records.h"
#include "core/garage/time_attack_record.h"
#include "core/garage/trial_record.h"

namespace gt2k_game {

struct SoundConfig {
    int reserved;
    int menuSeEnabled;
    int settings[2];
    int raceSeEnabled;
    int raceOptions[11];
    int vibrationPort0;
    int secondTireGrade;
    int vibrationPort1;
    int replayOptions[3];
    int replaySeEnabled;
    int driverGhost;
    int driverHuman;
};

struct GameStatusRecordsView {
    unsigned char inventoryState[0x1f550];
    LicenseRecords licenseRecords;
    unsigned char courseEventRecords[0x246f8 - 0x1f550 - sizeof(LicenseRecords)];
    TrialRecordSet compulsoryRecords;
    TimeAttackRecordSet freeTTRecords;
    MachineTestRecordSet machineTestRecords;
    unsigned char championshipStorage[0x2ff38 - 0x2e560 - sizeof(MachineTestRecordSet)];
    SoundConfig soundConfig;
};

GameStatusRecordsView *getGameStatus();

} // namespace gt2k_game

#endif
