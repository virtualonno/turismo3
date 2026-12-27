#include "gt3/compiler.h"
#include "gt3/edition.h"
#include "gt3/edition_manifest.h"
#include "core/hud/race_lap_time.h"
#include "core/race/best_time.h"
#include <new>
#include "core/system/unit_arena_64.h"
#include "core/race/dynamics_conductor.h"
#define GT3_EMIT_DISPLAY_EVENT_BASE_RTTI
#include "core/race/display_event.h"
#include "core/race/race_units.h"
#include "core/race/timing_references.h"
#include "core/system/rtti_runtime.h"
#include "core/system/virtual_slot.h"

struct RaceOrganization;
struct TimingEntry {
    char prefix[528];
    RaceLapTime laps;
    char pad[4592 - 528 - sizeof(RaceLapTime)];
    BestTime best;
    char tail[8448 - 4596];
    float speed;
};
struct TimingGrid {
    int count, pad;
    TimingEntry **entries;
};
struct TimingOrganizationView {
    char prefix[24];
    TimingGrid *entry;
};
void raceOrgSetSectorTime(RaceOrganization *, int, int, unsigned);
int raceOrgFinishCarLap(RaceOrganization *, int, unsigned, int);

enum { noTime = 0x157529ff };

void CarPhysics::clearBestTime() {
    bestTime = 359999999;
}

int CarPhysics::improveTime(unsigned int time) {
    if (time >= bestTime)
        return 0;
    bestTime = time;
    return 1;
}

unsigned int carBestLapTime(unsigned int car) {
    return ((CarPhysics *)car)->bestTime;
}

extern "C" {
int suppressTimeRecord(RaceFreeRun *race, DynamicsConductor *control, CarPhysics *car) {
#if GT3_EARLY_AI_NOTICE_GUARD
    if (control->isReplay || ((int *)race)[31]) return 1;
#else
    if (car->state.isAiEntry || control->isReplay || ((int *)race)[31]) return 1;
#endif
    return ((int *)race)[27] != 0;
}

void sendSectorNotice(DynamicsConductor *control, int index, int lap, int sector,
                      unsigned, unsigned time, int invalid) {
#if GT3_GENERAL_TIME_EVENT
    CarPhysics *car = control->carAt(index);
#if GT3_EARLY_AI_NOTICE_GUARD
    if (car->state.isAiEntry) return;
#endif
#endif
    RaceFreeRun *race = control->race;
#if GT3_GENERAL_TIME_EVENT
    int record = !suppressTimeRecord(race, control, car);
#endif
    RaceDisplayCheckPointEvent checkpoint;
    checkpoint.carIndex = index;
    checkpoint.lap = lap;
    checkpoint.checkpoint = sector;
    checkpoint.send(race);
#if GT3_GENERAL_TIME_EVENT
    RaceDisplayGeneralTimeEvent event;
    event.carIndex = index;
    event.setTime(time);
    event.send(race);
    if (!invalid && record)
        raceOrgSetSectorTime((RaceOrganization *)race, index, sector, time);
#else
    if (!invalid)
        raceOrgSetSectorTime((RaceOrganization *)race, index, sector, time);
#endif
}

void sendLapNotice(DynamicsConductor *control, int index, int lap, unsigned, unsigned time, int invalid) {
    CarPhysics *car = control->carAt(index);
    car->improveTime(time);
#if GT3_EARLY_AI_NOTICE_GUARD
    if (car->state.isAiEntry) return;
#endif
    RaceFreeRun *race = control->race;
    int record = !suppressTimeRecord(race, control, car);
    RaceDisplayLapTimeEvent notice;
    notice.carIndex = index;
    notice.lap = lap;
    notice.send(race);
#if GT3_GENERAL_TIME_EVENT
    RaceDisplayGeneralTimeEvent event;
    event.carIndex = index;
    event.setTime(time);
    event.send(race);
#endif
    RaceOrganization *org = (RaceOrganization *)race;
    TimingOrganizationView *orgView = (TimingOrganizationView *)race;
#if GT3_GENERAL_TIME_EVENT
    if (!record) return;
#endif
    if (record) orgView->entry->entries[index]->laps.addLap(time);
    if (!invalid) {
        if (record) orgView->entry->entries[index]->best.update(time);
        raceOrgFinishCarLap(org, index, time, record);
    }
}

void updateSectorDifference(DynamicsConductor *control, int index, int sector, unsigned time) {
#if GT3_GENERAL_TIME_EVENT
    if (control->isReplay) return;
#endif
    if (control->carAt(index)->state.lapInvalidFlags) return;
    RaceFreeRun *race = control->race;
    unsigned best = ((TimingReferences *)race)->sectors[sector];
    if (best != noTime) {
        RaceDisplayTimeDiffEvent event;
        event.carIndex = index;
        event.difference = time - best;
        event.send(race);
    }
}

void updateLapDifference(DynamicsConductor *control, int index, unsigned time) {
#if GT3_GENERAL_TIME_EVENT
    if (control->isReplay) return;
#endif
    if (control->carAt(index)->state.lapInvalidFlags) return;
    RaceFreeRun *race = control->race;
    unsigned best = ((TimingReferences *)race)->lap;
    if (best != noTime) {
        RaceDisplayTimeDiffEvent event;
        event.carIndex = index;
        event.difference = time - best;
        event.send(race);
    }
}

void sendSpeedNotice(DynamicsConductor *control, int index, float speed, int) {
#if GT3_EARLY_AI_NOTICE_GUARD
    if (control->carAt(index)->state.isAiEntry) return;
#endif
    RaceFreeRun *race = control->race;
    if (!suppressTimeRecord(race, control, control->carAt(index)))
        ((TimingOrganizationView *)race)->entry->entries[index]->speed = speed;
    RaceDisplaySpeedEvent event;
    event.carIndex = index;
    event.speed = raceUnits.speed(speed);
    event.send(race);
}

void sectorLeaderHook(void) {
}

void sectorTailCarHook(void) {
}

void sectorUpdateHook(void) {
}

void sectorGapHook(void) {
}

void sendSectorGap(DynamicsConductor *control, int index, int gap) {
    RaceFreeRun *race = control->race;
    RaceDisplayTimeDiffEvent event;
    event.carIndex = index;
    event.difference = gap;
    event.send(race);
}

void sendFinishGap(DynamicsConductor *control, int index, int gap) {
    RaceFreeRun *race = control->race;
    RaceDisplayTimeDiffEvent event;
    event.carIndex = index;
    event.difference = gap;
    event.send(race);
}

void sendLapDifference(RaceFreeRun **state, int car, int gap) {
    RaceFreeRun *race = *state;
    RaceDisplayLapDiffEvent event;
    event.carIndex = car;
    event.difference = gap;
    event.send(race);
}
}

