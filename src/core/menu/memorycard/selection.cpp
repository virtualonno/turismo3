#define GT3_EMIT_MEMORYCARD_CONTROL_RTTI
#define GT3_EMIT_MEMORYCARD_MANAGER_BASE_RTTI
#define GT3_EMIT_MEMORYCARD_MENU_ITEM_RTTI
#include "core/menu/operator_base.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/operator_list.h"
#include "core/menu/memorycard_file_list_type.h"
#include "core/menu/memorycard/file_manager.h"
namespace gt2k_menu {
class MemorycardMenuItem;
extern Cell<MemorycardMenuItem> memorycardMenuItemCellTypeDecl;
}
#include "core/menu/memorycard/layer.h"
#include "core/menu/memorycard_menu_item_list_type.h"
#include "core/garage/garage_car_list.h"
#include "core/menu/memorycard/control.h"
#include "core/menu/memorycard/file.h"
#include "core/menu/memorycard/icon_draw.h"
#include "core/menu/memorycard/operation.h"
#include "core/menu/memorycard/slots.h"
#include "core/menu/object.h"
#include "core/menu/page_resources.h"
#include "core/system/pdistd_heap.h"
#include "core/system/serialize.h"
#include "core/system/virtual_slot.h"
#include "core/system/vu0_random.h"
#include <string.h>

void playMenuSe(int id);
gt2k_menu::Object *findNamedPageItem(void *, const char *, int);

extern "C" {
void setMenuOption__Q29gt2k_menu15MenuOptionGroupii(void *menu, int a, int b);
int slotReady(gt2k_menu::MemorycardFileManagerBase **slotObj);
void backupCardSaveComment(gt2k_menu::MemorycardSlots *slots);
void restoreCardSaveComment(gt2k_menu::MemorycardSlots *slots);
}

namespace gt2k_menu {

struct MemorycardLayout { int fields[33]; };

static const char *g_slotIconNames[2] = {
    "icon_view_slot1",
    "icon_view_slot2",
};

void clearMcSlotsView(void *slotsObj);
void updateMcSlotsView(void *raw);

inline int MemorycardSlot::row() const {
    return m_selection / getManager()->pageSize();
}

inline int MemorycardSlot::column() const {
    return m_selection & (getManager()->pageSize() - 1);
}

inline void MemorycardSlot::selectRow(int row) {
    setSelection(column() + row * getManager()->pageSize());
}

static inline bool hasFiles(MemorycardSlot *slot) {
    return slotReady(reinterpret_cast<MemorycardFileManagerBase **>(slot)) && slot->entryCount() > 0;
}

void MemorycardSlot::setPage(int page) {
    if (page < 0)
        page = 0;
    m_index = page;
    page *= getManager()->pageSize();
    if (m_wrap)
        m_manager->setPendingEnd(page > 0 ? page - 1 : 0);
    else
        m_manager->setPendingEnd(page);
}

void MemorycardSlot::setSelection(int index) {
    if (index < 0)
        index = 0;
    if (index > entryCount() - 1)
        index = entryCount() - 1;
    m_selection = index;
    if (m_wrap) {
        if (index > 0)
            m_manager->setPendingStart(index - 1);
        else
            m_manager->setPendingStart(0);
    } else {
        m_manager->setPendingStart(index);
    }
}

} // namespace gt2k_menu

extern "C" int slotReady(gt2k_menu::MemorycardFileManagerBase **slotObj) {
    gt2k_menu::MemorycardSlot *slot = reinterpret_cast<gt2k_menu::MemorycardSlot *>(slotObj);
    int ready = 0;
    if (slot->getManager()->isPS2Card() && !(*slotObj)->phase()) {
        if (!slot->getManager()->status() || (*slotObj)->fileCount() >= 0)
            ready = 1;
    }
    return ready;
}

namespace gt2k_menu {

int MemorycardSlot::entryCount() const {
    int count = getManager()->status() ? m_manager->fileCount() : 0;
    if (count < 0)
        return -1;
    return count + (m_wrap != 0);
}

int MemorycardSlot::isPastPage(int index, int page) const {
    if (index >= getManager()->pageSize()) return 1;
    int position = page * getManager()->pageSize() + index;
    return position >= entryCount();
}

void MemorycardSlot::update() {
    if (!getManager()->isPS2Card()) {
        *reinterpret_cast<int *>(m_scroll + 12) = 0;
    }
    if (!slotReady(reinterpret_cast<MemorycardFileManagerBase **>(this))) {
        m_active = 0;
        m_index = 0;
        m_selection = 0;
        if (!*reinterpret_cast<int *>(m_scroll)) {
            if ((m_manager->result() && !m_manager->isPS2Card()) || m_manager->phase()) {
                m_manager->resetScan();
                m_manager->requestIdle();
            }
            m_active = 0;
        }
    }
}

MemorycardFile *MemorycardSlot::fileAt(int index) {
    if (m_wrap) {
        if (!index)
            return reinterpret_cast<MemorycardFile *>(m_wrap);
        --index;
    }
    return m_manager->fileAt(index);
}

} // namespace gt2k_menu

