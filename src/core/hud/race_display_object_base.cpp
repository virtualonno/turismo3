#pragma implementation "race_display_object.h"
#define RACE_DISPLAY_OBJECT_BASE_OWNER
#include "core/graphics/pgl.h"
#include "core/graphics/font_display.h"
#include "core/graphics/texture_directory.h"
#include "core/hud/back_panel.h"
#include "core/hud/race_display_object.h"
#include "gt3/compiler.h"
#include "core/system/rtti_runtime.h"

extern "C" {
void pglColor(unsigned int color);
void pglEnable(int mode);
void pglDisable(int mode);
void pglAlphaFunc(int func, float ref);
void pglTexParameter(int parameter, int value);
}

extern int raceStartupFlags[];
HudTexEnv *lookupHudTexture(void *table, const char *name);
extern float alignedDisplayPosition(float pos, float size, int alignment);
extern int alignedDisplayPosition(int pos, int size, int alignment);

// A display drawn for no particular car: it is given the target alone.
struct UnattachedDisplay {
    unsigned char state[20];
    virtual ~UnattachedDisplay();
    virtual void v02();
    virtual void v03();
    virtual void v04();
    virtual void v05();
    virtual void draw(int target);
};

static inline void resetDisplayPlacement(RaceDisplayObjectBase *display) {
    display->setPos(0, 0);
    display->setSize(0, 0);
}

RaceDisplayObjectBase::RaceDisplayObjectBase() {
    textureSet = 0;
    display = 0;
    resetDisplayPlacement(this);
    alignX = 2;
    alignY = 2;
    visible = 0;
}

RaceDisplayObjectBase::~RaceDisplayObjectBase() {
    RaceDisplayObjectBase::v03();
}

ee_u64 RaceDisplayObjectBase::v02() {
    return 0;
}

void RaceDisplayObjectBase::v03() {
}

void RaceDisplayObjectBase::advance() {
}

void RaceDisplayObjectBase::v05() {
}

void RaceDisplayObjectBase::draw(void *ctx, int carIndex) {
    v05();
}

void selectHudTexture(HudTextureSlot *slot, const char *name) {
    if (slot->table)
        slot->texture = lookupHudTexture(slot->table, name);
}

void setHudOrtho(int left, int top, int right, int bottom) {
    pglOrtho(left, right, bottom, top, -1.0f, 1.0f);
}

void race_display_object_base_setup_gs(void) {
    pglColor(0x80ffffff);
    pglEnable(6);
    pglDisable(8);
    pglDisable(5);
    pglDisable(4);
    pglDisable(3);
    pglAlphaFunc(68, 0.0f);
    pglTexParameter(2, 1);
    pglTexParameter(3, 1);
    displayTextFlags(&hudFontDisplay, 0);
    scaleDisplayText(&hudFontDisplay, 1.0f, 1.0f);
}

float displayEdgeOffset(int alignment) {
    float offset = raceStartupFlags[0] ? 106.66667f : 0.0f;
    if (alignment == 4) return -offset;
    if (alignment == 5) return offset;
    return 0.0f;
}

int alignDisplayPixel(int pos, int size, int alignment) {
    return alignedDisplayPosition(pos, size, alignment);
}

float alignDisplayCoordinate(float pos, float size, int alignment) {
    return alignedDisplayPosition(pos, size, alignment);
}

void raceDisplayObjectSetDisplay(unsigned int object, unsigned int display) {
    reinterpret_cast<RaceDisplayObjectBase *>(object)->display = reinterpret_cast<RaceDisplay *>(display);
}

int readDisplayObjectWord(const int *w) {
    return *w;
}

void raceDisplayObjectSetTextureSet(unsigned int object, unsigned int textureSet) {
    reinterpret_cast<RaceDisplayObjectBase *>(object)->textureSet = static_cast<int>(textureSet);
}

ee_u64 raceDisplayObjectAlignY(unsigned int object) {
    return reinterpret_cast<RaceDisplayObjectBase *>(object)->alignY;
}

ee_u64 raceDisplayObjectAlignX(unsigned int object) {
    return reinterpret_cast<RaceDisplayObjectBase *>(object)->alignX;
}

ee_u64 raceDisplayObjectHeight(unsigned int object) {
    return reinterpret_cast<RaceDisplayObjectBase *>(object)->h;
}

ee_u64 raceDisplayObjectWidth(unsigned int object) {
    return reinterpret_cast<RaceDisplayObjectBase *>(object)->w;
}

ee_u64 raceDisplayObjectY(unsigned int object) {
    return reinterpret_cast<RaceDisplayObjectBase *>(object)->y;
}

ee_u64 raceDisplayObjectX(unsigned int object) {
    return reinterpret_cast<RaceDisplayObjectBase *>(object)->x;
}

ee_u64 raceDisplayObjectVisible(unsigned int object) {
    return reinterpret_cast<RaceDisplayObjectBase *>(object)->visible;
}

void raceDisplayObjectSetVisible(unsigned int object, unsigned int visible) {
    reinterpret_cast<RaceDisplayObjectBase *>(object)->visible = visible;
}

void race_display_object_base_set_rect(void *object, int x, int y, int width, int height) {
    RaceDisplayObjectBase *display = static_cast<RaceDisplayObjectBase *>(object);
    display->setPos(x, y);
    display->setSize(width, height);
}

void race_display_object_base_set_align(void *object, int horizontal, int vertical) {
    RaceDisplayObjectBase *display = static_cast<RaceDisplayObjectBase *>(object);
    display->alignX = horizontal;
    display->alignY = vertical;
}

void race_display_object_base_set_size(void *object, int width, int height) {
    RaceDisplayObjectBase *display = static_cast<RaceDisplayObjectBase *>(object);
    display->w = width;
    display->h = height;
}

void race_display_object_base_set_pos(void *object, int x, int y) {
    RaceDisplayObjectBase *display = static_cast<RaceDisplayObjectBase *>(object);
    display->x = x;
    display->y = y;
}

void race_display_object_base_update_if_visible(void *object, int target) {
    UnattachedDisplay *display = static_cast<UnattachedDisplay *>(object);
    if (raceDisplayObjectVisible(reinterpret_cast<unsigned int>(display)))
        display->draw(target);
}

void race_display_object_base_draw_if_visible(void *object) {
    RaceDisplayObjectBase *display = static_cast<RaceDisplayObjectBase *>(object);
    if (raceDisplayObjectVisible(reinterpret_cast<unsigned int>(display)))
        display->v05();
}

