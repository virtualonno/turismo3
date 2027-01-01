#ifndef GT3_CORE_MENU_BUTTON_LIST_LAYOUT_DEFERRED_H
#define GT3_CORE_MENU_BUTTON_LIST_LAYOUT_DEFERRED_H

#ifdef __GNUG__
#pragma interface
#endif

struct ButtonListLayoutDeferred {
    static void *getWindowSlotPtr47(void *win) __asm__("getWindowSlotPtr47__FPv");
    static void setButtonListSelectedIndex(unsigned int param_0, unsigned int param_1)
        __asm__("setButtonListSelectedIndex__FUiUi");
    static unsigned long buttonListSelectedIndex(unsigned int param_0) __asm__("buttonListSelectedIndex__FUi");
    static unsigned long buttonListHeadNode(unsigned int param_0) __asm__("buttonListHeadNode__FUi");
    static unsigned long buttonListHeadPtr(unsigned int param_0) __asm__("buttonListHeadPtr__FUi");
    static float buttonListSpacing(unsigned int param_0) __asm__("buttonListSpacing__FUi");
    static float buttonListScrollOffset(unsigned int param_0) __asm__("buttonListScrollOffset__FUi");
    static float buttonListScrollRate(unsigned int param_0) __asm__("buttonListScrollRate__FUi");
    static unsigned long buttonListIsUnlocked(unsigned int param_0) __asm__("buttonListIsUnlocked__FUi");
    static unsigned long buttonListPageSpan(unsigned int param_0) __asm__("buttonListPageSpan__FUi");
    static unsigned long buttonListMaxVisible(unsigned int param_0) __asm__("buttonListMaxVisible__FUi");
};

inline void *ButtonListLayoutDeferred::getWindowSlotPtr47(void *win) {
    return ((void **)win)[47];
}

namespace gt2k_menu {

inline float ButtonList::contentExtent() {
    if (!m_horizontal)
        return totalHeight();
    return totalWidth();
}

inline float ButtonList::extent() const {
    if (!m_horizontal)
        return m_scaleY;
    return m_scaleX;
}

} // namespace gt2k_menu

inline void ButtonListLayoutDeferred::setButtonListSelectedIndex(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 236) = param_1;
}

inline unsigned long ButtonListLayoutDeferred::buttonListSelectedIndex(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 236);
}

inline unsigned long ButtonListLayoutDeferred::buttonListHeadNode(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 208);
}

inline unsigned long ButtonListLayoutDeferred::buttonListHeadPtr(unsigned int param_0) {
    return (int)(param_0 + 208);
}

inline float ButtonListLayoutDeferred::buttonListSpacing(unsigned int param_0) {
    return *(float *)(unsigned char *)(param_0 + 260);
}

inline float ButtonListLayoutDeferred::buttonListScrollOffset(unsigned int param_0) {
    return *(float *)(unsigned char *)(param_0 + 272);
}

inline float ButtonListLayoutDeferred::buttonListScrollRate(unsigned int param_0) {
    return *(float *)(unsigned char *)(param_0 + 276);
}

inline unsigned long ButtonListLayoutDeferred::buttonListIsUnlocked(unsigned int param_0) {
    return (long)(int)*(unsigned int *)(unsigned char *)(param_0 + 232) ^ 1;
}

namespace gt2k_menu {

inline Button *ButtonList::current() {
    return selection();
}

} // namespace gt2k_menu

inline unsigned long ButtonListLayoutDeferred::buttonListPageSpan(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 288);
}

inline unsigned long ButtonListLayoutDeferred::buttonListMaxVisible(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 292);
}

#endif
