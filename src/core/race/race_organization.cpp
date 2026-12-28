#ifdef __GNUG__
#pragma implementation "race_organization.h"
#endif
#include <new>
#include <string.h>
#include "gt3/compiler.h"
#include "core/race/driver_options.h"
#include "core/race/dynamics_conductor.h"
#include "core/race/race_event_ids.h"
#include "core/system/video_mode.h"
#include "game/RaceArcadeSingle.h"
#include "race_allocation.h"
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/hud/race_display_types.h"
#include "core/system/unit_arena.h"
extern UnitArena<64> courseArena;
#define GT3_RACE_ORGANIZATION_OWNER
#include "race_organization.h"
#include "core/race/race_camera_base.h"
#include "core/hud/race_hud_types.h"
#include "core/menu/operator_list.h"
#include "core/race/race_menu_button.h"
#include "core/race/race_pause.h"
#include "core/race/replay_pause.h"
#include "core/race/result_bars.h"
#include "core/system/rtti_runtime.h"

struct EntryRecord;
struct CarEquipmentState;
struct RaceDatabaseView;

extern void copyRaceEntry(EntryRecord *dest, const EntryRecord *source, int shareActivity);
extern void copyGhostSlot(unsigned dest, unsigned source);
extern unsigned long resetGhostRecordSlot(unsigned int slot);
extern int selectRace(RaceDatabaseView *db, unsigned long key);
extern void setRaceCategoryId(unsigned int db, unsigned long key);
extern void copyEquipment(CarEquipmentState *dst, const CarEquipmentState *src);
extern void raceEntrySetSectorTime(RaceEntryCar *entry, int index, unsigned int time);
extern int raceEntryFinishLap(RaceEntryCar *entry, unsigned int time, int updateBest);

namespace gt2k_game {
struct GameStatus;
GameStatus *getGameStatus();
}

extern "C" {
extern char defaultEntryLabel[];
unsigned char *ghostBufferPage(unsigned slot, int page);
void unload__10RaceCourse(void *);
void setChannelPhase__14CourseResourcef(CourseData *, float);
void raceEntryUpdateModel__FP12RaceEntryCar(void *);
}

struct RaceModeContext {
    char reserved[60];
    RaceBase *mode;
    bool isArcadeSingle() const;
};

extern "C" {
// Whatever holds the race's course: a course is unloaded here before its arena is lent out.
struct CourseHolder {
    unsigned char state[56];
    void *course;
};

struct RaceEntryLabelView {
    unsigned char orgHeader[60];
    char **entry;
};
}

struct RaceOrgRaceTarget {
    unsigned char header[0xc];
    const char *name;
};

struct RaceOrgRaw {
    int header[2];
    int parameters[4];
    RaceEntryBase *entry;
    int entryReserved;
    unsigned long eventId;
    RaceDatabaseView *eventDb;
    int eventReserved;
    unsigned long courseId;
    RaceCourse *course;
    RaceOrgRaceTarget *race;
    unsigned char finishState[0x60 - 0x40];
    int startPending;
    unsigned char timingState[0x70 - 0x64];
    int result;
    int resultOptionFirst;
    int resultOptionSecond;
    unsigned char eventPrefix[0x84 - 0x7c];
    RaceEventQueue queue;
    unsigned char lapTimes[0x8ac - (0x84 + sizeof(RaceEventQueue))];
    SectorTimes bestSectors;
};

struct CountdownRace {
    void *dispatch;
    RaceOrganization *organization;
};

struct GhostSlot {
    unsigned char controlState[196];
    unsigned char record[312 - 196];
    int owner;
    int active;
};

struct GhostGridCar {
    unsigned char entrySpec[520];
    int ghostId;
    unsigned char raceAndSoundState[8412 - 524];
    GhostSlot *ghost;
    unsigned char driverSettings[8440 - 8416];
    int ghostOwner;
};

struct GhostGrid {
    unsigned int count;
    unsigned int capacity;
    GhostGridCar **cars;
};

