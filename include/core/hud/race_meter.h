#ifndef CORE_HUD_RACE_METER_H
#define CORE_HUD_RACE_METER_H

#ifdef __GNUG__
#pragma interface
#endif

#include "core/hud/race_meter_base.h"
#include "gt3/edition.h"
#include "gt3/edition_manifest.h"

#ifdef ROUND_METER_OWNER
#include "display_object_lifetime.h"
#include "core/hud/hud_texture.h"

HudTexEnv *lookupHudTexture(void *table, const char *name);
#endif

struct PglDisplayList;

// The later releases draw a wider ring of ticks on round meters.
#define ROUND_METER_RING_WIDTH GT3_ROUND_METER_RING_WIDTH

class RaceRoundMeterBase : public RaceMeterBase {
public:
    unsigned int needleColor;
#if GT3_LARGE_DIAL_BUFFERS
    float lastValue;
#endif
    float centerX;
    float centerY;
    float needleLen;
    float needleRadius;
    float startAngle;
    float endAngle;
    float needleTail;
    float needleTip;

    RaceRoundMeterBase();
    virtual ~RaceRoundMeterBase();

    virtual void draw(void *ctx, int carIndex);
    virtual void drawMeter();
#ifdef ROUND_METER_OWNER
    virtual void drawDial() __asm__("roundMeterBaseDrawDial");
    virtual void drawNeedle();

    void setCenter(float x, float y);
    void setNeedleSize(float radius, float aspect);
    void setAngleRange(float startDeg, float endDeg);
    void setNeedleSpan(float tail, float tip) {
        this->needleTail = tail;
        this->needleTip = tip;
    }
    void setNeedleColor(unsigned int color) {
        this->needleColor = color;
    }
#if !GT3_LARGE_DIAL_BUFFERS
    static float roundMeterCenterXJp(char *meter) __asm__("roundMeterCenterXJp");
#endif
    static float meterCameraDistance(unsigned int address) __asm__("meterCameraDistance__FUi");
#if GT3_LARGE_DIAL_BUFFERS
    static float roundMeterCenterY(unsigned int address) __asm__("roundMeterCenterY__FUi");
#endif
#else
    virtual void drawDial() __asm__("roundMeterBaseDrawDial");
    virtual void drawNeedle();

    void setCenter(float x, float y);
    void setNeedleSize(float radius, float aspect);
    void setAngleRange(float startDeg, float endDeg);
    void setNeedleColor(unsigned int color);
    void setNeedleSpan(float tail, float tip);
#endif
};

#ifdef ROUND_METER_OWNER
#if !GT3_LARGE_DIAL_BUFFERS
inline float RaceRoundMeterBase::roundMeterCenterXJp(char *meter) {
    return reinterpret_cast<const RaceRoundMeterBase *>(meter)->centerX;
}
#endif
inline float RaceRoundMeterBase::meterCameraDistance(unsigned int address) {
    const RaceRoundMeterBase *meter = reinterpret_cast<const RaceRoundMeterBase *>(address);
#if GT3_LARGE_DIAL_BUFFERS
    return meter->centerX;
#else
    return meter->centerY;
#endif
}
#if GT3_LARGE_DIAL_BUFFERS
inline float RaceRoundMeterBase::roundMeterCenterY(unsigned int address) {
    return reinterpret_cast<const RaceRoundMeterBase *>(address)->centerY;
}
#endif
inline void RaceRoundMeterBase::drawDial() {
}
#endif

/* A meter whose dial is a ring of ticks, one for each division of its range. The ring's
   lengths are in units of needleLen. */
class RaceRoundMeter : public RaceRoundMeterBase {
public:
    int dialReserved;
    int bufferIndex;    // the buffer the dial was built in, -1 before the first time
    float redline;      // ticks from here on take redlineColor; in the first division, none
    float ringRadius;   // of the ring's inner edge
    float ringWidth;
    float tickFill;     // the part of a division its tick covers
    float tickSpacingPad;
    float division;     // the value from one tick to the next
    unsigned int tickColor;
    unsigned int redlineColor;
    PglDisplayList *dial;
    void *buffers[2];   // into bufferMemory, on 16-byte boundaries
    unsigned char bufferMemory[2][GT3_ROUND_METER_BUFFER_SIZE];

