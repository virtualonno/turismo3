#define GT3_EMIT_MEMORYCARD_CONTROL_RTTI
#include "core/menu/operator_base.h"
#include "core/menu/rtti_base_desc.h"
#include "core/menu/memorycard/dialog_helpers.h"
#include "core/menu/memorycard/error_dialog.h"
#include "core/menu/memorycard/menu_slots.h"
#include "core/menu/object.h"
#include "core/menu/page_resources.h"
#include "core/save/memory_card.h"
#include "core/system/pdistd_print_format.h"
#include "core/system/virtual_slot.h"
#include "core/menu/object_layouts.h"
#include "core/menu/operator_list.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/memorycard_file_list_type.h"
#include "core/menu/memorycard_manager_base_type.h"
#include "core/garage/garage_car_list.h"
#include "core/menu/memorycard/control.h"
#include "core/menu/memorycard_menu_item_cell_type.h"

namespace gt2k_menu {
extern template class List<MemorycardMenuItem>;
}

namespace gt2k_menu {

static inline void deleteMcMenuItemHelper(void *item, int flags) {
    destroyMcMenuItemBase__9gt2k_menuPvi(item, 0);
    if (flags & 1) {
        initMcMenuB(item);
    }
}

} // namespace gt2k_menu

extern "C" {

char *constructErrorDialog(void *self, int a, int b, int c, const char *opName, const char *windowName)
    __asm__("__Q29gt2k_menu21MemorycardErrorDialogPQ29gt2k_menu17MemorycardControliiPCcT4");

const void *findPageItemResourceTexture__FUiUi(const void *res, const void *def);
extern const VirtualSlot errorDialogListTable[] __asm__("_vt$Q29gt2k_menu21MemorycardErrorDialog$Q29gt2k_menut4List1ZQ29gt2k_menu18MemorycardMenuItem");
extern const VirtualSlot memorycardErrorDialogTable[] __asm__("_vt$Q29gt2k_menu21MemorycardErrorDialog");
extern const VirtualSlot nospaceInnerVtable[];
extern const VirtualSlot nospaceOuterVtable[];
extern char itemCellTable[] __asm__("_vt$Q29gt2k_menut4Cell1ZQ29gt2k_menu18MemorycardMenuItem");
extern const VirtualSlot formatDialogListTable[] __asm__("_vt$Q29gt2k_menu22MemorycardFormatDialog$Q29gt2k_menut4List1ZQ29gt2k_menu18MemorycardMenuItem");
extern const VirtualSlot memorycardFormatDialogTable[] __asm__("_vt$Q29gt2k_menu22MemorycardFormatDialog");
extern const VirtualSlot writeProtectInnerVtable[];
extern const VirtualSlot writeProtectOuterVtable[];
extern const VirtualSlot writeErrorInnerVtable[];
extern const VirtualSlot writeErrorOuterVtable[];
extern const VirtualSlot readErrorDialogListTable[] __asm__("_vt$Q29gt2k_menu25MemorycardReadErrorDialog$Q29gt2k_menut4List1ZQ29gt2k_menu18MemorycardMenuItem");
extern const VirtualSlot memorycardReadErrorDialogTable[] __asm__("_vt$Q29gt2k_menu25MemorycardReadErrorDialog");
extern const VirtualSlot formatWorkingMenuTable[] __asm__("_vt$Q29gt2k_menu17FormatWorkingMenu");

void destroyCell(void *, int)
    __asm__("_$_Q29gt2k_menu5pCell");

void initMcMenuB__9gt2k_menuPv(void *);

char *constructMenuItem(void *, int, int, int)
    __asm__("__Q29gt2k_menu22MemorycardMenuItemItemPQ29gt2k_menu13PageResourcesPQ29gt2k_menu6ObjectPCc");
extern const char pageClass[];

extern const char writeErrorDialogName[];
extern const char writeErrorWindowName[];
extern const char writeProtectDialogName[];
extern const char writeProtectWindowName[];

unsigned long update__Q29gt2k_menu14MemorycardMenuPQ29gt2k_menu17MemorycardControl(void *, void *);

unsigned long updateCancelItem(int *menuObj, const int *event)
{
    if (event[58]) {
        playMenuSe(1);
        return gt2k_menu::MenuResponse(menuObj[8], 0).value;
    }
    gt2k_menu::MenuResponse empty(0, 0);
    return empty.value;
}

} // extern "C"