struct GhostSourceBase {
    virtual ~GhostSourceBase();
    virtual void v2();  virtual void v3();  virtual void v4();  virtual void v5();  virtual void v6();
    virtual void v7();  virtual void v8();  virtual void v9();  virtual void v10(); virtual void v11();
    virtual void v12(); virtual void v13(); virtual void v14(); virtual void v15(); virtual void v16();
    virtual void v17(); virtual void v18(); virtual void v19(); virtual void v20(); virtual void v21();
    virtual void v22(); virtual void v23(); virtual void v24(); virtual void v25(); virtual void v26();
    virtual GhostSlot *ghostById(int id);
};

struct GhostSource : GhostSourceBase {
    unsigned char raceState[0x9784 - 4];
    int replaying;
    virtual ~GhostSource();
};

struct GhostOrganization {
    int header[2];
    int parameters[4];
    GhostGrid *grid;

    void attachGhosts(GhostSource *source);
};

struct GhostOptions {
    unsigned char reserved[0x28];
    int showGhost;
};

static inline const GhostOptions *ghostOptions() {
    const unsigned char *status = reinterpret_cast<const unsigned char *>(gt2k_game::getGameStatus());
    return reinterpret_cast<const GhostOptions *>(status + 0x2ff38);
}

enum { GhostPageBytes = 0x8000 };

// Holds the grid whose car count bounds a walk over its entries.
struct GridRange {
    const RaceEntryBase *cars;

    GridRange(const RaceEntryBase *grid) : cars(grid) {}
    unsigned int size() const { return cars->size(); }
};

struct RaceOrgEntryAutoView {
    unsigned char entryData[0x20f8];
    unsigned int automatic;
};

struct RaceOrgEntryListView {
    unsigned char gridHeader[8];
    RaceOrgEntryAutoView **entries;
};

struct RaceOrgAutoSetterView {
    unsigned char orgHeader[24];
    RaceOrgEntryListView *list;
};

static inline RaceEntryCar *driverAt(unsigned int organization, unsigned int index) {
    return reinterpret_cast<RaceOrganization *>(organization)->entryAt(index);
}

void *allocateOrganization(unsigned int size) {
    return raceHeapStorage.allocate(size, 16);
}

extern "C" void freeOrganization(void *ptr, unsigned int) {
    raceHeapStorage.free(ptr);
}

RaceOrganization::RaceOrganization() {
    entry = 0;
    event = 0;
    course = 0;
    race = 0;
    countdown = 0;
    countdownFrames = 0;
    timerActive = 1;
    limitSeconds = 0;
    remainingFrames = 0;
    options[0] = 0;
    options[1] = 0;
    options[2] = 0;
    resultOptions[0] = 0;
    resultOptions[1] = 0;
}

void RaceOrganization::destroy(int flags) {
    *reinterpret_cast<const unsigned int **>(reinterpret_cast<char *>(this) + 2240) = organizationTable;
    releaseEvent();
    releaseEntry();
    releaseCourse();
    queue.RaceEventQueue::~RaceEventQueue();
    if (flags & 1)
        freeOrganization(this, 2248);
}

struct RaceEntryPageView {
    unsigned char entryHeader[28];
    virtual ~RaceEntryPageView();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void setPageValue(int value);
};

extern "C" void setRacePageValue(char *pageObj, int value) {
    (*reinterpret_cast<RaceEntryPageView **>(pageObj + 24))->setPageValue(value);
    *reinterpret_cast<int *>(pageObj + 112) = value;
}

bool RaceModeContext::isArcadeSingle() const {
    return dynamic_cast<RaceArcadeSingle *>(mode) != 0;
}

void raceOrgSelectEvent(RaceOrganization *org, unsigned long eventId) {
    RaceOrgRaw *raw = reinterpret_cast<RaceOrgRaw *>(org);
    raw->eventId = eventId;
    selectRace(raw->eventDb, eventId);
}

