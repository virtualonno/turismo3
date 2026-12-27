#include "core/menu/memorycard/control.h"
#include "gt3/edition.h"
#include "core/menu/memorycard/error_dialog.h"
#include "core/menu/memorycard/operation.h"
#include "core/menu/object.h"
#include "core/menu/page_manager.h"
#include "core/menu/page_resources.h"
#include "core/menu/page_resources_builder.h"
#include "core/save/memory_card.h"
#include "core/system/pdistd_heap.h"
#include "core/system/serialize.h"
#include "core/menu/memorycard/dialogs.h"
#include "core/menu/memorycard/file.h"
#include "core/menu/memorycard/action_state.h"
#include "core/menu/rtti_base_desc.h"
#include "core/system/virtual_slot.h"
#include "core/system/rtti_runtime.h"

void playMenuSe(int id);
namespace gt2k_game { void *getGameStatus(); }

extern "C" void destroyMcMenuItemBase__9gt2k_menuPvi(void *item, int flags);

namespace gt2k_menu {

extern template class List<MemorycardMenuItem>;

extern void initMcMenuB(void *menu);

static inline void deleteMcMenuItemHelper(void *item, int flags) {
    destroyMcMenuItemBase__9gt2k_menuPvi(item, 0);
    if (flags & 1) {
        initMcMenuB(item);
    }
}

} // namespace gt2k_menu

extern "C" {

int checkFileExists__9gt2k_menuPCQ29gt2k_menu14MemorycardFilei(void *, int);

long pollAction(void *raw, void *control);

} // extern "C"

namespace gt2k_menu {

void WorkingMenu::reportProgress(MemorycardOperation *operation, float value) {
    operation->updateProgress(value);
}

} // namespace gt2k_menu

extern "C" {

int hasGameSave(int port)
{
    gt2k_menu::MemorycardGameFile file;
    return checkFileExists__9gt2k_menuPCQ29gt2k_menu14MemorycardFilei(&file, port);
}

} // extern "C"

namespace gt2k_menu {

void *initMcSlotMenu(int *obj) {
    obj[0] = 0;
    obj[3] = 0;
    obj[4] = 0;
    obj[5] = 0;
    obj[1] = 0;
    obj[2] = 0;
    return obj;
}

class MemorycardSlotItem : public MemorycardMenuActionItem {
    int m_enabled;
    int m_port;
    int m_available;
    int m_flag30;

public:
    MemorycardSlotItem(PageResources *res, Object *window, const char *name, int port)
        : MemorycardMenuActionItem(res, window, name),
          m_enabled(1), m_port(port), m_available(0), m_flag30(1) {}
    virtual ~MemorycardSlotItem();
    int isEnabled() const { return m_enabled; }
};

class CardSlotSelector {
    MemorycardLayerMenu *m_menu;
    MemorycardSlotItem *m_slot1;
    MemorycardSlotItem *m_slot2;
    bool m_mode;
    Item *m_textInsert;
    Item *m_textSelect;

public:
    void open(MemorycardControl *ctrl, bool mode)
        __asm__("open__Q29gt2k_menu18MemorycardSlotMenuPQ29gt2k_menu17MemorycardControlb");
    void update(MemorycardControl *ctrl)
        __asm__("update__Q29gt2k_menu18MemorycardSlotMenuPQ29gt2k_menu17MemorycardControl");
};

struct GameStatusPrefs {
    unsigned char pad[1520];
    int flag25;
    int flag29;
    int flag28;
};

static inline GameStatusPrefs *getCardPrefs() {
    return reinterpret_cast<GameStatusPrefs *>(
        reinterpret_cast<unsigned char *>(gt2k_game::getGameStatus()) + 0x307c8);
}

struct CardWorkPanel {
    MemorycardLayerMenu *layer;
    Item *message;
    Item *warning;
    Item *bar;

    MemorycardLayerMenu *open(MemorycardControl *ctrl) {
        MemorycardScreen *screen = ctrl->screen();
        PageResources *res = reinterpret_cast<PageResources *>(screen->layout);
        ctrl->resetProgress();
        layer = new MemorycardLayerMenu(0, 0, res, screen->layers[screen->currentLayer], "working", "working_window");
        reinterpret_cast<MemorycardLayerMenuItem *>(layer)->setPosition(320.0f, 224.0f);
        message = new Item("working_text_message", res);
        warning = new Item("working_text_warning", res);
        bar = 0;
        ResourceItem *node = res->groupItem("working_progress_bar", "hidden");
        if (node)
            bar = reinterpret_cast<PageResourcesBuilder *>(res)->createFromNode(
                reinterpret_cast<const PmbNamedNode *>(node), reinterpret_cast<int>(layer->window()), 0);
        attachCardLayerItem(layer, message);
        attachCardLayerItem(layer, warning);
        if (bar)
            attachCardLayerItem(layer, bar);
        return layer;
    }

