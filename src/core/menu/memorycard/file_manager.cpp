#include "core/garage/reguration_result.h"
#include "core/menu/memorycard_file_cell_type.h"
#include "core/menu/memorycard/file_manager.h"
#include "core/menu/memorycard/directory_cache.h"
#include "core/menu/memorycard/manager_tables.h"
#include "core/menu/memorycard/slots.h"
#include "core/menu/page_manager.h"
#include "core/save/memory_card.h"
#include "core/system/virtual_slot.h"
#include "gt3/compiler.h"
#include "gt3/edition.h"
#include <eekernel.h>
#include <stddef.h>
#include <string.h>
#include "core/system/rtti_runtime.h"

int regulationCategoryIndex(unsigned long);
int regulationCarIndex(unsigned long);

namespace pdistd {
int startThread(void (*entry)(void *), void *arg, int priority, void *stack, int size);
}

extern "C" {
#if GT3_SAVED_GAME_RESUME
extern const VirtualSlot deletedFileVtable[] __asm__("_vt$Q29gt2k_menu21MemorycardDeletedFile");
#endif
void initCardFilePool(void *, unsigned) __asm__("__12CardFilePoolUi");
void destroyCardFileList(void *, int);
void destroyDirectoryCache(void *, int);
void destroyMcFileBase__9gt2k_menuPvi(void *, int);
void changeSearch__Q29gt2k_menu21MemorycardFileManageri(void *, int);
void setScanMode__Q29gt2k_menu21MemorycardFileManageri(void *, int);
void installScoring__Q29gt2k_menu21MemorycardFileManager(void *);
void flushMcDirectoryCache__9gt2k_menuv(char *);
void syncMcDirectoryCache__9gt2k_menuv(void *);
void syncDirectory__Q29gt2k_menu26MemorycardFileManagerState(void *);
int readCardFileSize(gt2k_menu::MemorycardFile *file, int port);

void slot_managerType() __asm__("__tfQ29gt2k_menu21MemorycardFileManager");
void slot_destroyManager() __asm__("release__Q29gt2k_menu18FileManagerStoragei");
void slot_fileAt() __asm__("fileAt__Q29gt2k_menu21MemorycardFileManageri");
void slot_isPS2Card() __asm__("hasPS2Card__CQ29gt2k_menu26MemorycardFileManagerState");
void slot_resetScan() __asm__("resetDirectory__Q29gt2k_menu21MemorycardFileManager");
void slot_requestIdle() __asm__("requestIdle__Q29gt2k_menu21MemorycardFileManager");
void slot_buildDirectory() __asm__("scanDirectory__Q29gt2k_menu21MemorycardFileManager");
void slot_clearResult() __asm__("clearResult__Q29gt2k_menu21MemorycardFileManager");
void slot_pollResult() __asm__("checkChanged__Q29gt2k_menu26MemorycardFileManagerState");
void slot_setPendingStart() __asm__("setPendingStart__Q29gt2k_menu21MemorycardFileManageri");
void slot_setPendingEnd() __asm__("setPendingEnd__Q29gt2k_menu21MemorycardFileManageri");
void slot_setPendingIndex() __asm__("setPendingIndex__Q29gt2k_menu21MemorycardFileManageri");
void slot_setFirstKey() __asm__("setFirstKey__Q29gt2k_menu21MemorycardFileManagerl");
void slot_setSecondKey() __asm__("setSecondKey__Q29gt2k_menu21MemorycardFileManagerl");
void slot_setCategory() __asm__("setCategory__Q29gt2k_menu21MemorycardFileManageri");
void slot_setVariant() __asm__("setVariant__Q29gt2k_menu21MemorycardFileManageri");
void slot_openBuffer() __asm__("activateCardDirectory");
void slot_closeBuffer() __asm__("flushIfDirty__Q29gt2k_menu26MemorycardFileManagerState");
void slot_pollScan() __asm__("pollScan__Q29gt2k_menu21MemorycardFileManager");
void slot_pollIdle() __asm__("pollIdle__Q29gt2k_menu21MemorycardFileManager");
void slot_refresh() __asm__("releaseIcons__Q29gt2k_menu21MemorycardFileManageri");
void slot_setScanMode() __asm__("setScanMode__Q29gt2k_menu21MemorycardFileManageri");
void slot_filterFiles() __asm__("changeSearch__Q29gt2k_menu21MemorycardFileManageri");
void slot_setType() __asm__("setType__Q29gt2k_menu21MemorycardFileManageri");
void slot_pageSize() __asm__("getMcManagerPageSize__9gt2k_menuv");

// The accessors that each release holds under its own names.
#if !GT3_SAVED_GAME_RESUME
void slot_port() __asm__("fileManagerCardPortJp__FUi");
void slot_fileCount() __asm__("fileManagerListedFilesJp__FUi");
void slot_status() __asm__("fileManagerScanStatusJp__FUi");
void slot_phase() __asm__("fileManagerScanPhaseJp__FUi");
void slot_result() __asm__("fileManagerScanResultJp__FUi");
void slot_buffer() __asm__("fileManagerListBufferJp__FUi");
#else
void slot_port() __asm__("getMcManagerVisibleCount__9gt2k_menuPCc");
void slot_fileCount() __asm__("getMcManagerPendingEnd__9gt2k_menuPCc");
void slot_status() __asm__("getMcManagerState__9gt2k_menuPCc");
void slot_phase() __asm__("getMcManagerPendingIndex__9gt2k_menuPCc");
void slot_result() __asm__("getMcManagerWaitForScan__9gt2k_menuPCc");
void slot_buffer() __asm__("getMcManagerScanFlag__9gt2k_menuPCc");
void slot_updateDirectory() __asm__("rescanDirectory__Q29gt2k_menu21MemorycardFileManager");
#endif

extern const VirtualSlot managerDispatch[];
extern const VirtualSlot fileManagerBaseDispatch[];

} // extern "C"