void RaceOrganization::releaseEvent() {
    delete reinterpret_cast<RaceEventBase *>(event);
    event = 0;
}

void RaceOrganization::setEvent(RaceEventData *value) {
    releaseEvent();
    event = value;
}

void RaceOrganization::releaseEntry() {
    delete entry;
    entry = 0;
}

void RaceOrganization::resetRecordActivity(int index) {
    int count = entry->count;
    if (index >= count)
        return;
    if (index >= 0) {
        entry->entries[index]->resetRecordActivity();
    } else {
        for (int i = 0; i < count; ++i)
            entry->entries[i]->resetRecordActivity();
    }
}

void RaceOrganization::setEntry(RaceEntryBase *value) {
    releaseEntry();
    entry = value;
}

void RaceOrganization::releaseCourse() {
    delete course;
    course = 0;
}

void RaceOrganization::setCourse(RaceCourse *value) {
    releaseCourse();
    course = value;
}

extern "C" UnitArena<64> *lendCourseArena(CourseHolder *race) {
    if (race->course)
        unload__10RaceCourse(race->course);
    return &courseArena;
}

int RaceOrganization::primaryMarkerCount() const {
    return course->data->info->countMarkers(0);
}

float RaceOrganization::primaryMarkerDistance(int index) const {
    return course->data->info->markerDistance(index, 0);
}

int RaceOrganization::secondaryMarkerCount() const {
    return course->data->info->countMarkers(1);
}

float RaceOrganization::secondaryMarkerDistance(int index) const {
    return course->data->info->markerDistance(index, 1);
}

void RaceOrganization::resetStart() {
    finish.reset();
    queue.clear();
    RaceConditions *conditions = event->conditions;
    startMode = conditions->startMode;
    countdown = conditions->countdown;
    startPending = 1;
    remainingFrames = limitSeconds * VideoFrameRate;
    timerActive = remainingFrames != 0;
    result = 0;
}

void RaceOrganization::updateCountdown() {
    if (startPending) {
        startPending = 0;
        switch (startMode) {
        case 0:
            if (countdown) queue.post(2, 0, 0);
            break;
        case 1:
            countdown = 4;
            queue.post(2, 0, 0);
            queue.post(raceMusicEvent, 27, 0);
            break;
        case 2:
            countdown = 10;
            queue.post(2, 0, 0);
            queue.post(raceMusicEvent, 18, 0);
            break;
        case -1:
            queue.post(raceMusicEvent, 20, 0);
        case 3:
            countdown = 0;
            break;
        }
        countdownFrames = countdown * VideoFrameRate;
        RaceCourse *track = static_cast<CountdownRace *>(race)->organization->course;
        setChannelPhase__14CourseResourcef(track->data, countdown);
    }
    if (countdownFrames) {
        if (!--countdownFrames) queue.post(4, 0, 0);
    } else if (timerActive && !--remainingFrames) {
        timerActive = 0;
        queue.post(7, 0, 0);
    }
}

void RaceOrganization::processResultEvents() {
    entry->sortByRank();
    if (queue.find(8, 0, 1)) timerActive = 0;
    result = 0;
    int value;
    while (queue.find(13, &value, 1)) {
        if (!value) result = 1;
    }
}

extern "C" void ghostSlotNoop(void) {
}

void RaceOrganization::resetGrid() {
    RaceEntryBase *grid = entry;
    for (unsigned int i = 0; i < grid->count; ++i)
        grid->entries[i]->gridPosition = i;
}

void RaceOrganization::moveGridSlot(int from, int to) {
    RaceEntryBase *grid = entry;
    int movingBack = from < to;
    if (from == to)
        return;
    unsigned int count = grid->count;
    if (to < 0)
        to = 0;
    else {
        int last = count - 1;
        if ((unsigned int)to >= count)
            to = last;
    }
    for (unsigned int i = 0; i < grid->count; ++i) {
        RaceEntryCar *car = grid->entries[i];
        int slot = car->gridPosition;
        if (slot == from)
            slot = to;
        else if (!movingBack) {
            if (slot >= to && slot < from)
                ++slot;
        } else if (slot > from && slot <= to) {
            --slot;
        }
        car->gridPosition = slot;
    }
}

