#include "gt3/edition.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#if GT3_PAL_VIDEO
#include "core/garage/reguration_result_value.h"
#endif
#include "core/menu/memorycard_file_list_type.h"
#include "core/menu/memorycard/demo_file_manager.h"
#include "core/garage/record_data.h"
#include "core/menu/demo_path.h"
#include "core/menu/memorycard/manager_tables.h"
#include "core/menu/object_layouts.h"
#include "core/menu/records_menu_arg.h"
#include "core/system/audio_rpc.h"
#include "core/system/iop_load_module.h"
#include "core/system/pdistd_print_format.h"
#include "core/system/rtti_runtime.h"
#include "core/system/virtual_slot.h"

namespace gt2k_menu {
typedef char MemorycardFileListCheck[sizeof(List<MemorycardFile>)];
}

extern int savedGarageHasSuperLicense(unsigned int status);
extern int courseCatalogDemoReplayCount(unsigned int catalog);
extern int courseCatalogDemoReplayRequired(unsigned int catalog, unsigned int index);
extern const char *courseCatalogDemoReplayName(unsigned int catalog, unsigned int index);
#if GT3_PAL_VIDEO
extern unsigned char g_regulationDatabase[];
extern int usesBritishLanguageEu(const void *db);
extern const char *raceCategoryPrefix(int category);

// The British setup has its own recording of the first demo.
static const char *palDemoRegionSuffix(const char *name) {
    if (usesBritishLanguageEu(g_regulationDatabase) && strcmp("L0S0001", name) == 0) {
        return "_uk";
    }
    return "";
}

char *formatPalDemoPath(char *out, const char *name) {
    const char *suffix = palDemoRegionSuffix(name);
    pdistd::sprintf(out, "demo/%s%s_p", name, suffix);
    return out;
}

static char *formatPalDemoThumbnailPath(char *out, const char *name) {
    const char *suffix = palDemoRegionSuffix(name);
    pdistd::sprintf(out, "demo/thumbnail/%s%s_p", name, suffix);
    return out;
}
#endif

extern "C" {
extern unsigned char databaseIoContext[];
void readDatabaseFile(const char *path, void *dst, int arg2, int arg3, void *ctx);
void *rtti_base_tf_MemorycardFileManagerBase() __asm__("__tfQ29gt2k_menu25MemorycardFileManagerBase");
extern int rtti_base_ti_MemorycardFileManagerBase[2] __asm__("__tiQ29gt2k_menu25MemorycardFileManagerBase");

void slot_demoType() __asm__("__tfQ29gt2k_menu25MemorycardDemoFileManager");
void slot_destroyDemos() __asm__("_$_Q29gt2k_menu25MemorycardDemoFileManager");
void slot_demoPort() __asm__("port__CQ29gt2k_menu25MemorycardDemoFileManager");
void slot_demoCount() __asm__("fileCount__CQ29gt2k_menu25MemorycardDemoFileManager");
void slot_demoAt() __asm__("fileAt__Q29gt2k_menu25MemorycardDemoFileManageri");
void slot_destroyBase() __asm__("destroyFileManagerBase");

extern const VirtualSlot demoFileManagerDispatch[];

struct DemoMenuPage {
    void *type;
    void **items;
    int count;
};

void closePage(DemoMenuPage *menuObj);

void destroyDemoFileManager(char *itemObj, int flags)
    __asm__("_$_Q29gt2k_menu25MemorycardDemoFileManager");
void destroyDemoFileManager(char *itemObj, int flags) {
    *(const VirtualSlot **)itemObj = demoFileManagerDispatch;
    closePage(reinterpret_cast<DemoMenuPage *>(itemObj));
    *(const VirtualSlot **)itemObj = fileManagerBaseDispatch;
    if (flags & 1)
        __builtin_delete(itemObj);
}

}

namespace gt2k_menu {

// The kind of save, in the first word of its metadata.
enum { DEMO_REPLAY = 2, DEMO_BEST_LAP_REPLAY = 3 };

// Where the metadata details hold the race code shown with the replay.
const int METADATA_RACE_CODE = 25;

// The directory data behind a card file's index and leading word.
struct DemoFileAttributes {
    long long created;
    long long modified;
    int size;
    short flags;

