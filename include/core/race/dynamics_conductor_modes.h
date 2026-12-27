#ifndef CORE_RACE_DYNAMICS_CONDUCTOR_MODES_H
#define CORE_RACE_DYNAMICS_CONDUCTOR_MODES_H

#include "core/race/dynamics_conductor.h"

#if GT3_MULTIPLAYER_CONDUCTOR
class DynamicsConductorBattle2P : public DynamicsConductor {
public:
    DynamicsConductorBattle2P();
    virtual void v01() __asm__("battle2PAdvance");
    virtual int v10(void *limits) __asm__("configureSplitAssist__FP17DynamicsConductorPUc");
    virtual int v11(void *limits) __asm__("battle2PSettings");
    virtual void v12() __asm__("battle2PUpdatePits");
    virtual void recordSector(int car, int lap, int sector, unsigned time, unsigned elapsed)
        __asm__("battle2PRecordSector");
    virtual void stepCar(int index, void *input, int ticks, unsigned int frame,
                         unsigned int time, void *record, float dt)
        __asm__("finishBattleLap");
    virtual void carOptions(int index, int *a, int *b, int *c, int *d)
        __asm__("battle2POptions");
    virtual void queryLimits(int index, int *a, int *b, int *c)
        __asm__("setHandicapLimits__FP17DynamicsConductoriPiT2T2");
    virtual int v30() __asm__("battle2pCourseMode__FUi");
    virtual int gapReference() __asm__("battle2pFinishFlag__FUi");
    virtual int v35() __asm__("battle2PModeAllowed");
#if GT3_EARLY_AI_NOTICE_GUARD
    virtual void wheelContacts(CarPhysics *car, int flagged, int offTrack)
        __asm__("freeRunEmptyHookEu");
#else
    virtual void wheelContacts(CarPhysics *car, int flagged, int offTrack)
        __asm__("battle2pEmptyHook");
#endif
};
#if GT3_EARLY_AI_NOTICE_GUARD
#define GT3_BATTLE_EMPTY_HOOK_NAME freeRunEmptyHookEu
#else
#define GT3_BATTLE_EMPTY_HOOK_NAME battle2pEmptyHook
#endif
#define GT3_DEFINE_BATTLE_ADVANCE() \
    void DynamicsConductorBattle2P::v01() { \
        advanceSectorHistory(this); \
    }
#else
class DynamicsConductorBattle2P : public DynamicsConductor {
public:
    DynamicsConductorBattle2P();
    virtual void carOptions(int, int *, int *, int *, int *);
};
#ifdef GT3_BATTLE_2P_OWNER
class DynamicsConductorBattle : public DynamicsConductor {
public:
    virtual void v01() {}
};
#endif
#define GT3_BATTLE_EMPTY_HOOK_NAME battleConductorNoopJp
#define GT3_DEFINE_BATTLE_ADVANCE() \
    extern "C" void battle2PAdvance(DynamicsConductor *race) { \
        advanceSectorHistory(race); \
    }
#endif

class DynamicsConductorBattleMP : public DynamicsConductor {
public:
    DynamicsConductorBattleMP();
    virtual void v01() __asm__("battleMPAdvance");
    virtual float compensateGap(CarStateSub *leader, CarStateSub *car, float scale)
        __asm__("compensateMultiplayerCar__FP17DynamicsConductorP11CarStateSubT1f");
    virtual int v10(void *limits) __asm__("configureMultiplayerAssist__FP17DynamicsConductorPUc");
    virtual int v11(void *limits) __asm__("battleMPSettings");
    virtual void v12() __asm__("battleMPUpdatePits");
    virtual void recordSector(int car, int lap, int sector, unsigned time, unsigned elapsed)
        __asm__("battleMPRecordSector");
    virtual void carOptions(int index, int *a, int *b, int *c, int *d)
        __asm__("battleMPOptions");
    virtual int v30() __asm__("battleMpCourseMode__FUi");
    virtual int gapReference() __asm__("battleMpFinishFlag__FUi");
    virtual int v35() __asm__("battleMPModeAllowed");
    virtual void wheelContacts(CarPhysics *car, int flagged, int offTrack)
        __asm__("battleMpEmptyHook");
};

