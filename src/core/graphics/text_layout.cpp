#include "core/graphics/font_display.h"
#include "core/graphics/pgl.h"
#include "core/graphics/vram.h"

int selectDisplayFont(FontDisplay *display, const char *name);
void drawTextString(const char *);

extern "C" void beginDisplayPass(FontDisplay *display) {
    if (!display->font || display->drawing) return;
    gVramPool.uploadTexTable(display->font->textures);
    setTextFont((FontMetrics *)display->font,
                (const unsigned long *)&display->font->textures->entries[display->page]);
    setTextLayout((int)display->wideFont, (int)(display->widePalettes + display->page * 64),
                  ((VramPoolOwner *)&gVramPool)->pageBase);
    beginTextDrawing();
    display->drawing = 1;
}

void switchDisplayFont(FontDisplay *display, const char *name) {
    FontRecord *previous = display->font;
    selectDisplayFont(display, name);
    if (display->drawing) {
        if (previous == display->font) return;
        endDisplayPass(display);
    }
    beginDisplayPass(display);
}

extern "C" {

void endDisplayPass(FontDisplay *display) {
    if (display->drawing) {
        endTextDrawing();
        display->drawing = 0;
    }
}

void displayString(FontDisplay *, const char *text) {
    drawTextString(text);
}

void displayEncoded(FontDisplay *, const char *text) {
    drawTextEncoded(text);
}

void displayFormatted(FontDisplay *display, const char *format, ...) {
    va_list args;
    va_start(args, format);
    displayFormattedV(display, format, args);
    va_end(args);
}

void displayFormattedV(FontDisplay *display, const char *format, va_list args) {
    if (display->font) {
        int drawing = display->drawing;
        if (!drawing) beginDisplayPass(display);
        drawFormattedText(format, args);
        if (!drawing) endDisplayPass(display);
    }
}

}
