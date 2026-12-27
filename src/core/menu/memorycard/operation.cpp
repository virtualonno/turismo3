#include "core/menu/rtti_base_desc.h"
#include "core/menu/memorycard/operation.h"
#include "core/system/serialize.h"
#include "gt3/edition.h"
#include "core/system/pdistd_heap.h"
#include "core/menu/memorycard/control.h"
#include "core/menu/memorycard/dialogs.h"
#include "core/menu/memorycard/error_dialog.h"
#include "core/menu/memorycard/file_manager.h"
#include "core/menu/page_manager.h"
#include "core/menu/object.h"
#include "core/menu/page_resources.h"
#include "core/menu/page_resources_builder.h"
#include "core/save/memory_card.h"
#include "core/system/pdistd_print_format.h"
#include "gt3/compiler.h"
#include <string.h>
#include "core/menu/memorycard/file.h"
#include "core/menu/memorycard/layer.h"
#include "core/system/audio_rpc.h"
#include "core/menu/memorycard/action_state.h"
#include "core/menu/memorycard/dialog_helpers.h"
#include "core/menu/memorycard/menu_slots.h"
#include "core/system/virtual_slot.h"

void setConfirmDialogPosition(float param_0, float param_1);
extern "C" void clearCardIconModel(int index);

// The menu's dispatch tables are defined with the other menu tables; a comment item
// abandoned while it is built only has its action item to destroy.
__asm__(".globl _vt$Q29gt2k_menu23MemorycardOperationMenu$Q29gt2k_menut4List1ZQ29gt2k_menu18MemorycardMenuItem\n"
        "_vt$Q29gt2k_menu23MemorycardOperationMenu$Q29gt2k_menut4List1ZQ29gt2k_menu18MemorycardMenuItem = memorycardOperationMenuListVtable");
__asm__("_$_Q29gt2k_menu11CommentMenu = destroyMcMenuItemBase__9gt2k_menuPvi");

namespace gt2k_menu {

extern template class List<MemorycardFile>;
extern template class List<MemorycardMenuItem>;

static inline void deleteMcMenuItemHelper(void *item, int flags) {
    destroyMcMenuItemBase__9gt2k_menuPvi(item, 0);
    if (flags & 1) {
        initMcMenuB(item);
    }
}

} // namespace gt2k_menu

extern "C" {

int slotReady(void *);
long pollAction(void *raw, void *control);

extern char memorycardOperationMenuListVtable[];
extern char memorycardOperationMenuVtable[];
extern const VirtualSlot confirmMenuListTable[] __asm__("_vt$Q29gt2k_menu11ConfirmMenu$Q29gt2k_menut4List1ZQ29gt2k_menu18MemorycardMenuItem");
extern const VirtualSlot confirmMenuTable[] __asm__("_vt$Q29gt2k_menu11ConfirmMenu");

} // extern "C"

namespace gt2k_menu {

float confirmDialogX = 320.0f;
float confirmDialogY = 180.0f;

ResourceItem *findGroupItem(const char *name, const ResourceGroup *group);

inline ConfirmMenu::ConfirmMenu(MemorycardControl *ctrl, const char *name, const char *windowName,
                                const char *iconName, float x, float y, int allowCancel)
    : MemorycardLayerMenu(0, allowCancel, reinterpret_cast<PageResources *>(ctrl->screen()->layout),
                          ctrl->screen()->layers[ctrl->screen()->currentLayer], name, windowName) {
    const ResourceGroup *group = reinterpret_cast<PageResources *>(ctrl->screen()->layout)->findGroup(name);
    const MemorycardLayerBounds *icon = reinterpret_cast<const MemorycardLayerBounds *>(
        findGroupItem(iconName, group));
    float panelLeft = m_panel->x;
    float panelTop = m_panel->y;
    float panelWidth = m_panel->width;
    float panelHeight = m_panel->height;
    float panelX = panelLeft + panelWidth * 0.5f;
    float panelY = 448.0f - (panelTop + panelHeight * 0.5f);

    float left = icon->x;
    float top = icon->y;
    float width = icon->width;
    float height = icon->height;
    float iconX = left + width * 0.5f;
    float iconY = 448.0f - (top + height * 0.5f);

    float dx = iconX - panelX;
    float dy = iconY - panelY;
    reinterpret_cast<MemorycardLayerMenuItem *>(this)->setPosition(x, y);
    ctrl->setIconPosition(x + dx, y + dy);
}

struct CardDirectory;
int deleteDirectory(CardDirectory *, int, void (*)(float, void *), void *);
int renameCardThumbnail(MemorycardFile *, int, const char *, void (*)(void *, float), void *);
void clearMcSlotsView(void *);
void refreshMcSlotsSelection(char *);

int copyDirectory(CardDirectory *, int, int, int, int, void (*)(float, void *), void *);

void *findChild(const char *name, const ResourceGroup *group);

// The menu opened on a card file, by what the file allows.
enum OperationMenuKind {
    OPERATION_MENU_GAME_FILE,
    OPERATION_MENU_OTHER_GAME_FILE,
    OPERATION_MENU_FOREIGN_FILE,
    OPERATION_MENU_NEW_FILE
};

} // namespace gt2k_menu

__asm__(".comm __tiQ29gt2k_menu8LoadMenu,12,8\n"
        ".comm __tiQ29gt2k_menu13OverwriteMenu,12,8\n"
        ".comm __tiQ29gt2k_menu8SaveMenu,12,8\n"
        ".comm __tiQ29gt2k_menu17CommentChangeMenu,12,8\n"
        ".comm __tiQ29gt2k_menu11CommentMenu,12,8\n"
        ".comm __tiQ29gt2k_menu10DeleteMenu,12,8\n"
        ".comm __tiQ29gt2k_menu8CopyMenu,12,8\n"
        ".comm __tiQ29gt2k_menu23MemorycardOperationMenu,16,16\n"
        ".comm __tiQ29gt2k_menu15LoadWorkingMenu,12,8\n"
        ".comm __tiQ29gt2k_menu15SaveWorkingMenu,12,8\n"
        ".comm __tiQ29gt2k_menu24CommentChangeWorkingMenu,12,8\n"
        ".comm __tiQ29gt2k_menu17DeleteWorkingMenu,12,8\n"
        ".comm __tiQ29gt2k_menu15CopyWorkingMenu,12,8\n"
        ".comm __tiQ29gt2k_menu11ConfirmMenu,16,16");

extern "C" {

extern const RttiBaseDesc operationLayerBases[];

extern int rtti_ti_LoadMenu[3] __asm__("__tiQ29gt2k_menu8LoadMenu");
void *rtti_tf_LoadMenu() __asm__("__tfQ29gt2k_menu8LoadMenu");

extern int rtti_ti_OverwriteMenu[3] __asm__("__tiQ29gt2k_menu13OverwriteMenu");
void *rtti_tf_OverwriteMenu() __asm__("__tfQ29gt2k_menu13OverwriteMenu");

extern int rtti_ti_SaveMenu[3] __asm__("__tiQ29gt2k_menu8SaveMenu");
void *rtti_tf_SaveMenu() __asm__("__tfQ29gt2k_menu8SaveMenu");

extern int rtti_ti_CommentChangeMenu[3] __asm__("__tiQ29gt2k_menu17CommentChangeMenu");
void *rtti_tf_CommentChangeMenu() __asm__("__tfQ29gt2k_menu17CommentChangeMenu");

extern int rtti_ti_CommentMenu[3] __asm__("__tiQ29gt2k_menu11CommentMenu");
void *rtti_tf_CommentMenu() __asm__("__tfQ29gt2k_menu11CommentMenu");

extern int rtti_ti_DeleteMenu[3] __asm__("__tiQ29gt2k_menu10DeleteMenu");
void *rtti_tf_DeleteMenu() __asm__("__tfQ29gt2k_menu10DeleteMenu");

extern int rtti_ti_CopyMenu[3] __asm__("__tiQ29gt2k_menu8CopyMenu");
void *rtti_tf_CopyMenu() __asm__("__tfQ29gt2k_menu8CopyMenu");

extern int rtti_ti_MemorycardOperationMenu[4] __asm__("__tiQ29gt2k_menu23MemorycardOperationMenu");
void *rtti_tf_MemorycardOperationMenu() __asm__("__tfQ29gt2k_menu23MemorycardOperationMenu");

extern int rtti_ti_LoadWorkingMenu[3] __asm__("__tiQ29gt2k_menu15LoadWorkingMenu");
extern int rtti_ti_SaveWorkingMenu[3] __asm__("__tiQ29gt2k_menu15SaveWorkingMenu");
extern int rtti_ti_CommentChangeWorkingMenu[3] __asm__("__tiQ29gt2k_menu24CommentChangeWorkingMenu");
extern int rtti_ti_DeleteWorkingMenu[3] __asm__("__tiQ29gt2k_menu17DeleteWorkingMenu");
extern int rtti_ti_CopyWorkingMenu[3] __asm__("__tiQ29gt2k_menu15CopyWorkingMenu");
extern int rtti_ti_ConfirmMenu[4] __asm__("__tiQ29gt2k_menu11ConfirmMenu");

int processEntry(gt2k_menu::CardDirectory *directory, int port, int *outClusters);

inline void destroyConfirmMenu(CardMenuLayout *windowObj, int flags)
{
    windowObj->list.dispatch = confirmMenuListTable;
    windowObj->item.dispatch = confirmMenuTable;
    destroyLayerMenu(windowObj, 0);
    if (flags & 1)
        gt2k_menu::initMcMenuB(windowObj);
}

} // extern "C"

