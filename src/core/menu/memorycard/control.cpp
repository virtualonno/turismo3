#define GT3_EMIT_MEMORYCARD_MANAGER_BASE_RTTI
#define GT3_EMIT_MEMORYCARD_MENU_ITEM_RTTI
#include <new>
#include "core/menu/operator_base.h"
#include "core/menu/smart_index_double_range.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/records_menu_arg_type.h"
#include "core/garage/reguration_result.h"
#include "core/system/unit_arena_64.h"
#include "core/menu/memorycard_file_list_type.h"
#include "core/menu/operator_list.h"
#include "core/menu/memorycard/file_manager.h"
#include "core/menu/memorycard_manager_base_type.h"
#include "core/menu/memorycard_menu_item_list_type.h"
#include "core/menu/memorycard/input_text_table.h"
#include "core/menu/memorycard/slots.h"

namespace gt2k_menu {
inline MemorycardFileManagerBase *MemorycardSlot::getManager() const {
    return m_manager;
}
} // namespace gt2k_menu

#include "core/menu/memorycard/operation_page.h"
#include "core/menu/page_manager.h"
#include "core/menu/records_navigation.h"
#include "core/system/pdistd_heap.h"
#include "core/system/pdistd_print_format.h"
#include "core/system/serialize.h"
#include "core/system/virtual_slot.h"
#include "gt3/edition.h"
#include <string.h>

extern "C" {
void loadDefaultIcon();
void estimateSaveClusters(gt2k_menu::MemorycardGT3File *, int);
void unregisterControllers__Q29gt2k_menu11ControlBase(void *);
void termRoot__Q29gt2k_menu10RenderBase(void *);
void updateControl(void *ptr);
void releasePage(int index);
void resetPages();
#if !GT3_SAVED_GAME_RESUME
void *initCardReadMenuJp(void *);
#elif GT3_MULTI_LANGUAGE_BOOT
void *initCardReadMenuEu(void *);
#else
void *initCardReadMenuUs(void *);
#endif
void destroyCardReadMenu(void *, int);
int queryFirstCardSave(void *, void *);
}

int openNameEntryDialog(void *page, const char *name, const char *src, char *out, int length, int callback, int arg);
void initializePageHeap(int index, void *memory, unsigned int size);
void allocatePages();

struct PagePair {
#if !GT3_SAVED_GAME_RESUME
    char pad[0x3069c];
#else
    char pad[0x3076c];
#endif
    char *memory;
    int size;
    int active;
};

