#ifndef GT3_CORE_RACE_RACE_EVENT_IDS_H
#define GT3_CORE_RACE_RACE_EVENT_IDS_H

#include "gt3/edition.h"

// Race queue events from 11 up. The first ones are named after the class that carries them,
// in core/race/display_event.h. The Japanese release has no general time event, so each
// later event is numbered one lower there.
enum RaceEventId {
    raceLapTimeEvent = 11,
    raceCheckPointEvent,
#if GT3_GENERAL_TIME_EVENT
    raceGeneralTimeEvent = 14,
    raceTimeDiffEvent,
#else
    raceTimeDiffEvent = 14,
#endif
    raceLapDiffEvent,
    raceSpeedEvent,
    raceInformationEvent,
    raceRetryDisabledEvent,
    raceMusicEvent,
    raceDisplayEvent,
    racePlayerPauseEvent
};

#endif
