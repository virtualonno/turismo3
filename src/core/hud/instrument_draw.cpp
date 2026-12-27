#pragma implementation "race_instruments.h"
#include <new>
#include "ee_hw.h"
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_matrix.h"
#include "core/graphics/pgl_packet.h"
#include "core/graphics/texture_directory.h"
#include "core/graphics/vram.h"
#include "core/hud/back_panel.h"
#include "core/hud/hud_texture.h"
#define GT3_EMIT_RACE_DISPLAY_BASE_RTTI
#include "core/hud/race_display_base.h"
#include "core/hud/race_instruments.h"
#include "core/hud/race_messages.h"
#include "core/hud/value_displays.h"
#include "core/race/race_units.h"
#include "core/system/embedded_release.h"
#include "core/system/pdistd_print_format.h"
#include "core/system/video_mode.h"
#include "core/system/virtual_slot.h"
#include "display_object_lifetime.h"
#include "display_text_format.h"
#include "gt3/compiler.h"
#include "gt3/edition.h"
#include "instrument_text.h"
#include "notice_label.h"
#include "race_display_timing.h"
#include <string.h>
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include "core/hud/race_hud_types.h"

extern int raceStartupFlags[];
extern "C" void setModelBlendFactors(int func, int reference);
extern "C" void pglDrawLine(const float *start, const float *end);
extern "C" float *allocateHudVertices(int count);
extern "C" void submitHudStrip(float *vertices, void *normals, void *colors, void *texCoords, int count);
extern "C" void __rtti_si(void *, const char *, void *);
extern int displayObjectType[2] __asm__("__ti21RaceDisplayObjectBase");
extern "C" void setMessageFont(void *, const char *);
extern "C" void setNoticeFont(void *, const char *);

void selectHudTexture(HudTextureSlot *slot, const char *name);
void drawSizedHudTexture(HudTexEnv *texture, float x, float y, float w, float h, int alignX, int alignY);
void drawHudFrame(int x, int y, int width, int height, int border);
const char *formatRankOrdinal(int rank);
int fontGlyphBearingX(unsigned);
int fontGlyphBearingY(unsigned);
float textLayoutScaleX(unsigned);
float textLayoutHorizontalScale(unsigned);

#if !GT3_LOCALIZED_TEXT
extern const char *lapDisplayLabel;
extern const char *rankDisplayLabels[9];
#endif

struct SteeringLinesData {
    float coords[6];
    char steeringName[16];
    char tireGaugeName[16];
    char replayL2Name[16];
    char replayR2Name[16];
    char replayTraditionalName[24];
    char replayBroadcastName[24];
    char replayAvantgardeName[24];
    char replayCrslineName[24];
    char replayDriverName[24];
};

extern const SteeringLinesData steeringLines __attribute__((aligned(8)));

static inline float eeMaxf(float a, float b) {
    return ee_max_s(a, b);
}

static inline float timeMargin(int alignment) {
    float margin = 0.0f;
    if (raceStartupFlags[0]) margin = 106.66667f;
    if (alignment == 4) return -margin;
    if (alignment == 5) return margin;
    return 0.0f;
}

// Japan always passes 4 for the pedal gauges; the later builds pass the display's own setting.
static inline int pedalGaugeAlignment(const RaceDisplayObjectBase *monitor) {
#if GT3_REVISED_HUD_EVENTS
    return monitor->alignX;
#else
    return 4;
#endif
}

struct TransitionCursor {
    int phase;
    int frame;
    float elapsed;
};

struct HudMiniLogo {
    int fields[2];
    float alpha;
    HudTexEnv *texture;
};

struct TimeReadoutView : DisplayObjectHeader {
    unsigned color;
    HudTexEnv *icon;
    float labelWidth;
    char label[32];
    int time;
};

struct LapHistoryView : DisplayObjectHeader {
    int completed, count, lines;
    int times[8];
    float scale;
};

struct NoticeMessageSlot : DisplayObjectHeader {
    float elapsed, duration;
    int settings[4];
    float progress;
    int style[5];
    char text[64];

    void show(const char *message, float seconds, float delay) __asm__("show__14DisplayMessagePCcff");
    int expired() const { return elapsed >= duration; }
    void makeVisible(int flag) { visible = flag; }
};

struct MessageText : DisplayObjectHeader {
    float elapsed, duration;
    float fadeIn, fadeOut;
    unsigned color;
    int blinkFrames;
    float textWidth, textScale;
    char font[16];
};

struct DisplayInstrument {
    unsigned char state[20];
    const VirtualSlot *vtable;
    unsigned char tail[136 - 24];
};

struct DisplayInstrumentPanel {
    unsigned char reserved[36];
    float firstFlash;
    float secondFlash;
    unsigned char reserved2c[60 - 44];
    DisplayInstrument instruments[8];

    void update();
};

struct NoticeLabelFull : DisplayObjectHeader {
    int offsetX, offsetY;
    unsigned color;
    float delay, duration;
    char font[16];
    NoticeMessageSlot messages[8];
};

