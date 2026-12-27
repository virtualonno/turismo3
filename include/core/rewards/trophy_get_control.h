#ifndef CORE_REWARDS_TROPHY_GET_CONTROL_H
#define CORE_REWARDS_TROPHY_GET_CONTROL_H

#include "core/menu/render_base.h"
#include "core/rewards/prize_control_base.h"
#include "core/rewards/prize_counter.h"
#include "core/rewards/saved_game.h"

namespace gt2k_menu {

// The page that awards a championship trophy and counts its prize money up.
class TrophyGetControl : public PrizeControlBase {
    int m_prizeMoney;
    RenderBase m_render;
    PrizeCounter m_counter;

public:
    TrophyGetControl(int prize) : m_prizeMoney(prize),
        m_counter(currentCredits(), currentCredits() + prize) {}
    int prizeMoney() const { return m_prizeMoney; }
    PrizeCounter *counter() { return &m_counter; }
    void loadPage(int trophy);
    void unloadPage();
    void init();
    void finish();
    void runPage();
    void execute(int trophy);
};

} // namespace gt2k_menu

#endif