namespace gt2k_menu {

extern void buildMcSearchPattern(char *dst, int prefix);
extern void buildReplaySearchPattern(char *dst);
extern void buildBestlapSearchPattern(char *dst);
extern void buildSettingSearchPattern(char *dst);
extern void setMcDirCachePath(MemorycardDirectoryCache *, const char *);
extern "C" void clearFileList(MemorycardFileList *);
int countMcDirCacheEntries(MemorycardDirectoryCache *cache);
int matchesMcRegionDir(const char *);
int getMcEntryPrefix(const char *);
int decodeIdField0(const char *);
int decodeIdField1(const char *);
int decodeIdField2(const char *);
int decodeIdField3(const char *);

// Construction view of the storage released by FileManagerStorage::release.
// Unwinding a partially built manager destroys only completed members.
struct ManagerBase {
    const void *dispatch;
    ~ManagerBase() { dispatch = fileManagerBaseDispatch; }
};

struct ManagerDirectory : MemorycardDirectoryCache {
    ManagerDirectory(int total, int pageSize) : MemorycardDirectoryCache(total, pageSize) {}
    ~ManagerDirectory() { destroyDirectoryCache(this, 0); }
};

struct ManagerFilePool {
    char data[0x2c];
    ManagerFilePool() { initCardFilePool(this, 200); }
    ~ManagerFilePool() { destroyCardFileList(this, 0); }
};

struct DummyCardFile {
    void *links[2];
    const void *dispatch;
    int reserved;
    long entryAndStatus[11];
    DummyCardFile();
    ~DummyCardFile() { destroyMcFileBase__9gt2k_menuPvi(this, 0); }
};

#if GT3_SAVED_GAME_RESUME
struct DeletedCardFile : DummyCardFile {
    DeletedCardFile() { dispatch = deletedFileVtable; }
};
#endif

struct FileManagerInit : ManagerBase {
    int scanState;
    struct Record { int index, flags; long key; } records[4000];
    ManagerDirectory directory;
    ManagerFilePool files;
    DummyCardFile dummy;
#if GT3_SAVED_GAME_RESUME
    DeletedCardFile deleted;
#endif
    int port, total, count, mode, limit, type;
    long firstKey, secondKey;
    int category, variant;
    int result, phase, scanFlags, scanEnabled, scanOffset;
    int cursor, firstVisible, visibleCount;
    int pendingStart, pendingEnd, pendingIndex;
    unsigned bufferAddress;

    FileManagerInit();
};

// Install the derived dispatch after the base cleanup becomes active, but
// before the directory constructor can throw.
FileManagerInit::FileManagerInit() : directory((dispatch = managerDispatch, 512), 32) {
    scanEnabled = 1;
    bufferAddress = 0;
    result = 0;
    phase = 0;
    scanFlags = 0;
    type = 0;
    scanState = 0;
    port = 0;
    cursor = 0;
    firstVisible = 0;
    pendingStart = -1;
    pendingEnd = -1;
    pendingIndex = -1;
    total = -1;
    visibleCount = 16;
    count = -1;
    mode = 13;
    limit = 6;
    firstKey = 0;

    changeSearch__Q29gt2k_menu21MemorycardFileManageri(this, 0);
    setScanMode__Q29gt2k_menu21MemorycardFileManageri(this, 0);
    installScoring__Q29gt2k_menu21MemorycardFileManager(this);
}

struct FileManagerStorage {
    const VirtualSlot *dispatch;
    char records[0xfa08 - 4];
    char directory[0x5c];
    char files[0x2c];
    char dummy[104];
#if GT3_SAVED_GAME_RESUME
    char deleted[104];
#endif
    char scan[0x5c];
    int dirty;
    void release(int flags);
};

void FileManagerStorage::release(int flags) {
    dispatch = managerDispatch;
    if (dirty) flushMcDirectoryCache__9gt2k_menuv(reinterpret_cast<char *>(this));
#if GT3_SAVED_GAME_RESUME
    destroyMcFileBase__9gt2k_menuPvi(deleted, 2);
#endif
    destroyMcFileBase__9gt2k_menuPvi(dummy, 2);
    destroyCardFileList(files, 2);
    destroyDirectoryCache(directory, 2);
    dispatch = fileManagerBaseDispatch;
    if (flags & 1) __builtin_delete(this);
}

void MemorycardFileManager::resetDirectory() {
    m_scanFlags = 0;
    m_scanEnabled = 1;
    m_scanState = 0;
    m_scanOffset = 0;
    m_cursor = 0;
    m_firstVisible = 0;
    m_total = -1;
    m_count = -1;
    m_directory.reset();
    clearFileList(&m_files);
}

void MemorycardFileManager::setPort(int port) {
    m_port = port * 4;
    m_files.setPort(m_port);
    m_directory.setPort(m_port);
}

MemorycardFile *MemorycardFileManager::fileAt(int position) {
    if (position < 0 || position >= m_count)
        return 0;
    int index = m_records[position].index;
#if GT3_SAVED_GAME_RESUME
    if (index < 0)
        return &m_deleted;
#endif
    MemorycardFile *file = m_files.findByIndex(index);
    if (!file)
        return &m_dummy;
    return file;
}

struct McDirEntry64 {
    unsigned char raw[0x1c];
    char name[0x40 - 0x1c];
} __attribute__((aligned(8)));

extern "C" McDirEntry64 *findDirectoryEntry(void *cache, int index);
int finalizeDirectoryScan(MemorycardFileManager *self);
int filterDirectoryRecords(MemorycardFileManager *manager);

bool MemorycardFileManager::scanDirectory() {
    m_directory.reset();
    m_files.markStale();
    int i = 0;
    McDirEntry64 *entry;
    while ((entry = findDirectoryEntry(&m_directory, i)) != 0) {
        MemorycardFile *file = m_files.findByName(entry->name);
        if (file != 0) {
            MemorycardFile::Entry *dst = &file->m_entry;
            dst->index = i;
            *reinterpret_cast<McDirEntry64 *>(dst->attributes + 4) = *entry;
        }
        ++i;
    }
    if (reinterpret_cast<MemorycardSlots *>(&m_directory)->takeEvent()) {
        return false;
    }
    m_total = i;
    if (m_type == 0) {
        m_count = i;
    }
    m_files.removeStale();
    finalizeDirectoryScan(this);
    return true;
}

#if GT3_SAVED_GAME_RESUME
int MemorycardFileManager::findKey(int key) const {
    for (int i = 0; i < m_count; ++i) {
        const Record *record = &m_records[i];
        if (record->key == key)
            return i;
    }
    return -1;
}

bool MemorycardFileManager::rescanDirectory() {
    int i;
    for (i = 0; i < m_count; ++i) {
        m_records[i].key = m_records[i].index;
        m_records[i].index = -1;
    }
    m_directory.reset();
    m_files.markStale();
    i = 0;
    McDirEntry64 *entry;
    while ((entry = findDirectoryEntry(&m_directory, i)) != 0) {
        MemorycardFile *file = m_files.findByName(entry->name);
        if (file) {
            MemorycardFile::Entry *dst = &file->m_entry;
            int oldIndex = dst->originalIndex();
            dst->index = i;
            *reinterpret_cast<McDirEntry64 *>(dst->attributes + 4) = *entry;
            m_records[findKey(oldIndex)].index = i;
        }
        ++i;
    }
    if (reinterpret_cast<MemorycardSlots *>(&m_directory)->takeEvent()) return false;
    m_total = i;
    m_files.removeStale();
    return true;
}
#endif

struct MemorycardFileManagerState {
#if !GT3_SAVED_GAME_RESUME
    unsigned char pad0[0xfaf8];
#else
    unsigned char pad0[0xfb60];
#endif
    int handle;
    unsigned char pad1[0x2c];
    int changed;
    unsigned char pad2[0x28];
    int dirty;

