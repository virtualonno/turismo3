#include "gt3/compiler.h"
#include "ee_hw.h"
#include "core/race/dynamics_conductor.h"
#include "core/race/grid_entry.h"
#include "core/race/race_entry.h"
#include <string.h>
#include "core/race/dynamics_updates.h"
#include "core/race/race_option_limits.h"
#include <new>
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"

void postRaceEvent(RaceEvents *, int type, int value, int lifetime) __asm__("post__14RaceEventQueueiii");
struct CourseLineAccessor;
void initializeCourseLines(CourseLineAccessor *accessor, RaceCourse *course);
void bindTimingHistoryConductor(unsigned int param_0, unsigned int param_1);
float courseStartSlotOppositeHeading(unsigned int course, unsigned int slot);
int transmissionPartType(const void *parts);
void savePreviousPose(CarPhysics *car);
void saveCarPose(CarPhysics *car);

int setupCar(CarPhysics *car, CarEngineSpec *spec, int hint, float x, float y, float z, float heading,
             int driver, int modeFlag, int entry, int index, int start, int distance, int speedKmh,
             EngineCondition *condition);

enum { stockTransmission = 19 };

/* The course keeps a grid slot in one quadword; these take its words apart in registers. */
static inline float wordToFloat(CourseVector bits) {
    float value;
    EE_MTC1_REG(value, bits);
    return value;
}

static inline CourseVector upperPair(CourseVector slot) {
    CourseVector upper;
    EE_PCPYUD(upper, slot, slot);
    return upper;
}

static inline CourseVector secondWord(CourseVector slot) {
    EE_DSRA32_INPLACE(slot);
    return slot;
}

struct GridPoint {
    float x, y, z;
} __attribute__((aligned(16)));

extern "C" void preparePitSlots(DynamicsConductor *race);
extern "C" void commitPitSlots(DynamicsConductor *race);
struct SurfaceHolder;
struct BattleGapSettings;
struct RacePairHistory;

#include "race_organization.h"

void initSurfaceCoeffs(SurfaceHolder *holder);
void loadBattleGaps(BattleGapSettings *settings, int enabled);
void resetSectorHistory(DynamicsConductor *race);
void resetPairHistory(RacePairHistory *history);
ee_u64 conductorIsLinkedCourse(unsigned int self);
void clearConductorSectorMetrics(unsigned int conductor);
void clearConductorGapMetrics(unsigned int conductor);
void clearConductorGaps(unsigned int conductor);
int selectCourseLine(CourseLineAccessor *self, int lineId);
int evalRunLinePos(CourseLineAccessor *self, int lineIdx, int hintIdx, float dist, float *outX, float *outZ, float *outY);
int sampleCourseLinePos(CourseLineAccessor *accessor, int lineIdx, int hintIdx, float dist, float *outX, float *outZ, float *outY);
void updateCarFrame(CarPhysics *car);
void dispatchDrivingInput(CarPhysics *car);
void updateLateralForces(CarPhysics *car);
void stepDrivetrain(CarPhysics *car);
void updateTireWear(CarPhysics *car);
void clearCarContactVibration(unsigned int car);
void stepCarMotion(CarPhysics *car);
void accumulateTireWear(CarPhysics *car);
void checkCarPitNeed(CarPhysics *car);
void updateWheelOscillation(CarPhysics *car);
void updateCarInput(CarPhysics *car);
void updateCarPairs(DynamicsConductor *race);
void updatePairHistory(RacePairHistory *history);
extern "C" void updateCarForces(CarPhysics *car);

enum {
    gapChained,
    gapToReference,
    gapAdjacent
};

enum { stepsPerFrame = 1 };

struct RaceDatabaseView;
int raceCategoryType(RaceDatabaseView *db, unsigned long key);
float findRunLineEntry(CourseLineAccessor *line, float distance, float limit);