namespace gt2k_menu {

int checkFileExists(const MemorycardFile *file, int port);

struct OperationWorkingDeferred {
    static void *confirmTypeInfo() __asm__("__tfQ29gt2k_menu11ConfirmMenu");
    static void *copyWorkingTypeInfo() __asm__("__tfQ29gt2k_menu15CopyWorkingMenu");
    static void *deleteWorkingTypeInfo() __asm__("__tfQ29gt2k_menu17DeleteWorkingMenu");
    static void *commentChangeWorkingTypeInfo() __asm__("__tfQ29gt2k_menu24CommentChangeWorkingMenu");
    static void *saveWorkingTypeInfo() __asm__("__tfQ29gt2k_menu15SaveWorkingMenu");
    static void *loadWorkingTypeInfo() __asm__("__tfQ29gt2k_menu15LoadWorkingMenu");
};

struct CopyWorkingMenuBody {
    unsigned char m_base[sizeof(MemorycardMenuItemItem)];
    MemorycardLayerMenu *m_child;
    int m_overwrite;
    int m_format;
    long run(MemorycardControl *ctrl)
        __asm__("run__Q29gt2k_menu15CopyWorkingMenuPQ29gt2k_menu17MemorycardControl");
};

struct DeleteWorkingMenuBody {
    unsigned char m_base[sizeof(MemorycardMenuItemItem)];
    MemorycardLayerMenu *m_child;
    long run(MemorycardControl *ctrl)
        __asm__("run__Q29gt2k_menu17DeleteWorkingMenuPQ29gt2k_menu17MemorycardControl");
};

struct CommentChangeWorkingMenuBody {
    unsigned char m_base[sizeof(MemorycardMenuItemItem)];
    MemorycardLayerMenu *m_child;
    long run(MemorycardControl *ctrl)
        __asm__("run__Q29gt2k_menu24CommentChangeWorkingMenuPQ29gt2k_menu17MemorycardControl");
};

struct SaveWorkingMenuBody {
    unsigned char m_base[sizeof(MemorycardMenuItemItem)];
    MemorycardLayerMenu *m_child;
    int m_newFile;
    int m_format;
    static void reportFirstHalf(MemorycardOperation *operation, float value)
        __asm__("reportFirstHalf__Q29gt2k_menu15SaveWorkingMenuPQ29gt2k_menu19MemorycardOperationf");
    static void reportSecondHalf(MemorycardOperation *operation, float value)
        __asm__("reportSecondHalf__Q29gt2k_menu15SaveWorkingMenuPQ29gt2k_menu19MemorycardOperationf");
    long run(MemorycardControl *ctrl)
        __asm__("run__Q29gt2k_menu15SaveWorkingMenuPQ29gt2k_menu17MemorycardControl");
};

struct LoadWorkingMenuBody {
    unsigned char m_base[sizeof(MemorycardMenuItemItem)];
    MemorycardLayerMenu *m_child;
    int m_state;
    long run(MemorycardControl *ctrl)
        __asm__("run__Q29gt2k_menu15LoadWorkingMenuPQ29gt2k_menu17MemorycardControl");
};

struct ControlLoadedMetaView {
    unsigned char pad[sizeof(((MemorycardOperation *)0)->workspace) - 0x3c];
    MemorycardGT3File::LoadedMetadata *loadedMetadata;
};

inline void *OperationWorkingDeferred::confirmTypeInfo() {
    if (!rtti_ti_ConfirmMenu[0]) {
        rtti_tf_MemorycardLayerMenu();
        __rtti_class(rtti_ti_ConfirmMenu, memorycardOperationMenuListVtable + 0x1c8, operationLayerBases, 1);
    }
    return rtti_ti_ConfirmMenu;
}

inline void destroyCopyWorkingMenu(void *item, int flags) { deleteMcMenuItemHelper(item, flags); }

inline void *OperationWorkingDeferred::copyWorkingTypeInfo() {
    if (!rtti_ti_CopyWorkingMenu[0]) {
        rtti_tf_MemorycardLayerMenuItem();
        __rtti_si(rtti_ti_CopyWorkingMenu, memorycardOperationMenuListVtable + 0x1a8, rtti_ti_MemorycardLayerMenuItem);
    }
    return rtti_ti_CopyWorkingMenu;
}

inline long CopyWorkingMenuBody::run(MemorycardControl *ctrl) {
    ctrl->resetProgress();
    m_child = new ConfirmMenu(ctrl, "working", "working_window", "working_icon_face",
                              confirmDialogX, confirmDialogY, 0);
    PageResources *res = reinterpret_cast<PageResources *>(ctrl->screen()->layout);
    Item *working = new Item("working_text_copy", res);
    Item *warning = new Item("working_text_warning", res);
    ResourceItem *node = res->groupItem("working_bar_base", "hidden");
    Item *bar = reinterpret_cast<PageResourcesBuilder *>(res)->createFromNode(
        reinterpret_cast<const PmbNamedNode *>(node), reinterpret_cast<int>(m_child->window()), 0);
    attachCardLayerItem(m_child, working);
    attachCardLayerItem(m_child, warning);
    attachCardLayerItem(m_child, bar);
    ctrl->pauseManagers();
    MemorycardFile *file = ctrl->selectedFile();
    int port = ctrl->currentPort();
    int dest = ctrl->otherPort();
    if (file && port >= 0 && dest >= 0) {
        if (mcRefreshSlot(port))
            return MenuResponse(11, reinterpret_cast<int>(new MemorycardReadErrorDialog(
                ctrl, confirmDialogX, confirmDialogY, 0, 0))).value;
        if (mcRefreshSlot(dest))
            return MenuResponse(11, reinterpret_cast<int>(new MemorycardWriteErrorDialog(
                ctrl, confirmDialogX, confirmDialogY))).value;
        if (!copyDirectory(reinterpret_cast<CardDirectory *>(file), port, dest, m_overwrite, m_format,
                           reinterpret_cast<void (*)(float, void *)>(MemorycardOperationMenu::reportProgress), ctrl)) {
            if (mcGetResult(port))
                return MenuResponse(11, reinterpret_cast<int>(new MemorycardReadErrorDialog(
                    ctrl, confirmDialogX, confirmDialogY, 0, 0))).value;
            return MenuResponse(11, reinterpret_cast<int>(new MemorycardWriteErrorDialog(
                ctrl, confirmDialogX, confirmDialogY))).value;
        }
    }
    playMenuSe(7);
    working->onScript(0);
    warning->onScript(0);
    attachCardLayerItem(m_child, new Item("working_text_complete", res));
    setPageMode(4);
    bar->markDead();
    Object *window = m_child->window();
    m_child->addItem(new MemorycardCancelItem(res, window, "working_m_ok", 7));
    MemorycardFileManagerBase *manager = ctrl->otherManager();
    if (manager)
        manager->buildDirectory();
    ctrl->resumeManagers();
    return MenuResponse(0, 10).value;
}

class CopyConfirmation {
    unsigned char m_base[sizeof(MemorycardMenuItemItem)];
    MemorycardLayerMenu *m_child;
    void showReadError(MemorycardControl *ctrl);
    int checkDestination(MemorycardControl *ctrl, int &overwrite, int &format);
    inline long openConfirmBody(MemorycardControl *ctrl);

public:
    long openConfirm(MemorycardControl *ctrl);
};

inline void CopyConfirmation::showReadError(MemorycardControl *ctrl) {
    delete m_child;
    m_child = new MemorycardReadErrorDialog(ctrl, static_cast<int>(confirmDialogX),
                                            static_cast<int>(confirmDialogY), 0, 0);
}

// Replaces the confirmation with an error dialog and returns 0 when the copy cannot go ahead.
inline int CopyConfirmation::checkDestination(MemorycardControl *ctrl, int &overwrite, int &format) {
    overwrite = format = 0;
    MemorycardFile *file = ctrl->selectedFile();
    int port = ctrl->otherPort();
    if (file && port >= 0) {
        if (!mcGetFormatted(port)) {
            format = 1;
            return 1;
        }
        int exists = checkFileExists(file, port);
        if (exists < 0) {
            showReadError(ctrl);
            return 0;
        }
        overwrite = exists == 1;
        int reclaimed = 0;
        if (overwrite && !processEntry(reinterpret_cast<CardDirectory *>(file), port, &reclaimed)) {
            showReadError(ctrl);
            return 0;
        }
        int freeClusters = mcGetFreeClusters(port);
        int need = file->status() - reclaimed;
        if (freeClusters - 2 < need && need > 0) {
            delete m_child;
            m_child = new NoSpaceDialog(reinterpret_cast<NoSpaceMenuState *>(ctrl),
                                        static_cast<int>(confirmDialogX), static_cast<int>(confirmDialogY), need);
            return 0;
        }
    }
    return 1;
}

inline long CopyConfirmation::openConfirmBody(MemorycardControl *ctrl) {
    clearCardIconModel(0);
    m_child = new ConfirmMenu(ctrl, "confirm", "confirm_window", "confirm_icon_face",
                              confirmDialogX, confirmDialogY);
    ctrl->pauseManagers();
    int overwrite = 0;
    int format = 0;
    int ready = checkDestination(ctrl, overwrite, format);
    int destination = ctrl->otherPort();
    if (destination >= 0 && mcRefreshSlot(destination)) {
        delete m_child;
        m_child = 0;
        ctrl->resumeManagers();
        return MenuResponse(0, 0).value;
    }
    int source = ctrl->currentPort();
    if (source >= 0 && mcRefreshSlot(source)) {
        delete m_child;
        m_child = 0;
        ctrl->resumeManagers();
        return MenuResponse(0, 0).value;
    }
    ctrl->resumeManagers();
    if (ready) {
        PageResources *res = reinterpret_cast<PageResources *>(ctrl->screen()->layout);
        Object *win = m_child->window();
        m_child->addItem(new CopyWorkingMenu(res, win, "confirm_m_ok", overwrite, format));
        m_child->addItem(new MemorycardCancelItem(res, win, "confirm_m_cancel", 10));
        copyMcMenuState(reinterpret_cast<int *>(m_child));
        if (!overwrite) {
            if (!format) {
                attachCardLayerItem(m_child, new Item("confirm_text_copy", res));
            } else {
                char name[64];
                pdistd::sprintf(name, "confirm_text_format_copy_%d", ctrl->otherPort() == 0 ? 1 : 2);
                attachCardLayerItem(m_child, new Item(name, res));
                attachCardLayerItem(m_child, new Item("confirm_text_approve", res));
            }
        } else {
            attachCardLayerItem(m_child, new Item("confirm_text_same_file", res));
            attachCardLayerItem(m_child, new Item("confirm_text_overwrite", res));
        }
        IconPreviewFile *file = static_cast<IconPreviewFile *>(ctrl->selectedFile());
        int port = ctrl->currentPort();
        if (file && port >= 0)
            file->loadIcon(port, 1);
    }
    return MenuResponse(0, 10).value;
}

inline void destroyDeleteWorkingMenu(void *item, int flags) { deleteMcMenuItemHelper(item, flags); }

inline void *OperationWorkingDeferred::deleteWorkingTypeInfo() {
    if (!rtti_ti_DeleteWorkingMenu[0]) {
        rtti_tf_MemorycardLayerMenuItem();
        __rtti_si(rtti_ti_DeleteWorkingMenu, memorycardOperationMenuListVtable + 0x170, rtti_ti_MemorycardLayerMenuItem);
    }
    return rtti_ti_DeleteWorkingMenu;
}

inline long DeleteWorkingMenuBody::run(MemorycardControl *ctrl) {
    ctrl->resetProgress();
    m_child = new ConfirmMenu(ctrl, "working", "working_window", "working_icon_face",
                              confirmDialogX, confirmDialogY, 0);
    PageResources *res = reinterpret_cast<PageResources *>(ctrl->screen()->layout);
    Item *working = new Item("working_text_delete", res);
    Item *warning = new Item("working_text_warning", res);
    ResourceItem *node = res->groupItem("working_bar_base", "hidden");
    Item *bar = reinterpret_cast<PageResourcesBuilder *>(res)->createFromNode(
        reinterpret_cast<const PmbNamedNode *>(node), reinterpret_cast<int>(m_child->window()), 0);
    attachCardLayerItem(m_child, working);
    attachCardLayerItem(m_child, warning);
    attachCardLayerItem(m_child, bar);
    ctrl->pauseManagers();
    MemorycardFile *file = ctrl->selectedFile();
    int port = ctrl->currentPort();
    if (file && port >= 0) {
        if (mcRefreshSlot(port))
            return MenuResponse(11, reinterpret_cast<int>(new MemorycardWriteErrorDialog(
                ctrl, confirmDialogX, confirmDialogY))).value;
        if (!deleteDirectory(reinterpret_cast<CardDirectory *>(file), port,
                             reinterpret_cast<void (*)(float, void *)>(MemorycardOperationMenu::reportProgress), ctrl))
            return MenuResponse(11, reinterpret_cast<int>(new MemorycardWriteErrorDialog(
                ctrl, confirmDialogX, confirmDialogY))).value;
    }
    playMenuSe(7);
    working->onScript(0);
    warning->onScript(0);
    attachCardLayerItem(m_child, new Item("working_text_complete", res));
    setPageMode(4);
    bar->markDead();
    Object *window = m_child->window();
    m_child->addItem(new MemorycardCancelItem(res, window, "working_m_ok", 7));
    clearMcSlotsView(ctrl->slots());
    MemorycardFileManagerBase *manager = ctrl->currentManager();
    if (manager) {
        // Japan rebuilds the directory after a deletion. Later versions update it in place.
#if !GT3_SAVED_GAME_RESUME
        manager->buildDirectory();
#else
        manager->updateDirectory();
#endif
    }
    refreshMcSlotsSelection(reinterpret_cast<char *>(ctrl->slots()));
    ctrl->resumeManagers();
    return MenuResponse(0, 10).value;
}

class DeleteConfirmation {
    unsigned char m_base[sizeof(MemorycardMenuItemItem)];
    MemorycardLayerMenu *m_child;
    inline long openConfirmBody(MemorycardControl *ctrl);
public:
    long openConfirm(MemorycardControl *ctrl);
};

inline long DeleteConfirmation::openConfirmBody(MemorycardControl *ctrl) {
    clearCardIconModel(0);
    m_child = new ConfirmMenu(ctrl, "confirm", "confirm_window", "confirm_icon_face",
                              confirmDialogX, confirmDialogY);
    PageResources *res = reinterpret_cast<PageResources *>(ctrl->screen()->layout);
    Object *win = m_child->window();
    m_child->addItem(new DeleteWorkingMenu(res, win, "confirm_m_ok"));
    m_child->addItem(new MemorycardCancelItem(res, win, "confirm_m_cancel", 10));
    copyMcMenuState(reinterpret_cast<int *>(m_child));
    attachCardLayerItem(m_child, new Item("confirm_text_delete", res));
    IconPreviewFile *file = static_cast<IconPreviewFile *>(ctrl->selectedFile());
    int port = ctrl->currentPort();
    if (file && port >= 0)
        file->loadIcon(port, 2);
    return MenuResponse(0, 10).value;
}

inline void destroyCommentChangeWorkingMenu(void *item, int flags) { deleteMcMenuItemHelper(item, flags); }

inline void *OperationWorkingDeferred::commentChangeWorkingTypeInfo() {
    if (!rtti_ti_CommentChangeWorkingMenu[0]) {
        rtti_tf_MemorycardLayerMenuItem();
        __rtti_si(rtti_ti_CommentChangeWorkingMenu, memorycardOperationMenuListVtable + 0x108, rtti_ti_MemorycardLayerMenuItem);
    }
    return rtti_ti_CommentChangeWorkingMenu;
}

inline long CommentChangeWorkingMenuBody::run(MemorycardControl *ctrl) {
    ctrl->resetProgress();
    m_child = new ConfirmMenu(ctrl, "working", "working_window", "working_icon_face",
                              confirmDialogX, confirmDialogY, 0);
    PageResources *res = reinterpret_cast<PageResources *>(ctrl->screen()->layout);
    Item *working = new Item("working_text_save", res);
    Item *warning = new Item("working_text_warning", res);
    ResourceItem *node = res->groupItem("working_bar_base", "hidden");
    Item *bar = reinterpret_cast<PageResourcesBuilder *>(res)->createFromNode(
        reinterpret_cast<const PmbNamedNode *>(node), reinterpret_cast<int>(m_child->window()), 0);
    attachCardLayerItem(m_child, working);
    attachCardLayerItem(m_child, warning);
    attachCardLayerItem(m_child, bar);
    ctrl->pauseManagers();
    MemorycardFile *file = ctrl->selectedFile();
    int port = ctrl->currentPort();
    MemorycardGT3File *gtFile = dynamic_cast<MemorycardGT3File *>(file);
    if (gtFile && file) {
        if (mcRefreshSlot(port))
            return MenuResponse(11, reinterpret_cast<int>(new MemorycardWriteErrorDialog(
                ctrl, confirmDialogX, confirmDialogY))).value;
        if (!renameCardThumbnail(gtFile, port, ctrl->commentBuffer(),
                                 reinterpret_cast<void (*)(void *, float)>(MemorycardOperationMenu::reportProgress), ctrl))
            return MenuResponse(11, reinterpret_cast<int>(new MemorycardWriteErrorDialog(
                ctrl, confirmDialogX, confirmDialogY))).value;
    }
    playMenuSe(7);
    working->onScript(0);
    warning->onScript(0);
    attachCardLayerItem(m_child, new Item("working_text_complete", res));
    setPageMode(4);
    bar->markDead();
    Object *window = m_child->window();
    m_child->addItem(new MemorycardCancelItem(res, window, "working_m_ok", 4));
    MemorycardFileManagerBase *manager = ctrl->currentManager();
    if (manager)
        manager->buildDirectory();
    ctrl->resumeManagers();
    refreshMcSlotsSelection(reinterpret_cast<char *>(ctrl->slots()));
    return MenuResponse(0, 10).value;
}

struct ActionConfirmView {
    unsigned char m_base[sizeof(MemorycardMenuItemItem)];
    MemorycardLayerMenu *m_child;

