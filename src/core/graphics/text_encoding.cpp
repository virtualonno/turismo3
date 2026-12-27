#include "ee_hw.h"
#include "core/graphics/text_state.h"
#include "core/graphics/text_packet.h"
#include "gt3/edition.h"
#include <eetypes.h>

TextState textState __attribute__((aligned(64))) = {
    0xe000001800000000UL, 480, 0, 0x60, 1, 0,
    {1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
     1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f},
    0, {0}, 0, 0, -1, 0, 0x80808080, 0, 0, 0,
    0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, {0}, 0.0f, 0.0f,
    {0}, 0, 0, 0, -1, 0, 0
};

int lookupGlyph(unsigned page, int code);
int drawTextString(const char *);

/* Two-byte characters use the second GS context, so that the font's own texture
   stays selected in the first. */
enum {
    TEXT_PRIMITIVE = GS_PRIM_SPRITE | GS_PRIM_TME | GS_PRIM_ABE | GS_PRIM_FST,
    WIDE_TEXT_PRIMITIVE = TEXT_PRIMITIVE | GS_PRIM_CTXT
};

#define GS_TEX1(lcm, magnify, minify) \
    ((unsigned long)(lcm) | (unsigned long)(magnify) << 5 | (unsigned long)(minify) << 6)
#define GS_TEX0(base, stride, format, width, height, alpha, palette, entry, load) \
    ((unsigned long)(base) | (unsigned long)(stride) << 14 | (unsigned long)(format) << 20 | \
     (unsigned long)(width) << 26 | (unsigned long)(height) << 30 | (unsigned long)(alpha) << 34 | \
     (unsigned long)(palette) << 37 | (unsigned long)(entry) << 56 | (unsigned long)(load) << 61)
/* Clamps to the region from texel zero. */
#define GS_REGION_CLAMP(right, bottom) \
    (2UL | 2UL << 2 | (unsigned long)(right) << 14 | (unsigned long)(bottom) << 34)

/* Whether a sprite misses the drawing area on any side. */
#define SPRITE_OUTSIDE(buffer, x0, y0, x1, y1) ({ \
        float left_ = (buffer).left, top_ = (buffer).top; \
        float right_ = (buffer).right, bottom_ = (buffer).bottom; \
        (right_ < (x0)) | ((x1) < left_) | (bottom_ < (y0)) | ((y1) < top_); \
    })

/* The first word of an XYZF register, in sixteenths of a pixel. */
union GlyphCorner {
    struct { unsigned short x, y; } position;
    unsigned int word;
};

/* Appends a tag and its register list, or a value and its register address. */
#define PUT_PAIR(cursor, low, high) do { \
        unsigned long *pair_ = (cursor); \
        (cursor) += 2; \
        pair_[0] = (low); \
        pair_[1] = (high); \
    } while (0)
/* Source-over blending: (Cs - Cd) * As + Cd. */
#define PUT_TEXT_ALPHA(cursor, address) do { \
        unsigned long *alpha_ = (cursor); \
        (cursor) += 2; \
        ((unsigned int *)alpha_)[0] = 0x44; \
        ((unsigned int *)alpha_)[1] = 0; \
        alpha_[1] = (address); \
    } while (0)
/* Selects the color, with Q at 1.0, and the primitive: RGBAQ, then PRIM. */
#define PUT_TEXT_STYLE(cursor, state, count) do { \
        PUT_PAIR(cursor, (count) | 0x2400000000000000L, 1); \
        ((unsigned int *)(cursor))[0] = (state)->color; \
        ((unsigned int *)(cursor))[1] = 0x3f800000; \
        ++(cursor); \
        *(cursor)++ = (state)->primitive; \
    } while (0)
#define PUT_UV(cursor, uv) do { *(cursor)++ = (uv); } while (0)
#define PUT_XYZF(cursor, xy, depthFog) do { \
        ((unsigned int *)(cursor))[0] = (xy); \
        ((unsigned int *)(cursor))[1] = (depthFog); \
        ++(cursor); \
    } while (0)

static inline int wideImageIndex(const WideFont *font, int code) {
    if (code >= font->first && code <= font->last)
        return font->imageIndex[code - font->first];
    return 0;
}

void drawTextEncoded(const char *text) {
    const unsigned char *p = (const unsigned char *)text;
    int code;
    while ((code = *p++) != 0) {
        if (code & 0x80) code = (code << 8) + *p++;
        drawTextString((const char *)code);
    }
}

/* Draws a two-byte character. Its image replaces the previous one in video
   memory, so the packet so far has to be sent first. */
