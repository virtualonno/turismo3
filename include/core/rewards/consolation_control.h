#ifndef CORE_REWARDS_CONSOLATION_CONTROL_H
#define CORE_REWARDS_CONSOLATION_CONTROL_H

#include "core/rewards/prize_control.h"

namespace gt2k_menu {

class ConsolationControl : public MiniPrizeControlBase {
    PrizeCounter m_counter;
public:
    ConsolationControl(int place, int event, int prize, void *memory)
        : MiniPrizeControlBase(place, event, prize, memory),
          m_counter(currentCredits(), currentCredits() + prize) {}
    PrizeCounter *counter() { return &m_counter; }
    void loadPage();
    void unloadPage();
    void init();
    void finish();
    void runPage();
    void execute();
};

} // namespace gt2k_menu

#endif
