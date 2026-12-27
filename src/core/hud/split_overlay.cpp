#include <new>
#include "core/hud/display_bank.h"
#include "core/hud/race_message_clear.h"
#include "core/hud/split_display.h"
#include "core/graphics/surface.h"
#include "core/system/virtual_slot.h"
#include "gt3/edition_manifest.h"
#include "core/system/rtti_runtime.h"

struct DisplayHeader;
void constructRaceDisplay(DisplayHeader *) __asm__("__11RaceDisplay");

extern "C" {
void slot___tf16RaceSplitDisplay() __asm__("__tf16RaceSplitDisplay");
void slot_race_split_display_initialize__FPviii() __asm__("race_split_display_initialize__FPviii");
void slot_race_split_display_finalize__FPv() __asm__("race_split_display_finalize__FPv");
void slot_race_split_display_advance__FPv() __asm__("race_split_display_advance__FPv");
void slot_race_split_display_draw__FPvi() __asm__("race_split_display_draw__FPvi");
void slot_race_split_display_set_driven__FPvi() __asm__("race_split_display_set_driven__FPvi");
void slot_race_split_display_is_driven__FPv() __asm__("race_split_display_is_driven__FPv");
void slot_race_split_display_set_race__FPvi() __asm__("race_split_display_set_race__FPvi");
void slot_race_split_display_set_current_car__FPvi() __asm__("race_split_display_set_current_car__FPvi");
void slot_race_split_display_set_preview_car__FPvi() __asm__("race_split_display_set_preview_car__FPvi");
void slot_race_split_display_set_view__FPvi() __asm__("race_split_display_set_view__FPvi");
void slot_race_split_display_set_map_visible__FPvi() __asm__("race_split_display_set_map_visible__FPvi");
void slot_race_split_display_set_times_visible__FPvi() __asm__("race_split_display_set_times_visible__FPvi");
void slot_race_split_display_set_controls_visible__FPvi() __asm__("race_split_display_set_controls_visible__FPvi");
void slot_race_split_display_set_messages_visible__FPvi() __asm__("race_split_display_set_messages_visible__FPvi");
void slot_race_split_display_set_meters_visible__FPvi() __asm__("race_split_display_set_meters_visible__FPvi");
void slot_race_split_display_replay_object__FPv() __asm__("race_split_display_replay_object__FPv");
void slot__$_16RaceSplitDisplay() __asm__("_$_16RaceSplitDisplay");
void slot_race_split_display_draw_active__FPvi() __asm__("race_split_display_draw_active__FPvi");
}

struct SplitDisplayDispatchData {
    VirtualSlot slots[19];
    char splitDisplayName[24];
    char miniMapName[16];
    char onboardSpeedmeterName[24];
    char remoteTachometerName[24];
    char onboardTachometerName[24];
    char meterBaseName[16];
    char cameraBaseName[24];
    char unitArena64Name[24];
    char valueDisplayBaseName[24];
    char displayBaseName[24];
};

