#include <new>
#include "core/menu/operator_base.h"
#include "core/menu/smart_index_double_range.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/records_menu_arg_type.h"
#include "core/garage/reguration_result.h"
#include "core/system/unit_arena_64.h"
#include "core/menu/operator_list.h"
#include "core/menu/memorycard_file_list_type.h"
#include "core/menu/interrupt_lock.h"
#include "core/menu/memorycard/file.h"
#include "core/menu/memorycard/warning_control.h"
#include "core/menu/records_navigation.h"
#include "core/save/memory_card.h"
#include "core/system/database_io.h"
#include "core/system/pdistd_print_format.h"
#include "core/system/serialize.h"

void allocShortmenuHeap(void *memory, int size);
void freeShortmenuHeap();
int databaseFileSize(const char *path, int inflated, DatabaseIoContext *context);
void *findPageItemResourceTexture(unsigned, unsigned);

namespace pdistd {
void *memalign(unsigned int align, unsigned int size);
void free(void *ptr);
}

extern "C" {
struct McWarningControlView {
    char prefix[648];
    virtual void destroyControl();
    virtual void step();
};

struct McWarningPage {
    unsigned char base[652];
    unsigned char renderRoot[4];
    unsigned char pageArgs[84];
    unsigned char pageManager[4];
};

extern int _9gt2k_menu$g_loggerRenderFlagA;
extern int _9gt2k_menu$g_loggerRenderFlagB;
void initRoot__Q29gt2k_menu10RenderBase(void *);
void termRoot__Q29gt2k_menu10RenderBase(void *);
void registerControllers__Q29gt2k_menu11ControlBase(void *);
void unregisterControllers__Q29gt2k_menu11ControlBase(void *);
void reset__Q29gt2k_menu11PageManagerPvi(void *, void *, int);
void updateControl(void *ptr);
}