    RaceRoundMeter();
    virtual ~RaceRoundMeter();

    virtual void drawDial();

    void initDial();
    void buildDialTex();

#ifdef ROUND_METER_OWNER
#if GT3_LARGE_DIAL_BUFFERS
    static void setMeterCameraRoll(unsigned int address, float value)
        __asm__("setMeterCameraRoll__FUif");
    void setTickStyle(float width, float fill, float division);
    static void setMeterCameraPitch(unsigned int address, float value)
        __asm__("setMeterCameraPitch__FUif");
#if GT3_MULTI_LANGUAGE_BOOT
    static float roundMeterRedlineEu(unsigned int address) __asm__("roundMeterRedlineEu__FUi");
#else
    static float roundMeterRedline(unsigned int address) __asm__("roundMeterRedline__FUi");
#endif
#else
    static void setMeterCameraPitch(unsigned int address, float value)
        __asm__("setMeterCameraPitch__FUif");
    void setTickStyle(float width, float fill, float division);
    static void roundMeterSetRedlineJp(unsigned int address, float value)
        __asm__("roundMeterSetRedlineJp__FUif");
    static float roundMeterMajorStep(float *meter) __asm__("roundMeterMajorStep__FPf");
#endif
    void setTickColors(unsigned int color, unsigned int pastRedline);
#else
    void setTickStyle(float width, float fill, float division) {
        this->ringWidth = width;
        this->tickFill = fill;
        this->division = division;
    }
    void setTickColors(unsigned int color, unsigned int pastRedline);
#endif
};

#ifdef ROUND_METER_OWNER
#if GT3_LARGE_DIAL_BUFFERS
inline void RaceRoundMeter::setMeterCameraRoll(unsigned int address, float value) {
    reinterpret_cast<RaceRoundMeter *>(address)->ringRadius = value;
}
inline void RaceRoundMeter::setTickStyle(float width, float fill, float division) {
    this->ringWidth = width;
    this->tickFill = fill;
    this->division = division;
}
inline void RaceRoundMeter::setMeterCameraPitch(unsigned int address, float value) {
    reinterpret_cast<RaceRoundMeter *>(address)->redline = value;
}
#if GT3_MULTI_LANGUAGE_BOOT
inline float RaceRoundMeter::roundMeterRedlineEu(unsigned int address) {
    return reinterpret_cast<const RaceRoundMeter *>(address)->redline;
}
#else
inline float RaceRoundMeter::roundMeterRedline(unsigned int address) {
    return reinterpret_cast<const RaceRoundMeter *>(address)->redline;
}
#endif
#else
inline void RaceRoundMeter::setMeterCameraPitch(unsigned int address, float value) {
    reinterpret_cast<RaceRoundMeter *>(address)->ringRadius = value;
}
inline void RaceRoundMeter::setTickStyle(float width, float fill, float division) {
    this->ringWidth = width;
    this->tickFill = fill;
    this->division = division;
}
inline void RaceRoundMeter::roundMeterSetRedlineJp(unsigned int address, float value) {
    reinterpret_cast<RaceRoundMeter *>(address)->redline = value;
}
inline float RaceRoundMeter::roundMeterMajorStep(float *meter) {
    return reinterpret_cast<const RaceRoundMeter *>(meter)->redline;
}
#endif
inline void RaceRoundMeter::setTickColors(unsigned int color, unsigned int pastRedline) {
    this->tickColor = color;
    this->redlineColor = pastRedline;
}
#endif

class RaceBarMeter : public RaceMeterBase {
public:
    RaceBarMeter();
    virtual ~RaceBarMeter() {}

    virtual void draw(void *ctx, int carIndex);
    void setTexture(const char *name);
    void bindTexEnv(void *texEnv) __asm__("raceBarMeterBindTexEnv__FUiUi");
};

#ifndef GT3_DEFER_RACE_ONBOARD_SPEEDMETER_H
#include "core/hud/race_onboard_speedmeter.h"
#endif
#include "core/hud/race_boostmeter.h"

#endif