void RaceOrganization::refreshColors() {
    unsigned int count = entry->count;
    for (unsigned int i = 0; i < count; ++i)
        entry->entries[i]->refreshColorIndex();
}

void GhostOrganization::attachGhosts(GhostSource *source) {
    GhostGrid *entries = grid;
    for (unsigned int i = 0; i < entries->count; ++i) {
        GhostGridCar *car = grid->cars[i];
        GhostSlot *ghost = source->ghostById(car->ghostId);
        car->ghost = ghost;
        if (ghost->active) {
            if (!source->replaying)
                ghost->owner = car->ghostOwner;
            resetGhostRecordSlot(reinterpret_cast<unsigned int>(ghost->record));
        }
    }
}

// Closes the recording of every car on the grid whose ghost is enabled.
extern "C" void finishGhostRecordings(RaceFreeRun *race) {
    GridRange range(race->grid);
    for (unsigned int i = 0; i < range.size(); ++i) {
        GhostEntry *ghost = race->grid->at(i)->ghostEntry();
        if (ghost->enabled)
            ghost->recordData.buffer.finish();
    }
}

// Enters the ghost as the second car on the grid. Mode 0 copies the whole player
// slot, mode 1 only promotes the ghost slot's saved page to its current one, and
// mode 2 leaves both the recording and the grid entry to the caller.
void RaceFreeRun::onGhostRecord(int mode, int shareActivity) {
    if (shareActivity) {
        if (ghostManager->replaying)
            return;
        if (!ghostOptions()->showGhost)
            return;
    }
    switch ((int)grid->count) {
    case 0:
        return;
    case 1: {
        RaceEntryCar *entry = grid->createEntry();
        grid->add(entry);
        break;
    }
    case 2:
        break;
    }
    ghostFlags.laps = 0;
    if (mode != 2)
        copyRaceEntry(reinterpret_cast<EntryRecord *>(grid->entries[1]),
                      reinterpret_cast<const EntryRecord *>(grid->entries[0]), shareActivity);
    switch (mode) {
    case 0:
        copyGhostSlot(1, 0);
        break;
    case 1: {
        unsigned char *current = ghostBufferPage(1, 0);
        const unsigned char *best = ghostBufferPage(1, 2);
        memcpy(current, best, GhostPageBytes);
        break;
    }
    }
    GhostRace *manager = ghostManager;
    GhostEntry *ghost = manager->getEntry(1);
    ghost->activeFlag = 0;
    if (shareActivity) {
        RaceEntryCar *entry = grid->entries[1];
        entry->activityEnabled = 0;
        RaceCarPhysics *car = reinterpret_cast<RaceCarPhysics *>(manager->conductor->carAt(1));
        entry->car = car;
        entry->activity.recordCar = car;
        entry->lapTime.reset(1);
        entry->ghost = ghost;
        resetGhostRecordSlot(reinterpret_cast<unsigned int>(&ghost->recordData));
    }
}

extern "C" void refreshRacePageModel(char *pageObj) {
    (*reinterpret_cast<RaceBase **>(pageObj + 60))->keepRecord();
    RaceEntryBase *entries = *reinterpret_cast<RaceEntryBase **>(pageObj + 24);
    raceEntryUpdateModel__FP12RaceEntryCar(entries->at(0));
}

ee_u64 countLicenseGrades(void) {
    return 5;
}

