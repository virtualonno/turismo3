#ifndef CORE_GRAPHICS_TEXTURE_DIRECTORY_H
#define CORE_GRAPHICS_TEXTURE_DIRECTORY_H

/* A set of named textures: its entries, sorted by name, then the chunks they point into. */
struct TextureSet {
    int magic;
    int version;
    int count;
    char *data;
};

struct TextureSetEntry {
    char name[60];
    union {
        int chunk;
        void *texture;
    };

    void relocate(TextureSet *set);
};

struct HudTexEnv;

struct HudTextureEntry {
    char name[60];
    HudTexEnv *texture;
};

#endif