    void complete(MemorycardControl *ctrl, int showButton) {
        PageResources *res = reinterpret_cast<PageResources *>(ctrl->screen()->layout);
        message->onScript(0);
        warning->onScript(0);
        attachCardLayerItem(layer, new Item("working_text_complete", res));
        if (showButton) {
            setPageMode(4);
            if (bar)
                bar->markDead();
            Object *win = layer->window();
            layer->addItem(new MemorycardCancelItem(res, win, "working_m_ok", 5));
        }
    }
};

struct CardPreferences {
    unsigned char state[1520];
    int gamePort;
    int port29;
    int port28;
};

static inline CardPreferences *preferences() {
    return reinterpret_cast<CardPreferences *>(reinterpret_cast<char *>(gt2k_game::getGameStatus()) + 0x307c8);
}

// The European build reads the language out of a save before any menu is open,
// so its read is kept apart from the menu control.
static inline int readObject(const char *name, int port, void *destination, GameProgress progress, void *context) {
    if (name) {
        MemorycardGameFile file;
        file.entry().setIndex(0x1000000);
        void *data = readSaveData(&file, port, progress, context);
        if (data) {
            if (static_cast<unsigned>(mcGetLastReadBytes(port)) < sizeof(Serialize::Header)) {
                pdistd::free(data);
                return 1;
            }
            Serialize::Base *reader = Serialize::createObject(name);
            if (reader->checkVersion(data, destination) > 1) {
                Serialize::destroyObject(reader);
                pdistd::free(data);
                return 2;
            }
            const void *result = reader->unpack(data, destination);
            Serialize::destroyObject(reader);
            pdistd::free(data);
            if (!result)
                return 1;
        } else {
            int status = mcGetResult(port);
            int damaged = status == 2 || status == 0;
            return damaged ? 1 : 3;
        }
    }
    return 0;
}

#if GT3_MULTI_LANGUAGE_BOOT
static inline int loadGame(MemorycardControl *ctrl, int port) {
    ctrl->pauseManagers();
    const char *name = 0;
    switch (ctrl->operation()) {
    case 26: case 27: case 28: case 29:
        name = "GameStatus";
        break;
    }
    int status = readObject(name, port, ctrl->destination(), WorkingMenu::reportProgress, ctrl);
    if (!status)
        ctrl->resumeManagers();
    return status;
}

#else

static inline int loadGame(MemorycardControl *ctrl, int port) {
    ctrl->pauseManagers();
    MemorycardGameFile file;
    file.entry().setIndex(0x1000000);
    const char *name = 0;
    switch (ctrl->operation()) {
    case 26: case 27: case 28: case 29:
        name = "GameStatus";
        break;
    }
    if (name) {
        void *data = readSaveData(&file, port, WorkingMenu::reportProgress, ctrl);
        if (data) {
            if (static_cast<unsigned>(mcGetLastReadBytes(port)) < sizeof(Serialize::Header)) {
                pdistd::free(data);
                return 1;
            }
            Serialize::Base *reader = Serialize::createObject(name);
            if (reader->checkVersion(data, ctrl->destination()) > 1) {
                Serialize::destroyObject(reader);
                pdistd::free(data);
                return 2;
            }
            const void *result = reader->unpack(data, ctrl->destination());
            Serialize::destroyObject(reader);
            pdistd::free(data);
            if (!result)
                return 1;
        } else {
            int status = mcGetResult(port);
            int damaged = status == 2 || status == 0;
            return damaged ? 1 : 3;
        }
    }
    ctrl->resumeManagers();
    return 0;
}

#endif

int getFileBlocks(const MemorycardFile *file, int handle);

inline void MemorycardSlotMenu::showReadError(MemorycardControl *ctrl, int fileDamage) {
    delete m_child;
    m_child = new MemorycardReadErrorDialog(ctrl, 320, 224, fileDamage, 0);
}

inline void MemorycardSlotMenu::showNoSpace(MemorycardControl *ctrl, int need) {
    delete m_child;
    m_child = new NoSpaceDialog(reinterpret_cast<NoSpaceMenuState *>(ctrl), 320, 224, need);
}

inline void MemorycardSlotMenu::openLoadConfirm(MemorycardControl *ctrl) {
    Object *window = m_child->window();
    PageResources *res = reinterpret_cast<PageResources *>(ctrl->screen()->layout);
    int saved = 0;
    if (m_formatted)
        saved = hasGameSave(m_port);
    if (saved < 0) {
        showReadError(ctrl, 0);
        return;
    }
    if (saved == 1) {
        attachCardLayerItem(m_child, new Item("confirm_text_default", res));
        m_child->addItem(new WorkingMenu(res, window, "confirm_m_ok", m_port, 1));
        m_child->addItem(new MemorycardCancelItem(res, window, "confirm_m_cancel", 10));
        copyMcMenuState(reinterpret_cast<int *>(m_child));
    } else {
        attachCardLayerItem(m_child, new Item("confirm_text_nofile", res));
        m_child->addItem(new MemorycardCancelItem(res, window, "confirm_m_cancel2", 10));
    }
}

inline void MemorycardSlotMenu::openSaveConfirm(MemorycardControl *ctrl) {
    MemorycardFile *file = ctrl->sourceFile();
    PageResources *res = reinterpret_cast<PageResources *>(ctrl->screen()->layout);
    if (file) {
        int blocks = -1;
        if (m_formatted)
            blocks = getFileBlocks(file, m_port);
        if (blocks < 0) {
            if (m_formatted) {
                int result = mcGetResult(m_port);
                if (result != 2) {
                    showReadError(ctrl, result == 0);
                    return;
                }
                int need = file->status();
                if (mcGetFreeClusters(m_port) - 2 < need) {
                    showNoSpace(ctrl, need);
                    return;
                }
            }
            int formatted = m_formatted;
            file->entry().setIndex(-1);
            if (formatted) {
                attachCardLayerItem(m_child, new Item("confirm_text_default", res));
            } else {
                attachCardLayerItem(m_child, new Item("confirm_text_format_save", res));
                attachCardLayerItem(m_child, new Item("confirm_text_approve", res));
            }
        } else {
            int size = (ctrl->saveSize() + 1023) / 1024;
            int freeClusters = mcGetFreeClusters(m_port);
            if (freeClusters - 2 < size - blocks && size - blocks > 0) {
                showNoSpace(ctrl, size - blocks);
                return;
            }
            file->entry().setIndex(0x1000000);
            attachCardLayerItem(m_child, new Item("confirm_text_same_file_exist", res));
            attachCardLayerItem(m_child, new Item("confirm_text_overwrite", res));
        }
    }
    Object *window = m_child->window();
    m_child->addItem(new WorkingMenu(res, window, "confirm_m_ok", m_port, m_formatted));
    m_child->addItem(new MemorycardCancelItem(res, window, "confirm_m_cancel", 10));
    copyMcMenuState(reinterpret_cast<int *>(m_child));
}

static inline const char *confirmGroupName() { return "confirm"; }
static inline const char *confirmWindowName() { return "confirm_window"; }

} // namespace gt2k_menu

