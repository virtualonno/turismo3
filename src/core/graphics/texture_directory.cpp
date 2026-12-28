#include "core/graphics/texture_directory.h"
#include "core/hud/hud_texture.h"
#include "core/system/database_io.h"
#include "core/system/pdistd_heap.h"

struct HudTextureTable {
    unsigned magic, base;
    int count, pad0c;
    HudTextureEntry entries[1];
};

void relocateTexture(void *texture);
void relocateTextureSet(TextureSet *set);
HudTextureEntry *findHudTexture(HudTextureEntry *entries, int count, const char *name);

void *loadTextureSetFile(const char *path) {
    void *resource = (void *)readDatabaseFile(path, 0, 0, 1, &databaseIoContext);
    relocateTextureSet((TextureSet *)resource);
    return resource;
}

void freeTextureSet(TextureSet *set) {
    pdistd::free(set);
}

struct TextureChunkHeader {
    unsigned magic;
    void *base;
    char *data;
    int size;
};

void *getTextureChunk(const TextureSet *set, int index) {
    char *cur = set->data;
    for (int i = 0; i < index; i++) {
        cur += reinterpret_cast<const TextureChunkHeader *>(cur)->size;
    }
    return cur;
}

void TextureSetEntry::relocate(TextureSet *set) {
    texture = getTextureChunk(set, chunk);
    relocateTexture(texture);
}

void relocateTextureSet(TextureSet *set) {
    set->data += (int)set;
    for (int i = 0; i < set->count; ++i) {
        ((TextureSetEntry *)(set + 1))[i].relocate(set);
    }
}

HudTexEnv *lookupHudTexture(void *table, const char *name) {
    HudTextureTable *textures = static_cast<HudTextureTable *>(table);
    HudTextureEntry *entries = textures->entries;
    HudTextureEntry *entry = findHudTexture(entries, textures->count, name);
    if (!entry) entry = findHudTexture(entries, textures->count, "00no_texture");
    if (!entry) return 0;
    return entry->texture;
}

// The texture directory is sorted by signed character value.
HudTextureEntry *findHudTexture(HudTextureEntry *entries, int count, const char *name) {
    if (count <= 0) return 0;
    HudTextureEntry *entry = entries + count / 2;
    HudTextureEntry *next = entry + 1;
    int i = 0;
    do {
        if (name[i] != entry->name[i]) {
            if (name[i] < entry->name[i]) {
                int before = count / 2;
                if (before <= 0) return 0;
                return findHudTexture(entries, before, name);
            }
            int after = count - count / 2 - 1;
            if (after <= 0) return 0;
            return findHudTexture(next, after, name);
        }
    } while (name[i++]);
    return reinterpret_cast<HudTextureEntry *>(entry);
}
