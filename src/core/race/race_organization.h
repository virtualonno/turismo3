#ifndef GT3_RACE_ORGANIZATION_H
#define GT3_RACE_ORGANIZATION_H

#if defined(__GNUG__) && defined(GT3_RACE_ORGANIZATION_OWNER)
#pragma interface "race_organization_aux.h"
#endif

#include "core/race/race_entry.h"
#include "core/race/race_event_queue.h"
#include "core/race/race_course.h"
#include "core/race/race_target_time.h"
#include "core/race/sector_times.h"
#include "core/system/virtual_slot.h"
#include "gt3/edition_bindings.h"

struct RaceConditions {
    unsigned char reserved[0x1c4];
    RaceTargetTime targets[3];
    unsigned char reservedAfterTargets[0x22];
    unsigned char countdown;
    unsigned char startMode;
};

class RaceEventBase {
    unsigned char reserved[12];

public:
    virtual ~RaceEventBase();
};

struct RaceEventData {
    unsigned char reserved[12];
    const void *vtable;
    unsigned char header[8];
    RaceConditions *conditions;
};

struct RaceFinishState {
    int position;
    unsigned int time;
    int laps;
    int finished;

    void reset();
};

struct RaceTimingValue {
    unsigned value;
    RaceTimingValue() { clearRaceTimingValue(&value); }
};

#ifndef GT3_RACE_ORGANIZATION_OWNER
extern const VirtualSlot organizationTable[];

struct OrganizationHeaderBase {
    int header[2];
    int parameters[4];
    OrganizationHeaderBase() {
        *reinterpret_cast<const VirtualSlot **>(reinterpret_cast<char *>(this) + 2240) = organizationTable;
    }
};
#else
extern "C" {
extern const unsigned int organizationTable[] __asm__("_vt$16RaceOrganization");
}
#endif

struct CourseResource;
struct RaceBase;

#if defined(GT3_RACE_ORGANIZATION_OWNER)
#if defined(__GNUG__)
#pragma interface "race_organization.h"
#endif
#define GT3_RACE_ORGANIZATION_INHERIT
#else
#define GT3_RACE_ORGANIZATION_INHERIT : protected OrganizationHeaderBase
#endif
class RaceOrganization GT3_RACE_ORGANIZATION_INHERIT {
#if defined(GT3_RACE_ORGANIZATION_OWNER)
    int header[2];
    int parameters[4];
#endif
    friend struct ChampionshipProgress;
    friend struct RaceBase;
    friend struct ConsoleRace;
    RaceEntryBase *entry;
    int entryReserved;
    unsigned long entryTag;
    RaceEventData *event;
    int eventReserved;
    CourseId courseId;
    RaceCourse *course;
    void *race;
    RaceFinishState finish;
    int startPending;
    int startMode;
    int countdown;
    int countdownFrames;
    int timerActive;
    int limitSeconds;
    int remainingFrames;
    bool options[3];
    int result;
    int resultOptions[2];
    RaceEventQueue queue;
    RaceTimingValue lapTime;
    RaceTimingValue bestTime;
    SectorTimes sectors;
#ifndef GT3_RACE_ORGANIZATION_OWNER
    const VirtualSlot *vtable;
#endif

public:
    RaceOrganization();
#ifdef GT3_RACE_ORGANIZATION_OWNER
    virtual void destroy(int flags) __asm__("destroyRaceOrganization");
#else
    void destroy(int flags) __asm__("destroyRaceOrganization");
#endif
    void releaseEvent();
    void setEvent(RaceEventData *value);
    void releaseEntry();
    void setEntry(RaceEntryBase *value);
    void releaseCourse();
    void setCourse(RaceCourse *value);
    int primaryMarkerCount() const;
    float primaryMarkerDistance(int index) const;
    int secondaryMarkerCount() const;
    float secondaryMarkerDistance(int index) const;
    void resetStart();
    void updateCountdown();
    void processResultEvents();
    void resetGrid();
    void resetRecordActivity(int index);
    void refreshColors();
    int headerFirst() const;
    int headerSecond() const;
    const int *raceParameters() const;
    int parameterOne() const;
    int parameterTwo() const;
    int parameterThree() const;
    int parameterFour() const;
    void moveGridSlot(int from, int to);
    int targetTime(int grade) const;
    int peekEvent(int type, int *value, int occurrence) const;
    int peekEvent(int type, unsigned int *value, int occurrence) const;
    void unloadCourse();
    void disableStart();
    int entryCount() const;
    RaceEntryCar *entryAt(int index) const;
    SceneLightBlock *courseLights() const;
    CourseResource *courseResource() const;
    RaceEntryCar *createEntry();
    int accepts(RaceEntryCar *car);
    int addEntry(RaceEntryCar *car);
    RaceEntryBase *entries() const;
    RaceEventData *eventDataSource() const;
    void postEvent(int type, int value, int lifetime);
    void postEvent(int type, unsigned int value, int lifetime);
    RaceEventQueue *events();
    RaceBase *currentRace() const;
    int takeEvent(int type);
    unsigned long entryTagValue() const;
    const CourseId &courseKey() const;
    RaceCourse *raceCourse() const;
    RaceFinishState *finishState();
    int timeLeft() const;
    void setTimeLimit(int seconds);
    int hasTimeLimit() const;
    int framesToStart() const;
    int isCountingDown() const;
    int countdownValue() const;
    void setCountdown(int value);
    void clearStartPending();
    int startModeValue() const;
    void setStartMode(int mode);
    void setRace(void *value);
    int takeEvent(int type, int *value);
    int takeEvent(int type, unsigned int *value);
    int readEvent(int type, int *value);
    int readEvent(int type, unsigned int *value);
    void setRaceOptionOne(bool value);
    void setRaceOptionThree(bool value);
    void setResultOptionOne(int value);
    void setResultOptionTwo(int value);
    int raceOptionOne() const;
    int raceOptionTwo() const;
    int raceOptionThree() const;
    int resultOptionOne() const;
    int resultOptionTwo() const;
    int raceResult() const;
};
#undef GT3_RACE_ORGANIZATION_INHERIT