extern "C" {

struct OwnedCell {
    char prefix[8];
    virtual ~OwnedCell();
};


void destroyMemorycardSlotMenu(OwnedCell **owner, int flags)
    __asm__("_$_Q29gt2k_menu18MemorycardSlotMenu");
void destroyMemorycardSlotMenu(OwnedCell **owner, int flags)
{
    delete *owner;
    if (flags & 1)
        __builtin_delete(owner);
}

} // extern "C"

namespace gt2k_menu {

void CardSlotSelector::open(MemorycardControl *ctrl, bool mode) {
    m_mode = mode;
    if (m_menu) {
        return;
    }
    MemorycardScreen *scr = ctrl->screen();
    PageResources *res = reinterpret_cast<PageResources *>(scr->layout);
    m_menu = new MemorycardLayerMenu(0, 1, res, scr->layers[scr->currentLayer], "root", "root_window");
    m_menu->setFlag38(0);
    Object *win = m_menu->window();
    m_slot1 = new MemorycardSlotItem(res, win, "root_m_slot1", 0);
    m_slot2 = new MemorycardSlotItem(res, win, "root_m_slot2", 4);
    m_menu->pushBack(m_slot1);
    m_menu->pushBack(m_slot2);
    m_textInsert = new Item("root_text_insert_card", res);
    m_textInsert->m_visible = 0;
    attachCardLayerItem(m_menu, m_textInsert);
    m_textSelect = new Item("root_text_select_card", res);
    m_textSelect->m_visible = 0;
    attachCardLayerItem(m_menu, m_textSelect);

    switch (ctrl->operation()) {
    case 25:
    case 26:
    case 27:
        if (getCardPrefs()->flag25) {
            copyMcMenuState(reinterpret_cast<int *>(m_menu));
        }
        break;
    case 28:
        if (getCardPrefs()->flag28) {
            copyMcMenuState(reinterpret_cast<int *>(m_menu));
        }
        break;
    case 29:
        if (getCardPrefs()->flag29) {
            copyMcMenuState(reinterpret_cast<int *>(m_menu));
        }
        break;
    }
}

void CardSlotSelector::update(MemorycardControl *ctrl) {
    if (!m_menu) {
        return;
    }
    MenuResponse resp(m_menu->update(ctrl));
    int action = resp.fields.action;
    if (static_cast<unsigned int>(action) >= 2) {
        delete m_menu;
        m_menu = 0;
        if (action == 5) {
            ctrl->requestRefresh();
            open(ctrl, m_mode);
            return;
        }
        if (action == 10 || action == 8 || action == 12) {
            open(ctrl, m_mode);
            return;
        }
        if (action == 6) {
            ctrl->requestRefresh();
        } else if (action == 11) {
            m_menu = reinterpret_cast<MemorycardLayerMenu *>(resp.fields.argument);
            ctrl->resumeManagers();
            return;
        }
        ctrl->finish(3);
    } else {
        m_menu->enter(ctrl, 1);
    }
    if (!ctrl->isPaused() && m_menu) {
        if (!m_slot1->isEnabled() && !m_slot2->isEnabled()) {
            m_textSelect->m_visible = 0;
            m_textInsert->m_visible = 1;
        } else {
            m_textSelect->m_visible = 1;
            m_textInsert->m_visible = 0;
        }
    } else {
        m_textSelect->m_visible = 0;
        m_textInsert->m_visible = 0;
    }
    if ((ctrl->inputButtons() & 0x10) && m_mode && !ctrl->isPaused()) {
        delete m_menu;
        m_menu = 0;
        ctrl->finish(1);
    }
}

} // namespace gt2k_menu

