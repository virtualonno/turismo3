#ifndef CORE_EVENTS_EVENT_SELECTION_H
#define CORE_EVENTS_EVENT_SELECTION_H

#include "core/hud/mini_prize.h"

namespace gt2k_menu {

// The trophy a race awards: the prize category of the race and the place it was won for.
struct EventSelection : public PrizeKey {
    int isArcade() const;
    void clear();
    void select(int place, int group);
};

} // namespace gt2k_menu

#endif
