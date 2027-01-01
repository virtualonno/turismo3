#include <new>
#include "core/system/unit_arena_64.h"
#include "core/race/dynamics_conductor.h"
#include "core/ai/course_line.h"
#include <string.h>

int isInMainRunLineRange(CourseLineAccessor *self, float dist, int margin);
extern unsigned long conductorCountdownFrames(unsigned int conductor);
extern "C" void updatePitSlotsFrom(DynamicsConductor *race, int first);

int DynamicsConductor::carInPosition(int rank) const {
    return raceOrder[rank];
}

int CarStateSub::adjustedLap() const {
    return f_434 - lapAdjustment;
}

void measureRaceGap(DynamicsConductor *race, CarStateSub *a, CarStateSub *b, int *laps, float *distance) {
    int diff = a->adjustedLap() - b->adjustedLap();
    float gap = a->progress - b->progress;
    if (diff > 0 && gap < 0.0f) {
        --diff;
        gap += race->courseLength();
    } else if (diff < 0 && gap > 0.0f) {
        ++diff;
        gap -= race->courseLength();
    }
    *laps = diff;
    *distance = gap;
}

int compareRacePosition(CarStateSub *a, CarStateSub *b) {
    int first = a->adjustedLap();
    int second = b->adjustedLap();
    if (first > second) return 1;
    if (first < second) return -1;
    if (!(b->isFinished | a->isFinished)) {
        if (a->progress > b->progress) return 1;
        if (a->progress < b->progress) return -1;
    } else if (b->isFinished && a->isFinished) {
        int difference = b->lapStartTime - a->lapStartTime;
        if (difference < 0) return -1;
        if (difference > 0) return 1;
    } else {
        int result = 1;
        if (!b->isFinished) result = -1;
        return result;
    }
    return 0;
}

void sortRaceOrder(DynamicsConductor *race) {
    int i;
    for (i = 1; i < race->carCount; ++i) {
        int index = race->raceOrder[i];
        int j = i - 1;
        while (j >= 0) {
            CarStateSub *a = &race->carAt(race->raceOrder[j])->state;
            CarStateSub *b = &race->carAt(index)->state;
            if (compareRacePosition(a, b) >= 0) break;
            race->raceOrder[j + 1] = race->raceOrder[j];
            --j;
        }
        race->raceOrder[j + 1] = index;
    }
    for (i = 0; i < race->carCount; ++i)
        race->carAt(race->raceOrder[i])->state.racePosition = i + 1;
}

void resetRaceOrder(DynamicsConductor *race) {
    int i;
    for (i = 7; i >= 0; --i) race->raceOrder[i] = -1;
    for (i = 0; i < race->carCount; ++i) {
        race->carAt(i)->state.racePosition = i + 1;
        race->raceOrder[i] = i;
    }
}

void clearConductorGaps(unsigned int conductor) {
    DynamicsConductor *c = (DynamicsConductor *)conductor;
    memset(c->lapGaps, 0, sizeof c->lapGaps);
    memset(c->distanceGaps, 0, sizeof c->distanceGaps);
}

extern "C" void resetConductorState(DynamicsConductor *conductor) {
    int count = conductor->carCount;
    for (int i = 0; i < count; ++i) {
        for (int j = 0; j < count; ++j) {
            if (i == j) {
                continue;
            }
            CarStateSub *other = &conductor->carAt(j)->state;
            CarStateSub *base = &conductor->carAt(i)->state;
            int lap;
            float dist;
            measureRaceGap(conductor, other, base, &lap, &dist);
            if (lap > 127) {
                lap = 127;
            } else if (lap < -127) {
                lap = -127;
            }
            conductor->lapGaps[i][j] = (signed char)lap;
            conductor->distanceGaps[i][j] = dist;
        }
    }
}

int DynamicsConductor::lapGap(int a, int b) const {
    return lapGaps[a][b];
}

float DynamicsConductor::distanceGap(int a, int b) const {
    return distanceGaps[a][b];
}

int normalizeCarGap(DynamicsConductor *race, int first, int second, float *distance) {
    int laps = race->lapGap(first, second);
    float gap = race->distanceGap(first, second);
    float length = race->courseLength();
    float half = length * 0.5f;
    if (gap > half) {
        gap -= length;
        ++laps;
    } else if (gap < -half) {
        gap += length;
        --laps;
    }
    *distance = gap;
    return laps;
}