namespace gt2k_menu {

extern void loadControlPage(void *page, const void *path);
extern void unloadControlPage(void *ptr);
extern int g_loggerRenderFlagA, g_loggerRenderFlagB;
extern PageRecord cardPageRecords[];
extern int cardPageRecordCount;
void clearMcSlotsView(void *slotsObj);
void updateCardSlots(MemorycardSlots *slots);
int dateCardEntry(void *) __asm__("setCurrentTime__Q29gt2k_menu9CardDates");

// The page file the memorycard control loads.
extern const char g_mcControlPageTable[] __attribute__((aligned(8))) = "menu/memorycard.mbl";

void loadMcControlPage(void *control) {
    loadControlPage((char *)control + 0x2e4, g_mcControlPageTable);
}

void closeMcControlPage(char *ctrl) {
    unloadControlPage(ctrl + 0x2e4);
}

static inline void setFileMetadata(MemorycardGT3File *file, const MemorycardGT3File::Metadata &meta) {
    *file->metadata() = meta;
}

/* Binds card or demo managers, configures filter keys, and opens the dialog flow for the requested save/load mode. */
void CardOperationPage::initialize(int mode, long key, long otherKey, int type, int index, int code) {
    registerControllers();
    onUpdate();
    if (mode == RECORD_DIALOG_PLAY_REPLAY) {
        demos.load();
        managers[1] = managers[0] = &demos;
    } else {
        managers[0] = storage[0].manager();
        managers[1] = storage[1].manager();
    }
    slots.bindManagers(managers[0], managers[1]);
    loadDefaultIcon();
    PageManager &pages = reinterpret_cast<PageManager &>(navigation);
    pages.reset(render.getRoot(), 0);
    pages.setRecordsInline(cardPageRecords, cardPageRecordCount, reinterpret_cast<int>(this));
    pages.setEventsInline(reinterpret_cast<PageEvent *>(g_memorycardInputFactories),
                          memorycardInputFactoryCount, this);
    g_loggerRenderFlagA = 0;
    g_loggerRenderFlagB = 0;

    if (type < 0) type = 0;
    ++index;
    if (index < 0 || type <= 0) index = 0;
    record = reinterpret_cast<RaceRecordCode *>(code);
    firstKey = key;
    secondKey = otherKey;
    category = type;
    variant = index;
    managers[0]->setFirstKey(firstKey);
    managers[1]->setFirstKey(firstKey);
    managers[0]->setSecondKey(secondKey);
    managers[1]->setSecondKey(secondKey);
    managers[0]->setCategory(category);
    managers[1]->setCategory(category);
    managers[0]->setVariant(variant);
    managers[1]->setVariant(variant);

    MemorycardGT3File *file = 0;
    const char *name = 0;
    MemorycardControlState *control = reinterpret_cast<MemorycardControlState *>(this);
    switch (mode) {
    case RECORD_DIALOG_SAVE_REPLAY:
        control->notifySlotsA(7);
        control->notifySlotsB(0);
        file = new MemorycardReplayFile;
        name = Serialize::replayDataName;
        break;
    case RECORD_DIALOG_SAVE_GHOST: case 20:
        control->notifySlotsA(7);
        control->notifySlotsB(0);
        file = new MemorycardBestlapReplayFile;
        name = Serialize::ghostDataName;
        if (record && record->category == 17) name = Serialize::maxSpeedDataName;
        break;
    case RECORD_DIALOG_SAVE_SETTING:
        control->notifySlotsA(7);
        control->notifySlotsB(0);
        file = new MemorycardSettingFile;
        name = "SettingSerialize";
        break;
    case RECORD_DIALOG_SAVE_GAME:
        control->notifySlotsA(7);
        control->notifySlotsB(0);
        file = new MemorycardGameFile;
        name = "GameStatus";
        break;
    case RECORD_DIALOG_PLAY_REPLAY: case RECORD_DIALOG_LOAD_REPLAY:
        control->notifySlotsA(8);
        control->notifySlotsB(1);
        break;
    case RECORD_DIALOG_LOAD_GHOST:
        control->notifySlotsA(9);
        control->notifySlotsB(1);
        break;
    case 21:
        control->notifySlotsA(12);
        control->notifySlotsB(1);
        break;
    case RECORD_DIALOG_LOAD_SETTING:
        control->notifySlotsA(10);
        control->notifySlotsB(1);
        break;
    case 26: case 27: case 28: case 29:
        control->notifySlotsA(7);
        control->notifySlotsB(1);
        break;
    case 24:
        control->notifySlotsA(7);
        break;
    }
    if (file) {
        if (name) {
            sourceFile = file;
            Serialize::Base *writer = Serialize::createObject(name);
            writer->getMeta(&metadata);
            dataSize = writer->getAlignedSize();
            data = pdistd::malloc(dataSize);
            writer->pack(data);
            Serialize::destroyObject(writer);

            RaceRecordCode *race = record;
            if (race) {
                int number = race->index + 1;
                if (number <= 0) strcpy(reinterpret_cast<char *>(metadata.details + 25), race->prefix);
                else pdistd::sprintf(reinterpret_cast<char *>(metadata.details + 25), "%s%d", race->prefix, number);
                if (number < 0 || race->category <= 0) number = 0;
                metadata.category = race->category;
                metadata.variant = number;
            } else {
                metadata.details[25] = 0;
                metadata.variant = metadata.category = 0;
            }
            metadata.details[8] = 0;
            setFileMetadata(file, metadata);
            dateCardEntry(&file->entry());
            estimateSaveClusters(file, dataSize);
        } else {
            delete file;
        }
    }
    if (mode != RECORD_DIALOG_SAVE_GAME) slots.setWrap(reinterpret_cast<int>(sourceFile));
    render.initRoot();
#if GT3_DISPLAY_FIELD_HEIGHT_OFFSET
    render.setClearMode(1, 0);
#endif
}

} // namespace gt2k_menu

