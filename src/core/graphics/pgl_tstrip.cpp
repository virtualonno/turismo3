#include "core/graphics/pgl.h"
#include "core/graphics/pgl_state.h"
#include "core/graphics/text_state.h"

extern "C" {
void pglDrawList(PglDisplayList *list, int program);
void pglDrawSimpleList(PglDisplayList *list, int program);

void pgluCallTstrip(PglDisplayList *list) {
    PglState *state = pglContext();
    TextState *settings = &textState;
    int program = state->program;
    if (!program) return;
    if (!list->blockCount) return;
    if (list->type || settings->callbackEnabled || !state->blockCallback)
        pglDrawList(list, program);
    else
        pglDrawSimpleList(list, program);
}

// VIF UNPACK of three floats per vertex, padded to whole quadwords.
float *pglReservePositions(int count) {
    count = (count + 3) & ~3;
    PglState *state = pglContext();
    unsigned *packet = state->packet;
    int words = count * 3;
    packet[0] = 0x10000000 | (words >> 2);
    packet[1] = 0;
    packet[2] = 0;
    packet[3] = 0x6800c000 | (count << 16);
    state->packet += words + 4;
    return (float *)(packet + 4);
}
}
