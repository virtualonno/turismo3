#include "core/graphics/surface.h"
#include "gt3/edition.h"
#include "core/menu/page_manager.h"
#include "core/system/video_mode.h"
#include <stdarg.h>

extern void setRaceScissor(int x, int y, int width, int height);
extern "C" void translateModel(float x, float y, float z);
extern "C" void scaleModel(float sx, float sy, float sz);
extern "C" void pglClearColor(int color);
extern "C" void setHudDrawMode(int mask);

struct FontDisplay;
extern FontDisplay hudFontDisplay;
extern void setUniformScale(float *p, float scale);
extern void setOffsetPair(float *p, float x, float y);
extern "C" int selectDisplayFont__FP11FontDisplayPCc(FontDisplay *font, const char *name);
extern "C" void placeDisplayTextInt(FontDisplay *display, int x, int y);
extern "C" void displayPackedColor(FontDisplay *font, unsigned int color);
extern "C" void displayTextFlags(FontDisplay *, int flags);
extern "C" void displayFormatted(FontDisplay *font, const char *text);

namespace pdistd {
int vsprintf(char *buf, const char *fmt, va_list ap);
}

namespace gt2k_menu {

const char *g_debugText;
float g_textY;
float g_textX;
float g_clipScale;
float g_clipH;
float g_clipW;
float g_clipY;
float g_clipX;
int g_menuRenderBlocked;
int g_loggerRenderFlagB;
int g_loggerRenderFlagA;
int g_loggerParam;
Surface *g_loggerSurface;
Surface g_loggerOffscreenA;
Surface g_loggerOffscreenB;

void initLoggerRender() {
    g_loggerRenderFlagA = 1;
    g_clipX = 320.0f;
    g_clipY = 224.0f;
    g_clipW = 640.0f;
    g_clipH = 448.0f;
    g_clipScale = 1.0f;
    g_loggerSurface = 0;
    g_loggerParam = 0;
    g_loggerRenderFlagB = 0;
    g_textX = 0.0f;
    g_textY = 0.0f;
    g_debugText = 0;
}

void allocLoggerSurfaces() {
    const int fieldHeight = VideoHeight / 2;
    g_loggerOffscreenA.width = 640;
    g_loggerOffscreenA.height = fieldHeight;
    g_loggerOffscreenA.format = 0;
    g_loggerOffscreenA.allocate();
    g_loggerOffscreenB.width = 640;
    g_loggerOffscreenB.height = fieldHeight;
    g_loggerOffscreenB.format = 0;
    g_loggerOffscreenB.allocate();
}

void releaseLoggerSurfaces() {
    g_loggerOffscreenB.release();
    g_loggerOffscreenA.release();
}

} // namespace gt2k_menu

void setLoggerRenderSurface(unsigned int surface, unsigned int param) {
    gt2k_menu::g_loggerSurface = reinterpret_cast<Surface *>(surface);
    gt2k_menu::g_loggerParam = param;
}

namespace gt2k_menu {

static inline float scaleX(float x) {
    return static_cast<float>(g_loggerSurface->width) / 640.0f * x;
}

static inline float scaleY(float y) {
    return static_cast<float>(g_loggerSurface->getDisplayHeight()) / 448.0f * y;
}

void resetClipRect() {
    g_clipX = 320.0f;
    g_clipY = 224.0f;
    g_clipW = 640.0f;
    g_clipH = 448.0f;
}

void applyScissor(int x, int y, int w, int h) {
    int x0 = x;
    int y0 = y;
    int x1 = x + w;
    int y1 = y + h;
    // JP clamps to a fixed 640x448 screen; later releases follow the surface size.
#if !GT3_DISPLAY_FIELD_HEIGHT_OFFSET
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 < 0) x1 = 0;
    if (y1 < 0) y1 = 0;
    if (x0 > 640) x0 = 640;
    if (y0 > 448) y0 = 448;
    if (x1 > 640) x1 = 640;
    if (y1 > 448) y1 = 448;
#else
    float sx = static_cast<float>(g_loggerSurface->width) / 640.0f;
    int maxX = static_cast<int>(sx * 640.0f);
    int minX = static_cast<int>(sx * 0.0f);
    int minY = static_cast<int>(static_cast<float>(g_loggerSurface->getDisplayHeight()) / 448.0f * 0.0f);
    int maxY = static_cast<int>(static_cast<float>(g_loggerSurface->getDisplayHeight()) / 448.0f * 448.0f);
    if (x0 < minX) x0 = minX;
    if (y0 < minY) y0 = minY;
    if (x1 < minX) x1 = minX;
    if (y1 < minY) y1 = minY;
    if (x1 > maxX) x1 = maxX;
    if (x0 > maxX) x0 = maxX;
    if (y1 > maxY) y1 = maxY;
    if (y0 > maxY) y0 = maxY;
#endif
    setRaceScissor(x0, y0, x1 - x0, y1 - y0);
}

static inline void applyClipRect() {
    float x = g_clipX;
    float y = g_clipY;
    int cx = static_cast<int>((x - 0.0f) * (static_cast<float>(g_loggerSurface->width) / 640.0f));
    int cy = static_cast<int>((y - 0.0f) * (static_cast<float>(g_loggerSurface->getDisplayHeight()) / 448.0f));
    int cw = static_cast<int>(g_clipW * (static_cast<float>(g_loggerSurface->width) / 640.0f));
    float h = g_clipH;
    int ch = static_cast<int>(h * (static_cast<float>(g_loggerSurface->getDisplayHeight()) / 448.0f));
    applyScissor(cx - cw / 2, cy - ch / 2, cw, ch);
}

