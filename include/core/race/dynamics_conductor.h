#ifndef CORE_RACE_DYNAMICS_CONDUCTOR_H
#define CORE_RACE_DYNAMICS_CONDUCTOR_H

#include "core/race/car_physics.h"
#include "core/race/pit_body_layout.h"
#include "core/race/driving_input.h"
#include "core/race/race_course.h"
#include "core/race/race_free_run.h"
#include "core/race/race_input.h"
#include "core/system/bit_stream_buffer.h"
#include "gt3/edition.h"

struct GhostEntry {
    Control control;
    GhostRecordSlot recordData;
    GhostRecordSlot *bestRecord;
    GhostRecordSlot *activeRecord;
    int recordState;
    int locked;
    unsigned char lockTail[8];
    int enabled;
    int activeFlag;

    int invalid();
    void update(void *input);
    void finish();
    void saveBest();
    void startRecording(CarPhysics *car, void *input, float dt);
    void startPlayback(CarPhysics *car, void *input, float dt);
};

class GhostManager {
public:
    virtual void v01();
    virtual void v02();
    virtual void v03();
    virtual void v04();
    virtual void v05();
    virtual void v06();
    virtual void v07();
    virtual void v08();
    virtual void v09();
    virtual void v10();
    virtual void v11();
    virtual void v12();
    virtual void v13();
    virtual void v14();
    virtual void v15();
    virtual void v16();
    virtual void v17();
    virtual void v18();
    virtual void v19();
    virtual void v20();
    virtual void v21();
    virtual void v22();
    virtual void v23();
    virtual void v24();
    virtual void v25();
    virtual void v26();
    virtual GhostEntry *getEntry(int id);
};

struct GhostRace : GhostManager {
    void *organization;
    DynamicsConductor *conductor;
    unsigned char raceState[0x9784 - 0xc];
    int replaying;
    virtual void v01();
};

struct PitManager {
    DynamicsConductor *owner;
    int count;
    RaceCourse *course;
    PitSlot slots[8];
    PitSlot *slotAt(int index) { return &slots[index]; }
    void initSlot(int index);
    void bindSlots();
    void update();
};

struct PitPoint {
    unsigned char positionPrefix[0x14];
    float distance;
    unsigned char directionPrefix[12];
    float value;
};

struct PitPoints {
    int count;
    PitPoint points[1];
};

struct PitLayout {
    unsigned char layoutHeader[0x18];
    PitPoints *points;
};

struct PitLane {
    RaceCourse *course;
    PitLayout *layout;
    int enabled;

    PitLane() : layout(0) {}
    int boxIndex(int index);
    float pointDistance(int index);
    float boxDistance(int index);
    float boxValue(int index);
};

#include "core/race/race_limits.h"

struct FreshTireState {
    float wear, loss;
    float warmWear, warmLoss;
    float wornWear, wornLoss;
    float maxWear, maxLoss;
    float pitThreshold;
    float maxWearRate;
};

class DynamicsConductor {
public:
    RaceFreeRun *race;
    unsigned char sessionHeader[0x84 - 4];
    FreshTireState freshTire;
    unsigned char freshTireTail[0xc8 - 0xac];
    CarPhysics cars[8];
    RaceCourse *course;
    unsigned char isReplay;
    unsigned char courseIndex;
    unsigned short replayCountdown;
    float scale;
    float pairDistances[8][8];
    unsigned char pairFlags[8][8];
    signed char lapGaps[8][8];
    float distanceGaps[8][8];
    unsigned char pairHistory[0xbaf8 - 0xba34];
    unsigned int sectorTimes[4][8];
    short sectorBestLap[4];
    signed char sectorCounts[4];
    signed char prevSectorCounts[4];
    signed char sectorCarIds[4][8];
    PitLane pitLane;
    PitManager pitManager;
    RaceLimits limits;
    int elapsedTicks;
    int carCount;
    int raceOrder[8];

