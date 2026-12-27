#ifndef GT3_CORE_MENU_SHORT_MENU_TEXT_H
#define GT3_CORE_MENU_SHORT_MENU_TEXT_H

#include "core/menu/object.h"

namespace gt2k_menu {

struct ShortMenuText : public Item {
    char text[128];

    ShortMenuText(unsigned int a, void *b)
        : Item(static_cast<int>(a), reinterpret_cast<int>(b)) {}

    unsigned int &color() {
        return *reinterpret_cast<unsigned int *>(reinterpret_cast<unsigned char *>(this) + 0xf0);
    }
};

} // namespace gt2k_menu

#endif
