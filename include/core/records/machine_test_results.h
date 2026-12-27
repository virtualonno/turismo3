#ifndef CORE_RECORDS_MACHINE_TEST_RESULTS_H
#define CORE_RECORDS_MACHINE_TEST_RESULTS_H

#include "core/garage/machine_test_record.h"
#include "core/garage/game_status_view.h"
#include "core/race/engine_condition.h"

namespace gt2k_menu {
void runNameEntry(void *arg);
}

namespace gt2k_game {
// The three machine tests, in the order their record tables are kept.
enum MachineTest { MACHINE_TEST_0_400, MACHINE_TEST_0_1000, MACHINE_TEST_MAX_SPEED };

// The tests as a result passcode numbers them.
enum MachineTestCode {
    MACHINE_TEST_CODE_0_400 = 3,
    MACHINE_TEST_CODE_0_1000,
    MACHINE_TEST_CODE_MAX_SPEED
};

// The menu view marks the start of the three CourseRecordTable instances.
inline MachineTestRecordSet *machineTestRecords() {
    return reinterpret_cast<MachineTestRecordSet *>(&getGameStatus()->machineTestRecords);
}

// The result encoder passes the equipment block starting at +16 to
// ShowRoomCar::setup and uses its first doubleword for regulationCarIndex.
struct MachineTestCar {
    unsigned char reserved[16];
    unsigned long carId;
    unsigned char equipment[516 - 24];
    EngineCondition condition;
};

void encodeTestRecord(char *out, unsigned int result, const MachineTestCar *car,
                      unsigned long category, int test, const char *name);
void recordMachineTest(int mode, unsigned int time, const MachineTestCar *car,
                       unsigned long category, float speed);
}

#endif
