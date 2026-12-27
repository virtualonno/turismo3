#ifdef __GNUG__
#pragma implementation "examination_messages.h"
#endif
#define GT3_LICENSE_PRIZE_OWNER
#include <string.h>
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_state.h"
#include "core/graphics/prize_model.h"
#include "core/hud/prize_model_context_types.h"
#include "core/graphics/surface.h"
#include "core/hud/display_color.h"
#include "core/hud/examination_display_common.h"
#include "core/hud/license_message_state.h"
#include "core/hud/license_split_time.h"
#include "core/race/race_event_ids.h"
#include <new>
#include "core/system/unit_arena.h"
extern UnitArena<64> raceModelArena;
#include "core/hud/examination_messages.h"
#include "core/system/video_mode.h"
#include "core/system/virtual_slot.h"
#include "instrument_text.h"
#include "race_display_timing.h"
#include "core/hud/race_message_clear.h"
#include "core/hud/race_display_base.h"
#include "core/hud/race_display_types.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/system/rtti_runtime.h"

struct PrizeDisplayState;
extern void displayLicensePrize(PrizeDisplayState *prize, Surface *surface, float opacity);
extern const char *licensePrizeName(unsigned int grade);
extern void formatNoticeTime(char *text, int time);
extern int selectDisplayFont(FontDisplay *display, const char *name);
extern int raceStartupFlags[];
extern const VirtualSlot examinationDispatch[] __asm__("_vt$20ExaminationDisplayer");

extern "C" {
void resetPrizeRaw(void *) __asm__("reset__9PrizeBase");
void drawPrizeRaw(void *) __asm__("draw__9PrizeBase");
void hidePrizeBaseRaw(void *) __asm__("hide__9PrizeBase");
void post__14RaceEventQueueiii(void *, int, int, int);
}

struct LicensePrizeInitLayout {
    unsigned char pad00[144];
    const VirtualSlot *dispatch;
    int primaryIndex;
    int secondaryIndex;
};

struct LicenseSplitFade {
    unsigned char pad00[8];
    signed char mode;
};

struct LicensePrizeView {
    unsigned char pad00[144];
    const VirtualSlot *vptr;
    void destroy(int flags);
};

struct LicensePrizePanelSlot {
    char data[144];
    const VirtualSlot *vtable;
    char state[8];
    void destroy(int flags) {
        const VirtualSlot &slot = vtable[2];
        reinterpret_cast<void (*)(void *, int)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, flags);
    }
};

struct LicensePanel {
    int state;
    const VirtualSlot *dispatch;
    char settings[28];
    void *block;
    char animation[12];
    LicensePrizePanelSlot prizes[3];
};

struct LicensePrizeState {
    unsigned char pad0[140];
    unsigned char active;
    unsigned char pad141[15];
};

struct LicenseExamMessage {
    unsigned char active;
    unsigned char complete;
    unsigned char pad2[2];
    void *vptr;
    int timer;
    unsigned char phase;
    unsigned char pad13[3];
    float background;
    float opacity;
    float prizeOpacity;
    int grade;
    void *message;
    int block;
    unsigned char split[12];
    LicensePrizeState prizes[3];
    LicensePrizeState *current;
    unsigned char notify;
    void start(int grade, void *time, unsigned char notify, void *message, void *index);
};

struct LicenseRaceEvents {
    unsigned char settings[132];
    unsigned char queue[0x820];
};

struct LicenseResult {
    unsigned char active, complete;
    void *dispatch;
    int frames;
    unsigned char phase;
    float background, opacity, prizeOpacity;
    int grade;
    const char *message;
    void *block;
    LicenseSplitTime split;
    LicensePrizeRenderer prizes[3];
    LicensePrizeRenderer *current;
    unsigned char notify;

    int expired() const {
        int done = 0;
        if (frames <= 0) done = 1;
        return done;
    }
    void updateFailure();
    void updateAward(LicenseRaceEvents *race);
    void drawFailure(Surface *surface);
    void drawAward(Surface *surface);
};

