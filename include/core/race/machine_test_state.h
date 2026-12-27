#ifdef __GNUG__
#pragma interface
#endif

#ifndef GT3_CORE_RACE_MACHINE_TEST_STATE_H
#define GT3_CORE_RACE_MACHINE_TEST_STATE_H

#include "core/race/solitaire_state.h"
#include "gt3/edition_manifest.h"

struct MachineTestState : SolitaireSessionState {
    int reservedTest[GT3_MACHINE_TEST_RESERVED_COUNT];
    int test;
    unsigned char records[0xe1dc];
    unsigned char result[0x28];
    unsigned char pause[0x2d0];
    unsigned char replayPause[GT3_MACHINE_TEST_REPLAY_PAUSE_END - 0xe4d8];
    int finished;
};

#endif

#if defined(RACE_MACHINE_TEST_OWNER) && !defined(GT3_RACE_MACHINE_TEST_DEFERRED)
#define GT3_RACE_MACHINE_TEST_DEFERRED
extern "C" {
void __rtti_si(void *, const char *, void *);
void *raceSolitaireTypeInfo() __asm__("__tf13RaceSolitaire");
void *raceInformationTypeInfo() __asm__("__tf15RaceInformation");
extern int raceSolitaireTypeInfoObj[3] __asm__("__ti13RaceSolitaire");
extern int raceInformationTypeInfoObj[2] __asm__("__ti15RaceInformation");
extern int raceMachineTestTypeInfoObj[3] __asm__("__ti15RaceMachineTest");
extern int raceMachineTestInfoTypeInfoObj[3] __asm__("__ti26RaceMachineTestInformation");
}

static inline const char *raceMachineTestTypeName() { return "15RaceMachineTest"; }
static inline const char *raceMachineTestInfoTypeName() { return "26RaceMachineTestInformation"; }

struct RaceMachineTestDeferred {
    static void *infoTypeInfo() __asm__("__tf26RaceMachineTestInformation");
    static void *modeTypeInfo() __asm__("__tf15RaceMachineTest");
};

inline void *RaceMachineTestDeferred::infoTypeInfo() {
    if (!raceMachineTestInfoTypeInfoObj[0]) {
        raceInformationTypeInfo();
        __rtti_si(raceMachineTestInfoTypeInfoObj, raceMachineTestInfoTypeName(), raceInformationTypeInfoObj);
    }
    return raceMachineTestInfoTypeInfoObj;
}

inline void RaceMachineTestInformation::setFirstOption(int value) {
    options[0] = value;
}

inline int RaceMachineTestInformation::firstOption() const {
    return options[0];
}

inline void RaceMachineTestInformation::setSecondOption(int value) {
    options[1] = value;
}

inline int RaceMachineTestInformation::secondOption() const {
    return options[1];
}

inline void *RaceMachineTestDeferred::modeTypeInfo() {
    if (!raceMachineTestTypeInfoObj[0]) {
        raceSolitaireTypeInfo();
        __rtti_si(raceMachineTestTypeInfoObj, raceMachineTestTypeName(), raceSolitaireTypeInfoObj);
    }
    return raceMachineTestTypeInfoObj;
}
#endif