#if !GT3_SAVED_GAME_RESUME
extern "C" void *initCardReadMenuJp(void *menu)
#elif GT3_MULTI_LANGUAGE_BOOT
extern "C" void *initCardReadMenuEu(void *menu)
#else
extern "C" void *initCardReadMenuUs(void *menu)
#endif
{
    *static_cast<gt2k_menu::MemorycardMenuItem **>(menu) = 0;
    return menu;
}

extern "C" {

void destroyCardReadMenu(OwnedCell **owner, int flags)
{
    delete *owner;
    if (flags & 1)
        __builtin_delete(owner);
}

#if GT3_MULTI_LANGUAGE_BOOT
int queryCardGameSave(int port)
#else
int queryCardGameSave(void *, int, int port)
#endif
{
    if (mcGetType(port) != 2 || !mcGetFormatted(port))
        return 0;
    int result = hasGameSave(port);
    if (result < 0)
        return -1;
    return result == 1;
}

} // extern "C"

namespace gt2k_menu {

struct CardReadState {
    char header[3632];
    int finished;
#if !GT3_SAVED_GAME_RESUME
    char work[0x305e0 - 3636];
#else
    char work[0x306b0 - 3636];
#endif
    int result;
};

struct CardReadMenu {
    MemorycardMenuItem *menu;
    void open(MemorycardControl *control, int status);
    int select(MemorycardControl *control, int index);
    void update(MemorycardControl *control);
};

int CardReadMenu::select(MemorycardControl *ctrl, int port) {
    CardWorkPanel panel;
    MemorycardLayerMenu *layer = panel.open(ctrl);
    switch (loadGame(ctrl, port)) {
    case 1:
        ctrl->resumeManagers();
        delete layer;
        menu = new MemorycardReadErrorDialog(ctrl, 320, 224, 1, 0);
        break;
    case 2:
        ctrl->resumeManagers();
        delete layer;
        menu = new MemorycardReadErrorDialog(ctrl, 320, 224, 0, 1);
        break;
    case 3:
        ctrl->resumeManagers();
        delete layer;
        menu = new MemorycardReadErrorDialog(ctrl, 320, 224, 0, 0);
        break;
    default:
        playMenuSe(7);
        panel.complete(ctrl, 0);
        ctrl->requestRefresh();
        preferences()->gamePort = port;
        setPageMode(90);
        delete layer;
        break;
    }
    return 1;
}

} // namespace gt2k_menu

extern "C" {

int queryFirstCardSave(void *control, int arg)
{
#if GT3_MULTI_LANGUAGE_BOOT
    return queryCardGameSave(0);
#else
    return queryCardGameSave(control, arg, 0);
#endif
}

} // extern "C"

