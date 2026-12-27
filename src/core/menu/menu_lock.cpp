#include "core/menu/menu_lock.h"

namespace gt2k_menu {

static int s_menuInputLocked;

void initMenuInputLock() {
    s_menuInputLocked = 0;
}

void termMenuInputLock() {}

void lockMenuInput() {
    s_menuInputLocked = 1;
}

void unlockMenuInput() {
    s_menuInputLocked = 0;
}

int isMenuInputLocked() {
    return s_menuInputLocked;
}

bool tryUnlockMenuInput() {
    if (s_menuInputLocked != 0) {
        s_menuInputLocked = 0;
        return false;
    }
    return true;
}

} // namespace gt2k_menu