namespace gt2k_menu {

class FormatWorkingMenu : public MemorycardMenuActionItem {
    int m_x;
    int m_y;
    int m_port;

public:
    FormatWorkingMenu(PageResources *res, Object *window, const char *name, int x, int y, int port)
        : MemorycardMenuActionItem(res, window, name), m_x(x), m_y(y), m_port(port) {}
    virtual ~FormatWorkingMenu();
    virtual long update(MemorycardControl *ctrl);
};

class MemorycardFormatDialog : public MemorycardLayerMenu {
    int m_port;

public:
    MemorycardFormatDialog(MemorycardControl *ctrl, int x, int y, int port);
    virtual ~MemorycardFormatDialog();
};

MemorycardErrorDialog::MemorycardErrorDialog(MemorycardControl *ctrl, int x, int y, const char *opName, const char *windowName)
    : MemorycardLayerMenu(1, 0, reinterpret_cast<PageResources *>(ctrl->screen()->layout),
                          ctrl->screen()->layers[ctrl->screen()->currentLayer], opName, windowName) {
    char okName[64];
    PageResources *res = reinterpret_cast<PageResources *>(ctrl->screen()->layout);
    Object *win = m_window;
    pdistd::sprintf(okName, "%s_m_ok", opName);
    addItem(new MemorycardCancelItem(res, win, okName));
    reinterpret_cast<MemorycardLayerMenuItem *>(this)->setPosition(static_cast<float>(x), static_cast<float>(y));
}

MemorycardReadErrorDialog::MemorycardReadErrorDialog(MemorycardControl *ctrl, int x, int y, int fileDamage, int versionError)
    : MemorycardErrorDialog(ctrl, x, y, "readerror", "readerror_window") {
    PageResources *res = ctrl->resources();
    if (fileDamage != 0) {
        attachCardLayerItem(this, new Item("readerror_text_file_damage", res));
    } else if (versionError != 0) {
        attachCardLayerItem(this, new Item("readerror_text_version_error", res));
    }
}

} // namespace gt2k_menu

extern "C" {

extern const char writeErrorDialogName[16] __attribute__((aligned(8))) = "writeerror";

} // extern "C"

__asm__(".section .rodata\n"
        ".balign 8\n"
        ".globl writeErrorWindowName\n"
        ".type writeErrorWindowName, @object\n"
        ".size writeErrorWindowName, 64\n"
        "writeErrorWindowName:\n"
        ".ascii \"writeerror_window\\0\"\n"
        ".balign 8\n"
        ".previous\n");

extern "C" {

char *constructWriteErrorDialog(char *targetObj, int a, int b, int c)
    __asm__("__Q29gt2k_menu26MemorycardWriteErrorDialogPQ29gt2k_menu17MemorycardControlii");

char *constructWriteErrorDialog(char *targetObj, int a, int b, int c)
{
    constructErrorDialog(targetObj, a, b, c, writeErrorDialogName, writeErrorWindowName);
    menuLayout(targetObj)->list.dispatch = writeErrorInnerVtable;
    menuLayout(targetObj)->item.dispatch = writeErrorOuterVtable;
    return targetObj;
}

} // extern "C"

namespace gt2k_menu {

struct NoSpaceMenuState {
    unsigned char pad000[0x4c0];
    PageResources *resources;
};

struct NoSpaceDialogBase {
    unsigned char pad000[0x08];
    const void *outerVtable;
    unsigned char pad00c[0x14 - 0x0c];
    const void *innerVtable;
    unsigned char pad018[0x3c - 0x18];
    char text[0x80];

    NoSpaceDialogBase(NoSpaceMenuState *menu, int x, int y, const char *opName, const char *windowName) {
        constructErrorDialog(this, reinterpret_cast<int>(menu), x, y, opName, windowName);
    }

    ~NoSpaceDialogBase() {
        innerVtable = errorDialogListTable;
        outerVtable = memorycardErrorDialogTable;
        destroyLayerMenu(this, 0);
    }
};

struct NoSpaceWindow : public NoSpaceDialogBase {
    NoSpaceWindow(NoSpaceMenuState *menu, int x, int y, int needed)
        __asm__("__Q29gt2k_menu13NoSpaceDialogPQ29gt2k_menu16NoSpaceMenuStateiii");
};

NoSpaceWindow::NoSpaceWindow(NoSpaceMenuState *menu, int x, int y, int needed)
    : NoSpaceDialogBase(menu, x, y, "nospace", "nospace_window") {
    innerVtable = nospaceInnerVtable;
    outerVtable = nospaceOuterVtable;
    if (needed == 0) {
        return;
    }
    PageResources *res = menu->resources;
    ResourceChild *child = res->hiddenChild("nospace_text_need");
    const char *fmt = *reinterpret_cast<const char *const *>(
        *reinterpret_cast<const unsigned char *const *>(
            reinterpret_cast<const unsigned char *>(child) + 0x68) + 8);
    Item *item = new Item(reinterpret_cast<int>(child),
                          reinterpret_cast<int>(findPageItemResourceTexture__FUiUi(res, child)));
    pdistd::sprintf(text, fmt, needed);
    item->setText(text);
    attachCardLayerItem(reinterpret_cast<char *>(this), reinterpret_cast<char *>(item));
}

} // namespace gt2k_menu