namespace gt2k_menu {

void CardReadMenu::open(MemorycardControl *control, int status) {
    if (status < 0)
        menu = new MemorycardReadErrorDialog(control, 320, 224, 0, 0);
    else
        select(control, 0);
    if (!menu)
        reinterpret_cast<CardReadState *>(control)->finished = 1;
}

void CardReadMenu::update(MemorycardControl *control) {
    if (menu) {
        if (static_cast<unsigned>(menu->update(control)) >= 2) {
            delete menu;
            CardReadState *state = reinterpret_cast<CardReadState *>(control);
            state->result = 3;
            state->finished = 1;
            menu = 0;
        } else {
            menu->enter(control, 1);
        }
    }
}

#if GT3_MULTI_LANGUAGE_BOOT

// Only the saved language is used during startup, but the serializer reads a
// complete GameStatusObj and its destructor releases the temporary garage.
struct SavedGameStatus {
    unsigned char progress[0xd0];
    int language;
    unsigned char garage[0x35210 - 0xd4];

    SavedGameStatus() __asm__("__Q29gt2k_game13GameStatusObj");
    ~SavedGameStatus() __asm__("_$_Q29gt2k_game13GameStatusObj");
};

int readSavedLanguage() {
    if (queryCardGameSave(0) != 1) return -1;
    SavedGameStatus status;
    if (!readObject("GameStatus", 0, &status, 0, 0)) return status.language;
    return -1;
}
#endif

// Asks before the chosen slot is loaded from or saved to, once its card has been checked.
long MemorycardSlotMenu::openConfirm(MemorycardControl *ctrl) {
    m_available = mcGetType(m_port) == 2;
    m_formatted = mcGetFormatted(m_port);
    if (!m_available)
        return MenuResponse(0, 0).value;
    m_child = new MemorycardLayerMenu(0, 1, reinterpret_cast<PageResources *>(ctrl->screen()->layout),
                                      ctrl->screen()->layers[ctrl->screen()->currentLayer],
                                      confirmGroupName(), confirmWindowName());
    reinterpret_cast<MemorycardLayerMenuItem *>(m_child)->setPosition(320.0f, 224.0f);
    int operation = ctrl->operation();
    if (operation == 26 || operation == 28 || operation == 29 || operation == 27)
        openLoadConfirm(ctrl);
    else if (operation == 25)
        openSaveConfirm(ctrl);
    return MenuResponse(0, 10).value;
}

} // namespace gt2k_menu

extern "C" {

unsigned long updateSlotMenu(ActionItemState *menuObj, void *control)
{
    MenuChild *&child = menuObj->child;
    if (menuObj->enabled || !child)
        return pollAction(menuObj, control);
    if (child) child->destroy();
    child = 0;
    return gt2k_menu::MenuResponse(1, 11).value;
}

void refreshCardSlotStatus(int *targetObj)
{
    targetObj[11] = mcGetType(targetObj[10]) == 2;
    targetObj[12] = mcGetFormatted(targetObj[10]);
    targetObj[9] = targetObj[11];
    targetObj[5] = targetObj[11] ^ 1;
}

} // extern "C"

namespace gt2k_menu {

int MemorycardSlotMenu::isSelectable(MemorycardControl *) const {
    return m_enabled;
}

} // namespace gt2k_menu

extern "C" {


extern int rtti_ti_MemorycardLayerMenuItem[3] __asm__("__tiQ29gt2k_menu23MemorycardLayerMenuItem");
void *rtti_tf_MemorycardLayerMenuItem() __asm__("__tfQ29gt2k_menu23MemorycardLayerMenuItem");

extern int rtti_ti_MemorycardSlotMenu[3] __asm__("__tiQ29gt2k_menu18MemorycardSlotMenu");
void *rtti_tf_MemorycardSlotMenu() __asm__("__tfQ29gt2k_menu18MemorycardSlotMenu");

extern int rtti_ti_WorkingMenu[3] __asm__("__tiQ29gt2k_menu11WorkingMenu");
void *rtti_tf_WorkingMenu() __asm__("__tfQ29gt2k_menu11WorkingMenu");
extern const char mcSlotItemVtable[] __asm__("_vt$Q29gt2k_menu18MemorycardSlotItem");

void *rtti_tf_MemorycardSlotMenu() {
    if (!rtti_ti_MemorycardSlotMenu[0]) {
        rtti_tf_MemorycardLayerMenuItem();
        __rtti_si(rtti_ti_MemorycardSlotMenu, mcSlotItemVtable + 0x58, rtti_ti_MemorycardLayerMenuItem);
    }
    return rtti_ti_MemorycardSlotMenu;
}

} // extern "C"

__asm__(".comm __tiQ29gt2k_menu18MemorycardSlotMenu,12,8\n"
        ".comm __tiQ29gt2k_menu11WorkingMenu,12,8\n");

