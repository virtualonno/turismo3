#include "gt3/edition.h"
#include "core/menu/rtti_base_desc.h"
#include "core/system/heap_operations.h"
#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/memorycard_file_list_type.h"
#include "core/menu/memorycard_manager_base_type.h"
#include "core/garage/garage_car_list.h"
#include "core/menu/memorycard_control_type.h"
#include "core/menu/memorycard/layer.h"
#include "gt3/compiler.h"
#include "core/menu/object.h"
#include "core/system/video_mode.h"
#include "core/system/virtual_slot.h"
#include <string.h>
#include "core/menu/page_resources.h"
#include "core/menu/menu_command.h"
#include "core/menu/memorycard/action_state.h"
#include "core/menu/memorycard/menu_slots.h"

namespace gt2k_menu {
extern template class List<MemorycardMenuItem>;
}

struct PdiAllocHeap;
PdiAllocHeap *currentMenuHeapAddress();

gt2k_menu::Object *findNamedPageItem(void *res, const char *name, int index);


extern "C" {
void slot___tfQ29gt2k_menu23MemorycardLayerMenuItem() __asm__("__tfQ29gt2k_menu23MemorycardLayerMenuItem");
void slot_destroyMcMenuItemBase__9gt2k_menuPvi() __asm__("destroyMcMenuItemBase__9gt2k_menuPvi");
void slot___tfQ29gt2k_menu19MemorycardLayerMenu() __asm__("__tfQ29gt2k_menu19MemorycardLayerMenu");
void slot_destroyLayerMenu() __asm__("_$_Q29gt2k_menu19MemorycardLayerMenu");
void slot___tfQ29gt2k_menu22MemorycardMenuItemItem() __asm__("__tfQ29gt2k_menu22MemorycardMenuItemItem");
void slot_destroyMemorycardMenuItemItem() __asm__("destroyMemorycardMenuItemItem");
void slot_update__Q29gt2k_menu22MemorycardMenuItemItemPQ29gt2k_menu17MemorycardControl() __asm__("update__Q29gt2k_menu22MemorycardMenuItemItemPQ29gt2k_menu17MemorycardControl");
void slot_updateActionImages() __asm__("updateActionImages");
void slot___tfQ29gt2k_menu14MemorycardMenu() __asm__("__tfQ29gt2k_menu14MemorycardMenu");
void slot_destroyCardMenu() __asm__("_$_Q29gt2k_menu14MemorycardMenu");
void slot_enter__Q29gt2k_menu14MemorycardMenuPQ29gt2k_menu17MemorycardControli() __asm__("enter__Q29gt2k_menu14MemorycardMenuPQ29gt2k_menu17MemorycardControli");
void slot___tfQ29gt2k_menut4List1ZQ29gt2k_menu18MemorycardMenuItem() __asm__("__tfQ29gt2k_menut4List1ZQ29gt2k_menu18MemorycardMenuItem");
void slot_destroyMenuItemList() __asm__("destroyMenuItemList");
void slot___tfQ29gt2k_menu18MemorycardMenuItem() __asm__("__tfQ29gt2k_menu18MemorycardMenuItem");
void slot_destroyMemorycardMenuItem() __asm__("destroyMemorycardMenuItem");
void slot_enter__Q29gt2k_menu18MemorycardMenuItemPQ29gt2k_menu17MemorycardControli() __asm__("enter__Q29gt2k_menu18MemorycardMenuItemPQ29gt2k_menu17MemorycardControli");
void slot_leave__Q29gt2k_menu18MemorycardMenuItemPQ29gt2k_menu17MemorycardControli() __asm__("leave__Q29gt2k_menu18MemorycardMenuItemPQ29gt2k_menu17MemorycardControli");
void slot___tfQ29gt2k_menut4Cell1ZQ29gt2k_menu18MemorycardMenuItem() __asm__("__tfQ29gt2k_menut4Cell1ZQ29gt2k_menu18MemorycardMenuItem");
void slot_destroyMenuItemCell() __asm__("_$_Q29gt2k_menut4Cell1ZQ29gt2k_menu18MemorycardMenuItem");

extern const VirtualSlot menuListTable[];
extern const VirtualSlot menuCellTable[];
extern const VirtualSlot itemListTable[] __asm__("_vt$Q29gt2k_menut4List1ZQ29gt2k_menu18MemorycardMenuItem");
extern const VirtualSlot memorycardMenuItemTable[] __asm__("_vt$Q29gt2k_menu18MemorycardMenuItem");
extern const VirtualSlot itemCellTable[] __asm__("_vt$Q29gt2k_menut4Cell1ZQ29gt2k_menu18MemorycardMenuItem");
extern const VirtualSlot layerMenuListTable[] __asm__("_vt$Q29gt2k_menu19MemorycardLayerMenu$Q29gt2k_menut4List1ZQ29gt2k_menu18MemorycardMenuItem");
extern const VirtualSlot memorycardLayerMenuTable[] __asm__("_vt$Q29gt2k_menu19MemorycardLayerMenu");
extern const VirtualSlot memorycardMenuItemItemTable[] __asm__("_vt$Q29gt2k_menu22MemorycardMenuItemItem");
}