    int checkChanged();
    void flushIfDirty();
    void syncDirectory();
    bool hasPS2Card() const;
    int getMaxSlots() const;
};

int MemorycardFileManagerState::checkChanged() {
    if (mcTakeChanged(handle) != 0) {
        changed = 1;
    }
    return changed;
}

struct ScanFile {
    static const VirtualSlot *vtable(MemorycardFile *file) {
        return *reinterpret_cast<const VirtualSlot *const *>(
            reinterpret_cast<const char *>(file) + 8);
    }
    static int readMetadata(MemorycardFile *file, int port) {
        const VirtualSlot &slot = vtable(file)[10];
        return reinterpret_cast<int (*)(void *, int)>(slot.function)(
            reinterpret_cast<char *>(file) + slot.adjust, port);
    }
    static int hasIcon(MemorycardFile *file) {
        const VirtualSlot &slot = vtable(file)[11];
        return reinterpret_cast<int (*)(void *)>(slot.function)(
            reinterpret_cast<char *>(file) + slot.adjust);
    }
    static int loadIcon(MemorycardFile *file, int port, int flags) {
        const VirtualSlot &slot = vtable(file)[13];
        return reinterpret_cast<int (*)(void *, int, int)>(slot.function)(
            reinterpret_cast<char *>(file) + slot.adjust, port, flags);
    }
    static void releaseIcon(MemorycardFile *file, int skipSync) {
        const VirtualSlot &slot = vtable(file)[14];
        reinterpret_cast<void (*)(void *, int)>(slot.function)(
            reinterpret_cast<char *>(file) + slot.adjust, skipSync);
    }
};

void MemorycardFileManager::releaseIcons(int skipSync) {
    ListIterator<MemorycardFile> it(&m_files);
    while (MemorycardFile *file = it.next())
        ScanFile::releaseIcon(file, skipSync);
}

struct DirectoryView {
    virtual void reserved1();
    virtual void reserved2();
    virtual void reserved3();
    virtual void reserved4();
    virtual void reserved5();
    virtual void reserved6();
    virtual void reserved7();
    virtual void reserved8();
    virtual void activate();
};

#if !GT3_SAVED_GAME_RESUME
enum { directoryActiveOffset = 0xfb54, stateOffset = 0xfb58 };
#else
enum { directoryActiveOffset = 0xfbbc, stateOffset = 0xfbc0 };
#endif

struct DirectoryActiveState {
    unsigned char statePad[directoryActiveOffset];
    int active;
};

// The worker runs on a private 32 KiB stack immediately after the
// scan requests. The Japanese manager has no deleted-file sentinel.
struct DirectoryWorkerStorage {
#if !GT3_SAVED_GAME_RESUME
    unsigned char files[0xfb2c];
#else
    unsigned char files[0xfb94];
#endif
    int phase;
    int scan[10];
    int state;
    int waitForScan, waitForUpdate, waitForIdle;
    unsigned char stack[0x8000 + 16];
    int threadId;
};

extern "C" void finishActivation(DirectoryWorkerStorage *worker);

extern "C" void activateCardDirectory(DirectoryView *pageObj) {
    DirectoryActiveState *state = reinterpret_cast<DirectoryActiveState *>(pageObj);
    if (!state->active) {
        pageObj->activate();
        state->active = 1;
        finishActivation(reinterpret_cast<DirectoryWorkerStorage *>(pageObj));
    }
}

void MemorycardFileManagerState::flushIfDirty() {
    if (dirty != 0) {
        flushMcDirectoryCache__9gt2k_menuv(reinterpret_cast<char *>(this));
        dirty = 0;
    }
}

void MemorycardFileManagerState::syncDirectory() {
    syncMcDirectoryCache__9gt2k_menuv(this);
}

extern "C" void finishActivation(DirectoryWorkerStorage *worker) {
    worker->waitForScan = 0;
    worker->waitForUpdate = 0;
    worker->waitForIdle = 0;
    worker->phase = 0;
    worker->state = 0;
    worker->threadId = pdistd::startThread(syncDirectory__Q29gt2k_menu26MemorycardFileManagerState,
        worker, 16, reinterpret_cast<void *>((reinterpret_cast<int>(worker->stack) + 15) & ~15), 0x8000);
}

extern "C" void flushMcDirectoryCache__9gt2k_menuv(char *cardObj) {
    MemorycardFileManager *mgr = reinterpret_cast<MemorycardFileManager *>(cardObj);
    while (!mgr->pollUpdate())
        setPageMode(1);
    *reinterpret_cast<int *>(cardObj + stateOffset) = 4;
    while (!mgr->isIdle())
        setPageMode(1);
}

bool MemorycardFileManagerState::hasPS2Card() const {
    return mcGetType(handle) == 2;
}

bool MemorycardFileManager::isIdle() const {
    return m_state == 0;
}

bool MemorycardFileManager::pollScan() {
    if (m_state == 2) {
        m_waitForScan = 0;
        return true;
    }
    m_waitForScan = 1;
    return false;
}

bool MemorycardFileManager::pollIdle() {
    if (m_state == 0) {
        m_waitForIdle = 0;
        return true;
    }
    m_waitForIdle = 1;
    return false;
}

bool MemorycardFileManager::pollUpdate() {
    if (m_state == 3) {
        m_waitForUpdate = 0;
        return true;
    }
    m_waitForUpdate = 1;
    return false;
}

inline void MemorycardFileManager::runDirectoryWorker() {
    for (;;) {
        if (m_pendingStart >= 0) {
            m_cursor = m_pendingStart;
            m_pendingStart = -1;
        }
        if (m_pendingEnd >= 0) {
            m_firstVisible = m_pendingEnd;
            m_pendingEnd = -1;
        }
        if (m_pendingIndex >= 0) {
            m_visibleCount = m_pendingIndex;
            m_pendingIndex = -1;
        }
        if (m_state.value != 4) {
            if (m_phase || m_waitForUpdate) {
                m_state.value = 3;
                m_waitForUpdate = 0;
            }
            if (m_waitForScan) {
                m_state.value = 2;
                m_waitForScan = 0;
            }
            if (m_waitForIdle) {
                m_state.value = 0;
                m_waitForIdle = 0;
            }
        }
        m_scanFlags = isPS2Card();
        switch (m_state.value) {
        case 2: case 3: break;
        case 4:
            m_state.value = 0;
            ExitDeleteThread();
            continue;
        case 0: stepDirectoryScan(); break;
        }
        setPageMode(1);
    }
}

extern "C" void syncMcDirectoryCache__9gt2k_menuv(void *arg) {
    static_cast<MemorycardFileManager *>(arg)->runDirectoryWorker();
}

extern "C" {
int scanAroundCursor(MemorycardFileManager *manager);
int scanVisibleCardIcons(MemorycardFileManager *manager);
int scanCardMetadataPass(MemorycardFileManager *manager);
int scanCardEntryPass(MemorycardFileManager *manager);
int scanCardIconPass(MemorycardFileManager *manager);
}

// A pass returns 1 once it has nothing left to read and 0 after reading one
// file; 2 is accepted as well, and any other status is a card error.
#define REPORT_PASS(status) \
    if (status != 0 && status != 2) m_phase = 1

// A pass that is not done yet ends this step; the worker thread calls again.
#define RUN_PASS(scan) { \
    int status = scan(this); \
    result = status; \
    if (result != 1) { \
        REPORT_PASS(status); \
        return; \
    } \
}