extern "C" {
void initializePhysicsCar(CarPhysics *car, DynamicsConductor *race, unsigned id);
int findCourseLineSpan(CourseLineAccessor *accessor, int mode, int *outHint, float *outX, float *outY, float *outHeight, float *outAngle, float distance, int fromEnd);
void initRaceSurfaceBase(int);
void initRacePhysicsGlobals();
void initRaceLimitsTable();
void initRaceContext(int);
void resetConductorState(DynamicsConductor *conductor);
void initPitManager(PitManager *manager, DynamicsConductor *self, RaceCourse *course);
void *selectCourseData(DynamicsConductor *race, int type, unsigned index);
void loadRaceLimits(RaceLimits *, void *);
void advancePitContact(PitManager *mgr, int index);
}

DynamicsConductor::DynamicsConductor() {
    memset(&limits, 0, sizeof(limits));
    scale = 1.0f;
}

void DynamicsConductor::setReplayCountdown(int seconds) {
    if (isReplay == 2) {
        replayCountdown = seconds * raceFramesPerSecond + 1;
    }
}

void DynamicsConductor::tickReplay() {
    if (replayCountdown && !--replayCountdown) {
        postRaceEvent(&race->events, 1, 0, 0);
    }
}

CarPhysics *DynamicsConductor::carAt(int index) { return &cars[index]; }

int DynamicsConductor::unlimitedLaps() { RaceLimits *p = &limits; return p->laps == 0; }

ee_u64 conductorCountdownFrames(unsigned int param_0) {
    return (int)*(unsigned int *)(*(unsigned char **)(unsigned char *)(unsigned int)param_0 + 92);
}

float DynamicsConductor::courseLength() { return course->length(); }

int DynamicsConductor::sectorCount() {
    int count = course->data->info->countMarkers(0) + 1;
    return count > 4 ? 4 : count;
}

float DynamicsConductor::sectorDistance(int index) {
    if (index > sectorCount() - 2) {
        return -1.0f;
    }
    return course->data->info->markerDistance(index, 0);
}

float DynamicsConductor::courseDistance1c() { return course->data->info->distance1c; }

int DynamicsConductor::hasDistance1c() { return courseDistance1c() != 0.0f; }

int courseLinePosition(DynamicsConductor *race, int requested, int hint, float distance, float *out) {
    CourseLineAccessor *line = (CourseLineAccessor *)&race->pitLane;
    int index = selectCourseLine(line, requested);
    if (index == -1) return -1;
    int result;
    if (index != 4) {
        result = evalRunLinePos(line, index, hint, distance, out, out + 2, out + 1);
    } else {
        result = sampleCourseLinePos(line, 4, hint, distance, out, out + 2, out + 1);
    }
    out[2] = -out[2];
    return result;
}

int DynamicsConductor::queryCourseLineSpan(int a, int b, int c, int d, int e, int maxDist) {
    float limit = courseLength() - 20.0f;
    float clamped = (float)maxDist;
    if (clamped < -limit) {
        clamped = -limit;
    }
    if (clamped > limit) {
        clamped = limit;
    }
    if (findCourseLineSpan((CourseLineAccessor *)&pitLane, 6, (int *)a, (float *)b, (float *)c, (float *)d, (float *)e, clamped, 0)) {
        if (maxDist >= 0) {
            return 1;
        }
        return -1;
    }
    return 0;
}

int DynamicsConductor::hasPits() { PitLane *p = &pitLane; return p->enabled; }

int DynamicsConductor::pitBoxIndex(int index) { return pitLane.boxIndex(index); }

float DynamicsConductor::pitPointDistance(int index) { return pitLane.pointDistance(index); }

float DynamicsConductor::pitBoxDistance(int index) { return pitLane.boxDistance(index); }

float DynamicsConductor::pitBoxValue(int index) { return pitLane.boxValue(index); }

extern "C" {

void updateRaceCategory(DynamicsConductor *race) {
    RaceStartInfo *info = (RaceStartInfo *)race->race;
    race->courseIndex = raceCategoryType(info->database, info->category);
}

}

int DynamicsConductor::getCourseIndex() {
    if (courseIndex == 255) {
        return 0;
    }
    return courseIndex;
}

ee_u64 conductorIsLinkedCourse(unsigned int param_0) {
    ee_u64 val_1;

    val_1 = ((DynamicsConductor *)param_0)->getCourseIndex();
    return val_1 == 2;
}

