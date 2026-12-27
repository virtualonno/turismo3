#ifndef CORE_HUD_RACE_DISPLAY_BASE_H
#define CORE_HUD_RACE_DISPLAY_BASE_H

#if defined(__GNUG__) && !defined(GT3_EMIT_RACE_DISPLAY_BASE_RTTI)
#pragma interface
#endif

class RaceBasic;
class Surface;

// What a race asks of its display, whether it fills the screen or is split between two players.
class RaceDisplayBase {
public:
    virtual void initialize(RaceBasic *race, int layout, int mode) = 0;
    virtual void finalize() = 0;
    virtual void advance() = 0;
    virtual void draw(Surface *surface) = 0;
    virtual void setOptionEnabled(int value) = 0;
    virtual int isOptionEnabled() = 0;
    virtual void setPrimaryIndex(int value) = 0;
    virtual void setCurrentCar(int value) = 0;
    virtual void setPreviewCar(int value) = 0;
    virtual void setVisibleMode(int enable) = 0;
    virtual void setFlag0(int enabled) = 0;
    virtual void setFlag1(int enabled) = 0;
    virtual void setFlag2(int enabled) = 0;
    virtual void setFlag3(int enabled) = 0;
    virtual void setFlag4(int enabled) = 0;
    virtual int finishMessage() = 0;
};

#endif
