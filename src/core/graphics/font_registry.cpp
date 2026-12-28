#include "core/graphics/font_display.h"
#include "core/graphics/pgl.h"
#include "core/graphics/rebase.h"
#include "core/graphics/vram.h"
#include "core/system/database_io.h"
#include "core/system/pdistd_heap.h"
#include "core/system/pjw_hash.h"
#include "gt3/edition.h"
#include <string.h>
#include <stdlib.h>

// Text is laid out for the 448-line NTSC frame; the PAL frame shows 512 lines.
#if GT3_PAL_VIDEO
#define TO_DISPLAY_LINES(y) ((y) * 512.0f / 448.0f)
#else
#define TO_DISPLAY_LINES(y) (y)
#endif

int setFallbackDisplayFont(FontDisplay *display, const char *name) __asm__("selectDisplayFont");

inline FontRegistry::FontRegistry() : freeList(0) { clearFontRegistry(this); }

FontDisplay::FontDisplay() {
    for (int i = 7; i >= 0; --i) groups[i] = 0;
    buffer = 0;
    font = 0;
    selected = 0;
    wideFont = 0;
    widePalettes = 0;
    page = 0;
    drawing = 0;
    fontX = 1.0f;
    fontY = 1.0f;
    scaleX = 1.0f;
    scaleY = 1.0f;
    offsetX = 0.0f;
    offsetY = 0.0f;
    sizeX = 1.0f;
    sizeY = 1.0f;
}

FontDisplay::~FontDisplay() {
    for (int i = 0; i < 8; ++i) releaseFontGroup(this, i);
    pdistd::free(buffer);
}

int loadDisplayFont(FontDisplay *display, const char *path) {
    int slot;
    for (slot = 0; slot < 8; ++slot)
        if (!display->groups[slot]) break;
    if (slot == 8) return -2;
    FontGroup *group = (FontGroup *)readDatabaseFile(path, 0, 0, 1, &databaseIoContext);
    if (!group) return -1;
    display->groups[slot] = relocateFontGroup(group);
    for (int i = 0; i < group->count; ++i) {
        FontRecord *font = group->entries[i];
        if (!font) return -1;
        if (!lookupDisplayFont(display, font->name))
            registerDisplayFont(&display->registry, font->name, font);
    }
    return slot;
}

/* A later file may have registered another font under the same name, which stays. */
extern "C" void releaseFontGroup(FontDisplay *display, unsigned index) {
    if (index >= 8) return;
    FontGroup *group = display->groups[index];
    if (group) {
        for (int i = 0; i < group->count; ++i) {
            FontRecord *font = group->entries[i];
            if (lookupDisplayFont(display, font->name) == font)
                unregisterDisplayFont(&display->registry, font->name);
        }
        pdistd::free(group);
    }
    display->groups[index] = 0;
}

int loadTextBuffer(FontDisplay *display, const char *path) {
    TextBuffer *data = (TextBuffer *)readDatabaseFile(path, 0, 0, 1, &databaseIoContext);
    if (!data) return -1;
    if (display->buffer) releaseTextBuffer(display, 0);
    display->buffer = relocateTextBuffer(data);
    display->wideFont = data->fonts[0];
    display->widePalettes = data->palettes;
    return 0;
}

/* There is one buffer, whatever the index. */
extern "C" void releaseTextBuffer(FontDisplay *display, int) {
    pdistd::free(display->buffer);
    display->buffer = 0;
    display->wideFont = 0;
    display->widePalettes = 0;
}

/* Sets the font that stands in for names that are not found. */
int setFallbackDisplayFont(FontDisplay *display, const char *name) {
    display->selected = lookupDisplayFont(display, name);
    return display->selected ? 0 : -1;
}

extern "C" const char *copyFontToken(char *out, const char *src) {
    char c;
    while ((c = *src++) && c != '#' && c != '*' && c != ',')
        *out++ = c;
    *out = 0;
    return src - 1;
}

/* A name may carry a palette and a scale in percent, as in "name#1*80" or "name*80,90". */
int selectDisplayFont(FontDisplay *display, const char *name) {
    char number[16];
    display->page = 0;
    display->fontX = 1.0f;
    display->fontY = 1.0f;
    if (!name) {
        display->font = display->selected;
        scaleDisplayText(display, display->sizeX, display->sizeY);
        return 0;
    }
    char *key = (char *)__builtin_alloca(strlen(name) + 1);
    name = copyFontToken(key, name);
    char op;
    while ((op = *name++)) {
        switch (op) {
        case '#':
            display->page = *name++ - '0';
            if (display->page < 0) display->page = 0;
            break;
        case '*':
            name = copyFontToken(number, name);
            int x = atoi(number);
            int y;
            if (*name == ',') {
                name = copyFontToken(number, name + 1);
                y = atoi(number);
            } else y = x;
            display->fontX *= x * 0.01f;
            display->fontY *= y * 0.01f;
        }
    }
    scaleDisplayText(display, display->sizeX, display->sizeY);
    FontRecord *font = lookupDisplayFont(display, key);
    if (!font) {
        display->font = display->selected;
        return -1;
    }
    display->font = font;
    return 0;
}

