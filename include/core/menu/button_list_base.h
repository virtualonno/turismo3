#ifndef GT3_CORE_MENU_BUTTON_LIST_BASE_H
#define GT3_CORE_MENU_BUTTON_LIST_BASE_H

#include "core/menu/object.h"

#ifdef __GNUG__
#pragma interface
#endif

namespace gt2k_menu {

// Every corner starts at half intensity, the menu's neutral modulation.
struct CornerColor {
    float r, g, b, a;

    CornerColor() {
        r = 0.502f;
        g = 0.502f;
        b = 0.502f;
        a = 0.502f;
    }
};

// The position, tint and anchor state every drawable carries, set up inline.
class ButtonListBase : public Object {
public:
    MenuSpring m_posX;
    MenuSpring m_posY;
    float m_scaleX;
    float m_scaleY;
    CornerColor m_colors[4];
    float m_uv[2];
    void (*m_setupDraw)();
    float m_charLimit;
    float m_rect[3];
    Transitive *m_anchor;
    int m_anchorAxes;
    float m_alpha;
    int m_transitiveFlag;
    int m_visible;

    ButtonListBase() : m_scaleX(100.0f), m_scaleY(100.0f) {
        m_uv[0] = 0.0f;
        m_uv[1] = 0.0f;
        m_setupDraw = 0;
        m_charLimit = 0.0f;
        m_rect[0] = 0.0f;
        m_rect[1] = 0.0f;
        m_rect[2] = 0.0f;
        m_anchor = 0;
        m_alpha = 1.0f;
        m_transitiveFlag = 0;
        m_visible = 1;
    }
};

} // namespace gt2k_menu

#endif
