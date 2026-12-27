#ifdef __GNUG__
#pragma implementation "button_list_layout_deferred.h"
#endif
#define GT3_TRANSITIVE_OWNER 1
#define GT3_EMIT_SMART_INDEX_VTABLE
#include "gt3/compiler.h"
#include "core/menu/menu_vtable_slots.h"
#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/menu/button_cell_type.h"
#include "core/menu/smart_index.h"
namespace gt2k_menu {
typedef char SmartIndexIntFirst[sizeof(SmartIndexT<int>)];
}
#include "core/menu/button_list_types.h"
#include "core/menu/button_list_input.h"
#include "core/menu/car_goods_button_list.h"
#include "core/menu/concurrent_button.h"
#include "core/menu/free_button.h"
#include "core/menu/multi_button.h"
#include "core/menu/page_resources.h"
#include "core/menu/page_resources_builder.h"
#include "core/menu/resource_group.h"
#include "core/menu/slider.h"
#include "core/system/virtual_slot.h"

int stringHasPrefix(const char *prefix, const char *text);
extern int menuControlSelectUpOrLeft(unsigned int input, unsigned long mask);
extern int menuControlSelectDownOrRight(unsigned int input, unsigned long mask);
void playMenuSe(int soundId);

extern "C" {
void setEnableTest__Q29gt2k_menu6ButtonPFPvi_iPv(void *btn, int (*fn)(void *, int), void *ctx);
}

#include "button_list_layout_deferred.h"

namespace gt2k_menu {

struct ButtonPageValue {
    const char *name;
    SliderSpec (*build)(int param);
};

struct ButtonPageLink {
    const char *name;
    MultiButtonSpec (*build)(int param);
};

struct ButtonEnableTestTable {
    int pad00;
    int (**tests)(void *, int);
    int count;
};

struct ButtonIter {
    pCell *cur;
    const pList *list;

    ButtonIter(const pList &l) {
        list = &l;
        cur = l.headLink();
    }
    void advance() {
        cur = cur ? cur->nextLink() : 0;
    }
    Button *next() {
        pCell *c = cur;
        advance();
        return static_cast<Button *>(c);
    }
};

struct LevelButtonEntry {
    Item base;
    pCell cell;
    unsigned char pad10c[0x118 - 0x10c];
    void *page;
    unsigned char pad11c[0x124 - 0x11c];
    float offset;
    unsigned char pad128[0x130 - 0x128];
    int selected;
    int pad134;
    int disabled;
    int pending;
};

struct LevelButtonTrigger {
    unsigned char pad00[322];
    unsigned short flags;
    int isSkipType() const { return (flags & 0xf) == 4; }
};

class ButtonListLevelView {
public:
    typedef void (*DecideCallback)(void *ctx, void *arg, int index, ButtonListLevelView *list, int mode);

    unsigned char objectData[0x1c];
    const VirtualSlot *vtable;
    MenuSpring posX, posY;
    float width, height;
    unsigned char listData[176 - 64];
    pList buttons;
    int horizontal;
    int wrap;
    unsigned char navPad[208 - 196];
    SmartIndexT<int> index;
    int active;
    unsigned char padEC[240 - 236];
    LevelButtonEntry *focusButton;
    float spacing;
    int scrollable;
    MenuSpring scrollX;
    MenuSpring scrollY;
    float scrollDist;
    DecideCallback onDecide;
    void *decideContext;

