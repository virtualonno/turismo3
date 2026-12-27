#ifndef GT3_CORE_MENU_PAGE_LAYOUT_H
#define GT3_CORE_MENU_PAGE_LAYOUT_H

namespace gt2k_menu {

// Menu pages lie below one another, each a screen height and this gap further down.
extern const float pageGap;

float pageOffset(int page);

} // namespace gt2k_menu

#endif
