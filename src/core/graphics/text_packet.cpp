#include "core/graphics/pgl_state.h"
#include "core/graphics/text_state.h"
#include "core/graphics/text_packet.h"

extern "C" void flushTextPacket() {
    TextState *state = &textState;
    PglState *pgl = pglContext();
    unsigned long *tag = state->glyphTag;
    if (tag) {
        int count = ((unsigned)state->packetCursor - (unsigned)tag) >> 5;
        SET_GLYPH_TAG(tag, count);
        state->glyphTag = 0;
    }
    int count = ((unsigned)state->packetCursor - (unsigned)state->packetStart) >> 4;
    openPacket(pgl, pgl->packet, count);
    state->packetCursor = state->packetStart = 0;
}

/* Moves the right edge over a space; without a wide font there is none. */
extern "C" int advanceTextSpace() {
    TextState *state = &textState;
    FontMetrics *font = state->font;
    state->mode = -1;
    if (!state->wideFont) return -1;
    state->right = state->right + font->spaceBearing * state->scaleX
                 + font->spaceWidth * state->scaleX + state->characterSpacing;
    return 0;
}
