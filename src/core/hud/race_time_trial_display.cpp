#include "gt3/edition.h"
#include "gt3/edition_manifest.h"
#include "core/graphics/surface.h"
#include "core/hud/display_bank.h"
#include "core/hud/examination_display_common.h"
#include "core/hud/race_display_types.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include "core/hud/race_hud_types.h"
#include "core/hud/examination_messages.h"
#include "core/hud/license_display_state.h"
#include "core/hud/race_messages.h"
#include "core/race/race_event_ids.h"
#include "core/race/race_event_queue.h"
#include "core/race/race_mode_layout.h"
#include "core/system/video_mode.h"
#include "core/system/virtual_slot.h"
#include "instrument_text.h"
#include <new>
#include "core/hud/prize_model_context_types.h"

struct TimeTrialRenderContext {
    int header[2];
    int width;
};

struct TimeTrialExamMessage {
    unsigned char active;
    unsigned char complete;
    unsigned char flagsAlign[2];
    void *vptr;
    int timer;
    unsigned char phase;
    unsigned char phaseAlign[3];
    float background;
    float opacity;
    const char *msg;
    void renderFailure(TimeTrialRenderContext *ctx);
};

struct TimeTrialColor {
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char a;
    inline TimeTrialColor(unsigned char r_, unsigned char g_, unsigned char b_, unsigned char a_)
        : r(r_), g(g_), b(b_), a(a_) {}
    inline unsigned int packed() const {
        return ((unsigned int)a << 24) | ((unsigned int)b << 16) | ((unsigned int)g << 8) | (unsigned int)r;
    }
};

struct TrialScreen : ExamDisplay {
    unsigned char messages[28];
    int timer;
    int elapsed;
    unsigned char state, phase;
    void *control;
    unsigned char foreground;
};

struct TrialSteps : TrialScreen {
    void showFailure(ExamRace *owner) {
        const VirtualSlot &slot = vtable[23];
        reinterpret_cast<void (*)(void *, ExamRace *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, owner);
    }
    void finish(ExamRace *owner) {
        const VirtualSlot &slot = vtable[24];
        reinterpret_cast<void (*)(void *, ExamRace *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, owner);
    }
    void advance();
};

struct TrialMessages : ResultMessages {
    char data[28 - 8];
    void start(int, const char *) __asm__("begin__28TimeTrialExaminationMessagesii");
    void hide() { active = false; }
};

struct TrialResultScreen : ResultDisplay {
    TrialMessages messages;
    ResultTimer timer;
    int elapsed;
    unsigned char state, phase;
    unsigned char currentPhase() const { return phase; }
    void advancePhase() { ++phase; }
    ResultControl *control;
};

struct TrialOverlay : ModeOverlay {
    unsigned char state[44 - sizeof(DisplayPanel)];
    unsigned char foreground;
};

struct TimeTrialDisplayState {
    unsigned char data[0xa4a0];
    ExaminationStatus status;
    void setFlag(int index, int value);
    int getFlag(int index) const;
    void setInput(void *value);
    void advancePhaseFlag() __asm__("advancePhase__21TimeTrialDisplayState");
    void setPhaseFlag(int phase) __asm__("setPhase__21TimeTrialDisplayStatei");
};

struct RaceDisplayToggle {
    unsigned char base[0xa4a1];
    unsigned char enabled;
};

struct DisplayChannelFlags {
    unsigned char base[0x748c];
    unsigned char flags[4];
    unsigned int mode;
};

struct SolitaireChannelFlags {
    unsigned char base[0x748c];
    unsigned char flags[4];
};

extern int raceStartupFlags[];
extern int selectDisplayFont(FontDisplay *display, const char *name);
extern float licenseTextAspect(void);
void destroyTrialMessages(MessageHeader *, int);

