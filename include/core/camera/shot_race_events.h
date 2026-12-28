#ifndef CORE_CAMERA_SHOT_RACE_EVENTS_H
#define CORE_CAMERA_SHOT_RACE_EVENTS_H

#include "core/camera/shot_state.h"
#include "core/race/race_event_queue.h"

struct ShotRaceEvents {
    ShotRace race;
    char raceTail[16];
    RaceEventQueue queue;
};

static inline void postTestMessage(ShotRace *race, const char *message) {
    RaceEventQueue *queue = &reinterpret_cast<ShotRaceEvents *>(race)->queue;
    queue->post(RaceEventQueue::TestMessage, reinterpret_cast<int>(message), 0);
}

#endif
