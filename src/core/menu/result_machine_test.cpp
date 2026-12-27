#include "core/hud/race_messages.h"
#include "core/menu/records_menu_arg.h"
#include "core/race/car_physics.h"
#include "core/records/machine_test_results.h"
#include "gt3/edition.h"
#include <new>
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include "core/menu/operator_list.h"
#include "core/race/race_menu_button.h"
#include "core/race/pause_menu.h"
#include "core/race/result_bars.h"
#include "core/race/race_result.h"

struct FontDisplay;
extern FontDisplay hudFontDisplay;
extern "C" {
void displayTextFlags(FontDisplay *, int flags);
}
int selectDisplayFont(FontDisplay *display, const char *name);
void formatResultSpeed(char *out, float speed);
void drawResultLabel(void *, const char *label, int x, int y, int dx, int dy, unsigned color, unsigned shadow);

// The original results table carries the peak speed on the competitor itself.
struct MachineTestStanding {
    unsigned char reserved[0x220];
    unsigned int time;
    unsigned char reservedAfterTime[0x2100 - 0x224];
    float maxSpeed;
};

void ResultMachineTest::setTest(int type) {
    test = type;
    if (type == 2)
        useMaxSpeed = 1;
}

#if GT3_REVISED_HUD_EVENTS
void ResultMachineTest::shortenDelay() {
    initialDelay = 0.1f;
}
#endif

#if GT3_LOCALIZED_TEXT
int ResultMachineTest::computeRank(ResultContext *context) {
    unsigned char *entry = reinterpret_cast<unsigned char *>(context->standings->cars[carIndex]);
    if (useMaxSpeed) {
        float speed = *reinterpret_cast<float *>(*reinterpret_cast<unsigned char **>(entry + 0x18) + 0x16ac);
        return gt2k_game::getGameStatus()->machineTestRecords.findMaxSpeedRank(test, speed);
    }
    unsigned int time = *reinterpret_cast<unsigned int *>(entry + 0x220);
    return gt2k_game::getGameStatus()->machineTestRecords.findTimeRank(test, time);
}

const char *ResultMachineTest::recordHeading() const {
    if (useMaxSpeed == 0)
        return ResultImplementRecords::recordHeading();
    if (rank == 0)
        return RaceDisplayTranslations[RaceMessage::NewRecord];
    return RaceDisplayTranslations[RaceMessage::RecordSpeed];
}
#else
int ResultMachineTest::computeRank(ResultContext *context) {
    MachineTestStanding *entry = reinterpret_cast<MachineTestStanding *>(context->standings->cars[carIndex]);
    if (useMaxSpeed) {
        float speed = entry->maxSpeed;
        return gt2k_game::machineTestRecords()->findMaxSpeedRank(test, speed);
    }
    unsigned int time = entry->time;
    return gt2k_game::machineTestRecords()->findTimeRank(test, time);
}
#endif

void ResultMachineTest::drawRecord(ResultContext *context) {
    if (!useMaxSpeed) {
        ResultImplementRecords::drawRecord(context);
        return;
    }
    char text[64];
    CarGridContext *speedContext = reinterpret_cast<CarGridContext *>(context);
    formatResultSpeed(text, speedContext->grid->entries[carIndex]->car->maxSpeed);
    displayTextFlags(&hudFontDisplay, 0);
    selectDisplayFont(&hudFontDisplay, "sw_16#1");
#if GT3_LOCALIZED_TEXT
    const char *label = RaceDisplayTranslations[RaceMessage::MaxSpeed];
#else
    const char *label = "Max Speed";
#endif
    drawResultLabel(this, label, 160, 270, 2, 2, 0x801880d0, 0x80000000);
    displayTextFlags(&hudFontDisplay, 2);
    selectDisplayFont(&hudFontDisplay, "sw_20#1*130,130");
    drawResultLabel(this, text, 480, 270, 2, 2, 0x801880d0, 0x80000000);
}

extern "C" {
extern char entryTable[] __asm__("_vt$17ResultMachineTest");
struct EntryBaseInitLayout {
    int count;
    int capacity;
    char *dispatch;
    unsigned char pad0c[20];
    int state;
};

char *initRaceEntryBase(char *entryPtr) {
    EntryBaseInitLayout *entry = reinterpret_cast<EntryBaseInitLayout *>(entryPtr);
    entry->dispatch = entryTable;
    entry->count = 0;
    entry->capacity = 0;
    entry->state = 0;
    return entryPtr;
}
}
