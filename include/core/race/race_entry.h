#ifndef CORE_RACE_RACE_ENTRY_H
#define CORE_RACE_RACE_ENTRY_H

#include "core/garage/car_model_state.h"
#include "core/hud/race_lap_time.h"
#include "core/race/best_time.h"
#include "core/race/dated_entry.h"
#include "core/race/engine_condition.h"
#include "core/race/sector_times.h"

struct MapCar;
struct RaceCarPhysics;
struct WheelAsset;
struct WheelLayout;
struct ModelBlockOwner;
struct GhostEntry;

enum EntrySelection { EntryUnselected, EntrySelected };

struct EntryCarSpec {
    unsigned long id;
    unsigned int color;
    int colorIndex;
    unsigned short mode;
    unsigned char modePad[6];
    unsigned long keys[27];
    int settings[56];
    unsigned char database[16];
    EntrySelection selected;
    unsigned char state[4];

    void setColorId(unsigned int colorId);
    int setColorIndex(int index);
    const char *specLabel() const;

    unsigned long carId() const;
    const char *modelId() const;
    int setCarId(unsigned long value);
    int firstSetting() const;
    int secondSetting() const;
    int settingMode() const;
    int hasOverride() const;
    int defaultSetting() const;
};

// The car an entry drives and who drives it.
struct RaceEntryInformation : EntryCarSpec {
    int driverMode;
    int reserved;

    RaceEntryInformation() __asm__("constructRaceEntryInformation");
    ~RaceEntryInformation();
};

enum ActivityPartState { ActivityPartMissing, ActivityPartLoaded };

struct EntryActivity {
    void *buffer;
    CarModelState modelState;
    unsigned char slots[4 * 0x18c];
    float slotTable[4][4];
    RaceCarPhysics *recordCar;
    int colorIndex;
    ActivityPartState wheelLoaded;
    ActivityPartState defaultLoaded;

    EntryActivity() __asm__("__12RaceCarModel");
    ~EntryActivity() __asm__("_$_12RaceCarModel");
    void setCar(RaceCarPhysics *car, int color) {
        recordCar = car;
        colorIndex = color;
    }
    static ModelBlockOwner *allocateModelBlock();
    void configure(const char *profile);
    void applySettings(const int *settings, int mode);
    void applyDefault(int value);
    void setModelBlock(ModelBlockOwner *block);
    void setWheelLayout(WheelLayout *layout);
    void setWheelAsset(WheelAsset *asset);
    void resetActivity();
    void applyCarTransform(float delta);
    void applyGroundTransform(float delta);
    void advanceActivity(float delta);
    void sampleChannel(int channel, float delta);
    void sampleTrigger(float delta);
    void sampleState(float delta);
    void enableSample(float delta, int enabled);
    void sampleMode(int mode, float value, float delta, int count);
    void sampleValue(float value, float delta);
    void updateActivity();
    void beginFrame(void *frame, float delta);
    void processFrame(void *frame, float delta);
    void finishFrame(void *frame, float delta);
    void setActivitySource(void *source);
    EntryActivity &operator=(const EntryActivity &other);
};

struct EntryGridData : EngineCondition {
};

// Storage for the car's sound sources, a CarSound.
struct EntrySound {
    unsigned char state[0x20dc - 0x18c4];

    EntrySound() __asm__("__8CarSound");
    ~EntrySound() __asm__("_$_8CarSound");
    void start() __asm__("start__8CarSound");
    void stop() __asm__("stop__8CarSound");
};

class RaceEntryCar {
    friend void setDriverGridPosition(unsigned int organization, unsigned int index, unsigned int slot);
    friend void setDriverAutomatic(unsigned int organization, unsigned int automatic, unsigned int index);
    friend void setDriverTireGrade(unsigned int organization, unsigned int tireGrade, unsigned int index);
    friend void setDriverGhost(unsigned int organization, unsigned int ghost, unsigned int index);
    friend void setDriverHuman(unsigned int organization, unsigned long human, unsigned int index);
    friend struct ChampionshipProgress;
    friend class RaceEntryBase;
    friend class RaceOrganization;
    friend struct RaceFreeRun;
    friend struct RaceBase;