    inline long commentChangeOpenConfirm(MemorycardControl *ctrl);
    inline int saveCheckSpace(MemorycardControl *ctrl, int &format);
    inline long saveOpenConfirm(MemorycardControl *ctrl);
    inline long overwriteOpenConfirm(MemorycardControl *ctrl);
    inline long loadOpenConfirm(MemorycardControl *ctrl);
};

inline long ActionConfirmView::commentChangeOpenConfirm(MemorycardControl *ctrl) {
    m_child = new ConfirmMenu(ctrl, "confirm", "confirm_window", "confirm_icon_face",
                              confirmDialogX, confirmDialogY);
    PageResources *res = reinterpret_cast<PageResources *>(ctrl->screen()->layout);
    Object *win = m_child->window();
    m_child->addItem(new CommentChangeWorkingMenu(res, win, "confirm_m_ok"));
    m_child->addItem(new MemorycardCancelItem(res, win, "confirm_m_cancel", 3));
    copyMcMenuState(reinterpret_cast<int *>(m_child));
    attachCardLayerItem(m_child, new Item("confirm_text_name_change", res));
    return MenuResponse(0, 10).value;
}

inline void destroySaveWorkingMenu(void *item, int flags) { deleteMcMenuItemHelper(item, flags); }

inline void *OperationWorkingDeferred::saveWorkingTypeInfo() {
    if (!rtti_ti_SaveWorkingMenu[0]) {
        rtti_tf_MemorycardLayerMenuItem();
        __rtti_si(rtti_ti_SaveWorkingMenu, memorycardOperationMenuListVtable + 0x0c8, rtti_ti_MemorycardLayerMenuItem);
    }
    return rtti_ti_SaveWorkingMenu;
}

inline void SaveWorkingMenuBody::reportFirstHalf(MemorycardOperation *operation, float value) {
    operation->updateProgress(value * 0.5f);
}

inline void SaveWorkingMenuBody::reportSecondHalf(MemorycardOperation *operation, float value) {
    operation->updateProgress(value * 0.5f + 0.5f);
}

inline long SaveWorkingMenuBody::run(MemorycardControl *ctrl) {
    ctrl->resetProgress();
    m_child = new MemorycardLayerMenu(0, 0, reinterpret_cast<PageResources *>(ctrl->screen()->layout),
                                      ctrl->screen()->layers[ctrl->screen()->currentLayer],
                                      "working2", "working2_window");
    reinterpret_cast<MemorycardLayerMenuItem *>(m_child)->setPosition(confirmDialogX, confirmDialogY);
    PageResources *res = reinterpret_cast<PageResources *>(ctrl->screen()->layout);
    Item *working = new Item("working2_text_save", res);
    Item *warning = new Item("working2_text_warning", res);
    ResourceItem *node = res->groupItem("working2_bar_base", "hidden");
    Item *bar = reinterpret_cast<PageResourcesBuilder *>(res)->createFromNode(
        reinterpret_cast<const PmbNamedNode *>(node), reinterpret_cast<int>(m_child->window()), 0);
    attachCardLayerItem(m_child, working);
    attachCardLayerItem(m_child, warning);
    attachCardLayerItem(m_child, bar);
    ctrl->pauseManagers();
    MemorycardFile *file = ctrl->selectedFile();
    int port = ctrl->currentPort();
    MemorycardGT3File *gtFile = dynamic_cast<MemorycardGT3File *>(file);
    if (gtFile && file) {
        if (!m_newFile) {
            gtFile = dynamic_cast<MemorycardGT3File *>(ctrl->sourceFile());
            if (!gtFile)
                return MenuResponse(11, reinterpret_cast<int>(new MemorycardWriteErrorDialog(
                    ctrl, confirmDialogX, confirmDialogY))).value;
            if (mcRefreshSlot(port))
                return MenuResponse(11, reinterpret_cast<int>(new MemorycardWriteErrorDialog(
                    ctrl, confirmDialogX, confirmDialogY))).value;
            if (!deleteDirectory(reinterpret_cast<CardDirectory *>(file), port,
                                 reinterpret_cast<void (*)(float, void *)>(reportFirstHalf), ctrl))
                return MenuResponse(11, reinterpret_cast<int>(new MemorycardWriteErrorDialog(
                    ctrl, confirmDialogX, confirmDialogY))).value;
            file = gtFile;
        }
        *gtFile->metadata() = *ctrl->saveMetadata();
        strcpy(gtFile->comment(), ctrl->commentBuffer());
        if (!static_cast<IconPreviewFile *>(file)->write(port, ctrl->saveData(), ctrl->saveSize(), m_format,
                m_newFile ? MemorycardOperationMenu::reportProgress : reportSecondHalf, ctrl))
            return MenuResponse(11, reinterpret_cast<int>(new MemorycardWriteErrorDialog(
                ctrl, confirmDialogX, confirmDialogY))).value;
    }
    playMenuSe(7);
    working->onScript(0);
    warning->onScript(0);
    attachCardLayerItem(m_child, new Item("working2_text_complete", res));
    setPageMode(4);
    bar->markDead();
    Object *window = m_child->window();
    m_child->addItem(new MemorycardCancelItem(res, window, "working2_m_ok", 5));
    clearMcSlotsView(ctrl->slots());
    MemorycardFileManagerBase *manager = ctrl->currentManager();
    if (manager)
        manager->buildDirectory();
    ctrl->resumeManagers();
    refreshMcSlotsSelection(reinterpret_cast<char *>(ctrl->slots()));
    return MenuResponse(0, 10).value;
}

inline int SaveMenu::checkSpace(MemorycardControl *ctrl, int &format) {
    MemorycardFile *src = ctrl->sourceFile();
    int port = ctrl->currentPort();
    if (port >= 0 && !mcGetFormatted(port)) {
        format = 1;
        return 1;
    }
    if (src && port >= 0) {
        int freeClusters = mcGetFreeClusters(port);
        int need = src->status();
        if (freeClusters - 2 < need) {
            delete m_child;
            m_child = new NoSpaceDialog(reinterpret_cast<NoSpaceMenuState *>(ctrl),
                                        static_cast<int>(confirmDialogX), static_cast<int>(confirmDialogY), need);
            return 0;
        }
    }
    return 1;
}

inline int ActionConfirmView::saveCheckSpace(MemorycardControl *ctrl, int &format) {
    MemorycardFile *src = ctrl->sourceFile();
    int port = ctrl->currentPort();
    if (port >= 0 && !mcGetFormatted(port)) {
        format = 1;
        return 1;
    }
    if (src && port >= 0) {
        int freeClusters = mcGetFreeClusters(port);
        int need = src->status();
        if (freeClusters - 2 < need) {
            delete m_child;
            m_child = new NoSpaceDialog(reinterpret_cast<NoSpaceMenuState *>(ctrl),
                                        static_cast<int>(confirmDialogX), static_cast<int>(confirmDialogY), need);
            return 0;
        }
    }
    return 1;
}

inline long ActionConfirmView::saveOpenConfirm(MemorycardControl *ctrl) {
    m_child = new MemorycardLayerMenu(0, 1, reinterpret_cast<PageResources *>(ctrl->screen()->layout),
                                      ctrl->screen()->layers[ctrl->screen()->currentLayer], "confirm2", "confirm2_window");
    reinterpret_cast<MemorycardLayerMenuItem *>(m_child)->setPosition(confirmDialogX, confirmDialogY);
    int format = 0;
    if (saveCheckSpace(ctrl, format)) {
        PageResources *res = reinterpret_cast<PageResources *>(ctrl->screen()->layout);
        Object *win = m_child->window();
        m_child->addItem(new SaveWorkingMenu(res, win, "confirm2_m_ok", 1, format));
        m_child->addItem(new MemorycardCancelItem(res, win, "confirm2_m_cancel", 10));
        if (!format) {
            attachCardLayerItem(m_child, new Item("confirm2_text_save", res));
        } else {
            copyMcMenuState(reinterpret_cast<int *>(m_child));
            char name[64];
            pdistd::sprintf(name, "confirm2_text_format_save_%d", ctrl->currentPort() == 0 ? 1 : 2);
            attachCardLayerItem(m_child, new Item(name, res));
            attachCardLayerItem(m_child, new Item("confirm2_text_approve", res));
        }
    }
    return MenuResponse(0, 10).value;
}

inline long ActionConfirmView::overwriteOpenConfirm(MemorycardControl *ctrl) {
    int nospace = 0;
    m_child = new MemorycardLayerMenu(0, 1, reinterpret_cast<PageResources *>(ctrl->screen()->layout),
                                      ctrl->screen()->layers[ctrl->screen()->currentLayer], "confirm2", "confirm2_window");
    reinterpret_cast<MemorycardLayerMenuItem *>(m_child)->setPosition(confirmDialogX, confirmDialogY);
    MemorycardFile *src = ctrl->sourceFile();
    MemorycardFile *dst = ctrl->selectedFile();
    int port = ctrl->currentPort();
    if (src && dst && port >= 0) {
        int freeClusters = mcGetFreeClusters(port);
        int need = src->status() - dst->status();
        if (freeClusters - 2 < need && need > 0) {
            delete m_child;
            m_child = new NoSpaceDialog(reinterpret_cast<NoSpaceMenuState *>(ctrl),
                                        static_cast<int>(confirmDialogX), static_cast<int>(confirmDialogY), need);
            nospace = 1;
        }
    }
    if (!nospace) {
        PageResources *res = reinterpret_cast<PageResources *>(ctrl->screen()->layout);
        Object *win = m_child->window();
        m_child->addItem(new SaveWorkingMenu(res, win, "confirm2_m_ok"));
        m_child->addItem(new MemorycardCancelItem(res, win, "confirm2_m_cancel", 10));
        copyMcMenuState(reinterpret_cast<int *>(m_child));
        attachCardLayerItem(m_child, new Item("confirm2_text_overwrite", res));
    }
    return MenuResponse(0, 10).value;
}

inline void destroyLoadWorkingMenu(void *item, int flags) { deleteMcMenuItemHelper(item, flags); }

inline void *OperationWorkingDeferred::loadWorkingTypeInfo() {
    if (!rtti_ti_LoadWorkingMenu[0]) {
        rtti_tf_MemorycardLayerMenuItem();
        __rtti_si(rtti_ti_LoadWorkingMenu, memorycardOperationMenuListVtable + 0x070, rtti_ti_MemorycardLayerMenuItem);
    }
    return rtti_ti_LoadWorkingMenu;
}

inline long LoadWorkingMenuBody::run(MemorycardControl *ctrl) {
    ctrl->resetProgress();
    m_child = new ConfirmMenu(ctrl, "working", "working_window", "working_icon_face",
                              confirmDialogX, confirmDialogY, 0);
    PageResources *res = reinterpret_cast<PageResources *>(ctrl->screen()->layout);
    Item *working = new Item("working_text_load", res);
    Item *warning = new Item("working_text_warning", res);
    ResourceItem *node = res->groupItem("working2_bar_base", "hidden");
    Item *bar = reinterpret_cast<PageResourcesBuilder *>(res)->createFromNode(
        reinterpret_cast<const PmbNamedNode *>(node), reinterpret_cast<int>(m_child->window()), 0);
    attachCardLayerItem(m_child, working);
    attachCardLayerItem(m_child, warning);
    attachCardLayerItem(m_child, bar);
    ctrl->pauseManagers();
    MemorycardFile *file = ctrl->selectedFile();
    int operation = ctrl->operation();
    int port = ctrl->currentPort();
    const char *name = 0;
    switch (operation) {
    case 12:
    case 17: name = Serialize::replayDataName; break;
    case 19: name = Serialize::ghostDataName; break;
    case 21: name = Serialize::trackDataName; break;
    case 23: name = "SettingSerialize"; break;
    }
    if (file && name) {
        IconPreviewFile *source = static_cast<IconPreviewFile *>(file);
        void *data;
        if (port == 256) {
            data = source->readDemo(MemorycardOperationMenu::reportProgress, ctrl);
        } else {
            if (mcRefreshSlot(port))
                return MenuResponse(11, reinterpret_cast<int>(new MemorycardReadErrorDialog(
                    ctrl, confirmDialogX, confirmDialogY, 0, 0))).value;
            data = source->read(port, MemorycardOperationMenu::reportProgress, ctrl);
            if (data && mcGetLastReadBytes(port) < 16) {
                pdistd::free(data);
                return MenuResponse(11, reinterpret_cast<int>(new MemorycardReadErrorDialog(
                    ctrl, confirmDialogX, confirmDialogY, 1, 0))).value;
            }
        }
        if (data) {
            Serialize::Base *reader = Serialize::createObject(name);
            if (reader->checkVersion(data, ctrl->destination()) > 1) {
                Serialize::destroyObject(reader);
                pdistd::free(data);
                return MenuResponse(11, reinterpret_cast<int>(new MemorycardReadErrorDialog(
                    ctrl, confirmDialogX, confirmDialogY, 0, 1))).value;
            }
            const void *result = reader->unpack(data, ctrl->destination());
            Serialize::destroyObject(reader);
            pdistd::free(data);
            if (!result)
                return MenuResponse(11, reinterpret_cast<int>(new MemorycardReadErrorDialog(
                    ctrl, confirmDialogX, confirmDialogY, 1, 0))).value;
            MemorycardGT3File *gtFile = dynamic_cast<MemorycardGT3File *>(file);
            MemorycardGT3File::LoadedMetadata *out =
                reinterpret_cast<ControlLoadedMetaView *>(ctrl)->loadedMetadata;
            if (out && gtFile) {
                out->data = *gtFile->metadata();
                out->timestamp = *reinterpret_cast<long *>(
                    reinterpret_cast<char *>(gtFile) + 24);
            }
        } else {
            int damaged = 0;
            int error = mcGetResult(port);
            if (error == 2 || error == 0)
                damaged = 1;
            return MenuResponse(11, reinterpret_cast<int>(new MemorycardReadErrorDialog(
                ctrl, confirmDialogX, confirmDialogY, damaged, 0))).value;
        }
    }
    playMenuSe(7);
    working->onScript(0);
    warning->onScript(0);
    attachCardLayerItem(m_child, new Item("working_text_complete", res));
    ctrl->resumeManagers();
    setPageMode(60);
    m_state = 1;
    return MenuResponse(0, 10).value;
}

inline long ActionConfirmView::loadOpenConfirm(MemorycardControl *ctrl) {
    m_child = new ConfirmMenu(ctrl, "confirm", "confirm_window", "confirm_icon_face",
                              confirmDialogX, confirmDialogY);
    PageResources *res = reinterpret_cast<PageResources *>(ctrl->screen()->layout);
    Object *win = m_child->window();
    m_child->addItem(new LoadWorkingMenu(res, win, "confirm_m_ok"));
    m_child->addItem(new MemorycardCancelItem(res, win, "confirm_m_cancel", 10));
    attachCardLayerItem(m_child, new Item("confirm_text_load", res));
    return MenuResponse(0, 10).value;
}

static const char *operationNames[4] = { "operation1", "operation2", "operation3", "operation4" };
static const char *operationWindows[4] = { "op1_window", "op2_window", "op3_window", "op4_window" };

void MemorycardOperationMenu::reportProgress(MemorycardOperation *operation, float value) {
    operation->updateProgress(value);
}

// Fills the menu with the operations the file allows, and puts the player back in the
// comment they were typing when the menu is reopened.
MemorycardOperationMenu::MemorycardOperationMenu(MemorycardControl *control, int op, int resume)
    : MemorycardLayerMenu(1, 1, reinterpret_cast<PageResources *>(control->screen()->layout),
                          control->screen()->layers[control->screen()->currentLayer], operationNames[op],
                          operationWindows[op]) {
    PageResources *res = reinterpret_cast<PageResources *>(control->screen()->layout);
    Object *window = m_window;
    bool confirming = reinterpret_cast<MemorycardControlState *>(control)->isConfirmState();
    bool working = control->isWorking();
    CommentMenu *resumed = 0;
    int mode = reinterpret_cast<MemorycardOperation *>(control)->mode;
    ResourceItem *icon = 0;
    switch (op) {
    case OPERATION_MENU_GAME_FILE:
        if (working) {
            if (mode == MemorycardOperation::Overwrite) {
                addItem(resumed = new OverwriteMenu(res, window, "op1_m_write", resume));
            } else {
                addItem(new OverwriteMenu(res, window, "op1_m_write"));
            }
        } else if (confirming) {
            addItem(new LoadMenu(res, window, "op1_m_load"));
        }
        if (!confirming) {
            addItem(new CopyMenu(res, window, "op1_m_copy"));
            addItem(new DeleteMenu(res, window, "op1_m_delete"));
            if (mode == MemorycardOperation::ChangeComment) {
                addItem(resumed = new CommentChangeMenu(res, window, "op1_m_comment", resume, control));
            } else {
                addItem(new CommentChangeMenu(res, window, "op1_m_comment"));
            }
        }
        icon = findGroupItem("op1_icon_face", res->findGroup(operationNames[op]));
        break;
    case OPERATION_MENU_OTHER_GAME_FILE:
        addItem(new CopyMenu(res, window, "op2_m_copy"));
        addItem(new DeleteMenu(res, window, "op2_m_delete"));
        addItem(resumed = new CommentChangeMenu(res, window, "op2_m_comment", resume, control));
        icon = findGroupItem("op2_icon_face", res->findGroup(operationNames[op]));
        break;
    case OPERATION_MENU_FOREIGN_FILE:
        addItem(new CopyMenu(res, window, "op3_m_copy"));
        addItem(new DeleteMenu(res, window, "op3_m_delete"));
        icon = findGroupItem("op3_icon_face", res->findGroup(operationNames[op]));
        break;
    case OPERATION_MENU_NEW_FILE:
        if (working) {
            addItem(resumed = new SaveMenu(res, window, "op4_m_save", resume));
        }
        icon = findGroupItem("op4_icon_face", res->findGroup(operationNames[op]));
        break;
    }
    if (resume) {
        setCurrent(resumed);
        if (resumed->isEditing()) setMenuOption__Q29gt2k_menu15MenuOptionGroupii(this, 0, 1);
    }
    if (icon) {
        const MemorycardLayerBounds *face = reinterpret_cast<const MemorycardLayerBounds *>(icon);
        float panelLeft = m_panel->x;
        float panelTop = m_panel->y;
        float panelWidth = m_panel->width;
        float panelHeight = m_panel->height;
        float panelX = panelLeft + panelWidth * 0.5f;
        float panelY = 448.0f - (panelTop + panelHeight * 0.5f);
        float left = face->x;
        float top = face->y;
        float width = face->width;
        float height = face->height;
        float iconX = left + width * 0.5f;
        float iconY = 448.0f - (top + height * 0.5f);
        m_offsetX = iconX - panelX;
        m_offsetY = iconY - panelY;
    }
    clearCardIconModel(0);
    const MemorycardLayerBounds *dialog =
        reinterpret_cast<const MemorycardLayerBounds *>(findChild("confirm_window", res->findGroup("confirm")));
    setConfirmDialogPosition(dialog->x + dialog->width * 0.5f, 448.0f - (dialog->y + dialog->height * 0.5f));
}

} // namespace gt2k_menu