struct DisplayPhase {
    unsigned char base[28];
    unsigned char phase;
};

struct IndicatorLights : DisplayObjectHeader {
    signed char flags[4];
    signed char phase;
};

struct DisplayFlashTimer {
    unsigned char reserved[36];
    float remaining;

    void tick();
};

struct ReplayModeState {
    int fields[8];
    HudTexEnv *texture;
    float time;
    int mode;
};

extern "C" void **initDisplayTransition(void **state) {
    state[0] = 0;
    state[1] = 0;
    state[2] = 0;
    state[3] = 0;
    return state;
}

void resetDisplayTransition(TransitionCursor *transition) __asm__("resetDisplayTransition__FP17DisplayTransition");
void resetDisplayTransition(TransitionCursor *transition) {
    transition->phase = 0;
    transition->frame = 0;
    transition->elapsed = 0.0f;
}

void advanceDisplayTransition(TransitionCursor *transition) __asm__("advanceDisplayTransition__FP17DisplayTransition");
void advanceDisplayTransition(TransitionCursor *transition) {
    const int fps = VideoFrameRate;
    const float step = 1.0f / (2 * fps);
    switch (transition->phase) {
    case 0:
        ++transition->phase;
        transition->frame = 3 * fps;
        // Fall through: count the first frame immediately.
    case 1:
        if (--transition->frame < 0) ++transition->phase;
        break;
    case 2:
        transition->elapsed += step;
        if (transition->elapsed > 1.0f) {
            transition->elapsed = 1.0f;
            ++transition->phase;
            transition->frame = 30 * fps;
        }
        break;
    case 3:
        if (--transition->frame < 0) ++transition->phase;
        break;
    case 4:
        transition->elapsed -= step;
        if (transition->elapsed < 0.0f) {
            transition->elapsed = 0.0f;
            ++transition->phase;
        }
        break;
    case 5:
        transition->phase = 1;
        transition->frame = 30 * fps;
        break;
    }
}

void drawMiniLogo(HudMiniLogo *logo) {
    pglColor4f(1.0f, 1.0f, 1.0f, logo->alpha);
    if (!logo->texture)
        logo->texture = displayTexture("gt_logo_mini");
    drawHudTexture(logo->texture, 620.0f, 420.0f, 5, 1);
}

RaceLapDisplay::RaceLapDisplay() {
    alignX = 1;
    labelWidth = 0.0f;
    totalLaps = 0;
    currentLap = 0;
    alignY = 0;
}

// Japan has a fixed "Lap" label; the other releases take it from the translated
// race messages.
void RaceLapDisplay::v05() {
    if (currentLap <= 0) return;
    switchDisplayFont(&hudFontDisplay, "sw_20");
    displayPackedColor(&hudFontDisplay, 0x801880d0);
    float offset = 0.0f;
    if (raceStartupFlags[0]) offset = 106.66667f;
    float right = x + offset;
    float baseline = y;
    int lap = currentLap;
    if (lap > 9999) lap = 9999;
    char text[32];
    if (totalLaps > 0) pdistd::sprintf(text, "%d/%d", lap, totalLaps);
    else pdistd::sprintf(text, "%d", lap);
    float scale = 1.0f / displayScaleX(&hudFontDisplay);
    float width = displayWidth(&hudFontDisplay, text);
    displayPoint(&hudFontDisplay, right - width * scale, baseline, 0.0f);
    displayEncoded(&hudFontDisplay, text);
    switchDisplayFont(&hudFontDisplay, "sw_16");
#if GT3_LOCALIZED_TEXT
    const char *lapDisplayLabel = RaceDisplayTranslations[RaceMessage::LapCountLabel];
#endif
    if (labelWidth == 0.0f) labelWidth = displayWidth(&hudFontDisplay, lapDisplayLabel);
    displayPoint(&hudFontDisplay, right - (width + 10.0f + labelWidth) * scale, baseline, 0.0f);
    displayEncoded(&hudFontDisplay, lapDisplayLabel);
}

#if !GT3_LOCALIZED_TEXT
const char *lapDisplayLabel = "Lap";
const char *rankDisplayLabels[9] = {
    "1st", "2nd", "3rd", "4th", "5th", "6th", "7th", "8th", "9th"
};
#endif

RaceRankDisplay::RaceRankDisplay() {
    scale = 1.0f;
    rank = 0;
}

