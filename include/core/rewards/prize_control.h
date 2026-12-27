#ifndef CORE_REWARDS_PRIZE_CONTROL_H
#define CORE_REWARDS_PRIZE_CONTROL_H

#include "core/events/event_selection.h"
#include "core/menu/paged_control_base.h"
#include "core/hud/mini_prize.h"
#include "core/menu/render_base.h"
#include "core/rewards/prize_counter.h"
#include "core/rewards/saved_game.h"

namespace gt2k_menu {

// The trophy shown for a finishing place, with the prize money paid for it.
struct MiniPrizeAward : public EventSelection {
    int money;

    MiniPrizeAward(int place, int event, int prize) : money(prize) {
        select(place, event);
    }
};

class MiniPrizeControlBase : public ControlBaseWithPageManager {
protected:
    MiniPrize m_prize;
    MiniPrizeAward m_award;
    RenderBase m_render;
    void *m_prizeMemory;
    int m_reserved;
    int m_place;
public:
    MiniPrizeControlBase(int place, int event, int prize, void *memory)
        : m_award(place, event, prize), m_prizeMemory(memory), m_place(place) {}
    int place() const { return m_place; }
    PrizeBase *prize() { return &m_prize; }
    int prizeMoney() const { return m_award.money; }
};

class ArcadeTrophyControl : public MiniPrizeControlBase {
public:
    ArcadeTrophyControl(int place, int event, void *memory)
        : MiniPrizeControlBase(place, event, 0, memory) {}
    void loadPage();
    void unloadPage();
    void init();
    void finish();
    void runPage();
    void execute();
};

class GTmodeTrophyControl : public MiniPrizeControlBase {
    PrizeCounter m_counter;
public:
    GTmodeTrophyControl(int place, int event, int prize, void *memory)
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
