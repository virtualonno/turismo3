#ifndef GT3_CORE_MENU_ITEM_DEF_H
#define GT3_CORE_MENU_ITEM_DEF_H

namespace gt2k_menu {

/* A texture as a page file stores it. */
struct ItemTextureArg {
    unsigned int decodedSize;
    void *source;
};

/* Which of the page file's textures an item shows, and the part of it. */
struct ItemUvDef {
    int textureIndex;
    float u0, v0, u1;
    int reserved[2];
    float v1;
};

struct ItemTextDef {
    unsigned short font, flags;
    unsigned int color;
    const char *text;
    const char *fontName;
};

/* One item as a page file stores it, its offsets already turned into pointers. The place is the
   top left corner, measured down from the top of the 448-line screen. */
struct ItemDef {
    char name[64];
    int flags;
    float x, y, order, width, height;
    const void *image;
    const ItemDef *child;
    const ItemUvDef *uv;
    const unsigned char *colors; /* red, green, blue and alpha of each corner */
    ItemTextDef *textDef;
};

} // namespace gt2k_menu

#endif
