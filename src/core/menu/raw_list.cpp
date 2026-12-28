#ifdef __GNUG__
#pragma implementation "raw_list_types.h"
#endif
#define GT3_RAW_LIST_VTABLE_IMPL 1
#define RAW_LIST_OWNER 1
#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "gt3/compiler.h"
#include "core/menu/interrupt_lock.h"
#include <float.h>
#include "core/menu/list_bounds.h"
#include "core/menu/raw_animation.h"
#include "core/menu/raw_factory.h"
#include "core/system/virtual_slot.h"

extern void playMenuSe(int soundId);
extern "C" void setActiveFlag__Q29gt2k_menu15RawWindowActivei(void *win, int active);
extern "C" void setFocusTree__Q29gt2k_menu14RawWindowWave4i(void *win, int focus);

namespace gt2k_menu {

void ensureSelectedVisible(RawWindow *window);

RawListItem::RawListItem(const RawWindowParam *param) : RawWindow(param) {
    m_parentItem = 0;
    m_previous = 0;
    m_next = 0;
    m_fixedPosition = 0;
    m_fixedSize = 0;
    m_selectedImage = 0;
    m_itemState = 0;
}

RawListItem::~RawListItem() {}

void RawListItem::setFocus(int focus) {
    if (m_selectedImage && m_itemState && !focus)
        setImage(m_selectedImage, 0, 0);
    else
        RawWindow::setFocus(focus);
}

void RawListItem::setSelected(int selected) {
    if (selected != m_itemState) {
        m_itemState = selected;
        setFocus(m_focus);
    }
}

RawListItemFixed::RawListItemFixed(const RawWindowParam *param) : RawListItem(param) {
    m_fixedPosition = 1;
    m_fixedSize = 1;
}

RawListItemFixed::~RawListItemFixed() {}

RawList::RawList(const RawWindowParam *param) : RawListItem(param) {
    m_listState = 0;
    m_first = 0;
    m_last = 0;
    m_selected = 0;
    m_count = 0;
    m_layout[0] = 0.0f;
    m_layout[1] = 0.0f;
    m_viewport = 0;
    m_centerSelection = 0;
    m_startInset = 0.0f;
    m_leadingMargin = 0.0f;
    m_endInset = 0.0f;
    m_trailingMargin = 0.0f;
    m_vertical = 1;
    m_wrap = 0;
    m_transfer = 1;
    m_enabled = 1;
    m_windowFlag = 0;
    m_itemFlag = 0;
}

RawList::~RawList() {}

struct RawListFocusView {
    Object *prev;
    Object *next;
    Object *child;
    unsigned char linksTail[0x1c - 0x0c];
    const VirtualSlot *vtbl;
    unsigned char windowState[0x204 - 0x20];
    Object *notifyTarget;
    unsigned char listLinks[0x210 - 0x208];
    RawWindow *selected;
};

} // namespace gt2k_menu

void updateListAnimation(unsigned int listAddr, ee_u64, ee_u64) {
    gt2k_menu::RawAnimation *animation = reinterpret_cast<gt2k_menu::RawAnimation *>(
        reinterpret_cast<gt2k_menu::RawListFocusView *>(listAddr)->notifyTarget);
    if (animation != 0) {
        animation->update();
    }
    return;
}

