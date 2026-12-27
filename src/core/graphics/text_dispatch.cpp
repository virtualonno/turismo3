#include "gt3/compiler.h"
#include "core/graphics/font_display.h"
#include "core/graphics/pgl.h"
#include "core/system/video_mode.h"

struct FontGlyphMetrics {
    unsigned char reservedA[12];
    unsigned char bearingX;
    unsigned char bearingY;
    unsigned char reservedB[2];
    unsigned char advanceX;
    unsigned char advanceY;
};

ee_u64 fontGlyphBearingX(unsigned int param_0) {
    struct FontGlyphMetrics *val_1;

    val_1 = (struct FontGlyphMetrics *)*(unsigned char * *)(unsigned char *)(param_0 + 580);
    if (val_1 == 0) {
        return 0;
    }
    return val_1->bearingX;
}

ee_u64 fontGlyphBearingY(unsigned int param_0) {
    struct FontGlyphMetrics *val_1;

    val_1 = (struct FontGlyphMetrics *)*(unsigned char * *)(unsigned char *)(param_0 + 580);
    if (val_1 == 0) {
        return 0;
    }
    return val_1->bearingY;
}

ee_u64 fontGlyphAdvanceX(unsigned int param_0) {
    struct FontGlyphMetrics *val_1;

    val_1 = (struct FontGlyphMetrics *)*(unsigned char * *)(unsigned char *)(param_0 + 580);
    if (val_1 == 0) {
        return 0;
    }
    return val_1->advanceX;
}

ee_u64 fontGlyphAdvanceY(unsigned int param_0) {
    struct FontGlyphMetrics *val_1;

    val_1 = (struct FontGlyphMetrics *)*(unsigned char * *)(unsigned char *)(param_0 + 580);
    if (val_1 == 0) {
        return 0;
    }
    return val_1->advanceY;
}

extern "C" {

float displayWidth(FontDisplay *display, const char *text) {
    return measureDisplayWidth(display, text);
}

float displayHeight(FontDisplay *display, const char *text) {
    float height = measureDisplayHeight(display, text);
    height *= 448.0f / VideoHeight;
    return height;
}

float measureDisplayWidth(FontDisplay *display, const char *text) {
    if (!display->font)
        return 0.0f;
    setTextFont((FontMetrics *)display->font, 0);
    return textWidth(text);
}

float measureDisplayHeight(FontDisplay *display, const char *text) {
    if (!display->font)
        return 0.0f;
    setTextFont((FontMetrics *)display->font, 0);
    return textHeight(text);
}

}
