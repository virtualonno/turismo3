#ifndef GT3_CORE_MENU_BUTTON_ENTRY_H
#define GT3_CORE_MENU_BUTTON_ENTRY_H

namespace gt2k_menu {

struct ButtonEntry {
    char name[0x142];
    unsigned short flags;
    int count;
    int extra;

    int isGroup() const { return (flags & 15) == 4; }
};

} // namespace gt2k_menu

#endif
