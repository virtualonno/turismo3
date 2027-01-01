#ifndef CORE_HUD_RACE_INSTRUMENTS_H
#define CORE_HUD_RACE_INSTRUMENTS_H

#include "core/hud/race_display_object.h"
#include "core/system/video_mode.h"

#ifdef GT3_EMIT_RACE_VALUE_DISPLAY_BASE_RTTI
class RaceValueDisplayBase : public RaceDisplayObjectBase {
public:
    RaceValueDisplayBase() __asm__("__12DisplayValue");
    virtual void v05() = 0;
    void setText(const char *value) __asm__("setText__12DisplayValuePCc");
    void setFormat(int value);

protected:
    unsigned int color;
    int valueFormat;
    float labelWidth;
    char label[32];
};
#endif

#ifdef __GNUG__
#pragma interface
#endif

struct HudTexEnv;

// The classes and their methods stand in the original's order: the implementing unit emits
// their tables, inline methods and type functions in the reverse of it.
class RaceLapDisplay : public RaceDisplayObjectBase {
    friend class RaceDisplay;
    int currentLap;
    int totalLaps;
    float labelWidth;

public:
    RaceLapDisplay() __asm__("constructRaceLapDisplay__FP15LapDisplayState");
    virtual void v05();
    void setTotalLaps(int value) { totalLaps = value; }
    void setLap(int value) { currentLap = value; }
};

class RaceRankDisplay : public RaceDisplayObjectBase {
    int rank;
    float scale;

public:
    RaceRankDisplay() __asm__("constructRaceRankDisplay__FP16RankDisplayState");
    virtual void v05();
    void setRank(int value) { rank = value; }
    void setScale(float value) { scale = value; }
};

class RaceDigitalSpeedmeter : public RaceDisplayObjectBase {
    int speed;
    int unitX;
    int unitY;

public:
    RaceDigitalSpeedmeter() __asm__("constructRaceOdometer__FP13OdometerState");
    virtual void v05();
    void setSpeed(int value) { speed = value; }
    void setUnitPosition(int x, int y) { unitX = x; unitY = y; }
};

class RaceOdometer : public RaceDisplayObjectBase {
    unsigned int distance;
    float textWidth;
    char format[8];

public:
    RaceOdometer() __asm__("__13DisplayNumber");
    virtual void v05();
    void setDistance(unsigned int value) { distance = value; }
    void setDigits(int digits) __asm__("setDigits__13DisplayNumberi");
};

class RaceGearDisplay : public RaceDisplayObjectBase {
    int gear;
    int suggestedGear;
    int offsetX;
    int offsetY;
    unsigned char flashing;
    unsigned char enabled;
    unsigned char blinkSuggestion;
    unsigned char flashPhase;
    unsigned char suggestionPhase;

public:
    RaceGearDisplay() __asm__("constructRaceGearDisplay__FP16GearDisplayState");
    virtual void advance();
    virtual void v05();
    void showGear(int value) { gear = value; }
    void suggestGear(int value) { suggestedGear = value; }
    void setFlashing(int value) { flashing = value; }
    void setOffset(int x, int y) { offsetX = x; offsetY = y; }
    void setEnabled(int value) { enabled = value; }
    void setBlinkSuggestion(int value) { blinkSuggestion = value; }
};

#ifndef GT3_EMIT_RACE_VALUE_DISPLAY_BASE_RTTI
class RaceValueDisplayBase : public RaceDisplayObjectBase {
public:
    RaceValueDisplayBase() __asm__("__12DisplayValue");
    virtual void v05() = 0;
    void setText(const char *value) __asm__("setText__12DisplayValuePCc");
    void setFormat(int value);

protected:
    unsigned int color;
    int valueFormat;
    float labelWidth;
    char label[32];
};
#endif

class RaceTimeDisplay : public RaceValueDisplayBase {
    int time;

public:
    RaceTimeDisplay() __asm__("constructRaceTimeDisplay__FP16TimeDisplayState");
    virtual void v05() __asm__("drawTimeReadout__FP11TimeReadout");
    void setTime(int value) __asm__("raceTimeDisplaySetTime__FUiUi");
    int getTime() const __asm__("raceTimeDisplayGetTime__FUi");
};

inline void RaceTimeDisplay::setTime(int value) { time = value; }
inline int RaceTimeDisplay::getTime() const { return time; }