ee_u64 conductorIsCourseIndexOne(unsigned int param_0) {
    ee_u64 val_1;

    val_1 = ((DynamicsConductor *)param_0)->getCourseIndex();
    return val_1 == 1;
}

void DynamicsConductor::setup(int context) {
    initRaceSurfaceBase(0);
    initSurfaceCoeffs((SurfaceHolder *)course);
    initRacePhysicsGlobals();
    initRaceLimitsTable();
    int b = v11(&limits);
    int a = v10(&limits);
    loadBattleGaps((BattleGapSettings *)this, b);
    int c = 0;
    if (!conductorIsLinkedCourse((unsigned int)this)) {
        c = a;
    }
    initFreshTireState(&freshTire.wear, (const unsigned char *)&limits, c, context);
    initRaceContext(context);
    resetSectorHistory(this);
    scale = 1.0f;
}

void DynamicsConductor::start(int playback) {
    v02();
    v03();
    clearConductorSectorMetrics((unsigned int)this);
    clearConductorGapMetrics((unsigned int)this);
    clearConductorGaps((unsigned int)this);
    resetConductorState(this);
    resetPairHistory((RacePairHistory *)((char *)this + 0xba34));
    preparePitSlots(this);
    initPitManager(&pitManager, this, course);
    ((RaceFinishState *)&race->ghostFlags)->reset();
}

extern "C" void applyCarOptions(DynamicsConductor *race, int index, int *a, int *b, int *mode, int *second) {
    GridCarOptions *car = gridOptions(race, index);
    if (car->settings->state) {
        *mode = 0;
        if (race->isReplay == 3) *mode = 1;
        else if (race->isReplay == 2) *mode = 2;
    } else *mode = 2;
    if (!*mode) {
        int first = car->primary, next = car->secondary;
        *a = first;
        *b = next;
    } else {
        *a = 0;
        *b = 0;
    }
    *second = 0;
}

extern "C" void applyTestOptions(DynamicsConductor *race, int index, int *a, int *b, int *mode, int *second) {
    GridCarOptions *car = gridOptions(race, index);
    int first = car->primary, next = car->secondary;
    *a = first;
    *b = next;
    if (car->settings->state) {
        *mode = 0;
        if (race->isReplay == 3) *mode = 1;
        else if (race->isReplay == 2) *mode = 1;
    } else *mode = 1;
    *second = 0;
    if (index == 1) *second = index;
}

unsigned int conductorResolveCarReplayTrack(unsigned int param_0, unsigned int param_1, unsigned int param_2, unsigned int param_3, unsigned int param_4, unsigned int param_5) {
    int val_1;
    unsigned int val_2;

    val_1 = *(unsigned int *)(unsigned char *)((param_1 << 2) + *(unsigned int *)(*(unsigned char **)(*(unsigned char **)(unsigned char *)(unsigned int)param_0 + 24) + 8));
    val_2 = *(unsigned int *)(unsigned char *)((unsigned int)val_1 + 0x20e8);
    *(unsigned int *)(unsigned char *)(unsigned int)param_2 = val_2;
    *(unsigned int *)(unsigned char *)(unsigned int)param_3 = 0;
    *(unsigned int *)(unsigned char *)(unsigned int)param_4 = 2;
    *(unsigned int *)(unsigned char *)(unsigned int)param_5 = 1;
    return (ee_u64)val_1;
}

int DynamicsConductor::limit3a() { RaceLimits *p = &limits; return p->startOffset; }

int DynamicsConductor::lapLimit() { RaceLimits *p = &limits; return p->laps; }

int DynamicsConductor::queryLimit3a(int index, int *a, int *b) {
    int value = limit3a();
    if (value) {
        *a = 1;
        *b = value;
        return 1;
    }
    return 0;
}

int DynamicsConductor::queryLapLimit(int index, int *a, int *b, int *c) {
    int value = lapLimit();
    if (value > 0) {
        *c = value;
        return 1;
    }
    return 0;
}

void DynamicsConductor::queryLimits(int index, int *a, int *b, int *c) {
    queryLapLimit(index, a, b, c);
}

