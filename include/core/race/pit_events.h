#ifndef GT3_CORE_RACE_PIT_EVENTS_H
#define GT3_CORE_RACE_PIT_EVENTS_H

#include "core/race/race_event_queue.h"
#include "core/race/display_event.h"
#include "core/race/dynamics_conductor.h"

struct PitRaceEvents {
    static void post(RaceFreeRun *race, int type, int index, int lifetime = 0) {
        ((RaceEventQueue *)&race->events)->post(type, index, lifetime);
    }
};

#endif
