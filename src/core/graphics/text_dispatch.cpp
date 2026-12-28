#include "gt3/compiler.h"
#include "core/graphics/font_display.h"
#include "core/graphics/pgl.h"
#include "core/system/video_mode.h"

ee_u64 fontGlyphBearingX(unsigned int display) {
    const FontMetrics *metrics = reinterpret_cast<const FontMetrics *>(
        reinterpret_cast<const FontDisplay *>(display)->font);
    if (metrics == 0) {
        return 0;
    }
    return metrics->width;
}

ee_u64 fontGlyphBearingY(unsigned int display) {
    const FontMetrics *metrics = reinterpret_cast<const FontMetrics *>(
        reinterpret_cast<const FontDisplay *>(display)->font);
    if (metrics == 0) {
        return 0;
    }
    return metrics->height;
}

ee_u64 fontGlyphAdvanceX(unsigned int display) {
    const FontMetrics *metrics = reinterpret_cast<const FontMetrics *>(
        reinterpret_cast<const FontDisplay *>(display)->font);
    if (metrics == 0) {
        return 0;
    }
    return metrics->spaceWidth;
}

ee_u64 fontGlyphAdvanceY(unsigned int display) {
    const FontMetrics *metrics = reinterpret_cast<const FontMetrics *>(
        reinterpret_cast<const FontDisplay *>(display)->font);
    if (metrics == 0) {
        return 0;
    }
    return metrics->wideHeight;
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