    void clear() {
        created = 0;
        modified = 0;
        flags = 0;
    }
};

// Builds one card file per unlocked demo from the metadata in its thumbnail file.
int MemorycardDemoFileManager::load() {
    m_count = countUnlockedDemos();
    m_files = new MemorycardGT3File *[m_count];
    for (int i = 0; i < m_count; ++i) {
        char path[64];
        unsigned char raw[0xe0];
        MemorycardGT3File::Metadata *metadata = reinterpret_cast<MemorycardGT3File::Metadata *>(
            (reinterpret_cast<unsigned int>(raw) + 63) & ~63U);
        const char *name = getUnlockedDemoName(i);
#if GT3_PAL_VIDEO
        formatPalDemoThumbnailPath(path, name);
#else
        pdistd::sprintf(path, "demo/thumbnail/%s", name);
#endif
        readDatabaseFile(path, metadata, 0, 1, databaseIoContext);
        MemorycardGT3File *file = 0;
        switch (*reinterpret_cast<int *>(metadata)) {
        case DEMO_REPLAY:
            file = new MemorycardReplayFile();
            break;
        case DEMO_BEST_LAP_REPLAY:
            file = new MemorycardBestlapReplayFile();
            break;
        }
#if GT3_MULTI_LANGUAGE_BOOT
        // The race code is spelled for the disc's language, not the recording's.
        const char *prefix = raceCategoryPrefix(metadata->category);
        int variant = metadata->variant;
        if (variant <= 0) {
            strcpy(reinterpret_cast<char *>(metadata->details) + METADATA_RACE_CODE, prefix);
        } else {
            pdistd::sprintf(reinterpret_cast<char *>(metadata->details) + METADATA_RACE_CODE, "%s%d", prefix, variant);
        }
#endif
        m_files[i] = file;
        *file->metadata() = *metadata;
        file->entry().setIndex(0);
        reinterpret_cast<DemoFileAttributes *>(file->entry().attributes + 4)->clear();
        formatDemoPath(file->entry().name, name);
        file->setStatus(-3);
    }
    return 1;
}

} // namespace gt2k_menu

extern "C" void closePage(DemoMenuPage *menuObj) {
    for (int i = 0; i < menuObj->count; ++i) {
        char *item = static_cast<char *>(menuObj->items[i]);
        if (item) {
            const VirtualSlot &slot = (*reinterpret_cast<const VirtualSlot *const *>(item + 8))[1];
            reinterpret_cast<void (*)(void *, int)>(slot.function)(item + slot.adjust, 3);
        }
    }
    delete[] menuObj->items;
    menuObj->items = 0;
}

namespace gt2k_menu {

int MemorycardDemoFileManager::countUnlockedDemos() {
    int total = courseCatalogDemoReplayCount(reinterpret_cast<unsigned int>(getCourseDatabase()));
    int progress = savedGarageHasSuperLicense(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus()));
    int count = 0;
    for (int i = 0; i < total; ++i) {
        if (courseCatalogDemoReplayRequired(reinterpret_cast<unsigned int>(getCourseDatabase()), static_cast<unsigned int>(i)) <= progress) {
            ++count;
        }
    }
    return count;
}

const char *MemorycardDemoFileManager::getUnlockedDemoName(int index) {
    int total = courseCatalogDemoReplayCount(reinterpret_cast<unsigned int>(getCourseDatabase()));
    int progress = savedGarageHasSuperLicense(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus()));
    int count = 0;
    for (int i = 0; i < total; ++i) {
        if (courseCatalogDemoReplayRequired(reinterpret_cast<unsigned int>(getCourseDatabase()), static_cast<unsigned int>(i)) <= progress) {
            if (count == index) {
                return courseCatalogDemoReplayName(reinterpret_cast<unsigned int>(getCourseDatabase()), static_cast<unsigned int>(i));
            }
            ++count;
        }
    }
    return 0;
}

MemorycardFile *MemorycardDemoFileManager::fileAt(int index) {
    return m_files[index];
}

int MemorycardDemoFileManager::fileCount() const {
    return m_count;
}

// The bundled demos answer to a port number no memory card uses.
int MemorycardDemoFileManager::port() const {
    return 256;
}

} // namespace gt2k_menu

__asm__(".comm __tiQ29gt2k_menu25MemorycardDemoFileManager,12,8");

