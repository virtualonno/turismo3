#ifdef __GNUG__
#pragma implementation "race_entry_helpers.h"
#endif
#include <math.h>
#include <string.h>
#include "gt3/edition.h"
#include "core/camera/camera_battle_watcher.h"
#include "core/camera/shot_bank.h"
#include "core/garage/car_color_database.h"
#include "core/race/race_entry_helpers.h"
#include "core/race/car_physics.h"
#include "core/race/car_sound.h"
#include "core/race/dated_entry.h"
#include "core/race/map_car.h"
#include "core/race/r5900_math.h"
#include "core/race/race_entry.h"
#include "core/system/audio_rpc.h"
#include "core/system/clock_words.h"
#include "core/system/virtual_slot.h"
#include "game/EngineSound.h"
#include "race_allocation.h"
#include "scene_grid.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include "core/system/rtti_runtime.h"

struct EntryParts;
struct EngineSoundBank;
struct CarEquipmentState;

extern void resetEntryActivity(void *ptr);
extern void configureEngineSoundBank(EngineSoundBank *bank, int number, int exhaust);
extern int carBestLapTime(unsigned int car);
extern int entryEngineValue(EntryParts *car);
extern int exhaustVariant(EntryParts *car);
extern void buildEntryProfile(unsigned long carId, char *profile, int variant);
extern void copyEquipment(CarEquipmentState *dest, const CarEquipmentState *source);
extern const char *RaceMsgTranslations[2];

extern "C" {
char *constructCarEquipments(void *);
void destroyCarEquipments(void *equipments, int flags);
void resetRecordActivity__12RaceEntryCar(void *);
void notifyEntryActivityNoop(void *);
void notifyActiveEntryNoop(void *);
void *callIdentityCarModelPtr(void *) __asm__("identityCarModelPtr");
void *getRoot__Q29gt2k_menu10RenderBase(void *);
void pglLoadIdentity();
void pglMatrixMode(int mode);
float surfaceResponse(int row, int column);
void projectParticle(float *out, const float *in);
void raceUnitHook(CarPhysics *, int, float, float, float *, float *);
void clear__13RaceEntryBase(void *);
void releaseEntry(void *, unsigned);
void *carEquipmentsTypeInfo() __asm__("__tf13CarEquipments");
extern int __ti13CarEquipments[4];
}

float frontSpeedForce(CarPhysics *car, short *out);
float rearSpeedForce(CarPhysics *car, float *out);
float gearSpeedForce(CarPhysics *car, float *scale);
float readCarSpeed(CarPhysics *car, float *scale, int *gear, int *direction);
void scaleWheelSpeedForce(CarPhysics *car, int wheel, float x, float y, float *outX, float *outY);
void interpolateContact(const MapCar *car, float *out, int i, float t);

void setRaceEntryComment(unsigned int entry, const char *comment) __asm__("setRaceEntryComment__FUiUl");

struct RaceEntryInformationLayout {
    unsigned char base[476];
    const void *vtable;
    unsigned char tail[8];
    int state;
};

struct RaceEntryCarLayout {
    unsigned char entryBody[8512];
    const VirtualSlot *dispatch;
};

struct EntryListLayout {
    unsigned char listFields[28];
    const VirtualSlot *dispatch;
};

struct RaceEntryBaseView {
    unsigned int count;
    unsigned int capacity;
    RaceEntryCar **entries;
    RaceEntryCar *first;
    RaceEntryCar *last;
    RaceEntryCar *leader;
    RaceEntryCar *trailer;
};

struct RaceEntrySectorTimesView {
    unsigned int sector[4];
    unsigned int lap;
};

struct RaceEntryActivityBufferHeader {
    unsigned int header;
    unsigned int value;
};

struct RaceEntryCarView {
    int status;
    RaceEntryCar *previous;
    RaceEntryCar *next;
    RaceEntryCar *previousRank;
    RaceEntryCar *nextRank;
    int index;
    RaceCarPhysics *car;
    unsigned int reserved;
    unsigned char spec[0x210 - 0x20];
    unsigned char lapTime[0x11c8 - 0x210];
    RaceEntrySectorTimesView bestSectors;
    RaceEntrySectorTimesView sectors;
    unsigned int bestLap;
    unsigned int totalTime;
    RaceEntryActivityBufferHeader *activityBuffer;
    unsigned char activityModel[0x18bc - 0x11fc];
    int activityEnabled;
    int soundChanged;
    unsigned char sound[0x20dc - 0x18c4];
    unsigned int ghost;
    unsigned char gridFlags[0x2100 - 0x20e0];
    float topSpeed;
    EntryGridData gridSettings;
    char comment[20];
    EntryDate date;
};

struct RaceEntryActivityView {
    unsigned char base[6332];
    int active;
};

struct RaceEntryPlayerSlotView {
    unsigned char base[8];
    int slot;
};

// Four floats that assign as a whole. g++ copies the array one word at a time, as long as
// the source is not const.
struct HomogeneousPoint {
    float values[4];

    operator float *() { return values; }
    float &operator[](int axis) { return values[axis]; }
    HomogeneousPoint &operator=(HomogeneousPoint &other) {
        values = other.values;
        return *this;
    }
};

// Where a sound comes from. That this wraps the point is read from the register numbers
// its copies take: they order the spill slots of updateRaceEntrySound.
struct SoundPoint {
    HomogeneousPoint point;

    operator float *() { return point; }
    float &operator[](int axis) { return point[axis]; }
};