extern "C" {

extern const char writeProtectDialogName[16] __attribute__((aligned(8))) = "writeprotect";
extern const char writeProtectWindowName[] = "writeprotect_window";

char *constructWriteProtectDialog(char *targetObj, int a, int b, int c)
{
    constructErrorDialog(targetObj, a, b, c, writeProtectDialogName, writeProtectWindowName);
    menuLayout(targetObj)->list.dispatch = writeProtectInnerVtable;
    menuLayout(targetObj)->item.dispatch = writeProtectOuterVtable;
    return targetObj;
}

} // extern "C"

namespace gt2k_menu {

static inline const char *formatWorkingName() { return "formatworking"; }
static inline const char *formatWorkingWindowName() { return "formatworking_window"; }
static inline const char *formatWorkingFormatText() { return "formatworking_text_format"; }
static inline const char *formatWorkingWarningText() { return "formatworking_text_warning"; }
static inline const char *formatWorkingOkName() { return "formatworking_m_ok"; }
static inline const char *formatWorkingCompleteText() { return "formatworking_text_complete"; }

MemorycardFormatDialog::MemorycardFormatDialog(MemorycardControl *ctrl, int x, int y, int port)
    : MemorycardLayerMenu(0, 1, reinterpret_cast<PageResources *>(ctrl->screen()->layout),
                          ctrl->screen()->layers[ctrl->screen()->currentLayer], "format", "format_window"),
      m_port(port) {
    PageResources *res = reinterpret_cast<PageResources *>(ctrl->screen()->layout);
    Object *win = m_window;
    addItem(new FormatWorkingMenu(res, win, "format_m_ok", x, y, port));
    pushBack(new MemorycardCancelItem(res, win, "format_m_cancel"));
    copyMcMenuState(reinterpret_cast<int *>(this));
    if (port == 0) {
        attachCardLayerItem(this, new Item("format_text_slot1", res));
    } else {
        attachCardLayerItem(this, new Item("format_text_slot2", res));
    }
    reinterpret_cast<MemorycardLayerMenuItem *>(this)->setPosition(static_cast<float>(x), static_cast<float>(y));
}

} // namespace gt2k_menu

extern "C" {

unsigned long updateFormatDialog(int *menuObj, void *control)
{
    if (mcGetType(menuObj[15]) != 2)
        return gt2k_menu::MenuResponse(8, 0).value;
    return update__Q29gt2k_menu14MemorycardMenuPQ29gt2k_menu17MemorycardControl(menuObj, control);
}

} // extern "C"

namespace gt2k_menu {

long FormatWorkingMenu::update(MemorycardControl *ctrl) {
    MemorycardScreen *scr = ctrl->screen();
    PageResources *res = reinterpret_cast<PageResources *>(scr->layout);
    ctrl->resetProgress();
    m_child = new MemorycardLayerMenu(0, 0, res, scr->layers[scr->currentLayer], formatWorkingName(), formatWorkingWindowName());
    reinterpret_cast<MemorycardLayerMenuItem *>(m_child)->setPosition(static_cast<float>(m_x), static_cast<float>(m_y));
    Item *textFormat = new Item(formatWorkingFormatText(), res);
    Item *textWarning = new Item(formatWorkingWarningText(), res);
    attachCardLayerItem(m_child, textFormat);
    attachCardLayerItem(m_child, textWarning);
    ctrl->pauseManagers();
    ctrl->setProgress(1.0f);
    if (mcSyncFormat(m_port) != 0) {
        return MenuResponse(11, reinterpret_cast<int>(new MemorycardWriteErrorDialog(ctrl, m_x, m_y))).value;
    }
    ctrl->setProgress(1.0f);
    playMenuSe(7);
    textFormat->onScript(0);
    textWarning->onScript(0);
    Object *win = m_child->window();
    m_child->addItem(new MemorycardCancelItem(res, win, formatWorkingOkName()));
    attachCardLayerItem(m_child, new Item(formatWorkingCompleteText(), res));
    ctrl->resumeManagers();
    return MenuResponse(0, 10).value;
}

} // namespace gt2k_menu