struct LicensePrizeLayout {
    unsigned char pad00[0x08];
    int remaining;
    unsigned char pad0c[0x28 - 0x0c];
    LicenseSplitTime splitTime;
    unsigned char pad34[0x208 - 0x34];
    PrizeBase *base;
};

struct PanelColor {
    unsigned char channel[4];
    PanelColor(unsigned char r, unsigned char g, unsigned char b, unsigned char a) {
        channel[0] = r;
        channel[1] = g;
        channel[2] = b;
        channel[3] = a;
    }
    void apply() {
        pglColor((channel[0] | ((unsigned)channel[3] << 24)) |
                 ((channel[2] << 16) | (channel[1] << 8)));
    }
};

namespace gt2k_game {
struct LicenseStatus {
    unsigned char data[204];
    unsigned int flags;
};
LicenseStatus *getGameStatus();
}

extern const VirtualSlot licensePanelDispatch[] __asm__("_vt$26LicenseExaminationMessages");

static inline void drawBackground(Surface *surface) {
    if (raceStartupFlags[0]) {
        float center = surface->width * 0.5f;
        float half = center * 4.0f / 3.0f + 1.0f;
        int x = (int)(center - half);
        int width = (int)(half + half);
        drawHudRectangle(x, 0, width, surface->getDisplayHeight());
    } else {
        int width = surface->width;
        drawHudRectangle(0, 0, width, surface->getDisplayHeight());
    }
}

void drawPrizeRGBA(void *text, int r, int g, int b, int a, int x, int y, int offset) {
    DisplayColor foreground(r, g, b, a);
    DisplayColor shadow(0, 0, 0, a);
    displayPackedColor(&hudFontDisplay, shadow.packed());
    placeDisplayTextInt(&hudFontDisplay, x, y);
    displayFormatted(&hudFontDisplay, static_cast<char *>(text));
    displayPackedColor(&hudFontDisplay, foreground.packed());
    placeDisplayTextInt(&hudFontDisplay, x + offset, y - offset);
    displayFormatted(&hudFontDisplay, static_cast<char *>(text));
}

void drawPrizeColor(void *context, const unsigned char *rgba, int x, int y, int size) {
    drawPrizeRGBA(context, rgba[0], rgba[1], rgba[2], rgba[3], x, y, size);
}

float licenseTextAspect(void) {
    if (raceStartupFlags[0]) {
        return 0.75f;
    }
    return 1.0f;
}

// Draws a centered line one letter at a time. As progress rises from zero to
// one the line fades out from its middle letters toward both ends.
void drawLicenseBanner(const char *text, unsigned int color, unsigned char alpha, int y, float progress) {
    if (!text)
        return;
    char letter[2] = {0};
    int length = strlen(text);
    int x = 320 - (int)(displayWidth(&hudFontDisplay, text) * 0.5f);
    displayTextFlags(&hudFontDisplay, 0);
    placeDisplayTextInt(&hudFontDisplay, x, y);
    for (int i = 0; i < length; ++i) {
        letter[0] = text[i];
        float position = (i + 1) / (float)length * 2.0;
        float opacity;
        if (i < length >> 1)
            opacity = (2.0 - progress * 2.0 - position) * alpha;
        else
            opacity = (0.0 - progress * 2.0 + position) * alpha;
        unsigned char value = opacity < 0.0 ? 0 : opacity > 128.0 ? 128 : (unsigned char)opacity;
        displayPackedColor(&hudFontDisplay, color | value << 24);
        displayFormatted(&hudFontDisplay, letter);
    }
}

void drawConvergingText(const char *str, unsigned int color, unsigned char alpha, float t) {
    if (!str) return;
    displayPackedColor(&hudFontDisplay, color | ((unsigned int)alpha << 24));
    displayTextFlags(&hudFontDisplay, 15);
    int dy = (int)((double)t * 30.0);
    placeDisplayTextInt(&hudFontDisplay, 320, dy + 224);
    displayFormatted(&hudFontDisplay, str);
    if (dy != 0) {
        placeDisplayTextInt(&hudFontDisplay, 320, 224 - dy);
        displayFormatted(&hudFontDisplay, str);
    }
    displayTextFlags(&hudFontDisplay, 0);
}