extern "C" {

unsigned long updateOperationMenu(void *menuObj, void *control)
{
    gt2k_menu::MemorycardSlot *slot =
        static_cast<gt2k_menu::MemorycardControl *>(control)->currentSlot();
    if (!slot || !slotReady(slot))
        return gt2k_menu::MenuResponse(8, 0).value;
    return static_cast<gt2k_menu::MemorycardOperationMenu *>(menuObj)->MemorycardMenu::update(
        static_cast<gt2k_menu::MemorycardControl *>(control));
}

} // extern "C"

void setConfirmDialogPosition(float param_0, float param_1) {
    gt2k_menu::confirmDialogX = param_0;
    gt2k_menu::confirmDialogY = param_1;
}

namespace gt2k_menu {

long LoadMenu::openConfirm(MemorycardControl *ctrl) {
    return reinterpret_cast<ActionConfirmView *>(this)->loadOpenConfirm(ctrl);
}

} // namespace gt2k_menu

extern "C" void *rtti_tf_LoadMenu() {
    if (!rtti_ti_LoadMenu[0]) {
        rtti_tf_MemorycardLayerMenuItem();
        __rtti_si(rtti_ti_LoadMenu, memorycardOperationMenuListVtable + 0x058, rtti_ti_MemorycardLayerMenuItem);
    }
    return rtti_ti_LoadMenu;
}