namespace gt2k_menu {

class RawListFocus {
    unsigned char m_base[sizeof(RawList)];

public:
    void setActive(int active);
    void updateFocus(int focus);
    void appendChild(RawWindow *child);
};

static inline Object *objNext(void *o) {
    return reinterpret_cast<RawListFocusView *>(o)->next;
}
static inline Object *objChild(void *o) {
    return reinterpret_cast<RawListFocusView *>(o)->child;
}
static inline RawListFocusView *listView(void *p) {
    return reinterpret_cast<RawListFocusView *>(p);
}
static inline RawWindow *toRawWindow(Object *o) {
    return o ? dynamic_cast<RawWindow *>(o) : 0;
}

void RawListFocus::appendChild(RawWindow *child) {
    RawListItem *item = dynamic_cast<RawListItem *>(child);
    if (item) {
        reinterpret_cast<RawList *>(this)->append(item, 0);
    }
}

struct RawListNotifyView {
    unsigned char objectPrefix[0x1c];
    const VirtualSlot *vtbl;
    unsigned char windowPrefix[0x1f8 - 0x20];
    int pendingFlag;
    unsigned char listPrefix[0x238 - 0x1fc];
    int horizontal;
};

static inline RawWindow *callSlot(RawWindow *win, int index) {
    typedef RawWindow *(*SlotFn)(RawWindow *);
    const VirtualSlot &slot = reinterpret_cast<RawListNotifyView *>(win)->vtbl[index];
    return reinterpret_cast<SlotFn>(slot.function)(
        reinterpret_cast<RawWindow *>(reinterpret_cast<unsigned char *>(win) + slot.adjust));
}

int notifyLoggerList(RawWindow *list, RawWindow *src, int event, int arg) {
    if (src == list) {
        RawListNotifyView *view = reinterpret_cast<RawListNotifyView *>(src);
        int handled = 0;
        RawWindow *target = 0;
        view->pendingFlag = 0;
        switch (event) {
        case 3:
            if (view->horizontal) {
                target = callSlot(src, 27);
                handled = 1;
            }
            break;
        case 4:
            if (view->horizontal) {
                target = callSlot(src, 28);
                handled = 1;
            }
            break;
        case 5:
            if (!view->horizontal) {
                target = callSlot(src, 27);
                handled = 1;
            }
            break;
        case 6:
            if (!view->horizontal) {
                target = callSlot(src, 28);
                handled = 1;
            }
            break;
        }
        if (handled) {
            if (target) {
                playMenuSe(3);
                ensureSelectedVisible(list);
            } else {
                playMenuSe(4);
            }
            return 0;
        }
    }
    return list->RawWindow::onNotify(src, event, arg);
}

void RawListFocus::setActive(int active) {
    setActiveFlag__Q29gt2k_menu15RawWindowActivei(this, active);
    typedef void (*SetActiveFn)(RawListFocus *, int);
    const VirtualSlot &slot = listView(this)->vtbl[25];
    reinterpret_cast<SetActiveFn>(slot.function)(
        reinterpret_cast<RawListFocus *>(reinterpret_cast<unsigned char *>(this) + slot.adjust), active);
}

void RawListFocus::updateFocus(int focus) {
    setFocusTree__Q29gt2k_menu14RawWindowWave4i(this, focus);
    RawWindow *child = toRawWindow(objChild(this));
    if (child) {
        do {
            if (!dynamic_cast<RawListItem *>(child)) {
                typedef void (*SetFocusFn)(RawWindow *, int);
                const VirtualSlot &slot = listView(child)->vtbl[21];
                reinterpret_cast<SetFocusFn>(slot.function)(
                    reinterpret_cast<RawWindow *>(reinterpret_cast<unsigned char *>(child) + slot.adjust), focus);
            }
            child = toRawWindow(objNext(child));
        } while (child);
    }
    RawWindow *selected = listView(this)->selected;
    if (selected) {
        typedef void (*SetFocusFn)(RawWindow *, int);
        const VirtualSlot &slot = listView(selected)->vtbl[21];
        reinterpret_cast<SetFocusFn>(slot.function)(
            reinterpret_cast<RawWindow *>(reinterpret_cast<unsigned char *>(selected) + slot.adjust), focus);
    }
    Object *notify = listView(this)->notifyTarget;
    if (notify) {
        typedef void (*NotifyFn)(Object *, RawWindow *);
        const VirtualSlot &slot = reinterpret_cast<RawListFocusView *>(notify)->vtbl[6];
        reinterpret_cast<NotifyFn>(slot.function)(
            reinterpret_cast<Object *>(reinterpret_cast<unsigned char *>(notify) + slot.adjust), selected);
    }
}

void RawList::onRawSlot24(int state) {
    if (m_selected)
        m_selected->onRawSlot15(m_enabled ? state : 0);
}

void RawList::onRawSlot25(int value) {
    m_enabled = value;
    onRawSlot24(m_windowState);
}

int RawList::selectPrev() {
    if (!m_selected) {
        return 0;
    }
    RawListItem *item = m_selected->m_previous;
    m_itemFlag = -1;
    if (!item) {
        if (!m_wrap) {
            m_itemFlag = 0;
            return 0;
        }
        item = m_last;
        m_itemFlag = 1;
    }
    return selectItem(item);
}

int RawList::selectNext() {
    if (!m_selected) {
        return 0;
    }
    RawListItem *item = m_selected->m_next;
    m_itemFlag = 1;
    if (!item) {
        if (!m_wrap) {
            m_itemFlag = 0;
            return 0;
        }
        item = m_first;
        m_itemFlag = -1;
    }
    return selectItem(item);
}

// Selection notifications use a void slot followed by nested-list transfer.
struct ScrollingList {
    unsigned char base[sizeof(RawListItem)];
    int state;
    RawListItem *first, *last, *m_selected;
    int count;
    float layout[8];
    int vertical, wrap, transfer;
    enum { slotSelectItemAndNotify = 30, slotTransferSelection = 31 };
    void selectItemAndNotify(RawListItem *item) {
        const VirtualSlot *slot = *reinterpret_cast<const VirtualSlot *const *>(
            reinterpret_cast<const char *>(this) + 0x1c);
        typedef void (*Fn)(void *, RawListItem *);
        reinterpret_cast<Fn>(slot[slotSelectItemAndNotify].function)(
            reinterpret_cast<char *>(this) + slot[slotSelectItemAndNotify].adjust, item);
    }
    void transferSelection(RawList *from, RawList *to) {
        const VirtualSlot *slot = *reinterpret_cast<const VirtualSlot *const *>(
            reinterpret_cast<const char *>(this) + 0x1c);
        typedef void (*Fn)(void *, RawList *, RawList *);
        reinterpret_cast<Fn>(slot[slotTransferSelection].function)(
            reinterpret_cast<char *>(this) + slot[slotTransferSelection].adjust, from, to);
    }
    RawListItem *selected() const { return m_selected; }
    int transferEnabled() const { return transfer; }
};

extern "C" int selectListItem(ScrollingList *list, RawListItem *item) {
    RawWindow *previous = list->selected();
    RawWindow *next = item;
    if (previous && next) {
        if (list->transferEnabled()) {
            RawList *from = dynamic_cast<RawList *>(previous);
            RawList *to = dynamic_cast<RawList *>(next);
            if (from && to)
                list->transferSelection(from, to);
        }
        int state = previous->windowState();
        previous->onRawSlot15(0);
        next->onRawSlot15(state);
    }
    list->selectItemAndNotify(item);
    return 1;
}

} // namespace gt2k_menu

