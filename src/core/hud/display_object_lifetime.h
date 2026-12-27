#ifndef GT3_DISPLAY_OBJECT_LIFETIME_H
#define GT3_DISPLAY_OBJECT_LIFETIME_H

struct HudTexEnv;

// The fields of RaceDisplayObjectBase, for units that set a display's table by hand.
struct DisplayObjectHeader {
    int textureSet;
    HudTexEnv *texture;
    short x, y, width, height;
    unsigned char alignX, alignY, visible, padding;
    const void *dispatch;
};

extern void *race_display_object_base_ctor(void *object) __asm__("__21RaceDisplayObjectBase");
extern void race_display_object_base_dtor(void *object, int flags) __asm__("_$_21RaceDisplayObjectBase");

// A throwing derived initializer unwinds the base without deleting storage.
struct DisplayObjectLifetime : DisplayObjectHeader {
    DisplayObjectLifetime() { race_display_object_base_ctor(this); }
    ~DisplayObjectLifetime() { race_display_object_base_dtor(this, 0); }
};

#endif