extern "C" {
void __builtin_delete(void *);
void __rtti_si(void *, const char *, void *);
void __rtti_user (void *addr, const char *name);
void *raceDisplayTypeInfo() __asm__("__tf11RaceDisplay");
void *examinationDisplayTypeInfo() __asm__("__tf20ExaminationDisplayer");
extern int raceDisplayTypeInfoObj[3] __asm__("__ti11RaceDisplay");
MessageHeader *constructTimeTrialMessages(MessageHeader *) __asm__("__28TimeTrialExaminationMessages");
void initializeRaceDisplayRaw(void *) __asm__("initialize__11RaceDisplayP9RaceBasicii");
void drawConvergingTextRaw(const char *, unsigned int, float, unsigned char) __asm__("drawConvergingText__FPCcUiUcf");
void advanceRaceDisplay(TrialScreen *);
int find__14RaceEventQueueiPii(void *, int, int *, int);
void post__14RaceEventQueueiii(void *, int, int, int);

void slot___tf20RaceTimeTrialDisplay() __asm__("__tf20RaceTimeTrialDisplay");
void slot_initializeTrialDisplay() __asm__("initializeTrialDisplay");
void slot_raceDisplayNoop() __asm__("raceDisplayNoop");
void slot_advance__10TrialSteps() __asm__("advance__10TrialSteps");
void slot_drawTrialOverlay__FP12TrialOverlayPv() __asm__("drawTrialOverlay__FP12TrialOverlayPv");
void slot_setPrimaryIndex__11RaceDisplayi() __asm__("setPrimaryIndex__11RaceDisplayi");
void slot_race_display_set_visible_mode__FPvi() __asm__("race_display_set_visible_mode__FPvi");
void slot_setFlag0__11RaceDisplayi() __asm__("setFlag0__11RaceDisplayi");
void slot_setFlag1__11RaceDisplayi() __asm__("setFlag1__11RaceDisplayi");
void slot_setFlag2__11RaceDisplayi() __asm__("setFlag2__11RaceDisplayi");
void slot_setFlag3__11RaceDisplayi() __asm__("setFlag3__11RaceDisplayi");
void slot_setFlag4__11RaceDisplayi() __asm__("setFlag4__11RaceDisplayi");
void slot_showRaceFinish__FP13NoticeDisplayP10NoticeRaceii() __asm__("showRaceFinish__FP13NoticeDisplayP10NoticeRaceii");
void slot_raceDisplayPrepareRaceNoop() __asm__("raceDisplayPrepareRaceNoop");
void slot_prepareFreeRunNotice__FPv() __asm__("prepareFreeRunNotice__FPv");
void slot_finishFreeRunNotice__FP12FreeRunPanel() __asm__("finishFreeRunNotice__FP12FreeRunPanel");
void slot_showNoticeTime__FP13NoticeDisplayi() __asm__("showNoticeTime__FP13NoticeDisplayi");
void slot_destroyTrialDisplay__FPvi() __asm__("destroyTrialDisplay__FPvi");
void slot_showTrialFailure__FP17TrialResultScreenP10ResultRace() __asm__("showTrialFailure__FP17TrialResultScreenP10ResultRace");
void slot_finishTimeTrialDisplay__FPvT0() __asm__("finishTimeTrialDisplay__FPvT0");

void slot___tf28TimeTrialExaminationMessages() __asm__("__tf28TimeTrialExaminationMessages");
void slot_tickTimeTrialFailure() __asm__("tickTimeTrialFailure__FP20TimeTrialExamMessage");
void slot_decrementTimeTrialExamTimer() __asm__("decrementTimeTrialExamTimer__FUi");
void slot_renderTimeTrialFailure() __asm__("renderFailure__20TimeTrialExamMessageP22TimeTrialRenderContext");
void slot_destroyTrialMessages__FP13MessageHeaderi() __asm__("destroyTrialMessages__FP13MessageHeaderi");

void slot___tf20ExaminationDisplayer() __asm__("__tf20ExaminationDisplayer");
void slot_examinationDisplayerUpdateAward() __asm__("examinationDisplayerUpdateAward");
void slot_examinationDisplayerUpdateFailure() __asm__("examinationDisplayerUpdateFailure");
void slot_examinationDisplayerAdvancePrize() __asm__("examinationDisplayerAdvancePrize");
void slot_examinationDisplayerDrawAward() __asm__("examinationDisplayerDrawAward");
void slot_examinationDisplayerDrawFailure() __asm__("examinationDisplayerDrawFailure");
void slot_destroyExamination__FP13MessageHeaderi() __asm__("destroyExamination__FP13MessageHeaderi");
void slot_start__20ExaminationDisplayer() __asm__("start__20ExaminationDisplayer");
void slot_stop__20ExaminationDisplayer() __asm__("stop__20ExaminationDisplayer");
}

