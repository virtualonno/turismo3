#ifndef CORE_REWARDS_PRIZE_CONTROL_BASE_H
#define CORE_REWARDS_PRIZE_CONTROL_BASE_H

#include "core/graphics/prize_model.h"
#include "core/menu/paged_control_base.h"

namespace gt2k_menu {

// A page that shows one awarded trophy model.
class PrizeControlBase : public ControlBaseWithPageManager {
protected:
    PrizeBase m_prize;

public:
    PrizeControlBase() {}
    PrizeBase *prize() { return &m_prize; }
};

} // namespace gt2k_menu

#endif
