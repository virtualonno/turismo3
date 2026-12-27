#ifndef GT3_CORE_MENU_BUTTON_DEFERRED_H
#define GT3_CORE_MENU_BUTTON_DEFERRED_H

#ifdef __GNUG__
#pragma interface
#endif

extern "C" {
inline int isButtonSelected(const gt2k_menu::Button *btn) __asm__("isSelected__CQ29gt2k_menu6Button");
inline int isButtonSelected(const gt2k_menu::Button *btn) { return btn->m_selected; }

inline void setButtonState(gt2k_menu::Button *btn, int value) __asm__("setState__Q29gt2k_menu6Buttoni");
inline void setButtonState(gt2k_menu::Button *btn, int value) {
    btn->m_activeState = gt2k_menu::MenuFlag(value);
}

inline int getButtonState(const gt2k_menu::Button *btn) __asm__("getState__CQ29gt2k_menu6Button");
inline int getButtonState(const gt2k_menu::Button *btn) { return btn->m_activeState; }

inline void setButtonOffset(gt2k_menu::Button *btn, float value) __asm__("setOffset__Q29gt2k_menu6Buttonf");
inline void setButtonOffset(gt2k_menu::Button *btn, float value) {
    btn->m_offset = value;
    btn->positionInList();
}

inline int getButtonIndex(const gt2k_menu::Button *btn) __asm__("buttonIndex__CQ29gt2k_menu6Button");
inline int getButtonIndex(const gt2k_menu::Button *btn) { return reinterpret_cast<int>(btn->m_data); }

inline void markButtonPending(gt2k_menu::Button *btn) __asm__("markPending__Q29gt2k_menu6Button");
inline void markButtonPending(gt2k_menu::Button *btn) { btn->m_pendingFade = gt2k_menu::FlagOn; }

inline gt2k_menu::Item *buttonAlternateItem(const gt2k_menu::Button *btn)
    __asm__("alternateItem__CQ29gt2k_menu6Button");
inline gt2k_menu::Item *buttonAlternateItem(const gt2k_menu::Button *btn) { return btn->m_focusItem; }

inline float buttonScreenX(const gt2k_menu::Button *btn) __asm__("x__CQ29gt2k_menu6Button");
inline float buttonScreenX(const gt2k_menu::Button *btn) { return btn->m_drawX; }

inline float buttonScreenY(const gt2k_menu::Button *btn) __asm__("y__CQ29gt2k_menu6Button");
inline float buttonScreenY(const gt2k_menu::Button *btn) { return btn->m_drawY; }
}

#endif
