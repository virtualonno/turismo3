#ifndef GT3_CORE_MENU_BUTTON_LIST_CFG_H
#define GT3_CORE_MENU_BUTTON_LIST_CFG_H

namespace gt2k_menu {

// The page item whose two arguments choose what a button list holds.
struct ButtonListCfg {
    unsigned char itemHeader[0x104];
    int argB;
    int argA;
};

} // namespace gt2k_menu

#endif
