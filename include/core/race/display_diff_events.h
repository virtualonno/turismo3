#ifndef CORE_RACE_DISPLAY_DIFF_EVENTS_H
#define CORE_RACE_DISPLAY_DIFF_EVENTS_H

#if defined(__GNUG__) && !defined(GT3_EMIT_DISPLAY_DIFF_EVENTS_RTTI) && !defined(GT3_EMIT_FREE_PRACTICE_DISPLAY_EVENT_RTTI)
#pragma interface
#endif

#ifdef GT3_EMIT_FREE_PRACTICE_DISPLAY_EVENT_RTTI
// A gap in whole laps.
class RaceDisplayLapDiffEvent : public RaceDisplayDiffEvent {
public:
    virtual int type() { return raceLapDiffEvent; }
};

#if GT3_GENERAL_TIME_EVENT
// The time of the lap or checkpoint that the event before it announced.
class RaceDisplayGeneralTimeEvent : public RaceDisplayDiffEvent {
public:
    virtual int type() { return raceGeneralTimeEvent; }
};
#endif

#ifdef __GNUG__
#pragma interface
#endif

// A gap in time, to the best time or to another car.
class RaceDisplayTimeDiffEvent : public RaceDisplayDiffEvent {
public:
    virtual int type() { return raceTimeDiffEvent; }
};
#else
// A gap in time, to the best time or to another car.
class RaceDisplayTimeDiffEvent : public RaceDisplayDiffEvent {
public:
    virtual int type() { return raceTimeDiffEvent; }
};

// A gap in whole laps.
class RaceDisplayLapDiffEvent : public RaceDisplayDiffEvent {
public:
    virtual int type() { return raceLapDiffEvent; }
};

#if GT3_GENERAL_TIME_EVENT
// The time of the lap or checkpoint that the event before it announced.
class RaceDisplayGeneralTimeEvent : public RaceDisplayDiffEvent {
public:
    virtual int type() { return raceGeneralTimeEvent; }
};
#endif
#endif

#endif