// One frame of a car's sound sources around the listener, as CarSound::update reads it.
struct CarSoundFrame {
    struct FrameChannel {
        SoundPoint position;
        float volume, pitch, rpm;
    };
    struct FrameEffect {
        SoundPoint position;
        float volume, pitch;
    };

    int followed;
    SoundPoint position;
    float volume;
    FrameChannel channels[3];
    FrameEffect effects[32];
    float oneShots[4];
};

extern "C" void update__8CarSoundPC13CarSoundInput(CarSound *, const CarSoundFrame *);

struct ListenerView {
    const VirtualSlot *vtable;
    void applyView() {
        reinterpret_cast<void (*)(void *)>(vtable[3].function)(
            reinterpret_cast<char *>(this) + vtable[3].adjust);
    }
    float eyeX() {
        return reinterpret_cast<float (*)(void *)>(vtable[4].function)(
            reinterpret_cast<char *>(this) + vtable[4].adjust);
    }
    float eyeY() {
        return reinterpret_cast<float (*)(void *)>(vtable[5].function)(
            reinterpret_cast<char *>(this) + vtable[5].adjust);
    }
    float eyeZ() {
        return reinterpret_cast<float (*)(void *)>(vtable[6].function)(
            reinterpret_cast<char *>(this) + vtable[6].adjust);
    }
    int viewMode() {
        return reinterpret_cast<int (*)(void *)>(vtable[15].function)(
            reinterpret_cast<char *>(this) + vtable[15].adjust);
    }
};

struct SoundingEntry {
    int status;
    void *neighbours[4];
    int index;
    CarPhysics *car;
    unsigned char state[0x18c4 - 28];
    CarSound sound;
};

struct EngineSoundState {
    unsigned char reserved[1168];
    short rpm;
    unsigned char engineState[1250 - 1170];
    unsigned short turboSpeed;
    unsigned char exhaustLevel, intakeLevel, turboLevel;
    float backfire;
};

struct EntryEquipment {
    unsigned char state[488];
    int changed;
    int reserved;

    EntryEquipment &operator=(const EntryEquipment &other) {
        copyEquipment(reinterpret_cast<CarEquipmentState *>(this),
                      reinterpret_cast<const CarEquipmentState *>(&other));
        changed = other.changed;
        return *this;
    }
};

enum GridFlag { GridFlagClear, GridFlagSet };

struct EntryRecord {
    unsigned char links[32];
    EntryEquipment equipment;
    RaceLapTime lapTime;
    unsigned char sectors[4600 - 4552];
    EntryActivity activity;
    int recordReserved;
    const EntryActivity *pendingActivity;
    int activityEnabled;
    int soundChanged;
    CarSound sound;
    unsigned char soundData[8416 - 6340 - sizeof(CarSound)];
    int gridSlot;
    GridFlag gridFlag;
    GridFlag gridOption;
    int gridValue;
    GridFlag startFlag;
    GridFlag finishFlag;
    unsigned char ghostData[8452 - 8440];
    EntryGridData gridSettings;
};

struct RaceEntryInformationDispatchBlock {
    VirtualSlot slots[2];
    char rttiRaceEntryBase[16];
    char rttiRaceEntryCar[16];
    char rttiRaceEntryInformation[24];
};

struct RttiBaseInfo {
    void *typeInfo;
    unsigned int accessOffset;
};

__asm__(".comm __ti12RaceEntryCar,8,8\n.comm __ti13RaceEntryBase,8,8");

__asm__(".comm __ti20RaceEntryInformation,16,16");

extern "C" {
extern int __ti12RaceEntryCar[2];
extern int __ti13RaceEntryBase[2];
extern int __ti20RaceEntryInformation[4];
}

extern const RttiBaseInfo raceEntryInformationBases[];

static SoundPoint atListener = { { 0.0f, 0.0f, 0.0f, 1.0f } };

extern const VirtualSlot raceEntryBaseDispatch[] __asm__("_vt$13RaceEntryBase");
extern const VirtualSlot raceEntryCarDispatch[] __asm__("_vt$12RaceEntryCar");
extern const RaceEntryInformationDispatchBlock RaceEntryInformationDispatch;

extern "C" {

RaceEntryInformationLayout *constructRaceEntryInformation(RaceEntryInformationLayout *entry) {
    constructCarEquipments(entry);
    entry->state = 0;
    entry->vtable = &RaceEntryInformationDispatch;
    return entry;
}

void destroyRaceEntryInformation(RaceEntryInformationLayout *entry, int flags) __asm__("_$_20RaceEntryInformation");

void destroyRaceEntryInformation(RaceEntryInformationLayout *entry, int flags) {
    entry->vtable = &RaceEntryInformationDispatch;
    destroyCarEquipments(entry, flags);
}

}

DEFINE_RACE_ALLOCATION(RaceEntryCar)

RaceEntryCar::RaceEntryCar() {
    status = 0;
    previous = 0;
    next = 0;
    car = 0;
    ghost = 0;
    pendingActivity = 0;
    soundChanged = 0;
    gridPosition = 0;
    automatic = 0;
    assistance = 0;
    grade = 0;
    option = 0;
    championshipPoints = 0;
    topSpeed = 0.0f;
    index = -1;
    totalTime = NoRaceTime;
    activityEnabled = 1;
    ghostOption = 1;
    human = 1;
    strcpy(comment, RaceMsgTranslations[0]);
    stampRaceEntry(reinterpret_cast<DatedEntry *>(this), 0);
}