extern const VirtualSlot MemorycardLayerMenuItemDispatch[];

extern "C" {

struct MemorycardActionItemLayout {
    unsigned char base[8];
    const void *vtable;
    unsigned char itemData[20];
    int actionState;
};

char * constructMenuItem(void *)
    __asm__("__Q29gt2k_menu22MemorycardMenuItemItemPQ29gt2k_menu13PageResourcesPQ29gt2k_menu6ObjectPCc");

void destroyCell(void *, int)
    __asm__("_$_Q29gt2k_menu5pCell");
void destroyList(void *, int)
    __asm__("_$_Q29gt2k_menu5pList");
void enter__Q29gt2k_menu14MemorycardMenuPQ29gt2k_menu17MemorycardControli(void *, void *, int);

} // extern "C"

namespace gt2k_menu {

void *initMcMenuA(void *size) {
    void *result = pdistdAllocatorAllocate(currentMenuHeapAddress(), (unsigned int)size, 16);
    if (!result)
        pdistdAllocatorDebug((PdiDebugHeap *)currentMenuHeapAddress());
    return result;
}

void invokeInitMcMenuA(void *size) {
    initMcMenuA(size);
}

void initMcMenuB(void *memory) {
    pdistdAllocatorFree(currentMenuHeapAddress(), memory);
}

void invokeInitMcMenuB(void *menu) {
    initMcMenuB(menu);
}

} // namespace gt2k_menu

extern "C" {

CardMenuLayout *constructCardMenu(CardMenuLayout *menuObj, int initialIndex, int allowCancel)
    __asm__("__Q29gt2k_menu14MemorycardMenuii");

CardMenuLayout *constructCardMenu(CardMenuLayout *menuObj, int initialIndex, int allowCancel)
{
    menuObj->item.dispatch = memorycardMenuItemTable;
    menuObj->item.links[1] = 0;
    menuObj->item.links[0] = 0;
    CellLayout *list = &menuObj->list;
    list->dispatch = itemListTable;
    list->links[0] = 0;
    menuObj->list.dispatch = menuListTable;
    menuObj->item.dispatch = menuCellTable;
    menuObj->initialIndex = initialIndex;
    menuObj->allowCancel = allowCancel;
    menuObj->active = 1;
    list->links[1] = 0;
    menuObj->current = 0;
    return menuObj;
}

void destroyCardMenu(CardMenuLayout *menuObj, int flags)
    __asm__("_$_Q29gt2k_menu14MemorycardMenu");

void destroyCardMenu(CardMenuLayout *menuObj, int flags)
{
    menuObj->list.dispatch = menuListTable;
    menuObj->item.dispatch = menuCellTable;
    CellLayout *list = &menuObj->list;
    list->dispatch = itemListTable;
    destroyList(list, 0);
    menuObj->item.dispatch = itemCellTable;
    destroyCell(menuObj, 0);
    if (flags & 1)
        initMcMenuB__9gt2k_menuPv(menuObj);
}

} // extern "C"

namespace gt2k_menu {

MemorycardMenuItem *MemorycardMenu::findNext(MemorycardControl *control, MemorycardMenuItem *item) {
    if (!item)
        return 0;
    while ((item = static_cast<MemorycardMenuItem *>(item->m_next))) {
        if (item->isSelectable(control))
            return item;
    }
    return 0;
}

MemorycardMenuItem *MemorycardMenu::findPrevious(MemorycardControl *control, MemorycardMenuItem *item) {
    if (!item)
        return 0;
    while ((item = static_cast<MemorycardMenuItem *>(item->m_prev))) {
        if (item->isSelectable(control))
            return item;
    }
    return 0;
}

void copyMcMenuState(int *menu) {
    menu[8] = menu[4];
}

struct MemorycardControlInput {
    unsigned char pad000[0xc8];
    int up;
    int down;
    int left;
    int right;
    unsigned char pad0d8[0xec - 0xd8];
    int cancel;
};

long MemorycardMenu::update(MemorycardControl *control) {
    MemorycardControlInput *input = reinterpret_cast<MemorycardControlInput *>(control);
    if (m_current) {
        long res = m_current->update(control);
        if (static_cast<int>(res) != 0) {
            m_active = 0;
            return res;
        }
    } else {
        if (m_head && static_cast<MemorycardMenuItem *>(m_head)->isSelectable(control)) {
            m_current = static_cast<MemorycardMenuItem *>(m_head);
        } else {
            m_current = findNext(control, static_cast<MemorycardMenuItem *>(m_head));
        }
    }
    m_active = 1;
    if (input->cancel && m_allowCancel) {
        return MenuResponse(2, 0).value;
    }
    MemorycardMenuItem *prev = m_current;
    if (prev) {
        if (m_initialIndex ? input->up : input->left) {
            MemorycardMenuItem *item = findPrevious(control, m_current);
            if (item) {
                m_current = item;
            }
        }
        if (m_initialIndex ? input->down : input->right) {
            MemorycardMenuItem *item = findNext(control, m_current);
            if (item) {
                m_current = item;
            }
        }
        if (!m_current->isSelectable(control)) {
            MemorycardMenuItem *item = findPrevious(control, m_current);
            if (item) {
                m_current = item;
            } else {
                m_current = findNext(control, m_current);
            }
        }
    }
    if (input->up || input->down || input->right || input->left) {
        if (prev != m_current) {
            playMenuSe(3);
        } else {
            playMenuSe(4);
        }
    }
    return MenuResponse(1, 0).value;
}

} // namespace gt2k_menu