// One step of the worker thread: count the directory, order it, then read the
// files nearest the cursor first and the rest in passes of rising cost.
void MemorycardFileManager::stepDirectoryScan() {
    if (mcTakeChanged(m_port)) {
        m_result = 1;
        resetScan();
        setPageMode(10);
        return;
    }
    if (!m_scanFlags) {
        setPageMode(10);
        return;
    }
    if (!mcGetFormatted(m_port)) {
        setPageMode(10);
        m_scanEnabled = 0;
        return;
    }
    m_scanEnabled = 1;
    m_scanOffset = 1;
    if (m_total < 0) {
        m_total = countMcDirCacheEntries(&m_directory);
        if (m_total < 0) m_phase = 1;
        return;
    }
    if (!m_scanState) {
        int status = finalizeDirectoryScan(this);
        REPORT_PASS(status);
        return;
    }
    int result;
    RUN_PASS(scanAroundCursor)
    RUN_PASS(scanVisibleCardIcons)
    RUN_PASS(scanCardMetadataPass)
    RUN_PASS(scanCardEntryPass)
    RUN_PASS(scanCardIconPass)
    setPageMode(1);
}

int MemorycardFileManager::scoreCallback(void *context, MemorycardFile *file) {
    return static_cast<MemorycardFileManager *>(context)->scoreFile(file);
}

int MemorycardFileManager::scoreFile(MemorycardFile *file) {
    return distanceFromView(findIndex(file->m_entry.index));
}

int MemorycardFileManager::distanceFromView(int position) const {
    position -= m_firstVisible;
    if (position < 0)
        return -position;
    if (position >= m_visibleCount)
        return position - m_visibleCount;
    else
        return 0;
}

void MemorycardFileManager::installScoring() {
    m_files.setScore(scoreCallback, this);
}

int MemorycardFileManager::findIndex(int index) const {
    for (int i = 0; i < m_count; ++i) {
        const Record *record = &m_records[i];
        if (index == record->index)
            return i;
    }
    return -1;
}

void MemorycardFileManager::changeSearch(int filter) {
    if (m_limit == filter) return;
    m_limit = filter;
    char pattern[64];
    switch (filter) {
    case 2: buildMcSearchPattern(pattern, -1); break;
    case 3: buildReplaySearchPattern(pattern); break;
    case 4: buildBestlapSearchPattern(pattern); break;
    case 5: buildSettingSearchPattern(pattern); break;
    case 0:
    case 1:
    default: strcpy(pattern, "/*"); break;
    }
    clearFileList(&m_files);
    setMcDirCachePath(&m_directory, pattern);
}

void MemorycardFileManager::setType(int type) {
    if (type != m_type) {
        m_type = type;
        m_count = -1;
        m_scanState = 0;
    }
}

void MemorycardFileManager::setFirstKey(long key) {
    m_firstKey = key;
}