extern "C" void destroyRaceEntryCar(char *entry, int flags) {
    reinterpret_cast<RaceEntryCarLayout *>(entry)->dispatch = raceEntryCarDispatch;
    resetRecordActivity__12RaceEntryCar(entry);
    reinterpret_cast<EntrySound *>(entry + 6340)->EntrySound::~EntrySound();
    reinterpret_cast<EntryActivity *>(entry + 4600)->EntryActivity::~EntryActivity();
    reinterpret_cast<RaceLapTime *>(entry + 528)->RaceLapTime::~RaceLapTime();
    destroyRaceEntryInformation(reinterpret_cast<RaceEntryInformationLayout *>(entry + 32), 2);
    if (flags & 1)
        RaceEntryCar::operator delete(entry, 8520);
}

void RaceEntryCar::resetRecordActivity() {
    resetEntryActivity(&activity);
    unsigned char *raw = reinterpret_cast<unsigned char *>(this);
    *reinterpret_cast<int *>(raw + 0x18b8) = 0;
    *reinterpret_cast<int *>(raw + 0x18c0) = 0;
}

void raceEntryUpdateModel(RaceEntryCar *entry) {
    unsigned char *raw = reinterpret_cast<unsigned char *>(entry);
    *reinterpret_cast<int *>(raw + 0x11f4) = carBestLapTime(reinterpret_cast<unsigned int>(*reinterpret_cast<void **>(raw + 0x18)));
}

void RaceEntryCar::refreshColorIndex() {
    EntryCarSpec *car = &spec;
    int index = g_carColorDatabase.findColorIndex(car->carId(), car->color);
    activity.colorIndex = index < 0 ? 0 : index;
}

// The copy can borrow its source's activity instead of duplicating it; its
// equipment and sound are marked changed so the next refresh rebuilds them.
void copyRaceEntry(EntryRecord *dest, const EntryRecord *source, int shareActivity) {
    EntryEquipment &equipment = (dest->equipment = source->equipment);
    dest->lapTime = source->lapTime;
    equipment.changed = 1;
    dest->gridFlag = source->gridFlag;
    dest->gridSlot = source->gridSlot;
    dest->gridOption = source->gridOption;
    dest->gridValue = source->gridValue;
    dest->startFlag = source->startFlag;
    dest->finishFlag = source->finishFlag;
    // Europe v2.00 also copies the 32-byte grid settings block.
#if GT3_REPLAY_FULL_CAR_SETTINGS
    dest->gridSettings = source->gridSettings;
#endif
    if (!shareActivity)
        dest->activity = source->activity;
    else
        dest->pendingActivity = &source->activity;
    dest->sound = source->sound;
    dest->soundChanged = 1;
}

long RaceEntryCar::activatePendingActivity() {
    if (!pendingActivity)
        return 0;
    activity = *pendingActivity;
    pendingActivity = 0;
    activityEnabled = 1;
    return 1;
}

void RaceEntryCar::configureActivity(int variant) {
    char profile[256];
    buildEntryProfile(spec.carId(), profile, variant);
    activity.configure(profile);
}

void RaceEntryCar::applyActivitySettings() {
    int settings[2];
    settings[0] = spec.firstSetting();
    settings[1] = spec.secondSetting();
    int mode = spec.settingMode();
    activity.applySettings(settings, mode);
}

void RaceEntryCar::applyActivityDefault() {
    if (!spec.hasOverride())
        activity.applyDefault(spec.defaultSetting());
}

void raceEntryPrepareSound(RaceEntryCar *entry) {
    unsigned char *raw = reinterpret_cast<unsigned char *>(entry);
    EngineSoundBank *bank = reinterpret_cast<EngineSoundBank *>(raw + 0x18c4);
    bank->reserveSamples();
    if (*reinterpret_cast<int *>(raw + 0x18c0) == 0) {
        EntryParts *parts = reinterpret_cast<EntryParts *>(raw + 0x20);
        int eng = entryEngineValue(parts);
        int exh = exhaustVariant(parts);
        configureEngineSoundBank(bank, eng, exh);
        *reinterpret_cast<int *>(raw + 0x18c0) = 1;
    }
}

void RaceEntryCar::resetActivity() {
    activity.resetActivity();
}

void RaceEntryCar::advanceActivity(float delta) {
    if (activityEnabled)
        activity.advanceActivity(delta);
}

extern "C" void notifyEntryActivity(char *entry) {
    notifyEntryActivityNoop(entry + 4600);
}

void RaceEntryCar::sampleChannel(int channel, float delta) {
    if (activityEnabled)
        activity.sampleChannel(channel, delta);
}

void RaceEntryCar::sampleTrigger(float delta) {
    if (activityEnabled)
        activity.sampleTrigger(delta);
}

void RaceEntryCar::sampleState(float delta) {
    if (activityEnabled)
        activity.sampleState(delta);
}

void RaceEntryCar::enableSample(float delta) {
    if (activityEnabled)
        activity.enableSample(delta, 1);
}

void RaceEntryCar::sampleMode(int mode, int count, float value, float delta) {
    if (activityEnabled)
        activity.sampleMode(mode, value, delta, count);
}

void RaceEntryCar::sampleValue(float value, float delta) {
    if (activityEnabled)
        activity.sampleValue(value, delta);
}

extern "C" void notifyActiveEntry(char *entry, float) {
    if (((RaceEntryActivityView *)entry)->active)
        notifyActiveEntryNoop(entry + 4600);
}

void RaceEntryCar::updateActivity() {
    if (activityEnabled)
        activity.updateActivity();
}