struct MenuItemSlotState {
    unsigned char base[56];
    unsigned int value;
};

ee_u64 memorycardLayerMenuItemDefaultFlag(void) {
    return 1;
}

namespace gt2k_menu {

class MemorycardMenuIterator {
    MemorycardMenuItem *m_next;
    List<MemorycardMenuItem> *m_list;
public:
    MemorycardMenuIterator(List<MemorycardMenuItem> *list, pCell *head)
        : m_next(static_cast<MemorycardMenuItem *>(head)), m_list(list) {}

    MemorycardMenuIterator &operator++() {
        m_next = m_next ? static_cast<MemorycardMenuItem *>(m_next->m_next) : 0;
        return *this;
    }

    MemorycardMenuItem *next() {
        MemorycardMenuItem *item = m_next;
        ++*this;
        return item;
    }
};

void MemorycardMenu::enter(MemorycardControl *control, int selected) {
    MemorycardMenuIterator it(this, m_head);
    while (MemorycardMenuItem *item = it.next())
        item->enter(control, selected ? item == m_current : 0);
}

void MemorycardMenu::leave(MemorycardControl *control, int selected) {
    MemorycardMenuIterator it(this, m_head);
    while (MemorycardMenuItem *item = it.next())
        item->leave(control, selected ? item == m_current : 0);
}

class PageResources;

// The Cell<MemorycardMenuItem> base also owns the unwind path if either
// Item allocation throws before the menu item has finished construction.
struct MenuItemCell {
    void *next;
    void *prev;
    const void *dispatch;
    MenuItemCell() { prev = 0; next = 0; }
    ~MenuItemCell() {
        dispatch = itemCellTable;
        destroyCell(this, 0);
    }
};

struct MenuItemImages : MenuItemCell {
    Item *m_images[2];
    int m_selected;
    float m_phase;
    int m_animated;
    MenuItemImages(PageResources *res, Object *window, const char *name)
        __asm__("__Q29gt2k_menu22MemorycardMenuItemItemPQ29gt2k_menu13PageResourcesPQ29gt2k_menu6ObjectPCc");
};

MenuItemImages::MenuItemImages(PageResources *res, Object *window, const char *name) {
    dispatch = memorycardMenuItemItemTable;
    char selected[128];
    m_images[0] = new Item(name, res);
    strcpy(selected, name);
    strcat(selected, "_sel");
    m_images[1] = new Item(selected, res);
    for (int i = 0; i < 2; ++i) {
        m_phase = 0.0f;
        m_images[i]->m_visible = 0;
        m_images[i]->attachTo(window);
        m_images[i]->m_anchor = static_cast<Transitive *>(window);
        m_images[i]->m_anchorAxes = 3;
    }
    *reinterpret_cast<float *>(reinterpret_cast<char *>(m_images[1]) + 24) += 1.0f;
    m_animated = 1;
    m_selected = 0;
}

long MemorycardMenuItemItem::update(MemorycardControl *) {
    MenuResponse response(0, 0);
    return response.value;
}

} // namespace gt2k_menu

using gt2k_menu::Transitive;

static inline void setVisible(Transitive *image, bool visible) { image->m_visible = visible; }

static inline void setAlpha(Transitive *image, float alpha) {
    image->m_colors[0][3] = alpha;
    image->m_colors[1][3] = alpha;
    image->m_colors[2][3] = alpha;
    image->m_colors[3][3] = alpha;
}

// The plain image and the one drawn over it while the item is selected.
struct ActionImagePair {
    Transitive *images[2];
    Transitive *operator[](int index) { return images[index]; }
};

struct ActionItem {
    void *links[2];
    const VirtualSlot *vtable;
    void destroy() {
        const VirtualSlot &slot = vtable[1];
        reinterpret_cast<void (*)(void *, int)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, 3);
    }
    unsigned long poll(void *control) {
        const VirtualSlot &slot = vtable[4];
        return reinterpret_cast<unsigned long (*)(void *, void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, control);
    }
    void update(void *context, bool selected) {
        const VirtualSlot &slot = vtable[6];
        reinterpret_cast<void (*)(void *, void *, bool)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, context, selected);
    }
    unsigned long pollSelf(void *control) {
        const VirtualSlot &slot = vtable[9];
        return reinterpret_cast<unsigned long (*)(void *, void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, control);
    }
    void updateSelf(void *context, bool selected) {
        const VirtualSlot &slot = vtable[10];
        reinterpret_cast<void (*)(void *, void *, bool)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, context, selected);
    }
};

