#ifndef GT3_CORE_MENU_MEMORYCARD_ICON_COLORS_H
#define GT3_CORE_MENU_MEMORYCARD_ICON_COLORS_H

namespace gt2k_menu {

struct IconColor {
    unsigned red, green, blue;
};

// Sets the four background corners of an icon with one shared alpha.
void setIconColors(unsigned *icon, const IconColor *a, const IconColor *b,
                   const IconColor *c, const IconColor *d, unsigned alpha);

} // namespace gt2k_menu

#endif