namespace gt2k_menu {

void destroyMcSlotMenuL(void *item, int flags) { deleteMcMenuItemHelper(item, flags); }

} // namespace gt2k_menu

extern "C" {

unsigned long updateWorkingMenu(ActionItemState *menuObj, void *control)
{
    if (menuObj->port)
        return gt2k_menu::MenuResponse(6, 0).value;
    return pollAction(menuObj, control);
}

} // extern "C"

namespace gt2k_menu {

struct GameTransferFile : MemorycardFile {
    virtual char *title();
    virtual int titleSize();
    virtual int readMetadata(int port);
    virtual int hasIcon();
    virtual void prepareIcon();
    virtual int loadIcon(int port, int flags);
    virtual void releaseIcon(int skipSync);
    virtual void prepareTransfer();
    virtual int write(int port, void *data, int size, int format, GameProgress progress, void *context);
};

static inline int saveGame(MemorycardControl *ctrl, int port, int formatted) {
    ctrl->pauseManagers();
    MemorycardFile *file = ctrl->sourceFile();
    MemorycardGT3File *gtFile = dynamic_cast<MemorycardGT3File *>(file);
    if (gtFile && file) {
        MemorycardGT3File::Metadata *meta = gtFile->metadata();
        *meta = *ctrl->saveMetadata();
        meta->details[8] = 0;
        if (!static_cast<GameTransferFile *>(file)->write(port, ctrl->saveData(), ctrl->saveSize(),
                formatted ^ 1, WorkingMenu::reportProgress, ctrl))
            return 4;
    }
    ctrl->resumeManagers();
    return 0;
}

long WorkingMenu::run(MemorycardControl *ctrl) {
    CardWorkPanel panel;
    m_child = panel.open(ctrl);
    int operation = ctrl->operation();
    if (reinterpret_cast<MemorycardControlState *>(ctrl)->isConfirmState()) {
        switch (loadGame(ctrl, m_port)) {
        case 0: break;
        case 1: return MenuResponse(11, reinterpret_cast<int>(new MemorycardReadErrorDialog(ctrl, 320, 224, 1, 0))).value;
        case 2: return MenuResponse(11, reinterpret_cast<int>(new MemorycardReadErrorDialog(ctrl, 320, 224, 0, 1))).value;
        case 3: return MenuResponse(11, reinterpret_cast<int>(new MemorycardReadErrorDialog(ctrl, 320, 224, 0, 0))).value;
        }
        m_autoClose = 1;
    } else if (operation == 25) {
        if (saveGame(ctrl, m_port, m_formatted))
            return MenuResponse(11, reinterpret_cast<int>(new MemorycardWriteErrorDialog(ctrl, 320, 224))).value;
    }
    playMenuSe(7);
    panel.complete(ctrl, m_autoClose ^ 1);
    if (m_autoClose)
        setPageMode(60);
    switch (ctrl->operation()) {
    case 25: case 26: case 27: preferences()->gamePort = m_port; break;
    case 28: preferences()->port28 = m_port; break;
    case 29: preferences()->port29 = m_port; break;
    }
    return MenuResponse(0, 10).value;
}

} // namespace gt2k_menu

extern "C" {

void *rtti_tf_WorkingMenu() {
    if (!rtti_ti_WorkingMenu[0]) {
        rtti_tf_MemorycardLayerMenuItem();
        __rtti_si(rtti_ti_WorkingMenu, mcSlotItemVtable + 0x80, rtti_ti_MemorycardLayerMenuItem);
    }
    return rtti_ti_WorkingMenu;
}

} // extern "C"

namespace gt2k_menu {

void destroyMcSlotMenuM(void *item, int flags) { deleteMcMenuItemHelper(item, flags); }

} // namespace gt2k_menu

extern "C" {
extern int rtti_ti_MemorycardErrorDialog[4] __asm__("__tiQ29gt2k_menu21MemorycardErrorDialog");
extern int rtti_ti_MemorycardLayerMenu[4] __asm__("__tiQ29gt2k_menu19MemorycardLayerMenu");
extern const RttiBaseDesc readMenuErrorBases[] = {
    { rtti_ti_MemorycardErrorDialog, 0x40000000u },
};
extern const RttiBaseDesc readMenuLayerBases[] = {
    { rtti_ti_MemorycardLayerMenu, 0x40000000u },
};
} // extern "C"