    int status;
    RaceEntryCar *previous;
    RaceEntryCar *next;
    RaceEntryCar *previousRank;
    RaceEntryCar *nextRank;
    int index;
    RaceCarPhysics *car;
    unsigned int reserved;
    RaceEntryInformation spec;
    RaceLapTime lapTime;
    SectorTimes bestSectors, sectors;
    BestTime bestLap;
    unsigned int totalTime;
    EntryActivity activity;
    int recordReserved;
    EntryActivity *pendingActivity;
    int activityEnabled;
    int soundChanged;
    EntrySound sound;
    GhostEntry *ghost;
    int gridPosition;
    int automatic;
    int assistance;
    int grade;
    int ghostOption;
    int human;
    int option;
    int championshipPoints;
    float topSpeed;
    EntryGridData gridSettings;
    char comment[20];
    EntryDate date;

public:
    RaceEntryCar();
    void *operator new(unsigned int size);
    void operator delete(void *ptr, unsigned int size);
    virtual ~RaceEntryCar();
    void refreshColorIndex();
    void setActivityColor(int index);
    void resetRecordActivity();
    void setGridData(const EntryGridData &settings);
    void copyGridData(const EntryGridData *settings);
    void configureActivity(int variant);
    void applyActivitySettings();
    void applyActivityDefault();
    void resetActivity();
    void advanceActivity(float delta);
    void sampleChannel(int channel, float delta);
    void sampleTrigger(float delta);
    void sampleState(float delta);
    void enableSample(float delta);
    void sampleMode(int mode, int count, float value, float delta);
    void sampleValue(float value, float delta);
    void updateActivity();
    void beginFrame(void *frame, float delta);
    void processFrame(void *frame, float delta);
    void finishFrame(void *frame, float delta);
    void setActivitySource(void *source);
    long activatePendingActivity();
    const char *modelId() const;
    unsigned long carId() const;
    int setCarId(unsigned long value);
    void setLapTime(unsigned int time);
    const RaceLapTime &laps() const { return lapTime; }
    GhostEntry *ghostEntry() const { return ghost; }
    int hasActivity() const { return activityEnabled; }
    EntryActivity *raceActivity() { return &activity; }
    void drawOwnCar() { activity.recordCar = car; }
    int points() const { return championshipPoints; }
    void setPoints(int value) { championshipPoints = value; }
    int thirdOption() const { return option; }
    void setThirdOption(int value) { option = value; }
    int isHuman() const { return human; }
    void setHuman(unsigned long value) { human = value != 0; }
    int hasGhostOption() const { return ghostOption; }
    void setGhostOption(int value) { ghostOption = value; }
    int tireGrade() const { return grade; }
    void setTireGrade(int value) { grade = value; }
    int isAssisted() const { return assistance; }
    void setAssisted(int value) { assistance = value; }
    int isAutomatic() const { return automatic; }
    void setAutomatic(int value) { automatic = value; }
    int activityColor() const { return activity.colorIndex; }
    int hasCar() const;
    RaceCarPhysics *automobile() const;
    void setAutomobile(RaceCarPhysics *value);
    int gridSlot() const;
    void setGridSlot(int slot);
    int entryIndex() const;
    void setEntryIndex(int value);
    RaceEntryCar *nextInRank() const;
    RaceEntryCar *previousInRank() const;
    RaceEntryCar *nextEntry() const;
    RaceEntryCar *previousEntry() const;
};

class RaceEntryBase {
    friend struct ChampionshipProgress;
    friend class RaceEntryPS2;
    friend class RaceOrganization;
    friend struct RaceFreeRun;

    unsigned int count;
    unsigned int capacity;
    RaceEntryCar **entries;
    RaceEntryCar *first;
    RaceEntryCar *last;
    RaceEntryCar *leader;
    RaceEntryCar *trailer;

public:
    RaceEntryBase();
#ifdef GT3_EMIT_RACE_PS2_BASE_RTTI
    virtual void destroySlot(int flags);
    virtual RaceEntryCar *createEntry();
    virtual int accepts(RaceEntryCar *entry) __asm__("raceEntryBaseReady__Fv");
    virtual int add(RaceEntryCar *entry);
    virtual void onNoop() __asm__("raceEntryBaseNoop");
#else
    virtual ~RaceEntryBase();
    virtual RaceEntryCar *createEntry();
    virtual int accepts(RaceEntryCar *entry);
    virtual int add(RaceEntryCar *entry);
#endif
    unsigned int size() const { return count; }
    RaceEntryCar *at(unsigned int index) const { return entries[index]; }
    void clear();
    void sortByRank();
};

#endif
