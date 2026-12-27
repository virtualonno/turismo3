#include <string.h>
#include "gt3/edition.h"
#include "core/graphics/pgl.h"
#include "core/graphics/surface.h"
#include "core/hud/display_options.h"
#include "core/menu/menu_color.h"
#include "core/menu/object.h"
#include "core/menu/page_resources.h"
#include "core/race/race_menu_page.h"
#include "core/system/language_info.h"
#include "core/system/pdistd_heap.h"
#include "core/system/pdistd_print_format.h"
#include "core/system/video_mode.h"
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/operator_list.h"

struct FontDisplay;
extern FontDisplay hudFontDisplay;
extern "C" void pglLoadIdentity();
extern "C" void insertMenuObjectAfter(gt2k_menu::Object *child, gt2k_menu::Object *parent);
extern "C" void attachMenuObjectByPriority(gt2k_menu::Object *child, gt2k_menu::Object *parent);
void allocShortmenuHeap(void *, int);
void freeShortmenuHeap();
gt2k_menu::Object *findNamedPageItem(void *res, const char *name, int flag);
gt2k_menu::Item *attachRaceItem(gt2k_menu::Transitive *parent, gt2k_menu::Item *item, int front);
void setScalePair(float *font, float sx, float sy);
void setOffsetPair(float *font, float x, float y);
void setRaceScissor(int left, int top, int width, int height);

enum { RaceMenuHeapSize = 128 * 1024 };
void *raceMenuHeap = 0;

// The first of the player's options selects the widescreen picture.
static inline int isWideScreen() {
    return displayOptions()->settings[0];
}

void allocateRaceMenuHeap() {
    if (!raceMenuHeap)
        raceMenuHeap = pdistd::memalign(64, RaceMenuHeapSize);
}

void releaseRaceMenuHeap() {
    if (raceMenuHeap) {
        pdistd::free(raceMenuHeap);
        raceMenuHeap = 0;
    }
}

void pushRaceMenuHeap() {
    allocShortmenuHeap(raceMenuHeap, RaceMenuHeapSize);
}

void popRaceMenuHeap() {
    freeShortmenuHeap();
}

int loadRaceMenuPmb(gt2k_menu::PageResources *res, const char *dir, const char *page) {
    char path[256];
    // JP ships a single menu language.
#if !GT3_LOCALIZED_TEXT
    strcpy(path, "menu/JP/");
#else
    pdistd::sprintf(path, "menu/%s/", languageInfo.getCode());
#endif
    strcat(path, dir);
    strcat(path, ".pmb");
    if (!res->load(path)) {
        return 0;
    }
    return res->selectPage(page, 0) != 0;
}

gt2k_menu::Object *createRaceGroup(RaceMenuPage *page, const char *name) {
    if (page->resources.findGroup(name))
        return findNamedPageItem(page, name, 1);
    return new gt2k_menu::Transitive;
}

gt2k_menu::Item *createRaceItem(RaceMenuPage *page, gt2k_menu::Transitive *parent, const char *name, int front) {
    gt2k_menu::Item *item = new gt2k_menu::Item(name, page);
    return attachRaceItem(parent, item, front);
}

gt2k_menu::Item *attachRaceItem(gt2k_menu::Transitive *parent, gt2k_menu::Item *item, int front) {
    if (front)
        attachMenuObjectByPriority(item, parent);
    else
        insertMenuObjectAfter(item, parent);
    item->m_anchor = parent;
    item->m_anchorAxes = 3;
    return item;
}

namespace gt2k_menu {

int readResourceColor(MenuColor *out, const PageResources *res, const char *name, int index) {
    ResourceChild *child = res->hiddenChild(name);
    if (!child)
        return 0;
    const unsigned char *rgba = *reinterpret_cast<const unsigned char *const *>(
        reinterpret_cast<const unsigned char *>(child) + 0x64) + index * 4;
    out->r = static_cast<float>(rgba[0]) / 255.0f * 0.5f;
    out->g = static_cast<float>(rgba[1]) / 255.0f * 0.5f;
    out->b = static_cast<float>(rgba[2]) / 255.0f * 0.5f;
    out->a = static_cast<float>(rgba[3]) / 255.0f * 0.5f;
    return 1;
}

void fillColors(const MenuColor *src, ColorTarget *dst) {
    dst->colors[0].copyFrom(src);
    dst->colors[1].copyFrom(src);
    dst->colors[2].copyFrom(src);
    dst->colors[3].copyFrom(src);
}

} // namespace gt2k_menu

void setResultColor(const float *color, gt2k_menu::Item *item) {
    gt2k_menu::MenuColor doubled(color[0], color[1], color[2], color[3]);
    doubled.r *= 2.0f;
    doubled.g *= 2.0f;
    doubled.b *= 2.0f;
    item->m_color = doubled.pack(1.0f);
}

void beginRaceMenu(Surface *surface) {
    surface->bindDraw();
    int w = surface->width;
    int h = surface->getDisplayHeight();
    pglScissor(0, 0, w, h);
    pglMatrixMode(1);
    pglLoadIdentity();
    if (isWideScreen()) {
        pglOrtho(HUD_WIDE_LEFT, HUD_WIDE_RIGHT, 448.0f, 0.0f, -1.0f, 1.0f);
        setScalePair(reinterpret_cast<float *>(&hudFontDisplay), HUD_WIDE_SCALE, 1.0f);
        setOffsetPair(reinterpret_cast<float *>(&hudFontDisplay), HUD_WIDE_OFFSET, 0.0f);
    } else {
        pglOrtho(0.0f, 640.0f, 448.0f, 0.0f, -1.0f, 1.0f);
    }
    pglMatrixMode(0);
    pglLoadIdentity();
}

void endRaceMenu() {
    setScalePair(reinterpret_cast<float *>(&hudFontDisplay), 1.0f, 1.0f);
    setOffsetPair(reinterpret_cast<float *>(&hudFontDisplay), 0.0f, 0.0f);
    pglAlphaFunc(68, 0.5f);
    pglDisable(6);
}

void clipRaceMenuCentered(float x, float y, float width, float height) {
    if (isWideScreen()) {
        x = (x - 320.0f) * HUD_WIDE_SCALE + 320.0f;
        width *= HUD_WIDE_SCALE;
    }
    setRaceScissor(int(x - width * 0.5f), int((y - height * 0.5f) * VIDEO_VERTICAL_SCALE),
                   int(width), int(height * VIDEO_VERTICAL_SCALE));
}

void clipRaceMenu(float x, float y, float width, float height) {
    clipRaceMenuCentered(x + width * 0.5f, y + height * 0.5f, width, height);
}

void resetRaceMenuClip() {
    setRaceScissor(0, 0, 640, VideoHeight);
}

RaceMenuPageWave4::RaceMenuPageWave4()
    : resources(this), loaded(0) {
}

RaceMenuPageWave4::~RaceMenuPageWave4() {
    releaseResources();
}

int RaceMenuPageWave4::loadPage(const char *path, const char *page) {
    if (!loaded) {
        if (!loadRaceMenuPmb(&resources, path, page)) {
            return 0;
        }
        loaded = 1;
    }
    return loaded;
}

void RaceMenuPageWave4::releaseResources() {
    if (loaded) {
        resources.release();
        loaded = 0;
    }
}
