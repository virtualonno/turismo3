#ifndef GT3_CORE_MENU_OPTION_CONTROL_TIMERS_H
#define GT3_CORE_MENU_OPTION_CONTROL_TIMERS_H

namespace gt2k_menu {

struct OptionControlTimers {
    unsigned char pad0[0xe40];
    int primaryFlag;
    int primaryTimer;
    int secondaryFlag;
    int secondaryTimer;

    void tickPrimary();
    void tickSecondary();
};

} // namespace gt2k_menu

#endif