namespace gt2k_menu {

void destroyLoadMenu(void *item, int flags) { deleteMcMenuItemHelper(item, flags); }

long OverwriteMenu::openConfirm(MemorycardControl *ctrl) {
    return reinterpret_cast<ActionConfirmView *>(this)->overwriteOpenConfirm(ctrl);
}

void OverwriteMenu::checkSelection(MemorycardControl *control) {
    MemorycardFile *file = control->selectedFile();
    if (!file)
        m_available = 0;
    else
        m_available = file->m_status >= 0;
    m_selected = m_available ^ 1;
}

int OverwriteMenu::isSelectable(MemorycardControl *) const {
    return m_available;
}

void OverwriteMenu::configure(MemorycardOperation *operation) {
    operation->mode = MemorycardOperation::Overwrite;
}

} // namespace gt2k_menu

extern "C" void *rtti_tf_OverwriteMenu() {
    if (!rtti_ti_OverwriteMenu[0]) {
        rtti_tf_CommentMenu();
        __rtti_si(rtti_ti_OverwriteMenu, memorycardOperationMenuListVtable + 0x090, rtti_ti_CommentMenu);
    }
    return rtti_ti_OverwriteMenu;
}

namespace gt2k_menu {

void destroyOverwriteMenu(void *item, int flags) { deleteMcMenuItemHelper(item, flags); }

long SaveMenu::openConfirm(MemorycardControl *ctrl) {
    return reinterpret_cast<ActionConfirmView *>(this)->saveOpenConfirm(ctrl);
}

void SaveMenu::configure(MemorycardOperation *operation) {
    operation->mode = MemorycardOperation::Save;
}

} // namespace gt2k_menu

extern "C" void *rtti_tf_SaveMenu() {
    if (!rtti_ti_SaveMenu[0]) {
        rtti_tf_CommentMenu();
        __rtti_si(rtti_ti_SaveMenu, memorycardOperationMenuListVtable + 0x0b0, rtti_ti_CommentMenu);
    }
    return rtti_ti_SaveMenu;
}

