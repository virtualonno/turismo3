#include <new>
#include "gt3/edition.h"
#include "core/hud/display_bank.h"
#include "core/hud/examination_display_common.h"
#include "core/hud/license_display_state.h"
#include "core/hud/license_test_display.h"
#include "core/hud/race_messages.h"
#include "core/race/race_event_queue.h"
#include "core/race/race_mode_layout.h"
#include "core/system/video_mode.h"
#include "core/system/virtual_slot.h"
#include "notice_label.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#define GT3_EMIT_RACE_DISPLAY_BASE_RTTI
#include "core/hud/race_display_base.h"
#include "core/hud/race_display_types.h"
#include "core/hud/race_hud_types.h"
#include "core/hud/license_prize.h"
#include "core/hud/prize_model_context_types.h"
#define GT3_EMIT_EXAMINATION_DISPLAYER_RTTI
#include "core/hud/examination_messages.h"
#define GT3_EMIT_RACE_LICENSE_DISPLAY_RTTI
#include "game/RaceLicenseDisplay.h"

enum { FinishRace = 8, RaceFailed = 9 };
enum { FinishMusic = 19, FailureMusic = 32 };

struct LicenseMessages : ResultMessages {
    char data[0x210 - 8];
    void start(int, int, int, const char *, int) __asm__("start__18LicenseExamMessageiPvUcT2T2");
    void hide() __asm__("hideLicenseExamMessage__FP18LicenseExamMessage");
};

struct LicenseScreen : ResultDisplay {
    LicenseMessages messages;
    ResultTimer timer;
    unsigned char state, phase;
    unsigned char currentPhase() const { return phase; }
    void advancePhase() { ++phase; }
    ResultControl *control;
    void setFlag(int index, int value) {
        reinterpret_cast<LicenseDisplayState *>(this)->setFlag(index, value);
    }
};

struct LicenseOverlay : ModeOverlay {
    unsigned char state[540 - sizeof(DisplayPanel)];
    unsigned char foreground;
};

struct RaceHudChannelFlags {
    unsigned char base[0x767c];
    unsigned char flags[4];
};

extern "C" {
void destroyLicensePanel(void *, int);
void initializeRaceDisplayRaw(LicenseTestDisplay *display, RaceBasic *race, int layout, int mode)
    __asm__("initialize__11RaceDisplayP9RaceBasicii");
void advanceRaceDisplay(LicenseTestDisplay *display);
int find__14RaceEventQueueiPii(RaceEventQueue *events, int type, int *value, int consume);
void showLicenseResult(LicenseScreen *screen, ResultRace *race);
void showLicenseFailure(LicenseScreen *screen, ResultRace *race);

void slot___tf18RaceLicenseDisplay() __asm__("__tf18RaceLicenseDisplay");
void slot_initialize__18LicenseTestDisplayP9RaceBasicii() __asm__("initialize__18LicenseTestDisplayP9RaceBasicii");
void slot_raceDisplayNoop() __asm__("raceDisplayNoop");
void slot_update__18LicenseTestDisplay() __asm__("update__18LicenseTestDisplay");
void slot_drawLicenseOverlay__FP14LicenseOverlayPv() __asm__("drawLicenseOverlay__FP14LicenseOverlayPv");
void slot_setPrimaryIndex__11RaceDisplayi() __asm__("setPrimaryIndex__11RaceDisplayi");
void slot_race_display_set_visible_mode__FPvi() __asm__("race_display_set_visible_mode__FPvi");
void slot_setFlag0__18LicenseTestDisplayi() __asm__("setFlag0__18LicenseTestDisplayi");
void slot_showRaceFinish__18LicenseTestDisplayP11LicenseRace() __asm__("showRaceFinish__18LicenseTestDisplayP11LicenseRace");
void slot_raceDisplayPrepareRaceNoop() __asm__("raceDisplayPrepareRaceNoop");
void slot_prepareFreeRunNotice__FPv() __asm__("prepareFreeRunNotice__FPv");
void slot_finishFreeRunNotice__FP12FreeRunPanel() __asm__("finishFreeRunNotice__FP12FreeRunPanel");
void slot_showNoticeTime__18LicenseTestDisplayi() __asm__("showNoticeTime__18LicenseTestDisplayi");
void slot_destroyLicenseDisplay__FPvi() __asm__("destroyLicenseDisplay__FPvi");
}

extern const VirtualSlot LicenseDisplayDispatch[];

inline void *operator new(unsigned int, void *p, int) { return p; }

struct LicenseMessageSlot {
    unsigned char data[sizeof(LicenseExaminationMessages)];
    LicenseMessageSlot(const int *) {
        new (static_cast<void *>(this), 0) LicenseExaminationMessages();
    }
    ~LicenseMessageSlot() { destroyLicensePanel(this, 0); }
    void hide() { reinterpret_cast<LicenseExaminationMessages *>(this)->hide(); }
};