void MemorycardFileManager::setSecondKey(long key) {
    m_secondKey = key;
}

void MemorycardFileManager::setCategory(int category) {
    m_category = category;
}

void MemorycardFileManager::setVariant(int variant) {
    m_variant = variant;
}

void MemorycardFileManager::setScanMode(int mode) {
    if (!m_scanState || m_scanMode != mode) {
        m_scanState = 0;
        m_scanMode = mode;
    }
}

int finalizeDirectoryScan(MemorycardFileManager *manager) {
    switch (manager->m_scanMode) {
    case 7: case 8: case 9: case 10: case 11: case 12: {
        int result = filterDirectoryRecords(manager);
        if (result) return result;
        break;
    }
    case 0: case 1: case 2: case 3: case 4: case 5: case 6:
    default:
        for (int i = 0; i < manager->m_total; ++i) {
            manager->m_records[i].index = i;
            manager->m_records[i].sortKey = 0;
        }
        manager->m_count = manager->m_total;
        break;
    }
    manager->m_scanState = 1;
    return 0;
}

struct DirectoryScan {
    struct Record {
        int index;
        int flags;
        unsigned long key;
    };
    void *dispatch;
    int initialized;
    Record records[4000];
    MemorycardDirectoryCache directory;
    MemorycardFileList files;
    MemorycardDummyFile dummy;
#if GT3_SAVED_GAME_RESUME
    MemorycardDeletedFile deleted;
#endif
    int port, total, count, mode, limit, type;
    long firstKey, secondKey;
    int category, variant;
};

struct ScanEntry {
    unsigned char data[64];
} __attribute__((aligned(8)));

extern "C" void sortDirectoryRecords(DirectoryScan *scan, int first, int last);

int filterDirectoryRecords(MemorycardFileManager *manager) {
    DirectoryScan *scan = reinterpret_cast<DirectoryScan *>(manager);
    int first = 0, last = scan->total;
    int category = -1;
    if (scan->firstKey) category = regulationCategoryIndex(scan->firstKey);
    int car = -1;
    if (scan->secondKey) car = regulationCarIndex(scan->secondKey);
    int i;
    for (i = 0; i < scan->total; ++i) {
        ScanEntry *entry = reinterpret_cast<ScanEntry *>(findDirectoryEntry(&scan->directory, i));
        if (!entry) return 3;
        const char *name = reinterpret_cast<McDirEntry *>(entry)->entryName;
        if (matchesMcRegionDir(name)) {
            int prefix = getMcEntryPrefix(name);
            int entryCategory = decodeIdField1(name);
            int entryCar = decodeIdField0(name);
            int field2 = decodeIdField2(name);
            int field3 = decodeIdField3(name);
            unsigned long key = 0;
            if ((scan->mode == 9 || scan->mode == 12) && category >= 0 && category != entryCategory) key = 1;
            if (scan->mode == 10 && car >= 0 && car != entryCar) key = 1;
            if ((scan->mode == 9 || scan->mode == 12) && scan->category > 0 && scan->category != field2) key = 1;
            if ((scan->mode == 9 || scan->mode == 12) && scan->variant > 0 && scan->variant != field3) key = 1;
            if (scan->mode == 8 && prefix != 'R' && prefix != 'B') key = 1;
            if ((scan->mode == 9 || scan->mode == 12) && prefix != 'B') key = 1;
            if (scan->mode == 10 && prefix != 'S') key = 1;
            if (scan->mode == 7 && prefix == 'G') key = 2;
            if (scan->mode == 12 && field2 == 17) key = 1;
            scan->records[first].index = i;
            scan->records[first++].key = key;
        } else {
            --last;
            scan->records[last].index = i;
            scan->records[last].key = -1;
        }
    }
    sortDirectoryRecords(scan, 0, first - 1);
    sortDirectoryRecords(scan, last, scan->total - 1);
    i = 0;
    while (i < scan->total) {
        int start = i;
        unsigned long key = scan->records[start].key;
        if (scan->type && key) break;
        ++i;
        while (i < scan->total && scan->records[i].key == key) ++i;
        if (i - start > 1) {
            for (int j = start; j < i; ++j) {
                char *row = reinterpret_cast<char *>(scan) + j * sizeof(DirectoryScan::Record);
                DirectoryScan::Record *record = reinterpret_cast<DirectoryScan::Record *>(row + offsetof(DirectoryScan, records));
                ScanEntry *entry = reinterpret_cast<ScanEntry *>(findDirectoryEntry(&scan->directory, record->index));
                if (!entry) return 3;
                record->key = ~reinterpret_cast<unsigned long *>(entry)[1];
            }
            sortDirectoryRecords(scan, start, i - 1);
        }
    }
    scan->count = i;
    return 0;
}

extern "C" void sortDirectoryRecords(DirectoryScan *scan, int first, int last) {
    if (last < 0 || last < first) return;
    unsigned long pivot = scan->records[(first + last) >> 1].key;
    int left = first, right = last;
    for (;;) {
        while (scan->records[left].key < pivot) ++left;
        while (scan->records[right].key > pivot) --right;
        if (left >= right) break;
        DirectoryScan::Record tmp;
        tmp = scan->records[left];
        scan->records[left] = scan->records[right];
        scan->records[right] = tmp;
        ++left;
        --right;
    }
    if (first < left - 1) sortDirectoryRecords(scan, first, left - 1);
    if (right + 1 < last) sortDirectoryRecords(scan, right + 1, last);
}

struct ScanView {
#if !GT3_SAVED_GAME_RESUME
    char prefix[0xfb00];
#else
    char prefix[0xfb68];
#endif
    int count;
    int reserved[14];
    int cursor;
    int first;
    int visible;
};

extern "C" int scanMetadata(MemorycardFileManager *manager, int index, int force);
extern "C" int scanIcon(MemorycardFileManager *manager, int index);

