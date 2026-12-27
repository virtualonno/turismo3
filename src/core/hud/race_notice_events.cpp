#pragma implementation "display_diff_events.h"
#pragma implementation "race_onboard_speedmeter.h"
#pragma implementation "race_notice_events_deferred.h"

#include <new>
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include "ee_hw.h"
#include "core/garage/race_mode_database.h"
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_matrix.h"
#include "core/graphics/surface.h"
#include "core/graphics/texture_directory.h"
#include "core/graphics/vram.h"
#include "core/hud/display_bank.h"
#include "core/hud/display_options.h"
#define GT3_EMIT_RACE_DISPLAY_BASE_RTTI
#define GT3_EMIT_RACE_VALUE_DISPLAY_BASE_RTTI
#include "core/hud/displayed_race.h"
#include "core/hud/hud_texture.h"
#include "core/hud/instrument_layout.h"
#include "core/hud/race_display.h"
#include "core/hud/race_message_clear.h"
#include "core/hud/race_messages.h"
#include "core/hud/race_meter.h"
#include "core/system/virtual_slot.h"
#include "gt3/compiler.h"
#include "gt3/edition.h"
#include "display_object_lifetime.h"

extern void *raceDisplayLanguageResource;
extern signed char raceDisplayMode;

struct MessageDisplayActiveView {
    unsigned char pad_0[0xa473];
    unsigned char active;
};

static inline RaceDisplay *raceDisplayAt(unsigned int address) {
    return reinterpret_cast<RaceDisplay *>(address);
}

void raceDisplayStoreDisplayOptionJp(RaceDisplay *display, bool value) __asm__("raceDisplayStoreDisplayOptionJp__FUiUi");
void raceDisplaySetOptionEnabled(RaceDisplay *display, bool value) __asm__("raceDisplaySetOptionEnabled__FPvi");
void raceDisplaySetOptionEnabledJp(RaceDisplay *display, bool value) __asm__("raceDisplaySetOptionEnabledJp__FUiUi");

#include "race_notice_events_deferred.h"
#include "core/race/car_physics.h"
#define GT3_EMIT_DISPLAY_EVENT_BASE_RTTI
#include "core/race/display_event.h"
#include "core/race/display_race_events.h"
#include "core/race/race_entry.h"
#include "core/race/race_event_ids.h"
#include "core/race/race_event_queue.h"
#include "core/race/race_units.h"
#include "core/system/language_info.h"
#include "core/system/pdistd_heap.h"
#include "core/system/pdistd_print_format.h"
#include "core/system/video_mode.h"
#include "core/system/virtual_slot.h"
#include "gt3/compiler.h"
#include "gt3/edition.h"
#include "gt3/edition_manifest.h"
#include "display_object_lifetime.h"
#include "display_value.h"
#include "instrument_text.h"
#include "notice_label.h"
#include "race_display_timing.h"
#include <string.h>
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"

// Placed first so the compiler names the static layout initializer _GLOBAL_$I$onboardLayout.
InstrumentLayout onboardLayout[] = {
    { (Instrument)&RaceDisplay::onboardTach, 350, 436, 170, 110, 0, 1 },
    { (Instrument)&RaceDisplay::speed, 290, 436, 170, 110, 1, 1 },
    { (Instrument)&RaceDisplay::digitalSpeed, 350, 410, -44, 20, 1, 1 },
    { (Instrument)&RaceDisplay::boost, 530, 436, 72, 64, 0, 1 },
    { (Instrument)&RaceDisplay::gear, 320, 360, 73, 31, 2, 2 },
    { (Instrument)&RaceDisplay::engineDistance, 205, 428, 0, 0, 2, 2 },
    { (Instrument)&RaceDisplay::carDistance, 205, 370, 0, 0, 2, 2 },
    { (Instrument)&RaceDisplay::indicators, 435, 430, 0, 0, 2, 2 },
    { (Instrument)&RaceDisplay::backPanel, 320, 360, 78, 31, 2, 2 },
    { 0 }
};

InstrumentLayout remoteLayout[] = {
    { (Instrument)&RaceDisplay::remoteTach, 620, 320, 160, 140, 5, 2 },
    { (Instrument)&RaceDisplay::digitalSpeed, 580, 385, 5, 0, 5, 2 },
    { (Instrument)&RaceDisplay::boost, 475, 436, 72, 64, 5, 1 },
    { (Instrument)&RaceDisplay::gear, 620, 325, 150, 140, 5, 2 },
    { (Instrument)&RaceDisplay::engineDistance, 605, 424, 0, 0, 5, 2 },
    { (Instrument)&RaceDisplay::carDistance, 525, 424, 0, 0, 5, 2 },
    { (Instrument)&RaceDisplay::indicators, 620, 415, 125, 10, 5, 2 },
    { (Instrument)&RaceDisplay::backPanel, 620, 430, 136, 30, 5, 1 },
    { 0 }
};

// Shared display data (.sdata order matches retail; leading "" comes from
// RaceMessageClearStub::clear in race_message_clear.h).
// Every live display shares one language texture set and one font.
void *raceDisplayLanguageResource = 0;
int raceDisplayFont = -1;
static int raceDisplayUsers = 0;

int raceCountdownActive = 0;
int raceStartActive = 0;
#if !GT3_REVISED_HUD_EVENTS
// Set once any car has finished, so that a later finisher in a two-player race is not announced.
int raceFinishShown = 0;
#endif
signed char raceDisplayMode = 0;
extern const char raceDisplayImagePath[] = "race/%s/display.imgs";
static const char *raceDisplayFontPath = "font/menu.fnt";

// Shared external declarations.
extern int raceStartupFlags[];
extern const char *RaceDisplayTranslations[];
extern unsigned char raceModeDatabaseRef[] __asm__("raceModeDatabase");
extern void *loadTextureSetFile(const char *path);
extern int loadDisplayFont(FontDisplay *display, const char *path);
extern "C" void releaseFontGroup(FontDisplay *display, unsigned index);
extern HudTexEnv *lookupHudTexture(void *table, const char *name);
extern void useStripTexture(PglTexture *texture);
extern void selectDisplayFont(FontDisplay *, const char *);
extern void setScalePair(float *p, float x, float y);
extern void race_display_object_base_setup_gs(void);
extern unsigned long raceDisplayObjectVisible(unsigned int object);
extern void resetDisplayTransition(DisplayTransition *transition);
extern void advanceDisplayTransition(DisplayTransition *);
extern void updateEngineVoice(void *voice);
extern void wheelHeatColor(int n, unsigned char *r, unsigned char *g, unsigned char *b);
extern int carRedLampState(unsigned int car);
extern int carGreenLampState(unsigned int car);
extern int carAmberLampState(unsigned int car);
extern unsigned int advanceRaceIndicators(unsigned int display);
extern int carModeStatus(CarPhysics *car);
extern "C" int getLapCount(CarPhysics *car);
extern "C" int updateMaxRecordFloat(float *value, float candidate);
extern "C" void append__19RaceLapTimesDisplayUi(RaceLapTimesDisplay *, unsigned int);
extern void updateNoticePanel(RaceEventDisplay *) __asm__("update__22DisplayInstrumentPanel");

struct HudMiniLogo;
void drawMiniLogo(HudMiniLogo *logo);

// Forward declarations of functions defined later in this unit.
struct RaceInstruments;
struct NoticeEntry;
struct NoticeRace;
struct RaceDisplayTarget;
struct FreeRunPanel;

extern "C" {
void updateDisplayCar(void *display, int index);
void selectRaceDisplayLayout(void *display);
void showDisplayEvent(RaceDisplayTarget *target, int kind, int arg);
void raceDisplayNoop(void);
void raceDisplayPrepareRaceNoop(void);
}
void race_display_apply_layout(void *objPtr);
int applyInstrumentLayout(RaceInstruments *display, int selection);
void hideRaceInstruments(RaceInstruments *display);
void applyTimeLayout(RaceInstruments *display, int);
HudTexEnv *displayTexture(const char *name);
void drawTimeLimit(void *, int seconds);
void updateLapTimes(NoticeDisplay *display, NoticeEntry *entry);
void receiveLapTimes(NoticeDisplay *display, RaceFreeRun *race, int car);
void receiveCheckpointTimes(NoticeDisplay *display, RaceFreeRun *race, int car);
void showRaceFinish(NoticeDisplay *display, NoticeRace *race, int car, int watched);
void receiveLapNotices(NoticeDisplay *display, RaceFreeRun *race, int car);
void receiveTimeDifferences(DifferenceDisplay *display, RaceFreeRun *race, int car);
void receiveSpeedNotices(NoticeDisplay *display, RaceFreeRun *race, int car);
void receiveRaceInformation(NoticeDisplay *display, RaceFreeRun *race);
void showRecordEndNotice(NoticeDisplay *panel);
void finishFreeRunNotice(FreeRunPanel *panel);

// Common display layout views used by the helpers in this unit.
struct DisplayItem : DisplayObjectHeader {
    void hide() { visible = 0; }
};

template <int Size>
struct InstrumentSlot : DisplayItem {
    unsigned char data[Size - sizeof(DisplayItem)];
};

