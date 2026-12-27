#ifdef __GNUG__
#pragma implementation "race_tachometer.h"
#endif
#define RACE_TACHOMETER_OWNER
#define GT3_DEFER_RACE_ONBOARD_SPEEDMETER_H
#include "core/hud/race_tachometer.h"
#include "gt3/edition_manifest.h"
#include "instrument_text.h"
#include <string.h>
#include <new>
#include "core/hud/race_display_types.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include "core/hud/race_hud_types.h"

struct TachoRedlineEntry {
    float maxRpm;
    float majorStep; // the rpm from one tick to the next
    const char *suffix;
};

RaceRoundTachometerBase::RaceRoundTachometerBase() {
    RaceRoundMeter &m = this->meter;
    this->setPrefix("");
    m.tickColor = 0x80808068U;
    m.redlineColor = 0x800000f0U;
    m.needleColor = 0x80a0a088U;
    m.visible = 1;
}

static inline void setMeterMaxValue(RaceMeterBase *m, float v) {
    m->maxValue = v;
}

void RaceRoundTachometerBase::setMaxValue(float rpm) {
    static const TachoRedlineEntry s_redlineTable[8] __asm__("s_redlineTable") = {
        {  6000.0f,  500.0f, "06" },
        {  7000.0f,  500.0f, "07" },
        {  8000.0f,  500.0f, "08" },
        {  9000.0f,  500.0f, "09" },
        { 10000.0f,  500.0f, "10" },
        { 11000.0f,  500.0f, "11" },
        { 12000.0f,  500.0f, "12" },
        { 18000.0f, 1000.0f, "18" },
    };
    char buf[128];
    for (int i = 0; i < 8; i++) {
        if (rpm <= s_redlineTable[i].maxRpm) {
            this->meter.setTickStyle(GT3_TACH_TICK_WIDTH, GT3_TACH_TICK_LENGTH, s_redlineTable[i].majorStep);
            strcpy(buf, this->prefix);
            strcat(buf, s_redlineTable[i].suffix);
            this->meter.setTexture(buf);
            break;
        }
    }
    setMeterMaxValue(&this->meter, rpm);
}

void RaceRoundTachometerBase::setPrefix(const char *text) {
    strcpy(prefix, text);
}

void RaceRoundTachometerBase::draw(void *ctx, int carIndex) {
    RaceRoundMeter &m = this->meter;
    m.RaceRoundMeterBase::draw(ctx, carIndex);
    switchDisplayFont(&hudFontDisplay, "meter#1");
    displayPackedColor(&hudFontDisplay, 0x80a0a088U);
    int ix = alignedDisplayPosition(m.x, m.w, m.alignX);
    int px = ix + (m.w >> 1) + (int)this->offX;
    int iy = alignedDisplayPosition(m.y, m.h, m.alignY);
    int py = iy + (m.h >> 1) + (int)this->offY;
    displayPointInt(&hudFontDisplay, px, py, 0);
    displayString(&hudFontDisplay, (const char *)(this->flag ? '=' : '>'));
}

RaceOnboardTachometer::RaceOnboardTachometer() {
    RaceRoundMeter &m = this->meter;
    m.setCenter(0.0f, 23.0f);
    m.setNeedleSize(75.0f, 1.0f);
    m.ringRadius = 0.95f;
    m.setAngleRange(72.5f, 287.5f);
    m.needleTip = 0.95f;
    m.needleTail = -0.2f;
    this->setPrefix("rev_");
    this->offX = -10;
    this->offY = -15;
}

RaceRemoteTachometer::RaceRemoteTachometer() {
    RaceRoundMeter &m = this->meter;
    m.setCenter(3.0f, 4.0f);
    m.setNeedleSize(73.0f, 1.0f);
    m.ringRadius = 0.95f;
    m.setAngleRange(29.85f, 238.34f);
    m.needleTail = 0.38f;
    m.needleTip = 0.9f;
    m.tickColor = 0x80808068U;
    m.redlineColor = 0x800000f0U;
    m.needleColor = 0x80a0a088U;
    this->setPrefix("revb_");
    this->offX = -2;
    this->offY = 28;
}

RaceBattleTachometer::RaceBattleTachometer() {
    this->flag = 0;
}

void RaceBattleTachometer::setMaxValue(float v) {
    this->bar.setTexture("meter_mini");
}

void RaceBattleTachometer::draw(void *ctx, int carIndex) {
    RaceBarMeter &b = this->bar;
    b.RaceBarMeter::draw(ctx, carIndex);
    switchDisplayFont(&hudFontDisplay, "meter#1");
    displayPackedColor(&hudFontDisplay, 0x80a0a088U);
    int px = alignedDisplayPosition(b.x, b.w, b.alignX);
    int iy = alignedDisplayPosition(b.y, b.h, b.alignY);
    displayPointInt(&hudFontDisplay, px, iy + 5, 0);
    displayString(&hudFontDisplay, (const char *)(this->flag ? '=' : '>'));
}

void RaceBattleTachometer::setTexture(const char *name) {
    this->bar.setTexture(name);
}

void RaceBattleTachometer::bindTexEnv(HudTexEnv *texEnv) {
    this->bar.bindTexEnv(texEnv);
}

void RaceBattleTachometer::setBarF0(int v) {
    this->bar.textureSet = v;
}

void RaceBattleTachometer::setRect(int x, int y, int w, int h) {
    RaceDisplayObjectBase *obj = &this->bar;
    obj->setPos(x, y);
    obj->setSize(w, h);
}

static inline void setObjAlign(RaceDisplayObjectBase *o, int ax, int ay) {
    o->alignX = ax;
    o->alignY = ay;
}

static inline void setObjSize(RaceDisplayObjectBase *o, int w, int h) {
    o->w = w;
    o->h = h;
}

static inline void setObjPos(RaceDisplayObjectBase *o, int x, int y) {
    o->x = x;
    o->y = y;
}

void RaceBattleTachometer::setAlign(int ax, int ay) {
    setObjAlign(&this->bar, ax, ay);
}

void RaceBattleTachometer::setSize(int w, int h) {
    setObjSize(&this->bar, w, h);
}

void RaceBattleTachometer::setPos(int x, int y) {
    setObjPos(&this->bar, x, y);
}

void setBattleTachometerFlag(unsigned int address, unsigned int value) {
    reinterpret_cast<RaceBattleTachometer *>(address)->flag = value;
}

void setBattleTachometerMaxValue(unsigned int address, float value) {
    reinterpret_cast<RaceBattleTachometer *>(address)->bar.maxValue = value;
}

void setBattleTachometerValue(unsigned int address, float value) {
    reinterpret_cast<RaceBattleTachometer *>(address)->bar.value = value;
}