void RaceEntryCar::beginFrame(void *frame, float delta) {
    if (activityEnabled)
        activity.beginFrame(frame, delta);
}

void RaceEntryCar::processFrame(void *frame, float delta) {
    if (activityEnabled)
        activity.processFrame(frame, delta);
}

void RaceEntryCar::finishFrame(void *frame, float delta) {
    if (activityEnabled)
        activity.finishFrame(frame, delta);
}

// How loud a source is for the present view. The helper is inferred from the same register numbers.
static inline float responseLevel(int response, int column) {
    return surfaceResponse(response, column);
}

// Places the car's engine, exhaust and tyre sounds around the current view, with the
// doppler shift between them, and plays the frame.
extern "C" void updateRaceEntrySound(SoundingEntry *entry, ShotBank *bank, int muteGears) {
    // A split-screen placement that is never switched on. The original still tests the
    // split after each projection and does the same work either way, which is what a
    // guarded copy leaves behind. The guard and what it did to the point are inferred.
    int splitPlacement = 0;
    int split = bank->previous > 1;
    int index;
    if (split && (index = entry->index) < bank->previous) {
        pglMatrixMode(0);
        pglLoadIdentity();
        int channel = index;
        if (channel != bank->channels[channel].selection.first) {
            if (channel == bank->channels[0].selection.first)
                channel = 0;
            else if (channel == bank->channels[1].selection.first)
                channel = 1;
        }
        bank->setCurrent(channel);
        reinterpret_cast<ListenerView *>(bank)->applyView();
    }

    CarPhysics *car = entry->car;
    MapCar *body = reinterpret_cast<MapCar *>(car);
    CarSound *sound = &entry->sound;
    const EngineSoundState *engine =
        reinterpret_cast<const EngineSoundState *>(reinterpret_cast<char *>(car) + 3972);
    float x = body->positionX(0.0f);
    float y = body->positionY(0.0f);
    float z = body->positionZ(0.0f);

    CarSoundFrame frame;
    SoundPoint position;
    position[0] = x;
    position[1] = y;
    position[2] = z;
    position[3] = 1.0f;
    projectParticle(position, position);
    if (split && splitPlacement) {
        position = atListener;
        position[0] = position[1] = position[2] = 0.0f;
    }
    frame.position = position;
    frame.followed = bank->targets(reinterpret_cast<int>(entry));

    float doppler = 1.0f;
    ShotView *view = bank->channels[bank->current].view;
    if (view->tracking) {
        ListenerView *listener = reinterpret_cast<ListenerView *>(bank);
        float eyeX = listener->eyeX();
        float dx = x - eyeX;
        float eyeY = listener->eyeY();
        float dy = y - eyeY;
        float eyeZ = listener->eyeZ();
        float dz = z - eyeZ;
        float distance = eeSqrtf(dx * dx + dy * dy + dz * dz);
        if (distance == 0.0f)
            distance = 1.0f;
        dx /= distance;
        dy /= distance;
        dz /= distance;
        const ShotView *eye = bank->channels[bank->current].view;
        float listenerSpeed = dx * (eyeX - eye->vectors[1].x) + dy * (eyeY - eye->vectors[1].y)
                            + dz * (eyeZ - eye->vectors[1].z);
        float movedX = x - body->currentX();
        float movedY = y - body->currentY();
        float movedZ = z - body->currentZ();
        float sourceSpeed = dx * movedX + dy * movedY + dz * movedZ;
        const float soundSpeed = 331.45f / raceFramesPerSecond; // metres in a frame
        doppler = (listenerSpeed + soundSpeed) / (sourceSpeed + soundSpeed);
    } else {
        sound->stop();
        sound->start();
    }
    frame.volume = 1.0f;

    int response = 4;
    switch (reinterpret_cast<ListenerView *>(bank)->viewMode()) {
    case 0:
        response = 1;
        if (frame.followed) {
            response = 0;
            position = atListener;
        }
        break;
    case 1:
        response = 2;
        if (!frame.followed)
            response = 3;
        break;
    }

    float pitch = 0.0f;
    short rpm = 2500;
    CarSoundFrame::FrameChannel *exhaust = &frame.channels[0];
    CarSoundFrame::FrameChannel *intake = &frame.channels[1];
    CarSoundFrame::FrameChannel *front = &frame.channels[2];
    CarSoundFrame::FrameEffect *gears = &frame.effects[0];
    CarSoundFrame::FrameEffect *turbo = &frame.effects[1];
    CarSoundFrame::FrameEffect *rear = &frame.effects[2];
    CarSoundFrame::FrameEffect *silent = &frame.effects[3];
    float exhaustResponse = responseLevel(response, 0);
    exhaust->position = position;
    exhaust->volume = exhaustResponse * engine->exhaustLevel * 0.015625f;
    exhaust->pitch = doppler;
    exhaust->rpm = engine->rpm;
    float intakeResponse = responseLevel(response, 1);
    intake->position = position;
    intake->volume = intakeResponse * engine->intakeLevel * 0.015625f;
    intake->pitch = doppler;
    intake->rpm = engine->rpm;
    float gearResponse = responseLevel(response, 4);
    gears->position = position;
    gears->volume = gearResponse * gearSpeedForce(car, &pitch);
    gears->pitch = doppler * pitch;
    float turboResponse = responseLevel(response, 2);
    turbo->position = position;
    turbo->volume = turboResponse * engine->turboLevel * 0.0078125f;
    turbo->pitch = engine->turboSpeed / 6144.0f;
    float rearResponse = responseLevel(response, 7);
    rear->position = position;
    rear->volume = rearResponse * rearSpeedForce(car, &pitch);
    rear->pitch = doppler * pitch;
    float frontResponse = responseLevel(response, 8);
    front->position = position;
    front->volume = frontResponse * frontSpeedForce(car, &rpm);
    front->pitch = doppler;
    front->rpm = (unsigned short)rpm;
    silent->position = position;
    silent->volume = 0.0f;
    silent->pitch = doppler;

    frame.oneShots[0] = responseLevel(response, 3) * engine->backfire;
    float level = responseLevel(response, 5);
    frame.oneShots[1] = 0.0f;
    frame.oneShots[2] = 0.0f;
    frame.oneShots[3] = 0.0f;
    if (frame.followed && !muteGears) {
        float scale;
        int gear, direction;
        level *= readCarSpeed(car, &scale, &gear, &direction);
        switch (gear) {
        case 0: frame.oneShots[1] = level; break;
        case 1: frame.oneShots[2] = level; break;
        case 2: frame.oneShots[3] = level; break;
        }
    }

    float rolling = responseLevel(response, 12);
    float skid = responseLevel(response, 11);
    float kerb = responseLevel(response, 14);
    float gravel = responseLevel(response, 6);
    float grass = responseLevel(response, 13);
    float squeal = responseLevel(response, 9);
    float wet = responseLevel(response, 10);
    for (int wheel = 0; wheel < 4; ++wheel) {
        int first = wheel * 7 + 4;
        CarSoundFrame::FrameEffect *rollingTyre = &frame.effects[first];
        CarSoundFrame::FrameEffect *skiddingTyre = &frame.effects[first + 1];
        CarSoundFrame::FrameEffect *kerbTyre = &frame.effects[first + 2];
        CarSoundFrame::FrameEffect *gravelTyre = &frame.effects[first + 3];
        CarSoundFrame::FrameEffect *grassTyre = &frame.effects[first + 4];
        CarSoundFrame::FrameEffect *squealingTyre = &frame.effects[first + 5];
        CarSoundFrame::FrameEffect *wetTyre = &frame.effects[first + 6];
        interpolateContact(body, position, wheel, 0.0f);
        position[3] = 1.0f;
        projectParticle(position, position);
        if (split && splitPlacement) {
            position = atListener;
            position[0] = position[1] = position[2] = 0.0f;
        }
        rollingTyre->position = position;
        rollingTyre->volume = 0.0f;
        rollingTyre->pitch = doppler;
        skiddingTyre->position = position;
        skiddingTyre->volume = 0.0f;
        skiddingTyre->pitch = doppler;
        kerbTyre->position = position;
        kerbTyre->volume = 0.0f;
        kerbTyre->pitch = doppler;
        gravelTyre->position = position;
        gravelTyre->volume = 0.0f;
        gravelTyre->pitch = doppler;
        grassTyre->position = position;
        grassTyre->volume = 0.0f;
        grassTyre->pitch = doppler;
        squealingTyre->position = position;
        squealingTyre->volume = 0.0f;
        squealingTyre->pitch = doppler;
        wetTyre->position = position;
        wetTyre->volume = 0.0f;
        wetTyre->pitch = doppler;
        car->scaleSurface0Or7To9(wheel, skid, doppler, &skiddingTyre->volume, &skiddingTyre->pitch);
        scaleWheelSpeedForce(car, wheel, squeal, doppler, &squealingTyre->volume, &squealingTyre->pitch);
        car->scaleSurface6Or12Or14(wheel, wet, doppler, &wetTyre->volume, &wetTyre->pitch);
        car->scaleSurface5(wheel, kerb, doppler, &kerbTyre->volume, &kerbTyre->pitch);
        raceUnitHook(car, wheel, rolling, doppler, &rollingTyre->volume, &rollingTyre->pitch);
        car->scaleSurface1Or13(wheel, gravel, doppler, &gravelTyre->volume, &gravelTyre->pitch);
        car->scaleSurface2To4(wheel, grass, doppler, &grassTyre->volume, &grassTyre->pitch);
    }
    update__8CarSoundPC13CarSoundInput(sound, &frame);
}

