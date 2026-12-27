#ifndef CORE_MENU_DISPLAY_SETTINGS_H
#define CORE_MENU_DISPLAY_SETTINGS_H

namespace gt2k_menu {

struct DisplaySettings {
    unsigned char settings[100];
    int horizontal, vertical;
    void setHorizontal(int value);
    void setVertical(int value);
};

} // namespace gt2k_menu

#endif