extern "C" int scanAroundCursor(MemorycardFileManager *manager) {
    ScanView *managerObj = reinterpret_cast<ScanView *>(manager);
    for (int i = 0; i < managerObj->visible; ++i) {
        int status = scanMetadata(manager, managerObj->cursor - i, 1);
        if (status != 1) return status;
        if (i < 3) {
            status = manager->scanEntry(managerObj->cursor - i);
            if (status != 1) return status;
        }
        if (i == 0) {
            status = scanIcon(manager, managerObj->cursor);
            if (status != 1) return status;
        }
        status = scanMetadata(manager, managerObj->cursor + i + 1, 1);
        if (status != 1) return status;
        if (i < 2) {
            status = manager->scanEntry(managerObj->cursor + i + 1);
            if (status != 1) return status;
        }
    }
    return 1;
}

extern "C" int scanCardMetadataPass(MemorycardFileManager *manager) {
    ScanView *managerObj = reinterpret_cast<ScanView *>(manager);
    for (int i = managerObj->visible; i < managerObj->count; ++i) {
        int status = scanMetadata(manager, managerObj->cursor - i, 0);
        if (status != 1)
            return status;
        status = scanMetadata(manager, managerObj->cursor + i + 1, 0);
        if (status != 1)
            return status;
    }
    return 1;
}

extern "C" int scanMetadata(MemorycardFileManager *manager, int index, int force) {
    DirectoryScan *scan = reinterpret_cast<DirectoryScan *>(manager);
    if (index < 0 || index >= scan->count)
        return 1;
    int entryIndex = scan->records[index].index;
    MemorycardFile *file = scan->files.findByIndex(entryIndex);
    if (file) {
        if (file->isReady()) return 1;
    } else {
        if (!force && !scan->files.hasSpace()) {
            int score = manager->scoreFile(scan->files.highestScore());
            if (manager->distanceFromView(index) >= score)
                return 1;
        }
        ScanEntry *source = reinterpret_cast<ScanEntry *>(findDirectoryEntry(&scan->directory, entryIndex));
        if (!source) return 3;
        MemorycardFile::Entry entry;
        entry.index = entryIndex;
        *reinterpret_cast<ScanEntry *>(entry.attributes + 4) = *source;
        file = scan->files.addEntry(&entry);
        if (!file) return 5;
    }
    if (!ScanFile::readMetadata(file, scan->port)) {
        int result = mcGetResult(scan->port);
        if (result == 1 || result == 2)
            return scan->files.markDamaged(file) ? 0 : 5;
        if (file->countRetry() >= 5)
            scan->files.markDamaged(file);
        return 0;
    }
    switch (scan->mode) {
    case 8: file->filter('R', 0, 0, 0, 0); break;
    case 9:
    case 12: file->filter('B', scan->firstKey, 0, scan->category, scan->variant); break;
    case 10: file->filter('S', 0, scan->secondKey, 0, 0); break;
    default: file->filter(0, 0, 0, 0, 0); break;
    }
    return 0;
}

extern "C" int scanCardEntryPass(MemorycardFileManager *manager) {
    ScanView *managerObj = reinterpret_cast<ScanView *>(manager);
    for (int i = 0; i < managerObj->count; ++i) {
        int status = manager->scanEntry(managerObj->cursor - i);
        if (status != 1)
            return status;
        status = manager->scanEntry(managerObj->cursor + i + 1);
        if (status != 1)
            return status;
    }
    return 1;
}

// Reads one file's header; false asks the scanner to try it again.
int MemorycardFileManager::scanEntry(int index) {
    if (index < 0 || index >= m_count)
        return 1;
    MemorycardFile *file = m_files.findByIndex(m_records[index].index);
    if (!file || file->status() >= 0 || file->status() == -2)
        return 1;
    if (readCardFileSize(file, m_port))
        return 0;
    if (file->countRetry() >= 5) {
        m_files.markDamaged(file);
        file->setStatus(-2);
    }
    return 0;
}

extern "C" int scanVisibleCardIcons(MemorycardFileManager *manager) {
    ScanView *managerObj = reinterpret_cast<ScanView *>(manager);
    for (int i = 0; i < managerObj->visible; ++i) {
        int left = managerObj->cursor - i;
        if (left >= managerObj->first) {
            int status = scanIcon(manager, left);
            if (status != 1)
                return status;
        }
        int right = managerObj->cursor + i + 1;
        if (right < managerObj->first + managerObj->visible) {
            int status = scanIcon(manager, right);
            if (status != 1)
                return status;
        }
    }
    return 1;
}

extern "C" int scanCardIconPass(MemorycardFileManager *manager) {
    ScanView *managerObj = reinterpret_cast<ScanView *>(manager);
    for (int i = 0; i < managerObj->count; ++i) {
        int status = scanIcon(manager, managerObj->cursor - i);
        if (status != 1)
            return status;
        status = scanIcon(manager, managerObj->cursor + i + 1);
        if (status != 1)
            return status;
    }
    return 1;
}

extern "C" int scanIcon(MemorycardFileManager *manager, int index) {
    DirectoryScan *scan = reinterpret_cast<DirectoryScan *>(manager);
    if (index < 0 || index >= scan->count)
        return 1;
    MemorycardFile *file = scan->files.findByIndex(scan->records[index].index);
    if (!file || ScanFile::hasIcon(file))
        return 1;
    if (!ScanFile::loadIcon(file, scan->port, 0)) {
        if (file->countRetry() >= 5)
            scan->files.markDamaged(file);
        return 0;
    }
    if (ScanFile::hasIcon(file)) return 0;
    MemorycardFile *victim = scan->files.highestEligibleScore();
    if (!victim) return 0;
    int score = manager->scoreFile(victim);
    if (score < manager->scoreFile(file)) return 0;
    ScanFile::releaseIcon(victim, 0);
    return 0;
}

static inline const MemorycardFileManager *fileManagerAt(const char *mgr) {
    return reinterpret_cast<const MemorycardFileManager *>(mgr);
}

static inline const MemorycardFileManager *fileManagerAtAddr(unsigned int address) {
    return reinterpret_cast<const MemorycardFileManager *>(address);
}

