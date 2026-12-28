#ifndef GT3_CORE_MENU_MEMORYCARD_CONTROL_H
#define GT3_CORE_MENU_MEMORYCARD_CONTROL_H

#include "gt3/edition.h"

#include "core/menu/control_base.h"
#include "core/menu/render_base.h"
#include "core/menu/page_manager.h"
#include "core/menu/memorycard/manager_tables.h"
#include "core/menu/memorycard/slots.h"
#include "core/menu/memorycard/file.h"

namespace gt2k_menu {

class Object;
class PageResources;

struct MemorycardScreen {
    unsigned char state[476];
    MemorycardLayout *layout;
    unsigned char layerState[2788 - 476 - 4];
    int currentLayer;
    Object *layers[8];
    unsigned char screenTail[2892 - 2792 - 32];
    bool finished;
};

void clearMcSlotsView(void *);
void *initMcSlotMenu(int *);

// Lists the bundled demos through the same dispatch as a card directory.
struct CardDemoManager {
    const VirtualSlot *dispatch;
    void *entries;
    int count;

    CardDemoManager() {
        dispatch = demoFileManagerDispatch;
        entries = 0;
        count = 0;
    }
    ~CardDemoManager() __asm__("_$_Q29gt2k_menu25MemorycardDemoFileManager");
};

struct CardManagerBase {
    virtual ~CardManagerBase();
};

struct CardManagerStorage : CardManagerBase {
#if !GT3_SAVED_GAME_RESUME
    unsigned char data[0x17b80 - 4];
#else
    unsigned char data[0x17be8 - 4];
#endif
    CardManagerStorage() __asm__("__Q29gt2k_menu15FileManagerInit");
    virtual ~CardManagerStorage();
} __attribute__((aligned(8)));

extern "C" void setMemorycardFileManagerPort(void *mgr, int port) __asm__("setPort__Q29gt2k_menu21MemorycardFileManageri");

enum CardSlotFlag { SLOT_FLAG_OFF, SLOT_FLAG_ON };

// The flags are an enum, not int: the constructor stores them independently of the panel's int fields.
struct CardSlotStorage {
    void *manager;
    int index, selection;
    CardSlotFlag active;
    CardSlotFlag dirty;
    int reserved[2];
    CardSlotFlag populated;
    MemorycardFile *newFile;

    CardSlotStorage() {
        index = 0;
        selection = 0;
        active = SLOT_FLAG_OFF;
        dirty = SLOT_FLAG_OFF;
        populated = SLOT_FLAG_OFF;
        newFile = 0;
    }
};

struct CardSlotsStorage {
    void *control;
    void *owner;
    CardSlotStorage first, second;
    Object *view;
    int current;
    MemorycardOperationMenu *operationMenu;
    int needsRefresh;
    float menuX, menuY;
    int flags;

    CardSlotsStorage(void *page) : control(page), owner(page) {
        view = 0;
        current = -1;
        operationMenu = 0;
        needsRefresh = 0;
        flags = 2;
    }
    ~CardSlotsStorage() { clearMcSlotsView(this); }
};

struct CardSlotMenu {
    int fields[6];

    CardSlotMenu() { initMcSlotMenu(fields); }
    ~CardSlotMenu() __asm__("_$_Q29gt2k_menu18MemorycardSlotMenu");
};

class MemorycardControl : public ControlBase {
    friend class MemorycardSlots;
    friend struct IconView;
    friend struct SingleIconView;
    friend class LoadWorkingMenu;
    RenderBase m_render;
    PageManager m_pages;
    CardDemoManager m_demos;
    CardManagerStorage m_storage[2];
    MemorycardFileManagerBase *m_managers[2];
    CardSlotsStorage m_slots;
    CardSlotMenu m_menu;
    int m_operation;
    int m_result;
    bool m_refreshRequested;
    int m_paused;
    MemorycardFile *m_sourceFile;
    void *m_data;
    int m_dataSize;
    MemorycardGT3File::Metadata m_metadata;
    MemorycardGT3File::LoadedMetadata *m_loadedMetadata;
    unsigned char m_progressState[0x748 - 0x72c];
    void *m_destination;
    float m_savedViewX;
    float m_savedViewY;
    float m_viewX;
    float m_viewY;
    float m_iconX;
    float m_iconY;
    float m_progressPrev;
    float m_progress;
    void *m_pageMemory;
    int m_pageCapacity;
    int m_pagesActive;
    int m_commentState;
    char m_comment[33];

public:
    MemorycardControl(void *memory, int size);
#ifdef GT3_EMIT_MEMORYCARD_CONTROL_RTTI
    virtual ~MemorycardControl() {}
#else
    virtual ~MemorycardControl();
#endif
    MemorycardFile *selectedFile();
    MemorycardSlot *currentSlot();
    MemorycardSlot *otherSlot();
    int currentPort();
    int otherPort();
    MemorycardFileManagerBase *currentManager();
    MemorycardFileManagerBase *otherManager();
    bool isWorking() const;
    void pauseManagers();
    void resumeManagers();
    int inputButtons() {
        Control *pad = &m_firstPad;
        return pad->pressed();
    }
    int confirmPressed() const { return m_firstPad.decide; }
    int operation() const { return m_operation; }
    int isPaused() const { return m_paused; }
    void setResult(int result) { m_result = result; }
    void requestRefresh() { m_refreshRequested = true; }
    MemorycardFile *sourceFile() const { return m_sourceFile; }
    void setIconPosition(float x, float y) {
        m_iconX = x;
        m_iconY = y;
    }
    void saveViewPosition() {
        m_savedViewX = m_viewX;
        m_savedViewY = m_viewY;
    }
    MemorycardScreen *screen() { return reinterpret_cast<MemorycardScreen *>(&m_pages); }
    void setFinished(bool finished) { screen()->finished = finished; }
    void finish(int result) {
        setResult(result);
        setFinished(true);
    }
    char *commentBuffer() { return m_comment; }
    void resetProgress() {
        m_progressPrev = 0.0f;
        m_progress = 0.0f;
    }
    void setProgress(float value) {
        m_progressPrev = m_progress;
        m_progress = value;
    }
    void *destination() { return m_destination; }
    MemorycardGT3File::Metadata *saveMetadata() { return &m_metadata; }
    void *saveData() { return m_data; }
    int saveSize() { return m_dataSize; }
    MemorycardSlots *slots() { return reinterpret_cast<MemorycardSlots *>(&m_slots); }
    PageResources *resources() { return reinterpret_cast<PageResources *>(screen()->layout); }
    Object *currentLayer() { return screen()->layers[screen()->currentLayer]; }
};

// The control as the manager helpers see it: its two card managers and the current operation.
struct MemorycardControlState {
#if !GT3_SAVED_GAME_RESUME
    unsigned char controlState[0x30550];
#else
    unsigned char controlState[0x30620];
#endif
    struct SlotInterface *slots[2];
    unsigned char slotsState[0x84];
    int state;

    bool isConfirmState() const;
    void notifySlotsA(int arg);
    void notifySlotsB(int arg);
};

} // namespace gt2k_menu

#endif
