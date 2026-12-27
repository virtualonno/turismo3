#ifndef CORE_REWARDS_LICENSE_GET_CONTROL_H
#define CORE_REWARDS_LICENSE_GET_CONTROL_H

#include "core/menu/render_base.h"
#include "core/rewards/prize_control_base.h"

namespace gt2k_menu {

// The page that awards a driving license.
class LicenseGetControl : public PrizeControlBase {
    int m_license;
    RenderBase m_render;

public:
    LicenseGetControl(int license) : m_license(license) {}
    void loadPage();
    void unloadPage();
    void init();
    void finish();
    void runPage();
    void execute();
};

} // namespace gt2k_menu

#endif