void clipHorizontal(float x, float w) {
    g_clipX = x;
    g_clipW = w;
    applyClipRect();
}

void clipVertical(float y, float h) {
    g_clipY = y;
    g_clipH = h;
    applyClipRect();
}

void clipBoxCentered(float x, float y, float w, float h) {
    int cx = static_cast<int>((x - 0.0f) * (static_cast<float>(g_loggerSurface->width) / 640.0f));
    int cy = static_cast<int>((y - 0.0f) * (static_cast<float>(g_loggerSurface->getDisplayHeight()) / 448.0f));
    int cw = static_cast<int>(w * (static_cast<float>(g_loggerSurface->width) / 640.0f));
    int ch = static_cast<int>(h * (static_cast<float>(g_loggerSurface->getDisplayHeight()) / 448.0f));
    applyScissor(cx - cw / 2, cy - ch / 2, cw, ch);
}

void clipBoxTop(float x, float w) {
    int cx = static_cast<int>((x - 0.0f) * (static_cast<float>(g_loggerSurface->width) / 640.0f));
    int cy = static_cast<int>((static_cast<float>(g_loggerSurface->getDisplayHeight()) / 448.0f) * 224.0f);
    int cw = static_cast<int>(w * (static_cast<float>(g_loggerSurface->width) / 640.0f));
    int ch = static_cast<int>((static_cast<float>(g_loggerSurface->getDisplayHeight()) / 448.0f) * 448.0f);
    applyScissor(cx - cw / 2, cy - ch / 2, cw, ch);
}

void clipBoxLeft(float y, float h) {
    int cx = static_cast<int>((static_cast<float>(g_loggerSurface->width) / 640.0f) * 320.0f);
    int cy = static_cast<int>((y - 0.0f) * (static_cast<float>(g_loggerSurface->getDisplayHeight()) / 448.0f));
    int cw = static_cast<int>((static_cast<float>(g_loggerSurface->width) / 640.0f) * 640.0f);
    int ch = static_cast<int>(h * (static_cast<float>(g_loggerSurface->getDisplayHeight()) / 448.0f));
    applyScissor(cx - cw / 2, cy - ch / 2, cw, ch);
}

void restoreClip() {
    int x0 = static_cast<int>((static_cast<float>(g_loggerSurface->width) / 640.0f) * 0.0f);
    int y0 = static_cast<int>((static_cast<float>(g_loggerSurface->getDisplayHeight()) / 448.0f) * 0.0f);
    int w = static_cast<int>((static_cast<float>(g_loggerSurface->width) / 640.0f) * 640.0f);
    int h = static_cast<int>((static_cast<float>(g_loggerSurface->getDisplayHeight()) / 448.0f) * 448.0f);
    applyScissor(x0, y0, w, h);
}

void clipRect(float x, float y, float w, float h) {
    float x0 = (x - 0.0f) * (static_cast<float>(g_loggerSurface->width) / 640.0f);
    float y0 = (y - 0.0f) * (static_cast<float>(g_loggerSurface->getDisplayHeight()) / 448.0f);
    float x1 = x0 + w * (static_cast<float>(g_loggerSurface->width) / 640.0f);
    float y1 = y0 + h * (static_cast<float>(g_loggerSurface->getDisplayHeight()) / 448.0f);
    applyScissor(static_cast<int>(x0), static_cast<int>(y0),
                 static_cast<int>(x1) - static_cast<int>(x0),
                 static_cast<int>(y1) - static_cast<int>(y0));
}

int outsideClip(float x, float y, float w, float h) {
    float hw = w * 0.5f;
    float cxw = g_clipW * 0.5f;
    if (x + hw < g_clipX - cxw) {
        return 1;
    }
    if (x - hw > g_clipX + cxw) {
        return 1;
    }
    float hh = h * 0.5f;
    float cyh = g_clipH * 0.5f;
    if (y + hh < g_clipY - cyh) {
        return 1;
    }
    if (y - hh > g_clipY + cyh) {
        return 1;
    }
    return 0;
}

void syncMenuFrame() {
    scaleModel(g_clipScale, g_clipScale, 1.0f);
    translateModel(g_textX, g_textY, 0.0f);
    setOffsetPair(reinterpret_cast<float *>(&hudFontDisplay), g_textX, g_textY);
    setUniformScale(reinterpret_cast<float *>(&hudFontDisplay), g_clipScale);
}

void setDebugText(const char *fmt, ...) {
    char buf[1040];
    va_list ap;
    va_start(ap, fmt);
    pdistd::vsprintf(buf, fmt, ap);
    va_end(ap);
    g_debugText = buf;
    setPageMode(10);
}

void endMenuOrthoSetup() {
    if (g_debugText) {
        pglClearColor(0);
        setHudDrawMode(1);
        placeDisplayTextInt(&hudFontDisplay, 32, 96);
        selectDisplayFont__FP11FontDisplayPCc(&hudFontDisplay, "sq_9#1");
        displayPackedColor(&hudFontDisplay, 0x80808080);
        displayTextFlags(&hudFontDisplay, 0);
        displayFormatted(&hudFontDisplay, g_debugText);
    }
}

} // namespace gt2k_menu
