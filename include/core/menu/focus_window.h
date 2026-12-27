#ifndef GT3_CORE_MENU_FOCUS_WINDOW_H
#define GT3_CORE_MENU_FOCUS_WINDOW_H

#include "core/menu/raw_factory.h"

#ifdef __GNUG__
#pragma interface
#endif

namespace gt2k_menu {

/* How a window's colors show whether it has the focus. */
struct FocusWindow : RawWindow {
    explicit FocusWindow(const RawWindowParam *param);
    float brightness() const { return m_brightness; }
    void restoreColors();
    void tint(float brightness);
};

} // namespace gt2k_menu

#endif