#if defined(__GNUG__) && defined(GT3_RACE_ORGANIZATION_OWNER)
#pragma interface "race_organization_inlines.h"
#endif

inline int RaceOrganization::entryCount() const { return entry->count; }
inline RaceEntryCar *RaceOrganization::entryAt(int index) const { return entry->entries[index]; }
inline SceneLightBlock *RaceOrganization::courseLights() const { return course->data->extension; }
inline CourseResource *RaceOrganization::courseResource() const { return reinterpret_cast<CourseResource *>(course->data); }
inline RaceEventQueue *RaceOrganization::events() { return &queue; }
inline RaceBase *RaceOrganization::currentRace() const { return static_cast<RaceBase *>(race); }
inline int RaceOrganization::takeEvent(int type) { return queue.find(type, 0, 1); }
inline unsigned long RaceOrganization::entryTagValue() const { return entryTag; }
inline const CourseId &RaceOrganization::courseKey() const { return courseId; }
inline RaceCourse *RaceOrganization::raceCourse() const { return course; }
inline RaceFinishState *RaceOrganization::finishState() { return &finish; }
inline int RaceOrganization::timeLeft() const { return remainingFrames; }
inline void RaceOrganization::setTimeLimit(int seconds) { limitSeconds = seconds; }
inline int RaceOrganization::hasTimeLimit() const { return limitSeconds != 0; }
inline int RaceOrganization::framesToStart() const { return countdownFrames; }
inline int RaceOrganization::isCountingDown() const { return countdownFrames != 0; }
inline int RaceOrganization::countdownValue() const { return countdown; }
inline void RaceOrganization::setCountdown(int value) { countdown = value; }
inline void RaceOrganization::clearStartPending() { startPending = 0; }
inline int RaceOrganization::startModeValue() const { return startMode; }
inline void RaceOrganization::setStartMode(int mode) { startMode = mode; }
inline void RaceOrganization::setRace(void *value) { race = value; }

#endif
