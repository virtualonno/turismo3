#ifndef CORE_HUD_RACE_TACHOMETER_H
#define CORE_HUD_RACE_TACHOMETER_H

#if defined(__GNUG__) && defined(RACE_TACHOMETER_OWNER)
#pragma interface
#endif

#include "core/hud/race_meter.h"
struct HudTexEnv;

#ifdef RACE_TACHOMETER_OWNER
static inline void setTachoObjAlign(RaceDisplayObjectBase *o, int ax, int ay) {
    o->alignX = ax;
    o->alignY = ay;
}

static inline void setTachoObjSize(RaceDisplayObjectBase *o, int w, int h) {
    o->w = w;
    o->h = h;
}

static inline void setTachoObjPos(RaceDisplayObjectBase *o, int x, int y) {
    o->x = x;
    o->y = y;
}
#endif

class RaceRoundTachometerBase : public RaceMeterBase {
public:
    RaceRoundMeter meter;
    char prefix[32];
    unsigned int flag : 8;
    signed char offX;
    signed char offY;

    RaceRoundTachometerBase();
    virtual ~RaceRoundTachometerBase() {}

    virtual void draw(void *ctx, int carIndex);
#ifdef RACE_TACHOMETER_OWNER
    virtual void setPos(int x, int y);
    virtual void setSize(int w, int h);
    virtual void setAlign(int ax, int ay);
    virtual void setRect(int x, int y, int w, int h);

    virtual void drawMeter();
    virtual void setValue(float v);
    virtual void setMaxValue(float v);

#if GT3_LARGE_DIAL_BUFFERS
    static void setRedlineHelper(unsigned int address, float value)
        __asm__("setRoundTachometerRedline__FUif");
    static void setFlagHelper(unsigned int address, unsigned int value)
        __asm__("setRoundTachometerFlag__FUiUi");
#else
    static void setRedlineHelperJp(unsigned int address, float value)
        __asm__("setRoundTachometerRedlineJp__FUif");
    static void setFlagHelperJp(unsigned int address, unsigned int value)
        __asm__("setRoundTachometerFlagJp__FUiUi");
#endif

    void initDial();
    void setMeterF0(int v);
    void setMeterDisplay(RaceDisplay *disp);
    void setTexture(const char *name);
    void setPrefix(const char *prefix);
#else
    virtual void setPos(int x, int y);
    virtual void setSize(int w, int h);
    virtual void setAlign(int ax, int ay);
    virtual void setRect(int x, int y, int w, int h);

    virtual void drawMeter();
    virtual void setValue(float v);
    virtual void setMaxValue(float v);

    void setTexture(const char *name);
    void setPrefix(const char *prefix);
    void setMeterF0(int v);
    void setMeterDisplay(RaceDisplay *disp);
    void initDial();
#endif
};

#ifdef RACE_TACHOMETER_OWNER
inline void RaceRoundTachometerBase::drawMeter() {
    if (this->visible != 0) {
        this->meter.drawMeter();
    }
}
inline void RaceRoundTachometerBase::setValue(float v) {
    this->meter.value = v;
}
#if GT3_LARGE_DIAL_BUFFERS
inline void RaceRoundTachometerBase::setRedlineHelper(unsigned int address, float value) {
    reinterpret_cast<RaceRoundTachometerBase *>(address)->meter.redline = value;
}
inline void RaceRoundTachometerBase::setFlagHelper(unsigned int address, unsigned int value) {
    reinterpret_cast<RaceRoundTachometerBase *>(address)->flag = value;
}
#else
inline void RaceRoundTachometerBase::setRedlineHelperJp(unsigned int address, float value) {
    reinterpret_cast<RaceRoundTachometerBase *>(address)->meter.redline = value;
}
inline void RaceRoundTachometerBase::setFlagHelperJp(unsigned int address, unsigned int value) {
    reinterpret_cast<RaceRoundTachometerBase *>(address)->flag = value;
}
#endif
inline void RaceRoundTachometerBase::setPos(int x, int y) {
    setTachoObjPos(&this->meter, x, y);
}
inline void RaceRoundTachometerBase::setSize(int w, int h) {
    setTachoObjSize(&this->meter, w, h);
}
inline void RaceRoundTachometerBase::setAlign(int ax, int ay) {
    setTachoObjAlign(&this->meter, ax, ay);
}
inline void RaceRoundTachometerBase::setRect(int x, int y, int w, int h) {
    RaceDisplayObjectBase *obj = &this->meter;
    obj->setPos(x, y);
    obj->setSize(w, h);
}
inline void RaceRoundTachometerBase::initDial() {
    this->meter.initDial();
}
inline void RaceRoundTachometerBase::setMeterF0(int v) {
    this->meter.textureSet = v;
}
inline void RaceRoundTachometerBase::setMeterDisplay(RaceDisplay *disp) {
    this->meter.display = disp;
}
inline void RaceRoundTachometerBase::setTexture(const char *name) {
    this->meter.setTexture(name);
}
#endif

class RaceOnboardTachometer : public RaceRoundTachometerBase {
public:
    RaceOnboardTachometer();
    virtual ~RaceOnboardTachometer() {}
};

class RaceRemoteTachometer : public RaceRoundTachometerBase {
public:
    RaceRemoteTachometer();
    virtual ~RaceRemoteTachometer() {}
};

class RaceBattleTachometer : public RaceMeterBase {
public:
    RaceBarMeter bar;
    unsigned int flag : 8;

    RaceBattleTachometer();
    virtual ~RaceBattleTachometer() {}

    virtual void draw(void *ctx, int carIndex);
    virtual void setPos(int x, int y);
    virtual void setSize(int w, int h);
    virtual void setAlign(int ax, int ay);
    virtual void setRect(int x, int y, int w, int h);

    virtual void setValue(float v) __asm__("setBattleTachometerValue__FUif");
    virtual void setMaxValue(float v);

    void setTexture(const char *name);
    void bindTexEnv(HudTexEnv *texEnv) __asm__("bindTexEnv__20RaceBattleTachometerPv");
    void setBarF0(int v);
};

#endif