extern const VirtualSlot TrialDisplayDispatch[];
extern const VirtualSlot timeTrialExamMessagesDispatch[] __asm__("_vt$28TimeTrialExaminationMessages");
extern const VirtualSlot examinationDispatch[] __asm__("_vt$20ExaminationDisplayer");

struct TrialMessageSlot : MessageHeader {
    TrialMessageSlot(const int *) { constructTimeTrialMessages(this); }
    ~TrialMessageSlot() { destroyTrialMessages(this, 0); }
};

struct TrialDisplay : DisplayHeader {
    TrialMessageSlot messages;
    ExaminationTimer timer;
    int elapsed;
    unsigned char state, phase;
    void *result;
    TrialDisplay();
};

extern "C" void resetTrialDisplay(TrialDisplay *display);

static inline void setTrialState(TrialScreen *screen, int index, int value) {
    setTrialDisplayFlag(screen, index, value);
}

__asm__(".comm __ti20RaceTimeTrialDisplay,12,8");

extern int raceTimeTrialDisplayTypeInfoObj[3] __asm__("__ti20RaceTimeTrialDisplay");
__asm__(".comm __ti28TimeTrialExaminationMessages,12,8");

extern int timeTrialExamMessagesTypeInfoObj[3] __asm__("__ti28TimeTrialExaminationMessages");
__asm__(".comm __ti20ExaminationDisplayer,8,8");
extern int examinationDisplayerType[2] __asm__("__ti20ExaminationDisplayer");

TimeTrialExaminationMessages::TimeTrialExaminationMessages()
    : waitFrames(-1), phase(0), elapsed(0.0f), opacity(0.0f), result(0) {}

void destroyTrialMessages(MessageHeader *object, int flags) {
    object->dispatch = examinationDispatch;
    if (flags & 1) __builtin_delete(object);
}

void TimeTrialExaminationMessages::begin(int, int value) {
    active = 1;
    complete = 0;
    phase = 0;
    elapsed = 0.0f;
    opacity = 0.0f;
    result = value;
}

void tickTimeTrialFailure(TimeTrialExamMessage *obj) {
    switch (obj->phase) {
    case 0:
        obj->background = 0.0f;
        obj->opacity = 0.0f;
        obj->phase++;
    case 1:
        obj->background += 1.0f / VideoFrameRate;
        obj->opacity += 1.0f / VideoFrameRate;
        if (obj->background >= 1.0) {
            obj->timer = 3 * VideoFrameRate;
            obj->phase++;
        }
        break;
    case 2:
        if (obj->timer <= 0) {
            obj->background = 1.0f;
            obj->opacity = 1.0f;
            obj->phase++;
        }
        break;
    case 3:
        obj->background -= 1.0f / VideoFrameRate;
        obj->opacity -= 1.0f / VideoFrameRate;
        if (obj->background < 0.0) {
            obj->timer = 2 * VideoFrameRate;
            obj->complete = 1;
            obj->phase++;
        }
        break;
    case 4:
        break;
    }
}

unsigned int decrementTimeTrialExamTimer(unsigned int message) {
    TimeTrialExamMessage *exam = reinterpret_cast<TimeTrialExamMessage *>(message);
    int remaining = exam->timer - 1;
    exam->timer = remaining;
    return static_cast<unsigned long>(remaining);
}