void LicenseSplitTime::reset(unsigned int value, int index) {
    split = index;
    time = value;
    fade = NoFade;
    opacity = 0.0f;
}

void fadeInLicenseSplitTime(LicenseSplitFade *split) {
    split->mode = 1;
}

void fadeOutLicenseSplitTime(LicenseSplitFade *split) {
    split->mode = 2;
}

void LicenseSplitTime::advance() {
    switch (fade) {
    case NoFade:
        break;
    case FadeIn:
        opacity += RaceDisplayTiming::FrameSeconds;
        if (opacity >= 1.0f) {
            opacity = 1.0f;
            fade = NoFade;
        }
        break;
    case FadeOut:
        opacity -= RaceDisplayTiming::FrameSeconds;
        if (opacity <= 0.0f) {
            opacity = 0.0f;
            fade = NoFade;
        }
        break;
    }
}

void LicenseSplitTime::draw(Surface *, unsigned char r, unsigned char g, unsigned char b, int x, int y) {
    if (opacity == 0.0f || !split) return;
    char text[64];
    formatNoticeTime(text, time);
    selectDisplayFont(&hudFontDisplay, "sw_20");
    displayTextFlags(&hudFontDisplay, 15);
    scaleDisplayText(&hudFontDisplay, licenseTextAspect() * 1.25f, 1.25f);
    DisplayColor color(r, g, b, 128);
    color.setOpacity(opacity);
    drawPrizeColor(text, color.channels, x, y, 2);
    scaleDisplayText(&hudFontDisplay, 1.0f, 1.0f);
    displayTextFlags(&hudFontDisplay, 0);
}

LicensePrize::LicensePrize() {}

LicensePrize::~LicensePrize() {}

// Draws the prize model, then restores the drawing state the text expects.
void LicensePrizeRenderer::render(void *surface, float opacity) {
    displayLicensePrize(reinterpret_cast<PrizeDisplayState *>(this), static_cast<Surface *>(surface), opacity);
    pglDisable(PGL_ALPHA_TEST);
    pglDisable(PGL_BLEND);
    pglDisable(PGL_DEPTH_TEST);
    pglDisable(PGL_DESTINATION_ALPHA_TEST);
    pglDisable(PGL_CULL_FACE);
    pglEnable(PGL_COLOR_CLAMP);
    pglBlendFunc(1, 1, 1, 1);
    pglTexParameter(PGL_TEXTURE_ALPHA, 1);
    pglTexParameter(PGL_TEXTURE_FUNCTION, PGL_MODULATE);
    pglAlphaFunc(PGL_BLEND_ALPHA, 1.0f);
}

LicenseExaminationMessages::LicenseExaminationMessages()
    : waitFrames(-1), phase(0), background(0.0f), opacity(0.0f), prizeOpacity(0.0f),
      message(0), block(0), current(0) {
    block = raceModelArena.alloc();
    char *buffer = (char *)block;
    int misalignment = (int)buffer & 63;
    if (misalignment)
        buffer += misalignment;
    for (int i = 0; i < PrizeCount; ++i) {
        PrizeKey key(0, -1);
        switch (i) {
        case 0:
            key.index = 0;
            break;
        case 1:
            key.index = 1;
            break;
        case 2:
            key.index = 2;
            break;
        }
        LicensePrize &prize = prizes[i];
        prize.active = 0;
        prize.visible = 0;
        prize.load(&key, (int)buffer, PrizeBufferBytes, 1);
        buffer += PrizeBufferBytes;
    }
    current = prizes;
}

void LicenseExaminationMessages::destroy(int flags) {
    LicensePanel *panel = reinterpret_cast<LicensePanel *>(this);
    panel->dispatch = licensePanelDispatch;
    raceModelArena.free(panel->block);
    LicensePrizePanelSlot *first = panel->prizes;
    if (first) {
        LicensePrizePanelSlot *last = first + 3;
        while (first != last)
            (--last)->destroy(0);
    }
    panel->dispatch = examinationDispatch;
    if (flags & 1) __builtin_delete(panel);
}

