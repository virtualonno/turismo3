#include "core/graphics/pgl_state.h"
#include "core/graphics/pgl_packet.h"
#include <libgraph.h>

/* Reserves an IMAGE transfer, which waits for path 3 to go idle. */
static inline void *appendImagePacket(PglState *state, int qwc) {
    unsigned int *tag = state->packet;
    if (qwc) {
        tag[0] = DMA_CNT | qwc;
        tag[1] = 0;
        tag[2] = 0;
        tag[3] = VIF_DIRECTHL | qwc;
        state->packet = tag + (qwc * 4 + 4);
    }
    return tag + 4;
}

/* Stores the address before the value. */
#define PUT_ADDRESS_FIRST(cursor, low, high, address) do { \
        PglRegisterWrite *entry = (cursor)++; \
        unsigned int first = (low); \
        entry->reg = (address); \
        entry->word[0] = first; \
        entry->word[1] = (high); \
    } while (0)

/* Picks the VU1 entry point that clips and culls as asked; it draws nothing when
   both faces are culled. */
extern "C" void pglUpdateFog(PglState *state) {
    int program = state->fogExtended ? 830 : 800;
    if (state->fogEnabled) {
        switch ((unsigned int)state->drawMode) {
        case PGL_FRONT:
            if (!state->readMode)
                program += 20;
            else
                program += 10;
            break;
        case PGL_BACK:
            if (!state->readMode)
                program += 10;
            else
                program += 20;
            break;
        case PGL_FRONT_AND_BACK:
            program = 0;
            break;
        }
    }
    state->program = program;
}

/* Builds the registers of a GS-to-memory transfer; returns its length in quadwords. */
extern "C" int pglBuildReadPacket(void *packet, const PglImageFormat *image, int x, int y,
                       int width, int height) {
    PglRegisterWrite *cursor = (PglRegisterWrite *)packet;
    int qwc = width * height;
    switch (image->fields.format) {
    case SCE_GS_PSMCT32: case SCE_GS_PSMZ32: qwc = (qwc * 4 + 15) >> 4; break;
    case SCE_GS_PSMCT24: case SCE_GS_PSMZ24: qwc = (qwc * 3 + 15) >> 4; break;
    case SCE_GS_PSMCT16: case SCE_GS_PSMCT16S: qwc = (qwc * 2 + 15) >> 4; break;
    case GS_PSMT8: case GS_PSMT8H: qwc = (qwc + 15) >> 4; break;
    case GS_PSMT4: case GS_PSMT4HL: case GS_PSMT4HH: qwc = (qwc + 31) >> 5; break;
    default: qwc = 0; break;
    }
    PUT_REGISTER(cursor, 0x1000000000008005L, GS_REG_AD);
    PUT_ADDRESS_FIRST(cursor, image->bits, 0, GS_REG_BITBLTBUF);
    PUT_ADDRESS_FIRST(cursor, (y << 16) | x, 0, GS_REG_TRXPOS);
    PUT_REGISTER_WORDS(cursor, width, height, GS_REG_TRXREG);
    PUT_REGISTER(cursor, 0, GS_REG_FINISH);
    PUT_REGISTER(cursor, 1, GS_REG_TRXDIR);
    return qwc;
}

extern "C" void *pglAppendImagePacket(int qwc) {
    return appendImagePacket(pglContext(), qwc);
}

extern "C" void pglSetMaterial(PglState *state, int face, int property, u_long128 value) {
    switch (property) {
    case PGL_AMBIENT: *(u_long128 *)state->materials[face].ambient = value; break;
    case PGL_DIFFUSE: *(u_long128 *)state->materials[face].diffuse = value; break;
    case PGL_AMBIENT_AND_DIFFUSE:
        *(u_long128 *)state->materials[face].ambient = value;
        *(u_long128 *)state->materials[face].diffuse = value;
        break;
    case PGL_SPECULAR: *(u_long128 *)state->materials[face].specular = value; break;
    case PGL_EMISSION: *(u_long128 *)state->materials[face].emission = value; break;
    }
    state->lightDirty |= LIGHT_COLORS;
}
