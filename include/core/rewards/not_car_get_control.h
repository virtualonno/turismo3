#ifndef CORE_REWARDS_NOT_CAR_GET_CONTROL_H
#define CORE_REWARDS_NOT_CAR_GET_CONTROL_H

#include "core/menu/paged_control_base.h"
#include "core/menu/render_base.h"

namespace gt2k_menu {

// The page that says no prize car can be awarded.
class NotCarGetControl : public ControlBaseWithPageManager {
    RenderBase m_render;

public:
    NotCarGetControl() {}
    void loadPage();
    void unloadPage();
    void init();
    void finish();
    void runPage();
    void execute();
};

} // namespace gt2k_menu

#endif