extern "C" {

void teardownOperationPage(char *pageObj) {
    updateControl(pageObj + 740);
    setPageMode(2);
    termRoot__Q29gt2k_menu10RenderBase(pageObj + 652);
    unregisterControllers__Q29gt2k_menu11ControlBase(pageObj);
}

struct CardSlotStatusView {
    virtual void reserved1();
    virtual void reserved2();
    virtual void reserved3();
    virtual void reserved4();
    virtual bool busy();
};

CardSlotStatusView **currentSlot__Q29gt2k_menu17MemorycardControl(void *);

bool currentCardRemoved(void *pageObj) {
    CardSlotStatusView **slot = currentSlot__Q29gt2k_menu17MemorycardControl(pageObj);
    return slot ? !(*slot)->busy() : false;
}

void releaseCardIconHeapPair(PagePair *cardObj);

}

void initializePagePair(PagePair *pair);

namespace gt2k_menu {

struct AutoReadPage {
    CardOperationPage base;
    AutoReadPage();
    void run(int mode);
};

void CardOperationPage::runFileOperation(int mode) {
    operation = mode;
    state = 1;
    initializePagePair(reinterpret_cast<PagePair *>(this));
    int done = 0;
    clearMcSlotsView(&slots);
    slots.resetSelection();
    managers[0]->openBuffer();
    managers[1]->openBuffer();
    while (!done) {
        switch (state) {
        case 1:
            if (mode != 12) navigation.open("file_operation", 0);
            else navigation.open("demo_loader", 0);
            navigation.enter(0);
            slots.refreshView();
            while (!navigation.done) {
                updateCardSlots(&slots);
                navigation.update();
                onUpdate();
            }
            navigation.close();
            break;
        case 2:
            openNameEntryDialog(&navigation, "name_entry", comment, comment, 16,
                                reinterpret_cast<int>(currentCardRemoved), reinterpret_cast<int>(this));
            state = 1;
            break;
        case 3:
            done = 1;
            break;
        }
    }
    managers[0]->closeBuffer();
    managers[1]->closeBuffer();
    setPageMode(2);
    managers[0]->refresh(1);
    managers[1]->refresh(1);
    releaseCardIconHeapPair(reinterpret_cast<PagePair *>(this));
}

void CardOperationPage::runSlotMenu(int mode) {
    int done = 0;
    state = 0;
    while (!done) {
        switch (state) {
        case 0: {
            operation = mode;
            int save;
            switch (mode) {
            case 25:
                navigation.open("gamesave", 0);
                save = 1;
                break;
            case 26: case 27: default:
                navigation.open("gameload", 0);
                save = 0;
                break;
            case 28: case 29:
                navigation.open("gameload_g", 0);
                save = 0;
                break;
            }
            navigation.enter(0);
            MemorycardControl *control = reinterpret_cast<MemorycardControl *>(this);
            menu.open(control, save);
            while (!navigation.done) {
                menu.update(control);
                navigation.update();
                onUpdate();
            }
            navigation.close();
            break;
        }
        case 1:
            runFileOperation(24);
            state = 0;
            break;
        case 3:
            done = 1;
            break;
        }
    }
}

struct AutoReadMenu {
    MemorycardMenuItem *menu;
    AutoReadMenu() {
// Each release registers its own card-read menu initializer.
#if !GT3_SAVED_GAME_RESUME
        initCardReadMenuJp(this);
#elif GT3_MULTI_LANGUAGE_BOOT
        initCardReadMenuEu(this);
#else
        initCardReadMenuUs(this);
#endif
    }
    ~AutoReadMenu() { destroyCardReadMenu(this, 2); }
    void open(MemorycardControl *control, int status)
        __asm__("open__Q29gt2k_menu12CardReadMenuPQ29gt2k_menu17MemorycardControli");
    void update(MemorycardControl *control)
        __asm__("update__Q29gt2k_menu12CardReadMenuPQ29gt2k_menu17MemorycardControl");
};

void AutoReadPage::run(int mode) {
    base.operation = mode;
    AutoReadMenu menu;
    int status = queryFirstCardSave(&menu, this);
    if (!status) return;
    if (mode == 27) base.navigation.open("autoload", 0);
    base.navigation.enter(0);
    MemorycardControl *control = reinterpret_cast<MemorycardControl *>(this);
    menu.open(control, status);
    while (!base.navigation.done) {
        menu.update(control);
        base.navigation.update();
        static_cast<CardOperationPage *>(&base)->onUpdate();
    }
}

MemorycardFile *MemorycardControl::selectedFile() {
    return slots()->selectedFile();
}

MemorycardSlot *MemorycardControl::currentSlot() {
    return slots()->current();
}

MemorycardSlot *MemorycardControl::otherSlot() {
    MemorycardSlot *slot = currentSlot();
    if (!slot)
        return 0;
    if (slots()->first() == slot)
        return slots()->second();
    return slots()->first();
}

int MemorycardControl::currentPort() {
    return slots()->currentPort();
}

int MemorycardControl::otherPort() {
    MemorycardSlot *slot = otherSlot();
    if (!slot)
        return -1;
    extern MemorycardFileManagerBase *slotGetManager(const MemorycardSlot *)
        __asm__("getManager__CQ29gt2k_menu14MemorycardSlot");
    return slotGetManager(slot)->port();
}

MemorycardFileManagerBase *MemorycardControl::currentManager() {
    MemorycardSlot *slot = currentSlot();
    if (!slot)
        return 0;
    return slot->m_manager;
}

MemorycardFileManagerBase *MemorycardControl::otherManager() {
    MemorycardFileManagerBase *manager = currentManager();
    if (!manager)
        return 0;
    return m_managers[0] == manager ? m_managers[1] : m_managers[0];
}

bool MemorycardControl::isWorking() const {
    switch (m_operation) {
    case 16:
    case 18:
    case 22:
    case 25:
        return true;
    default:
        return false;
    }
}

// US and EU include virtual slot pad26 before notifyA and notifyB, shifting them by +1 from JP.
#if !GT3_SAVED_GAME_RESUME
enum { slotNotifyA = 27, slotNotifyB = 29 };
#else
enum { slotNotifyA = 28, slotNotifyB = 30 };
#endif

struct SlotInterface {
    const VirtualSlot *vtable;
    void notifyA(int arg) {
        const VirtualSlot &slot = vtable[slotNotifyA];
        reinterpret_cast<void (*)(void *, int)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, arg);
    }
    void notifyB(int arg) {
        const VirtualSlot &slot = vtable[slotNotifyB];
        reinterpret_cast<void (*)(void *, int)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, arg);
    }
};