extern "C" {

char *constructDemoFileManager(char *pageObj) {
    DemoFilesLayout *manager = reinterpret_cast<DemoFilesLayout *>(pageObj);
    manager->dispatch = demoFileManagerDispatch;
    manager->files = 0;
    manager->count = 0;
    return pageObj;
}

extern int rtti_ti_MemorycardDemoFileManager[3] __asm__("__tiQ29gt2k_menu25MemorycardDemoFileManager");

// MemorycardDemoFileManager's table, listing the bundled demos and keeping the idle card's answers.
const VirtualSlot demoFileManagerDispatch[] = {
    VIRTUAL_SLOT(demoType),
    VIRTUAL_SLOT(destroyDemos),
    VIRTUAL_SLOT(demoPort),
    VIRTUAL_SLOT(demoCount),
    VIRTUAL_SLOT(demoAt),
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

extern const VirtualSlot demoFileManagerBaseLocalVtable[] = {
    BASE_VIRTUAL_SLOT(baseType),
    VIRTUAL_SLOT(destroyBase),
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

void *rtti_tf_MemorycardDemoFileManager() __asm__("__tfQ29gt2k_menu25MemorycardDemoFileManager");
void *rtti_tf_MemorycardDemoFileManager() {
    if (!rtti_ti_MemorycardDemoFileManager[0]) {
        rtti_base_tf_MemorycardFileManagerBase();
        __rtti_si(rtti_ti_MemorycardDemoFileManager, "Q29gt2k_menu25MemorycardDemoFileManager",
                  rtti_base_ti_MemorycardFileManagerBase);
    }
    return rtti_ti_MemorycardDemoFileManager;
}

}

namespace gt2k_menu {

// Unused copies of the MemorycardFileManagerBase defaults, in dispatch order.
int DemoFileManagerDefaults::pageSize() const { return 8; }
void DemoFileManagerDefaults::setType(int) {}
void DemoFileManagerDefaults::filterFiles() {}
void DemoFileManagerDefaults::setScanMode(int) {}
void DemoFileManagerDefaults::refresh(int) {}
int DemoFileManagerDefaults::pollIdle() { return 1; }
int DemoFileManagerDefaults::pollScan() { return 1; }
void *DemoFileManagerDefaults::buffer() const { return 0; }
void DemoFileManagerDefaults::closeBuffer() {}
void DemoFileManagerDefaults::openBuffer() {}
void DemoFileManagerDefaults::setVariant(int) {}
void DemoFileManagerDefaults::setCategory(int) {}
void DemoFileManagerDefaults::setSecondKey(long) {}
void DemoFileManagerDefaults::setFirstKey(long) {}
void DemoFileManagerDefaults::setPendingIndex(int) {}
void DemoFileManagerDefaults::setPendingEnd(int) {}
void DemoFileManagerDefaults::setPendingStart(int) {}
int DemoFileManagerDefaults::pollResult() { return 0; }
void DemoFileManagerDefaults::clearResult() {}
int demoFileManagerDirectoryReady() { return 1; }
#if GT3_SAVED_GAME_RESUME
int DemoFileManagerDefaults::buildDirectory() { return 1; }
#endif
void DemoFileManagerDefaults::requestIdle() {}
void DemoFileManagerDefaults::resetScan() {}
#if !GT3_SAVED_GAME_RESUME
int DemoFileManagerDefaults::result() const { return 0; }
#endif
int demoFileManagerIdleState() { return 0; }
#if GT3_SAVED_GAME_RESUME
int DemoFileManagerDefaults::phase() const { return 0; }
#else
int DemoFileManagerDefaults::status() const { return 1; }
#endif
int demoFileManagerCardReady() { return 1; }
#if GT3_SAVED_GAME_RESUME
int DemoFileManagerDefaults::isPS2Card() const { return 1; }
#endif
int DemoFileManagerDefaults::port() const { return 0; }

} // namespace gt2k_menu

extern "C" {

void destroyDemoFileManagerBase(char *pageObj, int flags) {
    *(const VirtualSlot **)pageObj = fileManagerBaseDispatch;
    if (flags & 1)
        __builtin_delete(pageObj);
}

extern const char namePage[] = "Q29gt2k_menu25MemorycardFileManagerBase";
extern int typePage[2] __asm__("__tiQ29gt2k_menu25MemorycardFileManagerBase");

void *demoFileManagerBaseType() {
    if (!typePage[0])
        __rtti_user(typePage, namePage);
    return typePage;
}

}

#if !GT3_PAL_VIDEO
__asm__(".globl _GLOBAL_$F$pageType\n"
        "_GLOBAL_$F$pageType = _GLOBAL_$F$_$_Q29gt2k_menu25MemorycardDemoFileManager\n");
#endif