void raceEntrySetSectorTime(RaceEntryCar *entry, int index, unsigned int time) {
    unsigned char *raw = reinterpret_cast<unsigned char *>(entry);
    unsigned int *sectors = reinterpret_cast<unsigned int *>(raw + 0x11dc);
    struct SectorArray { unsigned int times[4]; };
    reinterpret_cast<SectorArray *>(sectors)->times[index] = time;
    reinterpret_cast<SectorTimes *>(sectors)->sectorDifference(*reinterpret_cast<SectorTimes *>(raw + 0x11c8), index);
}

int raceEntryFinishLap(RaceEntryCar *entry, unsigned int time, int updateBest) {
    unsigned char *raw = reinterpret_cast<unsigned char *>(entry);
    SectorTimes *current = reinterpret_cast<SectorTimes *>(raw + 0x11dc);
    SectorTimes *best = reinterpret_cast<SectorTimes *>(raw + 0x11c8);
    reinterpret_cast<unsigned int *>(current)[4] = time;
    int improved = current->lapDifference(*best);
    if (updateBest) {
        best->update(*current);
    }
    return improved;
}

void RaceEntryCar::setLapTime(unsigned int time) {
    lapTime.reset(0);
    lapTime.addLap(time);
}

void setRaceEntryComment(unsigned int entry, const char *comment) {
    strcpy(reinterpret_cast<RaceEntryCarView *>(entry)->comment, comment);
}