struct ActionMenuItem : ActionItem {
    ActionImagePair images;
    int dimmed;
    float phase;
    int blinking;
    ActionItem *child;
};

extern "C" void updateActionImages(ActionMenuItem *item, void *context, bool selected) {
    float alpha = 0.5f;
    if (item->dimmed) alpha = 0.1f;
    if (item->blinking) {
        if (selected) {
            item->phase -= 2.0f / VideoFrameRate;
            if (item->phase < 0.0f) item->phase = 1.0f;
            alpha *= item->phase;
        }
        setVisible(item->images[0], true);
        setVisible(item->images[1], selected);
    } else {
        setVisible(item->images[0], !selected);
        setVisible(item->images[1], selected);
    }
    setAlpha(item->images[selected ? 1 : 0], alpha);
}

namespace gt2k_menu {

extern ResourceChild *findChild(const char *name, const ResourceGroup *group);
extern void setMcMenuChildFloat18(char *item, float v);

MemorycardLayerMenu::MemorycardLayerMenu(int initialIndex, int allowCancel, PageResources *res, Object *layer, const char *opName, const char *windowName)
    : MemorycardMenu(initialIndex, allowCancel), m_res(res), m_panel(0), m_flag34(1), m_flag38(1) {
    m_window = findNamedPageItem(res, opName, 0);
    m_window->attachTo(layer);
    if (windowName) {
        m_panel = reinterpret_cast<MemorycardLayerBounds *>(findChild(windowName, m_res->findGroup(opName)));
        if (m_panel) {
            setMcMenuChildFloat18(reinterpret_cast<char *>(this), m_panel->z);
        }
    }
}

} // namespace gt2k_menu

using gt2k_menu::Object;
extern "C" {
struct OptionMenu {
    int list[2];
    const void *listDispatch;
    int cell[2];
    const void *cellDispatch;
    int state[5];
    Object *root;
    int mode;
    int selection;
};

void destroyLayerMenu(OptionMenu *menu, int flags)
    __asm__("_$_Q29gt2k_menu19MemorycardLayerMenu");

void destroyLayerMenu(OptionMenu *menu, int flags) {
    menu->cellDispatch = layerMenuListTable;
    menu->listDispatch = memorycardLayerMenuTable;
    menu->root->broadcastEvent(0);
    destroyCardMenu(reinterpret_cast<CardMenuLayout *>(menu), 0);
    if (flags & 1)
        gt2k_menu::initMcMenuB(menu);
}

}

extern "C" {

void enterLayerMenu(int *menuObj, void *control, int mode)
{
    enter__Q29gt2k_menu14MemorycardMenuPQ29gt2k_menu17MemorycardControli(menuObj, control, mode);
    if (menuObj[9]) {
        if (!menuObj[13])
            setMenuOption__Q29gt2k_menu15MenuOptionGroupii(menuObj, 1, 1);
    } else if (menuObj[14] && menuObj[13]) {
        setMenuOption__Q29gt2k_menu15MenuOptionGroupii(menuObj, 0, 1);
    }
}

} // extern "C"

namespace gt2k_menu {

extern "C" void resetTransitiveScript(void *);

void updatePanelWindow(Object *object, void *, void *, void *) {
    Transitive *panel = dynamic_cast<Transitive *>(object);
    if (panel)
        resetTransitiveScript(panel);
}

struct MenuOptionStyle {
    MenuCommand steps[2];
};

extern const MenuOptionStyle menuOptionStyles[4] = {
    { { { MenuCommand::Fade, { 0 }, 0, 0, { 4.0f, 0.25f }, 1 },
        { MenuCommand::Stop, { 0 }, 0, 0, { 0.0f }, 1 } } },
    { { { MenuCommand::SetAlpha, { 0 }, 0, 0, { 1.0f }, 0 },
        { MenuCommand::Stop, { 0 }, 0, 0, { 0.0f }, 1 } } },
    { { { MenuCommand::Fade, { 0 }, 0, 0, { -4.0f, 0.25f }, 1 },
        { MenuCommand::Stop, { 0 }, 0, 0, { 0.0f }, 1 } } },
    { { { MenuCommand::SetAlpha, { 0 }, 0, 0, { 0.0f }, 0 },
        { MenuCommand::Stop, { 0 }, 0, 0, { 0.0f }, 1 } } },
};

static inline MenuOptionStyle *optionStyle(int index) {
    return const_cast<MenuOptionStyle *>(&menuOptionStyles[index]);
}

extern "C" void visit__Q29gt2k_menu6ObjectPFvPQ29gt2k_menu6ObjectPvT2T2_vPvT2T2(
    Object *root, void (*visitor)(Object *, void *, void *, void *), void *, void *, void *);

struct MenuOptionGroup {
    unsigned char reserved[44];
    Object *root;
    int reservedRoot;
    int selected;