class RaceLapTimesDisplay : public RaceDisplayObjectBase {
    enum { Capacity = 8 };
    int completed;
    int count;
    int lines;
    unsigned int times[Capacity];
    float scale;

public:
    RaceLapTimesDisplay();
    virtual void v05() __asm__("drawLapHistory__FP10LapHistory");
    void reset();
    void append(unsigned int time);
    void setCurrentTime(unsigned int time);
    void setLines(int value) { lines = value; }
    void setScale(float value) { scale = value; }
};

class RaceMessageDisplay : public RaceDisplayObjectBase {
    float elapsed;
    float duration;
    float offsetX;
    float offsetY;
    unsigned color;
    int fadeFrames;
    float textWidth, textScale;
    char font[16];
    char text[64];

public:
    RaceMessageDisplay() __asm__("__14DisplayMessage");
    virtual void advance();
    virtual void v05() __asm__("renderMessage__18RaceMessageDisplay");
    void show(const char *message, float seconds, float delay)
        __asm__("show__14DisplayMessagePCcff");
    void selectFont(const char *name) __asm__("setMessageFont");
    int isActive() const;
    void clear() __asm__("clear__14DisplayMessage");
    void setTiming(float seconds, float delay);
    void setColor(int value);
    void setOffset(float x, float y);
    void setFade(int intervals);
    unsigned long isFinished() const __asm__("isMonitorFloat18AtLeast1c__FUi");
};

inline void RaceMessageDisplay::clear() { show("", -1.0f, 0.0f); }
inline void RaceMessageDisplay::setTiming(float seconds, float delay) {
    duration = seconds;
    elapsed = -delay;
}
inline void RaceMessageDisplay::setColor(int value) { color = value; }
inline void RaceMessageDisplay::setOffset(float x, float y) {
    offsetX = x;
    offsetY = y;
}
inline void RaceMessageDisplay::setFade(int intervals) {
    fadeFrames = intervals * HudNoticeFadeFrames;
}
inline unsigned long RaceMessageDisplay::isFinished() const {
    float current = elapsed;
    return duration <= current ? 1 : 0;
}

// Queued notices share one style and scroll through eight message lines.
class RaceEventDisplay : public RaceDisplayObjectBase {
    int first, count;
    unsigned color;
    float delay, duration;
    char font[16];
    RaceMessageDisplay messages[8];

public:
    RaceEventDisplay() __asm__("__12MessageGroup");
    virtual void advance() __asm__("update__22DisplayInstrumentPanel");
    virtual void v05() __asm__("refresh__12MessageGroup");
    void reset() __asm__("reset__12MessageGroup");
    void show(const char *text, float seconds, float delay)
        __asm__("showNoticeLabel__FP11NoticeLabelPCcff");
    void setEventColor(unsigned value) __asm__("setEventDisplayColor__FUiUi");
    void setNoticeOffset(int x, int y) __asm__("setNoticeOffset__FP11NoticeLabelii");
    float getDelay() const __asm__("getMonitorFloat36__FUi");
    float getDuration() const __asm__("getMonitorFloat40__FUi");
};

inline void RaceEventDisplay::setEventColor(unsigned value) { color = value; }
inline void RaceEventDisplay::setNoticeOffset(int x, int y) {
    first = x;
    count = y;
}
inline float RaceEventDisplay::getDelay() const { return delay; }
inline float RaceEventDisplay::getDuration() const { return duration; }

class RaceIndicators : public RaceDisplayObjectBase {
    signed char flags[4];
    signed char phase;

public:
    RaceIndicators() __asm__("constructRaceIndicators__FP15IndicatorsState");
    virtual void advance() __asm__("advanceRaceIndicators__FUi");
    virtual void v05() __asm__("drawIndicatorLights__FP15IndicatorLights");
    void setFlag0(unsigned int value) __asm__("setMonitorByte24__FUiUi");
    void setFlag1(unsigned int value) __asm__("setMonitorByte25__FUiUi");
    void setFlag2(unsigned int value) __asm__("setMonitorByte26__FUiUi");
    void setFlag3(unsigned int value) __asm__("setMonitorByte27__FUiUi");
};

inline void RaceIndicators::setFlag0(unsigned int value) { flags[0] = value; }
inline void RaceIndicators::setFlag1(unsigned int value) { flags[1] = value; }
inline void RaceIndicators::setFlag2(unsigned int value) { flags[2] = value; }
inline void RaceIndicators::setFlag3(unsigned int value) { flags[3] = value; }

