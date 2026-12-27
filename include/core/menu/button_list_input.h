#ifndef GT3_CORE_MENU_BUTTON_LIST_INPUT_H
#define GT3_CORE_MENU_BUTTON_LIST_INPUT_H

namespace gt2k_menu {

/* The menu pad, as far as a button list reads it. */
struct ButtonListInput {
    unsigned char state[232];
    int decide;
};

} // namespace gt2k_menu

#endif