static inline int decodeBCD(int value) {
    return (value & 15) + (value >> 4) * 10;
}

void stampRaceEntry(DatedEntry *entry, const EntryDate *source) {
    CdClock clock;
    EntryDate date;
    if (!source) {
        gameClock::readGmtClock(&clock);
        date.reserved = 0;
        date.second = decodeBCD(clock.second);
        date.minute = decodeBCD(clock.minute);
        date.hour = decodeBCD(clock.hour);
        date.day = decodeBCD(clock.day);
        date.month = decodeBCD(clock.month);
        date.year = 2000 + decodeBCD(clock.year);
        source = &date;
    }
    entry->date = *source;
}

void *allocateEntry(unsigned int size) {
    return raceHeapStorage.allocate(size, 16);
}

extern "C" void releaseEntry(void *ptr, unsigned int) {
    raceHeapStorage.free(ptr);
}

RaceEntryBase::RaceEntryBase()
    : count(0), capacity(0), entries(0), first(0), last(0) {}

extern "C" void destroyRaceEntryBase(char *entry, int flags) {
    reinterpret_cast<EntryListLayout *>(entry)->dispatch = raceEntryBaseDispatch;
    clear__13RaceEntryBase(entry);
    if (flags & 1)
        releaseEntry(entry, 32);
}

void RaceEntryBase::clear() {
    if (entries) {
        for (unsigned int i = 0; i < count; ++i)
            delete entries[i];
    }
    count = 0;
}

int RaceEntryBase::add(RaceEntryCar *entry) {
    if (!accepts(entry))
        return -1;
    entry->index = count;
    entries[entry->index] = entry;
    return count++;
}

unsigned long raceEntryBaseReady(void) {
    return 1;
}

RaceEntryCar *RaceEntryBase::createEntry() {
    return new RaceEntryCar();
}

extern "C" void raceEntryBaseNoop(void) {
}

void SceneGrid::sortByDistance(float x, float y, float z) {
    last = first = 0;
    for (unsigned int i = 0; i < count; ++i) {
        SceneEntry *entry = reinterpret_cast<SceneEntry *>(entries[i]);
        MapCar *car = reinterpret_cast<MapCar *>(entry->car);
        float dx = car->positionX(0.0f) - x;
        float dy = car->positionY(0.0f) - y;
        float dz = car->positionZ(0.0f) - z;
        float distance = eeSqrtf(dx * dx + dy * dy + dz * dz);
        entry->distance = distance;
        SceneEntry *previous = 0;
        SceneEntry *next = first;
        while (next) {
            if (distance < next->distance) break;
            previous = next;
            next = next->next;
        }
        if (previous) previous->next = entry;
        else first = entry;
        if (next) next->previous = entry;
        else last = entry;
        entry->previous = previous;
        entry->next = next;
    }
}

void RaceEntryBase::sortByRank() {
    leader = 0;
    trailer = 0;
    for (unsigned int i = 0; i < count; ++i) {
        RaceEntryCar *entry = entries[i];
        RaceEntryCar *before = 0;
        RaceEntryCar *after = leader;
        int rank = entry->car->rank;
        for (; after; after = after->nextRank) {
            if (rank < after->car->rank)
                break;
            before = after;
        }
        if (before)
            before->nextRank = entry;
        else
            leader = entry;
        if (after)
            after->previousRank = entry;
        else
            trailer = entry;
        entry->previousRank = before;
        entry->nextRank = after;
    }
}

unsigned long entryPtrTableAt(unsigned int list, unsigned int index) {
    return reinterpret_cast<int>(reinterpret_cast<const RaceEntryBaseView *>(list)->entries[index]);
}

unsigned long entryCarPtr(unsigned int list) {
    return reinterpret_cast<int>(reinterpret_cast<const RaceEntryBaseView *>(list)->trailer);
}

unsigned long entryWord20(unsigned int list) {
    return reinterpret_cast<int>(reinterpret_cast<const RaceEntryBaseView *>(list)->leader);
}

unsigned long entryWord16(unsigned int list) {
    return reinterpret_cast<int>(reinterpret_cast<const RaceEntryBaseView *>(list)->last);
}

unsigned long entryWord12(unsigned int list) {
    return reinterpret_cast<int>(reinterpret_cast<const RaceEntryBaseView *>(list)->first);
}

int readEntryWord(const int *w) { return *w; }

extern "C" {
void *__tf13RaceEntryBase() {
    if (!__ti13RaceEntryBase[0])
        __rtti_user(__ti13RaceEntryBase, RaceEntryInformationDispatch.rttiRaceEntryBase);
    return __ti13RaceEntryBase;
}
}

void RaceEntryCar::setGridData(const EntryGridData &settings) {
    gridSettings = settings;
}

void setEntryFloat2100(unsigned int entry, float topSpeed) {
    reinterpret_cast<RaceEntryCarView *>(entry)->topSpeed = topSpeed;
}

float entryFloat2100(unsigned int entry) {
    return reinterpret_cast<const RaceEntryCarView *>(entry)->topSpeed;
}

void RaceEntryCar::copyGridData(const EntryGridData *settings) {
    gridSettings = *settings;
}

unsigned long entryOffset2104(unsigned int entry) {
    return reinterpret_cast<int>(&reinterpret_cast<RaceEntryCarView *>(entry)->gridSettings);
}

unsigned long entryOffset2138(unsigned int entry) {
    return reinterpret_cast<int>(&reinterpret_cast<RaceEntryCarView *>(entry)->date);
}