struct SlotFileView {
    void *links[2];
    const VirtualSlot *vtable;
    void show(void *event) {
        const VirtualSlot &slot = vtable[15];
        reinterpret_cast<void (*)(void *, void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, event);
    }
};

extern "C" void showSelectedCardFile(char *slotObj, int index, gt2k_menu::IconDrawParams *event) {
    gt2k_menu::MemorycardSlot *slot = reinterpret_cast<gt2k_menu::MemorycardSlot *>(slotObj);
    SlotFileView *file = reinterpret_cast<SlotFileView *>(slot->fileAt(index));
    if (file) {
        file->show(event);
        if (!index && slot->m_wrap)
            event->icons->draw(0);
    }
}

namespace gt2k_menu {

int MemorycardSlot::isVisible(int index) {
    MemorycardFile *file = fileAt(index);
    if (!file)
        return 0;
    return file->m_visible;
}

void MemorycardSlots::setWrap(int wrap) {
    m_first.m_wrap = wrap;
    m_second.m_wrap = wrap;
}

void MemorycardSlots::select(int slot) {
    m_current = slot;
    m_first.m_active = slot == 0;
    m_second.m_active = slot == 1;
}

MemorycardFile *MemorycardSlots::selectedFile() {
    if (m_current < 0)
        return 0;
    MemorycardSlot *slot = m_current == 0 ? &m_first : &m_second;
    return slot->fileAt(slot->m_selection);
}

MemorycardSlot *MemorycardSlots::current() {
    if (m_current < 0)
        return 0;
    return m_current == 0 ? &m_first : &m_second;
}

int MemorycardSlots::currentPort() {
    MemorycardSlot *slot = current();
    return slot ? slot->getManager()->port() : -1;
}

MemorycardLayout *MemorycardSlots::layout() {
    return screen()->layout;
}

MemorycardScreen *MemorycardSlots::screen() {
    return m_control->screen();
}

const MemorycardScreen *MemorycardSlots::screen() const {
    return m_control->screen();
}

void MemorycardSlots::getSlotRect(float *x, float *y, float *w, float *h) {
    *x = *y = 0.0f;
    *w = *h = 1.0f;
    if (m_current < 0) {
        return;
    }
    PageResources *res = reinterpret_cast<PageResources *>(layout());
    MemorycardLayerBounds *item = reinterpret_cast<MemorycardLayerBounds *>(
        res->groupItem(g_slotIconNames[m_current], 0));
    if (!item) {
        return;
    }
    *x = item->x;
    *y = item->y;
    *w = item->width;
    *h = item->height;
    *x += *w * 0.5f;
    *y = 448.0f - (*y + *h * 0.5f);
}

// Moves the cursor over the two cards' icon grids and opens the menu of the chosen file.
void updateCardSlots(MemorycardSlots *slots) {
    vu0Random();
    slots->m_first.setPaused(slots->m_control->isPaused());
    slots->m_second.setPaused(slots->m_control->isPaused());
    slots->m_first.update();
    slots->m_second.update();
    if (slots->m_needsRefresh)
        return;

    if (slots->m_opMenu) {
        MemorycardSlot *active = slots->current();
        if (active)
            active->setCovered(1);
        MenuResponse response(slots->m_opMenu->update(slots->m_control));
        int action = response.fields.action;
        if (action == 1 && response.fields.argument == 11)
            restoreCardSaveComment(slots);
        if (static_cast<unsigned int>(action) >= 2) {
            delete slots->m_opMenu;
            slots->m_opMenu = 0;
            if (action == 9) {
                int refresh = response.fields.argument;
                slots->m_needsRefresh = refresh;
                if (refresh == 1) {
                    MemorycardSlot *slot = slots->current();
                    if (slot) {
                        slots->m_control->finish(2);
                        clearMcSlotsView(slots);
                        slot->m_manager->clearResult();
                    }
                }
            } else if (action == 6) {
                slots->m_control->finish(3);
                clearMcSlotsView(slots);
                slots->m_control->requestRefresh();
            } else if (action == 5) {
                slots->m_control->requestRefresh();
            } else if (action == 11) {
                slots->m_first.m_manager->resetScan();
                slots->m_second.m_manager->resetScan();
                slots->m_first.m_manager->requestIdle();
                slots->m_second.m_manager->requestIdle();
                slots->m_opMenu = reinterpret_cast<MemorycardOperationMenu *>(response.fields.argument);
                slots->m_control->resumeManagers();
                restoreCardSaveComment(slots);
            } else if (action != 4 && action != 7) {
                restoreCardSaveComment(slots);
            }
        } else {
            slots->m_opMenu->enter(slots->m_control, 1);
        }
        return;
    }

    if (slots->m_buttons->cancel) {
        slots->m_control->finish(3);
        clearMcSlotsView(slots);
        return;
    }

    int previous = slots->m_current;
    MemorycardSlot *slot = 0;
    if (slots->m_current >= 0) {
        slot = slots->slot(slots->m_current);
        if (!slot->m_active || !hasFiles(slot)) {
            clearMcSlotsView(slots);
            slots->select(-1);
        }
    }
    if (slots->m_current < 0) {
        clearMcSlotsView(slots);
        for (int i = 0; i < slots->m_slotCount; ++i) {
            slot = slots->slot(i);
            if (hasFiles(slot)) {
                slots->select(i);
                break;
            }
        }
        if (slots->m_current < 0)
            return;
    }

    int oldColumn, oldRow;
    int row, column;
    oldRow = row = slot->row();
    if (slots->m_buttons->up)
        --row;
    else if (slots->m_buttons->down)
        ++row;
    if (row >= 0 && row <= slot->lastPage())
        slot->selectRow(row);

    int newRow = slot->row();
    oldColumn = column = slot->column();
    if (slots->m_buttons->left)
        --column;
    else if (slots->m_buttons->right)
        ++column;
    // Leaving a grid sideways moves to the other card, on the same line of the screen.
    if (column < 0) {
        if (slots->m_current == 1 && hasFiles(&slots->m_first) && slots->m_slotCount >= 2) {
            int line = newRow - slot->m_index;
            slots->select(0);
            slot = &slots->m_first;
            slot->selectRow(slot->m_index + line);
            column = 3;
        } else {
            column = 0;
        }
    } else if (slot->isPastPage(column, newRow)) {
        if (slots->m_current == 0 && hasFiles(&slots->m_second) && slots->m_slotCount >= 2) {
            int line = newRow - slot->m_index;
            slots->select(1);
            slot = &slots->m_second;
            slot->selectRow(slot->m_index + line);
            column = 0;
        } else {
            column = slot->getManager()->pageSize() - 1;
        }
    }
    bool changed = false;
    slot->setSelection(slot->row() * slot->getManager()->pageSize() + column);
    column = slot->column();
    if (oldColumn != column || oldRow != newRow || previous != slots->m_current)
        changed = true;
    if (changed || !slots->m_state)
        updateMcSlotsView(slots);
    slot->setCovered(0);

    if (slots->m_buttons->up || slots->m_buttons->down || slots->m_buttons->right || slots->m_buttons->left) {
        if (changed)
            playMenuSe(3);
        else
            playMenuSe(4);
    }

    MemorycardFile *file = slot->fileAt(slot->m_selection);
    if (!slots->m_buttons->confirm || !file || file->entryIndex() == -2 || !file->isReady())
        return;
    if (dynamic_cast<MemorycardDamageFile *>(file)
        && reinterpret_cast<MemorycardControlState *>(slots->m_control)->isConfirmState()) {
        playMenuSe(4);
        return;
    }
    playMenuSe(7);
    if (slots->m_control->currentPort() == 256) {
        void *data = static_cast<IconPreviewFile *>(file)->readDemo(0, 0);
        Serialize::Base *reader = Serialize::createObject(Serialize::replayDataName);
        const void *result = reader->unpack(data, slots->m_control->destination());
        Serialize::destroyObject(reader);
        pdistd::free(data);
        if (result) {
            slots->m_control->requestRefresh();
            slots->m_control->finish(3);
        }
    } else {
        slots->openOperationMenu(0);
    }
}

void refreshMcSlotsSelection(char *view) {
    MemorycardSlots *slots = (MemorycardSlots *)view;
    clearMcSlotsView(slots);
    if (slots->selectedFile() == 0 && slots->m_current < 0) {
        MemorycardSlot *slot = slots->second();
        slot->setSelection(slot->entryCount() - 1);
    }
    updateMcSlotsView(slots);
}

struct SlotDisplayFile : MemorycardFile {
    virtual char *title();
    virtual int titleSize();
    virtual int readMetadata(int);
    virtual int hasIcon();
    virtual void prepareIcon();
    virtual int loadIcon(int, int);
    virtual void releaseIcon(int);
    virtual void show(void *);
    virtual void reserved16();
    virtual void reserved17();
    virtual void reserved18();
    virtual const char *viewName();
};

void updateMcSlotsView(void *raw) {
    MemorycardSlots *slots = static_cast<MemorycardSlots *>(raw);
    SlotDisplayFile *file = static_cast<SlotDisplayFile *>(slots->selectedFile());
    if (file) {
        Object *next = 0;
        const char *name = file->viewName();
        if (name) {
            MemorycardLayout resources;
            resources = *slots->layout();
            next = findNamedPageItem(&resources, name, 0);
            const MemorycardScreen *screen = static_cast<const MemorycardSlots *>(slots)->screen();
            next->attachTo(screen->layers[screen->currentLayer]);
        }
        Object *&current = *reinterpret_cast<Object **>(static_cast<char *>(raw) + 80);
        if (current)
            current->markDead();
        current = next;
    }
}

void clearMcSlotsView(void *slotsObj) {
    Object *&fileInfo = *reinterpret_cast<Object **>(static_cast<char *>(slotsObj) + 80);
    if (fileInfo)
        fileInfo->markDead();
    fileInfo = 0;
}

void MemorycardSlots::openOperationMenu(int reusePos) {
    MemorycardFile *file = selectedFile();
    if (!file || !file->isReady()) {
        return;
    }
    if (!reusePos) {
        backupCardSaveComment(this);
    }
    MemorycardOperationMenu *menu;
    if (file->isEntryUnset()) {
        menu = new MemorycardOperationMenu(m_control, 3, reusePos);
    } else {
        MemorycardGT3File *gt3 = dynamic_cast<MemorycardGT3File *>(file);
        int op = m_control->operation();
        if (!gt3 || dynamic_cast<MemorycardGameFile *>(file)) {
            menu = new MemorycardOperationMenu(m_control, 2, reusePos);
        } else if (file->isVisible() && op != 24) {
            menu = new MemorycardOperationMenu(m_control, 0, reusePos);
        } else {
            menu = new MemorycardOperationMenu(m_control, 1, reusePos);
        }
    }
    m_opMenu = menu;
    if (!menu) {
        return;
    }
    MemorycardLayerMenuItem *view = reinterpret_cast<MemorycardLayerMenuItem *>(menu);
    if (reusePos) {
        view->setPosition(m_opX, m_opY);
        return;
    }
    float x = m_control->m_savedViewX;
    float y = m_control->m_savedViewY;
    float hw = view->width() * 0.5f;
    float hh = view->height() * 0.5f;
    float sx, sy, sw, sh;
    getSlotRect(&sx, &sy, &sw, &sh);
    sw *= 0.5f;
    sh *= 0.5f;
    if (x - hw < sx - sw) {
        x = hw + sx - sw;
    }
    if (y - hh < sy - sh) {
        y = hh + sy - sh;
    }
    if (x + hw > sx + sw) {
        x = -hw + sx + sw;
    }
    if (y + hh > sy + sh) {
        y = -hh + sy + sh;
    }
    reinterpret_cast<MemorycardLayerMenuItem *>(m_opMenu)->setPosition(x, y);
    m_opX = x;
    m_opY = y;
    float ox = menu->offsetX();
    float oy = menu->offsetY();
    m_control->m_viewY = y + oy;
    m_control->m_viewX = x + ox;
}

void MemorycardSlots::refreshView() {
    clearMcSlotsView(this);
    MemorycardSlot *slot = current();
    if (slot && slotReady(reinterpret_cast<MemorycardFileManagerBase **>(slot))
        && !slot->m_manager->pollResult() && m_needsRefresh == 1) {
        m_control->saveViewPosition();
        openOperationMenu(1);
        setMenuOption__Q29gt2k_menu15MenuOptionGroupii(m_opMenu, 1, 0);
        updateMcSlotsView(this);
    }
    m_needsRefresh = 0;
}

} // namespace gt2k_menu

extern "C" {

static char savedFileName[40] __attribute__((aligned(8)));

void backupCardSaveComment(gt2k_menu::MemorycardSlots *slots) {
    gt2k_menu::MemorycardGT3File *file = dynamic_cast<gt2k_menu::MemorycardGT3File *>(slots->selectedFile());
    if (file)
        strcpy(savedFileName, file->comment());
}

void restoreCardSaveComment(gt2k_menu::MemorycardSlots *slots) {
    gt2k_menu::MemorycardGT3File *file = dynamic_cast<gt2k_menu::MemorycardGT3File *>(slots->selectedFile());
    if (file)
        strcpy(file->comment(), savedFileName);
}

}

namespace gt2k_menu {

MemorycardControl *MemorycardSlots::control() const {
    return m_control;
}

int MemorycardSlot::lastPage() const {
    int count = entryCount();
    return (count - 1) / getManager()->pageSize();
}

} // namespace gt2k_menu

#define GT3_EMIT_ERROR_DIALOG_WEAK_RTTI
#include "core/menu/memorycard/error_dialog.h"
#include "core/menu/memorycard_dialog_types.h"
