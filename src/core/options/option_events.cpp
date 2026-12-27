#include "core/menu/menu_entry.h"
#include "core/menu/option_control.h"
#include "core/system/control_registry.h"
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/operator_list.h"
#include "core/menu/button_cell_type.h"

void playMenuSe(int soundId);

namespace gt2k_menu {

// Calibration needs the force feedback wheel of the selected player: while it is not
// connected, the page that asks for the wheel opens instead.
const char *wheelSetupPage(const OptionControl *control) {
    const volatile int &player = control->page;
    if (player == 0 && !controlRegistry.active(10)) {
        playMenuSe(4);
        return "gt_force1/set_gtforce";
    } else if (control->page == 1 && !controlRegistry.active(11)) {
        playMenuSe(4);
        return "gt_force2/set_gtforce";
    }
    return 0;
}

MenuEntry_8 g_optionEvents[] = {
    MenuEntry_8("gt_force1/calib_steer", (void *)wheelSetupPage),
    MenuEntry_8("gt_force2/calib_steer", (void *)wheelSetupPage),
};

} // namespace gt2k_menu