void TimeTrialExamMessage::renderFailure(TimeTrialRenderContext *ctx) {
    unsigned char alphaBg = (unsigned int)(this->background * 128.0f);
    alphaBg >>= 1;
    unsigned char alphaMsg = (unsigned int)(this->opacity * 128.0f);
    selectDisplayFont(&hudFontDisplay, "sw_20");
    pglAlphaFunc(66, 0.0f);
    TimeTrialColor bg(160, 160, 255, alphaBg);
    pglColor(bg.packed());
    if (raceStartupFlags[0]) {
        float halfW = (float)ctx->width * 0.5f;
        float w = halfW * 4.0f / 3.0f + 1.0f;
        drawHudRectangle((int)(halfW - w), 0, (int)(w + w), reinterpret_cast<Surface *>(ctx)->getDisplayHeight());
    } else {
        int w = ctx->width;
        drawHudRectangle(0, 0, w, reinterpret_cast<Surface *>(ctx)->getDisplayHeight());
    }
    pglAlphaFunc(68, 0.0f);
    if (this->msg) {
        float s = licenseTextAspect();
        scaleDisplayText(&hudFontDisplay, s * 1.5f, 1.5f);
        drawConvergingTextRaw(msg, 0x40c0a0, (float)(1.0 - opacity), alphaMsg);
        scaleDisplayText(&hudFontDisplay, 1.0f, 1.0f);
    }
}

TrialDisplay::TrialDisplay() : messages(dispatch = reinterpret_cast<const int *>(TrialDisplayDispatch)), result(0) {
    resetTrialDisplay(this);
}

void destroyTrialDisplay(void *display, int flags) {
    unsigned char *p = (unsigned char *)display;
    reinterpret_cast<ModeDispatchHeader *>(p)->dispatch = TrialDisplayDispatch;
    destroyTrialMessages((MessageHeader *)(p + raceDisplayBankSize), 2);
    destroyRaceDisplay((DisplayHeader *)p, flags);
}

extern "C" void resetTrialDisplay(TrialDisplay *display) {
    display->messages.stop();
    display->timer.reset();
    display->state = 0;
    display->phase = 0;
    display->elapsed = 0;
}

// US/EU keep a phase byte within TimeTrialDisplayState; JP uses DisplayChannelFlags at a smaller offset.
#if GT3_REVISED_HUD_EVENTS
void TimeTrialDisplayState::setFlag(int index, int value) {
    status.flags[index] = value;
}
#else
void setSolitaireChannelFlagJp(unsigned int display, unsigned int index, unsigned int value) {
    reinterpret_cast<SolitaireChannelFlags *>(display)->flags[index] = value;
}
#endif

void showTrialFailure(TrialResultScreen *screen, ResultRace *race) {
    const char *text = RaceDisplayTranslations[RaceMessage::TimeTrialFail];
    switch (screen->currentPhase()) {
    case 0:
        screen->timer.set(VideoFrameRate);
        screen->advancePhase();
    case 1:
        if (screen->timer.remaining() <= 0) {
            screen->timer.set(30 * VideoFrameRate);
            screen->messages.start(screen->visible(), text);
            screen->advancePhase();
        }
        break;
    case 2: {
        ResultMessages *messages = &screen->messages;
        messages->beginFailure();
        messages->update(race);
        messages->finish();
        if (messages->complete || screen->timer.expired()) {
            screen->messages.hide();
            screen->timer.set(4 * VideoFrameRate);
            screen->advancePhase();
        }
        break;
    }
    case 3: {
        ResultMessages *messages = &screen->messages;
        messages->beginFailure();
        messages->update(race);
        messages->finish();
        int skip = 0;
        if (screen->control) {
            skip = 1;
            if (!(screen->control->pressed() & 0x40)) skip = 0;
        }
        if (skip || screen->timer.expired()) {
            screen->messages.hide();
            setTrialState((TrialScreen *)screen, 0, 3);
            screen->advancePhase();
        }
        break;
    }
    }
    screen->timer.tick();
}

void finishTimeTrialDisplay(void *disp, void *org) {
    setTrialDisplayFlag(disp, 0, 0);
    reinterpret_cast<unsigned char *>(disp)[GT3_TIME_TRIAL_FLAG_OFFSET] = 0;
    reinterpret_cast<RaceEventQueue *>(reinterpret_cast<unsigned char *>(org) + 0x84)->post(1, 0, 0);
}

void TrialSteps::advance() {
    advanceRaceDisplay(this);
    ++elapsed;
    ExamRace *owner = race;
    switch (state) {
    case 0:
        if (find__14RaceEventQueueiPii(owner->queue, 10, 0, 1)) setTrialState(this, 0, 1);
        break;
    case 1:
        foreground = 0;
        setTrialState(this, 0, 2);
        phase = 0;
        post__14RaceEventQueueiii(owner->queue, raceMusicEvent, 32, 0);
    case 2:
        showFailure(owner);
        break;
    case 3:
        setTrialState(this, 0, 4);
        phase = 0;
    case 4:
        finish(owner);
        break;
    }
}