__asm__(
        ".section .rodata\n"
        ".balign 16\n"
        ".globl _vt$Q29gt2k_menu18MemorycardSlotItem\n"
        ".type _vt$Q29gt2k_menu18MemorycardSlotItem, @object\n"
        ".size _vt$Q29gt2k_menu18MemorycardSlotItem, 1280\n"
        "_vt$Q29gt2k_menu18MemorycardSlotItem:\n"
        ".long 0x00000000\n"
        ".long __tfQ29gt2k_menu18MemorycardSlotMenu\n"
        ".long 0x00000000\n"
        ".long destroyMcSlotMenuL__9gt2k_menuPvi\n"
        ".long 0x00000000\n"
        ".long __lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell\n"
        ".long 0x00000000\n"
        ".long __ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell\n"
        ".long 0x00000000\n"
        ".long updateSlotMenu\n"
        ".long 0x00000000\n"
        ".long isSelectable__CQ29gt2k_menu18MemorycardSlotMenuPQ29gt2k_menu17MemorycardControl\n"
        ".long 0x00000000\n"
        ".long updateActionItem__FP14ActionMenuItemPvi\n"
        ".long 0x00000000\n"
        ".long leave__Q29gt2k_menu23MemorycardLayerMenuItemPQ29gt2k_menu17MemorycardControli\n"
        ".long 0x00000000\n"
        ".long openConfirm__Q29gt2k_menu18MemorycardSlotMenuPQ29gt2k_menu17MemorycardControl\n"
        ".long 0x00000000\n"
        ".long pollCardMenuItem\n"
        ".long 0x00000000\n"
        ".long refreshCardSlotStatus\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x654d3831\n"
        ".long 0x79726f6d\n"
        ".long 0x64726163\n"
        ".long 0x746f6c53\n"
        ".long 0x756e654d\n"
        ".long 0x00000000\n"
        ".long 0x00000000\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x6f573131\n"
        ".long 0x6e696b72\n"
        ".long 0x6e654d67\n"
        ".long 0x00000075\n"
        ".long 0x00000000\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x654d3832\n"
        ".long 0x79726f6d\n"
        ".long 0x64726163\n"
        ".long 0x74697257\n"
        ".long 0x6f725065\n"
        ".long 0x74636574\n"
        ".long 0x6c616944\n"
        ".long 0x0000676f\n"
        ".long 0x00000000\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x654d3332\n"
        ".long 0x79726f6d\n"
        ".long 0x64726163\n"
        ".long 0x70536f4e\n"
        ".long 0x44656361\n"
        ".long 0x6f6c6169\n"
        ".long 0x00000067\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x654d3632\n"
        ".long 0x79726f6d\n"
        ".long 0x64726163\n"
        ".long 0x74697257\n"
        ".long 0x72724565\n"
        ".long 0x6944726f\n"
        ".long 0x676f6c61\n"
        ".long 0x00000000\n"
        ".long 0x00000000\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x654d3532\n"
        ".long 0x79726f6d\n"
        ".long 0x64726163\n"
        ".long 0x64616552\n"
        ".long 0x6f727245\n"
        ".long 0x61694472\n"
        ".long 0x00676f6c\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x654d3132\n"
        ".long 0x79726f6d\n"
        ".long 0x64726163\n"
        ".long 0x6f727245\n"
        ".long 0x61694472\n"
        ".long 0x00676f6c\n"
        ".long 0x00000000\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x694c3474\n"
        ".long 0x5a317473\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x654d3831\n"
        ".long 0x79726f6d\n"
        ".long 0x64726163\n"
        ".long 0x756e654d\n"
        ".long 0x6d657449\n"
        ".long 0x00000000\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x654d3831\n"
        ".long 0x79726f6d\n"
        ".long 0x64726163\n"
        ".long 0x756e654d\n"
        ".long 0x6d657449\n"
        ".long 0x00000000\n"
        ".long 0x00000000\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x65433474\n"
        ".long 0x5a316c6c\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x654d3831\n"
        ".long 0x79726f6d\n"
        ".long 0x64726163\n"
        ".long 0x756e654d\n"
        ".long 0x6d657449\n"
        ".long 0x00000000\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x654d3731\n"
        ".long 0x79726f6d\n"
        ".long 0x64726163\n"
        ".long 0x746e6f43\n"
        ".long 0x006c6f72\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x654d3532\n"
        ".long 0x79726f6d\n"
        ".long 0x64726163\n"
        ".long 0x656c6946\n"
        ".long 0x616e614d\n"
        ".long 0x42726567\n"
        ".long 0x00657361\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x694c3474\n"
        ".long 0x5a317473\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x654d3431\n"
        ".long 0x79726f6d\n"
        ".long 0x64726163\n"
        ".long 0x656c6946\n"
        ".long 0x00000000\n"
        ".long 0x00000000\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x65433474\n"
        ".long 0x5a316c6c\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x654d3431\n"
        ".long 0x79726f6d\n"
        ".long 0x64726163\n"
        ".long 0x656c6946\n"
        ".long 0x00000000\n"
        ".long 0x00000000\n"
        ".long 0x61473531\n"
        ".long 0x65676172\n"
        ".long 0x65656857\n"
        ".long 0x73694c6c\n"
        ".long 0x00000074\n"
        ".long 0x00000000\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x694c3474\n"
        ".long 0x5a317473\n"
        ".long 0x61473131\n"
        ".long 0x65676172\n"
        ".long 0x65656857\n"
        ".long 0x0000006c\n"
        ".long 0x00000000\n"
        ".long 0x61473131\n"
        ".long 0x65676172\n"
        ".long 0x65656857\n"
        ".long 0x0000006c\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x65433474\n"
        ".long 0x5a316c6c\n"
        ".long 0x61473131\n"
        ".long 0x65676172\n"
        ".long 0x65656857\n"
        ".long 0x0000006c\n"
        ".long 0x00000000\n"
        ".long 0x61473331\n"
        ".long 0x65676172\n"
        ".long 0x4c726143\n"
        ".long 0x00747369\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x694c3474\n"
        ".long 0x5a317473\n"
        ".long 0x72614739\n"
        ".long 0x43656761\n"
        ".long 0x00007261\n"
        ".long 0x72614739\n"
        ".long 0x43656761\n"
        ".long 0x00007261\n"
        ".long 0x00000000\n"
        ".long __tiQ29gt2k_menut4Cell1Z9GarageCar\n"
        ".long 0x40000000\n"
        ".long __ti14CarInformation\n"
        ".long 0x40000010\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x65433474\n"
        ".long 0x5a316c6c\n"
        ".long 0x72614739\n"
        ".long 0x43656761\n"
        ".long 0x00007261\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x53313174\n"
        ".long 0x7472616d\n"
        ".long 0x65646e49\n"
        ".long 0x5a315478\n"
        ".long 0x00000069\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x704f3231\n"
        ".long 0x74617265\n"
        ".long 0x694c726f\n"
        ".long 0x00007473\n"
        ".long 0x00000000\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x694c3474\n"
        ".long 0x5a317473\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x704f3431\n"
        ".long 0x74617265\n"
        ".long 0x6f48726f\n"
        ".long 0x7265646c\n"
        ".long 0x00000000\n"
        ".long 0x00000000\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x704f3431\n"
        ".long 0x74617265\n"
        ".long 0x6f48726f\n"
        ".long 0x7265646c\n"
        ".long 0x00000000\n"
        ".long __tiQ29gt2k_menu8Operator\n"
        ".long 0x40000000\n"
        ".long __tiQ29gt2k_menut4Cell1ZQ29gt2k_menu14OperatorHolder\n"
        ".long 0x40000028\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x65433474\n"
        ".long 0x5a316c6c\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x704f3431\n"
        ".long 0x74617265\n"
        ".long 0x6f48726f\n"
        ".long 0x7265646c\n"
        ".long 0x00000000\n"
        ".long 0x00000000\n"
        ".globl _vt$Q29gt2k_menu11WorkingMenu\n"
        ".type _vt$Q29gt2k_menu11WorkingMenu, @object\n"
        ".size _vt$Q29gt2k_menu11WorkingMenu, 88\n"
        "_vt$Q29gt2k_menu11WorkingMenu:\n"
        ".long 0x00000000\n"
        ".long __tfQ29gt2k_menu11WorkingMenu\n"
        ".long 0x00000000\n"
        ".long destroyMcSlotMenuM__9gt2k_menuPvi\n"
        ".long 0x00000000\n"
        ".long __lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell\n"
        ".long 0x00000000\n"
        ".long __ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell\n"
        ".long 0x00000000\n"
        ".long updateWorkingMenu\n"
        ".long 0x00000000\n"
        ".long isSelectable__CQ29gt2k_menu22MemorycardMenuItemItemPQ29gt2k_menu17MemorycardControl\n"
        ".long 0x00000000\n"
        ".long updateActionItem__FP14ActionMenuItemPvi\n"
        ".long 0x00000000\n"
        ".long leave__Q29gt2k_menu23MemorycardLayerMenuItemPQ29gt2k_menu17MemorycardControli\n"
        ".long 0x00000000\n"
        ".long run__Q29gt2k_menu11WorkingMenuPQ29gt2k_menu17MemorycardControl\n"
        ".long 0x00000000\n"
        ".long pollCardMenuItem\n"
        ".long 0x00000000\n"
        ".long memorycardLayerMenuItemNoop\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x65704f38\n"
        ".long 0x6f746172\n"
        ".long 0x00000072\n"
        ".previous\n");