#if GT3_MULTIPLAYER_CONDUCTOR
#define GT3_MACHINE_TEST_EMPTY_HOOK machineTestEmptyHook
#else
#define GT3_MACHINE_TEST_EMPTY_HOOK conductorHookJpC
#endif

class DynamicsConductorMachineTest : public DynamicsConductor {
public:
    DynamicsConductorMachineTest();
    virtual int v05() __asm__("machineTestOptionB");
    virtual int v06() __asm__("machineTestOptionA");
    virtual void crossSector(int car, int lap, int sector, unsigned ticks, unsigned time, unsigned elapsed)
        __asm__("machineTestSectorNotice");
#if GT3_MULTIPLAYER_CONDUCTOR
    virtual void stepCar(int index, void *input, int ticks, unsigned int frame,
                         unsigned int time, void *record, float dt)
        __asm__("machineTestEmptyHook");
#else
    virtual void stepCar(int index, void *input, int ticks, unsigned int frame,
                         unsigned int time, void *record, float dt)
        __asm__("conductorHookJpC");
#endif
    virtual int crossCourseMarker(int car, int lap, unsigned ticks, unsigned time, unsigned elapsed)
        __asm__("finishMachineTest");
    virtual void carOptions(int index, int *a, int *b, int *c, int *d)
        __asm__("machineTestOptions");
    virtual void v27() __asm__("advanceMachineTestGhost__FP17DynamicsConductor");
    virtual float carProgress(CarPhysics *car) __asm__("machineTestDistance");
    virtual int v29(CarPhysics *car) __asm__("machineTestLapTime");
    virtual int v30() __asm__("menuStubReturnZeroTwo__Fv");
    virtual float courseDistance1c() __asm__("machineTestDistance__FP17DynamicsConductor");
    virtual int sectorCount() __asm__("machineTestStage__FP17DynamicsConductor");
    virtual float sectorDistance(int index) __asm__("machineTestSectorEnd__FP17DynamicsConductori");
};

class DynamicsConductorLicense : public DynamicsConductor {
public:
    DynamicsConductorLicense();
    virtual int v05() __asm__("licenseConductorTrackFlag__Fv");
    virtual int v06() __asm__("licenseInactive");
    virtual int v07() __asm__("licenseAlternateMode");
    virtual int drivingRecordIndex(CarPhysics *car, int finish)
        __asm__("raceMarkerIndex__FP17DynamicsConductorP10CarPhysicsi");
    virtual void tickCountdown() __asm__("menuEmptyHookTwo");
    virtual void v14() __asm__("stepLicenseCars");
    virtual void crossSector(int car, int lap, int sector, unsigned ticks, unsigned time, unsigned elapsed)
        __asm__("licenseSectorNotice");
    virtual void startLapTiming(int car, unsigned time, int remaining, float fraction)
        __asm__("finishLicensePitService__FP17DynamicsConductoriUi");
    virtual void stepCar(int index, void *input, int ticks, unsigned int frame,
                         unsigned int time, void *record, float dt)
        __asm__("finishLicenseSector");
    virtual int crossCourseMarker(int car, int lap, unsigned ticks, unsigned time, unsigned elapsed)
        __asm__("finishLicenseLap");
    virtual void v23(int playback) __asm__("initializeLicenseGrid");
    virtual void carOptions(int index, int *a, int *b, int *c, int *d)
        __asm__("licenseOptions");
    virtual void queryLimits(int index, int *a, int *b, int *c)
        __asm__("queryRaceRestrictions__FP17DynamicsConductoriPiT2T2");
    virtual void v27() __asm__("licenseGhostUpdate");
    virtual int v29(CarPhysics *car) __asm__("licenseLapTime__FP17DynamicsConductorP10CarPhysics");
    virtual int v30() __asm__("licenseLimit");
    virtual int v35() __asm__("menuStubReturnThreeOne__Fv");
    virtual int v36() __asm__("licenseConductorModeId__Fv");
    virtual int v37() __asm__("licenseConductorRuleFlag__Fv");
    virtual int v38() __asm__("licenseModeAllowed");
    virtual int v39() __asm__("menuStubReturnZeroThree__Fv");
    virtual void v41(CarPhysics *car, int type, int edge, float strength)
        __asm__("licenseContact");
};