    void setMenuOption(int option, int pressed);
};

void MenuOptionGroup::setMenuOption(int option, int pressed) {
    visit__Q29gt2k_menu6ObjectPFvPQ29gt2k_menu6ObjectPvT2T2_vPvT2T2(root, updatePanelWindow, 0, 0, 0);
    int style = option ? 0 : 2;
    root->broadcastEvent(pressed ? optionStyle(style) : optionStyle(style + 1));
    selected = option;
}

void MemorycardLayerMenuItem::setPosition(float x, float y) {
    if (m_bounds) {
        x -= m_bounds->x + m_bounds->width * 0.5f;
        y -= 448.0f - (m_bounds->y + m_bounds->height * 0.5f);
    }
    MemorycardLayer *layer = m_layer;
    MenuSpring &horizontal = layer->x;
    horizontal.force = 0.0f;
    horizontal.velocity = 0.0f;
    horizontal.position = x;
    MenuSpring &vertical = layer->y;
    vertical.force = 0.0f;
    vertical.velocity = 0.0f;
    vertical.position = y;
}

void setMcMenuChildFloat18(char *item, float v) {
    ObjectLayout *child = static_cast<ObjectLayout *>(layerMenuLayout(item)->window);
    child->priority = v;
}

float MemorycardLayerMenuItem::width() const {
    return m_bounds ? m_bounds->width : 1.0f;
}

float MemorycardLayerMenuItem::height() const {
    return m_bounds ? m_bounds->height : 1.0f;
}

} // namespace gt2k_menu

// An item that keeps to another one.
struct AnchoredLayout {
    ObjectLayout object;
    unsigned char item[156 - sizeof(ObjectLayout)];
    void *anchor;
    int anchorAxes;
};

extern "C" {

void attachCardLayerItem(void *layerObj, void *child)
{
    if (child) {
        void *&window = layerMenuLayout(static_cast<char *>(layerObj))->window;
        AnchoredLayout *item = reinterpret_cast<AnchoredLayout *>(child);
        static_cast<Object *>(reinterpret_cast<Object *>(child))->attachTo(static_cast<Object *>(window));
        item->anchor = window;
        item->anchorAxes = 3;
    }
}

}

extern "C" {

MemorycardActionItemLayout *constructActionItem(MemorycardActionItemLayout *windowObj)
    __asm__("__Q29gt2k_menu24MemorycardMenuActionItemPQ29gt2k_menu13PageResourcesPQ29gt2k_menu6ObjectPCc");

MemorycardActionItemLayout *constructActionItem(MemorycardActionItemLayout *windowObj)
{
    constructMenuItem(windowObj);
    windowObj->actionState = 0;
    windowObj->vtable = MemorycardLayerMenuItemDispatch;
    return windowObj;
}

void destroyMcMenuItemBase__9gt2k_menuPvi(ActionItemState *menuObj, int flags)
{
    menuObj->cell.dispatch = MemorycardLayerMenuItemDispatch;
    if (menuObj->child) menuObj->child->destroy();
    menuObj->cell.dispatch = itemCellTable;
    destroyCell(menuObj, 0);
    if (flags & 1)
        initMcMenuB__9gt2k_menuPv(menuObj);
}

} // extern "C"

extern "C" long pollAction(void *raw, void *control) {
    using gt2k_menu::MenuResponse;
    ActionMenuItem *item = static_cast<ActionMenuItem *>(raw);
    if (item->child) {
        MenuResponse response(item->child->poll(control));
        switch (response.fields.action) {
        case 1:
            break;
        case 2:
            if (item->child) item->child->destroy();
            item->child = 0;
            return MenuResponse(1, 11).value;
        }
        return response.value;
    }
    return item->pollSelf(control);
}

