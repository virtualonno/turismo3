#ifndef GT3_CORE_RACE_RACE_DISPLAY_EVENT_TYPES_H
#define GT3_CORE_RACE_RACE_DISPLAY_EVENT_TYPES_H

#include "gt3/edition.h"

#ifndef CORE_RACE_DISPLAY_EVENT_H
class RaceDisplayEventBase {
public:
    virtual ~RaceDisplayEventBase() {}
};
#endif

#ifndef CORE_RACE_DISPLAY_DIFF_EVENTS_H
class RaceDisplayTimeDiffEvent {
public:
    virtual ~RaceDisplayTimeDiffEvent() {}
};

class RaceDisplayLapDiffEvent {
public:
    virtual ~RaceDisplayLapDiffEvent() {}
};

#if GT3_GENERAL_TIME_EVENT
class RaceDisplayGeneralTimeEvent {
public:
    virtual ~RaceDisplayGeneralTimeEvent() {}
};
#endif
#endif

#endif