    LevelButtonEntry *selected() {
        const VirtualSlot &slot = vtable[9];
        return reinterpret_cast<LevelButtonEntry *(*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }

    void dispatchSelection(void *arg, int mode)
        __asm__("dispatchSelection__Q29gt2k_menu19LevelButtonListViewPvi");
};

void ButtonList::initIndex() {
    if (m_wrap == 0)
        m_index.setClamp(ClampIndex);
    else
        m_index.setClamp(WrapIndex);
    m_index.setRange(0, size());
    m_index.setValue(0);
}

Button *ButtonList::createSliderItem(const void *layout, const ButtonEntry *entry,
                                     float offset, int index) {
    PageValue *val = m_resources->findValue(reinterpret_cast<const char *>(layout));
    int param = m_resources->valuesParam();
    Button *btn = new Slider(this, m_horizontal, offset, m_resources,
                             reinterpret_cast<const char *>(entry), layout, m_scrollable, index,
                             param,
                             reinterpret_cast<ButtonPageValue *>(val)->build(param));
    btn->attachTo(this);
    return btn;
}

Button *ButtonList::createMultiItem(const void *layout, const ButtonEntry *entry,
                                    float offset, int index) {
    int bit4 = (entry->flags >> 4) & 1;
    int bit5 = (entry->flags >> 5) & 1;
    PageLink *link = m_resources->findLink(reinterpret_cast<const char *>(layout));
    int param = m_resources->linksParam();
    Button *btn = new MultiButton(this, m_horizontal, m_wrap, offset, m_resources,
                                  entry, layout, entry->extra,
                                  entry->count, bit4, bit5,
                                  m_scrollable, index, param,
                                  reinterpret_cast<ButtonPageLink *>(link)->build(param));
    btn->attachTo(this);
    return btn;
}

Button *ButtonList::createFreeItem(const void *layout, const ButtonEntry *entry,
                                   float offset, int index) {
    int bit4 = (entry->flags >> 4) & 1;
    int bit5 = (entry->flags >> 5) & 1;
    Button *btn = new FreeButton(this, m_horizontal, m_wrap, offset, m_resources,
                                 entry, layout, entry->extra,
                                 entry->count, bit4, bit5,
                                 m_scrollable, index);
    btn->attachTo(this);
    return btn;
}

Button *ButtonList::createConcurrentItem(const void *layout, const ButtonEntry *entry,
                                         float offset, int index) {
    int bit4 = (entry->flags >> 4) & 1;
    int bit5 = (entry->flags >> 5) & 1;
    Button *btn = new ConcurrentButton(this, m_horizontal, m_wrap, offset, m_resources,
                                       entry, layout, entry->extra,
                                       entry->count, bit4, bit5,
                                       m_scrollable, index);
    btn->attachTo(this);
    m_lastCreatedButton = btn;
    return btn;
}

Button *ButtonList::createListButton(const void *layout, const char *name, float offset, int index) {
    Button *btn = new Button(this, m_horizontal, offset, m_resources, name,
                             reinterpret_cast<const char *>(layout), m_scrollable, index);
    btn->attachTo(this);
    return btn;
}

void initButtonListItems(void *raw, int names, int count, int layouts) {
    ButtonList *list = static_cast<ButtonList *>(raw);
    const ButtonEntry **entries = reinterpret_cast<const ButtonEntry **>(names);
    const ButtonListLayout *items = reinterpret_cast<const ButtonListLayout *>(layouts);
    float offset = 0.0f;
    for (int i = 0; i < count; ++i) {
        const ButtonListLayout *layout;
        if (items)
            layout = &items[i];
        else
            layout = static_cast<ButtonListLayout *>(list->m_resources->findItem(entries[i]->name));
        if (!layout)
            continue;
        offset += (!list->m_horizontal ? layout->h : layout->w) * 0.5f;
        const char *name = reinterpret_cast<const char *>(layout);
        Button *button;
        if (stringHasPrefix("slider", name))
            button = list->createSliderItem(layout, entries[i], offset, i);
        else if (stringHasPrefix("multi", name) && entries[i]->isGroup() && entries[i]->count > 0)
            button = list->createMultiItem(layout, entries[i], offset, i);
        else if (stringHasPrefix("free", name) && entries[i]->isGroup() && entries[i]->count > 0)
            button = list->createFreeItem(layout, entries[i], offset, i);
        else if (stringHasPrefix("concurrent", name) && entries[i]->isGroup() && entries[i]->count > 0)
            button = list->createConcurrentItem(layout, entries[i], offset, i);
        else
            button = list->createListButton(layout, entries[i]->name, offset, i);
        button->setVisible(0);
        list->pushBack(button);
        offset += (!list->m_horizontal ? layout->h : layout->w) * 0.5f;
        offset += list->m_spacing;
    }
}

void ButtonList::initDecorations() {
    const void *focusData = m_resources->groupItem("focus", 0);
    if (focusData != 0) {
        m_focusItem = new Item(focusData, m_resources);
    }
    const void *disableData = m_resources->groupItem("disable", 0);
    if (disableData != 0) {
        m_disableItem = new Item(disableData, m_resources);
    }
}

ButtonList::ButtonList(int horizontal, int wrap, int resources,
                       float x, float y, float width, float height,
                       const char **names, int count, float spacing,
                       bool scrollable, int start, int flags)
    : m_horizontal(MenuFlag(horizontal)), m_wrap(MenuFlag(wrap)),
      m_resources(reinterpret_cast<PageResources *>(resources)),
      m_focusGroup(0), m_disableGroup(0), m_hidesSelection(false), m_animatesSelection(true), m_lastCreatedButton(0),
      m_spacing(spacing), m_scrollable(scrollable), m_scrollDist(0),
      m_bindArg(0), m_bindTarget(0), m_focusItem(0), m_disableItem(0) {
    m_posX.setPosition(x);
    m_posY.setPosition(y);
    m_scaleX = width;
    m_scaleY = height;
    initButtonListItems(this, reinterpret_cast<int>(names), count, flags);
    initIndex();
    m_index.setValue(start);
    initDecorations();
}

ButtonList::ButtonList(int horizontal, int wrap, int resources)
    : m_horizontal(MenuFlag(horizontal)), m_wrap(MenuFlag(wrap)),
      m_resources(reinterpret_cast<PageResources *>(resources)),
      m_focusGroup(0), m_disableGroup(0), m_hidesSelection(false), m_animatesSelection(true), m_lastCreatedButton(0),
      m_spacing(4.0f), m_scrollable(true), m_scrollDist(0),
      m_bindArg(0), m_bindTarget(0), m_focusItem(0), m_disableItem(0) {
    initDecorations();
}

ButtonList::~ButtonList() {
    ButtonIter it(*this);
    while (Button *btn = it.next()) {
        remove(btn);
    }
    if (m_focusItem) {
        Item *c = m_focusItem;
        m_focusItem = 0;
        delete c;
    }
    if (m_disableItem) {
        Item *c = m_disableItem;
        m_disableItem = 0;
        delete c;
    }
}

void ButtonList::setFocusGroup(Object *parent, const char *name) {
    ResourceGroup *group = m_resources->findGroup(name);
    Transitive *old = m_focusGroup;
    if (group) {
        m_focusGroup = new Transitive();
        for (int i = 0; i < group->childCount; i++) {
            Item *item = reinterpret_cast<PageResourcesBuilder *>(m_resources)->createItem(
                reinterpret_cast<int>(group->children[i]), reinterpret_cast<int>(m_focusGroup), 0);
            if (item) {
                item->attachTo(m_focusGroup);
            }
        }
        for (int i = 0; i < group->itemCount; i++) {
            Item *item = reinterpret_cast<PageResourcesBuilder *>(m_resources)->createFromNode(
                reinterpret_cast<const PmbNamedNode *>(group->items[i]), reinterpret_cast<int>(m_focusGroup), 0);
            if (item) {
                item->attachTo(m_focusGroup);
            }
        }
        m_focusGroup->attachTo(parent);
    } else {
        m_focusGroup = 0;
    }
    if (old) {
        old->broadcastEvent(0);
    }
}

void ButtonList::setDisableGroup(Object *parent, const char *name) {
    ResourceGroup *group = m_resources->findGroup(name);
    Transitive *old = m_disableGroup;
    if (group) {
        m_disableGroup = new Transitive();
        for (int i = 0; i < group->childCount; i++) {
            Item *item = reinterpret_cast<PageResourcesBuilder *>(m_resources)->createItem(
                reinterpret_cast<int>(group->children[i]), reinterpret_cast<int>(m_disableGroup), m_disableGroup);
            if (item) {
                item->attachTo(m_disableGroup);
            }
        }
        for (int i = 0; i < group->itemCount; i++) {
            Item *item = reinterpret_cast<PageResourcesBuilder *>(m_resources)->createFromNode(
                reinterpret_cast<const PmbNamedNode *>(group->items[i]), reinterpret_cast<int>(m_disableGroup), m_disableGroup);
            if (item) {
                item->attachTo(m_disableGroup);
            }
        }
        reinterpret_cast<PageTransitionState *>(m_resources)->enterTransition(m_disableGroup);
        m_disableGroup->attachTo(parent);
    } else {
        m_disableGroup = 0;
    }
    if (old) {
        reinterpret_cast<PageTransitionState *>(m_resources)->exitTransition(old);
    }
}

void setButtonListEnableTests(ButtonList *list, const ButtonEnableTestTable *table, void *ctx) {
    if (!table) {
        return;
    }
    int count = table->count;
    int idx = 0;
    ButtonIter it(*list);
    Button *btn;
    while ((btn = it.next()) != 0) {
        if (idx >= count) {
            setEnableTest__Q29gt2k_menu6ButtonPFPvi_iPv(btn, table->tests[count - 1], ctx);
        } else {
            setEnableTest__Q29gt2k_menu6ButtonPFPvi_iPv(btn, table->tests[idx], ctx);
        }
        ++idx;
    }
}

void ButtonList::bind(void *target, void *arg) {
    m_bindTarget = target;
    m_bindArg = arg;
    ButtonIter it(*this);
    while (Button *button = it.next())
        button->bind(target, arg);
}

void ButtonList::refresh() {
    int index = 0;
    ButtonIter it(*this);
    Button *btn;
    while ((btn = it.next()) != 0) {
        if (index == m_index.rawValue() && !m_hidesSelection) {
            btn->setSelected(1);
        } else {
            btn->setSelected(0);
        }
        index++;
    }
}

void ButtonList::resetScroll() {
    refresh();
    float pos = scrollOffsetForCenter();
    if (!m_horizontal) {
        m_scrollY.setPosition(pos);
    } else {
        m_scrollX.setPosition(pos);
    }
}

void ButtonList::showSelection() {
    m_hidesSelection = false;
    refresh();
}

void ButtonList::hideSelection() {
    m_hidesSelection = true;
    refresh();
}

void ButtonList::selectByName(const char *name) {
    if (!name)
        return;
    ButtonIter it(*this);
    int i = 0;
    while (Button *btn = it.next()) {
        if (garageNamesMatch(reinterpret_cast<const char *>(btn->m_data) + 0x100, name)) {
            m_index.setValue(i);
            refresh();
            return;
        }
        ++i;
    }
}

void ButtonList::selectIndexAndRefresh(int value) {
    m_index.setValue(value);
    refresh();
}

void ButtonList::selectAtOffset(float pos) {
    ButtonIter it(*this);
    if (m_scrollable) {
        float acc = 0.0f;
        int i = 0;
        while (Button *btn = it.next()) {
            float dim;
            if (!m_horizontal)
                dim = btn->m_scaleY;
            else
                dim = btn->m_scaleX;
            acc += dim;
            acc += m_spacing;
            if (pos < acc) {
                m_index.setValue(i);
                break;
            }
            ++i;
        }
        if (i == size()) {
            m_index.setValue(i - 1);
        }
    } else {
        m_index.setValue(0);
    }
}

float ButtonList::centerScrollOffset() {
    Button *sel = selection();
    if (m_scrollable) {
        if (!m_horizontal) {
            float base = heightBeforeSelected();
            return sel ? base + sel->m_scaleY * 0.5f : base;
        } else {
            float base = widthBeforeSelected();
            return sel ? base + sel->m_scaleX * 0.5f : base;
        }
    }
    if (sel) {
        if (!m_horizontal)
            return sel->m_posY.position;
        else
            return sel->m_posX.position;
    }
    return 0.0f;
}

float ButtonList::scrollDelta() {
    float origin = 0.0f;
    if (!m_horizontal) {
        return m_scrollY.position - (m_posY.position - m_scaleY * 0.5f) - origin;
    }
    return m_scrollX.position - (m_posX.position - m_scaleX * 0.5f) - origin;
}

Button *ButtonList::selection() const {
    if (m_hidesSelection)
        return 0;
    ButtonIter it(*this);
    int i = 0;
    while (Button *btn = it.next()) {
        if (i == m_index.rawValue())
            return btn;
        ++i;
    }
    return 0;
}

const void *ButtonList::selectedPage() {
    Button *sel = selection();
    if (sel)
        return sel->m_data;
    return 0;
}

} // namespace gt2k_menu

ee_u64 buttonListVirtualHead(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 208);
}