int RaceOrganization::targetTime(int grade) const {
    switch (grade) {
    case 1:
        return event->conditions->targets[0].minutes * 60000 +
               event->conditions->targets[0].seconds * 1000 +
               event->conditions->targets[0].milliseconds;
    case 2:
        return event->conditions->targets[1].minutes * 60000 +
               event->conditions->targets[1].seconds * 1000 +
               event->conditions->targets[1].milliseconds;
    case 3:
        return event->conditions->targets[2].minutes * 60000 +
               event->conditions->targets[2].seconds * 1000 +
               event->conditions->targets[2].milliseconds;
    default: return 0;
    }
}

extern "C" char *getRaceEntryLabel(char *owner) {
    char **entry = ((RaceEntryLabelView *)owner)->entry;
    if (!entry)
        return defaultEntryLabel;
    return entry[3];
}

void raceOrgSelectCourse(RaceOrganization *org, unsigned long courseId) {
    RaceOrgRaw *raw = reinterpret_cast<RaceOrgRaw *>(org);
    raw->courseId = courseId;
    setRaceCategoryId(reinterpret_cast<unsigned int>(raw->eventDb), courseId);
}

// Its callers declare a result, so the entry table it walks stays its return value.
unsigned int raceOrgSetEntryAutomatic(unsigned int organization, unsigned int automatic, unsigned int index) {
    RaceOrgEntryAutoView **entries = reinterpret_cast<RaceOrgAutoSetterView *>(organization)->list->entries;
    entries[index]->automatic = automatic;
    return reinterpret_cast<unsigned int>(entries);
}

void setDriverAutomatic(unsigned int organization, unsigned int automatic, unsigned int index) {
    driverAt(organization, index)->automatic = automatic;
}

void raceOrgSetSectorTime(RaceOrganization *org, int carIndex, int sector, unsigned int time) {
    RaceOrgRaw *raw = reinterpret_cast<RaceOrgRaw *>(org);
    RaceEntryCar *car = (*reinterpret_cast<RaceEntryCar ***>(reinterpret_cast<unsigned char *>(raw->entry) + 8))[carIndex];
    raceEntrySetSectorTime(car, sector, time);
    reinterpret_cast<SectorTimes *>(reinterpret_cast<unsigned char *>(car) + 0x11dc)
        ->sectorDifference(raw->bestSectors, sector);
}

int raceOrgFinishCarLap(RaceOrganization *org, int carIndex, unsigned int time, int updateBest) {
    RaceOrgRaw *raw = reinterpret_cast<RaceOrgRaw *>(org);
    RaceEntryCar *car = (*reinterpret_cast<RaceEntryCar ***>(reinterpret_cast<unsigned char *>(raw->entry) + 8))[carIndex];
    SectorTimes *current = reinterpret_cast<SectorTimes *>(reinterpret_cast<unsigned char *>(car) + 0x11dc);
    raceEntryFinishLap(car, time, 1);
    int improved = current->lapDifference(raw->bestSectors);
    if (updateBest) {
        raw->bestSectors.update(*current);
    }
    return improved;
}

void setDriverTireGrade(unsigned int organization, unsigned int tireGrade, unsigned int index) {
    driverAt(organization, index)->grade = tireGrade;
}

void setDriverGhost(unsigned int organization, unsigned int ghost, unsigned int index) {
    driverAt(organization, index)->ghostOption = ghost;
}

void setDriverHuman(unsigned int organization, unsigned long human, unsigned int index) {
    driverAt(organization, index)->human = human != 0;
}

void raceOrgCopyCarEquipment(RaceOrganization *org, int carIndex, const CarEquipmentState *src) {
    RaceOrgRaw *raw = reinterpret_cast<RaceOrgRaw *>(org);
    RaceEntryCar *car = (*reinterpret_cast<RaceEntryCar ***>(reinterpret_cast<unsigned char *>(raw->entry) + 8))[carIndex];
    copyEquipment(reinterpret_cast<CarEquipmentState *>(reinterpret_cast<unsigned char *>(car) + 0x20), src);
}

void RaceFinishState::reset() {
    position = -2;
    time = 0x157529ff;
    laps = 0;
    finished = 0;
}