extern "C" {

struct Pollable {
    void *links[2];
    const VirtualSlot *vtable;
    bool enabled() {
        const VirtualSlot &slot = vtable[5];
        return reinterpret_cast<bool (*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
    unsigned long accept(void *event) {
        const VirtualSlot &slot = vtable[8];
        return reinterpret_cast<unsigned long (*)(void *, void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, event);
    }
};

unsigned long pollCardMenuItem(Pollable *menuItem, int *event)
{
    if (event[58] && menuItem->enabled()) {
        playMenuSe(7);
        return menuItem->accept(event);
    }
    return gt2k_menu::MenuResponse(0, 0).value;
}

}

// The menu tables that call this still name it with an int parameter.
void updateActionItem(ActionMenuItem *item, void *context, bool selected) __asm__("updateActionItem__FP14ActionMenuItemPvi");

void updateActionItem(ActionMenuItem *item, void *context, bool selected) {
    if (item->child) {
        item->blinking = 0;
        item->child->update(context, selected);
    } else {
        item->blinking = 1;
    }
    item->updateSelf(context, selected);
    updateActionImages(item, context, selected);
}

namespace gt2k_menu {

void MemorycardLayerMenuItem::leave(MemorycardControl *control, int selected) {
    if (m_child)
        m_child->leave(control, selected);
}

} // namespace gt2k_menu

extern "C" {

void destroyMenuItemList(CellLayout *windowObj, int flags)
{
    windowObj->dispatch = itemListTable;
    destroyList(windowObj, flags);
}

void destroyMenuItemCell(CellLayout *windowObj, int flags)
    __asm__("_$_Q29gt2k_menut4Cell1ZQ29gt2k_menu18MemorycardMenuItem");
void destroyMenuItemCell(CellLayout *windowObj, int flags)
{
    windowObj->dispatch = itemCellTable;
    destroyCell(windowObj, flags);
}

} // extern "C"

extern "C" void memorycardLayerMenuItemNoop(void) {
}

namespace gt2k_menu {

long MemorycardLayerMenuItem::activate(MemorycardControl *) {
    MenuResponse response(0, 10);
    return response.value;
}

} // namespace gt2k_menu

extern const VirtualSlot MemorycardLayerMenuItemDispatch[] = {
    VIRTUAL_SLOT(__tfQ29gt2k_menu23MemorycardLayerMenuItem),
    VIRTUAL_SLOT(destroyMcMenuItemBase__9gt2k_menuPvi),
    VIRTUAL_SLOT(__lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell),
    VIRTUAL_SLOT(__ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell),
    VIRTUAL_SLOT(pollAction),
    VIRTUAL_SLOT(isSelectable__CQ29gt2k_menu22MemorycardMenuItemItemPQ29gt2k_menu17MemorycardControl),
    VIRTUAL_SLOT(updateActionItem__FP14ActionMenuItemPvi),
    VIRTUAL_SLOT(leave__Q29gt2k_menu23MemorycardLayerMenuItemPQ29gt2k_menu17MemorycardControli),
    VIRTUAL_SLOT(activate__Q29gt2k_menu23MemorycardLayerMenuItemPQ29gt2k_menu17MemorycardControl),
    VIRTUAL_SLOT(pollCardMenuItem),
    VIRTUAL_SLOT(memorycardLayerMenuItemNoop),
};

extern "C" const VirtualSlot layerMenuListTable[]
    __asm__("_vt$Q29gt2k_menu19MemorycardLayerMenu$Q29gt2k_menut4List1ZQ29gt2k_menu18MemorycardMenuItem")
    __attribute__((aligned(8))) = {
    { -12, 0, slot___tfQ29gt2k_menu19MemorycardLayerMenu },
    { -12, 0, slot_destroyLayerMenu },
    VIRTUAL_SLOT(sort__Q29gt2k_menu5pListPFPCvPCv_i),
};

extern "C" const VirtualSlot memorycardLayerMenuTable[]
    __asm__("_vt$Q29gt2k_menu19MemorycardLayerMenu")
    __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(__tfQ29gt2k_menu19MemorycardLayerMenu),
    VIRTUAL_SLOT(destroyLayerMenu),
    VIRTUAL_SLOT(__lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell),
    VIRTUAL_SLOT(__ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell),
    VIRTUAL_SLOT(update__Q29gt2k_menu14MemorycardMenuPQ29gt2k_menu17MemorycardControl),
    VIRTUAL_SLOT(memorycardLayerMenuItemDefaultFlag__Fv),
    VIRTUAL_SLOT(enterLayerMenu),
    VIRTUAL_SLOT(leave__Q29gt2k_menu14MemorycardMenuPQ29gt2k_menu17MemorycardControli),
};

extern "C" const VirtualSlot memorycardMenuItemItemTable[]
    __asm__("_vt$Q29gt2k_menu22MemorycardMenuItemItem")
    __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(__tfQ29gt2k_menu22MemorycardMenuItemItem),
    VIRTUAL_SLOT(destroyMemorycardMenuItemItem),
    VIRTUAL_SLOT(__lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell),
    VIRTUAL_SLOT(__ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell),
    VIRTUAL_SLOT(update__Q29gt2k_menu22MemorycardMenuItemItemPQ29gt2k_menu17MemorycardControl),
    VIRTUAL_SLOT(isSelectable__CQ29gt2k_menu22MemorycardMenuItemItemPQ29gt2k_menu17MemorycardControl),
    VIRTUAL_SLOT(updateActionImages),
    VIRTUAL_SLOT(leave__Q29gt2k_menu18MemorycardMenuItemPQ29gt2k_menu17MemorycardControli),
};

extern "C" const VirtualSlot menuListTable[] = {
    { -12, 0, slot___tfQ29gt2k_menu14MemorycardMenu },
    { -12, 0, slot_destroyCardMenu },
    VIRTUAL_SLOT(sort__Q29gt2k_menu5pListPFPCvPCv_i),
};

extern "C" const VirtualSlot menuCellTable[] = {
    VIRTUAL_SLOT(__tfQ29gt2k_menu14MemorycardMenu),
    VIRTUAL_SLOT(destroyCardMenu),
    VIRTUAL_SLOT(__lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell),
    VIRTUAL_SLOT(__ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell),
    VIRTUAL_SLOT(update__Q29gt2k_menu14MemorycardMenuPQ29gt2k_menu17MemorycardControl),
    VIRTUAL_SLOT(memorycardLayerMenuItemDefaultFlag__Fv),
    VIRTUAL_SLOT(enter__Q29gt2k_menu14MemorycardMenuPQ29gt2k_menu17MemorycardControli),
    VIRTUAL_SLOT(leave__Q29gt2k_menu14MemorycardMenuPQ29gt2k_menu17MemorycardControli),
};

