#ifndef CORE_HUD_RACE_DISPLAY_H
#define CORE_HUD_RACE_DISPLAY_H

#include "core/hud/back_panel.h"
#include "core/hud/race_display_base.h"
#include "core/hud/race_instruments.h"
#define GT3_DEFER_RACE_ONBOARD_SPEEDMETER_H
#include "core/hud/race_tachometer.h"
#undef GT3_DEFER_RACE_ONBOARD_SPEEDMETER_H
#include "core/hud/race_onboard_speedmeter.h"
inline RaceOnboardSpeedmeter::~RaceOnboardSpeedmeter() {}
#define RACE_MINIMAP_INLINE_DTOR
#include "core/hud/race_minimap.h"
#include "core/hud/value_displays.h"
#include "gt3/edition.h"
#include "gt3/edition_bindings.h"
#include "gt3/edition_manifest.h"

class RaceBasic;

// Pulses shared by the blinking readouts.
struct DisplayTransition {
    int state[4];

    DisplayTransition() __asm__("initDisplayTransition");
};

struct DisplayEventMask {
    float bits;

    DisplayEventMask() { clearRaceTimingValue(reinterpret_cast<unsigned *>(&bits)); }
    void copy(const DisplayEventMask &other) { bits = other.bits; }
};

struct ModeOverlay;

class RaceDisplay : public RaceDisplayBase {
    int raceLayout, layout, mode, shownCar, selection;
    int primaryIndex;
    int secondaryIndex;
    RaceMiniMap map;
    DisplayTransition transition;
    RaceLapDisplay lap;
    RaceRankDisplay rank;
    RaceLapTimesDisplay lapTimes;
    RaceTimeDisplay raceTime, bestTime, splitTime, lastLap, currentLap;
    RaceTimeDisplay sectors[3];
    RaceSpeedDisplay splitSpeed, recordSpeed;
    RaceEventDisplay notices, information;
    RaceMessageDisplay driving, auxiliary;
    RaceReplayModeDisplay replayMode;
    RaceMessageDisplay warning;
    RaceMeterBase *activeTach;
public:
    RaceOnboardTachometer onboardTach;
    RaceRemoteTachometer remoteTach;
    RaceBattleTachometer battleTach;
    RaceOnboardSpeedmeter speed;
    RaceBoostmeter boost;
    RaceOdometer engineDistance;
    RaceOdometer carDistance;
    RaceIndicators indicators;
    RaceDigitalSpeedmeter digitalSpeed;
    RaceGearDisplay gear;
    RaceBackPanel backPanel;
    RaceMessageDisplay banner;
    RaceABMonitor pedals;
    RaceSteeringDisplay steering;
    RaceTireWearDisplay tires;
    RaceMessageDisplay start, finish;
    RaceDisplayObjectBase replay;
    RaceCarIconDisplay rivalIcon, differenceIcon;
    DisplayEventMask events;
    unsigned char displayState;
    unsigned char previewCar;
    signed char previousCar;
    signed char currentCar;
    signed char flags;
    signed char shownPlayer;
    bool keepRaceLayout : 8;
    bool optionEnabled : 8;
    unsigned char transitions[2];
    bool showTireWear : 8;
    bool displayOption : 8;
    bool freePractice : 8;
    bool endurance : 8;
    bool displayReserved : 8;
    bool hideLap : 8;
    bool lastOption : 8;

public:
    RaceDisplay();
    virtual void initialize(RaceBasic *race, int layout, int mode);
    virtual void finalize() __asm__("raceDisplayNoop");
    virtual void advance() __asm__("advanceRaceDisplay");
    virtual void draw(Surface *surface) __asm__("drawBaseOverlay__FP11ModeOverlayPv");
#if GT3_REVISED_HUD_EVENTS
    virtual void setOptionEnabled(int value) __asm__("raceDisplaySetOptionEnabled__FPvi");
    virtual int isOptionEnabled() __asm__("raceDisplayIsOptionEnabled__FUi");
    virtual void setPrimaryIndex(int value);
    virtual void setCurrentCar(int value) __asm__("raceDisplayStoreCurrentCar__FPvi");
    virtual void setPreviewCar(int value) __asm__("raceDisplayStorePreviewCar__FPvi");
#else
    virtual void setOptionEnabled(int value) __asm__("raceDisplaySetOptionEnabledJp__FUiUi");
    virtual int isOptionEnabled() __asm__("raceDisplayIsOptionEnabledJp__FUi");
    virtual void setPrimaryIndex(int value);
    virtual void setCurrentCar(int value) __asm__("raceDisplayStoreCurrentCarJp__FUiUi");
    virtual void setPreviewCar(int value) __asm__("raceDisplayStorePreviewCarJp__FUiUi");
#endif
    virtual void setVisibleMode(int enable) __asm__("race_display_set_visible_mode__FPvi");
    virtual void setFlag0(int enabled);
    virtual void setFlag1(int enabled);
    virtual void setFlag2(int enabled);
    virtual void setFlag3(int enabled);
    virtual void setFlag4(int enabled);
#if GT3_REVISED_HUD_EVENTS
    virtual int finishMessage() __asm__("raceDisplayReplayObject__FUi");
#else
    virtual int finishMessage() __asm__("raceDisplayReplayObjectJp__FUi");
#endif
    virtual void showRaceFinish(void *race, int car, int place)
        __asm__("showRaceFinish__FP13NoticeDisplayP10NoticeRaceii");
    virtual void prepareRace() __asm__("raceDisplayPrepareRaceNoop");
    virtual void prepareFreeRunNotice() __asm__("prepareFreeRunNotice__FPv");
    virtual void finishFreeRunNotice() __asm__("finishFreeRunNotice__FP12FreeRunPanel");
    virtual void showNoticeTime(int) __asm__("showNoticeTime__FP13NoticeDisplayi");
    virtual ~RaceDisplay();
    // draw() under the name its definition and the overlay hooks still use.
    void drawBaseOverlay(ModeOverlay *overlay, void *context)
        __asm__("drawBaseOverlay__FP11ModeOverlayPv");
    void selectFirstPlayer() __asm__("selectFirstPlayer__16DisplaySelection");
    void loadResources() __asm__("loadRaceDisplayResources__Fv");
    void releaseResources() __asm__("race_display_release_shared__Fv");
    void setInstrumentLayout(int mode);
    static void *languageResource();
    static void selectModeThree();
    int getPrimaryIndex() const;
    void setSecondaryIndex(int value);
#if GT3_REVISED_HUD_EVENTS
    // The two corresponding JP setters already have separate definitions.
    void setDisplayState(int value);
    void setLastOption(bool value);
    void setDisplayOption(bool value);
#endif
};

#endif