void drawTrialOverlay(TrialOverlay *overlay, void *context) {
    drawBaseOverlay(overlay, context);
    if (!overlay->visible()) return;
    DisplayPanel *panel = &overlay->panel;
    int foreground = overlay->foreground;
    if (panel->visible) {
        if (foreground) panel->drawForeground(context);
        else panel->drawBackground(context);
    }
}

extern "C" void initializeTrialDisplay(char *display) {
    initializeRaceDisplayRaw(display);
    resetTrialDisplay(reinterpret_cast<TrialDisplay *>(display));
}

// US/EU expose TimeTrialDisplayState accessors; JP exposes DisplayChannelFlags helpers at the smaller display offset.
#if GT3_REVISED_HUD_EVENTS
void TimeTrialDisplayState::setInput(void *value) { status.input = value; }

unsigned long raceDisplayToggleEnabled(unsigned int display) {
    return reinterpret_cast<const RaceDisplayToggle *>(display)->enabled;
}

void TimeTrialDisplayState::advancePhaseFlag() { ++status.flags[ExaminationStatus::Phase]; }
void TimeTrialDisplayState::setPhaseFlag(int phase) { status.flags[ExaminationStatus::Phase] = phase; }

int TimeTrialDisplayState::getFlag(int index) const {
    return status.flags[index];
}
#else
void displayChannelSetMode(unsigned int display, unsigned int mode) {
    reinterpret_cast<DisplayChannelFlags *>(display)->mode = mode;
}

unsigned long displayChannelFlag1(unsigned int display) {
    return reinterpret_cast<const DisplayChannelFlags *>(display)->flags[1];
}

unsigned int displayChannelNextFlag1(unsigned int display) {
    DisplayChannelFlags *state = reinterpret_cast<DisplayChannelFlags *>(display);
    unsigned int next = static_cast<unsigned int>(state->flags[1]) + 1;
    state->flags[1] = next;
    return next;
}

void displayChannelSetFlag1(unsigned int display, unsigned int value) {
    reinterpret_cast<DisplayChannelFlags *>(display)->flags[1] = value;
}

unsigned long displayChannelFlagAt(unsigned int display, unsigned int index) {
    return reinterpret_cast<const DisplayChannelFlags *>(display)->flags[index];
}
#endif

extern const VirtualSlot TrialDisplayDispatch[] = {
    VIRTUAL_SLOT(__tf20RaceTimeTrialDisplay),
    VIRTUAL_SLOT(initializeTrialDisplay),
    VIRTUAL_SLOT(raceDisplayNoop),
    VIRTUAL_SLOT(advance__10TrialSteps),
    VIRTUAL_SLOT(drawTrialOverlay__FP12TrialOverlayPv),
    VIRTUAL_SLOT(setNoticeActive),
    VIRTUAL_SLOT(noticeActive),
    VIRTUAL_SLOT(setPrimaryIndex__11RaceDisplayi),
    VIRTUAL_SLOT(setOverlayFlagB),
    VIRTUAL_SLOT(setOverlayFlagA),
    VIRTUAL_SLOT(race_display_set_visible_mode__FPvi),
    VIRTUAL_SLOT(setFlag0__11RaceDisplayi),
    VIRTUAL_SLOT(setFlag1__11RaceDisplayi),
    VIRTUAL_SLOT(setFlag2__11RaceDisplayi),
    VIRTUAL_SLOT(setFlag3__11RaceDisplayi),
    VIRTUAL_SLOT(setFlag4__11RaceDisplayi),
    VIRTUAL_SLOT(noticeState),
    VIRTUAL_SLOT(showRaceFinish__FP13NoticeDisplayP10NoticeRaceii),
    VIRTUAL_SLOT(raceDisplayPrepareRaceNoop),
    VIRTUAL_SLOT(prepareFreeRunNotice__FPv),
    VIRTUAL_SLOT(finishFreeRunNotice__FP12FreeRunPanel),
    VIRTUAL_SLOT(showNoticeTime__FP13NoticeDisplayi),
    VIRTUAL_SLOT(destroyTrialDisplay__FPvi),
    VIRTUAL_SLOT(showTrialFailure__FP17TrialResultScreenP10ResultRace),
    VIRTUAL_SLOT(finishTimeTrialDisplay__FPvT0),
};