extern "C" {
void slot___tf27RaceDisplayGeneralTimeEvent() __asm__("__tf27RaceDisplayGeneralTimeEvent");
void slot_type__27RaceDisplayGeneralTimeEvent() __asm__("type__27RaceDisplayGeneralTimeEvent");
void slot___tf23RaceDisplayLapDiffEvent() __asm__("__tf23RaceDisplayLapDiffEvent");
void slot_type__23RaceDisplayLapDiffEvent() __asm__("type__23RaceDisplayLapDiffEvent");
void slot___tf24RaceDisplayTimeDiffEvent() __asm__("__tf24RaceDisplayTimeDiffEvent");
void slot_type__24RaceDisplayTimeDiffEvent() __asm__("type__24RaceDisplayTimeDiffEvent");
void slot_pack__20RaceDisplayDiffEvent() __asm__("pack__20RaceDisplayDiffEvent");
void slot_unpack__20RaceDisplayDiffEventUi() __asm__("unpack__20RaceDisplayDiffEventUi");
}

#if GT3_GENERAL_TIME_EVENT
extern const VirtualSlot timingGeneralTimeLocalVtable[4] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(__tf27RaceDisplayGeneralTimeEvent),
    VIRTUAL_SLOT(type__27RaceDisplayGeneralTimeEvent),
    VIRTUAL_SLOT(pack__20RaceDisplayDiffEvent),
    VIRTUAL_SLOT(unpack__20RaceDisplayDiffEventUi),
};
#endif

extern const VirtualSlot timingLapDiffLocalVtable[4] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(__tf23RaceDisplayLapDiffEvent),
    VIRTUAL_SLOT(type__23RaceDisplayLapDiffEvent),
    VIRTUAL_SLOT(pack__20RaceDisplayDiffEvent),
    VIRTUAL_SLOT(unpack__20RaceDisplayDiffEventUi),
};

extern const VirtualSlot timingTimeDiffLocalVtable[4] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(__tf24RaceDisplayTimeDiffEvent),
    VIRTUAL_SLOT(type__24RaceDisplayTimeDiffEvent),
    VIRTUAL_SLOT(pack__20RaceDisplayDiffEvent),
    VIRTUAL_SLOT(unpack__20RaceDisplayDiffEventUi),
};

