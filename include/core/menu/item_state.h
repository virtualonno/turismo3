#ifndef GT3_CORE_MENU_ITEM_STATE_H
#define GT3_CORE_MENU_ITEM_STATE_H

#include "core/menu/item_def.h"
#include "core/menu/menu_color.h"
#include "core/menu/menu_spring.h"

namespace gt2k_menu {

class PageResources;
class Transitive;

/* An Item's fields as the routines that fill them in from its definition see them. */
struct ItemState {
    unsigned char object[0x18];
    float order;
    int vptr;
    MenuSpring posX, posY;
    float width, height;
    MenuColor colors[4];
    float uv[2];
    void (*setupDraw)();
    float uvWidth, uvHeight;
    unsigned char rect[0x9c - 0x94];
    Transitive *anchor;
    int anchorAxes;
    float alpha;
    int styleFlags;
    int visible;
    unsigned char tail[0xc4 - 0xb0];
    int borderMode;
    float borderWidth;
    void *texture;
    int uvMode, textFlags;
    float textPosition, textSpeed, textWidth;
    const ItemDef *def;
    void *allocatedTexture;
    char *text;
    unsigned int color;
    float offsetX, offsetY;
    int disabled;

    void setCorner(int index, unsigned int packed) {
        MenuColor tint(packed);
        colors[index].copyFrom(&tint);
    }
    void drawBody();
    void positionText(const ItemTextDef *textDef);
    void beginTextDraw();
    void endTextDraw();
    void setResource(const ItemDef *newDef, const ItemTextureArg *source);
    void setResourceByName(const char *name, const PageResources *resources);
};

struct ItemImageState : ItemState {
    void initImage(const ItemTextureArg *arg);
};

struct ItemAlphaDef : ItemDef {};

struct ItemAlphaView : ItemState {
    void startAlphaFade();
    void applyAlphaFlag(const ItemAlphaDef *def);
};

void initItemUv(ItemState *item, const ItemDef *def);
void applyItemFlags(ItemState *item, const ItemDef *def);
void applyItemAlign(ItemState *item, const ItemDef *def);
void initItemTransform(ItemState *item, const ItemDef *def);
void initItemColors(ItemState *state, const ItemDef *def);

/* The texture a page file stores for an item, or 0 when the item shows none. */
extern "C" const ItemTextureArg *findPageItemResourceTexture__FUiUi(const void *resources, const void *item);

} // namespace gt2k_menu

#endif
