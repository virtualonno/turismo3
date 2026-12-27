#ifndef GT3_CORE_MENU_MEMORYCARD_ICON_SYS_H
#define GT3_CORE_MENU_MEMORYCARD_ICON_SYS_H

#include "core/menu/memorycard/icon_colors.h"
#include "core/menu/memorycard/icon_model.h"

namespace gt2k_menu {

// icon.sys as the card library lays it out, without its 512 reserved bytes.
struct CardIconSys {
    unsigned char head[4];
    unsigned short pad_0x04;
    unsigned short lineBreak;           // where the second line of the title starts
    unsigned int pad_0x08;
    unsigned int alpha;
    struct IconBackgroundCorner {
        IconColor color;
        unsigned int alpha;
    } background[4];
    IconSourceVector lightDirections[3];
    IconSourceVector lightColors[3];
    IconSourceVector ambient;
    char title[68];
    char models[3][64];                 // the icon as listed, while copied and while deleted
};

} // namespace gt2k_menu

#endif