extern const SplitDisplayDispatchData splitDisplayDispatch __attribute__((aligned(16))) = {
    {
        VIRTUAL_SLOT(__tf16RaceSplitDisplay),
        VIRTUAL_SLOT(race_split_display_initialize__FPviii),
        VIRTUAL_SLOT(race_split_display_finalize__FPv),
        VIRTUAL_SLOT(race_split_display_advance__FPv),
        VIRTUAL_SLOT(race_split_display_draw__FPvi),
        VIRTUAL_SLOT(race_split_display_set_driven__FPvi),
        VIRTUAL_SLOT(race_split_display_is_driven__FPv),
        VIRTUAL_SLOT(race_split_display_set_race__FPvi),
        VIRTUAL_SLOT(race_split_display_set_current_car__FPvi),
        VIRTUAL_SLOT(race_split_display_set_preview_car__FPvi),
        VIRTUAL_SLOT(race_split_display_set_view__FPvi),
        VIRTUAL_SLOT(race_split_display_set_map_visible__FPvi),
        VIRTUAL_SLOT(race_split_display_set_times_visible__FPvi),
        VIRTUAL_SLOT(race_split_display_set_controls_visible__FPvi),
        VIRTUAL_SLOT(race_split_display_set_messages_visible__FPvi),
        VIRTUAL_SLOT(race_split_display_set_meters_visible__FPvi),
        VIRTUAL_SLOT(race_split_display_replay_object__FPv),
        VIRTUAL_SLOT(_$_16RaceSplitDisplay),
        VIRTUAL_SLOT(race_split_display_draw_active__FPvi),
    },
    "16RaceSplitDisplay",
    "11RaceMiniMap",
    "21RaceOnboardSpeedmeter",
    "20RaceRemoteTachometer",
    "21RaceOnboardTachometer",
    "13RaceMeterBase",
    "14RaceCameraBase",
    "t9UnitArena1Ui64",
    "20RaceValueDisplayBase",
    "15RaceDisplayBase",
};

__asm__(".comm __ti16RaceSplitDisplay,12,8");

extern int raceSplitDisplayTypeInfoObj[3] __asm__("__ti16RaceSplitDisplay");
extern int raceDisplayBaseType[2] __asm__("__ti15RaceDisplayBase");

struct BankDispatch {
    const VirtualSlot *vtable;
    void release(int flags) {
        const VirtualSlot &slot = vtable[22];
        reinterpret_cast<void (*)(void *, int)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, flags);
    }
};

struct DisplayBankEntry {
    unsigned char data[raceDisplayBankSize];
    DisplayBankEntry() { constructRaceDisplay((DisplayHeader *)this); }
    ~DisplayBankEntry() { ((BankDispatch *)this)->release(0); }
};

struct RaceSplitDisplay {
    const VirtualSlot *dispatch;
    DisplayBankEntry displays[2];
    int active;
    RaceSplitDisplay();
    ~RaceSplitDisplay();
};

struct DisplayBank {
    unsigned char state[raceDisplayBankSize];
};

struct DisplayBanks {
    int header;
    DisplayBank banks[2];
    int selected;
    DisplayBank *current();
    const DisplayBank *current() const;
};

RaceSplitDisplay::RaceSplitDisplay() : dispatch(splitDisplayDispatch.slots) {
    active = -1;
    const int indexOffset = GT3_RACE_DISPLAY_INDEX_OFFSET;
    unsigned int index = (unsigned int)&displays[1].data[indexOffset];
    for (int i = 1; i >= 0; --i) {
        *(unsigned char *)index = i;
        index -= raceDisplayBankSize;
    }
}

RaceSplitDisplay::~RaceSplitDisplay() {
    dispatch = splitDisplayDispatch.slots;
}

void race_split_display_set_race(void *object, int value) {
    SplitDisplay *split = static_cast<SplitDisplay *>(object);
    for (int i = 0; i < 2; ++i)
        split->screen(i)->setPrimaryIndex(value);
}

void race_split_display_initialize(void *object, int race, int layout, int mode) {
    SplitDisplay *split = static_cast<SplitDisplay *>(object);
    for (int i = 0; i < 2; ++i)
        split->screen(i)->initialize(reinterpret_cast<RaceBasic *>(race), layout, mode);
}

void race_split_display_finalize(void *object) {
    SplitDisplay *split = static_cast<SplitDisplay *>(object);
    for (int i = 0; i < 2; ++i)
        split->screen(i)->finalize();
}

void race_split_display_advance(void *object) {
    SplitDisplay *split = static_cast<SplitDisplay *>(object);
    for (int i = 0; i < 2; ++i)
        split->screen(i)->advance();
}

void race_split_display_draw(void *object, int surface) {
    SplitDisplay *split = static_cast<SplitDisplay *>(object);
    for (int i = 0; i < 2; ++i)
        split->screen(i)->draw(reinterpret_cast<Surface *>(surface));
}

