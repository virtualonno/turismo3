#include "core/graphics/texture_channels.h"

int getTexSlotValue(TexSlot *slot) {
    if (slot->variants == 0) {
        return 0;
    }
    return *slot->variants;
}
