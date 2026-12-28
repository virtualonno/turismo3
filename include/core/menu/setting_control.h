#ifndef GT3_CORE_MENU_SETTING_CONTROL_H
#define GT3_CORE_MENU_SETTING_CONTROL_H

#include "core/menu/control_base.h"
#include "core/menu/page_manager.h"
#include "core/menu/plist.h"
#include "core/menu/render_base.h"

struct SessionCarCell {
    unsigned char body[0x200];
    SessionCarCell();
};

namespace gt2k_menu {

class Button;
class Item;
class Slider;

class SettingControl : public ControlBase {
public:
    RenderBase render;
    PageManager pages;
    SessionCarCell car;
    unsigned char settings[0x30];
    Slider *gearSliders[8]; // gears 1 to 7, then the final drive
    Button *gearAutoLevel;
    int gearScrollState;
    unsigned char gearSliderState[0x20];
    int gearAutoEnabled;
    int step;  // what runSettingMenu does next: 1 loads settings, 2 saves them
    int saved; // the garage car has taken a change

    SettingControl();
    virtual ~SettingControl() {}
};

} // namespace gt2k_menu

#endif