extern "C" {

void slot___tfQ29gt2k_menu17FormatWorkingMenu() __asm__("__tfQ29gt2k_menu17FormatWorkingMenu");
void slot_destroyFormatWorkingMenu__9gt2k_menuPvi() __asm__("destroyFormatWorkingMenu__9gt2k_menuPvi");
void slot_update__Q29gt2k_menu17FormatWorkingMenuPQ29gt2k_menu17MemorycardControl()
    __asm__("update__Q29gt2k_menu17FormatWorkingMenuPQ29gt2k_menu17MemorycardControl");
void slot___tfQ29gt2k_menu22MemorycardFormatDialog() __asm__("__tfQ29gt2k_menu22MemorycardFormatDialog");
void slot_destroyFormatDialog() __asm__("destroyFormatDialog");
void slot_updateFormatDialog() __asm__("updateFormatDialog");
void slot___tfQ29gt2k_menu28MemorycardWriteProtectDialog() __asm__("__tfQ29gt2k_menu28MemorycardWriteProtectDialog");
void slot_destroyWriteProtectDialog() __asm__("destroyWriteProtectDialog");
void slot___tfQ29gt2k_menu23MemorycardNoSpaceDialog() __asm__("__tfQ29gt2k_menu23MemorycardNoSpaceDialog");
void slot_destroyNoSpaceDialog() __asm__("destroyNoSpaceDialog");
void slot___tfQ29gt2k_menu26MemorycardWriteErrorDialog() __asm__("__tfQ29gt2k_menu26MemorycardWriteErrorDialog");
void slot_destroyWriteErrorDialog() __asm__("destroyWriteErrorDialog");
void slot___tfQ29gt2k_menu25MemorycardReadErrorDialog() __asm__("__tfQ29gt2k_menu25MemorycardReadErrorDialog");
void slot_destroyReadErrorDialog() __asm__("destroyReadErrorDialog");
void slot___tfQ29gt2k_menu21MemorycardErrorDialog() __asm__("__tfQ29gt2k_menu21MemorycardErrorDialog");
void slot_destroyErrorDialog() __asm__("destroyErrorDialog");

extern const VirtualSlot formatWorkingMenuTable[]
    __asm__("_vt$Q29gt2k_menu17FormatWorkingMenu")
    __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(__tfQ29gt2k_menu17FormatWorkingMenu),
    VIRTUAL_SLOT(destroyFormatWorkingMenu__9gt2k_menuPvi),
    VIRTUAL_SLOT(__lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell),
    VIRTUAL_SLOT(__ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell),
    VIRTUAL_SLOT(pollAction),
    VIRTUAL_SLOT(isSelectable__CQ29gt2k_menu22MemorycardMenuItemItemPQ29gt2k_menu17MemorycardControl),
    VIRTUAL_SLOT(updateActionItem__FP14ActionMenuItemPvi),
    VIRTUAL_SLOT(leave__Q29gt2k_menu23MemorycardLayerMenuItemPQ29gt2k_menu17MemorycardControli),
    VIRTUAL_SLOT(update__Q29gt2k_menu17FormatWorkingMenuPQ29gt2k_menu17MemorycardControl),
    VIRTUAL_SLOT(pollCardMenuItem),
    VIRTUAL_SLOT(memorycardLayerMenuItemNoop),
};

extern const VirtualSlot formatDialogListTable[] = {
    { -12, 0, slot___tfQ29gt2k_menu22MemorycardFormatDialog },
    { -12, 0, slot_destroyFormatDialog },
    VIRTUAL_SLOT(sort__Q29gt2k_menu5pListPFPCvPCv_i),
};

extern const VirtualSlot memorycardFormatDialogTable[] = {
    VIRTUAL_SLOT(__tfQ29gt2k_menu22MemorycardFormatDialog),
    VIRTUAL_SLOT(destroyFormatDialog),
    VIRTUAL_SLOT(__lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell),
    VIRTUAL_SLOT(__ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell),
    VIRTUAL_SLOT(updateFormatDialog),
    VIRTUAL_SLOT(memorycardLayerMenuItemDefaultFlag__Fv),
    VIRTUAL_SLOT(enterLayerMenu),
    VIRTUAL_SLOT(leave__Q29gt2k_menu14MemorycardMenuPQ29gt2k_menu17MemorycardControli),
};

extern const VirtualSlot writeProtectInnerVtable[] = {
    { -12, 0, slot___tfQ29gt2k_menu28MemorycardWriteProtectDialog },
    { -12, 0, slot_destroyWriteProtectDialog },
    VIRTUAL_SLOT(sort__Q29gt2k_menu5pListPFPCvPCv_i),
};

