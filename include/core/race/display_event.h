#ifndef CORE_RACE_DISPLAY_EVENT_H
#define CORE_RACE_DISPLAY_EVENT_H

#if defined(__GNUG__) && !defined(GT3_EMIT_FREE_PRACTICE_DISPLAY_EVENT_RTTI) && !defined(GT3_EMIT_DISPLAY_EVENT_BASE_RTTI)
#pragma interface
#endif

#include "core/race/race_event_ids.h"
#include "gt3/edition.h"

struct RaceFreeRun;

class RaceDisplayEventBase {
public:
    int carIndex;
    RaceDisplayEventBase();
    void send(RaceFreeRun *race);
    int receive(RaceFreeRun *race);
    int receive(RaceFreeRun *race, int index);
    virtual int type() = 0;
    virtual unsigned int pack() = 0;
    virtual void unpack(unsigned int data) = 0;
};

#if defined(__GNUG__) && (defined(GT3_EMIT_FREE_PRACTICE_DISPLAY_EVENT_RTTI) || defined(GT3_EMIT_DISPLAY_EVENT_BASE_RTTI))
#pragma interface
#endif

class RaceDisplayLapTimeEvent : public RaceDisplayEventBase {
public:
    int lap;
    RaceDisplayLapTimeEvent();
    void setLap(int value) { lap = value; }
    int getLap() const { return lap; }
    virtual int type() { return raceLapTimeEvent; }
    virtual unsigned int pack();
    virtual void unpack(unsigned int data);
};

class RaceDisplayCheckPointEvent : public RaceDisplayLapTimeEvent {
public:
    int checkpoint;
    RaceDisplayCheckPointEvent();
    void setCheckpoint(int value) { checkpoint = value; }
    int getCheckpoint() const { return checkpoint; }
    virtual int type() { return raceCheckPointEvent; }
    virtual unsigned int pack();
    virtual void unpack(unsigned int data);
};

class RaceDisplayDiffEvent : public RaceDisplayEventBase {
public:
    int difference;
    RaceDisplayDiffEvent();
    virtual unsigned int pack();
    virtual void unpack(unsigned int data);
#if GT3_GENERAL_TIME_EVENT
    void setTime(unsigned int time);
    unsigned int getTime();
#endif
};

#include "core/race/display_diff_events.h"

class RaceDisplaySpeedEvent : public RaceDisplayEventBase {
public:
    float speed;
    RaceDisplaySpeedEvent();
    void setSpeed(float value) { speed = value; }
    float getSpeed() const { return speed; }
    virtual int type() { return raceSpeedEvent; }
    virtual unsigned int pack();
    virtual void unpack(unsigned int data);
};

// What an information event reports about its car.
enum RaceInformationCode {
    PitEntryInformation = 1,
    PolePositionInformation,
    QualifyStartInformation,
    QualifyReadyInformation,
    FinalLapInformation,
    PitExitInformation
};

class RaceDisplayInformationEvent : public RaceDisplayEventBase {
public:
    int code;
    RaceDisplayInformationEvent();
    void setCode(int value) { code = value; }
    int getCode() const { return code; }
    virtual int type() { return raceInformationEvent; }
    virtual unsigned int pack();
    virtual void unpack(unsigned int data);
};

#endif
