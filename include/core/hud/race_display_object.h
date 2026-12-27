#ifndef CORE_HUD_RACE_DISPLAY_OBJECT_H
#define CORE_HUD_RACE_DISPLAY_OBJECT_H

#ifdef __GNUG__
#pragma interface
#endif

#include "gt3/compiler.h"

class RaceDisplay;

class RaceDisplayObjectBase {
public:
    int textureSet;
    RaceDisplay *display;
    short x;
    short y;
    short w;
    short h;
    unsigned char alignX;
    unsigned char alignY;
    unsigned int visible : 8;

    RaceDisplayObjectBase();
    virtual ~RaceDisplayObjectBase();
#ifdef RACE_DISPLAY_OBJECT_BASE_OWNER
    void bindTextures(int set);
    void place(int left, int top);
    void resetPlacement();
#else
    void bindTextures(int set) { textureSet = set; }
    void place(int left, int top) {
        x = left;
        y = top;
    }
    void resetPlacement() {
        setPos(0, 0);
        setSize(0, 0);
    }
#endif
    void setTexture(const char *name) __asm__("selectHudTexture__FP14HudTextureSlotPCc");
    virtual ee_u64 v02();
    virtual void v03();
    virtual void advance() __asm__("v04__21RaceDisplayObjectBase");
    virtual void v05();
    virtual void draw(void *ctx, int carIndex);
    virtual void setPos(int x, int y)
        __asm__("race_display_object_base_set_pos__FPvii");
    virtual void setSize(int w, int h)
        __asm__("race_display_object_base_set_size__FPvii");
    virtual void setAlign(int ax, int ay)
        __asm__("race_display_object_base_set_align__FPvii");
    virtual void setRect(int x, int y, int w, int h)
        __asm__("race_display_object_base_set_rect__FPviiii");
};

#endif