extern const VirtualSlot writeProtectOuterVtable[] = {
    VIRTUAL_SLOT(__tfQ29gt2k_menu28MemorycardWriteProtectDialog),
    VIRTUAL_SLOT(destroyWriteProtectDialog),
    VIRTUAL_SLOT(__lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell),
    VIRTUAL_SLOT(__ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell),
    VIRTUAL_SLOT(update__Q29gt2k_menu14MemorycardMenuPQ29gt2k_menu17MemorycardControl),
    VIRTUAL_SLOT(memorycardLayerMenuItemDefaultFlag__Fv),
    VIRTUAL_SLOT(enterLayerMenu),
    VIRTUAL_SLOT(leave__Q29gt2k_menu14MemorycardMenuPQ29gt2k_menu17MemorycardControli),
};

extern const VirtualSlot nospaceInnerVtable[] = {
    { -12, 0, slot___tfQ29gt2k_menu23MemorycardNoSpaceDialog },
    { -12, 0, slot_destroyNoSpaceDialog },
    VIRTUAL_SLOT(sort__Q29gt2k_menu5pListPFPCvPCv_i),
};

extern const VirtualSlot nospaceOuterVtable[] = {
    VIRTUAL_SLOT(__tfQ29gt2k_menu23MemorycardNoSpaceDialog),
    VIRTUAL_SLOT(destroyNoSpaceDialog),
    VIRTUAL_SLOT(__lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell),
    VIRTUAL_SLOT(__ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell),
    VIRTUAL_SLOT(update__Q29gt2k_menu14MemorycardMenuPQ29gt2k_menu17MemorycardControl),
    VIRTUAL_SLOT(memorycardLayerMenuItemDefaultFlag__Fv),
    VIRTUAL_SLOT(enterLayerMenu),
    VIRTUAL_SLOT(leave__Q29gt2k_menu14MemorycardMenuPQ29gt2k_menu17MemorycardControli),
};

extern const VirtualSlot writeErrorInnerVtable[] = {
    { -12, 0, slot___tfQ29gt2k_menu26MemorycardWriteErrorDialog },
    { -12, 0, slot_destroyWriteErrorDialog },
    VIRTUAL_SLOT(sort__Q29gt2k_menu5pListPFPCvPCv_i),
};

extern const VirtualSlot writeErrorOuterVtable[] = {
    VIRTUAL_SLOT(__tfQ29gt2k_menu26MemorycardWriteErrorDialog),
    VIRTUAL_SLOT(destroyWriteErrorDialog),
    VIRTUAL_SLOT(__lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell),
    VIRTUAL_SLOT(__ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell),
    VIRTUAL_SLOT(update__Q29gt2k_menu14MemorycardMenuPQ29gt2k_menu17MemorycardControl),
    VIRTUAL_SLOT(memorycardLayerMenuItemDefaultFlag__Fv),
    VIRTUAL_SLOT(enterLayerMenu),
    VIRTUAL_SLOT(leave__Q29gt2k_menu14MemorycardMenuPQ29gt2k_menu17MemorycardControli),
};

extern const VirtualSlot readErrorDialogListTable[] = {
    { -12, 0, slot___tfQ29gt2k_menu25MemorycardReadErrorDialog },
    { -12, 0, slot_destroyReadErrorDialog },
    VIRTUAL_SLOT(sort__Q29gt2k_menu5pListPFPCvPCv_i),
};

extern const VirtualSlot memorycardReadErrorDialogTable[] = {
    VIRTUAL_SLOT(__tfQ29gt2k_menu25MemorycardReadErrorDialog),
    VIRTUAL_SLOT(destroyReadErrorDialog),
    VIRTUAL_SLOT(__lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell),
    VIRTUAL_SLOT(__ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell),
    VIRTUAL_SLOT(update__Q29gt2k_menu14MemorycardMenuPQ29gt2k_menu17MemorycardControl),
    VIRTUAL_SLOT(memorycardLayerMenuItemDefaultFlag__Fv),
    VIRTUAL_SLOT(enterLayerMenu),
    VIRTUAL_SLOT(leave__Q29gt2k_menu14MemorycardMenuPQ29gt2k_menu17MemorycardControli),
};

extern const VirtualSlot errorDialogListTable[] = {
    { -12, 0, slot___tfQ29gt2k_menu21MemorycardErrorDialog },
    { -12, 0, slot_destroyErrorDialog },
    VIRTUAL_SLOT(sort__Q29gt2k_menu5pListPFPCvPCv_i),
};