unsigned long entryOffset2124(unsigned int entry) {
    return reinterpret_cast<int>(reinterpret_cast<RaceEntryCarView *>(entry)->comment);
}

void RaceEntryCar::setActivitySource(void *source) {
    activity.setActivitySource(source);
}

extern "C" void setEntryPlayerSlot(char *entry, int slot) {
    void *root = getRoot__Q29gt2k_menu10RenderBase(entry + 4600);
    char *player = (char *)callIdentityCarModelPtr(root);
    ((RaceEntryPlayerSlotView *)player)->slot = slot;
}

unsigned long entryWord20dc(unsigned int entry) {
    return static_cast<int>(reinterpret_cast<const RaceEntryCarView *>(entry)->ghost);
}

void setEntryWord20dc(unsigned int entry, unsigned int ghost) {
    reinterpret_cast<RaceEntryCarView *>(entry)->ghost = ghost;
}

void stopEntryCarSound(unsigned int entry) {
    reinterpret_cast<CarSound *>(reinterpret_cast<RaceEntryCarView *>(entry)->sound)->stop();
}

void startEntryCarSound(unsigned int entry) {
    reinterpret_cast<CarSound *>(reinterpret_cast<RaceEntryCarView *>(entry)->sound)->start();
}

unsigned long entryCarSound(unsigned int entry) {
    return reinterpret_cast<int>(reinterpret_cast<RaceEntryCarView *>(entry)->sound);
}

void setEntryActivityEnabled(unsigned int entry, unsigned int enabled) {
    reinterpret_cast<RaceEntryCarView *>(entry)->activityEnabled = enabled;
}

unsigned long entryActivityEnabled(unsigned int entry) {
    return reinterpret_cast<const RaceEntryCarView *>(entry)->activityEnabled;
}

unsigned long entryOffset11fc(unsigned int entry) {
    return reinterpret_cast<int>(reinterpret_cast<RaceEntryCarView *>(entry)->activityModel);
}

unsigned long entryPtr11f8Field4(unsigned int entry) {
    return static_cast<int>(reinterpret_cast<const RaceEntryCarView *>(entry)->activityBuffer->value);
}

unsigned long entryPtr11f8(unsigned int entry) {
    return reinterpret_cast<int>(&reinterpret_cast<RaceEntryCarView *>(entry)->activityBuffer);
}

void setEntryWord11f4(unsigned int entry, unsigned int totalTime) {
    reinterpret_cast<RaceEntryCarView *>(entry)->totalTime = totalTime;
}

unsigned long entryWord11f4(unsigned int entry) {
    return static_cast<int>(reinterpret_cast<const RaceEntryCarView *>(entry)->totalTime);
}

unsigned long entrySectors11c8(unsigned int entry) {
    return reinterpret_cast<int>(&reinterpret_cast<RaceEntryCarView *>(entry)->bestSectors);
}

unsigned long entrySectors11dc(unsigned int entry) {
    return reinterpret_cast<int>(&reinterpret_cast<RaceEntryCarView *>(entry)->sectors);
}

unsigned long entryWord11ec(unsigned int entry) {
    return static_cast<int>(reinterpret_cast<const RaceEntryCarView *>(entry)->sectors.lap);
}

unsigned long entrySector11dcAt(unsigned int entry, unsigned int sector) {
    return static_cast<int>(reinterpret_cast<const RaceEntryCarView *>(entry)->sectors.sector[sector]);
}

unsigned long entryWord11d8(unsigned int entry) {
    return static_cast<int>(reinterpret_cast<const RaceEntryCarView *>(entry)->bestSectors.lap);
}

unsigned long entrySector11c8At(unsigned int entry, unsigned int sector) {
    return static_cast<int>(reinterpret_cast<const RaceEntryCarView *>(entry)->bestSectors.sector[sector]);
}

unsigned long entryOffset11f0(unsigned int entry) {
    return reinterpret_cast<int>(&reinterpret_cast<RaceEntryCarView *>(entry)->bestLap);
}

unsigned long entryLapTime(unsigned int entry) {
    return reinterpret_cast<int>(reinterpret_cast<RaceEntryCarView *>(entry)->lapTime);
}

void entrySpecLabel(unsigned int entry) {
    reinterpret_cast<const EntryCarSpec *>(reinterpret_cast<const RaceEntryCarView *>(entry)->spec)->specLabel();
}

const char *RaceEntryCar::modelId() const {
    return spec.modelId();
}

unsigned long RaceEntryCar::carId() const {
    return spec.carId();
}

unsigned long entryEquipment(unsigned int entry) {
    return reinterpret_cast<int>(reinterpret_cast<RaceEntryCarView *>(entry)->spec);
}

int RaceEntryCar::setCarId(unsigned long value) {
    return spec.setCarId(value);
}

int RaceEntryCar::hasCar() const {
    return car != 0;
}

RaceCarPhysics *RaceEntryCar::automobile() const {
    return car;
}

void RaceEntryCar::setAutomobile(RaceCarPhysics *value) {
    car = value;
    activity.recordCar = value;
}

static inline RaceEntryCar *entryAt(unsigned int address) {
    return reinterpret_cast<RaceEntryCar *>(address);
}

int raceEntryCarPoints(unsigned int entry) {
    return entryAt(entry)->points();
}

void raceEntryCarSetPoints(unsigned int entry, unsigned int value) {
    entryAt(entry)->setPoints(value);
}

int raceEntryCarThirdOption(unsigned int entry) {
    return entryAt(entry)->thirdOption();
}