void setDriverGridPosition(unsigned int organization, unsigned int index, unsigned int slot) {
    driverAt(organization, index)->gridPosition = slot;
}

unsigned long raceOrgEntryTypeByte(unsigned int organization, unsigned int type) {
    return *reinterpret_cast<const unsigned char *>(organization + type + 2180);
}

void RaceOrganization::postEvent(int type, int value, int lifetime) {
    queue.post(type, value, lifetime);
}

void RaceOrganization::postEvent(int type, unsigned int value, int lifetime) {
    queue.post(type, value, lifetime);
}

int RaceOrganization::takeEvent(int type, int *value) {
    return queue.find(type, value, 1);
}

int RaceOrganization::takeEvent(int type, unsigned int *value) {
    return queue.find(type, reinterpret_cast<int *>(value), 1);
}

int RaceOrganization::peekEvent(int type, int *value, int occurrence) const {
    return queue.peek(type, value, occurrence);
}

int RaceOrganization::peekEvent(int type, unsigned int *value, int occurrence) const {
    return queue.peek(type, reinterpret_cast<int *>(value), occurrence);
}

int RaceOrganization::readEvent(int type, int *value) {
    return queue.find(type, value, 0);
}

int RaceOrganization::readEvent(int type, unsigned int *value) {
    return queue.find(type, reinterpret_cast<int *>(value), 0);
}

// SectorTimes::updateLap, whose time arrives here in a full register.
extern "C" int updateRecordLap(unsigned int *sectors, unsigned long time) __asm__("updateLap__11SectorTimesUi");

// Out-of-line copies of the race organization's small accessors.

// An organization's words after its event queue: the course's record sector times and lap.
struct RecordOrganization {
    unsigned char organization[2212];
    int recordReserved[2];
    unsigned int recordSectors[4];
    unsigned int recordLap;
};

static inline RaceOrganization *organizationAt(unsigned int address) {
    return reinterpret_cast<RaceOrganization *>(address);
}

static inline RecordOrganization *recordAt(unsigned int address) {
    return reinterpret_cast<RecordOrganization *>(address);
}

RaceEventQueue *raceOrgEvents(unsigned int organization) {
    return organizationAt(organization)->events();
}

unsigned long raceOrgCourseKey(unsigned int organization) {
    return *reinterpret_cast<const unsigned long *>(&organizationAt(organization)->courseKey());
}

void RaceOrganization::unloadCourse() {
    course->unload();
}

RaceCourse *raceOrgCourse(unsigned int organization) {
    return organizationAt(organization)->raceCourse();
}

RaceFinishState *raceOrgFinishState(unsigned int organization) {
    return organizationAt(organization)->finishState();
}

int raceOrgTimeLeft(unsigned int organization) {
    return organizationAt(organization)->timeLeft();
}

void raceOrgSetTimeLimit(unsigned int organization, unsigned int seconds) {
    organizationAt(organization)->setTimeLimit(seconds);
}

int raceOrgHasTimeLimit(unsigned int organization) {
    return organizationAt(organization)->hasTimeLimit();
}

int raceOrgFramesToStart(unsigned int organization) {
    return organizationAt(organization)->framesToStart();
}

int raceOrgCountdownValue(unsigned int organization) {
    return organizationAt(organization)->countdownValue();
}

void raceOrgSetCountdown(unsigned int organization, unsigned int value) {
    organizationAt(organization)->setCountdown(value);
}

int raceOrgIsCountingDown(unsigned int organization) {
    return organizationAt(organization)->isCountingDown();
}

void RaceOrganization::disableStart() {
    startMode = -1;
}

void raceOrgClearStartPending(unsigned int organization) {
    organizationAt(organization)->clearStartPending();
}

int raceOrgStartModeValue(unsigned int organization) {
    return organizationAt(organization)->startModeValue();
}

void raceOrgSetStartMode(unsigned int organization, unsigned int mode) {
    organizationAt(organization)->setStartMode(mode);
}