extern const VirtualSlot memorycardErrorDialogTable[] = {
    VIRTUAL_SLOT(__tfQ29gt2k_menu21MemorycardErrorDialog),
    VIRTUAL_SLOT(destroyErrorDialog),
    VIRTUAL_SLOT(__lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell),
    VIRTUAL_SLOT(__ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell),
    VIRTUAL_SLOT(update__Q29gt2k_menu14MemorycardMenuPQ29gt2k_menu17MemorycardControl),
    VIRTUAL_SLOT(memorycardLayerMenuItemDefaultFlag__Fv),
    VIRTUAL_SLOT(enterLayerMenu),
    VIRTUAL_SLOT(leave__Q29gt2k_menu14MemorycardMenuPQ29gt2k_menu17MemorycardControli),
};

} // extern "C"

extern "C" {
void slot___tfQ29gt2k_menu20MemorycardCancelItem() __asm__("__tfQ29gt2k_menu20MemorycardCancelItem");
void slot_updateCancelItem() __asm__("updateCancelItem");
void slot_updateActionImages() __asm__("updateActionImages");
inline void destroyCancelItem(CellLayout *windowObj, int flags);
inline void leave__Q29gt2k_menu18MemorycardMenuItemPQ29gt2k_menu17MemorycardControli(void *, int);
}

struct CancelItemPageClass {
    VirtualSlot slots[8];
    char formatWorkingMenu[32];
    char memorycardFormatDialog[40];
    char memorycardWriteProtect[48];
    char memorycardNoSpace[40];
    char memorycardWriteError[48];
    char memorycardReadError[40];
    char memorycardError[40];
    char memorycardCancelItem[40];
    char menuItemList[56];
    char menuItem[40];
};

extern "C" const CancelItemPageClass cancelItemPageClass
    __asm__("_vt$Q29gt2k_menu20MemorycardCancelItem")
    __attribute__((aligned(8))) = {
    {
        VIRTUAL_SLOT(__tfQ29gt2k_menu20MemorycardCancelItem),
        { 0, 0, reinterpret_cast<void (*)()>(destroyCancelItem) },
        VIRTUAL_SLOT(__lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell),
        VIRTUAL_SLOT(__ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell),
        VIRTUAL_SLOT(updateCancelItem),
        VIRTUAL_SLOT(isSelectable__CQ29gt2k_menu22MemorycardMenuItemItemPQ29gt2k_menu17MemorycardControl),
        VIRTUAL_SLOT(updateActionImages),
        { 0, 0, reinterpret_cast<void (*)()>(leave__Q29gt2k_menu18MemorycardMenuItemPQ29gt2k_menu17MemorycardControli) },
    },
    "Q29gt2k_menu17FormatWorkingMenu",
    "Q29gt2k_menu22MemorycardFormatDialog",
    "Q29gt2k_menu28MemorycardWriteProtectDialog",
    "Q29gt2k_menu23MemorycardNoSpaceDialog",
    "Q29gt2k_menu26MemorycardWriteErrorDialog",
    "Q29gt2k_menu25MemorycardReadErrorDialog",
    "Q29gt2k_menu21MemorycardErrorDialog",
    "Q29gt2k_menu20MemorycardCancelItem",
    "Q29gt2k_menut4List1ZQ29gt2k_menu18MemorycardMenuItem",
    "Q29gt2k_menu18MemorycardMenuItem",
};

__asm__(".globl pageClass\n"
        "pageClass = _vt$Q29gt2k_menu20MemorycardCancelItem\n");