void raceEntryCarSetThirdOption(unsigned int entry, unsigned int value) {
    entryAt(entry)->setThirdOption(value);
}

int raceEntryCarIsHuman(unsigned int entry) {
    return entryAt(entry)->isHuman();
}

void raceEntryCarSetHuman(unsigned int entry, unsigned long value) {
    entryAt(entry)->setHuman(value);
}

int raceEntryCarHasGhostOption(unsigned int entry) {
    return entryAt(entry)->hasGhostOption();
}

void raceEntryCarSetGhostOption(unsigned int entry, unsigned int value) {
    entryAt(entry)->setGhostOption(value);
}

int raceEntryCarTireGrade(unsigned int entry) {
    return entryAt(entry)->tireGrade();
}

void raceEntryCarSetTireGrade(unsigned int entry, unsigned int value) {
    entryAt(entry)->setTireGrade(value);
}

int raceEntryCarIsAssisted(unsigned int entry) {
    return entryAt(entry)->isAssisted();
}

void raceEntryCarSetAssisted(unsigned int entry, unsigned int value) {
    entryAt(entry)->setAssisted(value);
}

int raceEntryCarIsAutomatic(unsigned int entry) {
    return entryAt(entry)->isAutomatic();
}

void raceEntryCarSetAutomatic(unsigned int entry, unsigned int value) {
    entryAt(entry)->setAutomatic(value);
}

int raceEntryCarActivityColor(unsigned int entry) {
    return entryAt(entry)->activityColor();
}

// Sets the paint colour the entry's car model is drawn in, as refreshColorIndex does from the car's spec.
void RaceEntryCar::setActivityColor(int index) { activity.colorIndex = index; }

int RaceEntryCar::gridSlot() const {
    return gridPosition;
}

void RaceEntryCar::setGridSlot(int slot) {
    gridPosition = slot;
}

int RaceEntryCar::entryIndex() const {
    return index;
}

void RaceEntryCar::setEntryIndex(int value) {
    index = value;
}

RaceEntryCar *RaceEntryCar::nextInRank() const {
    return nextRank;
}

RaceEntryCar *RaceEntryCar::previousInRank() const {
    return previousRank;
}

RaceEntryCar *RaceEntryCar::nextEntry() const {
    return next;
}

RaceEntryCar *RaceEntryCar::previousEntry() const {
    return previous;
}

extern "C" {
void *__tf12RaceEntryCar() {
    if (!__ti12RaceEntryCar[0])
        __rtti_user(__ti12RaceEntryCar, RaceEntryInformationDispatch.rttiRaceEntryCar);
    return __ti12RaceEntryCar;
}
}

int raceCarEntryWord488(unsigned int info) {
    return reinterpret_cast<const RaceEntryInformationLayout *>(info)->state;
}

void raceEntrySetGridFlag(RaceEntryCar *entry, int value) {
    reinterpret_cast<RaceEntryInformationLayout *>(entry)->state = value;
}

extern "C" {
void *__tf20RaceEntryInformation() {
    if (!__ti20RaceEntryInformation[0]) {
        carEquipmentsTypeInfo();
        __rtti_class(__ti20RaceEntryInformation, RaceEntryInformationDispatch.rttiRaceEntryInformation,
                     raceEntryInformationBases, 1);
    }
    return __ti20RaceEntryInformation;
}

const RttiBaseInfo raceEntryInformationBases[1] = {
    { __ti13CarEquipments, 0x40000000U },
};

void slot___tf13RaceEntryBase() __asm__("__tf13RaceEntryBase");
void slot_destroyRaceEntryBase() __asm__("destroyRaceEntryBase");
void slot_createEntry__13RaceEntryBase() __asm__("createEntry__13RaceEntryBase");
void slot_raceEntryBaseStub() __asm__("raceEntryBaseReady__Fv");
void slot_add__13RaceEntryBaseP12RaceEntryCar() __asm__("add__13RaceEntryBaseP12RaceEntryCar");
void slot_raceEntryBaseNoop() __asm__("raceEntryBaseNoop");
void slot___tf12RaceEntryCar() __asm__("__tf12RaceEntryCar");
void slot_destroyRaceEntryCar() __asm__("destroyRaceEntryCar");
void slot___tf20RaceEntryInformation() __asm__("__tf20RaceEntryInformation");
void slot_destroyRaceEntryInformation() __asm__("_$_20RaceEntryInformation");
}

extern const VirtualSlot raceEntryBaseDispatch[] = {
    VIRTUAL_SLOT(__tf13RaceEntryBase),
    VIRTUAL_SLOT(destroyRaceEntryBase),
    VIRTUAL_SLOT(createEntry__13RaceEntryBase),
    VIRTUAL_SLOT(raceEntryBaseStub),
    VIRTUAL_SLOT(add__13RaceEntryBaseP12RaceEntryCar),
    VIRTUAL_SLOT(raceEntryBaseNoop),
};

extern const VirtualSlot raceEntryCarDispatch[] = {
    VIRTUAL_SLOT(__tf12RaceEntryCar),
    VIRTUAL_SLOT(destroyRaceEntryCar),
};

extern const RaceEntryInformationDispatchBlock RaceEntryInformationDispatch __attribute__((aligned(8))) = {
    {
        { (short)0xfe30, 0, slot___tf20RaceEntryInformation },
        { (short)0xfe30, 0, slot_destroyRaceEntryInformation },
    },
    "13RaceEntryBase",
    "12RaceEntryCar",
    "20RaceEntryInformation",
};