int drawWideGlyph(int code) {
    TextState *state = &textState;
    const WideFont *wide = state->wideFont;
    const FontMetrics *font = state->font;
    state->mode = -1;
    if (!wide) return -1;
    PglState *pgl = pglContext();
    float scaleX = state->scaleX, scaleY = state->scaleY;
    float x0 = state->right + font->spaceBearing * scaleX;
    float x1 = x0 + font->spaceWidth * scaleX;
    state->right = x1 + state->characterSpacing;
    if (pgl->halfHeight) scaleY *= 0.5f;
    float y0 = state->bottom + font->wideTop * scaleY;
    float y1 = y0 + font->wideHeight * scaleY;
    x0 *= 16.0f;
    y0 *= 16.0f;
    x1 *= 16.0f;
    y1 *= 16.0f;
    if (SPRITE_OUTSIDE(pgl->drawBuffer, x0, y0, x1, y1)) return 0;

    unsigned int image = wide->images + wideImageIndex(wide, code) * wide->imageSize;
    GlyphCorner first, second;
    first.position.x = (int)x0;
    first.position.y = (int)y0;
    second.position.x = (int)x1;
    second.position.y = (int)y1;
    unsigned long uv0 = 0x80008;
    unsigned long uv1 = uv0 + (wide->height << 20 | wide->width << 4);

    if (state->packetStart) flushTextPacket();
    if (!state->wideReady)
        pglWritePixels(state->wideBase + 31 * 64, SCE_GS_PSMCT32, 64, 0, 0, 8, 2, state->widePalette);
    pglWritePixels(state->wideBase, GS_PSMT4, 128, 0, 0, wide->width, wide->height, (const void *)image);

    unsigned long *start = (unsigned long *)(pgl->packet + 4);
    unsigned long *cursor = start;
    state->packetStart = start;
    PUT_PAIR(cursor, GIF_PACKED_AD(1), GS_REG_AD);
    PUT_PAIR(cursor, 0, GS_REG_TEXFLUSH);
    if (!state->wideReady) {
        PUT_PAIR(cursor, GIF_PACKED_AD(5), GS_REG_AD);
        PUT_PAIR(cursor, *(unsigned long *)&pgl->test & ~1UL, GS_REG_TEST_2);
        PUT_TEXT_ALPHA(cursor, GS_REG_ALPHA_2);
        PUT_PAIR(cursor, GS_TEX1(1, 1, 1), GS_REG_TEX1_2);
        PUT_PAIR(cursor, GS_TEX0(state->wideBase >> 6, 2, GS_PSMT4, 7, 7, 1,
                                 (state->wideBase >> 6) + 31UL, 1, 1), GS_REG_TEX0_2);
        PUT_PAIR(cursor, GS_REGION_CLAMP(state->wideFont->width - 1UL,
                                         state->wideFont->height - 1UL), GS_REG_CLAMP_2);
        state->wideReady = 1;
    }
    unsigned int primitive = pgl->primitive | WIDE_TEXT_PRIMITIVE;
    if (state->primitive != primitive || pgl->scaledColor != state->color) {
        state->primitive = primitive;
        state->color = pgl->scaledColor;
        PUT_TEXT_STYLE(cursor, state, 0x8001);
    }
    PUT_PAIR(cursor, 0x4400000000008001L, 0x43c3);
    *cursor++ = uv0;
    PUT_XYZF(cursor, first.word, pgl->depthFog);
    *cursor++ = uv1;
    PUT_XYZF(cursor, second.word, pgl->depthFog);
    state->packetCursor = cursor;
    return 0;
}

/* Vector steps on the row profiles of two neighboring glyphs, one byte a row. */
#define NOT_OR(out, a, b) EE_PNOR(out, a, b)
#define SHIFT_HALVES(out, a, bits) EE_PSRLH(out, a, bits)
#define SHIFT_WORDS(out, a, bits) EE_PSRLW(out, a, bits)
#define PACK_BYTES(out, a, b) EE_PPACB(out, a, b)
#define JOIN(out, high, low) EE_PCPYLD(out, high, low)
#define UPPER_HALF(out, a, b) EE_PCPYUD(out, a, b)
#define ADD_SATURATED(out, a, b) EE_PADDSB(out, a, b)
#define AND_QUAD(out, a, b) EE_PAND(out, a, b)
#define MINIMUM_HALVES(out, a, b) EE_PMINH(out, a, b)
#define REVERSE_HALVES(out, a) EE_PREVH(out, a)
#define SET_FUNNEL(count) EE_MTSAB(count)
#define FUNNEL(out, high, low) EE_QFSRV(out, high, low)

/* Eight rows of a profile at any address. */
#define LOAD_ROWS(out, base, offset) EE_LDL_LDR_OFF(out, base, offset)

/* The smallest total blank space that the facing edges of two glyphs share on
   any row. Rows past the end count as blank. */