namespace gt2k_menu {

void destroySaveMenu(void *item, int flags) { deleteMcMenuItemHelper(item, flags); }

long CommentChangeMenu::openConfirm(MemorycardControl *ctrl) {
    return reinterpret_cast<ActionConfirmView *>(this)->commentChangeOpenConfirm(ctrl);
}

void CommentChangeMenu::configure(MemorycardOperation *operation) {
    operation->mode = MemorycardOperation::ChangeComment;
}

} // namespace gt2k_menu

extern "C" void *rtti_tf_CommentChangeMenu() {
    if (!rtti_ti_CommentChangeMenu[0]) {
        rtti_tf_CommentMenu();
        __rtti_si(rtti_ti_CommentChangeMenu, memorycardOperationMenuListVtable + 0x0e8, rtti_ti_CommentMenu);
    }
    return rtti_ti_CommentChangeMenu;
}

namespace gt2k_menu {

void destroyCommentChangeMenu(void *item, int flags) { deleteMcMenuItemHelper(item, flags); }

} // namespace gt2k_menu

extern "C" void saveMenuCheckSelection(void) {
}

namespace gt2k_menu {

class CommentEditor : public MemorycardMenuItemItem {
protected:
    MemorycardMenuItem *m_child;
    int m_editing;
    int m_timer;

public:
    virtual ~CommentEditor();
    virtual long update(MemorycardControl *ctrl)
        __asm__("update__Q29gt2k_menu11CommentMenuPQ29gt2k_menu17MemorycardControl");
    virtual void enter(MemorycardControl *ctrl, int selected);
    virtual void leave(MemorycardControl *ctrl, int selected);
    virtual long commitEdit(MemorycardControl *ctrl);
    virtual void onSlot9();
    virtual void onSlot10();
    virtual void startEdit(MemorycardControl *ctrl);
};

long CommentEditor::update(MemorycardControl *ctrl) {
    if (m_child) {
        return pollAction(this, ctrl);
    }
    if (!m_editing) {
        if (ctrl->confirmPressed()) {
            MemorycardGT3File *file = dynamic_cast<MemorycardGT3File *>(ctrl->selectedFile());
            if (file) {
                playMenuSe(7);
                startEdit(ctrl);
                strcpy(ctrl->commentBuffer(), file->comment());
                return MenuResponse(9, 1).value;
            }
        }
    } else if (++m_timer == 4) {
        MemorycardGT3File *file = dynamic_cast<MemorycardGT3File *>(ctrl->selectedFile());
        if (file) {
            strcpy(file->comment(), ctrl->commentBuffer());
        }
        m_editing = 0;
        return commitEdit(ctrl);
    }
    return MenuResponse(0, 0).value;
}

} // namespace gt2k_menu

extern "C" void *rtti_tf_CommentMenu() {
    if (!rtti_ti_CommentMenu[0]) {
        rtti_tf_MemorycardLayerMenuItem();
        __rtti_si(rtti_ti_CommentMenu, memorycardOperationMenuListVtable + 0x130, rtti_ti_MemorycardLayerMenuItem);
    }
    return rtti_ti_CommentMenu;
}

namespace gt2k_menu {

long DeleteConfirmation::openConfirm(MemorycardControl *ctrl) {
    return openConfirmBody(ctrl);
}

int DeleteMenu::isSelectable(MemorycardControl *control) const {
    return control->selectedFile() != 0;
}

} // namespace gt2k_menu

extern "C" void *rtti_tf_DeleteMenu() {
    if (!rtti_ti_DeleteMenu[0]) {
        rtti_tf_MemorycardLayerMenuItem();
        __rtti_si(rtti_ti_DeleteMenu, memorycardOperationMenuListVtable + 0x150, rtti_ti_MemorycardLayerMenuItem);
    }
    return rtti_ti_DeleteMenu;
}

namespace gt2k_menu {

void destroyDeleteMenu(void *item, int flags) { deleteMcMenuItemHelper(item, flags); }

long CopyConfirmation::openConfirm(MemorycardControl *ctrl) {
    return openConfirmBody(ctrl);
}

} // namespace gt2k_menu

extern "C" {

unsigned long updateCopyMenu(ActionItemState *menuObj, void *control)
{
    MenuChild *&child = menuObj->child;
    if (menuObj->enabled || !child)
        return pollAction(menuObj, control);
    if (child) child->destroy();
    child = 0;
    return gt2k_menu::MenuResponse(1, 11).value;
}

} // extern "C"

namespace gt2k_menu {

struct CopyOption {
    char base[20];
    int disabled;
    int reserved[3];
    int enabled;
    static int damaged(char *file) {
        return (*reinterpret_cast<unsigned short *>(file + 44) >> 3) & 1;
    }
    void update(MemorycardControl *control);
};

void CopyOption::update(MemorycardControl *control) {
    MemorycardSlot *slot = control->otherSlot();
    if (!slot) enabled = 0;
    else enabled = slotReady(slot);
    MemorycardFile *file = control->selectedFile();
    if (!file) enabled = 0;
    else {
        char *data = reinterpret_cast<char *>(file);
        enabled = enabled && !damaged(data)
                          && *reinterpret_cast<int *>(data + 88) >= 0;
    }
    disabled = enabled ^ 1;
}

} // namespace gt2k_menu

struct LayerMenuWindowView {
    unsigned char pad_0[36];
    unsigned int window;
};

ee_u64 memorycardLayerMenuWindow(unsigned int param_0) {
    return (int)reinterpret_cast<LayerMenuWindowView *>(param_0)->window;
}

extern "C" void *rtti_tf_CopyMenu() {
    if (!rtti_ti_CopyMenu[0]) {
        rtti_tf_MemorycardLayerMenuItem();
        __rtti_si(rtti_ti_CopyMenu, memorycardOperationMenuListVtable + 0x190, rtti_ti_MemorycardLayerMenuItem);
    }
    return rtti_ti_CopyMenu;
}

namespace gt2k_menu {

void destroyCopyMenu(void *item, int flags) { deleteMcMenuItemHelper(item, flags); }

struct McSlotMenuPosView {
    unsigned char base[0x3c];
    float x;
    float y;
};

float getMcFloat40(const char *p) {
    return reinterpret_cast<const McSlotMenuPosView *>(p)->y;
}

float getMcFloat3c(const char *p) {
    return reinterpret_cast<const McSlotMenuPosView *>(p)->x;
}

} // namespace gt2k_menu

extern "C" {

void *rtti_tf_MemorycardOperationMenu() {
    if (!rtti_ti_MemorycardOperationMenu[0]) {
        rtti_tf_MemorycardLayerMenu();
        __rtti_class(rtti_ti_MemorycardOperationMenu, memorycardOperationMenuListVtable + 0x1e8, operationLayerBases, 1);
    }
    return rtti_ti_MemorycardOperationMenu;
}

void destroyOperationMenu(CardMenuLayout *windowObj, int flags)
{
    windowObj->list.dispatch = memorycardOperationMenuListVtable;
    windowObj->item.dispatch = memorycardOperationMenuVtable;
    destroyLayerMenu(windowObj, 0);
    if (flags & 1)
        gt2k_menu::initMcMenuB(windowObj);
}

unsigned long updateLoadWorkingMenu(ActionItemState *menuObj, void *control)
{
    if (menuObj->enabled)
        return gt2k_menu::MenuResponse(6, 0).value;
    return pollAction(menuObj, control);
}

} // extern "C"

extern "C" {
extern int rtti_ti_MemorycardErrorDialog[4] __asm__("__tiQ29gt2k_menu21MemorycardErrorDialog");
const RttiBaseDesc operationLayerBases[] = {
    { rtti_ti_MemorycardLayerMenu, 0x40000000u },
};
extern const RttiBaseDesc operationErrorBases[] = {
    { rtti_ti_MemorycardErrorDialog, 0x40000000u },
};
} // extern "C"