unsigned long raceOrgReservedWord(unsigned int organization) {
    return organizationAt(organization)->entryTagValue();
}

RaceBase *raceOrgCurrentRace(unsigned int organization) {
    return organizationAt(organization)->currentRace();
}

void raceOrgSetRace(unsigned int organization, unsigned int race) {
    organizationAt(organization)->setRace(reinterpret_cast<void *>(race));
}

int *recordOrgReserved1(unsigned int organization) {
    return &recordAt(organization)->recordReserved[1];
}

int *recordOrgReserved0(unsigned int organization) {
    return &recordAt(organization)->recordReserved[0];
}

void recordOrgSetLapTime(unsigned int organization, unsigned int time) {
    recordAt(organization)->recordLap = time;
}

void recordOrgSetSectorTime(unsigned int organization, unsigned int sector, unsigned int time) {
    recordAt(organization)->recordSectors[sector] = time;
}

int recordOrgLapTime(unsigned int organization) {
    return recordAt(organization)->recordLap;
}

int recordOrgSectorTime(unsigned int organization, unsigned int sector) {
    return recordAt(organization)->recordSectors[sector];
}

int recordOrgLapTimeAlt(unsigned int organization) {
    return recordAt(organization)->recordLap;
}

void recordOrgUpdateLapTime(unsigned int organization, unsigned long time) {
    updateRecordLap(recordAt(organization)->recordSectors, time);
}

void recordOrgSetLapTimeAlt(unsigned int organization, unsigned int time) {
    recordAt(organization)->recordLap = time;
}

GhostEntry *raceOrgGhostEntry(unsigned int organization, unsigned int index) {
    return organizationAt(organization)->entryAt(index)->ghostEntry();
}

const RaceLapTime *raceOrgLapTime(unsigned int organization, unsigned int index) {
    return &organizationAt(organization)->entryAt(index)->laps();
}

RaceEntryCar *raceOrgEntry(unsigned int organization, unsigned int index) {
    return organizationAt(organization)->entryAt(index);
}

int raceOrgEntryCount(unsigned int organization) {
    return organizationAt(organization)->entryCount();
}

RaceEntryCar *RaceOrganization::createEntry() {
    return entry->createEntry();
}

int RaceOrganization::accepts(RaceEntryCar *car) {
    return entry->accepts(car);
}

int RaceOrganization::addEntry(RaceEntryCar *car) {
    return entry->add(car);
}

RaceEntryBase *RaceOrganization::entries() const {
    return entry;
}

RaceEventData *RaceOrganization::eventDataSource() const {
    return event;
}

int RaceOrganization::parameterFour() const { return parameters[3]; }
int RaceOrganization::parameterThree() const { return parameters[2]; }
int RaceOrganization::parameterTwo() const { return parameters[1]; }
int RaceOrganization::parameterOne() const { return parameters[0]; }
const int *RaceOrganization::raceParameters() const { return parameters; }
int RaceOrganization::headerSecond() const { return header[1]; }
int RaceOrganization::headerFirst() const { return header[0]; }

extern "C" void *identityPlayerFirst(void *player) { return player; }

extern "C" void *identityPlayerSecond(void *player) { return player; }

void RaceOrganization::setResultOptionTwo(int value) {
    resultOptions[1] = value;
}

int RaceOrganization::resultOptionTwo() const {
    return resultOptions[1];
}

void RaceOrganization::setResultOptionOne(int value) {
    resultOptions[0] = value;
}

int RaceOrganization::resultOptionOne() const {
    return resultOptions[0];
}

int RaceOrganization::raceResult() const {
    return result;
}

void RaceOrganization::setRaceOptionThree(bool value) {
    options[2] = value;
}

int RaceOrganization::raceOptionThree() const {
    return options[2];
}

int RaceOrganization::raceOptionTwo() const {
    return options[1];
}

void RaceOrganization::setRaceOptionOne(bool value) {
    options[0] = value;
}

int RaceOrganization::raceOptionOne() const {
    return options[0];
}
