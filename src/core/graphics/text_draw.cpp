#include "core/graphics/pgl_state.h"
#include <stdarg.h>
#include "core/graphics/text_state.h"

void drawTextString(const char *);
void beginTextDrawing();
extern "C" void endTextDrawing();
void drawBoundedText(TextState *state, const char *format, va_list args);

extern "C" void drawFormattedText(const char *format, va_list args) {
    int drawing = textState.drawing;
    if (!drawing) beginTextDrawing();
    if (textState.textFlags) drawBoundedText(&textState, format, args);
    formatText((int (*)(int))drawTextString, format, args);
    if (!drawing) endTextDrawing();
}

// Only horizontal alignment needs a glyph measurement pass. For vertical
// alignment alone, count line breaks and apply the font baseline.
void drawBoundedText(TextState *state, const char *format, va_list args) {
    float x = state->right, y = state->bottom;
    float right, bottom;
    if (state->textFlags & TEXT_HORIZONTAL) {
        state->x = x;
        state->y = y;
        state->advance = x;
        state->mode = -1;
        formatText(measureTextGlyph, format, args);
        right = state->right;
        bottom = state->bottom;
        if (right < state->advance) right = state->advance;
    } else {
        FontMetrics *font = state->font;
        float scale = state->scaleY;
        if (pglContext()->halfHeight) scale *= 0.5f;
        right = x;
        float lines = 0.0f;
        int c;
        while ((c = *format++) != 0) {
            if (c == '\n') lines += 1.0f;
        }
        bottom = y + (font->height * scale + state->lineSpacing) * lines;
    }
    switch (state->textFlags & (unsigned)TEXT_HORIZONTAL) {
    case TEXT_LEFT: break;
    case TEXT_RIGHT: x -= right - x; break;
    case TEXT_CENTER: x -= (right - x) * 0.5f; break;
    }
    if (state->textFlags & TEXT_VERTICAL) {
        FontMetrics *font = state->font;
        float scale = state->scaleY;
        if (pglContext()->halfHeight) scale *= 0.5f;
        float height = bottom - y + font->height * scale;
        float baseline = font->baseline * scale;
        switch (state->textFlags & (unsigned)TEXT_VERTICAL) {
        case 0: break;
        case TEXT_TOP: y += baseline; break;
        case TEXT_BOTTOM: y += baseline - height; break;
        case TEXT_MIDDLE: y += baseline - height * 0.5f; break;
        }
    }
    state->right = x;
    state->bottom = y;
    state->x = x;
    state->y = y;
    state->advance = x;
    state->mode = -1;
}

int putTextByte(int value) {
    *textState.writePtr = value;
    ++textState.writePtr;
    return 0;
}

int formatTextArgs(char *dst, const char *format, va_list args);

int formatTextBuffer(char *dst, const char *format, ...) {
    va_list args;
    va_start(args, format);
    int written = formatTextArgs(dst, format, args);
    va_end(args);
    return written;
}

int formatTextArgs(char *dst, const char *format, va_list args) {
    textState.writePtr = dst;
    int written = formatText(putTextByte, format, args);
    *textState.writePtr = 0;
    textState.writePtr = 0;
    return written;
}

#define SET_TEXT_ADVANCE(state, value) do { (state)->advance = (value); } while (0)

// Measure with a fresh pen and bounds, without disturbing the current line.
float textWidth(const char *str) {
    TextState *state = &textState;
    const unsigned char *p = (const unsigned char *)str;
    float advance = state->advance;
    float x = state->x, y = state->y;
    float right = state->right, bottom = state->bottom;
    int mode = state->mode;
    state->mode = -1;
    state->x = 0.0f;
    state->y = 0.0f;
    state->right = 0.0f;
    state->bottom = 0.0f;
    SET_TEXT_ADVANCE(state, 0.0f);
    int code;
    while ((code = *p++) != 0) {
        if (code & 0x80) code = (code << 8) + *p++;
        measureTextGlyph(code);
    }
    float width = state->right;
    if (width < state->advance) width = state->advance;
    state->mode = mode;
    state->x = x;
    state->y = y;
    state->right = right;
    state->bottom = bottom;
    SET_TEXT_ADVANCE(state, advance);
    return width;
}

#undef SET_TEXT_ADVANCE

float textHeight(const char *str) {
    TextState *state = &textState;
    float height = state->font->height * state->scaleY;
    float extra = 0.0f;
    int c;
    while ((c = *str++) != 0) {
        if (c == '\n') extra += 1.0f;
    }
    return height + (height + state->lineSpacing) * extra;
}
