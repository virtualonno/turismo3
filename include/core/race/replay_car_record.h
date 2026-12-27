#ifndef GT3_CORE_RACE_REPLAY_CAR_RECORD_H
#define GT3_CORE_RACE_REPLAY_CAR_RECORD_H

#include "core/race/engine_condition.h"

struct ReplayEquipmentRecord {
    long words[58];
};

// Race state of a car as far as replays restore it.
struct ReplayCarSetup {
    ReplayEquipmentRecord equipment;
    unsigned char reserved[24];
    int carColor;
};

struct ReplayCarRecord {
    int fields[5];
    int index;
    int reserved[2];
    ReplayCarSetup setup;
    unsigned char simulation[8416 - 528];
    int driverIndex;
    bool automatic;
    bool assisted;
    int tireGrade;
    bool ghost;
    bool human;
    int reservedDriver[3];
    EngineCondition condition;

    const EngineCondition &engineCondition() const { return condition; }
    void setEngineCondition(const EngineCondition &value) { condition = value; }
    bool isAutomatic() const { return automatic; }
    void setAutomatic(bool value) { automatic = value; }
    int fittedTireGrade() const { return tireGrade; }
    void setTireGrade(int value) { tireGrade = value; }
    bool hasGhostOption() const { return ghost; }
    void setGhostOption(bool value) { ghost = value; }
    bool isHuman() const { return human; }
    void setHuman(int value) { human = value; }
};

#endif