extern "C" {

int queryCombinedLimits(DynamicsConductor *race, int, int *kind, int *limit, int *laps) {
    if (race->limit3a() < 0 && race->lapLimit() > 0) {
        *kind = 2;
        *limit = race->limit3a();
        *laps = race->lapLimit();
        return 1;
    }
    return 0;
}

int queryCourseLimits(DynamicsConductor *race, int, int *kind, int *limit, int *laps) {
    unsigned char *data = (unsigned char *)selectCourseData(race, race->getCourseIndex(), 0);
    int lower = data[25] * -10;
    int upper = data[26] * 5;
    if (lower < 0 && upper > 0) {
        *kind = 3;
        *limit = lower;
        *laps = upper;
        return 1;
    }
    return 0;
}

}

void queryRunLineLimits(DynamicsConductor *race, int index, int *kind, int *limit, int *laps) {
    if (queryCombinedLimits(race, index, kind, limit, laps)) return;
    if (queryCourseLimits(race, index, kind, limit, laps)) return;

    *kind = 4;
    float distance = 400.0f;
    float radius = 350.0f;
    int course = race->getCourseIndex();
    switch (course) {
    case 0:
    case 1:
        break;
    case 2:
        distance = 300.0f;
        radius = 200.0f;
        break;
    }
    CourseLineAccessor *line = (CourseLineAccessor *)&race->pitLane;
    *limit = (int)findRunLineEntry(line, -distance, radius) - 5;
}

extern "C" {

void attachRaceLimits(DynamicsConductor *race, RaceFreeRun *state) {
    race->race = state;
    loadRaceLimits(&race->limits, state->event);
    if (state->resultOptionOne || state->raceOptionOne) {
        race->limits.finishOption = 0;
        race->limits.minutes = 0;
    }
}

}

ee_u64 conductorTrackDefaultZero(void) {
    return 0;
}

void DynamicsConductor::initialize(int replayMode) {
    RaceFreeRun *session = race;
    course = session->course;
    isReplay = replayMode;
    updateRaceCategory(this);
    replayCountdown = 0;
    bindTimingHistoryConductor((unsigned int)this + 0xba34, (unsigned int)this);
    initializeCourseLines((CourseLineAccessor *)&pitLane, course);
    setup(1);

    for (int i = 0; i < carCount; ++i) {
        GridEntry *entry = (GridEntry *)session->grid->at(i);
        initializePhysicsCar(carAt(i), this, (unsigned int)session);
        CarEquipments *equipment = (CarEquipments *)entry->equipment;

        GridPoint position, angles;
        CarEngineSpec spec;
        int option, modeFlag, driver, entryMode;
        carOptions(i, &option, &modeFlag, &driver, &entryMode);
        spec.load(equipment, option, getCourseIndex(), 0, "DynamicsConductor::initialize()");

        CourseVector slot = session->course->gridPosition(entry->gridPosition);
        position.x = wordToFloat(slot);
        position.y = -wordToFloat(upperPair(slot));
        position.z = wordToFloat(secondWord(slot));
        angles.z = courseStartSlotOppositeHeading((unsigned int)session->course, 0);
        EngineCondition *condition = &entry->condition;

        int startMode = 0, distance = 0, speed = 0;
        queryLimits(i, &startMode, &distance, &speed);
        setupCar(carAt(i), &spec, -1, position.x, position.y, position.z, angles.z, driver, modeFlag,
                 entryMode, i, startMode, distance, speed, condition);

        GearboxState *gearbox = &carAt(i)->gearbox;
        gearbox->fitted = transmissionPartType(equipment) != stockTransmission;
        gearbox->initialized = 1;
        carAt(i)->state.distance = 0.0f;
        savePreviousPose(carAt(i));
        saveCarPose(carAt(i));
    }
    start(1);
}

void DynamicsConductor::updatePits() {
    preparePitSlots(this);
    pitManager.update();
    commitPitSlots(this);
}

extern "C" {

void updatePitSlotsFrom(DynamicsConductor *race, int first) {
    preparePitSlots(race);
    for (int i = first; i < race->carCount; ++i)
        advancePitContact(&race->pitManager, i);
    commitPitSlots(race);
}

}