class DynamicsConductorTimeTrial : public DynamicsConductor {
public:
    DynamicsConductorTimeTrial();
    virtual int v05() __asm__("timeTrialConductorGhostFlag__Fv");
    virtual int unlimitedLaps() __asm__("timeTrialConductorGhostType__Fv");
    virtual void tickCountdown() __asm__("pollPitRequest__FP17DynamicsConductor");
    virtual void v14() __asm__("timeTrialV14");
    virtual void crossSector(int car, int lap, int sector, unsigned ticks, unsigned time, unsigned elapsed)
        __asm__("timeTrialSectorNotice");
    virtual void startLapTiming(int car, unsigned time, int remaining, float fraction)
        __asm__("finishPitService__FP17DynamicsConductoriUi");
    virtual void stepCar(int index, void *input, int ticks, unsigned int frame,
                         unsigned int time, void *record, float dt)
        __asm__("finishTimeTrialLap");
    virtual void setup(int context) __asm__("timeTrialSetup");
    virtual void start(int playback) __asm__("timeTrialStart");
    virtual void carOptions(int index, int *a, int *b, int *c, int *d)
        __asm__("timeTrialOptions");
    virtual void queryLimits(int index, int *a, int *b, int *c)
        __asm__("timeTrialLimits");
    virtual void v27() __asm__("timeTrialGhostUpdate");
    virtual int v29(CarPhysics *car) __asm__("timeTrialLapTime");
    virtual int v30() __asm__("timeTrialConductorInitFlag__Fv");
    virtual int v35() __asm__("timeTrialCourseRuleCode__FUi");
    virtual int v36() __asm__("timeTrialConductorModeId__Fv");
    virtual int v37() __asm__("timeTrialConductorRuleFlag__Fv");
    virtual int v38() __asm__("timeTrialModeAllowed");
    virtual int v39() __asm__("menuStubReturnZeroFour__Fv");
    virtual void v41(CarPhysics *car, int type, int edge, float strength)
        __asm__("timeTrialContact");
};

class DynamicsConductorFreePractice : public DynamicsConductor {
public:
    DynamicsConductorFreePractice();
    virtual int v35() __asm__("freePracticeConductorFlagA__Fv");
    virtual void v02() __asm__("orderGridCars__FP17DynamicsConductor");
    virtual void v03() __asm__("sortRaceOrderByTime__FP17DynamicsConductor");
    virtual int unlimitedLaps() __asm__("menuStubReturnThreeTwo__Fv");
    virtual int v10(void *limits) __asm__("freePracticeConductorFlagD__Fv");
    virtual int v11(void *limits) __asm__("freePracticeConductorFlagC__Fv");
    virtual void v12() __asm__("practiceUpdatePits");
    virtual void crossSector(int car, int lap, int sector, unsigned ticks, unsigned time, unsigned elapsed)
        __asm__("timedSectorNotice__FP17DynamicsConductoriiiUiUiUi");
    virtual void startLapTiming(int car, unsigned time, int remaining, float fraction)
        __asm__("notifyPitService__FP17DynamicsConductoriUi");
    virtual void stepCar(int index, void *input, int ticks, unsigned int frame,
                         unsigned int time, void *record, float dt)
        __asm__("timedLapNotice__FP17DynamicsConductoriiUiUiUi");
    virtual void start(int playback) __asm__("startPracticeTimes");
    virtual void carOptions(int index, int *a, int *b, int *c, int *d)
        __asm__("practiceOptions");
    virtual void queryLimits(int index, int *a, int *b, int *c)
        __asm__("practiceGrid");
    virtual int v29(CarPhysics *car) __asm__("practiceTimedLap");
    virtual int v30() __asm__("menuStubReturnZeroFive__Fv");
    virtual void wheelContacts(CarPhysics *car, int flagged, int offTrack)
        __asm__("menuEmptyHookThree");
    virtual int requiresService() __asm__("freePracticeConductorFlagB__Fv");
};