extern "C" {

extern const RttiBaseDesc dialogLayerBases[];
extern const RttiBaseDesc dialogErrorBases[];

extern int rtti_ti_FormatWorkingMenu[3] __asm__("__tiQ29gt2k_menu17FormatWorkingMenu");
void *rtti_tf_FormatWorkingMenu() __asm__("__tfQ29gt2k_menu17FormatWorkingMenu");

extern int rtti_ti_MemorycardFormatDialog[4] __asm__("__tiQ29gt2k_menu22MemorycardFormatDialog");
void *rtti_tf_MemorycardFormatDialog() __asm__("__tfQ29gt2k_menu22MemorycardFormatDialog");

extern int rtti_ti_MemorycardWriteProtectDialog[4] __asm__("__tiQ29gt2k_menu28MemorycardWriteProtectDialog");
void *rtti_tf_MemorycardWriteProtectDialog() __asm__("__tfQ29gt2k_menu28MemorycardWriteProtectDialog");

extern int rtti_ti_MemorycardNoSpaceDialog[4] __asm__("__tiQ29gt2k_menu23MemorycardNoSpaceDialog");
void *rtti_tf_MemorycardNoSpaceDialog() __asm__("__tfQ29gt2k_menu23MemorycardNoSpaceDialog");

extern int rtti_ti_MemorycardWriteErrorDialog[4] __asm__("__tiQ29gt2k_menu26MemorycardWriteErrorDialog");
void *rtti_tf_MemorycardWriteErrorDialog() __asm__("__tfQ29gt2k_menu26MemorycardWriteErrorDialog");

extern int rtti_ti_MemorycardReadErrorDialog[4] __asm__("__tiQ29gt2k_menu25MemorycardReadErrorDialog");
void *rtti_tf_MemorycardReadErrorDialog() __asm__("__tfQ29gt2k_menu25MemorycardReadErrorDialog");

extern int rtti_ti_MemorycardErrorDialog[4] __asm__("__tiQ29gt2k_menu21MemorycardErrorDialog");
void *rtti_tf_MemorycardErrorDialog() __asm__("__tfQ29gt2k_menu21MemorycardErrorDialog");

extern int rtti_ti_MemorycardCancelItem[3] __asm__("__tiQ29gt2k_menu20MemorycardCancelItem");
void *rtti_tf_MemorycardCancelItem() __asm__("__tfQ29gt2k_menu20MemorycardCancelItem");

} // extern "C"

__asm__(".comm __tiQ29gt2k_menu17FormatWorkingMenu,12,8\n"
        ".comm __tiQ29gt2k_menu22MemorycardFormatDialog,16,16\n"
        ".comm __tiQ29gt2k_menu28MemorycardWriteProtectDialog,16,16\n"
        ".comm __tiQ29gt2k_menu23MemorycardNoSpaceDialog,16,16\n"
        ".comm __tiQ29gt2k_menu26MemorycardWriteErrorDialog,16,16\n"
        ".comm __tiQ29gt2k_menu25MemorycardReadErrorDialog,16,16\n"
        ".comm __tiQ29gt2k_menu21MemorycardErrorDialog,16,16\n"
        ".comm __tiQ29gt2k_menu20MemorycardCancelItem,12,8");

extern "C" {

void *rtti_tf_FormatWorkingMenu() {
    if (!rtti_ti_FormatWorkingMenu[0]) {
        rtti_tf_MemorycardLayerMenuItem();
        __rtti_si(rtti_ti_FormatWorkingMenu, pageClass + 0x040, rtti_ti_MemorycardLayerMenuItem);
    }
    return rtti_ti_FormatWorkingMenu;
}

} // extern "C"

namespace gt2k_menu {

void destroyFormatWorkingMenu(void *item, int flags) { deleteMcMenuItemHelper(item, flags); }

} // namespace gt2k_menu