// Japan caps the rank at ninth. The export displays share the twelve-place
// ordinal formatter with the record screen.
void RaceRankDisplay::v05() {
#if !GT3_LOCALIZED_TEXT
    if (rank <= 0) return;
#endif
    switchDisplayFont(&hudFontDisplay, "rank#1");
    scaleDisplayText(&hudFontDisplay, scale, scale);
    forwardTextSpacing(&hudFontDisplay, 3.0f, 0.0f);
#if GT3_LOCALIZED_TEXT
    int left = x, top = y;
    const char *label = formatRankOrdinal(rank);
#define GT3_RANK_LABEL label
#else
    int top = y, left = x;
    int index = rank - 1;
    if (index > 8) index = 8;
#define GT3_RANK_LABEL rankDisplayLabels[index]
#endif
    placeDisplayTextInt(&hudFontDisplay, left + 4, top + 4);
    displayPackedColor(&hudFontDisplay, 0x60000000);
    displayEncoded(&hudFontDisplay, GT3_RANK_LABEL);
    placeDisplayTextInt(&hudFontDisplay, left, top);
    displayPackedColor(&hudFontDisplay, 0x801880d0);
    displayEncoded(&hudFontDisplay, GT3_RANK_LABEL);
#undef GT3_RANK_LABEL
    scaleDisplayText(&hudFontDisplay, 1.0f, 1.0f);
    forwardTextSpacing(&hudFontDisplay, 0.0f, 0.0f);
}

RaceGearDisplay::RaceGearDisplay() {
    offsetX = -24;
    enabled = 1;
    gear = 0;
    suggestedGear = 0;
    flashing = 0;
    offsetY = 0;
}

void RaceGearDisplay::advance() {
    const int step = 255 / (VideoFrameRate / 10);
    if (flashing)
        flashPhase += step;
    else
        flashPhase = 0;
    suggestionPhase += step;
}

static const char *gearDisplayFont = "gearr#1";

void RaceGearDisplay::v05() {
    switchDisplayFont(&hudFontDisplay, gearDisplayFont);
    int width = fontGlyphBearingX((unsigned)&hudFontDisplay);
    int height = fontGlyphBearingY((unsigned)&hudFontDisplay);
    int cx = alignedDisplayPosition(x, w, alignX) + (w >> 1);
    int cy = alignedDisplayPosition(y, h, alignY) + (h >> 1);
    int baseline = cy + (height >> 1);
    displayPointInt(&hudFontDisplay, cx - width, baseline, 0);
    displayPackedColor(&hudFontDisplay, 0x30000000);
    beginDisplayPass(&hudFontDisplay);
    displayEncoded(&hudFontDisplay, "8\r1\r");
    unsigned color = gear > 0 ? 0x801880d0 : 0x800000f0;
    if (!enabled) color = (color & 0xfffffffeU) >> 1;
    displayPackedColor(&hudFontDisplay, color);
    displayString(&hudFontDisplay, (const char *)(gear > 0 ? gear + '0' : 'R'));
    displayPointInt(&hudFontDisplay, cx, baseline, 0);
    displayPackedColor(&hudFontDisplay, 0x30000000);
    displayEncoded(&hudFontDisplay, " > H\r");
    if (suggestedGear > 0) {
        int show = (blinkSuggestion ^ 1) | ((signed char)suggestionPhase > 0);
        displayPackedColor(&hudFontDisplay, show
                            ? 0x800000f0 : 0x80000000);
        displayEncoded(&hudFontDisplay, " > ");
        displayString(&hudFontDisplay, (const char *)(suggestedGear + 64));
    }
    displayPointInt(&hudFontDisplay, cx + offsetX, baseline + offsetY, 0);
    displayPackedColor(&hudFontDisplay, (signed char)flashPhase > 0 ? 0x800000ff : 0x80000000);
    displayString(&hudFontDisplay, (const char *)(':'));
}

RaceDigitalSpeedmeter::RaceDigitalSpeedmeter() {
    speed = 0;
    unitX = 0;
    unitY = 0;
}

static const char *digitalSpeedFont = "speed";

// The Japanese speed font includes the unit glyph. Other versions draw
// the selected unit as a separate label.
void RaceDigitalSpeedmeter::v05() {
    if (speed < 0) speed = -speed;
    int left = alignedDisplayPosition(x, 0, alignX);
    displayPackedColor(&hudFontDisplay, 0x801880d0);
    displayPointInt(&hudFontDisplay, left, y, 0);
    displayTextFlags(&hudFontDisplay, 2);
    switchDisplayFont(&hudFontDisplay, digitalSpeedFont);
    displayFormatted(&hudFontDisplay, "%3d", speed);
    displayPointInt(&hudFontDisplay, left + unitX, y + unitY, 0);
#if GT3_CONVERTED_UNITS
    switchDisplayFont(&hudFontDisplay, "sw_12");
    displayEncoded(&hudFontDisplay, raceUnits.speedLabel());
#else
    displayString(&hudFontDisplay, (const char *)(';'));
#endif
    displayTextFlags(&hudFontDisplay, 0);
}

RaceOdometer::RaceOdometer() {
    distance = 0;
    setDigits(6);
}

static const char *odometerFont = "odo#1";

void RaceOdometer::v05() {
    displayPackedColor(&hudFontDisplay, 0x80c0c062);
    switchDisplayFont(&hudFontDisplay, odometerFont);
    char text[32];
    pdistd::sprintf(text, format, distance);
    float width = textWidth;
    if (width == 0.0f)
        width = textWidth = displayWidth(&hudFontDisplay, text) / displayScaleX(&hudFontDisplay);
    float left = alignedDisplayPosition((float)x, width, alignX);
    displayPoint(&hudFontDisplay, left, y, 0.0f);
    displayEncoded(&hudFontDisplay, text);
}