#if GT3_MULTIPLAYER_CONDUCTOR
#define GT3_SINGLE_PLAYER_START_HOOK menuEmptyHookFour
#define GT3_SINGLE_PLAYER_CONTACT_HOOK singlePlayerEmptyHook
#else
#define GT3_SINGLE_PLAYER_START_HOOK conductorHookJpD
#define GT3_SINGLE_PLAYER_CONTACT_HOOK menuEmptyHookFour
#endif

class DynamicsConductorSinglePlayer : public DynamicsConductor {
public:
    DynamicsConductorSinglePlayer();
    virtual void v01() __asm__("singlePlayerAdvance");
    virtual int v10(void *limits) __asm__("singlePlayerModeFlagB__Fv");
    virtual int v11(void *limits) __asm__("singlePlayerModeFlagA__Fv");
    virtual void v12() __asm__("singlePlayerUpdatePits");
    virtual void tickCountdown() __asm__("tickPitCountdown__FP17DynamicsConductor");
    virtual void recordSector(int car, int lap, int sector, unsigned time, unsigned elapsed)
        __asm__("singlePlayerRecordSector");
#if GT3_MULTIPLAYER_CONDUCTOR
    virtual void startLapTiming(int car, unsigned time, int remaining, float fraction)
        __asm__("menuEmptyHookFour");
#else
    virtual void startLapTiming(int car, unsigned time, int remaining, float fraction)
        __asm__("conductorHookJpD");
#endif
    virtual void carOptions(int index, int *a, int *b, int *c, int *d)
        __asm__("singlePlayerOptions");
    virtual void queryLimits(int index, int *a, int *b, int *c)
        __asm__("queryPitLapLimit__FP17DynamicsConductoriPiT2T2");
    virtual int gapReference() __asm__("singlePlayerFinishFlag__FUi");
    virtual int v35() __asm__("singlePlayerModeAllowed");
#if GT3_MULTIPLAYER_CONDUCTOR
    virtual void wheelContacts(CarPhysics *car, int flagged, int offTrack)
        __asm__("singlePlayerEmptyHook");
#else
    virtual void wheelContacts(CarPhysics *car, int flagged, int offTrack)
        __asm__("menuEmptyHookFour");
#endif
};

#endif

