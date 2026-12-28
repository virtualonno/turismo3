#ifndef GT3_CORE_MENU_HANDICAP_ITEM_H
#define GT3_CORE_MENU_HANDICAP_ITEM_H

#include "core/menu/menu_spring.h"
#include "core/menu/object.h"

namespace gt2k_menu {

struct HandicapData {
    unsigned char dataHeader[0x34];
    int count;
};

// The handicap bar of one player in the two-player menu, with that player's marker beside it.
class HandicapItem : public Item {
    HandicapData *m_data;
    int m_player;
    Item m_marker;
    float m_base;
    float m_step;
    MenuSpring m_springX;
    MenuSpring m_springWidth;

public:
    HandicapItem(void *data, void *player, void *def, void *texture);
    void compute(float *out, float *delta) const
        __asm__("compute__CQ29gt2k_menu18HandicapWidgetCalcPfT1");
    virtual void onUpdate() __asm__("onUpdate__Q29gt2k_menu16HandicapPairItem");
    virtual void onDraw() __asm__("step__Q29gt2k_menu16HandicapItemStep");
};

} // namespace gt2k_menu

#endif
