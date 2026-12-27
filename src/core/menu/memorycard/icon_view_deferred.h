#ifndef GT3_CORE_MENU_MEMORYCARD_ICON_VIEW_DEFERRED_H
#define GT3_CORE_MENU_MEMORYCARD_ICON_VIEW_DEFERRED_H

#ifdef __GNUG__
#pragma interface
#endif

namespace gt2k_menu {

struct McIconValue {
    int value;
    int getValue() const { return value; }
};

inline float IconView::scrollTarget() {
    MemorycardSlot *selected = slot;
    int pageSize = selected->getManager()->pageSize();
    float target = (selected->m_selection / pageSize) * stepY;
    float low = m_scaleY * 0.5f - insetY;
    MemorycardSlot *last = slot;
    int count = last->entryCount();
    int lastRow = (count - 1) / last->getManager()->pageSize();
    float halfHeight = m_scaleY * 0.5f;
    float high = lastRow * stepY - halfHeight + insetY;
    if (target > high) target = high;
    if (target < low) target = low;
    return target;
}

inline IconView *createIconView(MemorycardControl *control, unsigned resources, unsigned,
                                const IconGridItem *grid, int second) {
    void *data = ::findPageItemResourceTexture__FUiUi(resources, reinterpret_cast<unsigned>(grid));
    MemorycardScreen *screen = control->screen();
    IconView *view = new IconView(grid, reinterpret_cast<int>(data), screen, control,
                                  control->slots()->slot(second),
                                  reinterpret_cast<PageResources *>(resources));
    return view;
}

inline SingleIconView *createSingleIconView(MemorycardControl *control, unsigned resources, unsigned,
                                            unsigned id, int placement) {
    void *data = ::findPageItemResourceTexture__FUiUi(resources, id);
    SingleIconView *view = new SingleIconView(id, reinterpret_cast<int>(data), control,
                                              reinterpret_cast<PageResources *>(resources), placement);
    return view;
}

inline ProgressBar *createProgressBar(MemorycardControl *owner, unsigned resources, unsigned, unsigned id) {
    void *data = ::findPageItemResourceTexture__FUiUi(resources, id);
    ProgressBar *item = new ProgressBar(id, reinterpret_cast<int>(data), resources, owner);
    return item;
}

inline TitleView::TitleView(unsigned id, void *data, void *, unsigned resources, CardTitleControl *owner)
    : Item(id, reinterpret_cast<int>(data)), label(0, 0) {
    int mode = owner->mode == 12 ? 17 : owner->mode;
    reinterpret_cast<ItemState *>(&label)->setResourceByName(cardTitleResources[mode - 16],
        reinterpret_cast<const PageResources *>(resources));
    copyLabelLayout(&label, this);
}

struct TitleViewNewProxy {
    unsigned char storage[sizeof(TitleView)];
    static void *operator new(unsigned int size) __asm__("__nw__Q29gt2k_menu6ObjectUi");
    static void operator delete(void *ptr) __asm__("__dl__Q29gt2k_menu6ObjectPv");
    TitleViewNewProxy(unsigned, void *, void *, unsigned, CardTitleControl *)
        __asm__("__Q29gt2k_menu9TitleViewUiPvT2UiPQ29gt2k_menu16CardTitleControl");
};

inline TitleView *createTitleView(CardTitleControl *owner, unsigned resources, unsigned, unsigned id) {
    void *data = ::findPageItemResourceTexture__FUiUi(resources, id);
    void *panel = reinterpret_cast<char *>(owner) + 740;
    TitleView *title = reinterpret_cast<TitleView *>(new TitleViewNewProxy(id, data, panel, resources, owner));
    return title;
}

inline SlotTitle *createSlotTitle(CardTitleControl *owner, unsigned resources, unsigned, unsigned id, int second) {
    void *data = ::findPageItemResourceTexture__FUiUi(resources, id);
    SlotTitle *title = new SlotTitle(id, reinterpret_cast<int>(data), owner->slots + (!second ? 8 : 44));
    return title;
}

} // namespace gt2k_menu

#endif
