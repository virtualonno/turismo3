#ifndef GT3_CORE_MENU_MENU_LOCK_H
#define GT3_CORE_MENU_MENU_LOCK_H

namespace gt2k_menu {

void initMenuInputLock();
void termMenuInputLock();
void lockMenuInput();
void unlockMenuInput();
int isMenuInputLocked();
bool tryUnlockMenuInput();

} // namespace gt2k_menu

#endif
