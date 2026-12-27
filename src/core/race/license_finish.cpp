#include "core/race/dynamics_conductor.h"
#include "race_organization.h"

void setPitRequest(CarPhysics *car, int request);

int licenseGradeCount(RaceFreeRun *race) __asm__("countLicenseGrades__Fv");
int recordBestGhost(DynamicsConductor *self, int carIdx, unsigned int lapTime);

extern "C" void sendLapNotice(DynamicsConductor *self, int carIdx, int flag, unsigned int timeA, unsigned int timeB, int flag2);
int checkLowSpeedContacts(CarPhysics *car, float *ratio);
void postDrivingRecord(CarPhysics *car, int index, int value, int save);

void recordPitRequest(DynamicsConductor *race, CarPhysics *car, int reason) {
    RaceFreeRun *session = race->race;
    CarStateSub *state = &car->state;
    if (!session->raceOptionOne) {
        setPitRequest(car, 2);
        if (!state->isAiEntry && !session->resultOptionTwo) {
            ((RaceEventQueue *)&session->events)->post(9, state->carIndex, 0);
            if (!race->isReplay) {
                session->ghostFlags.position = -1;
                session->ghostFlags.time = 0x157529ff;
            }
        }
    }
}

void DynamicsConductor::onLicenseCarFinish(CarPhysics *car, unsigned int lapTime) {
    CarStateSub *state = &car->state;
    int awarded = 0;
    int mode = 3;
    RaceFreeRun *session = race;
    switch (limits.mode()) {
    case 1:
        mode = 1;
        break;
    case 3:
    case 4:
        mode = 3;
        break;
    default:
        break;
    }
    setPitRequest(car, mode);

    if (!state->isAiEntry) {
        if (session->raceOptionOne) {
            return;
        }
        if (session->resultOptionTwo) {
            ((RaceEventQueue *)&session->events)->post(5, state->carIndex, 2);
        } else {
            int medal = 0;
            int count = licenseGradeCount(session);
            for (int i = 0; i < count; i++) {
                if ((unsigned)((RaceOrganization *)session)->targetTime(i) >= lapTime) {
                    medal = i + 1;
                    awarded = 1;
                    break;
                }
            }
            if (awarded) {
                if (isReplay) {
                    ((RaceEventQueue *)&session->events)->post(5, state->carIndex, 2);
                }
            } else {
                ((RaceEventQueue *)&session->events)->post(9, state->carIndex, 0);
            }
            if (!isReplay) {
                session->ghostFlags.position = medal;
                session->ghostFlags.time = lapTime;
                recordBestGhost(this, state->carIndex, lapTime);
            }
        }
    }
    sendLapNotice(this, state->carIndex, 1, lapTime, lapTime, car->state.lapInvalidFlags);
}

extern "C" void updateLicenseCar(DynamicsConductor *race, CarPhysics *car) {
    CarStateSub *state = &car->state;
    if (state->isFinished) return;
    if (state->lapInvalidFlags & 2) {
        recordPitRequest(race, car, 3);
        return;
    }
    if (state->lapInvalidFlags & 1) {
        recordPitRequest(race, car, 4);
        return;
    }
    if (race->limits.mode() != 1) return;
    float ratio;
    if (checkLowSpeedContacts(car, &ratio)) {
        unsigned ticks = race->elapsedTicks + (int)(ratio * raceTicksPerFrame);
        unsigned time = ticks / 3 - state->lapStartTime;
        if (race->race->isPlayback) {
            int index = race->drivingRecordIndex(car, 1);
            postDrivingRecord(car, index, time, race->race->isAutoDrive);
        }
        race->onLicenseCarFinish(car, time);
    }
}