extern "C" {

void displayTextFlags(FontDisplay *, int flags) {
    setTextFlags(flags);
}

void displayTextScale(FontDisplay *, float x, float y) {
    setTextParameter(TEXT_SCALE_X, x);
    setTextParameter(TEXT_SCALE_Y, y);
}

void scaleDisplayText(FontDisplay *display, float x, float y) {
    display->sizeX = x;
    display->sizeY = y;
    displayTextScale(display, x * display->scaleX * display->fontX,
                     TO_DISPLAY_LINES(y * display->scaleY * display->fontY));
}

void displayTextSpacing(FontDisplay *, float character, float line) {
    setTextParameter(TEXT_CHARACTER_SPACING, character);
    setTextParameter(TEXT_LINE_SPACING, line);
}

void forwardTextSpacing(FontDisplay *display, float character, float line) {
    // Layouts assume 448 lines; Europe displays 512.
#if GT3_PAL_VIDEO
    line = line * 512.0f / 448.0f;
#endif
    displayTextSpacing(display, character, line);
}

float displayScaleX(FontDisplay *) {
    return getTextParameter(TEXT_SCALE_X);
}

}

void queryDefaultTextParameter(void) {
    getTextParameter(0x1101);
}

extern "C" {

void displayCursor(FontDisplay *, int x, int y) {
    moveTextCursor(x, y);
}

void displayPosition(FontDisplay *, float x, float y) {
    positionText(x, y);
}

void placeDisplayTextInt(FontDisplay *display, int x, int y) {
    displayPosition(display, (x + display->offsetX) * display->scaleX,
                    TO_DISPLAY_LINES((y + display->offsetY) * display->scaleY));
}

void placeDisplayText(FontDisplay *display, float x, float y) {
    displayPosition(display, (x + display->offsetX) * display->scaleX,
                    TO_DISPLAY_LINES((y + display->offsetY) * display->scaleY));
}

void displayPointInt(FontDisplay *, int x, int y, int z) {
    float point[3] = { x, y, z };
    projectTextPosition(point);
}

void displayPoint(FontDisplay *, float x, float y, float z) {
    float point[3] = { x, y, z };
    projectTextPosition(point);
}

void displayPointVector(FontDisplay *, const float *point) {
    projectTextPosition(point);
}

void displayPackedColor(FontDisplay *, unsigned color) {
    pglColor(color);
}

void displayColor(FontDisplay *, float r, float g, float b, float a) {
    pglColor4f(r, g, b, a);
}

}

void setUniformScale(float *display, float scale) {
    FontDisplay *state = reinterpret_cast<FontDisplay *>(display);
    state->scaleX = scale;
    state->scaleY = scale;
}

void setScalePair(float *display, float x, float y) {
    FontDisplay *state = reinterpret_cast<FontDisplay *>(display);
    state->scaleX = x;
    state->scaleY = y;
}

void setOffsetPair(float *display, float x, float y) {
    FontDisplay *state = reinterpret_cast<FontDisplay *>(display);
    state->offsetX = x;
    state->offsetY = y;
}

float textLayoutHorizontalScale(unsigned int display) {
    return reinterpret_cast<const FontDisplay *>(display)->scaleX;
}

float textLayoutLineHeight(unsigned int display) {
    return reinterpret_cast<const FontDisplay *>(display)->scaleY;
}

float textLayoutScaleX(unsigned int display) {
    return reinterpret_cast<const FontDisplay *>(display)->sizeX;
}

float textLayoutScaleY(unsigned int display) {
    return reinterpret_cast<const FontDisplay *>(display)->sizeY;
}

extern "C" void clearFontRegistry(FontRegistry *registry) {
    memset(registry->buckets, 0, sizeof(registry->buckets));
    FontRegistry::Node *prev = registry->nodes;
    memset(prev, 0, sizeof(registry->nodes));
    FontRegistry::Node *p = prev + 1;
    do {
        p->next = prev++;
    } while (++p < registry->nodes + 40);
    registry->freeList = registry->nodes + 39;
}

FontRegistry::~FontRegistry() {}

extern "C" {

FontRecord *lookupDisplayFont(FontDisplay *display, const char *name) {
    unsigned bucket = pjwHashString((const unsigned char *)name) % 15;
    for (FontRegistry::Node *p = display->registry.buckets[bucket]; p; p = p->next)
        if (!strcmp(p->name, name)) return p->font;
    return 0;
}

int registerDisplayFont(FontRegistry *registry, const char *name, FontRecord *font) {
    unsigned index = pjwHashString((const unsigned char *)name) % 15;
    FontRegistry::Node *prev = 0;
    for (FontRegistry::Node *p = registry->buckets[index]; p; p = p->next) {
        if (!strcmp(p->name, name)) {
            p->font = font;
            return 0;
        }
        prev = p;
    }
    FontRegistry::Node *node = registry->freeList;
    registry->freeList = node->next;
    node->name = name;
    node->font = font;
    node->next = 0;
    if (!prev) registry->buckets[index] = node;
    else prev->next = node;
    return 1;
}

int unregisterDisplayFont(FontRegistry *registry, const char *name) {
    unsigned index = pjwHashString((const unsigned char *)name) % 15;
    FontRegistry::Node *prev = 0;
    for (FontRegistry::Node *p = registry->buckets[index]; p; p = p->next) {
        if (!strcmp(p->name, name)) {
            if (!prev) registry->buckets[index] = p->next;
            else prev->next = p->next;
            p->next = registry->freeList;
            registry->freeList = p;
            p->font = 0;
            p->name = 0;
            return 1;
        }
        prev = p;
    }
    return 0;
}

}

FontDisplay hudFontDisplay;
