#ifndef GT3_CORE_MENU_GARAGE_CAR_SYNC_H
#define GT3_CORE_MENU_GARAGE_CAR_SYNC_H

#include "core/menu/setting_control.h"

namespace gt2k_menu {

// Actions of the setting page.
void saveToGarage(SettingControl *page);
void loadFromGarage(SettingControl *page);
void requestLoad(SettingControl *page);
void requestSave(SettingControl *page);
void installPart(SettingControl *page, char *command);

} // namespace gt2k_menu

#endif