void updateReplayCars(DynamicsConductor *race, int skipFirst) {
    for (int step = 0; step < stepsPerFrame; ++step) {
        int i, first;
        if (race->isReplay) {
            int due = 0;
            for (i = 0; i < race->carCount; ++i) {
                float offset = race->carAt(i)->timeOffset;
                offset -= race->scale;
                if (offset < 0.0f) {
                    offset += 1.0f;
                    due = 1;
                }
                race->carAt(i)->timeOffset = offset;
            }
            if (!due) goto advanceClock;
        }
        {
            int count = race->carCount;
            first = 0;
            if (skipFirst) first = 1;
            for (i = first; i < count; ++i) savePreviousPose(race->carAt(i));
            for (i = first; i < count; ++i) updateCarFrame(race->carAt(i));
            for (i = first; i < count; ++i) dispatchDrivingInput(race->carAt(i));
            for (i = first; i < count; ++i) race->carAt(i)->steerWheels();
            for (i = first; i < count; ++i) updateLateralForces(race->carAt(i));
            for (i = first; i < count; ++i) updateCarForces(race->carAt(i));
            for (i = first; i < count; ++i) stepDrivetrain(race->carAt(i));
            for (i = first; i < count; ++i) updateTireWear(race->carAt(i));
            for (i = first; i < count; ++i) clearCarContactVibration((unsigned int)race->carAt(i));
            if (!skipFirst) race->v12();
            else updatePitSlotsFrom(race, 1);
            if (!skipFirst) updateCarPairs(race);
            for (i = first; i < count; ++i) stepCarMotion(race->carAt(i));
            for (i = first; i < count; ++i) accumulateTireWear(race->carAt(i));
            for (i = first; i < count; ++i) checkCarPitNeed(race->carAt(i));
            for (i = first; i < count; ++i) updateWheelOscillation(race->carAt(i));
            if (!skipFirst) race->tickCountdown();
            for (i = first; i < count; ++i) race->updateCarProgress(race->carInPosition(i));
            if (!skipFirst) {
                race->v01();
                race->v14();
                resetConductorState(race);
                race->v03();
            }

            int last = -1, reference = -1;
            for (i = 0; i < race->carCount; ++i) {
                int car = race->raceOrder[i];
                if (race->carAt(car)->state.driverKind != 2) {
                    if (reference == -1) reference = car;
                    last = car;
                }
            }
            if (last == -1) reference = last = 0;

            switch (race->gapReference()) {
            case gapToReference:
                for (i = 0; i < race->carCount; ++i) {
                    if (i != reference)
                        COMPENSATE_GAP(race, &race->carAt(reference)->state, &race->carAt(i)->state, 1.0f);
                }
                break;
            case gapAdjacent: {
                int position = (signed char)race->carAt(reference)->state.racePosition;
                for (i = 0; i < position - 1; ++i)
                    COMPENSATE_GAP(race, &race->carAt(race->raceOrder[i + 1])->state,
                                   &race->carAt(race->raceOrder[i])->state, 1.0f);
                for (i = position; i < race->carCount; ++i)
                    COMPENSATE_GAP(race, &race->carAt(race->raceOrder[i - 1])->state,
                                   &race->carAt(race->raceOrder[i])->state, 1.0f);
                break;
            }
            case gapChained: {
                int position = (signed char)race->carAt(reference)->state.racePosition - 1;
                float scale = 1.0f;
                for (i = position; i > 0; --i)
                    scale = COMPENSATE_GAP(race, &race->carAt(race->raceOrder[i])->state,
                                           &race->carAt(race->raceOrder[i - 1])->state, scale);
                scale = 1.0f;
                for (i = position; i < race->carCount - 1; ++i)
                    scale = COMPENSATE_GAP(race, &race->carAt(race->raceOrder[i])->state,
                                           &race->carAt(race->raceOrder[i + 1])->state, scale);
                break;
            }
            }
            for (i = first; i < count; ++i) updateCarInput(race->carAt(i));
        }
    advanceClock:
        race->tickReplay();
        updatePairHistory((RacePairHistory *)race->pairHistory);
    }
}

extern "C" void ghostUpdateHook(void) {
}

PitSlot::PitSlot() {}