__asm__(
        ".section .rodata\n"
        ".balign 8\n"
        ".globl _vt$Q29gt2k_menu8LoadMenu\n"
        ".type _vt$Q29gt2k_menu8LoadMenu, @object\n"
        ".size _vt$Q29gt2k_menu8LoadMenu, 88\n"
        "_vt$Q29gt2k_menu8LoadMenu:\n"
        ".long 0x00000000\n"
        ".long __tfQ29gt2k_menu8LoadMenu\n"
        ".long 0x00000000\n"
        ".long destroyLoadMenu__9gt2k_menuPvi\n"
        ".long 0x00000000\n"
        ".long __lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell\n"
        ".long 0x00000000\n"
        ".long __ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell\n"
        ".long 0x00000000\n"
        ".long pollAction\n"
        ".long 0x00000000\n"
        ".long isSelectable__CQ29gt2k_menu22MemorycardMenuItemItemPQ29gt2k_menu17MemorycardControl\n"
        ".long 0x00000000\n"
        ".long updateActionItem__FP14ActionMenuItemPvi\n"
        ".long 0x00000000\n"
        ".long leave__Q29gt2k_menu23MemorycardLayerMenuItemPQ29gt2k_menu17MemorycardControli\n"
        ".long 0x00000000\n"
        ".long openConfirm__Q29gt2k_menu8LoadMenuPQ29gt2k_menu17MemorycardControl\n"
        ".long 0x00000000\n"
        ".long pollCardMenuItem\n"
        ".long 0x00000000\n"
        ".long memorycardLayerMenuItemNoop\n"
        ".globl _vt$Q29gt2k_menu13OverwriteMenu\n"
        ".type _vt$Q29gt2k_menu13OverwriteMenu, @object\n"
        ".size _vt$Q29gt2k_menu13OverwriteMenu, 96\n"
        "_vt$Q29gt2k_menu13OverwriteMenu:\n"
        ".long 0x00000000\n"
        ".long __tfQ29gt2k_menu13OverwriteMenu\n"
        ".long 0x00000000\n"
        ".long destroyOverwriteMenu__9gt2k_menuPvi\n"
        ".long 0x00000000\n"
        ".long __lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell\n"
        ".long 0x00000000\n"
        ".long __ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell\n"
        ".long 0x00000000\n"
        ".long update__Q29gt2k_menu11CommentMenuPQ29gt2k_menu17MemorycardControl\n"
        ".long 0x00000000\n"
        ".long isSelectable__CQ29gt2k_menu13OverwriteMenuPQ29gt2k_menu17MemorycardControl\n"
        ".long 0x00000000\n"
        ".long updateActionItem__FP14ActionMenuItemPvi\n"
        ".long 0x00000000\n"
        ".long leave__Q29gt2k_menu23MemorycardLayerMenuItemPQ29gt2k_menu17MemorycardControli\n"
        ".long 0x00000000\n"
        ".long openConfirm__Q29gt2k_menu13OverwriteMenuPQ29gt2k_menu17MemorycardControl\n"
        ".long 0x00000000\n"
        ".long pollCardMenuItem\n"
        ".long 0x00000000\n"
        ".long checkSelection__Q29gt2k_menu13OverwriteMenuPQ29gt2k_menu17MemorycardControl\n"
        ".long 0x00000000\n"
        ".long configure__Q29gt2k_menu13OverwriteMenuPQ29gt2k_menu19MemorycardOperation\n"
        ".globl _vt$Q29gt2k_menu8SaveMenu\n"
        ".type _vt$Q29gt2k_menu8SaveMenu, @object\n"
        ".size _vt$Q29gt2k_menu8SaveMenu, 96\n"
        "_vt$Q29gt2k_menu8SaveMenu:\n"
        ".long 0x00000000\n"
        ".long __tfQ29gt2k_menu8SaveMenu\n"
        ".long 0x00000000\n"
        ".long destroySaveMenu__9gt2k_menuPvi\n"
        ".long 0x00000000\n"
        ".long __lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell\n"
        ".long 0x00000000\n"
        ".long __ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell\n"
        ".long 0x00000000\n"
        ".long update__Q29gt2k_menu11CommentMenuPQ29gt2k_menu17MemorycardControl\n"
        ".long 0x00000000\n"
        ".long isSelectable__CQ29gt2k_menu22MemorycardMenuItemItemPQ29gt2k_menu17MemorycardControl\n"
        ".long 0x00000000\n"
        ".long updateActionItem__FP14ActionMenuItemPvi\n"
        ".long 0x00000000\n"
        ".long leave__Q29gt2k_menu23MemorycardLayerMenuItemPQ29gt2k_menu17MemorycardControli\n"
        ".long 0x00000000\n"
        ".long openConfirm__Q29gt2k_menu8SaveMenuPQ29gt2k_menu17MemorycardControl\n"
        ".long 0x00000000\n"
        ".long pollCardMenuItem\n"
        ".long 0x00000000\n"
        ".long saveMenuCheckSelection\n"
        ".long 0x00000000\n"
        ".long configure__Q29gt2k_menu8SaveMenuPQ29gt2k_menu19MemorycardOperation\n"
        ".globl _vt$Q29gt2k_menu17CommentChangeMenu\n"
        ".type _vt$Q29gt2k_menu17CommentChangeMenu, @object\n"
        ".size _vt$Q29gt2k_menu17CommentChangeMenu, 96\n"
        "_vt$Q29gt2k_menu17CommentChangeMenu:\n"
        ".long 0x00000000\n"
        ".long __tfQ29gt2k_menu17CommentChangeMenu\n"
        ".long 0x00000000\n"
        ".long destroyCommentChangeMenu__9gt2k_menuPvi\n"
        ".long 0x00000000\n"
        ".long __lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell\n"
        ".long 0x00000000\n"
        ".long __ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell\n"
        ".long 0x00000000\n"
        ".long update__Q29gt2k_menu11CommentMenuPQ29gt2k_menu17MemorycardControl\n"
        ".long 0x00000000\n"
        ".long isSelectable__CQ29gt2k_menu22MemorycardMenuItemItemPQ29gt2k_menu17MemorycardControl\n"
        ".long 0x00000000\n"
        ".long updateActionItem__FP14ActionMenuItemPvi\n"
        ".long 0x00000000\n"
        ".long leave__Q29gt2k_menu23MemorycardLayerMenuItemPQ29gt2k_menu17MemorycardControli\n"
        ".long 0x00000000\n"
        ".long openConfirm__Q29gt2k_menu17CommentChangeMenuPQ29gt2k_menu17MemorycardControl\n"
        ".long 0x00000000\n"
        ".long pollCardMenuItem\n"
        ".long 0x00000000\n"
        ".long saveMenuCheckSelection\n"
        ".long 0x00000000\n"
        ".long configure__Q29gt2k_menu17CommentChangeMenuPQ29gt2k_menu19MemorycardOperation\n"
        ".globl _vt$Q29gt2k_menu10DeleteMenu\n"
        ".type _vt$Q29gt2k_menu10DeleteMenu, @object\n"
        ".size _vt$Q29gt2k_menu10DeleteMenu, 88\n"
        "_vt$Q29gt2k_menu10DeleteMenu:\n"
        ".long 0x00000000\n"
        ".long __tfQ29gt2k_menu10DeleteMenu\n"
        ".long 0x00000000\n"
        ".long destroyDeleteMenu__9gt2k_menuPvi\n"
        ".long 0x00000000\n"
        ".long __lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell\n"
        ".long 0x00000000\n"
        ".long __ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell\n"
        ".long 0x00000000\n"
        ".long pollAction\n"
        ".long 0x00000000\n"
        ".long isSelectable__CQ29gt2k_menu10DeleteMenuPQ29gt2k_menu17MemorycardControl\n"
        ".long 0x00000000\n"
        ".long updateActionItem__FP14ActionMenuItemPvi\n"
        ".long 0x00000000\n"
        ".long leave__Q29gt2k_menu23MemorycardLayerMenuItemPQ29gt2k_menu17MemorycardControli\n"
        ".long 0x00000000\n"
        ".long openConfirm__Q29gt2k_menu18DeleteConfirmationPQ29gt2k_menu17MemorycardControl\n"
        ".long 0x00000000\n"
        ".long pollCardMenuItem\n"
        ".long 0x00000000\n"
        ".long memorycardLayerMenuItemNoop\n"
        ".globl _vt$Q29gt2k_menu8CopyMenu\n"
        ".type _vt$Q29gt2k_menu8CopyMenu, @object\n"
        ".size _vt$Q29gt2k_menu8CopyMenu, 88\n"
        "_vt$Q29gt2k_menu8CopyMenu:\n"
        ".long 0x00000000\n"
        ".long __tfQ29gt2k_menu8CopyMenu\n"
        ".long 0x00000000\n"
        ".long destroyCopyMenu__9gt2k_menuPvi\n"
        ".long 0x00000000\n"
        ".long __lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell\n"
        ".long 0x00000000\n"
        ".long __ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell\n"
        ".long 0x00000000\n"
        ".long updateCopyMenu\n"
        ".long 0x00000000\n"
        ".long memorycardLayerMenuWindow__FUi\n"
        ".long 0x00000000\n"
        ".long updateActionItem__FP14ActionMenuItemPvi\n"
        ".long 0x00000000\n"
        ".long leave__Q29gt2k_menu23MemorycardLayerMenuItemPQ29gt2k_menu17MemorycardControli\n"
        ".long 0x00000000\n"
        ".long openConfirm__Q29gt2k_menu16CopyConfirmationPQ29gt2k_menu17MemorycardControl\n"
        ".long 0x00000000\n"
        ".long pollCardMenuItem\n"
        ".long 0x00000000\n"
        ".long update__Q29gt2k_menu10CopyOptionPQ29gt2k_menu17MemorycardControl\n"
        ".globl memorycardOperationMenuListVtable\n"
        ".type memorycardOperationMenuListVtable, @object\n"
        ".size memorycardOperationMenuListVtable, 24\n"
        "memorycardOperationMenuListVtable:\n"
        ".long 0x0000fff4\n"
        ".long __tfQ29gt2k_menu23MemorycardOperationMenu\n"
        ".long 0x0000fff4\n"
        ".long destroyOperationMenu\n"
        ".long 0x00000000\n"
        ".long sort__Q29gt2k_menu5pListPFPCvPCv_i\n"
        ".globl memorycardOperationMenuVtable\n"
        ".type memorycardOperationMenuVtable, @object\n"
        ".size memorycardOperationMenuVtable, 1832\n"
        ".globl _vt$Q29gt2k_menu23MemorycardOperationMenu\n"
        ".type _vt$Q29gt2k_menu23MemorycardOperationMenu, @object\n"
        ".size _vt$Q29gt2k_menu23MemorycardOperationMenu, 1832\n"
        "memorycardOperationMenuVtable:\n"
        "_vt$Q29gt2k_menu23MemorycardOperationMenu:\n"
        ".long 0x00000000\n"
        ".long __tfQ29gt2k_menu23MemorycardOperationMenu\n"
        ".long 0x00000000\n"
        ".long destroyOperationMenu\n"
        ".long 0x00000000\n"
        ".long __lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell\n"
        ".long 0x00000000\n"
        ".long __ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell\n"
        ".long 0x00000000\n"
        ".long updateOperationMenu\n"
        ".long 0x00000000\n"
        ".long memorycardLayerMenuItemDefaultFlag__Fv\n"
        ".long 0x00000000\n"
        ".long enterLayerMenu\n"
        ".long 0x00000000\n"
        ".long leave__Q29gt2k_menu14MemorycardMenuPQ29gt2k_menu17MemorycardControli\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x616f4c38\n"
        ".long 0x6e654d64\n"
        ".long 0x00000075\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x6f4c3531\n"
        ".long 0x6f576461\n"
        ".long 0x6e696b72\n"
        ".long 0x6e654d67\n"
        ".long 0x00000075\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x764f3331\n"
        ".long 0x72777265\n"
        ".long 0x4d657469\n"
        ".long 0x00756e65\n"
        ".long 0x00000000\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x76615338\n"
        ".long 0x6e654d65\n"
        ".long 0x00000075\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x61533531\n"
        ".long 0x6f576576\n"
        ".long 0x6e696b72\n"
        ".long 0x6e654d67\n"
        ".long 0x00000075\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x6f433731\n"
        ".long 0x6e656d6d\n"
        ".long 0x61684374\n"
        ".long 0x4d65676e\n"
        ".long 0x00756e65\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x6f433432\n"
        ".long 0x6e656d6d\n"
        ".long 0x61684374\n"
        ".long 0x5765676e\n"
        ".long 0x696b726f\n"
        ".long 0x654d676e\n"
        ".long 0x0000756e\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x6f433131\n"
        ".long 0x6e656d6d\n"
        ".long 0x6e654d74\n"
        ".long 0x00000075\n"
        ".long 0x00000000\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x65443031\n"
        ".long 0x6574656c\n"
        ".long 0x756e654d\n"
        ".long 0x00000000\n"
        ".long 0x00000000\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x65443731\n"
        ".long 0x6574656c\n"
        ".long 0x6b726f57\n"
        ".long 0x4d676e69\n"
        ".long 0x00756e65\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x706f4338\n"
        ".long 0x6e654d79\n"
        ".long 0x00000075\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x6f433531\n"
        ".long 0x6f577970\n"
        ".long 0x6e696b72\n"
        ".long 0x6e654d67\n"
        ".long 0x00000075\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x6f433131\n"
        ".long 0x7269666e\n"
        ".long 0x6e654d6d\n"
        ".long 0x00000075\n"
        ".long 0x00000000\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x654d3332\n"
        ".long 0x79726f6d\n"
        ".long 0x64726163\n"
        ".long 0x7265704f\n"
        ".long 0x6f697461\n"
        ".long 0x6e654d6e\n"
        ".long 0x00000075\n"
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
        ".previous\n");