bool MemorycardControlState::isConfirmState() const {
    switch (state) {
    case 12:
    case 17:
    case 19:
    case 21:
    case 23:
    case 26:
    case 27:
    case 28:
    case 29:
        return true;
    default:
        return false;
    }
}

void MemorycardControlState::notifySlotsA(int arg) {
    slots[0]->notifyA(arg);
    slots[1]->notifyA(arg);
}

void MemorycardControlState::notifySlotsB(int arg) {
    slots[0]->notifyB(arg);
    slots[1]->notifyB(arg);
}

void MemorycardControl::pauseManagers() {
    void *busy0 = m_managers[0]->buffer();
    void *busy1 = m_managers[1]->buffer();
    if (busy0) {
        m_managers[0]->pollScan();
    }
    if (busy1) {
        m_managers[1]->pollScan();
    }
    while (busy0 && !m_managers[0]->pollScan()) {
        setPageMode(1);
    }
    while (busy1 && !m_managers[1]->pollScan()) {
        setPageMode(1);
    }
    m_paused = 1;
}

void MemorycardControl::resumeManagers() {
    void *busy0 = m_managers[0]->buffer();
    void *busy1 = m_managers[1]->buffer();
    while (busy0 && !m_managers[0]->pollIdle()) {
        setPageMode(1);
    }
    while (busy1 && !m_managers[1]->pollIdle()) {
        setPageMode(1);
    }
    m_paused = 0;
}

} // namespace gt2k_menu