unsigned long conductorHasActiveRace(void) {
    return 1;
}

unsigned long menuStubZeroA(void) { return 0; }

unsigned long menuStubZeroB(void) { return 0; }

unsigned long menuStubZeroC(void) { return 0; }

unsigned long conductorRaceFinishedFlag(unsigned int conductor) {
    return reinterpret_cast<const DynamicsConductor *>(conductor)->isReplay;
}

unsigned long conductorDefaultPenalty(void) {
    return 0;
}

unsigned long conductorHasRaceSession(unsigned int conductor) {
    unsigned long remaining = conductorCountdownFrames(conductor);
    return (long)remaining > 0;
}

int menuStubNegOne(void) { return -1; }

int DynamicsConductor::expired(unsigned int elapsed) const {
    unsigned int limit = limits.minutes * 60000;
    return limit && elapsed >= limit;
}

int DynamicsConductor::timeLimitMs() const {
    return limits.minutes * 60000;
}

unsigned int DynamicsConductor::currentLapTime(const CarPhysics *car) const {
    return lapTime(car);
}

unsigned int DynamicsConductor::timeAt(unsigned int delta) const {
    return (elapsedTicks + delta) / 3;
}

unsigned int DynamicsConductor::remainderAt(unsigned int delta) const {
    unsigned int ticks = elapsedTicks + delta;
    return ticks - (ticks / 3) * 3;
}

unsigned int DynamicsConductor::currentTime() const {
    return static_cast<unsigned int>(elapsedTicks) / 3;
}

RaceLimits *conductorLimitsPtr(unsigned int conductor) {
    return &((DynamicsConductor *)conductor)->limits;
}

unsigned long conductorTimingStatePtr(unsigned int conductor) {
    return reinterpret_cast<int>(reinterpret_cast<DynamicsConductor *>(conductor)->pairHistory);
}

float DynamicsConductor::getDistanceGap(int a, int b) const {
    return distanceGap(a, b);
}

int DynamicsConductor::getLapGap(int a, int b) const {
    return lapGap(a, b);
}

extern "C" void menuNoopCallback(void) {
}

void *conductorFreshTirePtr(unsigned int conductor) {
    return &((DynamicsConductor *)conductor)->freshTire;
}

PitManager *conductorPitManagerPtr(unsigned int conductor) {
    return &((DynamicsConductor *)conductor)->pitManager;
}

RaceCourse *conductorCoursePtr(unsigned int conductor) {
    return ((DynamicsConductor *)conductor)->course;
}

int conductorCarCount(unsigned int conductor) {
    return ((DynamicsConductor *)conductor)->carCount;
}

void DynamicsConductor::setCarCount(int count) {
    carCount = count;
}

extern "C" void menuNoopRaceResultsCallback(void) {
}

void conductorResetAllPitSlots(DynamicsConductor *conductor) {
    updatePitSlotsFrom(conductor, 0);
    return;
}

int DynamicsConductor::insideMainRunLine(float distance) {
    return isInMainRunLineRange((CourseLineAccessor *)&pitLane, distance, 1);
}

int DynamicsConductor::inMainRunLine(float distance) {
    return isInMainRunLineRange((CourseLineAccessor *)&pitLane, distance, 0);
}

PitLane *conductorPitLanePtr(unsigned int conductor) {
    return &((DynamicsConductor *)conductor)->pitLane;
}

unsigned long conductorDefaultResult(void) {
    return 0;
}

float DynamicsConductor::getScale() { return scale; }

void DynamicsConductor::setScale(float value) { scale = value; }

unsigned long menuStubZeroD(void) { return 0; }

unsigned long menuStubZeroE(void) { return 0; }

unsigned long menuStubReturnZeroOne(void) { return 0; }

int derefIntWordOne(const int *w) { return *w; }

struct ConductorEntryHeaderView {
    unsigned char header[172];
    unsigned char entryHeader[0xc8 - 172];
};

#if GT3_MULTIPLAYER_CONDUCTOR
unsigned long conductorEntryHeaderPtr(unsigned int conductor) {
    return reinterpret_cast<int>(reinterpret_cast<ConductorEntryHeaderView *>(conductor)->entryHeader);
}
#endif

void DynamicsConductor::v01() {
}

CarStateSub *DynamicsConductor::stateAt(int index) { return &carAt(index)->state; }
