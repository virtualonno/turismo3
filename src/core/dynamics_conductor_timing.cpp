#include "gt3/compiler.h"
#include "core/race/dynamics_conductor.h"
#include "core/race/pit_events.h"
#include "core/race/race_event_ids.h"
#include "core/race/race_event_queue.h"

int conductorCountdownFrames(unsigned int conductor);
int canDriveCar(CarPhysics *car);
void setPitRequest(CarPhysics *car, int request);
extern int carBestLapTime(unsigned);

extern "C" {
void sendLapDifference(DynamicsConductor *conductor, int carIdx, int lapsDown);
void sendSectorNotice(DynamicsConductor *control, int index, int lap, int sector, unsigned, unsigned time, int invalid);
void sendLapNotice(DynamicsConductor *control, int index, int lap, unsigned, unsigned time, int invalid);
void storeReplayViewFrame(CarPhysics *car, int index, float fraction, int flag, float, float);
}

static inline int leaderFinished(CarPhysics *leader) {
    int finished = 1;
    if (!leader->state.isFinished) finished = 0;
    return finished;
}

struct RaceSessionTimingView {
    unsigned char header[2236];
    unsigned int bestLapTime;
};

ee_u64 conductorFinishPhase(unsigned int conductor) {
    return reinterpret_cast<const DynamicsConductor *>(conductor)->limits.finishOption;
}

unsigned int DynamicsConductor::lapTime(const CarPhysics *car) const {
    unsigned int start = car->state.lapStartTime;
    return static_cast<unsigned int>(elapsedTicks) / 3 - start;
}

unsigned int DynamicsConductor::timedLap(const CarPhysics *car) const {
    if (!car->state.f_434)
        return 0;
    return lapTime(car);
}

void DynamicsConductor::recordSectorTime(int carIdx, int lap, int sector, unsigned int time) {
    if (lap > this->sectorBestLap[sector]) {
        this->sectorBestLap[sector] = lap;
        this->sectorCounts[sector] = 1;
        this->prevSectorCounts[sector] = 0;
        this->sectorTimes[sector][0] = time;
        this->sectorCarIds[sector][0] = carIdx;
    } else if (lap == this->sectorBestLap[sector]) {
        int pos;
        if (this->sectorCounts[sector] == this->prevSectorCounts[sector]) {
            pos = this->sectorCounts[sector];
        } else {
            for (pos = this->sectorCounts[sector]; pos > this->prevSectorCounts[sector]; pos--) {
                if (this->sectorTimes[sector][pos - 1] <= time) {
                    break;
                }
            }
            for (int j = this->sectorCounts[sector]; j > pos; j--) {
                this->sectorTimes[sector][j] = this->sectorTimes[sector][j - 1];
            }
        }
        this->sectorTimes[sector][pos] = time;
        this->sectorCarIds[sector][pos] = carIdx;
        this->sectorCounts[sector]++;
    } else {
        sendLapDifference(this, carIdx, this->sectorBestLap[sector] - lap);
    }
}

extern "C" void raceSectorNotice(DynamicsConductor *race, int car, int lap, int sector,
                                 unsigned, unsigned time, unsigned total) {
    CarPhysics *vehicle = race->carAt(car);
    sendSectorNotice(race, car, lap - 1, sector, time, total, ((unsigned char *)vehicle)[0x14a2]);
}

extern "C" void conductorTimingHookA(void) {
}

extern "C" void finishRaceLap(DynamicsConductor *race, int index, int lap, int,
                              unsigned time, unsigned total, float, void *) {
    CarPhysics *car = race->carAt(index);
    CarStateSub *state = &car->state;
    sendLapNotice(race, index, lap, time, total, car->state.lapInvalidFlags);
    int laps = race->v30();
    int finish = leaderFinished(race->carAt(race->carInPosition(0)));
    if (laps && lap == laps) finish = 1;
    unsigned limit = race->limits.minutes * 60000;
    int expired = 0;
    if (limit && time >= limit) expired = 1;
    if (expired) finish = 1;
    if (finish) {
        PitRaceEvents::post(race->race, 5, index, 2);
        setPitRequest(race->carAt(index), 3);
        if (!index) race->setReplayCountdown(3);
    }
    car->clearFrameFlags();
    state->lapStartTime = time;
}

ee_u64 conductorGhostDefaultFlag(void) {
    return 0;
}

extern "C" void conductorTimingHookB(void) {
}

void DynamicsConductor::v14() {
    if (conductorCountdownFrames(reinterpret_cast<unsigned int>(this)) == 1 && v06() && race->isAutoDrive != 0) {
        for (int i = 0; i < carCount; ++i) {
            CarPhysics *car = carAt(i);
            if (canDriveCar(car)) {
                storeReplayViewFrame(car, 0, 1.0f, 0, 0.0f, car->state.progress);
            }
        }
    }
    if (conductorCountdownFrames(reinterpret_cast<unsigned int>(this)) <= 0) {
        unsigned int t = (unsigned int)elapsedTicks + (3000 / raceFramesPerSecond);
        elapsedTicks = (int)t;
        if (t > 0x405f7dfdU) {
            elapsedTicks = (int)0x405f7dfdU;
        }
    }
}

int recordBestGhost(DynamicsConductor *race, int car, unsigned time) {
    if (car) return 0;
    if (race->race->raceOptionOne) return 0;
    if (race->isReplay) return 0;
    RaceFreeRun *session = race->race;
    if (session->isPlayback) return 0;
    if (time == 0x157529ff) return 0;
    unsigned bestTime = reinterpret_cast<const RaceSessionTimingView *>(session)->bestLapTime;
    if (GT3_STRICT_GHOST_TIEBREAK ? (bestTime <= time) : (bestTime < time)) return 0;
    session->ghostFlags.finished = 1;
    if (session->ghostFlags.position) ((RaceEventQueue *)&session->events)->post(raceRetryDisabledEvent, 0, 0);
    return 1;
}

extern "C" int updateGhostRun(DynamicsConductor *race) {
    RaceFreeRun *session = race->race;
    if (session->raceOptionOne) return 0;
    if (race->isReplay) return 0;
    if (session->isPlayback) return 0;
    RaceGhostFlags *flags = &session->ghostFlags;
    GhostBuffer *buffer = &session->ghostManager->getEntry(256)->recordData.buffer;
    int invalid = 0;
    if (buffer->invalid) invalid = 1;
    int maxFrames = 36000;
    if (buffer->frameCount >= maxFrames) invalid = 1;
    if (invalid) {
        if (flags->finished) flags->finished = 0;
        return 0;
    }
    if (carBestLapTime((unsigned)race->carAt(0)) == 0x157529ff) return 0;
    if (race->carCount != 1 && !race->carAt(1)->state.driverKind) {
        unsigned player = carBestLapTime((unsigned)race->carAt(0));
        unsigned ghost = carBestLapTime((unsigned)race->carAt(1));
        if (player >= ghost) return 0;
    }
    flags->laps = 1;
    return 1;
}