namespace gt2k_menu {

float ButtonList::totalWidth() {
    float sum = 0.0f;
    ButtonIter it(*this);
    while (Button *btn = it.next()) {
        sum += btn->m_scaleX;
    }
    return sum + m_spacing * (size() - 1);
}

float ButtonList::totalHeight() {
    float sum = 0.0f;
    ButtonIter it(*this);
    while (Button *btn = it.next()) {
        sum += btn->m_scaleY;
    }
    return sum + m_spacing * (size() - 1);
}

float ButtonList::widthBeforeSelected() {
    if (m_hidesSelection)
        return 0.0f;
    float sum = 0.0f;
    ButtonIter it(*this);
    while (Button *btn = it.next()) {
        if (btn->m_selected)
            break;
        sum += btn->m_scaleX;
        sum += m_spacing;
    }
    return sum;
}

float ButtonList::widthFromSelected() {
    ButtonIter it(*this);
    float sum = 0.0f;
    while (Button *btn = it.next()) {
        if (btn->m_selected)
            break;
    }
    while (Button *btn = it.next()) {
        sum += btn->m_scaleX;
        sum += m_spacing;
    }
    return sum;
}

float ButtonList::heightBeforeSelected() {
    if (m_hidesSelection)
        return 0.0f;
    float sum = 0.0f;
    ButtonIter it(*this);
    while (Button *btn = it.next()) {
        if (btn->m_selected)
            break;
        sum += btn->m_scaleY;
        sum += m_spacing;
    }
    return sum;
}

float ButtonList::heightFromSelected() {
    ButtonIter it(*this);
    float sum = 0.0f;
    while (Button *btn = it.next()) {
        if (btn->m_selected)
            break;
    }
    while (Button *btn = it.next()) {
        sum += btn->m_scaleY;
        sum += m_spacing;
    }
    return sum;
}

float ButtonList::scrollOffsetForCenter() {
    float totalDim;
    float before;
    float after;
    float viewDim;
    if (!m_horizontal) {
        viewDim = m_scaleY;
        totalDim = totalHeight();
        before = heightBeforeSelected();
        after = heightFromSelected();
    } else {
        viewDim = m_scaleX;
        totalDim = totalWidth();
        before = widthBeforeSelected();
        after = widthFromSelected();
    }
    float result;
    if (viewDim < totalDim) {
        if (before < viewDim * 0.5f) {
            result = 0.0f;
        } else if (after < viewDim * 0.5f) {
            result = viewDim - totalDim;
        } else {
            Button *sel = selection();
            float dim;
            if (sel) {
                dim = !m_horizontal ? sel->m_scaleY : sel->m_scaleX;
            } else {
                dim = 0.0f;
            }
            result = viewDim * 0.5f - (before + dim * 0.5f);
        }
    } else if (!m_horizontal) {
        result = 0.0f;
    } else {
        result = (viewDim - totalDim) * 0.5f;
    }
    return result - viewDim * 0.5f;
}

void ButtonList::onUpdate() {
    if (m_focusItem)
        m_focusItem->onUpdate();
    if (m_disableItem)
        m_disableItem->onUpdate();
    float target = scrollOffsetForCenter();
    MenuSpring *spring = m_horizontal ? &m_scrollX : &m_scrollY;
    if (reinterpret_cast<int *>(this)[224 / 4]) {
        spring->force = 0.0f;
        spring->velocity = 0.0f;
        spring->position = target;
    } else {
        spring->lerp(target, 0.3f);
    }
    if (m_scrollable) {
        double diff = target - spring->position;
        if (diff < 0.0)
            diff = -diff;
        m_scrollDist = static_cast<float>(diff);
    } else {
        m_scrollDist = 0.0f;
    }
}

void ButtonList::setItemsHidden(int visible) {
    ButtonIter it(*this);
    while (Button *btn = it.next()) {
        btn->setVisible(visible ^ 1);
    }
}

extern "C" void updateEntryBase(ButtonList *list, ButtonListInput *input) {
    if (!list->size())
        return;
    int navigate = 1;
    Button *button = list->m_lastCreatedButton;
    if (button) {
        navigate = button->onPad(input);
    } else if ((button = list->selection())) {
        navigate = button->onPad(input);
    }
    int moved = -1;
    if (navigate) {
        if (menuControlSelectUpOrLeft(reinterpret_cast<unsigned int>(input), static_cast<int>(list->m_horizontal)))
            moved = list->stepPrevScrolling();
        else if (menuControlSelectDownOrRight(reinterpret_cast<unsigned int>(input), static_cast<int>(list->m_horizontal)))
            moved = list->stepNextScrolling();
        else if (input->decide)
            list->decide();
    }
    if (moved == 1)
        playMenuSe(10);
}

static inline int moveIndex(SmartIndexT<int> &index, int amount) {
    return index.move(amount);
}

int ButtonList::stepPrevScrolling() {
    Button *cur = 0;
    int moved;
    do {
        if (cur && !cur->m_activeState)
            break;
        moved = moveIndex(m_index, -1);
        if (!moved)
            break;
        cur = selection();
    } while (cur);
    if (moved) {
        refresh();
    } else if (cur && cur->m_activeState) {
        moveIndex(m_index, 1);
    }
    return moved;
}

int ButtonList::stepNextScrolling() {
    Button *cur = 0;
    int moved;
    do {
        if (cur && !cur->m_activeState)
            break;
        moved = moveIndex(m_index, 1);
        if (!moved)
            break;
        cur = selection();
    } while (cur);
    if (moved) {
        refresh();
    } else if (cur && cur->m_activeState) {
        moveIndex(m_index, -1);
    }
    return moved;
}

void updateLevelBase(void *raw) {
    ButtonListLevelView *list = static_cast<ButtonListLevelView *>(raw);
    if (list->buttons.size() != 0) {
        LevelButtonEntry *btn = list->selected();
        list->dispatchSelection(btn->page, 1);
    }
}

void ButtonListLevelView::dispatchSelection(void *arg, int mode) {
    LevelButtonEntry *btn = selected();
    if (!btn) {
        return;
    }
    btn->pending = 1;
    LevelButtonTrigger *trig = static_cast<LevelButtonTrigger *>(arg);
    if (trig->isSkipType()) {
        return;
    }
    if (!reinterpret_cast<Button *>(btn)->isEnabled()) {
        ::playMenuSe(4);
        return;
    }
    if (onDecide) {
        onDecide(decideContext, arg, index.rawValue(), this, mode);
    }
}

void ButtonList::sortEntries(int (*compare)(const void *, const void *)) {
    if (!m_scrollable)
        return;
    sort(compare);
    float pos = 0.0f;
    Button *sel = 0;
    ButtonIter it(*this);
    while (Button *btn = it.next()) {
        pos += (!m_horizontal ? btn->m_scaleY : btn->m_scaleX) * 0.5f;
        btn->m_offset = pos;
        btn->positionInList();
        pos += (!m_horizontal ? btn->m_scaleY : btn->m_scaleX) * 0.5f;
        pos += m_spacing;
        if (btn->m_selected)
            sel = btn;
    }
    if (sel) {
        int selected = indexOf(sel);
        m_index.setValue(selected);
    }
    float target = scrollOffsetForCenter();
    if (!m_horizontal)
        m_scrollY.setPosition(target);
    else
        m_scrollX.setPosition(target);
}

} // namespace gt2k_menu

namespace gt2k_menu {
template List<Button>::~List();
}