void RaceOdometer::setDigits(int digits) {
    pdistd::sprintf(format, "%%0%dd", digits);
    textWidth = 0.0f;
}

RaceValueDisplayBase::RaceValueDisplayBase() {
    color = 0x801880d0;
    valueFormat = 0;
    setText("");
}

void RaceValueDisplayBase::setText(const char *value) {
    copyDisplayText(label, value, sizeof(label));
    labelWidth = 0.0f;
}

RaceTimeDisplay::RaceTimeDisplay() {
    time = -1;
}

void drawTimeReadout(TimeReadoutView *display) __asm__("drawTimeReadout__FP11TimeReadout");
void drawTimeReadout(TimeReadoutView *display) {
    displayPackedColor(&hudFontDisplay, display->color);
    displayTextFlags(&hudFontDisplay, 2);
    switchDisplayFont(&hudFontDisplay, "sw_16");
    char text[16];
    formatNoticeTime(text, display->time);

    float offset = timeMargin(display->alignX);
    float x = display->x + offset, y = display->y;
    displayPoint(&hudFontDisplay, x, y, 0.0f);
    displayFormatted(&hudFontDisplay, text);
    float scale = 1.0f / displayScaleX(&hudFontDisplay);
    float width = maximum(displayWidth(&hudFontDisplay, text) * scale, 90.0f) + 10.0f;
    if (display->icon) {
        endDisplayPass(&hudFontDisplay);
        pglColor(0x80ffffff);
        drawHudTexture(display->icon, x - (int)width + display->width,
                       display->y + display->height, 1, 2);
        width += ((display->icon->tex->clamp >> 14) & 1023) + 1;
    }
    switchDisplayFont(&hudFontDisplay, "sw_12");
    if (display->labelWidth == 0.0f)
        display->labelWidth = displayWidth(&hudFontDisplay, display->label) * scale;
    displayPackedColor(&hudFontDisplay, display->color);
    displayPoint(&hudFontDisplay, x - width - display->labelWidth, y, 0.0f);
    displayEncoded(&hudFontDisplay, display->label);
    displayTextFlags(&hudFontDisplay, 0);
}

RaceLapTimesDisplay::RaceLapTimesDisplay() {
    reset();
    lines = 3;
    scale = 0.8f;
}

void RaceLapTimesDisplay::reset() {
    completed = 0;
    count = 0;
}

void drawLapHistory(LapHistoryView *display) __asm__("drawLapHistory__FP10LapHistory");
void drawLapHistory(LapHistoryView *display) {
    float widest = 90.0f;
    displayPackedColor(&hudFontDisplay, 0x801880d0);
    displayTextFlags(&hudFontDisplay, 2);
    switchDisplayFont(&hudFontDisplay, "sw_16");
    float height = fontGlyphBearingY((unsigned)&hudFontDisplay) * display->scale;
    int start = display->count - display->lines;
    if (start < 0) start = 0;
    float scale = 1.0f / displayScaleX(&hudFontDisplay);
    float x = display->x + timeMargin(display->alignX);
    float y = display->y;
    for (int i = start; i < start + display->lines; ++i) {
        char text[16];
        formatNoticeTime(text, i < display->count ? display->times[i] : -1);
        float width = displayWidth(&hudFontDisplay, text);
        widest = maximum(widest, width);
        displayPoint(&hudFontDisplay, x - width * scale, y, 0.0f);
        displayEncoded(&hudFontDisplay, text);
        y += height;
    }

    switchDisplayFont(&hudFontDisplay, "sw_12");
    int firstLap = display->completed - display->lines + 1;
    if (firstLap < 1) firstLap = 1;
    widest = (widest + 10.0f) * textLayoutScaleX((unsigned)&hudFontDisplay);
    x -= widest;
    y = display->y;
    for (int i = firstLap; i < firstLap + display->lines; ++i) {
        displayPoint(&hudFontDisplay, x, y, 0.0f);
        displayFormatted(&hudFontDisplay, "%d", i);
        y += height;
    }
    displayTextFlags(&hudFontDisplay, 0);
}

void RaceLapTimesDisplay::append(unsigned int time) {
    if (count >= Capacity) {
        for (int i = 0; i < Capacity - 1; ++i)
            times[i] = times[i + 1];
        --count;
    }
    times[count] = time;
    ++count;
    ++completed;
}

void RaceLapTimesDisplay::setCurrentTime(unsigned int time) {
    int index = count;
    if (index >= Capacity)
        index = Capacity - 1;
    times[index] = time;
}

RaceMessageDisplay::RaceMessageDisplay() {
    elapsed = 0.0f;
    duration = 0.0f;
    offsetX = 0.0f;
    offsetY = 0.0f;
    fadeFrames = 0;
    visible = 0;
    show("", elapsed, elapsed);
    color = 0x80d0d0d0;
    setMessageFont(this, "sw_16");
}