static inline int kerningSpace(const unsigned char *right, const unsigned char *left, int rows) {
    u_long128 narrowest = 128;
    u_long128 zero = 0;
    u_long128 bytes, blank, space, other, previous;
    u_long128 leftLow, leftHigh, rightLow, rightHigh;
    LOAD_ROWS(leftLow, left, 0);
    NOT_OR(bytes, zero, zero);
    LOAD_ROWS(leftHigh, left, 8);
    SHIFT_HALVES(bytes, bytes, 9);
    LOAD_ROWS(rightLow, right, 0);
    PACK_BYTES(blank, bytes, bytes);
    LOAD_ROWS(rightHigh, right, 8);
    while (rows > 0) {
        int past = 16 - rows;
        if (past < 0) past = 0;
        right += 16;
        rows -= 16;
        SET_FUNNEL(past);
        left += 16;
        FUNNEL(other, blank, zero);
        JOIN(space, leftHigh, leftLow);
        JOIN(previous, rightHigh, rightLow);
        LOAD_ROWS(leftLow, left, 0);
        ADD_SATURATED(previous, previous, space);
        ADD_SATURATED(previous, previous, other);
        LOAD_ROWS(leftHigh, left, 8);
        SHIFT_HALVES(space, previous, 8);
        AND_QUAD(previous, previous, bytes);
        LOAD_ROWS(rightLow, right, 0);
        MINIMUM_HALVES(previous, previous, space);
        REVERSE_HALVES(space, previous);
        LOAD_ROWS(rightHigh, right, 8);
        MINIMUM_HALVES(previous, previous, space);
        UPPER_HALF(space, previous, previous);
        MINIMUM_HALVES(previous, previous, space);
        SHIFT_WORDS(space, previous, 16);
        MINIMUM_HALVES(previous, previous, space);
        MINIMUM_HALVES(narrowest, narrowest, previous);
    }
    /* The compiler has no conversion from a quadword to a word. */
    int result;
    __asm__("andi %0, %1, 0x7f" : "=r"(result) : "r"(narrowest));
    return result;
}

/* Draws one character. Two-byte characters from row 0xa1 up have images of
   their own; the others are looked up in the font. */
int drawTextString(const char *text) {
    int code = (int)text;
    TextState *state = &textState;
    PglState *pgl = pglContext();
    const FontMetrics *font = state->font;
    if (!font) return -1;
    if (code >= 128) {
        int page = code >> 8;
        int character = code & 0xff;
        if ((page & 0xff) >= 0xa1) return drawWideGlyph(code & 0x7f7f);
        code = lookupGlyph(page & 0x7f, character);
    }
    float scaleX = state->scaleX, scaleY = state->scaleY;
    if (pgl->halfHeight) scaleY *= 0.5f;
    switch (code) {
    default:
        if (code >= font->first && code <= font->last) goto draw;
        break;
    case '\n':
        state->advance = maximum(state->advance, state->right);
        state->right = state->x;
        state->bottom += font->height * scaleY + state->lineSpacing;
        state->mode = -1;
        goto done;
    case '\r':
        state->advance = maximum(state->advance, state->right);
        state->right = state->x;
        state->mode = -1;
        goto done;
    }
    state->mode = -1;
    return 0;
draw:
    {
        const FontGlyph *glyph = &font->glyphs[code - font->first];
        int kerning = 0;
        if (state->mode >= 0) {
            const FontGlyph *previous = &font->glyphs[state->mode - font->first];
            kerning = kerningSpace(previous->rightProfile, glyph->leftProfile, font->profileRows);
        }
        float x0 = state->right + (glyph->left - kerning) * scaleX;
        state->right = x0 + glyph->advance * scaleX + state->characterSpacing;
        state->mode = code;
        float y0 = state->bottom + glyph->top * scaleY;
        float x1 = x0 + glyph->width * scaleX;
        float y1 = y0 + glyph->height * scaleY;
        x0 *= 16.0f;
        y0 *= 16.0f;
        x1 *= 16.0f;
        y1 *= 16.0f;
        if (glyph->width) {
            if (SPRITE_OUTSIDE(pgl->drawBuffer, x0, y0, x1, y1)) return 0;
            GlyphCorner first, second;
            first.position.x = (int)x0;
            first.position.y = (int)y0;
            second.position.x = (int)x1;
            second.position.y = (int)y1;
            unsigned long uv0 = (glyph->v * 16 + 8) << 16 | (glyph->u * 16 + 8);
            unsigned long uv1 = uv0 + (glyph->height << 20 | glyph->width << 4);
            unsigned int primitive = pgl->primitive | TEXT_PRIMITIVE;
            unsigned long *cursor;
            if (state->primitive != primitive || pgl->scaledColor != state->color) {
                unsigned long *tag = state->glyphTag;
                cursor = state->packetCursor;
                if (tag) {
                    unsigned count = ((unsigned)cursor - (unsigned)tag) >> 5;
                    SET_GLYPH_TAG(tag, count);
                    state->glyphTag = 0;
                }
                state->primitive = primitive;
                state->color = pgl->scaledColor;
                PUT_TEXT_STYLE(cursor, state, 1);
                state->packetCursor = cursor;
            }
            cursor = state->packetCursor;
            if (!state->glyphTag) {
                state->glyphTag = cursor;
                cursor += 2;
            }
            PUT_UV(cursor, uv0);
            PUT_XYZF(cursor, first.word, pgl->depthFog);
            PUT_UV(cursor, uv1);
            PUT_XYZF(cursor, second.word, pgl->depthFog);
            state->packetCursor = cursor;
        }
    }
done:
    return 0;
}

int lookupGlyph(unsigned page, int code) {
    if (page < 16) {
        GlyphPage *p = &glyphPages[page];
        if (code >= p->first && code <= p->last)
            return p->codes[code - p->first];
    }
    return 0xffff;
}