extern "C" {

void *rtti_tf_MemorycardFormatDialog() {
    if (!rtti_ti_MemorycardFormatDialog[0]) {
        rtti_tf_MemorycardLayerMenu();
        __rtti_class(rtti_ti_MemorycardFormatDialog, pageClass + 0x060, dialogLayerBases, 1);
    }
    return rtti_ti_MemorycardFormatDialog;
}

void destroyFormatDialog(CardMenuLayout *windowObj, int flags)
{
    windowObj->list.dispatch = formatDialogListTable;
    windowObj->item.dispatch = memorycardFormatDialogTable;
    destroyLayerMenu(windowObj, 0);
    if (flags & 1)
        gt2k_menu::initMcMenuB(windowObj);
}

void *rtti_tf_MemorycardWriteProtectDialog() {
    if (!rtti_ti_MemorycardWriteProtectDialog[0]) {
        rtti_tf_MemorycardErrorDialog();
        __rtti_class(rtti_ti_MemorycardWriteProtectDialog, pageClass + 0x088, dialogErrorBases, 1);
    }
    return rtti_ti_MemorycardWriteProtectDialog;
}

void destroyWriteProtectDialog(CardMenuLayout *windowObj, int flags)
{
    windowObj->list.dispatch = errorDialogListTable;
    windowObj->item.dispatch = memorycardErrorDialogTable;
    destroyLayerMenu(windowObj, 0);
    if (flags & 1)
        initMcMenuB__9gt2k_menuPv(windowObj);
}

void *rtti_tf_MemorycardNoSpaceDialog() {
    if (!rtti_ti_MemorycardNoSpaceDialog[0]) {
        rtti_tf_MemorycardErrorDialog();
        __rtti_class(rtti_ti_MemorycardNoSpaceDialog, pageClass + 0x0b8, dialogErrorBases, 1);
    }
    return rtti_ti_MemorycardNoSpaceDialog;
}

void destroyNoSpaceDialog(CardMenuLayout *windowObj, int flags)
{
    windowObj->list.dispatch = errorDialogListTable;
    windowObj->item.dispatch = memorycardErrorDialogTable;
    destroyLayerMenu(windowObj, 0);
    if (flags & 1)
        initMcMenuB__9gt2k_menuPv(windowObj);
}

void *rtti_tf_MemorycardWriteErrorDialog() {
    if (!rtti_ti_MemorycardWriteErrorDialog[0]) {
        rtti_tf_MemorycardErrorDialog();
        __rtti_class(rtti_ti_MemorycardWriteErrorDialog, pageClass + 0x0e0, dialogErrorBases, 1);
    }
    return rtti_ti_MemorycardWriteErrorDialog;
}

void destroyWriteErrorDialog(CardMenuLayout *windowObj, int flags)
{
    windowObj->list.dispatch = errorDialogListTable;
    windowObj->item.dispatch = memorycardErrorDialogTable;
    destroyLayerMenu(windowObj, 0);
    if (flags & 1)
        initMcMenuB__9gt2k_menuPv(windowObj);
}

void *rtti_tf_MemorycardReadErrorDialog() {
    if (!rtti_ti_MemorycardReadErrorDialog[0]) {
        rtti_tf_MemorycardErrorDialog();
        __rtti_class(rtti_ti_MemorycardReadErrorDialog, pageClass + 0x110, dialogErrorBases, 1);
    }
    return rtti_ti_MemorycardReadErrorDialog;
}

void destroyReadErrorDialog(CardMenuLayout *windowObj, int flags)
{
    windowObj->list.dispatch = errorDialogListTable;
    windowObj->item.dispatch = memorycardErrorDialogTable;
    destroyLayerMenu(windowObj, 0);
    if (flags & 1)
        initMcMenuB__9gt2k_menuPv(windowObj);
}

void *rtti_tf_MemorycardErrorDialog() {
    if (!rtti_ti_MemorycardErrorDialog[0]) {
        rtti_tf_MemorycardLayerMenu();
        __rtti_class(rtti_ti_MemorycardErrorDialog, pageClass + 0x138, dialogLayerBases, 1);
    }
    return rtti_ti_MemorycardErrorDialog;
}

void destroyErrorDialog(CardMenuLayout *windowObj, int flags)
{
    windowObj->list.dispatch = errorDialogListTable;
    windowObj->item.dispatch = memorycardErrorDialogTable;
    destroyLayerMenu(windowObj, 0);
    if (flags & 1)
        gt2k_menu::initMcMenuB(windowObj);
}

char *constructCancelItem(char *itemObj, int a, int b, int c, int value)
{
    constructMenuItem(itemObj, a, b, c);
    cellLayout(itemObj)->dispatch = pageClass;
    reinterpret_cast<CancelItemLayout *>(itemObj)->action = value;
    return itemObj;
}

void *rtti_tf_MemorycardCancelItem() {
    if (!rtti_ti_MemorycardCancelItem[0]) {
        rtti_tf_MemorycardMenuItemItem();
        __rtti_si(rtti_ti_MemorycardCancelItem, pageClass + 0x160, rtti_ti_MemorycardMenuItemItem);
    }
    return rtti_ti_MemorycardCancelItem;
}

inline void leave__Q29gt2k_menu18MemorycardMenuItemPQ29gt2k_menu17MemorycardControli(void *, int) {
}

inline void destroyCancelItem(CellLayout *windowObj, int flags)
{
    if (0) {
        reinterpret_cast<gt2k_menu::Cell<gt2k_menu::MemorycardMenuItem> *>(windowObj)
            ->gt2k_menu::Cell<gt2k_menu::MemorycardMenuItem>::~Cell();
    }
    windowObj->dispatch = itemCellTable;
    destroyCell(windowObj, 0);
    if (flags & 1)
        initMcMenuB__9gt2k_menuPv(windowObj);
}

} // extern "C"

extern "C" {

const RttiBaseDesc dialogLayerBases[] = {
    { rtti_ti_MemorycardLayerMenu, 0x40000000u },
};

const RttiBaseDesc dialogErrorBases[] = {
    { rtti_ti_MemorycardErrorDialog, 0x40000000u },
};

} // extern "C"

__asm__(".comm __tiQ29gt2k_menu5pCell,8,8\n");