extern "C" const VirtualSlot itemListTable[]
    __asm__("_vt$Q29gt2k_menut4List1ZQ29gt2k_menu18MemorycardMenuItem")
    __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(__tfQ29gt2k_menut4List1ZQ29gt2k_menu18MemorycardMenuItem),
    VIRTUAL_SLOT(destroyMenuItemList),
    VIRTUAL_SLOT(sort__Q29gt2k_menu5pListPFPCvPCv_i),
};

extern "C" const VirtualSlot memorycardMenuItemTable[]
    __asm__("_vt$Q29gt2k_menu18MemorycardMenuItem")
    __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(__tfQ29gt2k_menu18MemorycardMenuItem),
    VIRTUAL_SLOT(destroyMemorycardMenuItem),
    VIRTUAL_SLOT(__lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell),
    VIRTUAL_SLOT(__ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell),
    VIRTUAL_SLOT(__pure_virtual),
    VIRTUAL_SLOT(__pure_virtual),
    VIRTUAL_SLOT(enter__Q29gt2k_menu18MemorycardMenuItemPQ29gt2k_menu17MemorycardControli),
    VIRTUAL_SLOT(leave__Q29gt2k_menu18MemorycardMenuItemPQ29gt2k_menu17MemorycardControli),
};

extern "C" const VirtualSlot itemCellTable[]
    __asm__("_vt$Q29gt2k_menut4Cell1ZQ29gt2k_menu18MemorycardMenuItem")
    __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(__tfQ29gt2k_menut4Cell1ZQ29gt2k_menu18MemorycardMenuItem),
    VIRTUAL_SLOT(destroyMenuItemCell),
    VIRTUAL_SLOT(__lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell),
    VIRTUAL_SLOT(__ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell),
};

__asm__(".comm __tiQ29gt2k_menu23MemorycardLayerMenuItem,12,8\n"
        ".comm __tiQ29gt2k_menu19MemorycardLayerMenu,16,16\n"
        ".comm __tiQ29gt2k_menu22MemorycardMenuItemItem,12,8\n"
        ".comm __tiQ29gt2k_menu14MemorycardMenu,16,16\n"
        ".comm __tiQ29gt2k_menut4List1ZQ29gt2k_menu18MemorycardMenuItem,12,8\n"
        ".comm __tiQ29gt2k_menu18MemorycardMenuItem,12,8\n"
        ".comm __tiQ29gt2k_menut4Cell1ZQ29gt2k_menu18MemorycardMenuItem,12,8");

extern "C" {

extern int rtti_ti_pCell[2] __asm__("__tiQ29gt2k_menu5pCell");
void *rtti_tf_pCell() __asm__("__tfQ29gt2k_menu5pCell");

extern int rtti_ti_pList[2] __asm__("__tiQ29gt2k_menu5pList");
void *rtti_tf_pList() __asm__("__tfQ29gt2k_menu5pList");

extern int rtti_ti_MemorycardMenu[4] __asm__("__tiQ29gt2k_menu14MemorycardMenu");
void *rtti_tf_MemorycardMenu() __asm__("__tfQ29gt2k_menu14MemorycardMenu");

extern int rtti_ti_List_MemorycardMenuItem[3] __asm__("__tiQ29gt2k_menut4List1ZQ29gt2k_menu18MemorycardMenuItem");
void *rtti_tf_List_MemorycardMenuItem() __asm__("__tfQ29gt2k_menut4List1ZQ29gt2k_menu18MemorycardMenuItem");

extern int rtti_ti_MemorycardMenuItem[3] __asm__("__tiQ29gt2k_menu18MemorycardMenuItem");
void *rtti_tf_MemorycardMenuItem() __asm__("__tfQ29gt2k_menu18MemorycardMenuItem");

extern int rtti_ti_Cell_MemorycardMenuItem[3] __asm__("__tiQ29gt2k_menut4Cell1ZQ29gt2k_menu18MemorycardMenuItem");
void *rtti_tf_Cell_MemorycardMenuItem() __asm__("__tfQ29gt2k_menut4Cell1ZQ29gt2k_menu18MemorycardMenuItem");

extern const RttiBaseDesc memorycardLayerMenuBases[];
extern const RttiBaseDesc memorycardMenuBases[];

void *rtti_tf_MemorycardLayerMenuItem() {
    if (!rtti_ti_MemorycardLayerMenuItem[0]) {
        rtti_tf_MemorycardMenuItemItem();
        __rtti_si(rtti_ti_MemorycardLayerMenuItem, "Q29gt2k_menu23MemorycardLayerMenuItem", rtti_ti_MemorycardMenuItemItem);
    }
    return rtti_ti_MemorycardLayerMenuItem;
}

} // extern "C"