namespace gt2k_menu {

extern void loadControlPage(void *page, const void *path);
extern void unloadControlPage(void *ptr);
void initLoggerRender();
int checkFileExists(const MemorycardFile *file, int handle);

extern const char g_mcWarningPageTable[] __attribute__((aligned(8))) = "menu/memorycard.mbl";
extern const char g_mcWarningSerializeName[] = "GameStatus";

void loadMcWarningPage(void *control) {
    loadControlPage((char *)control + 0x2e4, g_mcWarningPageTable);
}

void closeMcWarning(char *ctrl) {
    unloadControlPage(ctrl + 0x2e4);
}

extern "C" void initMcWarning__9gt2k_menuPv(McWarningPage *pageObj) {
    registerControllers__Q29gt2k_menu11ControlBase(pageObj);
    ((McWarningControlView *)pageObj)->step();
    initRoot__Q29gt2k_menu10RenderBase(pageObj->renderRoot);
    reset__Q29gt2k_menu11PageManagerPvi(pageObj->pageManager, pageObj->pageArgs, 0);
    _9gt2k_menu$g_loggerRenderFlagA = 0;
    _9gt2k_menu$g_loggerRenderFlagB = 0;
}

extern "C" void renderMcWarning__9gt2k_menuPv(char *itemObj) {
    updateControl(itemObj + 740);
    setPageMode(2);
    termRoot__Q29gt2k_menu10RenderBase(itemObj + 652);
    unregisterControllers__Q29gt2k_menu11ControlBase(itemObj);
}

int getMcWarningSerializedSize() {
    Serialize::Base *obj = Serialize::createObject(g_mcWarningSerializeName);
    int size = obj->getAlignedSize();
    Serialize::destroyObject(obj);
    return size;
}

int checkMcCardForSave(int port, int needClusters) {
    bool inserted = false;
    bool hasSpace = false;
    int prev = disableInterrupts();
    if (mcGetType(port) == 2) {
        inserted = true;
        if (mcGetFormatted(port) != 0) {
            if (mcGetFreeClusters(port) - 2 >= needClusters) {
                hasSpace = true;
            }
        } else {
            hasSpace = true;
        }
    }
    if (prev != 0) {
        EI();
    }
    if (!inserted) {
        return CardMissing;
    }
    if (hasSpace) {
        return CardCanSave;
    }
    MemorycardGameFile file;
    int rc = checkFileExists(&file, port);
    if (rc == 1) {
        return CardCanSave;
    } else if (rc < 0) {
        return CardMissing;
    } else {
        return CardFull;
    }
}

struct WarningText {
    int fields[2];
    const char *format;
};

static inline int cardClusters(int bytes) {
    return (bytes + 1023) / 1024;
}

/* Tells the player which cards cannot take the game save, until one of them can. */
void MemorycardWarningControl::runInput() {
    int saveSize = getMcWarningSerializedSize();
    int iconSize = databaseFileSize("menu/icon/ICON_a_spec.ico", 1, &databaseIoContext);
    int need = 5 + cardClusters(saveSize) + cardClusters(iconSize);
    int first = checkMcCardForSave(CardPort1, need);
    int second = checkMcCardForSave(CardPort2, need);
    if (!first || !second) return;

    RecordsNavigation *navigation = reinterpret_cast<RecordsNavigation *>(&m_pages);
    navigation->open("warning", 0);
    navigation->enter(0);
    PageResources *resources = m_pages.getResources();
    Item *lack1 = new Item("text_lack1", resources);
    Item *lack2 = new Item("text_lack2", resources);
    Item *lackBoth = new Item("text_lack12", resources);
    Item *noCard = new Item("text_no_card", resources);
    ResourceChild *child = resources->hiddenChild("text_need");
    const char *format = static_cast<WarningText *>(child->data)->format;
    Item *required = new Item((int)child, (int)findPageItemResourceTexture((unsigned)resources, (unsigned)child));
    char text[1024];
    pdistd::sprintf(text, format, need);
    required->setText(text);
    Object *root = m_pages.getRoot();
    noCard->m_visible = false;
    lack1->m_visible = false;
    lack2->m_visible = false;
    lackBoth->m_visible = false;
    noCard->attachTo(root);
    lack1->attachTo(root);
    lack2->attachTo(root);
    lackBoth->attachTo(root);
    required->attachTo(root);

    while (!m_pages.isDone()) {
        if (mcTakeChanged(CardPort1)) first = checkMcCardForSave(CardPort1, need);
        if (mcTakeChanged(CardPort2)) second = checkMcCardForSave(CardPort2, need);
        if (!first || !second) {
            m_pages.setSuspended();
        } else if (first == CardMissing && second == CardMissing) {
            noCard->m_visible = true;
            lack1->m_visible = false;
            lack2->m_visible = false;
            lackBoth->m_visible = false;
        } else if (second == CardMissing) {
            noCard->m_visible = false;
            lack1->m_visible = true;
            lack2->m_visible = false;
            lackBoth->m_visible = false;
        } else if (first == CardMissing) {
            noCard->m_visible = false;
            lack1->m_visible = false;
            lack2->m_visible = true;
            lackBoth->m_visible = false;
        } else {
            noCard->m_visible = false;
            lack1->m_visible = false;
            lack2->m_visible = false;
            lackBoth->m_visible = true;
        }
        navigation->update();
        onUpdate();
    }
    navigation->close();
}

void runMcWarning(char *ctrl) {
    loadMcWarningPage(ctrl);
    initMcWarning__9gt2k_menuPv(reinterpret_cast<McWarningPage *>(ctrl));
    reinterpret_cast<MemorycardWarningControl *>(ctrl)->runInput();
    renderMcWarning__9gt2k_menuPv(ctrl);
    closeMcWarning(ctrl);
}

int launchMcWarning() {
    initLoggerRender();
    void *heap = pdistd::memalign(64, 0x100000);
    allocShortmenuHeap(heap, 0x100000);
    {
        MemorycardWarningControl ctrl;
        runMcWarning(reinterpret_cast<char *>(&ctrl));
        setPageMode(1);
    }
    freeShortmenuHeap();
    pdistd::free(heap);
    return 1;
}

} // namespace gt2k_menu
