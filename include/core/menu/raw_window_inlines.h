#ifndef GT3_CORE_MENU_RAW_WINDOW_INLINES_H
#define GT3_CORE_MENU_RAW_WINDOW_INLINES_H

#ifdef __GNUG__
#pragma interface
#endif

namespace gt2k_menu {

inline int RawWindow::hasFocus() const { return m_focus; }
inline const char *RawWindow::focusImage() const { return m_focusImage; }
inline int RawWindow::windowState() const { return m_windowState; }
inline void RawList::setEnabled(int value) { RawList::onRawSlot25(value); }

} // namespace gt2k_menu

#endif // GT3_CORE_MENU_RAW_WINDOW_INLINES_H