void setRawListFocusMode(unsigned int listAddr, unsigned int selectedItem) {
    reinterpret_cast<gt2k_menu::RawListFocusView *>(listAddr)->selected =
        reinterpret_cast<gt2k_menu::RawWindow *>(selectedItem);
    return;
}

namespace gt2k_menu {

void ensureSelectedVisible(RawWindow *window) {
    RawList *list = static_cast<RawList *>(window);
    RawListItem *selected = list->m_selected;
    if (!selected || !list->m_viewport)
        return;
    if (!list->m_vertical) {
        float start = list->getGlobalLeft();
        float end = start + list->m_scaleX;
        float item = selected->getGlobalLeft();
        float size = selected->m_scaleX;
        float itemEnd = item + size;
        float view = list->m_viewport->getGlobalLeft();
        float extent = list->m_viewport->m_scaleX;
        float viewEnd = view + extent;
        float leading = item - view;
        float trailing = viewEnd - itemEnd;
        float upper = listMax(0.0f, view - start + list->m_startInset);
        float lower = listMax(0.0f, end - viewEnd + list->m_endInset);
        float center = list->m_centerSelection ? (extent - size) * 0.5f : 0.0f;
        if (list->m_itemFlag < 0)
            leading -= center + list->m_leadingMargin;
        else if (list->m_itemFlag > 0)
            trailing -= center + list->m_trailingMargin;
        leading = listMin(0.0f, leading);
        trailing = listMin(0.0f, trailing);
        float delta = clampListPosition(trailing - leading, -lower, upper);
        list->m_animation->start(list->getLocalLeft() + delta, list->getLocalTop());
    } else {
        float start = list->getGlobalTop();
        float end = start + list->m_scaleY;
        float item = selected->getGlobalTop();
        float size = selected->m_scaleY;
        float itemEnd = item + size;
        float view = list->m_viewport->getGlobalTop();
        float extent = list->m_viewport->m_scaleY;
        float viewEnd = view + extent;
        float leading = item - view;
        float trailing = viewEnd - itemEnd;
        float upper = listMax(0.0f, view - start + list->m_startInset);
        float lower = listMax(0.0f, end - viewEnd + list->m_endInset);
        float center = list->m_centerSelection ? (extent - size) * 0.5f : 0.0f;
        if (list->m_itemFlag < 0)
            leading -= center + list->m_leadingMargin;
        else if (list->m_itemFlag > 0)
            trailing -= center + list->m_trailingMargin;
        leading = listMin(0.0f, leading);
        trailing = listMin(0.0f, trailing);
        float delta = clampListPosition(trailing - leading, -lower, upper);
        list->m_animation->start(list->getLocalLeft(), list->getLocalTop() + delta);
    }
}

} // namespace gt2k_menu