extern const VirtualSlot timeTrialExamMessagesDispatch[] __asm__("_vt$28TimeTrialExaminationMessages") = {
    VIRTUAL_SLOT(__tf28TimeTrialExaminationMessages),
    VIRTUAL_SLOT(examinationDisplayerUpdateAward),
    VIRTUAL_SLOT(tickTimeTrialFailure),
    VIRTUAL_SLOT(decrementTimeTrialExamTimer),
    VIRTUAL_SLOT(examinationDisplayerDrawAward),
    VIRTUAL_SLOT(renderTimeTrialFailure),
    VIRTUAL_SLOT(destroyTrialMessages__FP13MessageHeaderi),
    VIRTUAL_SLOT(start__20ExaminationDisplayer),
    VIRTUAL_SLOT(stop__20ExaminationDisplayer),
};

extern const VirtualSlot examinationDispatch[] __asm__("_vt$20ExaminationDisplayer") = {
    VIRTUAL_SLOT(__tf20ExaminationDisplayer),
    VIRTUAL_SLOT(examinationDisplayerUpdateAward),
    VIRTUAL_SLOT(examinationDisplayerUpdateFailure),
    VIRTUAL_SLOT(examinationDisplayerAdvancePrize),
    VIRTUAL_SLOT(examinationDisplayerDrawAward),
    VIRTUAL_SLOT(examinationDisplayerDrawFailure),
    VIRTUAL_SLOT(destroyExamination__FP13MessageHeaderi),
    VIRTUAL_SLOT(start__20ExaminationDisplayer),
    VIRTUAL_SLOT(stop__20ExaminationDisplayer),
};

extern "C" void *raceTimeTrialDisplayTypeInfo() __asm__("__tf20RaceTimeTrialDisplay");
extern "C" void *raceTimeTrialDisplayTypeInfo() {
    if (!raceTimeTrialDisplayTypeInfoObj[0]) {
        raceDisplayTypeInfo();
        __rtti_si(raceTimeTrialDisplayTypeInfoObj, "20RaceTimeTrialDisplay", raceDisplayTypeInfoObj);
    }
    return raceTimeTrialDisplayTypeInfoObj;
}

int TimeTrialExaminationMessages::currentPhase() const {
    return phase;
}

void TimeTrialExaminationMessages::advancePhase() {
    ++phase;
}

void TimeTrialExaminationMessages::setPhase(int value) {
    phase = value;
}

extern "C" void *timeTrialExamMessagesTypeInfo() __asm__("__tf28TimeTrialExaminationMessages");
extern "C" void *timeTrialExamMessagesTypeInfo() {
    if (!timeTrialExamMessagesTypeInfoObj[0]) {
        examinationDisplayTypeInfo();
        __rtti_si(timeTrialExamMessagesTypeInfoObj, "28TimeTrialExaminationMessages", examinationDisplayerType);
    }
    return timeTrialExamMessagesTypeInfoObj;
}

void ExaminationDisplayer::stop() {
    active = 0;
}

void ExaminationDisplayer::start() {
    active = 1;
    complete = 0;
}

void destroyExamination(MessageHeader *object, int flags) {
    object->dispatch = examinationDispatch;
    if (flags & 1) __builtin_delete(object);
}

extern "C" void examinationDisplayerDrawFailure(void) {
}

extern "C" void examinationDisplayerDrawAward(void) {
}

extern "C" void examinationDisplayerAdvancePrize(void) {
}

extern "C" void examinationDisplayerUpdateFailure(void) {
}

extern "C" void examinationDisplayerUpdateAward(void) {
}

extern "C" void *examinationDisplayTypeInfo() {
    if (!examinationDisplayerType[0]) {
        __rtti_user(examinationDisplayerType, "20ExaminationDisplayer");
    }
    return examinationDisplayerType;
}