struct LicenseDisplay : DisplayHeader {
    LicenseMessageSlot messages;
    ExaminationTimer timer;
    unsigned char state, phase;
    ResultControl *control;
    bool complete : 8;
    LicenseDisplay();
};

void resetLicenseDisplay(LicenseDisplay *display);
void finishLicenseDisplay(void *disp, void *org);

LicenseDisplay::LicenseDisplay()
    : messages(dispatch = reinterpret_cast<const int *>(LicenseDisplayDispatch)), phase(0), control(0), complete(false) {
    resetLicenseDisplay(this);
}

void destroyLicenseDisplay(void *display, int flags) {
    unsigned char *p = (unsigned char *)display;
    reinterpret_cast<ModeDispatchHeader *>(p)->dispatch = LicenseDisplayDispatch;
    destroyLicensePanel(p + raceDisplayBankSize, 2);
    destroyRaceDisplay((DisplayHeader *)p, flags);
}

void resetLicenseDisplay(LicenseDisplay *display) {
    display->messages.hide();
    display->timer.reset();
    display->state = 0;
    display->phase = 0;
}

// US/EU update LicenseDisplayState::status.flags; JP writes RaceHudChannelFlags at the smaller offset.
#if GT3_REVISED_HUD_EVENTS
void LicenseDisplayState::setFlag(int index, int value) {
    status.flags[index] = value;
}
#else
void licenseDisplaySetFlagJp(unsigned int param_0, unsigned int param_1, unsigned int param_2) {
    ((RaceHudChannelFlags *)param_0)->flags[param_1] = param_2;
}
#endif

extern "C" void showLicenseResult(LicenseScreen *screen, ResultRace *race) {
    switch (screen->currentPhase()) {
    case 0:
        screen->timer.set(VideoFrameRate / 10);
        screen->advancePhase();
    case 1:
        if (screen->timer.remaining() <= 0) {
            screen->timer.set(30 * VideoFrameRate);
            ResultRace::Finish *finish = &race->finish;
            if (finish->grade > 0)
                screen->messages.start(finish->grade, finish->time, screen->visible(), 0, 1);
            screen->advancePhase();
        }
        break;
    case 2: {
        ResultMessages *messages = &screen->messages;
        messages->award(race);
        messages->finish();
        if (messages->complete || screen->timer.expired()) {
            screen->timer.set(5 * VideoFrameRate);
            screen->advancePhase();
        }
        break;
    }
    case 3: {
        ResultMessages *messages = &screen->messages;
        messages->award(race);
        messages->finish();
        int skip = 0;
        if (screen->control) {
            skip = 1;
            if (!(screen->control->pressed() & 0x40)) skip = 0;
        }
        if (skip || screen->timer.expired()) {
            screen->messages.hide();
            screen->setFlag(ExaminationStatus::State, 5);
        }
        break;
    }
    }
    screen->timer.tick();
}

extern "C" void showLicenseFailure(LicenseScreen *screen, ResultRace *race) {
    switch (screen->currentPhase()) {
    case 0:
        screen->timer.set(VideoFrameRate);
        screen->advancePhase();
    case 1:
        if (screen->timer.remaining() <= 0) {
            screen->timer.set(30 * VideoFrameRate);
            ResultRace::Finish *finish = &race->finish;
            const char *text;
            if (finish->grade == 0) {
                text = RaceDisplayTranslations[RaceMessage::ExamTimeOver];
                screen->messages.start(-1, finish->time, screen->visible(), text, 1);
            } else {
                text = RaceDisplayTranslations[RaceMessage::ExamFail];
                screen->messages.start(-1, 0, screen->visible(), text, 0);
            }
            screen->advancePhase();
        }
        break;
    case 2: {
        ResultMessages *messages = &screen->messages;
        messages->beginFailure();
        messages->update(race);
        messages->finish();
        if (messages->complete || screen->timer.expired()) {
            screen->timer.set(VideoFrameRate * 4 / 5);
            screen->messages.hide();
            screen->advancePhase();
        }
        break;
    }
    case 3:
        if (screen->timer.expired())
            screen->setFlag(ExaminationStatus::State, 5);
        break;
    }
    screen->timer.tick();
}

void finishLicenseDisplay(void *disp, void *org) {
    LicenseDisplayState *display = static_cast<LicenseDisplayState *>(disp);
    display->setFlag(ExaminationStatus::State, 0);
    display->status.flags[ExaminationStatus::Phase] = 0;
    reinterpret_cast<RaceEventQueue *>(reinterpret_cast<unsigned char *>(org) + 0x84)->post(1, 0, 0);
}