struct DisplayMessage : DisplayItem {
    float elapsed, duration;
    float offsetX, offsetY;
    unsigned color;
    int pad_28;
    float progress;
    int style[5];
    char text[64];
    void show(const char *message, float seconds, float delay);
    void clear() { show("", -1.0f, 0.0f); }
    void setColor(unsigned rgba) { color = rgba; }
};

struct MessageGroup : InstrumentSlot<1148> {
    void reset();
};

struct DisplayValueSlot {
    DisplayValue value;
    int tail;
    void hide() { value.base.visible = 0; }
    void setText(const char *s) { value.setText(s); }
};

struct NoticeCallbacks {
    const VirtualSlot *vtable;
    void notify() {
        const VirtualSlot &slot = vtable[19];
        reinterpret_cast<void (*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
    void v20() {
        const VirtualSlot &slot = vtable[20];
        reinterpret_cast<void (*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
    void lapTime(unsigned int value) {
        const VirtualSlot &slot = vtable[21];
        reinterpret_cast<void (*)(void *, unsigned int)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, value);
    }
};

struct TimeReadout {
    unsigned char base[18];
    unsigned int visible : 8;
    unsigned char pad[5];
    char format[68 - 24];
    unsigned int time;
    void setTime(unsigned int value) { time = value; }
};

struct LapHistory {
    unsigned char base[18];
    unsigned int visible : 8;
    unsigned char pad[5];
    char lines[72 - 24];
};

struct NoticeDisplay : NoticeCallbacks {
    int reserved;
    int mode;
    char header[164 - 12];
    LapHistory laps;
    TimeReadout raceTime, bestTime, splitTime, lastLap, currentLap;
    char panels[956 - 596];
    NoticeLabel label;
    char messages[GT3_RACE_DISPLAY_MESSAGE_OFFSET - 956 - sizeof(NoticeLabel)];
    DisplayMessage message;
    char icons[GT3_RACE_DISPLAY_MESSAGE_TAIL_OFFSET - GT3_RACE_DISPLAY_MESSAGE_OFFSET - sizeof(DisplayMessage)];
    signed char currentCar;
    char options[5];
    unsigned int finished : 8;
#if GT3_REVISED_HUD_EVENTS
    char settings[6];
    unsigned char showsResult;
#endif
    NoticeLabel *notice() { return &label; }
};

struct DifferenceCar { char data[8260]; };

struct DifferenceIcon : DisplayObjectHeader {
    DifferenceCar *car;
    float elapsed, duration;
    int frames;

    void place(int left, int top) {
        x = left;
        y = top;
    }
    void setTimes(float start, float seconds) {
        duration = seconds;
        elapsed = start;
    }
};

struct DifferenceDisplay {
    char header[28];
    DifferenceCar *cars;
    char readouts[956 - 32];
    NoticeLabel label;
    char messages[GT3_RACE_DISPLAY_LABEL_SPAN - 956 - sizeof(NoticeLabel)];
    DifferenceIcon icon;
    char tail[GT3_RACE_DISPLAY_DIFF_INSTRUMENTS_SIZE - GT3_RACE_DISPLAY_LABEL_SPAN - sizeof(DifferenceIcon)];
    signed char selected;
    char options[6];
    unsigned char useSelected;
    NoticeLabel *notice() { return &label; }
};

struct SelectedDisplayCar { char data[8260]; };
struct CarTransition {
    char data[24];
    SelectedDisplayCar *car;
    float offset, elapsed;
    int frames;
    void start(SelectedDisplayCar *target, float time) {
        elapsed = time;
        car = target;
        offset = -time;
        frames = VideoFrameRate * 16 / 5;
    }
};

struct DisplaySelection {
    char data[24];
    CarGridContext *race;
    SelectedDisplayCar *cars;
    char pad20[348];
    DisplayValue label;
    char display[raceDisplayBankSize - GT3_RACE_DISPLAY_SELECTION_OFFSET - 380 - sizeof(DisplayValue)];
    CarTransition transition;
    int findPlayer(int player) const;
    void selectCar(int index);
    void selectFirstPlayer();
};

RaceDisplay::RaceDisplay() : primaryIndex(0), secondaryIndex(0), activeTach(0) {
    displayState = 0;
    flags = 0x1f;
    optionEnabled = true;
    displayOption = false;
    if (raceDisplayUsers == 0)
        loadResources();
    ++raceDisplayUsers;
}

RaceDisplay::~RaceDisplay() {
    if (--raceDisplayUsers == 0)
        releaseResources();
}

void loadRaceDisplayResources() {
    char path[64];
    if (!raceDisplayLanguageResource) {
        pdistd::sprintf(path, raceDisplayImagePath, languageInfo.getCode());
        raceDisplayLanguageResource = loadTextureSetFile(path);
    }
    if (raceDisplayFont < 0)
        raceDisplayFont = loadDisplayFont(&hudFontDisplay, raceDisplayFontPath);
}

void race_display_release_shared(void) {
    releaseFontGroup(&hudFontDisplay, raceDisplayFont);
    raceDisplayFont = -1;
    pdistd::free(raceDisplayLanguageResource);
    raceDisplayLanguageResource = 0;
}

static inline int targetMilliseconds(int minutes, int seconds, int milliseconds) {
    return minutes * 60000 + seconds * 1000 + milliseconds;
}

static inline char upperCase(char c) {
    if ((unsigned)(c - 'a') < 26)
        c &= ~0x20;
    return c;
}

// Prepares every readout for a race: mode 0 drives it, mode 1 replays it and
// the higher modes only watch.
void RaceDisplay::initialize(RaceBasic *basic, int requestedLayout, int requestedMode) {
    DisplayedRace *race = reinterpret_cast<DisplayedRace *>(basic);

    setPrimaryIndex(reinterpret_cast<int>(basic));
    // Copying the mask onto itself leaves no instruction, only the address the fields after it share.
    events = events;
    raceLayout = requestedLayout;
    raceCountdownActive = 0;
    raceStartActive = 0;
#if !GT3_REVISED_HUD_EVENTS
    raceFinishShown = 0;
#endif
    mode = requestedMode;
    shownCar = -1;
    selection = -1;
    transitions[0] = 0;
    transitions[1] = 0;
    raceDisplayMode = 0;
    currentCar = 0;
    previousCar = -1;
    shownPlayer = -1;
    keepRaceLayout = keepRaceLayoutOption();
    endurance = false;
    option2 = false;
#if GT3_REVISED_HUD_EVENTS
    option3 = false;
    lastOption = true;
#endif

    if (hasWideVariant(raceLayout)) {
        raceLayout = raceStartupFlags[0] ? 8 : 7;
    } else {
        const DisplayedRaceRecord *record = race->record();
        bool longRace = record->laps() >= 10;
        bool enduranceRace = record->endurance != 0;
        if (raceLayout != findRaceLayout(&raceModeDatabase, "RACE_MODE_FREE_PRACTICE") &&
            (longRace || enduranceRace)) {
            raceLayout = findRaceLayout(&raceModeDatabase, "RACE_MODE_ENDULANCE");
            endurance = true;
        }
    }
    layout = raceLayout;
    freePractice = raceLayout == findRaceLayout(&raceModeDatabase, "RACE_MODE_FREE_PRACTICE");

    start.place(320, 224);
    start.clear();
#if GT3_ALWAYS_TIME_RACE_BANNER
    finish.clear();
#endif
    resetDisplayTransition(&transition);
    map.init(reinterpret_cast<RaceDisplay *>(race));
    int textures = reinterpret_cast<int>(raceDisplayLanguageResource);
    onboardTach.meter.bindTextures(textures);
    remoteTach.meter.bindTextures(textures);
    battleTach.bar.bindTextures(textures);
    speed.bindTextures(textures);
    boost.bindTextures(textures);
    boost.setTexture("boost");
    carDistance.setDigits(4);
    auxiliary.selectFont("sw_16");
    auxiliary.setColor(0x80d0d0d0);
    lapTimes.reset();
    lastLap.setTime(-1);

    sectors[0].setTime(targetMilliseconds(race->record()->targets[0].minutes,
                                          race->record()->targets[0].seconds,
                                          race->record()->targets[0].milliseconds));
    sectors[0].setFormat(reinterpret_cast<int>(displayTexture("mark_1st")));
    sectors[1].setTime(targetMilliseconds(race->record()->targets[1].minutes,
                                          race->record()->targets[1].seconds,
                                          race->record()->targets[1].milliseconds));
    sectors[1].setFormat(reinterpret_cast<int>(displayTexture("mark_2nd")));
    sectors[2].setTime(targetMilliseconds(race->record()->targets[2].minutes,
                                          race->record()->targets[2].seconds,
                                          race->record()->targets[2].milliseconds));
    sectors[2].setFormat(reinterpret_cast<int>(displayTexture("mark_3rd")));
    splitTime.setText(GT3_HUD_SPLIT_TIME_LABEL);
    events.copy(race->events);

    DynamicsConductor *conductor = race->conductor();
    showTireWear = conductor->freshTire.maxWear != 0.0f;
    int laps = conductor->v30();
    int lines = laps;
    if (lines > 3 || lines == 0)
        lines = 3;
    lapTimes.setLines(lines);
    lap.totalLaps = laps;
    setPreviewCar(0);
    updateDisplayCar(this, currentCar);
    applyInstrumentLayout(reinterpret_cast<RaceInstruments *>(this), 0);
    selectRaceDisplayLayout(this);
    selectFirstPlayer();
    notices.reset();

    finish.selectFont("sw_20*160,160");
    const char *title = "";
    if (requestedMode == 0) {
        if (freePractice)
            title = GT3_HUD_QUALIFYING_TITLE;
    } else if (race->demonstration)
        title = GT3_HUD_DEMONSTRATION_TITLE;
    else if (displayOption)
        title = GT3_HUD_LIVE_TITLE;
    else
        title = GT3_HUD_REPLAY_TITLE;
    finish.show(title, 0.0f, 0.0f);

    if (requestedMode == 0 || requestedMode == 1) {
        RaceDatabaseView *database = race->database;
        const char *raceName = race->name(database);
#if GT3_ALWAYS_TIME_RACE_BANNER
        start.selectFont("sw_20*160,160");
        start.setColor(0x80d0d0d0);
        start.clear();
#elif GT3_REVISED_HUD_EVENTS
        start.clear();
        finish.clear();
#endif
        // A lone dash marks a race without a printable name.
        if (*raceName != '-') {
            char text[128];
#if !GT3_REVISED_HUD_EVENTS
            start.clear();
#endif
#if GT3_ALWAYS_TIME_RACE_BANNER
            strcpy(text, raceName);
#else
            start.selectFont("sw_20*160,160");
            start.setColor(0x80d0d0d0);
            strcpy(text, race->name(database));
#endif
            for (char *p = text; *p; ++p)
                *p = upperCase(*p);
            start.show(text, 0.0f, 0.0f);
#if !GT3_ALWAYS_TIME_RACE_BANNER
            finish.setFade(999);
#endif
        }
#if !GT3_ALWAYS_TIME_RACE_BANNER
        // Only Europe times the title of a race whose name is not printed.
        else goto untimed;
#endif
        switch (conductor->unlimitedLaps()) {
        case 1:
            start.setOffset(0.3f, 1.0f);
            start.setTiming(4.0f, 1.0f);
            finish.setOffset(0.3f, 1.0f);
#if GT3_ALWAYS_TIME_RACE_BANNER
            finish.setFade(999);
#endif
            finish.setTiming(4.0f, 1.0f);
            notices.show("", 5.0f, 0.0f);
            break;
        case 0:
        case 2:
        case 3:
            start.setOffset(0.1f, 0.3f);
            start.setTiming(2.0f, 0.2f);
            finish.setOffset(0.1f, 0.3f);
#if GT3_ALWAYS_TIME_RACE_BANNER
            finish.setFade(999);
#endif
            finish.setTiming(2.0f, 0.2f);
            notices.show("", 3.0f, 0.0f);
            break;
        }
#if !GT3_ALWAYS_TIME_RACE_BANNER
    untimed:;
#endif
    }

    if (requestedMode == 0) {
        prepareRace();
        if (freePractice) {
            RaceDisplayInformationEvent event;
            event.code = 4;
            event.carIndex = 0;
            event.send(reinterpret_cast<RaceFreeRun *>(race));
        }
    }
}

struct RaceDisplayLayout {
    int header;
    int raceLayout;
    int layout;
    int mode;
    int shownCar;
    int selection;
    unsigned char instruments[GT3_RACE_DISPLAY_VISIBLE_INSTRUMENTS_END - 24];
    bool keepRaceLayout : 8;
    unsigned char options[8];
    bool replayNotice : 8;
};

struct RaceDisplayVisibleState {
    unsigned char base[16];
    int visibleMode;
};

// Mode 0 leaves the layout alone; modes 1 and 3 show a replay, mode 2 a demo.
// The Japanese release has no notice flag, so replays of layouts 4 and 9 set nothing there.
extern "C" void selectRaceDisplayLayout(void *displayPtr) {
    RaceDisplayLayout *display = static_cast<RaceDisplayLayout *>(displayPtr);
    display->keepRaceLayout = keepRaceLayoutOption();
    display->selection = -1;
    switch (display->mode) {
    case 0:
        break;
    case 1:
    case 3:
#if GT3_REVISED_HUD_EVENTS
        if (display->raceLayout == 4 || display->raceLayout == 9)
            display->replayNotice = true;
#endif
        if (!hasWideVariant(display->raceLayout))
            display->layout = findRaceLayout(&raceModeDatabase, "RACE_MODE_REPLAY");
        else if (!display->keepRaceLayout)
            display->layout = findRaceLayout(&raceModeDatabase, "RACE_MODE_REPLAY");
        else
            display->layout = display->raceLayout;
        break;
    case 2:
        if (!hasWideVariant(display->raceLayout))
            display->layout = findRaceLayout(&raceModeDatabase, "RACE_MODE_DEMO");
        break;
    }
}

extern "C" void raceDisplayNoop(void) {
}

void race_display_set_visible_mode(void *displayPtr, int enable) {
    RaceDisplayVisibleState *display = (RaceDisplayVisibleState *)displayPtr;
    if (!enable)
        display->visibleMode = 0;
    else
        display->visibleMode = 1;
}

extern "C" {

struct DisplayCar {
    int links[6];
    CarPhysics *physics;
    unsigned char record[0x20e4 - 28];
    int tachometerMark;
};

struct DisplayGrid {
    int count;
    int capacity;
    DisplayCar **cars;
};

inline DisplayGrid *displayGrid(char *display) {
    char *race = *(char **)(display + 24);
    return *(DisplayGrid **)(race + 24);
}

static inline void setRoundMeterRedline(RaceRoundMeter *m, float v) { m->redline = v; }
static inline void setRoundTachFlag(RaceRoundTachometerBase *t, int f) { t->flag = f; }
static inline void setRoundTachRedline(RaceRoundTachometerBase *t, float rpm) { setRoundMeterRedline(&t->meter, rpm); }
static inline void setBattleTachFlag(RaceBattleTachometer *t, int f) { t->flag = f; }
static inline void setBoostmeterEnabledFlag(RaceBoostmeter *b, int flag) { b->enabled = flag; }

void refreshDisplayCar(RaceDisplay *display, DisplayCar *car);

void updateDisplayCar(void *displayPtr, int index) {
    char *display = static_cast<char *>(displayPtr);
    // The shown car's index, in the private state that follows the back panel.
    const int current = (int)&((RaceDisplay *)0)->backPanel + sizeof(HudBackPanel) + 0x27e;
    if (((signed char *)display)[current] != index) {
        display[current] = index;
        refreshDisplayCar((RaceDisplay *)display, displayGrid(display)->cars[index]);
    }
}

void refreshDisplayCar(RaceDisplay *display, DisplayCar *car) {
    CarPhysics *physics = car->physics;
    int unit, speed, shift, rpm;
    physics->selectMeterScale(&unit, &speed, &shift, &rpm);

    display->onboardTach.setMaxValue(rpm);
    setRoundTachFlag(&display->onboardTach, car->tachometerMark);
    setRoundTachRedline(&display->onboardTach, shift);
    display->onboardTach.meter.initDial();

    display->remoteTach.setMaxValue(rpm);
    setRoundTachFlag(&display->remoteTach, car->tachometerMark);
    setRoundTachRedline(&display->remoteTach, shift);
    display->remoteTach.meter.initDial();

    display->battleTach.setMaxValue(rpm);
    display->battleTach.bar.maxValue = shift;
    setBattleTachFlag(&display->battleTach, car->tachometerMark);

    display->speed.setMaxSpeed(speed, unit != 0);
    display->speed.initDial();
    setBoostmeterEnabledFlag(&display->boost, physics->params.engine.boostLimit != 0.0f);
}

}

float *makeHudTextureCoordinates(int w, int h) {
    float *uv = allocateHudVertices(2);
    float u = (float)w / hudTextureSize(w);
    float v = (float)h / hudTextureSize(h);
    uv[0] = 0.0f;
    uv[1] = 0.0f;
    uv[2] = u;
    uv[3] = 0.0f;
    uv[4] = 0.0f;
    uv[5] = v;
    uv[6] = u;
    uv[7] = v;
    return uv;
}

void drawCenteredHudTexture(HudTexEnv *texture, float x, float y) {
    if (!texture) return;
    int width = ((texture->tex->clamp >> 14) & 1023) + 1;
    int height = ((texture->tex->clamp >> 34) & 1023) + 1;
    float w = width, h = height;
    float *v = allocateHudVertices(3);
    float dx = w * 0.5f, dy = h * 0.5f;
    v[0] = x - dx;
    v[1] = y - dy;
    v[2] = 0.0f;
    v[3] = x + dx;
    v[4] = y - dy;
    v[5] = 0.0f;
    v[6] = x - dx;
    v[7] = y + dy;
    v[8] = 0.0f;
    v[9] = x + dx;
    v[10] = y + dy;
    v[11] = 0.0f;
    float *uv = makeHudTextureCoordinates(width, height);
    gVramPool.uploadTexTable((TexTable *)texture);
    useStripTexture(texture->tex);
    submitHudStrip(v, 0, 0, uv, 4);
}

void drawDisplayRectangle(int x, int y, int width, int height) {
    submitHudRectangle(x, y, width, height);
}

struct CountdownView {
    char data[12];
    int hidden;
    char reserved[GT3_RACE_DISPLAY_MESSAGE_OFFSET - 16];
    RaceMessageDisplay message;
    void update(int frames);
};

void CountdownView::update(int frames) {
    const int fps = VideoFrameRate;
    if (!raceCountdownActive || hidden) return;
    int seconds = frames / fps;
    if (frames % fps == 0 && seconds <= 3) {
        char text[16];
        pdistd::sprintf(text, "@count%d", seconds);
        message.show(text, 1.0f, 0.0f);
    }
}

void drawTimeLimit(void *, int seconds) {
    char text[16];
    pdistd::sprintf(text, "%dsec.", seconds);
    selectDisplayFont(&hudFontDisplay, "sw_12");
    placeDisplayTextInt(&hudFontDisplay, 8, 400);
    displayColor(&hudFontDisplay, 0.8f, 0.8f, 0.7f, 0.9f);
    displayFormatted(&hudFontDisplay, RaceDisplayTranslations[RaceMessage::TimeLimit]);
    placeDisplayTextInt(&hudFontDisplay, 8, 416);
    displayColor(&hudFontDisplay, 0.8f, 0.8f, 0.7f, 0.9f);
    if (seconds < 10)
        displayColor(&hudFontDisplay, 0.8f, 0.2f, 0.1f, 0.9f);
    displayFormatted(&hudFontDisplay, text);
    if (!seconds) {
        selectDisplayFont(&hudFontDisplay, "sw_20");
        placeDisplayTextInt(&hudFontDisplay, 234, 224);
        displayFormatted(&hudFontDisplay, RaceDisplayTranslations[RaceMessage::GameOver]);
    }
}

extern "C" void driverAdjustmentsNoop(void) {
}

extern "C" void driverAdjustmentsReset(void) {
}

extern "C" void driverLineAdjusted(void) {
}

extern "C" void driverSpeedAdjusted(void) {
}

struct DrivingNotice {
    char header[3252];
    DisplayMessage message;
    void show(int code);
};

void DrivingNotice::show(int code) {
    if (!code)
        return;
    switch (code) {
    case 1:
    case 2:
        message.setColor(0x800000f0);
        message.show(RaceDisplayTranslations[2], 0.2f, 0.0f);
        break;
    case 4:
    case 5:
    case 7:
    case 8:
    case 9:
    case 10:
    case 12:
        message.setColor(0x801880d0);
        message.show(RaceDisplayTranslations[5], 0.2f, 0.0f);
        break;
    }
}

void DisplayRaceEvents::updateStart() {
    const int fps = VideoFrameRate;
    if (queue.find(2, 0, 1)) raceCountdownActive = 1;
    if (raceCountdownActive) {
        if (!countdown) raceCountdownActive = 0;
        else if (countdown < 4 * fps && countdown % fps == 0)
            updateEngineVoice((void *)20);
    }
    if (queue.find(3, 0, 1)) {
        updateEngineVoice((void *)21);
        raceStartActive = 1;
    } else {
        raceStartActive = 0;
    }
    raceDisplayMode <<= 1;
    while (queue.find(racePlayerPauseEvent, 0, 1)) raceDisplayMode |= 1;
}

// The Japanese release has no general time event, so it drains one kind fewer.
void DisplayRaceEvents::drain() {
    while (queue.find(raceLapTimeEvent, 0, 1)) {}
    while (queue.find(raceCheckPointEvent, 0, 1)) {}
#if GT3_GENERAL_TIME_EVENT
    while (queue.find(raceGeneralTimeEvent, 0, 1)) {}
#endif
    while (queue.find(raceDisplayEvent, 0, 1)) {}
    while (queue.find(raceTimeDiffEvent, 0, 1)) {}
    while (queue.find(raceLapDiffEvent, 0, 1)) {}
    while (queue.find(raceInformationEvent, 0, 1)) {}
    while (queue.find(5, 0, 1)) {}
}

struct HudEntry {
    int links[6];
    CarPhysics *car;
    int reserved;
    EntryCarSpec spec;
};

struct HudGrid {
    int count, capacity;
    HudEntry **entries;
};

struct HudRaceState {
    int header[6];
    HudGrid *grid;
    unsigned char courseState[100 - 28];
    int delayNotice, frames;
    unsigned char options[132 - 108];
    RaceEventQueue queue;
    float splitSpeed;
    int timing[5];
    int splitTime;

    enum { CarEvent = 5 };
    int carEventCount() const { return queue.counts[CarEvent]; }
    int peekCarEvent(int *event, int i) { return queue.peek(CarEvent, event, i); }
    int firstCarEvent(int *value) { return queue.find(CarEvent, value, 0); }
};

// Only the displayed value changes here; positioning and fonts belong to the layout.
template <class T, int Size>
struct HudReadout {
    unsigned char layout[sizeof(RaceDisplayObjectBase)];
    T value;
    void set(T v) { value = v; }
    unsigned char style[Size - sizeof(RaceDisplayObjectBase) - sizeof(T)];
};

struct HudTimedText {
    unsigned char layout[sizeof(RaceDisplayObjectBase)];
    float elapsed, duration;
    unsigned char style[sizeof(RaceMessageDisplay) - 32];
    void show(const char *, float, float) __asm__("show__14DisplayMessagePCcff");
    void reset(float time) { duration = time; elapsed = -time; }
    void advance() __asm__("advance__18RaceMessageDisplay");
};

struct HudIndicators {
    unsigned char layout[24];
    signed char flags[4];
    int phase;
    void setGreenLamp(signed char state) { flags[0] = state; }
    void setAmberLamp(signed char state) { flags[1] = state; }
    void setRedLamp(signed char state) { flags[2] = state; }
    void setOilLamp(signed char state) { flags[3] = state; }
};

struct HudGear {
    unsigned char layout[sizeof(RaceDisplayObjectBase)];
    int current, suggested, offsetX, offsetY;
    unsigned char flashing, enabled, blink, phase, suggestionPhase;
    void setCurrent(int v) { current = v; }
    void setSuggestion(int v) { suggested = v; }
    void enable(bool v) { enabled = v; }
    void flash(bool v) { flashing = v; }
    void blinkSuggestion(bool v) { blink = v; }
    void advance() __asm__("advance__15RaceGearDisplay");
};

struct HudPedals {
    unsigned char gauges[32];
    float accelerator, brake;
    void setAccelerator(float value) { accelerator = value; }
    void setBrake(float value) { brake = value; }
};

struct HudWheelColors {
    unsigned char gauge[28];
    unsigned int colors[4];
    signed char enabled[4];
    enum { opaque = 128 };
    void set(int wheel, int r, int g, int b) {
        colors[wheel] = (opaque << 24) | (b << 16) | (g << 8) | r;
    }
};

static inline void updateWheelHeat(HudWheelColors &tires, int wheel, int heat) {
    unsigned char red, green, blue;
    wheelHeatColor(heat, &red, &green, &blue);
    tires.set(wheel, red, green, blue);
}

struct HudFrameCallbacks {
    const VirtualSlot *vtable;
    void onCarEvent(RaceFreeRun *run, int event, int index) {
        const VirtualSlot &slot = vtable[17];
        reinterpret_cast<void (*)(void *, RaceFreeRun *, int, int)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, run, event, index);
    }
    void onStart() {
        const VirtualSlot &slot = vtable[19];
        reinterpret_cast<void (*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
};

struct HudFrame : HudFrameCallbacks {
    int raceLayout, layout, mode, shownCar, selection;
    HudRaceState *race;
    int secondary;
    RaceMiniMap map;
    DisplayTransition transition;
    HudReadout<int, 36> lap;
    HudReadout<int, 32> rank;
    RaceLapTimesDisplay history;
    RaceTimeDisplay raceTime, bestTime;
    struct Time { unsigned char style[68]; int value; } splitTime;
    RaceTimeDisplay lastLap, currentLap, sectors[3];
    struct Speed { unsigned char style[68]; float value; void set(float v) { value = v; } } splitSpeed, recordSpeed;
    RaceEventDisplay notices, information;
    RaceMessageDisplay driving;
    HudTimedText auxiliary;
    RaceReplayModeDisplay replayMode;
    RaceMessageDisplay warning;
    RaceMeterBase *tach;
    RaceOnboardTachometer onboard;
    RaceRemoteTachometer remote;
    RaceBattleTachometer battle;
    RaceOnboardSpeedmeter speed;
    RaceBoostmeter boost;
    HudReadout<unsigned, 40> engineDistance, distance;
    HudIndicators indicators;
    HudReadout<int, 36> digitalSpeed;
    HudGear gear;
    RaceBackPanel backPanel;
    RaceMessageDisplay banner;
    HudPedals pedals;
    struct Steering { unsigned char gauge[28]; float angle; void set(float v) { angle = v; } } steering;
    HudWheelColors tires;
    RaceMessageDisplay start, finish;
    RaceDisplayObjectBase replay;
    RaceCarIconDisplay rivalIcon, differenceIcon;
    float maxSpeed;
    signed char player, carIndex, options[3], shownPlayer;
    unsigned char keepLayout;

    void showDriving(int) __asm__("show__13DrivingNoticei");
    int findPlayer(int) const __asm__("findPlayer__C16DisplaySelectioni");
};

struct HudLayoutOption {
    int settings[20];
    bool keepLayout;
};

struct HudShiftAdvice {
    unsigned char controls[172];
    signed char gear, blink;
};

static inline void setMeterValue(RaceMeterBase *meter, float value) { meter->value = value; }

static inline float limitBoost(float boost) {
    return ee_min_s(boost, 2.0f);
}

extern "C" void advanceRaceDisplay(HudFrame *display) {
    int index = display->carIndex;
    if (index < 0) index = 0;
    HudRaceState *race = display->race;
    RaceFreeRun *run = reinterpret_cast<RaceFreeRun *>(race);
    NoticeDisplay *notices = reinterpret_cast<NoticeDisplay *>(display);
    applyInstrumentLayout(reinterpret_cast<RaceInstruments *>(display), display->shownCar);
    updateDisplayCar(display, index);
    receiveLapTimes(notices, run, index);
    display->splitTime.value = race->splitTime;
    receiveCheckpointTimes(notices, run, index);
    if (!display->mode && raceDisplayMode == 1) showRecordEndNotice(notices);
    receiveLapNotices(notices, run, index);
    receiveTimeDifferences(reinterpret_cast<DifferenceDisplay *>(display), run, index);
    receiveSpeedNotices(notices, run, index);
    receiveRaceInformation(notices, run);

    int event;
#if GT3_REVISED_HUD_EVENTS
    if (raceStartActive) display->onStart();
    int count = race->carEventCount();
    for (int i = 0; i < count; ++i)
        if (race->peekCarEvent(&event, i)) display->onCarEvent(run, event, index);
#else
    if (raceStartActive && !display->mode) display->onStart();
    if (race->firstCarEvent(&event)) display->onCarEvent(run, event, index);
#endif
    const int keep = display->keepLayout;
    const HudLayoutOption *option = reinterpret_cast<const HudLayoutOption *>(
        reinterpret_cast<char *>(gt2k_game::getGameStatus()) + 0x2ff38);
    if (keep != option->keepLayout) selectRaceDisplayLayout(display);
    advanceDisplayTransition(&display->transition);
    updateNoticePanel(&display->notices);
    display->start.advance();
    display->finish.advance();

    HudEntry *entry = race->grid->entries[index];
    CarPhysics *car = entry->car;
    if (!race->delayNotice || race->frames >= VideoFrameRate) display->showDriving(car->state.pitMessage);
    display->driving.advance();
    display->rank.set((signed char)car->state.racePosition);
    display->lap.set(getLapCount(car));
    updateLapTimes(notices, reinterpret_cast<NoticeEntry *>(entry));
    if (display->tach) display->tach->setValue(car->state.engineRpm);
    float metresPerSecond = car->speed;
    float speed = raceUnits.speed(metresPerSecond);
    setMeterValue(&display->speed, speed);
    display->digitalSpeed.set((int)speed);
    setMeterValue(&display->boost, limitBoost(car->state.boostGauge));
    float &maxSpeed = display->maxSpeed;
    updateMaxRecordFloat(&maxSpeed, car->speed);
    display->splitSpeed.set(race->splitSpeed);
    display->recordSpeed.set(maxSpeed);

    HudShiftAdvice *advice = reinterpret_cast<HudShiftAdvice *>(&car->control);
    int shiftRpm = car->params.transmission.shiftRpm;
    display->gear.setCurrent(car->state.f_436);
    display->gear.setSuggestion(advice->gear);
    display->gear.enable(car->state.clutchState == 1);
    display->gear.flash(car->state.engineRpm > shiftRpm || car->state.revCut);
    display->gear.blinkSuggestion(advice->blink != 0);
    display->gear.advance();
#if GT3_CONVERTED_UNITS
    display->engineDistance.set(car->state.condition.displayDistance() / 10);
    display->distance.set((int)(car->displayDistance() * 0.01f));
#else
    display->engineDistance.set((unsigned)raceUnits.distance(car->state.condition.odometer * 2.0f));
    display->distance.set((int)(car->state.distance * 0.01f));
#endif
    display->indicators.setRedLamp(carRedLampState((unsigned)car));
    display->indicators.setGreenLamp(carGreenLampState((unsigned)car));
    display->indicators.setAmberLamp(carAmberLampState((unsigned)car));
    display->indicators.setOilLamp(car->oilWarning());
    advanceRaceIndicators((unsigned)&display->indicators);
    display->pedals.setAccelerator(car->state.f_428);
    display->pedals.setBrake(car->state.f_42c);
    display->steering.set(car->state.f_523 / 100.0f);
    for (int wheel = 0; wheel < 4; ++wheel) {
        updateWheelHeat(display->tires, wheel, car->state.wheels[wheel].tireHeatLevel);
    }
    char label[128];
    strcpy(label, entry->spec.modelId());
    strcat(label, " ");
    strcat(label, entry->spec.specLabel());
    display->auxiliary.show(label, 0.0f, 0.0f);
    display->auxiliary.reset(0.0f);
    display->auxiliary.advance();
    DisplayRaceEvents::dispatch(reinterpret_cast<RaceDisplayTarget *>(display));
    display->rivalIcon.advance();
    display->differenceIcon.advance();
    display->shownPlayer = display->findPlayer(1);
}

static inline int eventCount(RaceFreeRun *race, RaceDisplayEventBase *event) {
    unsigned char *counts = (unsigned char *)race + 2180;
    return counts[event->type()];
}

struct NoticeCar {
    char data[0x1465];
    signed char player;
};

struct NoticeEntry {
    char header[24];
    NoticeCar *car;
    int pad1c;
    EntryCarSpec spec;
    char specTail[8];
    RaceLapTime lapTime;
    char records[0x11dc - 0x210 - sizeof(RaceLapTime)];
    unsigned int sectorTimes[4];
    unsigned int lastLapTime;
    unsigned int bestTime;
    unsigned int sectorTime(int sector) const { return sectorTimes[sector]; }
};

struct NoticeGrid {
    int count, capacity;
    NoticeEntry **entries;
};

struct NoticeRace {
    char header[24];
    NoticeGrid *grid;
    char state[132 - 28];
    RaceEventQueue events;
    NoticeEntry *entry(int index) const { return grid->entries[index]; }
};

// The race total runs on with the current lap until the race is finished.
void updateLapTimes(NoticeDisplay *display, NoticeEntry *entry) {
    char text[16]; // reserved in every release, never used
    int time = carModeStatus((CarPhysics *)entry->car);
    TimeReadout *current = &display->currentLap;
    current->time = time;
    unsigned int total = entry->lapTime.totalTime;
    display->raceTime.time = display->finished ? total : total + time;
    if (current->visible && (display->laps.visible || display->lastLap.visible))
        current->visible = display->finished ^ 1;
    display->bestTime.time = entry->bestTime;
}

int DisplaySelection::findPlayer(int player) const {
    int count = race->grid->count;
    for (int i = 0; i < count; ++i) {
        CarGridEntry *entry = race->grid->entries[i];
        if (static_cast<signed char>(entry->car->state.racePosition) == player) return i;
    }
    return -1;
}

// Japan reads the time cached in the race entry; later builds receive it as an event.
void receiveLapTimes(NoticeDisplay *display, RaceFreeRun *race, int car) {
    RaceDisplayLapTimeEvent lap;
    for (int i = 0; i < eventCount(race, &lap); ++i) {
        if (lap.receive(race, i)) {
            int index = lap.carIndex;
#if GT3_GENERAL_TIME_EVENT
            RaceDisplayGeneralTimeEvent event;
            event.carIndex = index;
            if (event.receive(race, 0)) {
                unsigned int time = event.getTime();
                if (index == display->currentCar) {
                    append__19RaceLapTimesDisplayUi((RaceLapTimesDisplay *)&display->laps, time);
                    display->lastLap.setTime(time);
                }
                if (index == car) display->lapTime(time);
            }
#else
            unsigned int time = ((NoticeRace *)race)->entry(index)->lastLapTime;
            if (index == display->currentCar) {
                append__19RaceLapTimesDisplayUi((RaceLapTimesDisplay *)&display->laps, time);
                display->lastLap.setTime(time);
            }
            if (index == car) display->lapTime(time);
#endif
        }
    }
}

void receiveCheckpointTimes(NoticeDisplay *display, RaceFreeRun *race, int car) {
    RaceDisplayCheckPointEvent event;
    for (int i = 0; i < eventCount(race, &event); ++i) {
        if (event.receive(race, i) && event.carIndex == car) {
            int checkpoint = event.checkpoint;
#if GT3_GENERAL_TIME_EVENT
            RaceDisplayGeneralTimeEvent split;
            split.carIndex = car;
            if (!split.receive(race, 0)) continue;
#endif
            char message[64];
            char text[32];
#if GT3_GENERAL_TIME_EVENT
            formatNoticeTime(text, split.getTime());
#else
            NoticeEntry *entry = ((NoticeRace *)race)->entry(car);
            formatNoticeTime(text, entry->sectorTime(checkpoint));
#endif
            pdistd::sprintf(message, "T%d %s", checkpoint + 1, text);
            NoticeLabel *label = &display->label;
            label->color = 0x802bcc49;
            setNoticeFont(label, "sw_16");
            showNoticeLabel(label, message, 3.0f, 0.0f);
        }
    }
}

struct RaceDisplayTarget {
    char prefix[24];
    DisplayRaceEvents *events;
    char body[GT3_RACE_DISPLAY_INDEX_OFFSET - 28];
    signed char index;
};

void DisplayRaceEvents::dispatch(RaceDisplayTarget *target) {
    RaceEventQueue &events = target->events->queue;
    int value;
    if (events.find(raceDisplayEvent, &value, 1)) {
        if ((value & 255) == target->index)
            showDisplayEvent(target, (value >> 8) & 255, (value >> 16) & 255);
        else
            events.post(raceDisplayEvent, value, 0);
    }
}

#if GT3_REVISED_HUD_EVENTS
extern "C" void displayEventNoopFirst(void) {
}

extern "C" void displayEventNoopSecond(void) {
}
#else
extern "C" void displayEventNoopFirstJp(void) {
}

extern "C" void displayEventNoopSecondJp(void) {
}
#endif

extern "C" void showDisplayEvent(RaceDisplayTarget *, int, int) {
}

const char *softHardLabel(void *, int setting) {
    switch (setting) {
    case 1: return "SOFT";
    case 2: return "HARD";
    default: return "";
    }
}

// The groups a race itself allows, set one by one through setFlag0 to setFlag4.
enum DisplayGroup {
    GroupMap = 0x01,
    GroupTimes = 0x02,
    GroupControls = 0x04,
    GroupMessages = 0x08,
    GroupMeters = 0x10
};

// Drawing on a surface takes no car index, unlike the shared draw member.
struct SurfaceDrawable {
    int header[5];
    const VirtualSlot *vtable;
    void draw(Surface *surface) {
        const VirtualSlot &slot = vtable[6];
        reinterpret_cast<void (*)(void *, Surface *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, surface);
    }
};

// The display keeps its race as a plain word.
static inline DisplayedRace *shownRace(int race) {
    return reinterpret_cast<DisplayedRace *>(race);
}

static inline void show(RaceDisplayObjectBase *object) {
    if (raceDisplayObjectVisible(reinterpret_cast<unsigned int>(object)))
        object->v05();
}

static inline void show(RaceDisplayObjectBase *object, Surface *surface) {
    if (raceDisplayObjectVisible(reinterpret_cast<unsigned int>(object)))
        reinterpret_cast<SurfaceDrawable *>(object)->draw(surface);
}

// Every group is drawn only when the race allows it and the player asked for it.
// Japan sizes the projection from the surface, shows every readout in mode 0 and
// always draws the lap; later releases use fixed bounds, leave out the pedals and
// steering there, and can hide the lap.
void RaceDisplay::drawBaseOverlay(ModeOverlay *overlay, void *) {
    Surface *surface = reinterpret_cast<Surface *>(overlay);
    if (currentCar < 0 || currentCar >= shownRace(primaryIndex)->grid->count)
        return;

    surface->bindDraw();
    pglTexParameter(PGL_TEXTURE_ALPHA, 1);
    pglDisable(PGL_LIGHTING);
    pglDisable(PGL_CULL_FACE);
    pglDisable(16);
    pglDisable(PGL_COLOR_MATERIAL);
    pglDisable(14);
    pglResetDraw();
    race_display_object_base_setup_gs();
    pglMatrixMode(PGL_PROJECTION);
    pglLoadIdentity();
#if GT3_DISPLAY_FIELD_HEIGHT_OFFSET
    float left = 0.0f, right = 640.0f, bottom = 448.0f;
    if (gGraphicsMemory.field && !shownRace(primaryIndex)->twoPlayers) {
        if (layout == 8) {
            right = 426.6667f;
        } else {
            left = -106.66667f;
            right = 746.6666f;
        }
    } else if (layout == 7) {
        bottom = 224.0f;
    }
    pglOrtho(left, right, bottom, 0.0f, -1.0f, 1.0f);
#else
    if (gGraphicsMemory.field && !shownRace(primaryIndex)->twoPlayers) {
        if (layout == 8) {
            pglOrtho(0.0f, surface->viewportWidth * 1.3333333f, surface->viewportHeight, 0.0f,
                     -1.0f, 1.0f);
        } else {
            float width = surface->width;
            pglOrtho(-width * 0.16667f, width * 1.16667f, surface->getDisplayHeight(), 0.0f,
                     -1.0f, 1.0f);
        }
    } else {
        float width = surface->width;
        pglOrtho(0.0f, width, surface->getDisplayHeight(), 0.0f, -1.0f, 1.0f);
    }
#endif
    pglMatrixMode(PGL_MODELVIEW);
    pglLoadIdentity();

    int options;
#if GT3_REVISED_HUD_EVENTS
    if (raceLayout == 15)
        options = ShowEverything;
    else if (mode == 0)
        options = ~(ShowPedals | ShowSteering);
    else
        options = displayOptions()->settings[19];
#else
    if (mode == 0 || raceLayout == 15)
        options = ShowEverything;
    else
        options = displayOptions()->settings[19];
#endif

    setScalePair(reinterpret_cast<float *>(&hudFontDisplay), gGraphicsMemory.field ? 0.75f : 1.0f,
                 1.0f);
    DisplayedRace *race = shownRace(primaryIndex);
    if (mode == 2 || options == 0)
        drawMiniLogo(reinterpret_cast<HudMiniLogo *>(&transition));
    pglColor(0x80ffffff);
    reinterpret_cast<CountdownView *>(this)->update(race->countdown);
    if (mode == 0 && race->timeLimit) {
        const int fps = VideoFrameRate;
        drawTimeLimit(this, race->framesLeft / fps);
    }

    race_display_object_base_setup_gs();
    if (flags & GroupMap) {
        if (options & ShowMap)
            map.drawMap(race, static_cast<signed char>(previewCar));
        if (isOptionEnabled())
            show(&rank);
    }
    if (options & ShowTimes) {
        if (flags & GroupTimes) {
            show(&currentLap);
            show(&lapTimes);
            show(&raceTime);
            show(&lastLap);
            show(&bestTime);
            show(&splitSpeed);
            show(&recordSpeed);
            for (int i = 0; i < 3; ++i)
                show(&sectors[i]);
            show(&splitTime);
#if GT3_REVISED_HUD_EVENTS
            if (!option3)
                show(&lap);
#else
            show(&lap);
#endif
            show(&rivalIcon);
        }
        if (flags & GroupMeters) {
            show(&notices);
            show(&differenceIcon);
        }
    }
    if (flags & GroupMeters) {
        if (options & ShowMeters) {
            show(&digitalSpeed);
            show(&backPanel);
            if (activeTach)
                show(activeTach, surface);
            show(&speed, surface);
            show(&boost, surface);
            show(&indicators);
            show(&engineDistance);
            show(&carDistance);
            show(&gear);
            if (activeTach)
                activeTach->drawMeter();
            speed.drawMeter();
            boost.drawMeter();
        }
        show(&start);
        show(&finish);
        if (isOptionEnabled())
            show(&driving);
    }
    if (flags & GroupControls) {
        if (options & ShowTires)
            show(&tires);
        if (options & ShowPedals)
            show(&pedals);
        if (options & ShowSteering)
            show(&steering);
    }
    if (flags & GroupMessages) {
        if (options & ShowMessages)
            show(&auxiliary);
        show(&information);
    }

    setScalePair(reinterpret_cast<float *>(&hudFontDisplay), 1.0f, 1.0f);
    endDisplayPass(&hudFontDisplay);
}

static inline void postFinish(NoticeRace *race) {
    race->events.post(raceMusicEvent, 19, 0);
    race->events.post(8, 0, 0);
}

// Two-player modes announce the winner; the others show the result display.
void showRaceFinish(NoticeDisplay *display, NoticeRace *race, int car, int watched) {
#if GT3_REVISED_HUD_EVENTS
    switch (display->mode) {
    case 7:
    case 8:
        if (car == watched && !display->finished) {
            display->finished = 1;
            int player = race->entry(car)->car->player;
            DisplayMessage *message = &display->message;
            setMessageFont(message, "sw_20*150,150");
            message->color = 0x801880d0;
            message->offsetX = 0.0f;
            message->offsetY = 1.0f;
            if (player == 1) {
                char text[32];
                postFinish(race);
                pdistd::sprintf(text, RaceDisplayTranslations[18], car + 1);
                message->show(text, 4.0f, 0.0f);
            }
        }
        break;
    default:
        if (car == watched && !display->finished) {
            display->finished = 1;
            postFinish(race);
            if (display->showsResult) display->v20();
        }
        break;
    }
#else
    switch (display->mode) {
    case 7:
    case 8:
        if (!raceFinishShown) {
            char text[32];
            DisplayMessage *message = &display->message;
            setMessageFont(message, "sw_20*150,150");
            message->color = 0x801880d0;
            if (car == watched) {
                postFinish(race);
                pdistd::sprintf(text, "PLAYER %d WIN!", car + 1);
                message->offsetX = 0.0f;
                message->offsetY = 1.0f;
                message->show(text, 4.0f, message->offsetX);
                display->finished = 1;
            } else {
                message->offsetX = 0.0f;
                message->offsetY = 1.0f;
                message->show("LOSE", 4.0f, message->offsetX);
                display->finished = 1;
            }
        }
        break;
    }
    if (car == watched && !display->finished) {
        display->finished = 1;
        postFinish(race);
        display->v20();
    }
    raceFinishShown = 1;
#endif
}

void receiveLapNotices(NoticeDisplay *display, RaceFreeRun *race, int car) {
    RaceDisplayLapDiffEvent event;
    for (int i = 0; i < eventCount(race, &event); ++i) {
        event.carIndex = car;
        if (event.receive(race, i)) showNoticeLaps(display, event.difference);
    }
}

void receiveTimeDifferences(DifferenceDisplay *display, RaceFreeRun *race, int car) {
    RaceDisplayTimeDiffEvent event;
    for (int i = 0; i < eventCount(race, &event); ++i) {
        event.carIndex = car;
        if (event.receive(race, i)) {
            int difference = event.difference;
            int index;
            if (display->useSelected) index = display->selected;
            else index = ((DisplaySelection *)display)->findPlayer(difference >= 0 ? 1 : 2);
            showTimeDifference(display, difference, index);
        }
    }
}

void receiveSpeedNotices(NoticeDisplay *display, RaceFreeRun *race, int car) {
    RaceDisplaySpeedEvent event;
    for (int i = 0; i < eventCount(race, &event); ++i) {
        event.carIndex = car;
        if (event.receive(race, i)) showNoticeSpeed(display, event.speed);
    }
}

void receiveRaceInformation(NoticeDisplay *display, RaceFreeRun *race) {
    RaceDisplayInformationEvent event;
    for (int i = 0; i < eventCount(race, &event); ++i) {
        event.carIndex = -1;
        if (!event.receive(race, i)) return;
        int index = event.carIndex;
        const char *model = ((NoticeRace *)race)->grid->entries[index]->spec.modelId();
        char text[128];
        text[0] = 0;
        switch (event.code) {
        case 1:
            pdistd::sprintf(text, RaceDisplayTranslations[9], model);
            break;
        case 2:
            ((DisplaySelection *)display)->selectCar(index);
            pdistd::sprintf(text, RaceDisplayTranslations[10], model);
            break;
        case 3:
            if (index < 0 || index == display->currentCar) strcpy(text, RaceDisplayTranslations[11]);
            break;
        case 4:
            if (index < 0 || index == display->currentCar) strcpy(text, RaceDisplayTranslations[12]);
            break;
        case 5:
            if (index == display->currentCar) strcpy(text, RaceDisplayTranslations[14]);
            break;
        case 6:
            if (index < 0 || index == display->currentCar) {
                display->notify();
                updateEngineVoice((void *)21);
            }
            break;
        default:
            return;
        }
        NoticeLabel *label = &display->label;
        setNoticeFont(label, "sw_16");
        label->color = 0x802bcc49;
        showNoticeLabel(label, text, 3.0f, 0.0f);
    }
}

void DisplaySelection::selectFirstPlayer() {
    selectCar(findPlayer(1));
}

void DisplaySelection::selectCar(int index) {
    if (!cars || index < 0 || index >= race->grid->count) return;
    transition.start(&cars[index], 0.0f);
    label.setText("");
}

void showNoticeTime(NoticeDisplay *panel, int time) {
    char text[32];

    formatNoticeTime(text, time);
    NoticeLabel *label = panel->notice();
    label->color = 0x802bcc49;
    setNoticeFont(label, "sw_20");
    showNoticeLabel(label, text, 3.0f, 0.0f);
}

// Japan prints a fixed "%d Laps"; the other releases take the format from the
// translated race messages.
void showNoticeLaps(NoticeDisplay *panel, int laps) {
    NoticeLabel *label = panel->notice();
    char text[32];

    label->color = laps >= 0 ? 0x800000f0 : 0x80ff8080;
    text[0] = laps >= 0 ? '+' : 127;
#if GT3_LOCALIZED_TEXT
    pdistd::sprintf(text + 1, RaceDisplayTranslations[RaceMessage::LapDiffInfo], laps > -1 ? laps : 0 - laps);
#else
    pdistd::sprintf(text + 1, "%d Laps", laps > -1 ? laps : 0 - laps);
#endif
    setNoticeFont(label, "sw_16");
    label->offsetX = 0;
    label->offsetY = 25;
    showNoticeLabel(label, text, 3.0f, -3.0f);
}

// The compared car's icon stands beside the notice, on the side of its sign.
void showTimeDifference(DifferenceDisplay *panel, int difference, int index) {
    char text[32];
    int offset = 0;
    NoticeLabel *label = panel->notice();
    int x = label->x;

    if (index >= 0 && panel->cars) {
        if (difference >= 0) {
            x -= 62;
            offset = 37;
        } else {
            x += 62;
            offset = -37;
        }
        DifferenceCar *car = &panel->cars[index];
        DifferenceIcon *icon = &panel->icon;
        icon->car = car;
        icon->place(x, label->y + 20);
        icon->setTimes(-label->delay, 3.0f);
        icon->frames = VideoFrameRate * 6 / 5;
        icon->visible = label->visible;
    }
    label->offsetX = offset;
    label->offsetY = 25;
    setNoticeFont(label, "sw_16");
    label->color = difference >= 0 ? 0x800000f0 : 0x80ff8080;
    text[0] = difference >= 0 ? '+' : 127;
    formatNoticeTime(text + 1, difference >= 0 ? difference : -difference);
    showNoticeLabel(label, text, 3.0f, -3.0f);
}

void showNoticeSpeed(NoticeDisplay *panel, float speed) {
    char text[32];

    const char *unit = raceUnits.speedLabel();
    pdistd::sprintf(text, "%.1f%s", speed, unit);
    NoticeLabel *label = panel->notice();
    label->color = 0x802bcc49;
    setNoticeFont(label, "sw_16");
    showNoticeLabel(label, text, 3.0f, 0.0f);
}

void showRecordEndNotice(NoticeDisplay *panel) {
    NoticeLabel *label = panel->notice();

    label->color = 0x802bcc49;
    setNoticeFont(label, "sw_16");
    showNoticeLabel(label, RaceDisplayTranslations[RaceMessage::RecordEnd], 3.0f, 0.0f);
}

extern "C" void raceDisplayPrepareRaceNoop(void) {
}

struct FreeRunPanel {
    int header[3];
    int mode;
    char reserved[GT3_RACE_DISPLAY_MESSAGE_OFFSET - 16];
    DisplayMessage message;
};

void prepareFreeRunNotice(void *panel) {
    FreeRunPanel *display = (FreeRunPanel *)panel;
#if GT3_REVISED_HUD_EVENTS
    if (display->mode != 0) return;
#endif
    DisplayMessage &message = display->message;
    message.setColor(0x80d0d0d0);
    message.show("@start", 1.0f, 0.0f);
}

void finishFreeRunNotice(FreeRunPanel *panel) {
    if (panel->mode == 0) {
        panel->message.setColor(0x80d0d0d0);
        panel->message.show("@finish", 4.0f, 0.0f);
    }
}

enum {
    TachSize = GT3_RACE_TACH_SIZE,
    SpeedSize = GT3_RACE_SPEED_SIZE,
    BoostSize = GT3_RACE_BOOST_SIZE
};

struct MapInstrument : DisplayItem {
    float scaleX, scaleY;
    void setScale(float x, float y) { scaleX = x; scaleY = y; }
    unsigned char state[32];
};

struct RankInstrument : DisplayItem {
    int rank;
    float scale;
    void setScale(float value) { scale = value; }
};

struct GearInstrument : DisplayItem {
    int gear, suggestion;
    int xOffset, yOffset;
    void placeMarker(int x, int y) { xOffset = x; yOffset = y; }
    int state[2];
};

struct DigitalInstrument : DisplayItem {
    int speed, unitX, unitY;
    void placeUnit(int x, int y) { unitX = x; unitY = y; }
};

struct RaceInstruments {
    int header[2];
    int layout;
    int mode[2];
    int selection;
    void *race, *icons;
    MapInstrument map;
    InstrumentSlot<36> lap;
    RankInstrument rank;
    InstrumentSlot<72> history;
    DisplayValueSlot raceTime, bestTime, splitTime, lastLap, currentLap;
    InstrumentSlot<72> sectors[3];
    DisplayValueSlot gap, record;
    MessageGroup notices, information;
    DisplayMessage driving, auxiliary, warning;
    unsigned char control[44];
    DisplayItem *activeTach;
    InstrumentSlot<TachSize> onboard, remote;
    InstrumentSlot<68> battle;
    InstrumentSlot<SpeedSize> speed;
    InstrumentSlot<BoostSize> boost;
    InstrumentSlot<40> engineDistance, distance;
    InstrumentSlot<32> indicators;
    DigitalInstrument digitalSpeed;
    GearInstrument gear;
    InstrumentSlot<28> backPanel;
    DisplayMessage banner;
    InstrumentSlot<40> monitor;
    InstrumentSlot<32> steering;
    InstrumentSlot<48> tires;
    DisplayMessage start, finish;
    DisplayItem replay;
    InstrumentSlot<40> speedLabel, icon;
    unsigned char options[14];
    unsigned char showTires;
};

struct LayoutDetail {
    unsigned long key;
    unsigned short type, variant;
    char alignment[12];
    short selection, x, y, width, height;
};

static inline LayoutDetail *currentDetail() {
    return (LayoutDetail *)raceModeDatabase.detail;
}

int applyInstrumentLayout(RaceInstruments *display, int selection) {
    if (display->selection == selection) return 1;
    display->selection = selection;
    if (!raceModeDatabase.selectId(display->layout)) return 0;
    hideRaceInstruments(display);
    for (int i = 0; i < raceModeDatabase.detailCount(); ++i) {
        raceModeDatabase.selectDetail(i);
        if (currentDetail()->selection != 127 && currentDetail()->selection != selection) continue;
        switch (currentDetail()->type) {
        case 0: break;
        case 1:
            race_display_apply_layout(&display->rank);
            display->rank.setScale(currentDetail()->width * 0.01f);
            break;
        case 2: race_display_apply_layout(&display->lap); break;
        case 6: race_display_apply_layout(&display->driving); break;
        case 7: race_display_apply_layout(&display->notices); break;
        case 11:
            applyTimeLayout(display, selection);
            break;
        case 8: race_display_apply_layout(&display->sectors[currentDetail()->variant]); break;
        case 9:
            race_display_apply_layout(&display->map);
            display->map.setScale(currentDetail()->width * 0.01f, currentDetail()->height * 0.01f);
            break;
        case 10: race_display_apply_layout(&display->replay); break;
        case 14:
            race_display_apply_layout(&display->onboard);
            display->activeTach = &display->onboard;
            break;
        case 15:
            race_display_apply_layout(&display->remote);
            display->activeTach = &display->remote;
            break;
        case 16:
            race_display_apply_layout(&display->battle);
            display->activeTach = &display->battle;
            break;
        case 17: race_display_apply_layout(&display->speed); break;
        case 4: race_display_apply_layout(&display->boost); break;
        case 19:
            race_display_apply_layout(&display->gear);
            if ((currentDetail()->variant & 1) == 0)
                display->gear.placeMarker(-35, 0);
            else
                display->gear.placeMarker(-4, -12);
            break;
        case 18:
            race_display_apply_layout(&display->digitalSpeed);
            display->digitalSpeed.placeUnit(currentDetail()->width, currentDetail()->height);
            break;
        case 20: race_display_apply_layout(&display->engineDistance); break;
        case 21: race_display_apply_layout(&display->distance); break;
        case 22: race_display_apply_layout(&display->indicators); break;
        case 3: {
            int variant = currentDetail()->variant;
            if (variant < 64) {
                ((RaceDisplay *)display)->setInstrumentLayout(variant);
            } else {
                race_display_apply_layout(&display->backPanel);
                chooseBackPanel((HudBackPanel *)&display->backPanel, currentDetail()->variant);
            }
            break;
        }
        case 23: race_display_apply_layout(&display->auxiliary); break;
        case 24: race_display_apply_layout(&display->warning); break;
        case 25: race_display_apply_layout(&display->information); break;
        case 26:
            if (!currentDetail()->variant) race_display_apply_layout(&display->start);
            else race_display_apply_layout(&display->finish);
            break;
        case 13: race_display_apply_layout(&display->monitor); break;
        case 12: race_display_apply_layout(&display->steering); break;
        case 5:
            if (display->showTires) race_display_apply_layout(&display->tires);
            break;
        }
    }
    return 1;
}

void hideRaceInstruments(RaceInstruments *display) {
    display->map.hide();
    display->lap.hide();
    display->rank.hide();
    display->history.hide();
    display->raceTime.hide();
    display->bestTime.hide();
    display->splitTime.hide();
    display->lastLap.hide();
    display->currentLap.hide();
    for (int i = 0; i < 3; ++i)
        display->sectors[i].hide();
    display->gap.hide();
    display->record.hide();
    display->notices.hide();
    display->driving.hide();
    display->driving.clear();
    display->speedLabel.hide();
    display->icon.hide();
    display->onboard.hide();
    display->remote.hide();
    display->battle.hide();
    display->speed.hide();
    display->boost.hide();
    display->engineDistance.hide();
    display->distance.hide();
    display->indicators.hide();
    display->digitalSpeed.hide();
    display->gear.hide();
    display->backPanel.hide();
    display->replay.hide();
    display->tires.hide();
    display->monitor.hide();
    display->steering.hide();
    display->auxiliary.hide();
    display->auxiliary.clear();
    display->information.hide();
    display->information.reset();
    display->warning.hide();
    display->start.hide();
    display->finish.hide();
}

void applyTimeLayout(RaceInstruments *display, int) {
#if GT3_LOCALIZED_TEXT
#define TIME_LABEL(index, original) (RaceDisplayTranslations[RaceMessage::TotalTimeLabel + (index)])
#else
#define TIME_LABEL(index, original) (original)
#endif
    switch (currentDetail()->variant) {
    case 1: race_display_apply_layout(&display->history); break;
    case 2:
        race_display_apply_layout(&display->raceTime);
        display->raceTime.setText(TIME_LABEL(0, "Total"));
        break;
    case 3:
    case 6:
        race_display_apply_layout(&display->bestTime);
        display->bestTime.setText(TIME_LABEL(1, "Best"));
        break;
    case 4:
        race_display_apply_layout(&display->lastLap);
        display->lastLap.setText(TIME_LABEL(2, "Last"));
        break;
    case 5:
        race_display_apply_layout(&display->currentLap);
        display->currentLap.setText(TIME_LABEL(3, "Lap"));
        break;
    case 7:
        race_display_apply_layout(&display->splitTime);
        display->splitTime.setText(TIME_LABEL(4, "Record"));
        break;
    case 8:
        race_display_apply_layout(&display->splitTime);
        display->splitTime.setText(TIME_LABEL(5, "Record Lap"));
        break;
    case 9:
        race_display_apply_layout(&display->splitTime);
        race_display_apply_layout(&display->speedLabel);
        break;
    case 10:
        race_display_apply_layout(&display->currentLap);
        display->currentLap.setText(TIME_LABEL(6, "Time"));
        break;
    case 11:
        race_display_apply_layout(&display->gap);
        display->gap.setText(TIME_LABEL(7, "Record"));
        break;
    case 12:
        race_display_apply_layout(&display->record);
        display->record.setText(TIME_LABEL(8, "Best"));
        break;
    case 13:
        race_display_apply_layout(&display->splitTime);
        display->splitTime.setText(TIME_LABEL(9, "Fastest"));
        break;
    case 14:
        race_display_apply_layout(&display->raceTime);
        display->raceTime.setText(TIME_LABEL(10, "Time"));
        break;
    }
#undef TIME_LABEL
}

void RaceDisplay::setInstrumentLayout(int mode) {
    const InstrumentLayout *layout;
    switch (mode) {
    case 0:
        layout = onboardLayout;
        digitalSpeed.setUnitPosition(-44, 20);
        activeTach = &onboardTach;
        gear.setOffset(-35, 0);
        chooseBackPanel(reinterpret_cast<HudBackPanel *>(&backPanel), 65);
        break;
    case 1:
        layout = remoteLayout;
        digitalSpeed.setUnitPosition(5, 0);
        activeTach = &remoteTach;
        gear.setOffset(-4, -12);
        chooseBackPanel(reinterpret_cast<HudBackPanel *>(&backPanel), 64);
        break;
    default:
        return;
    }
    for (; layout->member; ++layout) {
        (this->*layout->member).setRect(layout->x, layout->y, layout->width, layout->height);
        (this->*layout->member).setAlign(layout->alignX, layout->alignY);
        (this->*layout->member).visible = 1;
    }
}

void race_display_apply_layout(void *objPtr) {
    struct LayoutRec {
        unsigned char pad0[12];
        unsigned char field_c;
        unsigned char pad13[5];
        unsigned char field_12;
        unsigned char pad19[7];
        short x;
        short y;
        short w;
        short h;
    };
    struct LayoutLoader {
        unsigned char pad0[12];
        LayoutRec *rec;
    };
    RaceDisplayObjectBase *object = static_cast<RaceDisplayObjectBase *>(objPtr);
    if (object) {
        LayoutLoader *loader = (LayoutLoader *)raceModeDatabaseRef;
        object->setPos(loader->rec->x, loader->rec->y);
        object->setSize(loader->rec->w, loader->rec->h);
        object->setAlign(loader->rec->field_12, loader->rec->field_c);
        object->visible = 1;
    }
}

HudTexEnv *displayTexture(const char *name) {
    return lookupHudTexture(raceDisplayLanguageResource, name);
}

__asm__(".comm __ti14RaceRoundMeter,12,8");
__asm__(".comm __ti20RaceDisplayDiffEvent,12,8");