// A zero duration keeps the display active indefinitely.
int RaceMessageDisplay::isActive() const {
    return visible && (duration == 0.0f ||
        (duration > 0.0f && elapsed >= 0.0f && elapsed <= duration));
}

void RaceMessageDisplay::advance() {
    if (elapsed < duration)
        elapsed += RaceDisplayTiming::FrameSeconds;
    if (duration >= 0.0f && fadeFrames > 0)
        --fadeFrames;
}

void RaceMessageDisplay::v05() {
    if (!isActive() || ((fadeFrames / (RaceDisplayTiming::FadeFrames / 2)) & 1))
        return;
    if (text[0] != '@') {
        switchDisplayFont(&hudFontDisplay, font);
        if (textWidth == 0.0f) {
            float width = displayWidth(&hudFontDisplay, text);
            textWidth = width / textLayoutHorizontalScale((unsigned)&hudFontDisplay);
            textScale = 1.0f;
            if (w > 0) {
                textScale = minimum(1.0f, w / textWidth);
                textWidth *= textScale;
            }
        }
        float opacity = 1.0f;
        if (offsetX > 0.0f && elapsed < offsetX)
            opacity = elapsed / offsetX;
        if (offsetY > 0.0f && elapsed > offsetX)
            opacity = (duration - elapsed) / offsetY;
        opacity = clamp(opacity * opacity, 0.0f, 1.0f);
        displayPackedColor(&hudFontDisplay, (color & 0xffffff) |
                           ((int)((color >> 24) * opacity) << 24));
        float left = alignedDisplayPosition((float)x, textWidth, alignX);
        displayPoint(&hudFontDisplay, left, y, 0.0f);
        scaleDisplayText(&hudFontDisplay, textScale, 1.0f);
        displayEncoded(&hudFontDisplay, text);
        scaleDisplayText(&hudFontDisplay, 1.0f, 1.0f);
    } else {
        endDisplayPass(&hudFontDisplay);
        pglColor(color);
        HudTexEnv *texture = displayTexture(text + 1);
        drawHudTexture(texture, x, y, alignX, alignY);
    }
}

void RaceMessageDisplay::show(const char *message, float seconds, float delay) {
    if (seconds > 0.0f) {
        duration = seconds;
        elapsed = -delay;
    }
    if (message)
        copyDisplayText(text, message, sizeof(text));
    textWidth = 0.0f;
}

extern "C" void setMessageFont(void *message, const char *name) {
    strcpy(static_cast<MessageText *>(message)->font, name);
}

RaceEventDisplay::RaceEventDisplay() {
    reset();
    color = 0x802bcc49;
    setNoticeFont(this, "sw_16");
}

void RaceEventDisplay::reset() {
    first = 0;
    count = 0;
    for (int i = 0; i < 8; ++i)
        messages[i].clear();
    delay = 0.0f;
    duration = 0.0f;
}

void DisplayInstrumentPanel::update() {
    DisplayInstrument *inst = instruments;
    const VirtualSlot *const *vp = &instruments[0].vtable;
    for (int i = 7; i >= 0; --i) {
        const VirtualSlot &slot = (*vp)[4];
        vp = reinterpret_cast<const VirtualSlot *const *>(
            reinterpret_cast<const char *>(vp) + sizeof(DisplayInstrument));
        reinterpret_cast<void (*)(void *)>(slot.function)(
            reinterpret_cast<char *>(inst) + slot.adjust);
        ++inst;
    }
    firstFlash = eeMaxf(firstFlash - 1.0f / VideoFrameRate, 0.0f);
    secondFlash = eeMaxf(secondFlash - 1.0f / VideoFrameRate, 0.0f);
}

void RaceEventDisplay::v05() {
    for (int i = 0; i < 8; ++i)
        reinterpret_cast<RaceDisplayObjectBase *>(&messages[i])->v05();
}

void showNoticeLabel(NoticeLabel *labelPtr, const char *text, float seconds, float delay) {
    NoticeLabelFull *label = reinterpret_cast<NoticeLabelFull *>(labelPtr);
    for (int i = 0; i < 8; ++i) {
        NoticeMessageSlot *message = &label->messages[i];
        if (message->expired()) {
            message->settings[2] = label->color;
            message->makeVisible(1);
            setMessageFont(message, label->font);
            reinterpret_cast<RaceDisplayObjectBase *>(message)->setPos(
                label->x + label->offsetX, label->y + label->offsetY);
            reinterpret_cast<RaceDisplayObjectBase *>(message)->setSize(label->width, label->height);
            reinterpret_cast<RaceDisplayObjectBase *>(message)->setAlign(label->alignX, label->alignY);
            if (delay == 0.0f) {
                delay = label->duration;
                label->duration = delay + seconds;
            } else {
                delay = maximum(delay, 0.0f);
                delay += label->delay;
                label->duration = maximum(label->duration, delay + seconds);
            }
            label->delay = delay;
            message->show(text, seconds, delay);
            break;
        }
    }
    label->offsetX = 0;
    label->offsetY = 0;
}