void LicenseTestDisplay::update() {
    advanceRaceDisplay(this);
    unsigned char state = status.flags[ExaminationStatus::State];
    LicenseRace *race = this->race;
    switch (state) {
    case Running:
        if (find__14RaceEventQueueiPii(&race->events, RaceFailed, 0, 1))
            changeState(BeginFailure);
        if (race->grade > 0) {
            noticeFlags = 0;
            changeState(BeginResult);
        }
        break;
    case BeginResult:
        passed = true;
        changeState(ShowResult);
        restartPhase();
        // fall through
    case ShowResult:
        showLicenseResult(reinterpret_cast<LicenseScreen *>(this), reinterpret_cast<ResultRace *>(race));
        break;
    case BeginFailure:
        passed = false;
        changeState(ShowFailure);
        restartPhase();
        race->events.post(MusicEvent, FailureMusic, 0);
        // fall through
    case ShowFailure:
        showLicenseFailure(reinterpret_cast<LicenseScreen *>(this), reinterpret_cast<ResultRace *>(race));
        break;
    case BeginFinish:
        changeState(Finish);
        restartPhase();
        // fall through
    case Finish:
        finishLicenseDisplay(this, race);
        break;
    }
}

void drawLicenseOverlay(LicenseOverlay *overlay, void *context) {
    drawBaseOverlay(overlay, context);
    if (!overlay->visible()) return;
    DisplayPanel *panel = &overlay->panel;
    int foreground = overlay->foreground;
    if (panel->visible) {
        if (foreground) panel->drawForeground(context);
        else panel->drawBackground(context);
    }
}

void LicenseTestDisplay::initialize(RaceBasic *race, int layout, int mode) {
    initializeRaceDisplayRaw(this, race, layout, mode);
    resetLicenseDisplay(reinterpret_cast<LicenseDisplay *>(this));
}

void LicenseTestDisplay::showRaceFinish(LicenseRace *race) {
    if (mode == 1) {
        RaceEventQueue *events = &race->events;
        events->post(MusicEvent, FinishMusic, 0);
        events->post(FinishRace, 0, 0);
    }
}

void LicenseTestDisplay::showNoticeTime(int time) {
    if (mode != 0)
        ::showNoticeTime(reinterpret_cast<NoticeDisplay *>(this), time);
}

// US/EU define LicenseTestDisplay::setFlag4..1; JP exports C-linkage licenseDisplaySetFlag4..1 stubs.
#if GT3_REVISED_HUD_EVENTS
void LicenseTestDisplay::setFlag4(int) {}
void LicenseTestDisplay::setFlag3(int) {}
void LicenseTestDisplay::setFlag2(int) {}
void LicenseTestDisplay::setFlag1(int) {}
#else
extern "C" void licenseDisplaySetFlag4(void) {}
extern "C" void licenseDisplaySetFlag3(void) {}
extern "C" void licenseDisplaySetFlag2(void) {}
extern "C" void licenseDisplaySetFlag1(void) {}
#endif

void LicenseTestDisplay::setFlag0(int) {}

void LicenseDisplayState::setInput(void *value) { status.input = value; }
int LicenseDisplayState::currentPhase() const { return status.flags[ExaminationStatus::Phase]; }
void LicenseDisplayState::advancePhase() { ++status.flags[ExaminationStatus::Phase]; }
void LicenseDisplayState::setPhase(int phase) { status.flags[ExaminationStatus::Phase] = phase; }

int LicenseDisplayState::getFlag(int index) const {
    return status.flags[index];
}

extern const VirtualSlot LicenseDisplayDispatch[] = {
    VIRTUAL_SLOT(__tf18RaceLicenseDisplay),
    VIRTUAL_SLOT(initialize__18LicenseTestDisplayP9RaceBasicii),
    VIRTUAL_SLOT(raceDisplayNoop),
    VIRTUAL_SLOT(update__18LicenseTestDisplay),
    VIRTUAL_SLOT(drawLicenseOverlay__FP14LicenseOverlayPv),
    VIRTUAL_SLOT(setNoticeActive),
    VIRTUAL_SLOT(noticeActive),
    VIRTUAL_SLOT(setPrimaryIndex__11RaceDisplayi),
    VIRTUAL_SLOT(setOverlayFlagB),
    VIRTUAL_SLOT(setOverlayFlagA),
    VIRTUAL_SLOT(race_display_set_visible_mode__FPvi),
    VIRTUAL_SLOT(setFlag0__18LicenseTestDisplayi),
    VIRTUAL_SLOT(setLicenseFlag1),
    VIRTUAL_SLOT(setLicenseFlag2),
    VIRTUAL_SLOT(setLicenseFlag3),
    VIRTUAL_SLOT(setLicenseFlag4),
    VIRTUAL_SLOT(noticeState),
    VIRTUAL_SLOT(showRaceFinish__18LicenseTestDisplayP11LicenseRace),
    VIRTUAL_SLOT(raceDisplayPrepareRaceNoop),
    VIRTUAL_SLOT(prepareFreeRunNotice__FPv),
    VIRTUAL_SLOT(finishFreeRunNotice__FP12FreeRunPanel),
    VIRTUAL_SLOT(showNoticeTime__18LicenseTestDisplayi),
    VIRTUAL_SLOT(destroyLicenseDisplay__FPvi),
};
