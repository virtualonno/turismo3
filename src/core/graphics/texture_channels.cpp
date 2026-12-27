#include "core/graphics/texture_channels.h"
#include "core/graphics/model_resource.h"

void resetPaletteBlend(unsigned);
void blendPalette(unsigned);

// Embedded addresses are relative to the file's former base. Null entries stay null.
#define REBASE(type, ptr) do { (ptr) = (type)((char *)(ptr) + delta); } while (0)

inline void TextureChannels::initialize() {
    if (!channels)
        return;
    for (int i = 0; i < count; ++i) {
        resetPaletteBlend((unsigned)&channels[i]);
        channels[i].dirty = 1;
        blendPalette((unsigned)&channels[i]);
    }
}

extern "C" {
void decrementModelChannels(TexSlot *texture, int id) {
    TextureChannels *set = texture->channels;
    if (set && set->channels) {
        for (int i = 0; i < set->count; ++i) {
            if (id < 0 || set->channels[i].id == id)
                --set->channels[i].holdCount;
        }
    }
}

void initializeModelChannels(TexSlot *texture) {
    if (texture->channels)
        texture->channels->initialize();
}
}

void TextureChannels::relocate(int delta) {
    if (!channels) return;
    REBASE(PaletteChannel *, channels);
    for (int i = 0; i < count; ++i) {
        PaletteChannel *channel = (PaletteChannel *)(i * sizeof(PaletteChannel) + (unsigned)channels);
        if (channel->output) REBASE(unsigned *, channel->output);
        if (channel->keys) {
            REBASE(PaletteKey *, channel->keys);
            for (int j = 0; j < channel->keyCount; ++j) {
                if (channel->keys[j].colors) REBASE(unsigned *, channel->keys[j].colors);
            }
        }
        resetPaletteBlend((unsigned)&channels[i]);
        channels[i].dirty = 0;
    }
}
