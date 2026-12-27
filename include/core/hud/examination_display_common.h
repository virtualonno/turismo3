#ifndef GT3_CORE_HUD_EXAMINATION_DISPLAY_COMMON_H
#define GT3_CORE_HUD_EXAMINATION_DISPLAY_COMMON_H

#include "core/hud/display_bank.h"
#include "core/hud/display_visible_view.h"
#include "core/system/virtual_slot.h"

struct NoticeLabel;

struct DisplayHeader;
struct MessageHeader;

extern "C" {
DisplayHeader *constructRaceDisplay(DisplayHeader *) __asm__("__11RaceDisplay");
void destroyRaceDisplay(DisplayHeader *, int) __asm__("_$_11RaceDisplay");
}

struct DisplayHeader {
    const int *dispatch;
    unsigned char display[raceDisplayBankSize - 4];
    DisplayHeader() { constructRaceDisplay(this); }
    ~DisplayHeader() { destroyRaceDisplay(this, 0); }
};

struct MessageHeader {
    bool active : 8;
    unsigned char complete;
    unsigned char pad[2];
    const VirtualSlot *dispatch;
    unsigned char payload[20];
    void stop() { active = false; }
};

struct ExaminationTimer {
    int frames;
    ExaminationTimer() : frames(-1) {}
    void reset() { frames = 0; }
};

struct ExamRace {
    unsigned char state[132];
    unsigned char queue[4];
};

struct ExamDisplay : DisplayVisibleView {
    unsigned char data[20];
    ExamRace *race;
    unsigned char header[raceDisplayBankSize - 28];
};

struct ResultRace {
    char settings[64];
    struct Finish {
        int grade;
        int time;
    } finish;
};

struct ResultDisplay : DisplayVisibleView {
    char prefix[raceDisplayBankSize - 4];
};

struct ResultControl {
    char data[192];
    const VirtualSlot *vtable;
    int pressed() {
        const VirtualSlot &slot = vtable[6];
        return reinterpret_cast<int (*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
};

struct ResultMessages {
    bool active : 8;
    unsigned char complete;
    const VirtualSlot *vtable;
    void award(ResultRace *race) {
        const VirtualSlot &slot = vtable[1];
        reinterpret_cast<void (*)(void *, ResultRace *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, race);
    }
    void update(ResultRace *race) {
        const VirtualSlot &slot = vtable[2];
        reinterpret_cast<void (*)(void *, ResultRace *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, race);
    }
    void finish() {
        const VirtualSlot &slot = vtable[3];
        reinterpret_cast<void (*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
    // Every failure step calls this first; it does nothing in this release.
    static void beginFailure() {}
};

struct ResultTimer {
    int frames;
    int remaining() const { return frames; }
    void set(int value) { frames = value; }
    void tick() { --frames; }
    int expired() const {
        int expired = 0;
        if (frames <= 0) expired = 1;
        return expired;
    }
};

struct DisplayPanel {
    unsigned char visible;
    const VirtualSlot *vtable;
    void drawForeground(void *context) {
        const VirtualSlot &slot = vtable[4];
        reinterpret_cast<void (*)(void *, void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, context);
    }
    void drawBackground(void *context) {
        const VirtualSlot &slot = vtable[5];
        reinterpret_cast<void (*)(void *, void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, context);
    }
};

struct ModeOverlay : DisplayVisibleView {
    unsigned char data[raceDisplayBankSize - 4];
    DisplayPanel panel;
};

void drawBaseOverlay(ModeOverlay *, void *);

#endif