extern "C" void setNoticeFont(void *notice, const char *name) {
    strcpy(static_cast<NoticeLabel *>(notice)->font, name);
}

RaceIndicators::RaceIndicators() {
    flags[0] = 0;
    flags[1] = 0;
    flags[2] = 0;
    flags[3] = 0;
}

unsigned int advanceRaceIndicators(unsigned int display) {
    const int phaseStep = HudIndicatorBlinkPhaseStep;
    unsigned char &phase = ((DisplayPhase *)display)->phase;
    unsigned int next = phase + phaseStep;
    phase = next;
    return next;
}

// The warning lights are glyphs of the odometer's font.
static const char *indicatorFont = "odo#1";

void drawIndicatorLights(IndicatorLights *lights) {
    switchDisplayFont(&hudFontDisplay, indicatorFont);
    if (lights->width <= 0) {
        float width = displayWidth(&hudFontDisplay, "! \" # $");
        lights->width = (int)(width / textLayoutHorizontalScale((unsigned)&hudFontDisplay));
    }
    int left = alignedDisplayPosition(lights->x, lights->width, lights->alignX);
    int top = alignedDisplayPosition(lights->y, lights->height, lights->alignY);
    displayPointInt(&hudFontDisplay, left, top, 0);
    int blink = lights->phase > 0;
    displayPackedColor(&hudFontDisplay,
                       ((lights->flags[0] == 1) | (lights->flags[0] == 2 ? blink : 0))
                       ? 0x802bcc49 : 0x40000000);
    displayString(&hudFontDisplay, (const char *)'!');
    displayString(&hudFontDisplay, (const char *)' ');
    displayPackedColor(&hudFontDisplay,
                       ((lights->flags[1] == 1) | (lights->flags[1] == 2 ? blink : 0))
                       ? 0x8014b8ff : 0x40000000);
    displayString(&hudFontDisplay, (const char *)'"');
    displayString(&hudFontDisplay, (const char *)' ');
    displayPackedColor(&hudFontDisplay, lights->flags[2] ? 0x800000f0 : 0x40000000);
    displayString(&hudFontDisplay, (const char *)'#');
    displayString(&hudFontDisplay, (const char *)' ');
    displayPackedColor(&hudFontDisplay, lights->flags[3] ? 0x800000f0 : 0x40000000);
    displayString(&hudFontDisplay, (const char *)'$');
}

RaceBackPanel::RaceBackPanel() {
}

void chooseBackPanel(HudBackPanel *object, int panel) {
    object->panel = panel;
    if (panel < 63) {
        char name[128];
        pdistd::sprintf(name, "panel_%d", panel);
        selectHudTexture(object, name);
    }
}

void drawBackPanel(HudBackPanel *panel);
void drawPanelFrame(HudBackPanel *panel);
void drawPanelOverlay(HudBackPanel *panel);

void renderHudBackPanel(HudBackPanel *panel) {
    endDisplayPass(&hudFontDisplay);
    if (panel->panel < 64) {
        drawBackPanel(panel);
    } else {
        switch (panel->panel) {
        case 64: drawPanelFrame(panel); break;
        case 65: drawPanelOverlay(panel); break;
        }
    }
}

void drawBackPanel(HudBackPanel *panel) {
    drawSizedHudTexture(panel->texture, panel->x, panel->y, panel->width, panel->height,
                        panel->alignX, panel->alignY);
}

void drawPanelFrame(HudBackPanel *panel) {
    pglColor(0x40000000);
    int x = alignedDisplayPosition(panel->x, panel->width, panel->alignX);
    int y = alignedDisplayPosition(panel->y, panel->height, panel->alignY);
    drawHudFrame(x, y, panel->width, panel->height, 3);
}

void drawPanelOverlay(HudBackPanel *panel) {
    pglColor(0x40000000);
    float x = alignedDisplayPosition(panel->x, panel->width, panel->alignX);
    float y = alignedDisplayPosition(panel->y, panel->height, panel->alignY);
    float width = panel->width;
    float height = panel->height;
    float inset = width * 0.15f;
    float cut = height * 0.7f;
    float *v = allocateHudVertices(6);
    v[0] = x + 3.0f;
    v[1] = y;
    v[2] = 0.0f;
    v[3] = x + width - 3.0f;
    v[4] = y;
    v[5] = 0.0f;
    v[6] = x;
    v[7] = y + 3.0f;
    v[8] = 0.0f;
    v[9] = x + width;
    v[10] = y + 3.0f;
    v[11] = 0.0f;
    v[12] = x;
    v[13] = y + height - cut;
    v[14] = 0.0f;
    v[15] = x + width;
    v[16] = y + height - cut;
    v[17] = 0.0f;
    v[18] = x + inset;
    v[19] = y + height;
    v[20] = 0.0f;
    v[21] = x + width - inset;
    v[22] = y + height;
    v[23] = 0.0f;
    submitHudStrip(v, 0, 0, 0, 8);
}

