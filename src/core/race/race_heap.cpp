#include <new>
#include "core/race/race_course.h"
#include "core/race/race_entry.h"
#include "core/system/pdistd_allocator.h"
#include "core/system/unit_arena_64.h"
#include "game/RaceInformation.h"

// One pool holds the race's organization, entries, cars and models.
pdistd::Allocator raceHeapStorage(0);

void setRaceHeap(void *memory, unsigned int size) {
    raceHeapStorage.init(memory, size);
}

extern void *allocateOrganization(unsigned int size);
extern "C" void freeOrganization(void *ptr, unsigned int size);

struct RaceOrgSettings {
    int words[6];
};

class RaceOrgBuildTarget {
public:
    RaceOrgSettings settings;
    RaceEntryBase *entry;
    unsigned char entryData[12];
    RaceDataBase *event;
    unsigned char eventData[12];
    RaceCourse *course;
    void *race;
    int finish[6];
    int startPending;
    int countdown;
    int countdownFrames;
    int startMode;
    unsigned char tail[0x8c8 - 0x68];

    static void *operator new(unsigned int size) { return allocateOrganization(size); }
    static void operator delete(void *ptr, unsigned int size) { freeOrganization(ptr, size); }
    RaceOrgBuildTarget() __asm__("__16RaceOrganization");
    void setEvent(RaceDataBase *value) __asm__("setEvent__16RaceOrganizationP13RaceEventData");
    void setEntry(RaceEntryBase *value) __asm__("setEntry__16RaceOrganizationP13RaceEntryBase");
    void setCourse(RaceCourse *value) __asm__("setCourse__16RaceOrganizationP10RaceCourse");
    void refreshColors() __asm__("refreshColors__16RaceOrganization");
};

extern void raceOrgSelectEvent(RaceOrgBuildTarget *org, unsigned long eventId)
    __asm__("raceOrgSelectEvent__FP16RaceOrganizationUl");
extern void raceOrgSelectCourse(RaceOrgBuildTarget *org, unsigned long courseId)
    __asm__("raceOrgSelectCourse__FP16RaceOrganizationUl");

struct RaceInfoBuilder {
    RaceDataBase database;
    RaceOrgSettings settings;
    unsigned long eventId;
    int entryLimit;
    int overrides[2];

    virtual ~RaceInfoBuilder();
    virtual unsigned long getEventId() const;
    virtual unsigned long getCourseId() const;
    virtual void setOverrideId(unsigned long id);
    virtual RaceEntryBase *createEntry() const;
    virtual int lastQuery() const;
    virtual int getStartMode() const;
    virtual void setWord48(unsigned int value);
    virtual int getEntryCount() const;
    virtual int query9() const;
    virtual void setupEntry(RaceEntryCar *car) const;
    virtual void initializeGrid(RaceOrgBuildTarget *organization) const;

    RaceOrgBuildTarget *createOrganization() const;
};

RaceOrgBuildTarget *RaceInfoBuilder::createOrganization() const {
    RaceCourse *course = new RaceCourse();
    RaceDataBase *event = new RaceDataBase();
    RaceEntryBase *entry = createEntry();
    RaceOrgBuildTarget *organization = new RaceOrgBuildTarget();
    organization->setEvent(event);
    organization->settings = settings;
    organization->setEntry(entry);
    organization->setCourse(course);
    raceOrgSelectEvent(organization, getEventId());
    raceOrgSelectCourse(organization, getCourseId());
    organization->startMode = getStartMode();
    int count = getEntryCount();
    for (int i = 0; i < count; ++i) {
        RaceEntryCar *car = entry->createEntry();
        if (organization->entry->add(car) != -1) {
            setupEntry(car);
        } else {
            delete car;
        }
    }
    initializeGrid(organization);
    organization->refreshColors();
    return organization;
}
