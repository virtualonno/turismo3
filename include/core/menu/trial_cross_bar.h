#ifndef GT3_CORE_MENU_TRIAL_CROSS_BAR_H
#define GT3_CORE_MENU_TRIAL_CROSS_BAR_H

#if defined(__GNUG__) && defined(TRIAL_CROSS_BAR_SUPPRESS_VTABLE)
#pragma interface
#endif

#include "core/menu/object.h"

namespace gt2k_menu {

/* The cross behind an arcade page. The page's items hang from it, so moving it scrolls them. */
class TrialCrossBar : public Item {
public:
    int m_mode; // 0 draws the bars, 1 the corners between them
    float m_originX;
    float m_originY;
    float m_periodX;
    float m_periodY;

    explicit TrialCrossBar(int mode);
    void drawBars();
    void drawCorners();
    virtual void onDraw();
    virtual void onUpdate();
    void shiftRow(int row);
    void jumpToRow(int row);
};

} // namespace gt2k_menu

#endif