extern "C" {
void slot_pcell_lt() __asm__("__lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell");
void slot_pcell_ne() __asm__("__ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell");
void slot_mc_isSelectable() __asm__("isSelectable__CQ29gt2k_menu22MemorycardMenuItemItemPQ29gt2k_menu17MemorycardControl");
void slot_mc_updateAction() __asm__("updateActionItem__FP14ActionMenuItemPvi");
void slot_mc_leaveLayerItem() __asm__("leave__Q29gt2k_menu23MemorycardLayerMenuItemPQ29gt2k_menu17MemorycardControli");
void slot_mc_pollCardMenuItem() __asm__("pollCardMenuItem");
void slot_mc_layerItemNoop() __asm__("memorycardLayerMenuItemNoop");
void slot_mc_plistSort() __asm__("sort__Q29gt2k_menu5pListPFPCvPCv_i");
void slot_mc_menuUpdate() __asm__("update__Q29gt2k_menu14MemorycardMenuPQ29gt2k_menu17MemorycardControl");
void slot_mc_defaultFlag() __asm__("memorycardLayerMenuItemDefaultFlag__Fv");
void slot_mc_enterLayerMenu() __asm__("enterLayerMenu");
void slot_mc_leaveMenu() __asm__("leave__Q29gt2k_menu14MemorycardMenuPQ29gt2k_menu17MemorycardControli");
void slot_runLoadWorkingMenu() __asm__("run__Q29gt2k_menu15LoadWorkingMenuPQ29gt2k_menu17MemorycardControl");
void slot_runSaveWorkingMenu() __asm__("run__Q29gt2k_menu15SaveWorkingMenuPQ29gt2k_menu17MemorycardControl");
void slot_runCommentChangeWorkingMenu() __asm__("run__Q29gt2k_menu24CommentChangeWorkingMenuPQ29gt2k_menu17MemorycardControl");
void slot_runDeleteWorkingMenu() __asm__("run__Q29gt2k_menu17DeleteWorkingMenuPQ29gt2k_menu17MemorycardControl");
void slot_runCopyWorkingMenu() __asm__("run__Q29gt2k_menu15CopyWorkingMenuPQ29gt2k_menu17MemorycardControl");

extern const VirtualSlot loadWorkingMenuVtable[] __asm__("_vt$Q29gt2k_menu15LoadWorkingMenu") = {
    { 0, 0, reinterpret_cast<void (*)()>(gt2k_menu::OperationWorkingDeferred::loadWorkingTypeInfo) },
    { 0, 0, reinterpret_cast<void (*)()>(gt2k_menu::destroyLoadWorkingMenu) },
    VIRTUAL_SLOT(pcell_lt),
    VIRTUAL_SLOT(pcell_ne),
    { 0, 0, reinterpret_cast<void (*)()>(updateLoadWorkingMenu) },
    VIRTUAL_SLOT(mc_isSelectable),
    VIRTUAL_SLOT(mc_updateAction),
    VIRTUAL_SLOT(mc_leaveLayerItem),
    VIRTUAL_SLOT(runLoadWorkingMenu),
    VIRTUAL_SLOT(mc_pollCardMenuItem),
    VIRTUAL_SLOT(mc_layerItemNoop),
};

extern const VirtualSlot saveWorkingMenuVtable[] __asm__("_vt$Q29gt2k_menu15SaveWorkingMenu") = {
    { 0, 0, reinterpret_cast<void (*)()>(gt2k_menu::OperationWorkingDeferred::saveWorkingTypeInfo) },
    { 0, 0, reinterpret_cast<void (*)()>(gt2k_menu::destroySaveWorkingMenu) },
    VIRTUAL_SLOT(pcell_lt),
    VIRTUAL_SLOT(pcell_ne),
    { 0, 0, reinterpret_cast<void (*)()>(pollAction) },
    VIRTUAL_SLOT(mc_isSelectable),
    VIRTUAL_SLOT(mc_updateAction),
    VIRTUAL_SLOT(mc_leaveLayerItem),
    VIRTUAL_SLOT(runSaveWorkingMenu),
    VIRTUAL_SLOT(mc_pollCardMenuItem),
    VIRTUAL_SLOT(mc_layerItemNoop),
};

extern const VirtualSlot commentChangeWorkingMenuVtable[] __asm__("_vt$Q29gt2k_menu24CommentChangeWorkingMenu") = {
    { 0, 0, reinterpret_cast<void (*)()>(gt2k_menu::OperationWorkingDeferred::commentChangeWorkingTypeInfo) },
    { 0, 0, reinterpret_cast<void (*)()>(gt2k_menu::destroyCommentChangeWorkingMenu) },
    VIRTUAL_SLOT(pcell_lt),
    VIRTUAL_SLOT(pcell_ne),
    { 0, 0, reinterpret_cast<void (*)()>(pollAction) },
    VIRTUAL_SLOT(mc_isSelectable),
    VIRTUAL_SLOT(mc_updateAction),
    VIRTUAL_SLOT(mc_leaveLayerItem),
    VIRTUAL_SLOT(runCommentChangeWorkingMenu),
    VIRTUAL_SLOT(mc_pollCardMenuItem),
    VIRTUAL_SLOT(mc_layerItemNoop),
};

extern const VirtualSlot deleteWorkingMenuVtable[] __asm__("_vt$Q29gt2k_menu17DeleteWorkingMenu") = {
    { 0, 0, reinterpret_cast<void (*)()>(gt2k_menu::OperationWorkingDeferred::deleteWorkingTypeInfo) },
    { 0, 0, reinterpret_cast<void (*)()>(gt2k_menu::destroyDeleteWorkingMenu) },
    VIRTUAL_SLOT(pcell_lt),
    VIRTUAL_SLOT(pcell_ne),
    { 0, 0, reinterpret_cast<void (*)()>(pollAction) },
    VIRTUAL_SLOT(mc_isSelectable),
    VIRTUAL_SLOT(mc_updateAction),
    VIRTUAL_SLOT(mc_leaveLayerItem),
    VIRTUAL_SLOT(runDeleteWorkingMenu),
    VIRTUAL_SLOT(mc_pollCardMenuItem),
    VIRTUAL_SLOT(mc_layerItemNoop),
};

extern const VirtualSlot copyWorkingMenuVtable[] __asm__("_vt$Q29gt2k_menu15CopyWorkingMenu") = {
    { 0, 0, reinterpret_cast<void (*)()>(gt2k_menu::OperationWorkingDeferred::copyWorkingTypeInfo) },
    { 0, 0, reinterpret_cast<void (*)()>(gt2k_menu::destroyCopyWorkingMenu) },
    VIRTUAL_SLOT(pcell_lt),
    VIRTUAL_SLOT(pcell_ne),
    { 0, 0, reinterpret_cast<void (*)()>(pollAction) },
    VIRTUAL_SLOT(mc_isSelectable),
    VIRTUAL_SLOT(mc_updateAction),
    VIRTUAL_SLOT(mc_leaveLayerItem),
    VIRTUAL_SLOT(runCopyWorkingMenu),
    VIRTUAL_SLOT(mc_pollCardMenuItem),
    VIRTUAL_SLOT(mc_layerItemNoop),
};

extern const VirtualSlot confirmMenuListTable[] __asm__("_vt$Q29gt2k_menu11ConfirmMenu$Q29gt2k_menut4List1ZQ29gt2k_menu18MemorycardMenuItem") = {
    { (short)0xfff4, 0, reinterpret_cast<void (*)()>(gt2k_menu::OperationWorkingDeferred::confirmTypeInfo) },
    { (short)0xfff4, 0, reinterpret_cast<void (*)()>(destroyConfirmMenu) },
    VIRTUAL_SLOT(mc_plistSort),
};

extern const VirtualSlot confirmMenuTable[] __asm__("_vt$Q29gt2k_menu11ConfirmMenu") = {
    { 0, 0, reinterpret_cast<void (*)()>(gt2k_menu::OperationWorkingDeferred::confirmTypeInfo) },
    { 0, 0, reinterpret_cast<void (*)()>(destroyConfirmMenu) },
    VIRTUAL_SLOT(pcell_lt),
    VIRTUAL_SLOT(pcell_ne),
    VIRTUAL_SLOT(mc_menuUpdate),
    VIRTUAL_SLOT(mc_defaultFlag),
    VIRTUAL_SLOT(mc_enterLayerMenu),
    VIRTUAL_SLOT(mc_leaveMenu),
};
} // extern "C"

#define GT3_EMIT_OPERATOR_DIRECT
#include "core/menu/operator_base.h"