void LicenseExaminationMessages::startExam(int grade, void *time, unsigned char notify, void *message, void *index) {
    LicenseExamMessage *self = reinterpret_cast<LicenseExamMessage *>(this);
    self->grade = grade;
    self->complete = 0;
    self->phase = 0;
    self->background = 0.0f;
    self->opacity = 0.0f;
    self->prizeOpacity = 0.0f;
    self->active = 1;
    self->message = message;
    self->notify = notify;
    reinterpret_cast<LicenseSplitTime *>(self->split)->reset(reinterpret_cast<unsigned int>(time), reinterpret_cast<int>(index));
    if (self->grade > 0) {
        switch (self->grade) {
        case 1:
            self->current = &self->prizes[0];
            break;
        case 2:
            self->current = &self->prizes[0];
            break;
        case 3:
            self->current = &self->prizes[1];
            break;
        case 4:
        case 5:
        default:
            self->current = &self->prizes[2];
            break;
        }
        resetPrizeRaw(self->current);
        drawPrizeRaw(self->current);
        self->current->active = 0;
    }
}

void LicenseExaminationMessages::stop() {
    LicenseExamMessage *msg = reinterpret_cast<LicenseExamMessage *>(this);
    msg->active = 0;
    if (msg->current) {
        hidePrizeBaseRaw(msg->current);
    }
}

void LicenseExaminationMessages::updateFailure() {
    LicenseResult *self = reinterpret_cast<LicenseResult *>(this);
    switch (self->phase) {
    case 0:
        self->background = 0.0f;
        self->opacity = 0.0f;
        ++self->phase;
    case 1:
        self->background += RaceDisplayTiming::FrameSeconds;
        self->opacity += RaceDisplayTiming::FrameSeconds;
        if (self->background >= 1.0) {
            self->frames = 3 * VideoFrameRate;
            fadeInLicenseSplitTime(reinterpret_cast<LicenseSplitFade *>(&self->split));
            ++self->phase;
        }
        break;
    case 2:
        if (self->expired()) {
            self->background = 1.0f;
            self->opacity = 1.0f;
            ++self->phase;
        }
        break;
    case 3:
        self->background -= RaceDisplayTiming::FrameSeconds;
        self->opacity -= RaceDisplayTiming::FrameSeconds;
        if (self->background < 0.0) {
            self->frames = 2 * VideoFrameRate;
            fadeOutLicenseSplitTime(reinterpret_cast<LicenseSplitFade *>(&self->split));
            self->complete = 1;
            ++self->phase;
        }
        break;
    }
}

void LicenseExaminationMessages::updateAward(LicenseRaceEvents *race) {
    LicenseResult *self = reinterpret_cast<LicenseResult *>(this);
    switch (self->phase) {
    case 0:
        self->background = 0.0f;
        self->opacity = 0.0f;
        ++self->phase;
    case 1:
        self->background += 2.0f / VideoFrameRate;
        if (self->background >= 1.0) {
            self->background = 1.0f;
            switch (self->grade) {
            case 1:
            case 2:
                if (self->notify) {
                    post__14RaceEventQueueiii(race->queue, raceMusicEvent, 29, 0);
                    gt2k_game::getGameStatus()->flags |= 0x20000;
                }
                self->frames = 3 * VideoFrameRate;
                break;
            case 3:
                if (self->notify) {
                    post__14RaceEventQueueiii(race->queue, raceMusicEvent, 30, 0);
                    gt2k_game::getGameStatus()->flags |= 0x40000;
                }
                self->frames = VideoFrameRate / 2;
                break;
            case 4:
            case 5:
                if (self->notify) {
                    post__14RaceEventQueueiii(race->queue, raceMusicEvent, 31, 0);
                    gt2k_game::getGameStatus()->flags |= 0x80000;
                }
                self->frames = VideoFrameRate / 2;
                break;
            }
            ++self->phase;
        }
        break;
    case 2:
        if (self->frames <= 0) {
            ++self->phase;
            self->current->base.show();
            self->prizeOpacity = 0.0f;
            fadeInLicenseSplitTime(reinterpret_cast<LicenseSplitFade *>(&self->split));
        }
        break;
    case 3:
        self->opacity += 2.0f / VideoFrameRate;
        if (self->opacity > 1.0f) {
            self->opacity = 1.0f;
            self->frames = 5 * VideoFrameRate;
            ++self->phase;
        }
        break;
    case 4:
        if (self->expired()) {
            self->complete = 1;
            ++self->phase;
        }
        break;
    case 5:
        break;
    }
    if (self->phase >= 3) {
        self->prizeOpacity += RaceDisplayTiming::FrameSeconds;
        if (self->prizeOpacity > 1.0f) self->prizeOpacity = 1.0f;
    }
}

