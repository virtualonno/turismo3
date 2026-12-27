#ifndef CORE_GRAPHICS_FONT_DISPLAY_H
#define CORE_GRAPHICS_FONT_DISPLAY_H

#include <stdarg.h>
#include "core/graphics/font_file.h"

/* The loaded fonts by name, in 15 hash chains. */
struct FontRegistry {
    struct Node {
        Node *next;
        const char *name;
        FontRecord *font;
    };
    Node *buckets[15];
    Node *freeList;
    Node nodes[40];
    FontRegistry();
    ~FontRegistry();
};

/* The fonts in use and the layout of the text that is written with them. A text has
   three scales: the size it asks for, the scale in the name of its font, and the scale
   of the whole layout. */
struct FontDisplay {
    FontRegistry registry;
    FontGroup *groups[8];
    TextBuffer *buffer;
    FontRecord *font, *selected; /* the second one stands in when a name is not found */
    const WideFont *wideFont;
    const unsigned char *widePalettes;
    int page, drawing; /* the palette that the font's name picks */
    float fontX, fontY, scaleX, scaleY, offsetX, offsetY, sizeX, sizeY;
    FontDisplay();
    ~FontDisplay();
};

extern FontDisplay hudFontDisplay;

/* Return the slot of the file or a negative error. */
int loadDisplayFont(FontDisplay *display, const char *path);
int loadTextBuffer(FontDisplay *display, const char *path);
/* Changes the font in the middle of a pass. */
void switchDisplayFont(FontDisplay *display, const char *name);

extern "C" {
void clearFontRegistry(FontRegistry *registry);
int registerDisplayFont(FontRegistry *registry, const char *name, FontRecord *font);
int unregisterDisplayFont(FontRegistry *registry, const char *name);
FontRecord *lookupDisplayFont(FontDisplay *display, const char *name);
void releaseFontGroup(FontDisplay *display, unsigned index);
void releaseTextBuffer(FontDisplay *display, int index);
/* Copies a font's name up to its palette, scale or next number, and returns the rest. */
const char *copyFontToken(char *out, const char *name);

/* Texts between these two share one packet. A text on its own opens a pass for itself. */
void beginDisplayPass(FontDisplay *display);
void endDisplayPass(FontDisplay *display);

/* The flags are a TextAlignment. */
void displayTextFlags(FontDisplay *display, int flags);
void displayTextScale(FontDisplay *display, float x, float y);
void displayTextSpacing(FontDisplay *display, float character, float line);
float displayScaleX(FontDisplay *display);
void displayPackedColor(FontDisplay *display, unsigned color);
void displayColor(FontDisplay *display, float r, float g, float b, float a);

/* These work in the pixels of the frame. */
void displayCursor(FontDisplay *display, int x, int y);
void displayPosition(FontDisplay *display, float x, float y);
/* These work in the units of a layout, which has 448 lines in every region. */
void scaleDisplayText(FontDisplay *display, float x, float y);
void forwardTextSpacing(FontDisplay *display, float character, float line);
void placeDisplayTextInt(FontDisplay *display, int x, int y);
void placeDisplayText(FontDisplay *display, float x, float y);
/* These put the text at a point in the scene. */
void displayPointInt(FontDisplay *display, int x, int y, int z);
void displayPoint(FontDisplay *display, float x, float y, float z);
void displayPointVector(FontDisplay *display, const float *point);

void displayString(FontDisplay *display, const char *text);
void displayEncoded(FontDisplay *display, const char *text);
void displayFormatted(FontDisplay *display, const char *format, ...);
void displayFormattedV(FontDisplay *display, const char *format, va_list args);
/* The height is in layout lines. */
float displayWidth(FontDisplay *display, const char *text);
float displayHeight(FontDisplay *display, const char *text);
float measureDisplayWidth(FontDisplay *display, const char *text);
float measureDisplayHeight(FontDisplay *display, const char *text);
}

#endif