// The class table places these six in its fileCount, buffer, status, result, phase and port slots,
// in the order below; their recorded names predate that reading.
int getMcManagerPageSize() {
    return 4;
}

#if GT3_SAVED_GAME_RESUME
int getMcManagerPendingEnd(const char *mgr) {
    return fileManagerAt(mgr)->listedFiles();
}

void *getMcManagerScanFlag(const char *mgr) {
    return fileManagerAt(mgr)->listBuffer();
}

int getMcManagerState(const char *mgr) {
    return fileManagerAt(mgr)->scanStatus();
}

int getMcManagerWaitForScan(const char *mgr) {
    return fileManagerAt(mgr)->scanResult();
}

int getMcManagerPendingIndex(const char *mgr) {
    return fileManagerAt(mgr)->scanPhase();
}
#endif

} // namespace gt2k_menu

#if !GT3_SAVED_GAME_RESUME
// The Japanese copies of the file manager's inline status slots.
int fileManagerListedFilesJp(unsigned int manager) {
    return gt2k_menu::fileManagerAtAddr(manager)->listedFiles();
}

void *fileManagerListBufferJp(unsigned int manager) {
    return gt2k_menu::fileManagerAtAddr(manager)->listBuffer();
}

int fileManagerScanStatusJp(unsigned int manager) {
    return gt2k_menu::fileManagerAtAddr(manager)->scanStatus();
}

int fileManagerScanResultJp(unsigned int manager) {
    return gt2k_menu::fileManagerAtAddr(manager)->scanResult();
}

int fileManagerScanPhaseJp(unsigned int manager) {
    return gt2k_menu::fileManagerAtAddr(manager)->scanPhase();
}
#endif

namespace gt2k_menu {

void MemorycardFileManager::setPendingIndex(int index) {
    m_pendingIndex = index;
}

void MemorycardFileManager::setPendingEnd(int end) {
    m_pendingEnd = end;
}

void MemorycardFileManager::setPendingStart(int start) {
    m_pendingStart = start;
}

void MemorycardFileManager::clearResult() {
    m_result = 0;
}

void MemorycardFileManager::requestIdle() {
    m_waitForIdle = 1;
    m_phase = 0;
}

#if GT3_SAVED_GAME_RESUME
int getMcManagerVisibleCount(const char *mgr) {
    return fileManagerAt(mgr)->cardPort();
}
#endif

} // namespace gt2k_menu

#if !GT3_SAVED_GAME_RESUME
int fileManagerCardPortJp(unsigned int manager) {
    return gt2k_menu::fileManagerAtAddr(manager)->cardPort();
}
#endif

extern "C" {

// MemorycardFileManager's virtual table, in the order of its base class. The first release has no
// slot for rescanning a directory.
const VirtualSlot managerDispatch[] = {
    VIRTUAL_SLOT(managerType),
    VIRTUAL_SLOT(destroyManager),
    VIRTUAL_SLOT(port),
    VIRTUAL_SLOT(fileCount),
    VIRTUAL_SLOT(fileAt),
    VIRTUAL_SLOT(isPS2Card),
    VIRTUAL_SLOT(status),
    VIRTUAL_SLOT(phase),
    VIRTUAL_SLOT(result),
    VIRTUAL_SLOT(resetScan),
    VIRTUAL_SLOT(requestIdle),
    MANAGER_DIRECTORY_SLOTS,
    VIRTUAL_SLOT(clearResult),
    VIRTUAL_SLOT(pollResult),
    VIRTUAL_SLOT(setPendingStart),
    VIRTUAL_SLOT(setPendingEnd),
    VIRTUAL_SLOT(setPendingIndex),
    VIRTUAL_SLOT(setFirstKey),
    VIRTUAL_SLOT(setSecondKey),
    VIRTUAL_SLOT(setCategory),
    VIRTUAL_SLOT(setVariant),
    VIRTUAL_SLOT(openBuffer),
    VIRTUAL_SLOT(closeBuffer),
    VIRTUAL_SLOT(buffer),
    VIRTUAL_SLOT(pollScan),
    VIRTUAL_SLOT(pollIdle),
    VIRTUAL_SLOT(refresh),
    VIRTUAL_SLOT(setScanMode),
    VIRTUAL_SLOT(filterFiles),
    VIRTUAL_SLOT(setType),
    VIRTUAL_SLOT(pageSize),
};

void base_destroyBase() __asm__("destroyFileManagerBase");

// MemorycardFileManagerBase's table. Only the two list accessors are pure.
const VirtualSlot fileManagerBaseDispatch[] = {
    BASE_VIRTUAL_SLOT(baseType),
    BASE_VIRTUAL_SLOT(destroyBase),
    BASE_VIRTUAL_SLOT(port),
    BASE_VIRTUAL_SLOT(pureVirtual),
    BASE_VIRTUAL_SLOT(pureVirtual),
    BASE_VIRTUAL_SLOT(isPS2Card),
    BASE_VIRTUAL_SLOT(status),
    BASE_VIRTUAL_SLOT(phase),
    BASE_VIRTUAL_SLOT(result),
    BASE_VIRTUAL_SLOT(resetScan),
    BASE_VIRTUAL_SLOT(requestIdle),
    BASE_MANAGER_DIRECTORY_SLOTS,
    BASE_VIRTUAL_SLOT(clearResult),
    BASE_VIRTUAL_SLOT(pollResult),
    BASE_VIRTUAL_SLOT(setPendingStart),
    BASE_VIRTUAL_SLOT(setPendingEnd),
    BASE_VIRTUAL_SLOT(setPendingIndex),
    BASE_VIRTUAL_SLOT(setFirstKey),
    BASE_VIRTUAL_SLOT(setSecondKey),
    BASE_VIRTUAL_SLOT(setCategory),
    BASE_VIRTUAL_SLOT(setVariant),
    BASE_VIRTUAL_SLOT(openBuffer),
    BASE_VIRTUAL_SLOT(closeBuffer),
    BASE_VIRTUAL_SLOT(buffer),
    BASE_VIRTUAL_SLOT(pollScan),
    BASE_VIRTUAL_SLOT(pollIdle),
    BASE_VIRTUAL_SLOT(refresh),
    BASE_VIRTUAL_SLOT(setScanMode),
    BASE_VIRTUAL_SLOT(filterFiles),
    BASE_VIRTUAL_SLOT(setType),
    BASE_VIRTUAL_SLOT(pageSize),
};

extern int rtti_ti_MemorycardFileManagerBase[2] __asm__("__tiQ29gt2k_menu25MemorycardFileManagerBase");
void *rtti_tf_MemorycardFileManagerBase() __asm__("__tfQ29gt2k_menu25MemorycardFileManagerBase");

} // extern "C"