    void setPairFlag(int a, int b, int flag);
    int pairFlag(int a, int b) const;
    void setPairDistance(int a, int b, float distance);
    float pairDistance(int a, int b) const;
    int carInPosition(int rank) const;
    int lapGap(int a, int b) const;
    float distanceGap(int a, int b) const;
    int markerCount() const;
    float markerDistance(int index) const;
    int markerState(const CarPhysics *car) const;
    int timeLimitMs() const;
    int expired(unsigned int elapsed) const;
    unsigned int remainderAt(unsigned int delta) const;
    unsigned int timeAt(unsigned int delta) const;
    unsigned int currentTime() const;
    int insideMainRunLine(float distance);
    int inMainRunLine(float distance);
    unsigned int lapTime(const CarPhysics *car) const;
    unsigned int currentLapTime(const CarPhysics *car) const;
    unsigned int timedLap(const CarPhysics *car) const;
    float getDistanceGap(int a, int b) const;
    int getLapGap(int a, int b) const;
    void setCarCount(int count);

    DynamicsConductor();
    virtual void v01() __asm__("menuEmptyHookOne");
    virtual void v02() __asm__("resetRaceOrder__FP17DynamicsConductor");
    virtual void v03() __asm__("sortRaceOrder__FP17DynamicsConductor");
#if GT3_MULTIPLAYER_CONDUCTOR
    virtual float compensateGap(CarStateSub *leader, CarStateSub *car, float scale)
        __asm__("compensateCar__FP17DynamicsConductorP11CarStateSubT1f");
#endif
    virtual int v05() __asm__("menuStubReturnZeroOne__Fv");
    virtual int v06() __asm__("menuStubZeroE__Fv");
    virtual int v07() __asm__("menuStubZeroD__Fv");
    virtual int drivingRecordIndex(CarPhysics *car, int finish)
        __asm__("markerState__C17DynamicsConductorPC10CarPhysics");
    virtual int unlimitedLaps();
    virtual int v10(void *limits) __asm__("conductorTrackDefaultZero__Fv");
    virtual int v11(void *limits) __asm__("conductorDefaultResult__Fv");
    virtual void v12() __asm__("conductorResetAllPitSlots__FP17DynamicsConductor");
    virtual void tickCountdown() __asm__("conductorTimingHookB");
    virtual void v14();
    virtual void recordSector(int car, int lap, int sector, unsigned time, unsigned elapsed)
        __asm__("menuNoopRaceResultsCallback");
    virtual void crossSector(int car, int lap, int sector, unsigned ticks, unsigned time, unsigned elapsed)
        __asm__("raceSectorNotice");
    virtual void startLapTiming(int car, unsigned time, int remaining, float fraction)
        __asm__("conductorTimingHookA");
    virtual void stepCar(int index, void *input, int ticks, unsigned int frame,
                         unsigned int time, void *record, float dt)
        __asm__("finishRaceLap");
    virtual int crossCourseMarker(int car, int lap, unsigned ticks, unsigned time, unsigned elapsed)
        __asm__("conductorGhostDefaultFlag__Fv");
    virtual void updateGhost(GhostEntry *entry, void *input)
        __asm__("menuNoopCallback");
    virtual void setup(int context);
    virtual void start(int playback);
    virtual void v23(int playback) __asm__("initialize__17DynamicsConductori");
    virtual void carOptions(int index, int *a, int *b, int *c, int *d)
        __asm__("conductorResolveCarReplayTrack__FUiUiUiUiUiUi");
    virtual void queryLimits(int index, int *a, int *b, int *c);
    virtual void v26(int index, int *a, int *b, int *c)
        __asm__("queryRunLineLimits__FP17DynamicsConductoriPiT2T2");
    virtual void v27() __asm__("ghostUpdateHook");
    virtual float carProgress(CarPhysics *car) __asm__("raceCarDistance");
    virtual int v29(CarPhysics *car) __asm__("currentLapTime__C17DynamicsConductorPC10CarPhysics");
    virtual int v30() __asm__("conductorFinishPhase__FUi");
    virtual float courseDistance1c();
    virtual int gapReference() __asm__("menuStubNegOne__Fv");
    virtual int sectorCount();
    virtual float sectorDistance(int index);
    virtual int v35() __asm__("conductorBattleNoOpponent__Fv");
    virtual int v36() __asm__("conductorBattleNoPosition__Fv");
    virtual int v37() __asm__("conductorBattleNoContact__Fv");
    virtual int v38() __asm__("conductorBattleNoTarget__Fv");
    virtual int v39() __asm__("conductorBattleReturnOne__Fv");
    virtual void wheelContacts(CarPhysics *car, int flagged, int offTrack)
        __asm__("updateTrackLimits");
    virtual void v41(CarPhysics *car, int type, int edge, float strength)
        __asm__("menuEmptyStubA");
    virtual int requiresService() __asm__("conductorDefaultPenalty__Fv");