RaceABMonitor::RaceABMonitor() {
    acceleratorGauge = 0;
    brakeGauge = 0;
    accelerator = 0.0f;
    brake = 0.0f;
}

void RaceABMonitor::v05() {
    endDisplayPass(&hudFontDisplay);
    if (!acceleratorGauge) acceleratorGauge = displayTexture("accel_gage");
    // The pair shares the same inclusive GS clamp bounds.
    int width = ((acceleratorGauge->tex->clamp >> 14) & 0x3ff) + 1;
    int height = ((acceleratorGauge->tex->clamp >> 34) & 0x3ff) + 1;
    {
        pglColor(0x80202020);
        int left = alignedDisplayPosition(x + w, 0, pedalGaugeAlignment(this));
        int bottom = y;
        int fill = (int)(height * accelerator);
        drawHudRectangle(left, bottom - height, width, height);
        pglColor(0x802bcc49);
        drawHudRectangle(left, bottom - fill, width, fill);
        pglColor(0x80ffffff);
        drawHudTexture(acceleratorGauge, left, bottom - height, 0, 0);
    }

    if (!brakeGauge) brakeGauge = displayTexture("brake_gage");
    {
        pglColor(0x80202020);
        int left = alignedDisplayPosition(x, 0, pedalGaugeAlignment(this));
        int bottom = y;
        int fill = (int)(height * brake);
        drawHudRectangle(left, bottom - height, width, height);
        pglColor(0x800000f0);
        drawHudRectangle(left, bottom - fill, width, fill);
        pglColor(0x80ffffff);
        drawHudTexture(brakeGauge, left, bottom - height, 0, 0);
    }
}

extern const SteeringLinesData steeringLines __attribute__((aligned(8))) = {
    { 0.0f, -1.0f, 0.0f, 0.0f, -1.79f, 0.0f },
    "steering",
    "tire_gage",
    "replay_mode_l2",
    "replay_mode_r2",
    "replay_mode_traditional",
    "replay_mode_broadcast",
    "replay_mode_avantgarde",
    "replay_mode_crsline",
    "replay_mode_driver",
};

RaceSteeringDisplay::RaceSteeringDisplay() {
    gauge = 0;
    angle = 0.0f;
}

void RaceSteeringDisplay::v05() {
    endDisplayPass(&hudFontDisplay);
    if (!gauge) gauge = displayTexture(steeringLines.steeringName);
    pglPushMatrix();
    pglColor(0x80d0d0d0);
    translateModel(alignedDisplayPosition(x, 0, pedalGaugeAlignment(this)), y, 0.0f);
    pglPushMatrix();
    scaleModel(24.0f, 24.0f, 1.0f);
    const float *line = steeringLines.coords;
    for (int i = 0; i < 1; ++i, line += 6)
        pglDrawLine(line, line + 3);
    pglPopMatrix();
    pglRotateZ(angle * -90.0f);
    pglColor(0x80ffffff);
    drawHudTexture(gauge, 0.0f, -43.0f, 2, 0);
    pglPopMatrix();
}

RaceTireWearDisplay::RaceTireWearDisplay() {
    gauge = 0;
    for (int i = 0; i < 4; ++i) {
        colors[i] = 0x80202020;
        enabled[i] = 0;
    }
}

void RaceTireWearDisplay::v05() {
    endDisplayPass(&hudFontDisplay);
    pglEnable(4);
    pglDisable(6);
    pglTexParameter(2, 0);
    pglTexParameter(3, 0);
    if (!gauge) gauge = displayTexture(steeringLines.tireGaugeName);
    unsigned char factor = 5;
    for (int i = 0; i < 4; ++i) {
        setModelBlendFactors(4, factor);
        pglColor(colors[i]);
        drawHudTexture(gauge, x, y, alignX, alignY);
        setModelBlendFactors(5, (unsigned char)(factor + 40));
        pglColor(enabled[i] ? 0x800000f0 : 0x80202020);
        drawHudTexture(gauge, x, y, alignX, alignY);
        factor += 5;
    }
    pglDisable(4);
    pglEnable(6);
    pglTexParameter(2, 1);
    pglTexParameter(3, 1);
}

RaceSpeedDisplay::RaceSpeedDisplay() {
    speed = -1.0f;
}

void RaceSpeedDisplay::v05() {
    char text[32];
    displayPackedColor(&hudFontDisplay, color);
    displayTextFlags(&hudFontDisplay, 2);
    float right = alignedDisplayPosition(x, 0, alignX);
    float baseline = y;
    displayPoint(&hudFontDisplay, right, baseline, 0.0f);
    switchDisplayFont(&hudFontDisplay, "sw_12");
    const char *unit = raceUnits.speedLabel();
    displayFormatted(&hudFontDisplay, unit);
    float scale = 1.0f / displayScaleX(&hudFontDisplay);
    float width = displayWidth(&hudFontDisplay, unit) * scale;
    switchDisplayFont(&hudFontDisplay, "sw_16");
    formatDisplaySpeed(text, raceUnits.speed(speed));
    displayPoint(&hudFontDisplay, right - width, baseline, 0.0f);
    displayFormatted(&hudFontDisplay, text);
    width = maximum(width + displayWidth(&hudFontDisplay, text) * scale, 90.0f) + 10.0f;
    switchDisplayFont(&hudFontDisplay, "sw_12");
    if (labelWidth == 0.0f) labelWidth = displayWidth(&hudFontDisplay, label) * scale;
    displayPoint(&hudFontDisplay, right - width - labelWidth, baseline, 0.0f);
    displayEncoded(&hudFontDisplay, label);
    displayTextFlags(&hudFontDisplay, 0);
}

