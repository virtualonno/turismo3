#include "core/graphics/text_state.h"

// The loader draws no text, but links the same state object as the main game.
// Only the texture masks at its start are read, when a texture is bound.
TextState textState __attribute__((aligned(64))) = {
    0xe000001800000000ULL, 480, 0, 0x60, 1, 0,
    {1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
     1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f},
    0, {0}, 0, 0, -1, 0, 0x80808080, 0, 0, 0,
    0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, {0}, 0.0f, 0.0f,
    {0}, 0, 0, 0, -1, 0, 0
};

// Nothing in the loader reads this word. The main game keeps the flag of an
// open strip run at the same place, directly before the display state.
int hudStripsActive = 0;