namespace gt2k_menu {

MemorycardLayer *MemorycardLayerMenuItem::getLayer() const {
    return m_layer;
}

} // namespace gt2k_menu

#if !GT3_SAVED_GAME_RESUME
void setMemorycardSlotStateJp(unsigned int item, unsigned int state)
#elif GT3_MULTI_LANGUAGE_BOOT
void setMemorycardSlotStateEu(unsigned int item, unsigned int state)
#else
void setMemorycardSlotState(unsigned int item, unsigned int state)
#endif
{
    reinterpret_cast<MenuItemSlotState *>(item)->value = state;
}

extern "C" {

void *rtti_tf_MemorycardLayerMenu() {
    if (!rtti_ti_MemorycardLayerMenu[0]) {
        rtti_tf_MemorycardMenu();
        __rtti_class(rtti_ti_MemorycardLayerMenu, "Q29gt2k_menu19MemorycardLayerMenu", memorycardLayerMenuBases, 1);
    }
    return rtti_ti_MemorycardLayerMenu;
}

const RttiBaseDesc memorycardLayerMenuBases[] = {
    { rtti_ti_MemorycardMenu, 0x40000000u },
};

} // extern "C"

namespace gt2k_menu {

void MemorycardMenuItemItem::setAnimated(int animated) {
    m_animated = animated;
}

void MemorycardMenuItemItem::setSelected(int selected) {
    m_selected = selected;
}

int MemorycardMenuItemItem::isSelectable(MemorycardControl *) const {
    return true;
}

} // namespace gt2k_menu

extern "C" {

void *rtti_tf_MemorycardMenuItemItem() {
    if (!rtti_ti_MemorycardMenuItemItem[0]) {
        rtti_tf_MemorycardMenuItem();
        __rtti_si(rtti_ti_MemorycardMenuItemItem, "Q29gt2k_menu22MemorycardMenuItemItem", rtti_ti_MemorycardMenuItem);
    }
    return rtti_ti_MemorycardMenuItemItem;
}

void destroyMemorycardMenuItemItem(CellLayout *windowObj, int flags)
{
    windowObj->dispatch = itemCellTable;
    destroyCell(windowObj, 0);
    if (flags & 1)
        initMcMenuB__9gt2k_menuPv(windowObj);
}

} // extern "C"

namespace gt2k_menu {

int MemorycardMenu::isActive() const {
    return m_active;
}

} // namespace gt2k_menu

extern "C" {

void *rtti_tf_MemorycardMenu() {
    if (!rtti_ti_MemorycardMenu[0]) {
        rtti_tf_List_MemorycardMenuItem();
        rtti_tf_MemorycardMenuItem();
        __rtti_class(rtti_ti_MemorycardMenu, "Q29gt2k_menu14MemorycardMenu", memorycardMenuBases, 2);
    }
    return rtti_ti_MemorycardMenu;
}

const RttiBaseDesc memorycardMenuBases[] = {
    { rtti_ti_MemorycardMenuItem, 0x40000000u },
    { rtti_ti_List_MemorycardMenuItem, 0x4000000cu },
};

void *rtti_tf_List_MemorycardMenuItem() {
    if (!rtti_ti_List_MemorycardMenuItem[0]) {
        rtti_tf_pList();
        __rtti_si(rtti_ti_List_MemorycardMenuItem, "Q29gt2k_menut4List1ZQ29gt2k_menu18MemorycardMenuItem", rtti_ti_pList);
    }
    return rtti_ti_List_MemorycardMenuItem;
}

void leave__Q29gt2k_menu18MemorycardMenuItemPQ29gt2k_menu17MemorycardControli(void) {
}

void enter__Q29gt2k_menu18MemorycardMenuItemPQ29gt2k_menu17MemorycardControli(void) {
}

void *rtti_tf_MemorycardMenuItem() {
    if (!rtti_ti_MemorycardMenuItem[0]) {
        rtti_tf_Cell_MemorycardMenuItem();
        __rtti_si(rtti_ti_MemorycardMenuItem, "Q29gt2k_menu18MemorycardMenuItem", rtti_ti_Cell_MemorycardMenuItem);
    }
    return rtti_ti_MemorycardMenuItem;
}

void destroyMemorycardMenuItem(CellLayout *windowObj, int flags)
{
    windowObj->dispatch = itemCellTable;
    destroyCell(windowObj, 0);
    if (flags & 1)
        initMcMenuB__9gt2k_menuPv(windowObj);
}

void *rtti_tf_Cell_MemorycardMenuItem() {
    if (!rtti_ti_Cell_MemorycardMenuItem[0]) {
        rtti_tf_pCell();
        __rtti_si(rtti_ti_Cell_MemorycardMenuItem, "Q29gt2k_menut4Cell1ZQ29gt2k_menu18MemorycardMenuItem", rtti_ti_pCell);
    }
    return rtti_ti_Cell_MemorycardMenuItem;
}

} // extern "C"