void LicenseExaminationMessages::advancePrize() {
    LicensePrizeLayout *p = reinterpret_cast<LicensePrizeLayout *>(this);
    p->base->draw();
    --p->remaining;
    p->splitTime.advance();
}

void LicenseExaminationMessages::drawAward(Surface *surface) {
    LicenseResult *self = reinterpret_cast<LicenseResult *>(this);
    unsigned char alpha = (unsigned char)(unsigned int)(self->opacity * 128.0f);
    pglAlphaFunc(100, self->background / 3.0f);
    PanelColor panel(0, 0, 0, 128);
    panel.apply();
    drawBackground(surface);
    pglEnable(4);
    pglAlphaFunc(68, 0.0f);
    pglDisable(8);
    self->current->render(surface, self->prizeOpacity);
    DisplayColor color(0x9aff9a);
    if (self->grade > 0) {
        switch (self->grade) {
        case 1: case 2: color = DisplayColor(0xd7ff); break;
        case 3: color = DisplayColor(0xe0eee0); break;
        case 4: case 5: color = DisplayColor(0x7a96d0); break;
        }
    }
    const char *name = licensePrizeName(self->current->grade);
    selectDisplayFont(&hudFontDisplay, "sw_20");
    displayTextFlags(&hudFontDisplay, 15);
    scaleDisplayText(&hudFontDisplay, licenseTextAspect() * 1.25f, 1.25f);
    drawPrizeRGBA((void *)name, color.channels[0], color.channels[1], color.channels[2], alpha, 320, 336, 2);
    displayTextFlags(&hudFontDisplay, 0);
    scaleDisplayText(&hudFontDisplay, 1.0f, 1.0f);
    self->split.draw(surface, color.channels[0], color.channels[1], color.channels[2], 320, 112);
}

void LicenseExaminationMessages::drawFailure(Surface *surface) {
    LicenseResult *self = reinterpret_cast<LicenseResult *>(this);
    unsigned char shade = (unsigned char)(unsigned int)(self->background * 128.0f) >> 1;
    unsigned char alpha = (unsigned char)(unsigned int)(self->opacity * 128.0f);
    selectDisplayFont(&hudFontDisplay, "sw_20");
    pglAlphaFunc(66, 0.0f);
    PanelColor panel(160, 160, 255, shade);
    panel.apply();
    drawBackground(surface);
    pglAlphaFunc(68, 0.0f);
    DisplayColor color(0x40c0a0);
    scaleDisplayText(&hudFontDisplay, licenseTextAspect() * 1.5f, 1.5f);
    unsigned int rgb = color.packed();
    drawConvergingText(self->message, rgb, alpha, 1.0 - self->opacity);
    scaleDisplayText(&hudFontDisplay, 1.0f, 1.0f);
    self->split.draw(surface, color.channels[0], color.channels[1], color.channels[2], 320, 140);
}

int LicenseExaminationMessages::currentPhase() const {
    return phase;
}

void LicenseExaminationMessages::advancePhase() {
    ++phase;
}

void LicenseExaminationMessages::setPhase(int value) {
    phase = value;
}