    void initialize(int replayMode);
    CarPhysics *carAt(int index);
    CarStateSub *stateAt(int index);
    float courseLength();
    int hasDistance1c();
    void setReplayCountdown(int seconds);
    void tickReplay();
    float getScale();
    void setScale(float value);
    int hasPits();
    int pitBoxIndex(int index);
    float pitPointDistance(int index);
    float pitBoxDistance(int index);
    float pitBoxValue(int index);
    void onPitEntry(int index);
    void onPitExit(int index);
    int getCourseIndex();
    int limit3a();
    int lapLimit();
    int queryLimit3a(int index, int *a, int *b);
    int queryLapLimit(int index, int *a, int *b, int *c);
    void updatePits();
    void onLicenseCarFinish(CarPhysics *, unsigned int);
    void updateCarProgress(int index);
    void recordSectorTime(int car, int lap, int sector, unsigned time);
    void beforePits();
    void afterPits();
    void updateTime(int index, unsigned int time);
    void updateFrame(int index, void *input, unsigned int frame, unsigned int time, unsigned char flag);
    void getCarOptions(int index, int *a, int *b, int *c, int *d);
    int checkCar(CarPhysics *car);
    int queryCourseLineSpan(int a, int b, int c, int d, int e, int maxDist);
};

class DynamicsConductorFreeRun : public DynamicsConductor {
public:
    DynamicsConductorFreeRun();
    virtual int v05() __asm__("freeRunConductorRuleFlag__Fv");
    virtual int unlimitedLaps() __asm__("freeRunConductorModeId__Fv");
    virtual void tickCountdown();
    virtual void v14();
    virtual void crossSector(int car, int lap, int sector, unsigned ticks, unsigned time, unsigned elapsed)
        __asm__("freeRunSectorNotice");
    virtual void startLapTiming(int car, unsigned time, int remaining, float fraction)
        __asm__("startFreeRunLap");
    virtual void stepCar(int carIndex, void *input, int ticks, unsigned int frame,
                         unsigned int time, void *record, float dt);
    virtual void updateGhost(GhostEntry *entry, void *input);
    virtual void setup(int context);
    virtual void start(int playback);
    virtual void carOptions(int index, int *a, int *b, int *c, int *d);
    virtual void queryLimits(int index, int *a, int *b, int *c)
        __asm__("freeRunLimits");
    virtual int v29(CarPhysics *car);
    virtual int v30();
    virtual int v35();
    virtual int v36();
    virtual int v37();
    virtual int v38();
    virtual int v39();
};

void initFreshTireState(float *out, const unsigned char *spec, int enabled, int context)
    __asm__("initFreshTireState__FPfPCUci");

#if GT3_MULTIPLAYER_CONDUCTOR
#define COMPENSATE_GAP(race, leader, car, scale) (race)->compensateGap(leader, car, scale)
#else
float compensateCar(DynamicsConductor *race, CarStateSub *leader, CarStateSub *car, float scale);
#define COMPENSATE_GAP(race, leader, car, scale) compensateCar(race, leader, car, scale)
#endif

#endif
