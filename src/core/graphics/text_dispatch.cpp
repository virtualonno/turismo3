#include "core/graphics/font_display.h"
#include "core/graphics/pgl.h"
#include "core/system/video_mode.h"

unsigned long fontGlyphBearingX(unsigned int display) {
    const FontMetrics *metrics = reinterpret_cast<const FontMetrics *>(
        reinterpret_cast<const FontDisplay *>(display)->font);
    if (metrics == 0) {
        return 0;
    }
    return metrics->width;
}

unsigned long fontGlyphBearingY(unsigned int display) {
    const FontMetrics *metrics = reinterpret_cast<const FontMetrics *>(
        reinterpret_cast<const FontDisplay *>(display)->font);
    if (metrics == 0) {
        return 0;
    }
    return metrics->height;
}

unsigned long fontGlyphAdvanceX(unsigned int display) {
    const FontMetrics *metrics = reinterpret_cast<const FontMetrics *>(
        reinterpret_cast<const FontDisplay *>(display)->font);
    if (metrics == 0) {
        return 0;
    }
    return metrics->spaceWidth;
}

unsigned long fontGlyphAdvanceY(unsigned int display) {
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