extern "C" void moveListItem(void *, gt2k_menu::RawList *src, gt2k_menu::RawList *dst) {
    dst->selectAt(src->indexOf(0));
}

namespace gt2k_menu {

void RawList::selectAt(int index) {
    if (m_selected)
        m_selected->onRawSlot15(0);
    selectItemAndNotify(at(index));
    if (m_selected)
        m_selected->onRawSlot15(m_windowState);
}

void RawList::scrollTo(int index) {
    int direction = index - indexOf(0);
    m_itemFlag = 0;
    if (direction < 0) {
        m_itemFlag = -1;
    }
    if (direction > 0) {
        m_itemFlag = 1;
    }
    selectItem(at(index));
    ensureSelectedVisible(this);
}

int RawList::indexOf(RawListItem *item) const {
    if (!item)
        item = m_selected;
    int index = 0;
    for (RawListItem *p = m_first; p; p = p->m_next, ++index)
        if (item == p)
            return index;
    return -1;
}

RawListItem *RawList::at(int index) const {
    if (index < 0)
        return m_selected;
    if (index >= m_count)
        return 0;
    RawListItem *item = m_first;
    while (index && item) {
        item = item->m_next;
        --index;
    }
    return item;
}

void RawList::setVertical(int vertical, int update) {
    m_vertical = vertical;
    if (update)
        layout();
}

void RawList::append(RawListItem *item, int update) {
    insert(item, m_count, update);
}

void RawList::insert(RawListItem *item, int index, int update) {
    item->setAnchor(this);
    RawListItem *selected = m_selected;
    int enabled = disableInterrupts();
    RawListItem *previous, *next;
    if (!m_count) {
        previous = next = 0;
    } else if (index < m_count) {
        next = at(index);
        previous = next->m_previous;
    } else {
        previous = at(m_count - 1);
        next = previous->m_next;
    }
    if (!previous)
        m_first = item;
    else
        previous->m_next = item;
    item->m_previous = previous;
    item->m_next = next;
    if (!next)
        m_last = item;
    else
        next->m_previous = item;
    ++m_count;
    item->m_parentItem = this;
    m_selected = 0;
    if (!selected)
        selected = m_first;
    if (enabled)
        EI();
    reinterpret_cast<ScrollingList *>(this)->selectItemAndNotify(selected);
    if (update)
        layout();
}

void RawList::remove(RawListItem *item, int update) {
    RawListItem *selected = m_selected;
    int enabled = disableInterrupts();
    RawListItem *previous = item->m_previous;
    RawListItem *next = item->m_next;
    if (!previous)
        m_first = next;
    else
        previous->m_next = next;
    if (!next)
        m_last = previous;
    else
        next->m_previous = previous;
    item->m_previous = 0;
    item->m_next = 0;
    --m_count;
    item->m_parentItem = 0;
    m_selected = 0;
    if (item == selected)
        selected = next ? next : previous;
    if (enabled)
        EI();
    reinterpret_cast<ScrollingList *>(this)->selectItemAndNotify(selected);
    if (update)
        layout();
}

void RawList::layout() {
    float left = FLT_MAX, top = FLT_MAX, right = -FLT_MAX, bottom = -FLT_MAX;
    int resize = 0;
    float x = 0.0f, y = 0.0f;
    if (!m_vertical)
        x = m_layout[0];
    else
        y = m_layout[0];
    for (RawListItem *item = m_first; item; item = item->m_next) {
        resize = m_fixedSize;
        resize ^= 1;
        RawWindow *window = item;
        RawList *child = window ? dynamic_cast<RawList *>(window) : 0;
        if (child)
            child->layout();
        float px = x, py = y;
        float w = item->m_scaleX, h = item->m_scaleY;
        if (!item->m_fixedPosition) {
            item->setLocalLeft(px);
            item->setLocalTop(py);
        } else {
            px = item->getLocalLeft();
            py = item->getLocalTop();
        }
        if (!m_vertical)
            x = px + w + m_layout[1];
        else
            y = py + h + m_layout[1];
        if (px < left) left = px;
        if (py < top) top = py;
        if (px + w > right) right = px + w;
        if (py + h > bottom) bottom = py + h;
    }
    if (resize) {
        setWidthKeepLeft(right - left);
        setHeightKeepTop(bottom - top);
    }
}

RawListFixed::RawListFixed(const RawWindowParam *param) : RawList(param) {}
RawListFixed::~RawListFixed() {}

RawListH::RawListH(const RawWindowParam *param) : RawList(param) {
    m_vertical = 0;
}
RawListH::~RawListH() {}

RawListHFixed::RawListHFixed(const RawWindowParam *param) : RawListH(param) {
    m_fixedPosition = 1;
    m_fixedSize = 1;
}
RawListHFixed::~RawListHFixed() {}

RawListHPos::RawListHPos(const RawWindowParam *param) : RawListH(param) {
    m_fixedPosition = 1;
}
RawListHPos::~RawListHPos() {}

RawListHSize::RawListHSize(const RawWindowParam *param) : RawListH(param) {
    m_fixedSize = 1;
}
RawListHSize::~RawListHSize() {}

RawListV::RawListV(const RawWindowParam *param) : RawList(param) {}
RawListV::~RawListV() {}

RawListVFixed::RawListVFixed(const RawWindowParam *param) : RawListV(param) {
    m_fixedPosition = 1;
    m_fixedSize = 1;
}
RawListVFixed::~RawListVFixed() {}

RawListVPos::RawListVPos(const RawWindowParam *param) : RawListV(param) {
    m_fixedPosition = 1;
}
RawListVPos::~RawListVPos() {}

RawListVSize::RawListVSize(const RawWindowParam *param) : RawListV(param) {
    m_fixedSize = 1;
}
RawListVSize::~RawListVSize() {}

float listMax(float a, float b) {
    return a > b ? a : b;
}

float listMin(float a, float b) {
    return a < b ? a : b;
}

float clampListPosition(float position, float lower, float upper) {
    return listMax(listMin(position, upper), lower);
}

} // namespace gt2k_menu
