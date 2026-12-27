#ifndef GT3_CORE_MENU_MENU_BGM_STATE_H
#define GT3_CORE_MENU_MENU_BGM_STATE_H

enum { NoMenuBgm = 35 };

// The background music of the menu page shown.
struct MenuBgmState {
    int lastId;

    MenuBgmState();
    // Starts the music that belongs to a page unless it is playing already.
    int updatePageBgm(const char *path);
};

#endif
