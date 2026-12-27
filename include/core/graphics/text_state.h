#ifndef CORE_GRAPHICS_TEXT_STATE_H
#define CORE_GRAPHICS_TEXT_STATE_H

#include <stdarg.h>

/* One character of a font, in pixels of its texture. The profiles hold the
   blank space at each end of every row, for kerning. */
struct FontGlyph {
    signed char left, top;
    unsigned char width, height, advance, u;
    unsigned short v;
    const unsigned char *leftProfile, *rightProfile;
};

struct FontMetrics {
    int pad00;
    const FontGlyph *glyphs;
    unsigned short first, last;
    unsigned char width, height;
    signed char baseline;
    unsigned char profileRows;
    /* The cell that a two-byte character fills. */
    unsigned char spaceWidth, wideHeight;
    signed char spaceBearing, wideTop;
};

/* The images of the two-byte characters. They are not kept in video memory:
   each one is uploaded to the same place just before it is drawn. */
struct WideFont {
    unsigned short first, last;
    unsigned int images;
    int imageSize;
    unsigned short width, height;
    const unsigned short *imageIndex;
    char *secondaryTable; /* a second table, which the writer does not read */
};

/* The masks select the GS register fields that display lists inherit from the
   current PGL texture state. The text writer keeps its cursor after them. */
struct TextState {
    unsigned long tex0Mask, tex1Mask, clampMask;
    unsigned short primMask, primEnable;
    unsigned char callbackEnabled;
    float factors[16]; /* four colors that scale those of a strip's material */
    unsigned char stripEnabled;
    unsigned long fontSettings[2];
    FontMetrics *font;
    int textFlags;
    int mode;
    /* The primitive and color that the packet last selected. */
    unsigned int primitive;
    unsigned int color;
    /* The packet under construction: its first tag, the tag of the open run
       of glyphs, and the write cursor. */
    unsigned long *packetStart, *glyphTag, *packetCursor;
    float advance;
    float characterSpacing;
    float lineSpacing;
    float scaleX, scaleY;
    float x, y;
    float reservedB4[2];
    float right, bottom;
    int reservedC4[2];
    unsigned char drawing;
    /* Two-byte characters: their font, palette and place in video memory, and
       whether this packet has set up their texture. */
    const WideFont *wideFont;
    const void *widePalette;
    int wideBase;
    unsigned char wideReady;
    char *writePtr;
};

extern TextState textState;

struct GlyphPage {
    unsigned char first, last;
    const unsigned short *codes;
};

extern GlyphPage glyphPages[16];

/* What pgluEnable lets a display list take from the current state instead of its own
   registers. The first two let its blocks call the block callback and its materials
   be scaled by the strip factors. */
enum PgluInheritance {
    PGLU_BLOCK_CALLBACK = 0x1000, PGLU_STRIP_FACTORS = 0x1001,
    PGLU_SHADING = 0x1100, PGLU_TEXTURING, PGLU_FOG, PGLU_BLENDING, PGLU_ANTIALIASING,
    PGLU_TEXTURE_FUNCTION, PGLU_MAG_FILTER, PGLU_MIN_FILTER, PGLU_CLAMP_U, PGLU_CLAMP_V
};

/* What setTextParameter sets. The spacings are in pixels. */
enum TextParameter {
    TEXT_SCALE_X = 0x1100,
    TEXT_SCALE_Y,
    TEXT_CHARACTER_SPACING,
    TEXT_LINE_SPACING
};

/* Where a formatted text lies relative to its position. Without flags it starts there
   on its first line. */
enum TextAlignment {
    TEXT_LEFT = 1, TEXT_RIGHT = 2, TEXT_CENTER = 3, TEXT_HORIZONTAL = 3,
    TEXT_TOP = 4, TEXT_BOTTOM = 8, TEXT_MIDDLE = 12, TEXT_VERTICAL = 12
};

/* The settings are the TEX0 and TEX1 registers of the font's texture. */
void setTextFont(FontMetrics *font, const unsigned long *settings);
/* Sets the two-byte characters: a WideFont, its palette and a place in video memory. */
void setTextLayout(int font, int palette, int base);
void setTextParameter(unsigned int key, float value);
float getTextParameter(unsigned int key);
void setTextFlags(int flags);
/* Positions are pixels from the corner of the scissor rectangle. */
void setTextOrigin(int x, int y);
void setTextLineStart(int x, int y);
void moveTextCursor(int x, int y);
void positionText(float x, float y);
int projectTextPosition(const float *point);

float textWidth(const char *text);
float textHeight(const char *text);
/* Moves the pen over a character and widens the bounds. */
int measureTextGlyph(int code);
/* Formats like printf and hands every character to put. */
int formatText(int (*put)(int), const char *format, va_list args);

void beginTextDrawing(void);
void drawTextEncoded(const char *text);
int drawWideGlyph(int code);
extern "C" void drawFormattedText(const char *format, va_list args);
extern "C" void flushTextPacket(void);
extern "C" void endTextDrawing(void);

#endif