extern "C" {
#if GT3_RTTI_TIMING_SPLIT_GENERAL
extern int raceDisplayTimeDiffEventType[3] __asm__("__ti27RaceDisplayGeneralTimeEvent");
#else
extern int raceDisplayTimeDiffEventType[3] __asm__("__ti24RaceDisplayTimeDiffEvent");
#endif
extern int raceDisplayDiffType[3] __asm__("__ti20RaceDisplayDiffEvent");
extern int __ti24RaceDisplayTimeDiffEvent[3];
void *callDiffEventTypeInfo() __asm__("__tf20RaceDisplayDiffEvent");

#if GT3_GENERAL_TIME_EVENT && !GT3_RTTI_TIMING_SPLIT_GENERAL
extern int timingGeneralTimeTypeStorage[3] __asm__("__ti27RaceDisplayGeneralTimeEvent");
#endif
extern int timingLapDiffTypeStorage[3] __asm__("__ti23RaceDisplayLapDiffEvent");
}

#if GT3_GENERAL_TIME_EVENT && !GT3_RTTI_TIMING_SPLIT_GENERAL
__asm__(".comm __ti27RaceDisplayGeneralTimeEvent,12,8");
#endif
__asm__(".comm __ti23RaceDisplayLapDiffEvent,12,8");

// Retail JP omits RaceDisplayGeneralTimeEvent; US and EU emit it in differing RTTI orders.
#if !GT3_GENERAL_TIME_EVENT

ee_u64 raceDisplayLapDiffKind(void) {
    return 15;
}

extern "C" void *timingLapDiffEventType() {
    if (!timingLapDiffTypeStorage[0]) {
        callDiffEventTypeInfo();
        __rtti_si(timingLapDiffTypeStorage, "23RaceDisplayLapDiffEvent", raceDisplayDiffType);
    }
    return timingLapDiffTypeStorage;
}

ee_u64 raceDisplayTimeDiffKind(void) {
    return 14;
}

extern "C" void *timingTimeDiffType() {
    if (!raceDisplayTimeDiffEventType[0]) {
        callDiffEventTypeInfo();
        __rtti_si(raceDisplayTimeDiffEventType, GT3_TIMING_EVENT_TYPE_NAME, raceDisplayDiffType);
    }
    return raceDisplayTimeDiffEventType;
}

#elif !GT3_RTTI_TIMING_SPLIT_GENERAL

ee_u64 raceDisplayTimeDiffKind(void) {
    return 14;
}

extern "C" void *timingGeneralTimeEventType() {
    if (!timingGeneralTimeTypeStorage[0]) {
        callDiffEventTypeInfo();
        __rtti_si(timingGeneralTimeTypeStorage, "27RaceDisplayGeneralTimeEvent", raceDisplayDiffType);
    }
    return timingGeneralTimeTypeStorage;
}

ee_u64 raceDisplayGeneralTimeKind(void) {
    return 16;
}

extern "C" void *timingLapDiffEventType() {
    if (!timingLapDiffTypeStorage[0]) {
        callDiffEventTypeInfo();
        __rtti_si(timingLapDiffTypeStorage, "23RaceDisplayLapDiffEvent", raceDisplayDiffType);
    }
    return timingLapDiffTypeStorage;
}

ee_u64 raceDisplayLapDiffKind(void) {
    return 15;
}

extern "C" void *timingTimeDiffType() {
    if (!raceDisplayTimeDiffEventType[0]) {
        callDiffEventTypeInfo();
        __rtti_si(raceDisplayTimeDiffEventType, GT3_TIMING_EVENT_TYPE_NAME, raceDisplayDiffType);
    }
    return raceDisplayTimeDiffEventType;
}

#else

ee_u64 raceDisplayTimeDiffKind(void) {
    return 14;
}

extern "C" void *timingTimeDiffType() {
    if (!raceDisplayTimeDiffEventType[0]) {
        callDiffEventTypeInfo();
        __rtti_si(raceDisplayTimeDiffEventType, GT3_TIMING_EVENT_TYPE_NAME, raceDisplayDiffType);
    }
    return raceDisplayTimeDiffEventType;
}

ee_u64 raceDisplayGeneralTimeKind(void) {
    return 16;
}

extern "C" void *timingLapDiffEventType() {
    if (!timingLapDiffTypeStorage[0]) {
        callDiffEventTypeInfo();
        __rtti_si(timingLapDiffTypeStorage, "23RaceDisplayLapDiffEvent", raceDisplayDiffType);
    }
    return timingLapDiffTypeStorage;
}

ee_u64 raceDisplayLapDiffKind(void) {
    return 15;
}

extern "C" void *timingTimeDiffEventType() {
    if (!__ti24RaceDisplayTimeDiffEvent[0]) {
        callDiffEventTypeInfo();
        __rtti_si(__ti24RaceDisplayTimeDiffEvent, "24RaceDisplayTimeDiffEvent", raceDisplayDiffType);
    }
    return __ti24RaceDisplayTimeDiffEvent;
}

#endif