#ifdef GT3_BATTLE_2P_JP_EMIT
#if !GT3_MULTIPLAYER_CONDUCTOR
#include "core/system/virtual_slot.h"
extern "C" {
void slot_battleConductorTypeInfo(void) __asm__("__tf23DynamicsConductorBattle");
void slot_resetRaceOrder(void) __asm__("resetRaceOrder__FP17DynamicsConductor");
void slot_sortRaceOrder(void) __asm__("sortRaceOrder__FP17DynamicsConductor");
void slot_menuStubReturnZeroOne(void) __asm__("menuStubReturnZeroOne__Fv");
void slot_menuStubZeroE(void) __asm__("menuStubZeroE__Fv");
void slot_menuStubZeroD(void) __asm__("menuStubZeroD__Fv");
void slot_markerState(void) __asm__("markerState__C17DynamicsConductorPC10CarPhysics");
void slot_unlimitedLaps(void) __asm__("unlimitedLaps__17DynamicsConductor");
void slot_configureSplitAssist(void) __asm__("configureSplitAssist__FP17DynamicsConductorPUc");
void slot_conductorTimingHookB(void) __asm__("conductorTimingHookB");
void slot_v14(void) __asm__("v14__17DynamicsConductor");
void slot_raceSectorNotice(void) __asm__("raceSectorNotice");
void slot_conductorTimingHookA(void) __asm__("conductorTimingHookA");
void slot_conductorGhostDefaultFlag(void) __asm__("conductorGhostDefaultFlag__Fv");
void slot_menuEmptyStubB(void) __asm__("menuEmptyStubB");
void slot_setup(void) __asm__("setup__17DynamicsConductori");
void slot_start(void) __asm__("start__17DynamicsConductori");
void slot_initialize(void) __asm__("initialize__17DynamicsConductori");
void slot_setHandicapLimits(void) __asm__("setHandicapLimits__FP17DynamicsConductoriPiT2T2");
void slot_queryRunLineLimits(void) __asm__("queryRunLineLimits__FP17DynamicsConductoriPiT2T2");
void slot_ghostUpdateHook(void) __asm__("ghostUpdateHook");
void slot_raceCarDistance(void) __asm__("raceCarDistance");
void slot_currentLapTime(void) __asm__("currentLapTime__C17DynamicsConductorPC10CarPhysics");
void slot_battle2pCourseMode(void) __asm__("battle2pCourseMode__FUi");
void slot_courseDistance1c(void) __asm__("courseDistance1c__17DynamicsConductor");
void slot_battle2pFinishFlag(void) __asm__("battle2pFinishFlag__FUi");
void slot_sectorCount(void) __asm__("sectorCount__17DynamicsConductor");
void slot_sectorDistance(void) __asm__("sectorDistance__17DynamicsConductori");
void slot_conductorBattleReturnZeroB(void) __asm__("conductorBattleReturnZeroB__Fv");
void slot_conductorBattleReturnZeroC(void) __asm__("conductorBattleReturnZeroC__Fv");
void slot_conductorBattleReturnZeroD(void) __asm__("conductorBattleReturnZeroD__Fv");
void slot_conductorBattleReturnOne(void) __asm__("conductorBattleReturnOne__Fv");
void slot_menuEmptyStubA(void) __asm__("menuEmptyStubA");
void slot_conductorDefaultPenalty(void) __asm__("conductorDefaultPenalty__Fv");
}
#define JP_VSLOT(fn) { 0, 0, reinterpret_cast<void (*)()>(&fn) }
extern const VirtualSlot battle2pVtableJp[42] __asm__("_vt$25DynamicsConductorBattle2P") = {
    JP_VSLOT(slot_battleConductorTypeInfo),
    JP_VSLOT(battle2PAdvance),
    JP_VSLOT(slot_resetRaceOrder),
    JP_VSLOT(slot_sortRaceOrder),
    JP_VSLOT(slot_menuStubReturnZeroOne),
    JP_VSLOT(slot_menuStubZeroE),
    JP_VSLOT(slot_menuStubZeroD),
    JP_VSLOT(slot_markerState),
    JP_VSLOT(slot_unlimitedLaps),
    JP_VSLOT(slot_configureSplitAssist),
    JP_VSLOT(battle2PSettings),
    JP_VSLOT(battle2PUpdatePits),
    JP_VSLOT(slot_conductorTimingHookB),
    JP_VSLOT(slot_v14),
    JP_VSLOT(battle2PRecordSector),
    JP_VSLOT(slot_raceSectorNotice),
    JP_VSLOT(slot_conductorTimingHookA),
    JP_VSLOT(finishBattleLap),
    JP_VSLOT(slot_conductorGhostDefaultFlag),
    JP_VSLOT(slot_menuEmptyStubB),
    JP_VSLOT(slot_setup),
    JP_VSLOT(slot_start),
    JP_VSLOT(slot_initialize),
    JP_VSLOT(battle2POptions),
    JP_VSLOT(slot_setHandicapLimits),
    JP_VSLOT(slot_queryRunLineLimits),
    JP_VSLOT(slot_ghostUpdateHook),
    JP_VSLOT(slot_raceCarDistance),
    JP_VSLOT(slot_currentLapTime),
    JP_VSLOT(slot_battle2pCourseMode),
    JP_VSLOT(slot_courseDistance1c),
    JP_VSLOT(slot_battle2pFinishFlag),
    JP_VSLOT(slot_sectorCount),
    JP_VSLOT(slot_sectorDistance),
    JP_VSLOT(battle2PModeAllowed),
    JP_VSLOT(slot_conductorBattleReturnZeroB),
    JP_VSLOT(slot_conductorBattleReturnZeroC),
    JP_VSLOT(slot_conductorBattleReturnZeroD),
    JP_VSLOT(slot_conductorBattleReturnOne),
    JP_VSLOT(battleConductorNoopJp),
    JP_VSLOT(slot_menuEmptyStubA),
    JP_VSLOT(slot_conductorDefaultPenalty),
};
#endif
#endif
