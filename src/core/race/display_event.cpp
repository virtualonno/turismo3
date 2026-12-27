#pragma implementation "display_event.h"
#include <new>
#include "core/system/unit_arena_64.h"
#define GT3_EMIT_DISPLAY_DIFF_EVENTS_RTTI
#include "core/race/display_event.h"
#include "core/race/display_race_events.h"

union DisplayMessage {
    unsigned int raw;
    struct {
        unsigned int car : 4;
        unsigned int code : 4;
        unsigned int lap : 10;
    } timing;
    struct {
        unsigned int car : 4;
        unsigned int speed : 14;
    } motion;
    struct {
        unsigned int car : 4;
        signed int value : 28;
    } diff;
};

static inline int clamp(int value, int low, int high) {
    int result;
    if (value >= low) {
        result = value;
        if (result > high) {
            result = high;
        }
    } else {
        result = low;
    }
    return result;
}

static inline RaceEventQueue *eventQueue(RaceFreeRun *race) {
    return &reinterpret_cast<DisplayRaceEvents *>(race)->queue;
}

RaceDisplayEventBase::RaceDisplayEventBase() : carIndex(-1) {}

void RaceDisplayEventBase::send(RaceFreeRun *race) {
    int event = type();
    unsigned int message = pack();
    eventQueue(race)->post(event, message, 2);
}

int RaceDisplayEventBase::receive(RaceFreeRun *race) {
    int message;
    int event = type();
    if (eventQueue(race)->find(event, &message, 1)) {
        unpack(message);
        return 1;
    }
    return 0;
}

int RaceDisplayEventBase::receive(RaceFreeRun *race, int index) {
    int message;
    int event = type();
    if (eventQueue(race)->peek(event, &message, index)) {
        int filter = carIndex;
        unpack(message);
        if (filter < 0 || carIndex == filter) {
            return 1;
        }
        carIndex = filter;
    }
    return 0;
}

RaceDisplayLapTimeEvent::RaceDisplayLapTimeEvent() : lap(0) {}

unsigned int RaceDisplayLapTimeEvent::pack() {
    DisplayMessage message;
    message.timing.car = clamp(carIndex, 0, 15);
    message.timing.lap = clamp(lap, 0, 999);
    return message.raw;
}

void RaceDisplayLapTimeEvent::unpack(unsigned int data) {
    DisplayMessage message;
    message.raw = data;
    carIndex = message.timing.car;
    lap = message.timing.lap;
}

RaceDisplayCheckPointEvent::RaceDisplayCheckPointEvent() : checkpoint(0) {}

unsigned int RaceDisplayCheckPointEvent::pack() {
    DisplayMessage message;
    message.timing.car = clamp(carIndex, 0, 15);
    message.timing.code = clamp(checkpoint, 0, 15);
    message.timing.lap = clamp(lap, 0, 999);
    return message.raw;
}

void RaceDisplayCheckPointEvent::unpack(unsigned int data) {
    DisplayMessage message;
    message.raw = data;
    carIndex = message.timing.car;
    checkpoint = message.timing.code;
    lap = message.timing.lap;
}

RaceDisplayDiffEvent::RaceDisplayDiffEvent() : difference(0) {}

unsigned int RaceDisplayDiffEvent::pack() {
    DisplayMessage message;
    message.diff.car = clamp(carIndex, 0, 15);
    message.diff.value = clamp(difference, -0x7ffffff, 0x7ffffff);
    return message.raw;
}

void RaceDisplayDiffEvent::unpack(unsigned int data) {
    DisplayMessage message;
    message.raw = data;
    carIndex = message.diff.car;
    difference = message.diff.value;
}

#if GT3_GENERAL_TIME_EVENT
void RaceDisplayDiffEvent::setTime(unsigned int time) {
    if (time > 0xffffffe) {
        time = 0xfffffff;
    }
    difference = time;
}

unsigned int RaceDisplayDiffEvent::getTime() {
    unsigned int time = difference;
    return time >= 0xfffffff ? 359999999 : time;
}

#endif

RaceDisplaySpeedEvent::RaceDisplaySpeedEvent() : speed(0.0f) {}

unsigned int RaceDisplaySpeedEvent::pack() {
    DisplayMessage message;
    message.motion.car = clamp(carIndex, 0, 15);
    message.motion.speed = clamp((int)(speed * 10.0f), 0, 9999);
    return message.raw;
}

void RaceDisplaySpeedEvent::unpack(unsigned int data) {
    DisplayMessage message;
    message.raw = data;
    carIndex = message.motion.car;
    speed = (float)message.motion.speed * 0.1f;
}

RaceDisplayInformationEvent::RaceDisplayInformationEvent() : code(0) {}

unsigned int RaceDisplayInformationEvent::pack() {
    DisplayMessage message;
    message.timing.car = clamp(carIndex, 0, 15);
    message.timing.code = code;
    return message.raw;
}

void RaceDisplayInformationEvent::unpack(unsigned int data) {
    DisplayMessage message;
    message.raw = data;
    carIndex = message.timing.car;
    code = message.timing.code;
}