void race_split_display_draw_active(void *object, int surface) {
    SplitDisplay *split = static_cast<SplitDisplay *>(object);
    split->screen(split->active)->draw(reinterpret_cast<Surface *>(surface));
}

void race_split_display_set_driven(void *object, int value) {
    SplitDisplay *split = static_cast<SplitDisplay *>(object);
    for (int i = 0; i < 2; ++i)
        split->screen(i)->setOptionEnabled(value);
}

int race_split_display_is_driven(void *object) {
    SplitDisplay *split = static_cast<SplitDisplay *>(object);
    return split->screen(split->active)->isOptionEnabled();
}

void race_split_display_set_preview_car(void *object, int value) {
    SplitDisplay *split = static_cast<SplitDisplay *>(object);
    split->screen(split->active)->setPreviewCar(value);
}

void race_split_display_set_current_car(void *object, int value) {
    SplitDisplay *split = static_cast<SplitDisplay *>(object);
    split->screen(split->active)->setCurrentCar(value);
}

void race_split_display_set_view(void *object, int value) {
    SplitDisplay *split = static_cast<SplitDisplay *>(object);
    split->screen(split->active)->setVisibleMode(value);
}

int race_split_display_replay_object(void *object) {
    SplitDisplay *split = static_cast<SplitDisplay *>(object);
    return split->screen(split->active)->finishMessage();
}

void race_split_display_set_map_visible(void *object, int value) {
    SplitDisplay *split = static_cast<SplitDisplay *>(object);
    for (int i = 0; i < 2; ++i)
        split->screen(i)->setFlag0(value);
}

void race_split_display_set_times_visible(void *object, int value) {
    SplitDisplay *split = static_cast<SplitDisplay *>(object);
    for (int i = 0; i < 2; ++i)
        split->screen(i)->setFlag1(value);
}

void race_split_display_set_controls_visible(void *object, int value) {
    SplitDisplay *split = static_cast<SplitDisplay *>(object);
    for (int i = 0; i < 2; ++i)
        split->screen(i)->setFlag2(value);
}

void race_split_display_set_messages_visible(void *object, int value) {
    SplitDisplay *split = static_cast<SplitDisplay *>(object);
    for (int i = 0; i < 2; ++i)
        split->screen(i)->setFlag3(value);
}

void race_split_display_set_meters_visible(void *object, int value) {
    SplitDisplay *split = static_cast<SplitDisplay *>(object);
    for (int i = 0; i < 2; ++i)
        split->screen(i)->setFlag4(value);
}

DisplayBank *DisplayBanks::current() {
    return &banks[selected];
}

const DisplayBank *DisplayBanks::current() const {
    return &banks[selected];
}

void *race_split_display_screen(void *splitPtr, int idx) {
    struct Display { unsigned char data[raceDisplayBankSize]; };
    struct Split { void *vtbl; Display displays[2]; int active; };
    return &((Split *)splitPtr)->displays[idx];
}

void race_split_display_select(void *splitPtr, int idx) {
    struct Display { unsigned char data[raceDisplayBankSize]; };
    struct Split { void *vtbl; Display displays[2]; int active; };
    ((Split *)splitPtr)->active = idx;
}

extern "C" void *raceSplitDisplayTypeInfo() __asm__("__tf16RaceSplitDisplay");
extern "C" void *raceSplitDisplayTypeInfo() {
    if (!raceSplitDisplayTypeInfoObj[0]) {
        __tf15RaceDisplayBase();
        __rtti_si(raceSplitDisplayTypeInfoObj, splitDisplayDispatch.splitDisplayName, raceDisplayBaseType);
    }
    return raceSplitDisplayTypeInfoObj;
}

void *race_display_base_typeinfo(void) {
    if (!raceDisplayBaseType[0])
        __rtti_user(raceDisplayBaseType, splitDisplayDispatch.displayBaseName);
    return raceDisplayBaseType;
}
