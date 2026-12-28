#include "ee_hw.h"
#include "core/graphics/texture_channels.h"

struct PaletteBlendKey { float time; unsigned int *colors; };
struct PaletteBlendState { unsigned int flags; unsigned short count; unsigned short lastKey; unsigned int *output; PaletteBlendKey *keys; unsigned short first; unsigned short second; float time; float weight; unsigned short phase; unsigned char active; unsigned char dirty; };
void resetPaletteBlend(unsigned int stateAddress) {
    PaletteBlendState *state = (PaletteBlendState *)stateAddress;
    state->time = 0.0f;
    state->weight = 1.0f;
    state->active = 1;
    state->first = 0;
    state->second = state->lastKey != 0;
    state->phase = 0;
    if (state->keys[0].time < state->time)
        state->phase = 1;
}

// Parallel byte and halfword operations of the EE core.
#define EXTEND_WORDS(out, a, b) EE_PEXTLW(out, a, b)
#define EXTEND_BYTES(out, a) EE_PEXTLB_ZERO(out, a)
#define EXTEND_HALVES(out, a) EE_PEXTLH_ZERO(out, a)
#define MULTIPLY_HALVES(out, a, b) EE_PMULTH(out, a, b)
#define MULTIPLY_ADD_HALVES(out, a, b) EE_PMADDH(out, a, b)
#define SHIFT_WORDS(out, a, bits) EE_PSRLW(out, a, bits)
#define PACK_HALVES(out, a) EE_PPACH_ZERO(out, a)
#define PACK_BYTES(out, a) EE_PPACB_ZERO(out, a)

// Mixes the two current keys' colors. The weights are 12-bit fractions repeated
// across each word, so one multiply covers all four channels. The loads and the
// store are written in the same sequence as the multimedia operations.
void blendPalette(unsigned int stateAddress) {
    typedef unsigned int Quadword __attribute__((mode(TI)));
    PaletteBlendState *state = (PaletteBlendState *)stateAddress;
    if (!state->dirty) return;
    int weight = (int)(state->weight * 4096.0f);
    int inverse = 4096 - weight;
    unsigned int *out = state->output;
    unsigned int *from = state->keys[state->first].colors;
    unsigned int *to = state->keys[state->second].colors;
    Quadword fromWeight, toWeight;
    EXTEND_WORDS(fromWeight, weight, weight);
    EXTEND_WORDS(toWeight, inverse, inverse);
    EXTEND_WORDS(fromWeight, fromWeight, fromWeight);
    EXTEND_WORDS(toWeight, toWeight, toWeight);
    for (int i = 0; i < state->count; ++i) {
        unsigned int color, other;
        ++from;
        __asm__ volatile("lw %0, %1" : "=r"(color) : "m"(from[-1]));
        ++to;
        __asm__ volatile("lw %0, %1" : "=r"(other) : "m"(to[-1]));
        EXTEND_BYTES(color, color);
        EXTEND_HALVES(color, color);
        EXTEND_BYTES(other, other);
        EXTEND_HALVES(other, other);
        MULTIPLY_HALVES(color, color, fromWeight);
        MULTIPLY_ADD_HALVES(color, other, toWeight);
        SHIFT_WORDS(color, color, 12);
        PACK_HALVES(color, color);
        PACK_BYTES(color, color);
        ++out;
        __asm__ volatile("sw %1, %0" : "=m"(out[-1]) : "r"(color));
    }
    state->dirty = 0;
}
struct PaletteBlendGroup {
    unsigned short count;
    unsigned short reserved;
    PaletteBlendState *states;

    void update();
};

inline void PaletteBlendGroup::update() {
    if (!states)
        return;
    for (int index = 0; index < count; ++index)
        blendPalette((unsigned int)&states[index]);
}

void updateModelPaletteBlends(unsigned int objectAddress) {
    TexSlot *slot = reinterpret_cast<TexSlot *>(objectAddress);
    if (slot->channels)
        reinterpret_cast<PaletteBlendGroup *>(slot->channels)->update();
}