class RaceBackPanel : public RaceDisplayObjectBase {
    int panel;

public:
    RaceBackPanel() __asm__("constructRaceBackPanel__FP19DisplayObjectHeader");
    virtual ~RaceBackPanel() {}
    virtual void v05() __asm__("renderHudBackPanel__FP12HudBackPanel");
};

class RaceABMonitor : public RaceDisplayObjectBase {
    HudTexEnv *acceleratorGauge;
    HudTexEnv *brakeGauge;
    float accelerator, brake;

public:
    RaceABMonitor() __asm__("constructRaceABMonitor__FP14ABMonitorState");
    virtual ~RaceABMonitor() {}
    virtual void v05();
    void setAccelerator(float value) __asm__("setMonitorSlot32Float__FUif");
    void setBrake(float value) __asm__("setABMonitorBrake__FPcf");
};

inline void RaceABMonitor::setAccelerator(float value) { accelerator = value; }
inline void RaceABMonitor::setBrake(float value) { brake = value; }

class RaceSteeringDisplay : public RaceDisplayObjectBase {
    HudTexEnv *gauge;
    float angle;

public:
    RaceSteeringDisplay() __asm__("constructRaceSteeringDisplay__FP20SteeringDisplayState");
    virtual ~RaceSteeringDisplay() {}
    virtual void v05();
    void setAngle(float value) { angle = value; }
};

class RaceTireWearDisplay : public RaceDisplayObjectBase {
    HudTexEnv *gauge;
    unsigned int colors[4];
    signed char enabled[4];

public:
    RaceTireWearDisplay() __asm__("constructRaceTireWearDisplay__FP20TireWearDisplayState");
    virtual ~RaceTireWearDisplay() {}
    virtual void v05();
    void setColor(int wheel, unsigned int red, unsigned int green, unsigned int blue) {
        colors[wheel] = 0x80000000U | (blue << 16) | (green << 8) | red;
    }
    void setEnabled(int wheel, int flag) {
        signed char *state = enabled;
        state += wheel;
        if (flag)
            *state = 1;
        else
            *state = 0;
    }
};

class RaceSpeedDisplay : public RaceValueDisplayBase {
    float speed;

public:
    RaceSpeedDisplay() __asm__("constructRaceSpeedDisplay__FP17SpeedDisplayState");
    virtual void v05();
    void setSpeed(float metresPerSecond) { speed = metresPerSecond; }
};

// A 64 x 32 RGBA icon and its upload pointer.
struct RaceCarIcon {
    unsigned char storage[0x2040];
    const void *pixels;
};

class RaceCarIconDisplay : public RaceDisplayObjectBase {
    const RaceCarIcon *icon;
    float elapsed;
    float duration;
    int fadeFrames;

public:
    RaceCarIconDisplay() __asm__("constructRaceCarIconDisplay__FP19CarIconDisplayState");
    int isActive() const;
    virtual void advance();
    virtual void v05();
    void setCarIndex(int iconAddress);
    void setTiming(float seconds, float delay);
    void setFade(int intervals);
    unsigned long isFinished() const __asm__("isReplayModeDisplayTimerDone__FUi");
};

inline void RaceCarIconDisplay::setCarIndex(int iconAddress) {
    icon = reinterpret_cast<const RaceCarIcon *>(iconAddress);
}
inline void RaceCarIconDisplay::setTiming(float seconds, float delay) {
    duration = seconds;
    elapsed = -delay;
}
inline void RaceCarIconDisplay::setFade(int intervals) {
    fadeFrames = intervals * HudNoticeFadeFrames;
}
inline unsigned long RaceCarIconDisplay::isFinished() const {
    float current = elapsed;
    return duration <= current ? 1 : 0;
}

class RaceReplayModeDisplay : public RaceDisplayObjectBase {
    HudTexEnv *leftButton, *rightButton, *texture;
    float time;
    int mode;

public:
    RaceReplayModeDisplay() __asm__("constructRaceReplayModeDisplay__FP22ReplayModeDisplayState");
    virtual void advance() __asm__("tick__17DisplayFlashTimer");
    virtual void v05();
    void setTime(float value) __asm__("setReplayModeDisplayTime__FPcf");
    static const char *textureName(int mode);
};

inline void RaceReplayModeDisplay::setTime(float value) { time = value; }

#endif