__asm__(".comm __tiQ29gt2k_menu25MemorycardFileManagerBase,8,8\n"
        ".comm __tiQ29gt2k_menu21MemorycardFileManager,12,8");

extern "C" {

extern int rtti_ti_MemorycardFileManager[3] __asm__("__tiQ29gt2k_menu21MemorycardFileManager");
void *rtti_tf_MemorycardFileManager() __asm__("__tfQ29gt2k_menu21MemorycardFileManager");
void *rtti_tf_MemorycardFileManager() {
    if (!rtti_ti_MemorycardFileManager[0]) {
        rtti_tf_MemorycardFileManagerBase();
        __rtti_si(rtti_ti_MemorycardFileManager, "Q29gt2k_menu21MemorycardFileManager", rtti_ti_MemorycardFileManagerBase);
    }
    return rtti_ti_MemorycardFileManager;
}

} // extern "C"

namespace gt2k_menu {

int MemorycardFileManagerState::getMaxSlots() const {
    return 8;
}

} // namespace gt2k_menu

#if !GT3_SAVED_GAME_RESUME
extern "C" {
void fileManagerBaseSetTypeJp(void) {}
void fileManagerBaseChangeSearchJp(void) {}
void fileManagerBaseSetScanModeJp(void) {}
void fileManagerBaseReleaseIconsJp(void) {}
}
#else
extern "C" {
void fileManagerBaseSetType(void) {}
void fileManagerBaseChangeSearch(void) {}
void fileManagerBaseSetScanMode(void) {}
void fileManagerBaseReleaseIcons(void) {}
}
#endif

namespace gt2k_menu {
int mcMgrReturnOneA() { return 1; }
int mcMgrReturnOneB() { return 1; }
int mcMgrReturnZeroA() { return 0; }
} // namespace gt2k_menu

#if !GT3_SAVED_GAME_RESUME
extern "C" {
void fileManagerBaseFlushIfDirtyJp(void) {}
void fileManagerBaseActivateDirectoryJp(void) {}
void fileManagerBaseSetVariantJp(void) {}
void fileManagerBaseSetCategoryJp(void) {}
void fileManagerBaseSetSecondKeyJp(void) {}
void fileManagerBaseSetFirstKeyJp(void) {}
void fileManagerBaseSetPendingIndexJp(void) {}
void fileManagerBaseSetPendingEndJp(void) {}
void fileManagerBaseSetPendingStartJp(void) {}
}
#else
extern "C" {
void fileManagerBaseFlushIfDirty(void) {}
void fileManagerBaseActivateDirectory(void) {}
void fileManagerBaseSetVariant(void) {}
void fileManagerBaseSetCategory(void) {}
void fileManagerBaseSetSecondKey(void) {}
void fileManagerBaseSetFirstKey(void) {}
void fileManagerBaseSetPendingIndex(void) {}
void fileManagerBaseSetPendingEnd(void) {}
void fileManagerBaseSetPendingStart(void) {}
}
#endif

namespace gt2k_menu {
int mcMgrReturnZeroB() { return 0; }
} // namespace gt2k_menu

#if !GT3_SAVED_GAME_RESUME
extern "C" {
void fileManagerBaseClearResultJp(void) {}
}
#else
extern "C" {
void fileManagerBaseClearResult(void) {}
}
#endif

namespace gt2k_menu {
int mcMgrReturnOneC() { return 1; }
#if GT3_SAVED_GAME_RESUME
int mcMgrReturnOneD() { return 1; }
#endif
} // namespace gt2k_menu

#if !GT3_SAVED_GAME_RESUME
extern "C" {
void fileManagerBaseRequestIdleJp(void) {}
void fileManagerBaseResetDirectoryJp(void) {}
}

ee_u64 fileManagerBaseResult(void) {
    return 0;
}
#else
extern "C" {
void fileManagerBaseRequestIdle(void) {}
void fileManagerBaseResetDirectory(void) {}
}
#endif

namespace gt2k_menu {
int mcMgrReturnZeroC() { return 0; }
#if GT3_SAVED_GAME_RESUME
int mcMgrReturnZeroD() { return 0; }
#endif
} // namespace gt2k_menu

#if !GT3_SAVED_GAME_RESUME
ee_u64 fileManagerBaseStatus(void) {
    return 1;
}
#endif

namespace gt2k_menu {
int mcMgrReturnOneE() { return 1; }
#if GT3_SAVED_GAME_RESUME
int mcMgrReturnOneF() { return 1; }
#endif
} // namespace gt2k_menu

#if !GT3_SAVED_GAME_RESUME
ee_u64 fileManagerBasePortJp(void) {
    return 0;
}
#else
ee_u64 fileManagerBasePort(void) {
    return 0;
}
#endif

extern "C" {

void destroyFileManagerBase(char *pageObj, int flags) {
    *reinterpret_cast<const VirtualSlot **>(pageObj) = fileManagerBaseDispatch;
    if (flags & 1)
        __builtin_delete(pageObj);
}

void *rtti_tf_MemorycardFileManagerBase() {
    if (!rtti_ti_MemorycardFileManagerBase[0]) {
        __rtti_user(rtti_ti_MemorycardFileManagerBase, "Q29gt2k_menu25MemorycardFileManagerBase");
    }
    return rtti_ti_MemorycardFileManagerBase;
}

} // extern "C"
