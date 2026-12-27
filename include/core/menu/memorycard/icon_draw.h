#ifndef GT3_CORE_MENU_MEMORYCARD_ICON_DRAW_H
#define GT3_CORE_MENU_MEMORYCARD_ICON_DRAW_H

#include "core/menu/object.h"
#include "core/menu/menu_color.h"

namespace gt2k_menu {

class PageResources;

// PageResources as a by-value argument. The native compiler stops with an internal
// error on an implicit struct copy, so the copy is made by assignment.
class PageResourcesArgument {
    int m_words[33];
public:
    PageResourcesArgument(const PageResources &resources) {
        *this = reinterpret_cast<const PageResourcesArgument &>(resources);
    }
};

struct MemorycardIconSet {
    Item items[14];
    float x, y, width, height;
    MenuColor color;
    MemorycardIconSet(const PageResourcesArgument &resources)
        __asm__("__Q29gt2k_menu17MemorycardIconSetGQ29gt2k_menu13PageResources");
    void draw(int index);
    void setPosition(float px, float py) { x = px; y = py; }
    void setSize(float w, float h) { width = w; height = h; }
    void setColor(float r, float g, float b, float a) {
        color.r = r; color.g = g; color.b = b; color.a = a;
    }
};

struct IconDrawParams {
    float x, y, width, height;
    MenuColor color;
    MemorycardIconSet *icons;
    float time;
    int variant;

    void drawFlat(int index) const {
        MemorycardIconSet *set = icons;
        set->setPosition(x, y);
        set->setSize(width, height);
        set->setColor(color.r, color.g, color.b, color.a);
        set->draw(index);
    }
};

} // namespace gt2k_menu

#endif