RaceCarIconDisplay::RaceCarIconDisplay() {
    icon = 0;
    elapsed = 0.0f;
    duration = 0.0f;
    fadeFrames = 0;
}

int RaceCarIconDisplay::isActive() const {
    return visible && (duration == 0.0f ||
        (duration > 0.0f && elapsed >= 0.0f && elapsed <= duration));
}

void RaceCarIconDisplay::advance() {
    if (elapsed < duration)
        elapsed += RaceDisplayTiming::FrameSeconds;
    if (duration >= 0.0f && fadeFrames > 0)
        --fadeFrames;
}

void RaceCarIconDisplay::v05() {
    if (!icon || !isActive()) return;
    if ((fadeFrames / (RaceDisplayTiming::FadeFrames / 2)) & 1) return;

    endDisplayPass(&hudFontDisplay);
    // Four XYZ triples followed by four UV pairs in one strip allocation.
    float *vertices = allocateHudVertices(5);
    float *uv = vertices + 12;
    float left = alignedDisplayPosition(x + w, 64, alignX);
    float top = alignedDisplayPosition(y + h, 32, alignY);
    float width = 64.0f, height = 32.0f;
    vertices[6] = left;
    vertices[4] = top;
    vertices[0] = left;
    vertices[1] = top;
    vertices[2] = 0.0f;
    vertices[3] = left + width;
    vertices[5] = 0.0f;
    vertices[7] = top + height;
    vertices[8] = 0.0f;
    vertices[9] = left + width;
    vertices[10] = top + height;
    vertices[11] = 0.0f;
    float u = width / hudTextureSize(64);
    float v = height / hudTextureSize(32);
    vertices[12] = 0.0f;
    vertices[13] = 0.0f;
    vertices[14] = u;
    vertices[15] = 0.0f;
    vertices[16] = 0.0f;
    vertices[17] = v;
    vertices[18] = u;
    vertices[19] = v;

    gVramPool.uploadImage(0, 64, 32, icon->pixels);
#if !GT3_REVISED_HUD_EVENTS
    pglTexParameter(4, 2);
    pglTexParameter(5, 2);
#endif
    pglTexRegion(0, 0, 63);
    pglTexRegion(1, 0, 31);
#if GT3_REVISED_HUD_EVENTS
    pglTexParameter(4, 2);
    pglTexParameter(5, 2);
    pglTexParameter(2, 0);
    pglTexParameter(3, 0);
#endif
    pglColor(0x80ffffff);
    submitHudStrip(vertices, 0, 0, uv, 4);
#if GT3_REVISED_HUD_EVENTS
    pglTexParameter(2, 1);
    pglTexParameter(3, 1);
#endif
}

RaceReplayModeDisplay::RaceReplayModeDisplay() {
    mode = -1;
    leftButton = 0;
    rightButton = 0;
    texture = 0;
    time = 0.0f;
}

void DisplayFlashTimer::tick() {
    remaining = eeMaxf(remaining - 1.0f / VideoFrameRate, 0.0f);
}

void RaceReplayModeDisplay::v05() {
    endDisplayPass(&hudFontDisplay);
    if (time <= 0.0f || !texture) return;
    pglColor4f(1.0f, 1.0f, 1.0f, minimum(time * time * 4.0f, 1.0f));
    int left = x, top = y;
    if (!leftButton) leftButton = displayTexture(steeringLines.replayL2Name);
    if (!rightButton) rightButton = displayTexture(steeringLines.replayR2Name);
    drawHudTexture(leftButton, left, top, alignX, 0);
    left += ((leftButton->tex->clamp >> 14) & 1023) + 1;
    drawHudTexture(texture, left, top, alignX, 0);
    left += ((texture->tex->clamp >> 14) & 1023) + 1;
    drawHudTexture(rightButton, left, top, alignX, 0);
}

const char *RaceReplayModeDisplay::textureName(int mode) {
    switch (mode) {
    case 0: return steeringLines.replayTraditionalName;
    case 2: return steeringLines.replayBroadcastName;
    case 1: return steeringLines.replayAvantgardeName;
    case 3: return steeringLines.replayCrslineName;
    default: return steeringLines.replayDriverName;
    }
}

void selectReplayMode(ReplayModeState *state, int mode) {
    if (state->mode != mode) {
        state->mode = mode;
        state->texture = displayTexture(RaceReplayModeDisplay::textureName(mode));
    }
}