void initializePagePair(PagePair *pair) {
    if (!pair->active && pair->memory && pair->size) {
        int half = (pair->size / 2) & ~63;
        for (int i = 0; i < 2; ++i)
            initializePageHeap(i, pair->memory + i * half, half);
        allocatePages();
        pair->active = 1;
    }
}

extern "C" void releaseCardIconHeapPair(PagePair *cardObj) {
    if (cardObj->active) {
        resetPages();
        releasePage(1);
        releasePage(0);
        cardObj->active = 0;
    }
}

namespace gt2k_menu {

int CardOperationPage::execute(int mode, long key, long otherKey, int type, int category, int variant, int flags) {
    loadMcControlPage(this);
    initialize(mode, key, otherKey, type, category, variant);
    option = flags;
    switch (mode) {
    case 27:
        reinterpret_cast<AutoReadPage *>(this)->run(mode);
        break;
    case 25: case 26: case 28: case 29:
        runSlotMenu(mode);
        break;
    default:
        runFileOperation(mode);
        break;
    }
    teardownOperationPage(reinterpret_cast<char *>(this));
    closeMcControlPage(reinterpret_cast<char *>(this));
    return result;
}
} // namespace gt2k_menu

void allocShortmenuHeap(void *memory, int size);
void freeShortmenuHeap();

namespace gt2k_menu {

void initLoggerRender();

inline MemorycardControl::~MemorycardControl() {
    if (m_data) pdistd::free(m_data);
    delete m_sourceFile;
}

inline MemorycardControl::MemorycardControl(void *memory, int size)
    : m_pages(this), m_slots(this), m_pageMemory(memory), m_pageCapacity(size) {
    setMemorycardFileManagerPort(&m_storage[0], 0);
    setMemorycardFileManagerPort(&m_storage[1], 1);
    m_sourceFile = 0;
    m_data = 0;
    m_destination = 0;
    m_refreshRequested = false;
    m_paused = 0;
    m_savedViewX = m_savedViewY = 0.0f;
    m_viewX = m_viewY = 0.0f;
    m_iconX = m_iconY = 0.0f;
    m_comment[0] = 0;
    m_pagesActive = 0;
}

int runRecordDialog(int mode, unsigned long courseKey, unsigned long carKey, RaceRecordCode *code, void *memory,
                    int capacity, int category, int index, void *selection) {
    initLoggerRender();
    void *heap = pdistd::memalign(64, 0x60000);
    allocShortmenuHeap(heap, 0x60000);
    int result;
    {
        MemorycardControl control(memory, capacity);
        CardOperationPage &page = reinterpret_cast<CardOperationPage &>(control);
        result = page.execute(mode, courseKey, carKey, category, index, (int)code, (int)selection);
        setPageMode(1);
    }
    freeShortmenuHeap();
    pdistd::free(heap);
    return result;
}

} // namespace gt2k_menu
