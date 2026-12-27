#include <new>
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_matrix.h"
#include "core/graphics/vram.h"
#include "core/menu/memorycard/card_file_base.h"
#include "core/menu/memorycard/directory_entry.h"
#include "core/menu/memorycard/display_file.h"
#include "core/menu/memorycard/file.h"
#include "core/menu/memorycard/file_link_pool.h"
#include "core/menu/memorycard/file_list.h"
namespace gt2k_menu {
extern template class List< ::gt2k_menu::MemorycardFile>;
}
#include "core/menu/memorycard/icon_colors.h"
#include "core/menu/memorycard/icon_draw.h"
#include "core/menu/memorycard/icon_model.h"
#include "core/menu/memorycard/icon_sys.h"
#include "core/menu/memorycard/labels.h"
#include "core/menu/object.h"
#include "core/menu/object_layouts.h"
#include "core/menu/page_manager.h"
#include "core/save/memory_card.h"
#include "core/system/audio_rpc.h"
#include "core/system/database_io.h"
#include "core/system/iop_load_module.h"
#include "core/system/pdistd_heap.h"
#include "core/system/pdistd_print_format.h"
#include "core/system/virtual_slot.h"
#include "core/system/vu0_random.h"
#include "gt3/edition.h"
#include "loader/texture_set.h"
#include <string.h>
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/reguration_result.h"
#include "core/menu/operator_list.h"

extern const char g_mcBaseDir[];
extern const char g_mcRegionCode[];
extern int regulationCarIndex(unsigned long carId);
extern int regulationCategoryIndex(unsigned long categoryId);
int databaseFileSize(const char *path, int mode, DatabaseIoContext *context);
void useStripTexture(PglTexture *texture);
IconModel *activeMemorycardPage(unsigned index);

namespace ee {
extern "C" void *memcpy(void *, const void *, unsigned);
}

extern const float iconTexCoords[4][2];
extern const float iconVertices[4][3];

extern "C" {

extern const char cardTitleSeparator[];

// Full-width EUC-JP character map for ASCII card titles (0x00..0x7f).
extern int fileCharCodes[128];

gt2k_menu::CardIconSys defaultIcon __attribute__((aligned(16), section(".bss")));

void *allocateHudVertices(int count);
void submitHudStrip(const void *vertices, const void *normals, const void *colors, const void *texCoords, int count);
void releaseMcIcon(void *icon, int skipSync);
IconModel *allocateIconModel(int port, const void *data, const IconLights *lights, IconModelError *error);
IconModel *loadCardIconModel(int page, const void *data, const IconLights *lights);
int sceCdReadClock(void *);
void destroyCellBase(void *, int) __asm__("_$_Q29gt2k_menu5pCell");
void destroyListBase(void *, int) __asm__("_$_Q29gt2k_menu5pList");
void destroyMcFileBase(void *, int) __asm__("destroyMcFileBase__9gt2k_menuPvi");
void destroyGT3File(void *, int) __asm__("_$_Q29gt2k_menu17MemorycardGT3File");
void __rtti_si(void *, const char *, void *);
void *rtti_base_tf_pList() __asm__("__tfQ29gt2k_menu5pList");
extern int rtti_base_ti_pList[2] __asm__("__tiQ29gt2k_menu5pList");
void *rtti_base_tf_pCell() __asm__("__tfQ29gt2k_menu5pCell");
extern int rtti_base_ti_pCell[2] __asm__("__tiQ29gt2k_menu5pCell");

void slot_tf_FileList() __asm__("__tfQ29gt2k_menu18MemorycardFileList");
void slot_tf_ListFile() __asm__("__tfQ29gt2k_menut4List1ZQ29gt2k_menu14MemorycardFile");
void slot_tf_SettingFile() __asm__("__tfQ29gt2k_menu21MemorycardSettingFile");
void slot_tf_BestlapFile() __asm__("__tfQ29gt2k_menu27MemorycardBestlapReplayFile");
void slot_tf_ReplayFile() __asm__("__tfQ29gt2k_menu20MemorycardReplayFile");
void slot_tf_GameFile() __asm__("__tfQ29gt2k_menu18MemorycardGameFile");
void slot_tf_GT3File() __asm__("__tfQ29gt2k_menu17MemorycardGT3File");
#if GT3_SAVED_GAME_RESUME
void slot_tf_DeletedFile() __asm__("__tfQ29gt2k_menu21MemorycardDeletedFile");
#endif
void slot_tf_DummyFile() __asm__("__tfQ29gt2k_menu19MemorycardDummyFile");
void slot_tf_DamageFile() __asm__("__tfQ29gt2k_menu20MemorycardDamageFile");
void slot_tf_OtherPS2File() __asm__("__tfQ29gt2k_menu22MemorycardOtherPS2File");
void slot_tf_PS2File() __asm__("__tfQ29gt2k_menu17MemorycardPS2File");
void slot_tf_PS1File() __asm__("__tfQ29gt2k_menu17MemorycardPS1File");
void slot_tf_MemorycardFile() __asm__("__tfQ29gt2k_menu14MemorycardFile");
void slot_tf_CellFile() __asm__("__tfQ29gt2k_menut4Cell1ZQ29gt2k_menu14MemorycardFile");

void slot_destroyCardFileList() __asm__("destroyCardFileList");
void slot_destroyCardFileListBase() __asm__("destroyCardFileListBase");
void slot_destroyCardFileCell() __asm__("destroyCardFileCell");
void slot_sortList() __asm__("sort__Q29gt2k_menu5pListPFPCvPCv_i");
void slot_cellLt() __asm__("__lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell");
void slot_cellNe() __asm__("__ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell");
void slot_pureVirtual() __asm__("__pure_virtual");

void slot_destroySettingFile() __asm__("destroySettingFile__9gt2k_menuPvi");
void slot_destroyBestlapFile() __asm__("destroyBestlapReplayFile__9gt2k_menuPvi");
void slot_destroyReplayFile() __asm__("destroyReplayFile__9gt2k_menuPvi");
void slot_destroyGameFile() __asm__("destroyGameFile__9gt2k_menuPvi");
void slot_destroyGT3File() __asm__("_$_Q29gt2k_menu17MemorycardGT3File");
void slot_destroyOtherPS2File() __asm__("destroyOtherPS2File");
void slot_destroyMcFileBase() __asm__("destroyMcFileBase__9gt2k_menuPvi");
// Japan has no deleted-file subclass, so its four base-destructor thunks shift by one name.
#if !GT3_SAVED_GAME_RESUME
void slot_dtorDummyFile() __asm__("destroyDeletedFile__9gt2k_menuPvi");
void slot_dtorDamageFile() __asm__("destroyDummyFile__9gt2k_menuPvi");
void slot_dtorPS2File() __asm__("destroyDamageFile__9gt2k_menuPvi");
void slot_dtorPS1File() __asm__("destroyPS2File__9gt2k_menuPvi");
#else
void slot_dtorDeletedFile() __asm__("destroyDeletedFile__9gt2k_menuPvi");
void slot_dtorDummyFile() __asm__("destroyDummyFile__9gt2k_menuPvi");
void slot_dtorDamageFile() __asm__("destroyDamageFile__9gt2k_menuPvi");
void slot_dtorPS2File() __asm__("destroyPS2File__9gt2k_menuPvi");
void slot_dtorPS1File() __asm__("destroyPS1File__9gt2k_menuPvi");
#endif

void slot_clearIconLoaded() __asm__("clearIconLoaded__Q29gt2k_menu14MemorycardFile");
void slot_clearChildState() __asm__("clearMcFileChildState__9gt2k_menuPc");
void slot_cloneSettingFile() __asm__("cloneSettingFile");
void slot_cloneBestlapFile() __asm__("cloneBestlapReplayFile");
void slot_cloneReplayFile() __asm__("cloneReplayFile");
void slot_cloneGameFile() __asm__("cloneGameFile");
void slot_cloneDummyFile() __asm__("cloneDummyFile");
void slot_cloneDamageFile() __asm__("cloneDamageFile");
void slot_cloneOtherFile() __asm__("cloneOtherFile__9gt2k_menuPCQ29gt2k_menu22MemorycardOtherPS2File");
void slot_clonePS1File() __asm__("clonePS1File");
void slot_hasMetadata() __asm__("hasMetadata__CQ29gt2k_menu17MemorycardGT3File");
void slot_getField5C() __asm__("getMcFileField5C__9gt2k_menuPCc");
void slot_filterBase() __asm__("filter__Q29gt2k_menu14MemorycardFileillii");
void slot_filterGame() __asm__("filter__Q29gt2k_menu18MemorycardGameFileillii");
void slot_filterReplay() __asm__("filter__Q29gt2k_menu20MemorycardReplayFileillii");
void slot_filterBestlap() __asm__("filter__Q29gt2k_menu27MemorycardBestlapReplayFileillii");
void slot_filterSetting() __asm__("filter__Q29gt2k_menu21MemorycardSettingFileillii");
void slot_getAuxData() __asm__("getMcFileAuxData__9gt2k_menuPc");
void slot_getDefaultName() __asm__("getMcDefaultName__9gt2k_menuv");
#if !GT3_LOCALIZED_TEXT
void slot_getDamageTitle() __asm__("getMcDamageTitle__9gt2k_menuv");
#else
void slot_getDamageTitle() __asm__("damagedFileLabel");
#endif
void slot_getDamageNamePtr() __asm__("mcGetDamageNamePtr__9gt2k_menuPc");
void slot_titleLineBreak() __asm__("titleLineBreak__CQ29gt2k_menu17MemorycardPS2File");
void slot_titleLen32() __asm__("mcGetTitleMaxLen32__9gt2k_menuv");
void slot_titleLen64A() __asm__("mcGetTitleMaxLen64A__9gt2k_menuv");
void slot_titleLen64B() __asm__("mcGetTitleMaxLen64B__9gt2k_menuv");
void slot_readSaveMetadata() __asm__("readSaveMetadata");
void slot_loadIconSys() __asm__("loadIconSys__9gt2k_menuPQ29gt2k_menu13CardTitleViewi");
void slot_readCardTitle() __asm__("readCardTitle__FPQ29gt2k_menu14MemorycardFilei");
void slot_markLoaded() __asm__("mcMarkLoaded__9gt2k_menuPc");
void slot_retOneA() __asm__("mcReturnOneA__9gt2k_menuv");
void slot_fileRetOneB() __asm__("mcFileReturnOneB__9gt2k_menuv");
void slot_fileRetZeroA() __asm__("mcFileReturnZeroA__9gt2k_menuv");
void slot_fileRetOneA() __asm__("mcFileReturnOneA__9gt2k_menuv");
void slot_getIconLoaded() __asm__("mcGetIconLoaded__9gt2k_menuPCc");
void slot_hasIconData() __asm__("mcHasIconData__9gt2k_menuPCc");
void slot_loadOtherIcon() __asm__("loadOtherIcon");
void slot_releaseIconBase() __asm__("releaseIcon__Q29gt2k_menu14MemorycardFilei");
void slot_releaseIconOther() __asm__("releaseIcon__Q29gt2k_menu22MemorycardOtherPS2Filei");
void slot_drawIconBase() __asm__("drawIcon__Q29gt2k_menu14MemorycardFilePCQ29gt2k_menu14IconDrawParams");
void slot_drawGameIcon() __asm__("drawGameFileIcon");
void slot_drawReplayIcon() __asm__("drawReplayFileIcon");
void slot_drawBestlapIcon() __asm__("drawBestlapReplayIcon");
void slot_drawSettingIcon() __asm__("drawSettingFileIcon");
#if GT3_SAVED_GAME_RESUME
void slot_drawBlankIcon() __asm__("drawBlankIcon");
#endif
void slot_drawDummyIcon() __asm__("drawDummyFileIcon");
void slot_drawDamageIcon() __asm__("drawDamageFileIcon");
void slot_drawOtherIcon() __asm__("drawOtherIcon");
void slot_drawPS1Icon() __asm__("drawPS1Icon__9gt2k_menuPQ29gt2k_menu11PS1IconFilePCQ29gt2k_menu14IconDrawParams");
void slot_retOneB() __asm__("mcReturnOneB__9gt2k_menuv");
void slot_retZeroD() __asm__("mcReturnZeroD__9gt2k_menuv");
void slot_retZeroC() __asm__("mcReturnZeroC__9gt2k_menuv");
void slot_retZeroA() __asm__("mcReturnZeroA__9gt2k_menuv");
void slot_retZeroB() __asm__("mcReturnZeroB__9gt2k_menuv");
void slot_writeGameSave() __asm__("writeGameSave__FP11DisplayFileiPviT2T2i");
void slot_writeReplaySave() __asm__("writeReplaySave__FP11DisplayFileiPviT2T2i");
void slot_writeBestLapSave() __asm__("writeBestLapSave__FP11DisplayFileiPviT2T2i");
void slot_writeSettingSave() __asm__("writeSettingSave__FP11DisplayFileiPviT2T2i");
void slot_readSaveData() __asm__("readSaveData");
void slot_readCardDatabase() __asm__("readCardDatabase__9gt2k_menuPQ29gt2k_menu14MemorycardFilePFPvf_vPv");
void slot_infoBase() __asm__("getInfoName__CQ29gt2k_menu14MemorycardFile");
void slot_infoGame() __asm__("getInfoName__CQ29gt2k_menu18MemorycardGameFile");
void slot_infoReplay() __asm__("getInfoName__CQ29gt2k_menu20MemorycardReplayFile");
void slot_infoBestlap() __asm__("getInfoName__CQ29gt2k_menu27MemorycardBestlapReplayFile");
void slot_infoSetting() __asm__("getInfoName__CQ29gt2k_menu21MemorycardSettingFile");
void slot_gameIconPath() __asm__("gameFileIconPath");
void slot_replayIconPath() __asm__("replayFileIconPath");
void slot_bestlapIconPath() __asm__("bestlapFileIconPath");
void slot_settingIconPath() __asm__("settingFileIconPath");
void slot_computeIdReplay() __asm__("computeId__CQ29gt2k_menu20MemorycardReplayFile");
void slot_computeIdBestlap() __asm__("computeId__CQ29gt2k_menu27MemorycardBestlapReplayFile");
void slot_computeIdSetting() __asm__("computeId__CQ29gt2k_menu21MemorycardSettingFile");

extern const VirtualSlot fileListVtable[] __asm__("_vt$Q29gt2k_menu18MemorycardFileList");
extern const VirtualSlot fileListBaseVtable[] __asm__("_vt$Q29gt2k_menut4List1ZQ29gt2k_menu14MemorycardFile");
extern const VirtualSlot settingFileVtable[] __asm__("_vt$Q29gt2k_menu21MemorycardSettingFile");
extern const VirtualSlot bestlapReplayFileVtable[] __asm__("_vt$Q29gt2k_menu27MemorycardBestlapReplayFile");
extern const VirtualSlot replayFileVtable[] __asm__("_vt$Q29gt2k_menu20MemorycardReplayFile");
extern const VirtualSlot gameFileVtable[] __asm__("_vt$Q29gt2k_menu18MemorycardGameFile");
extern const VirtualSlot gt3FileVtable[] __asm__("_vt$Q29gt2k_menu17MemorycardGT3File");
#if GT3_SAVED_GAME_RESUME
extern const VirtualSlot deletedFileVtable[] __asm__("_vt$Q29gt2k_menu21MemorycardDeletedFile");
#endif
extern const VirtualSlot dummyFileVtable[] __asm__("_vt$Q29gt2k_menu19MemorycardDummyFile");
extern const VirtualSlot damageFileVtable[] __asm__("_vt$Q29gt2k_menu20MemorycardDamageFile");
extern const VirtualSlot otherPS2FileVtable[] __asm__("_vt$Q29gt2k_menu22MemorycardOtherPS2File");
extern const VirtualSlot ps2FileVtable[] __asm__("_vt$Q29gt2k_menu17MemorycardPS2File");
extern const VirtualSlot ps1FileVtable[] __asm__("_vt$Q29gt2k_menu17MemorycardPS1File");
extern const VirtualSlot memorycardFileVtable[] __asm__("_vt$Q29gt2k_menu14MemorycardFile");
extern const VirtualSlot fileCellBaseVtable[] __asm__("_vt$Q29gt2k_menut4Cell1ZQ29gt2k_menu14MemorycardFile");

} // extern "C"

static inline char *vtablePtr(const VirtualSlot *table) {
    return reinterpret_cast<char *>(const_cast<VirtualSlot *>(table));
}

static inline int cardFormatProgressSteps() {
// Japan weights card formatting as 5 progress steps; export releases weight it as 2.
#if !GT3_SAVED_GAME_RESUME
    return 5;
#else
    return 2;
#endif
}

static inline void markEntryStale(gt2k_menu::MemorycardFile::Entry &entry) {
// Japan marks stale entries with -3; export releases preserve the original index via markStale().
#if !GT3_SAVED_GAME_RESUME
    entry.index = -3;
#else
    entry.markStale();
#endif
}

// A Shift-JIS lead byte covers two EUC rows. The second starts at
// trail byte 0x9f; the first skips 0x7f.
static inline int sjisToEuc(int code) {
    int cell = code & 0xff;
    int row = code & 0x3f00;
    int base = row << 1;
    if (cell >= 0x9f) {
        row = base + 0x1f82;
    } else {
        base += 0x1ee0;
        row = base + (cell < 0x7f);
    }
    return (row + cell) | 0x8080;
}

static inline int eucToSjis(int code) {
    int row = code & 0x7f00;
    int cell = code & 0x7f;
    row = ((row + 0x2100) >> 1) ^ 0xa000;
    if ((code & 0x100) == 0) {
        row -= 2;
    } else {
        row = row + 0x20 - (cell < 0x60);
    }
    return row + cell;
}

// Convert complete pairs in place, leaving single bytes and a dangling
// lead byte untouched.
void convertCardTitle(char *title) {
    for (;;) {
        int code = title[0];
        if (!code) {
            return;
        }
        if ((unsigned int)((code ^ (char)0xa0) - 0x21) < 0x3c) {
            int trail = title[1];
            if (!trail) {
                return;
            }
            code = sjisToEuc(((unsigned int)code << 8) | (unsigned char)trail);
            title[0] = code >> 8;
            title[1] = code;
            title += 2;
        } else {
            title++;
        }
    }
}

void encodeCardTitle(char *title) {
    for (;;) {
        int code = title[0];
        if (!code) {
            return;
        }
        if (code & 0x80) {
            int trail = title[1];
            if (!trail) {
                return;
            }
            code = eucToSjis(((unsigned int)code << 8) | (unsigned char)trail);
            title[0] = code >> 8;
            title[1] = code;
            title += 2;
        } else {
            title++;
        }
    }
}

extern "C" void encodeCardTitleSjis(char *out, const signed char *text) {
    int c;
    while ((c = *text++) != 0) {
        int code = fileCharCodes[c];
        out[0] = code >> 8;
        out[1] = code;
        out += 2;
    }
    *out = 0;
}

namespace gt2k_menu {

extern const char g_mcDefaultName[];

char g_mcRegionDir[13] = { 0 };

int decodeBcd(int value) {
    return value % 16 + (value / 16) * 10;
}

struct CardClock {
    unsigned char status, second, minute, hour, reserved, day, month, year;
};

struct CardDates {
    unsigned long header;
    CardTimestamp created, modified;
    int setCurrentTime();
};

extern int readSystemClock(CardClock *);

int CardDates::setCurrentTime() {
    CardClock clock;
// The Japanese release polls the drive clock and can fail; later releases copy
// the system clock, which is always available.
#if !GT3_SDK_224
    int retries;
    for (retries = 0; retries < 4; ++retries) {
        if (sceCdReadClock(&clock)) break;
        setPageMode(20);
    }
    if (retries == 4 || clock.status) {
        created.fields.reserved = 0;
        created.fields.second = 0;
        created.fields.minute = 0;
        created.fields.hour = 0;
        created.fields.day = 0;
        created.fields.month = 0;
        created.fields.year = 0;
        modified = created;
        return 0;
    }
#else
    readSystemClock(&clock);
#endif
    created.fields.reserved = 0;
    created.fields.second = decodeBcd(clock.second);
    created.fields.minute = decodeBcd(clock.minute);
    created.fields.hour = decodeBcd(clock.hour);
    created.fields.day = decodeBcd(clock.day);
    created.fields.month = decodeBcd(clock.month);
    created.fields.year = decodeBcd(clock.year) + 2000;
    modified = created;
    return 1;
}

#if GT3_SAVED_GAME_RESUME
// Keep stale directory indices distinct from the small negative status codes.
void MemorycardFile::Entry::markStale() {
    if (index >= 0)
        index = -1024 - index;
}

int MemorycardFile::Entry::originalIndex() const {
    return -1024 - index;
}
#endif

} // namespace gt2k_menu

struct FileDirRecord {
    McDirEntry entry;
} __attribute__((aligned(8)));

extern "C" {

char *constructCardFileBase(char *rawFile) {
    CardFileBase *file = cardFile(rawFile);
    file->dispatch = vtablePtr(memorycardFileVtable);
    file->prev = 0;
    file->next = 0;
    entryOf(file)->index = -1;
    entryOf(file)->record.name[0] = 0;
    file->status = -1;
    file->ready = true;
    file->visible = true;
    file->retries = 0;
    return rawFile;
}

char *constructCardFileBaseFromEntry(char *rawFile, const FileEntryBlock *entry) {
    CardFileBase *file = cardFile(rawFile);
    file->prev = 0;
    file->next = 0;
    file->dispatch = vtablePtr(memorycardFileVtable);
    file->entry = *entry;
    char *name = entryOf(file)->record.name;
    file->status = -1;
    file->ready = false;
    file->visible = false;
    file->retries = 0;
    name[32] = 0;
    return rawFile;
}

} // extern "C"

CardFileBase::CardFileBase(const CardFileBase &other) {
    prev = 0;
    next = 0;
    dispatch = vtablePtr(memorycardFileVtable);
    entry = other.entry;
    status = other.status;
    ready = other.ready;
    visible = other.visible;
    retries = other.retries;
    prev = 0;
    next = 0;
}

extern "C" void destroyMcFileBase(void *rawFile, int flags) {
    cellLayout(rawFile)->dispatch = vtablePtr(fileCellBaseVtable);
    destroyCellBase(rawFile, flags);
}

namespace gt2k_menu {

char *MemorycardFile::buildFilePath(char *out) const {
    out[0] = '/';
    strcpy(out + 1, m_entry.name);
    strcat(out + 1, "/");
    strcat(out + 1, m_entry.name);
    return out;
}

const char *MemorycardFile::getInfoName() const {
    return "info_other";
}

void MemorycardFile::filter(int type, long, long, int, int) {
    if (!type)
        m_visible = 1;
    else
        m_visible = 0;
}

struct CardDirectory {
    char data[52];
    char name[33];
};

union DirectoryEntry { McDirEntry file; unsigned long words[8]; };

int readDirectoryFiles(CardDirectory *dir, int handle, DirectoryEntry *out) {
    char pattern[80];
    DirectoryEntry entries[20];
    pattern[0] = '/';
    strcpy(pattern + 1, dir->name);
    strcat(pattern + 1, "/*");
    if (mcSyncGetDir(handle, pattern, &entries[0].file, 0, 20) != 0) return -1;
    int count = mcGetDirEntryValid(handle);
    int used = 0;
    for (int i = 0; i < count; ++i) {
        DirectoryEntry *entry = &entries[i];
        if (strcmp(".", entry->file.entryName) && strcmp("..", entry->file.entryName))
            out[used++] = *entry;
    }
    return used;
}

extern "C" int processEntry(CardDirectory *dir, int handle, int *outBlocks);

extern "C" void readCardFileSize(char *pageObj, void *arg) {
    processEntry(reinterpret_cast<CardDirectory *>(pageObj), reinterpret_cast<int>(arg),
                 reinterpret_cast<int *>(pageObj + 88));
}

extern "C" int processEntry(CardDirectory *dir, int handle, int *outBlocks) {
    struct { DirectoryEntry files[18]; } entries;
    int count = readDirectoryFiles(dir, handle, entries.files);
    if (count < 0) return 0;
    int blocks = 0;
    for (int i = 0; i < count; ++i)
        blocks += (entries.files[i].file.fileSizeByte + 1023) >> 10;
    blocks += (count + 1) / 2;
    blocks += 1;
    *outBlocks = blocks;
    return 1;
}

int getFileBlocks(const MemorycardFile *file, int handle) {
    char path[80];
    McDirEntry entry;
    file->buildFilePath(path);
    if (mcSyncGetDir(handle, path, &entry, 0, 1) != 0) {
        return -1;
    }
    if (mcGetDirEntryValid(handle) != 1) {
        return -1;
    }
    return (entry.fileSizeByte + 1023) >> 10;
}

int deleteDirectory(CardDirectory *dir, int handle, void (*progress)(float, void *), void *userData) {
    char pattern[80];
    DirectoryEntry entries[18];
    float pct = 0.1f;
    if (progress) progress(pct, userData);
    int count = readDirectoryFiles(dir, handle, entries);
    if (count < 0) return 0;
    float step = (0.9f - 0.1f) / static_cast<float>(count);
    for (int i = 0; i < count; ++i) {
        pct += step;
        if (progress) progress(pct, userData);
        pattern[0] = '/';
        strcpy(pattern + 1, dir->name);
        strcat(pattern + 1, "/");
        strcat(pattern + 1, entries[i].file.entryName);
        if (mcSyncDelete(handle, pattern) != 0) return 0;
    }
    pct = 1.0f;
    if (progress) progress(pct, userData);
    pattern[0] = '/';
    strcpy(pattern + 1, dir->name);
    if (mcSyncDelete(handle, pattern) != 0) return 0;
    if (progress) progress(pct, userData);
    return 1;
}

int copyDirectory(CardDirectory *dir, int srcHandle, int dstHandle, int overwrite,
                  int format, void (*progress)(float, void *), void *userData) {
    char pattern[80];
    DirectoryEntry entries[18];
    float pct = 0.0f;
    if (format) {
// Japan allocates 30% of copy progress to card formatting; export releases allocate 25%.
#if !GT3_SAVED_GAME_RESUME
        pct = 0.3f;
#else
        pct = 0.25f;
#endif
        if (progress) progress(pct, userData);
        if (mcGetFormatted(dstHandle) != 0) return 0;
        if (mcSyncFormat(dstHandle) != 0) return 0;
    }
    if (overwrite) {
        pct += 0.2f;
        if (progress) progress(pct, userData);
        if (!deleteDirectory(dir, dstHandle, 0, 0)) return 0;
    }
    pct += 0.1f;
    if (progress) progress(pct, userData);
    int count = readDirectoryFiles(dir, srcHandle, entries);
    if (count < 0) return 0;
    pct += 0.1f;
    if (progress) progress(pct, userData);
    pattern[0] = '/';
    strcpy(pattern + 1, dir->name);
    if (mcSyncMkdir(dstHandle, pattern) != 0) return 0;
    float fileStep = (1.0f - pct - 0.05f) / static_cast<float>(count);
    for (int i = 0; i < count; ++i) {
        pattern[0] = '/';
        strcpy(pattern + 1, dir->name);
        int offset = 0;
        strcat(pattern + 1, "/");
        float chunkStep = fileStep;
        strcat(pattern + 1, entries[i].file.entryName);
        int size = entries[i].file.fileSizeByte;
        unsigned char *buffer = static_cast<unsigned char *>(__builtin_alloca(0x10000));
        if (size != 0) chunkStep /= static_cast<float>(size);
        do {
            int chunk = size > 0x10000 ? 0x10000 : size;
            if (size != 0) {
                pct += chunkStep * static_cast<float>(chunk);
            } else {
                pct += chunkStep;
            }
            if (progress) progress(pct, userData);
            if (mcSyncReadFile(srcHandle, pattern, buffer, offset, chunk) != 0) return 0;
            if (offset != 0) {
                if (mcSyncWriteFileAt(dstHandle, pattern, buffer, offset, chunk) != 0) return 0;
            } else {
                if (mcSyncWriteFile(dstHandle, pattern, buffer, chunk) != 0) return 0;
            }
            offset += 0x10000;
            size -= 0x10000;
        } while (size > 0);
    }
    pct = 1.0f;
    if (progress) progress(pct, userData);
    pattern[0] = '/';
    strcpy(pattern + 1, dir->name);
    if (mcSyncSetFileInfo(dstHandle, pattern, reinterpret_cast<unsigned char *>(dir) + 24, 4) != 0) return 0;
    if (progress) progress(pct, userData);
    return 1;
}

int checkFileExists(const MemorycardFile *file, int handle) {
    char path[48];
    McDirEntry entry;
    path[0] = '/';
    strcpy(path + 1, const_cast<MemorycardFile *>(file)->entry().name);
    if (mcSyncGetDir(handle, path, &entry, 0, 1) != 0) {
        return -1;
    }
    return mcGetDirEntryValid(handle);
}

} // namespace gt2k_menu

extern "C" {

CardFileBase *constructPS1CardFile(CardFileBase *file) {
    constructCardFileBase(reinterpret_cast<char *>(file));
    file->dispatch = vtablePtr(ps1FileVtable);
    return file;
}

PS1FileView *constructPS1CardFileFromEntry(PS1FileView *file, const FileEntryBlock *arg) {
    constructCardFileBaseFromEntry(reinterpret_cast<char *>(file), arg);
    file->title[0] = 0;
    file->dispatch = vtablePtr(ps1FileVtable);
    return file;
}

} // extern "C"

int readCardTitle(gt2k_menu::MemorycardFile *file, int port) {
    char path[80];
    PS1FileLayout *ps1 = reinterpret_cast<PS1FileLayout *>(file);
    if (mcSyncReadFile(port, file->buildFilePath(path), ps1->magic, 0, 512)) return 0;
    if (mcGetLastReadBytes(port) < 512) return 0;
    ps1->titleEnd = 0;
    convertCardTitle(reinterpret_cast<DisplayFile *>(file)->title());
    cardFile(file)->ready = true;
    return 1;
}

namespace gt2k_menu {

// A PlayStation save header: the low digit of the display byte counts the icon frames.
struct PS1IconFile {
    unsigned char base[sizeof(MemorycardFile)] __attribute__((aligned(8)));
    unsigned char reserved[8];
    struct Header {
        char magic[2];
        unsigned char display, blocks;
        unsigned char title[92];
        unsigned short palette[16];
        unsigned char frames[3][128];
    } header;
};

void drawPS1Icon(PS1IconFile *file, const IconDrawParams *params);
} // namespace gt2k_menu

const float iconTexCoords[4][2] = {{0.0f, 0.0f}, {1.0f, 0.0f}, {0.0f, 1.0f}, {1.0f, 1.0f}};
const float iconVertices[4][3] = {{-1.0f, -1.0f, 0.0f}, {1.0f, -1.0f, 0.0f}, {-1.0f, 1.0f, 0.0f}, {1.0f, 1.0f, 0.0f}};

namespace gt2k_menu {

void drawPS1Icon(PS1IconFile *file, const IconDrawParams *params) {
    MemorycardFile *base = reinterpret_cast<MemorycardFile *>(file->base);
    if (!base->isReady()) {
        params->drawFlat(6);
        return;
    }
    int frame = (int)(params->time / 0.17f) % (file->header.display & 15);
    // 16x16 four-bit pixels at block 0, a 16-bit palette at block 1, clamped at the edges.
    PglTexture texture = {{0x2010002111404000UL}, {0x60}, {0}, {0}, {5}};
    pdistd::TextureTransfer *transfers = (pdistd::TextureTransfer *)allocateHudVertices(2);
    transfers[0].pixels = file->header.frames[frame];
    transfers[0].dbp = 0;
    transfers[0].dbw = 1;
    transfers[0].psm = 20;
    transfers[0].width = 16;
    transfers[0].height = 16;
    transfers[1].pixels = file->header.palette;
    transfers[1].dbp = 1;
    transfers[1].dbw = 1;
    transfers[1].psm = 2;
    transfers[1].width = 8;
    transfers[1].height = 2;
    pdistd::TextureSet *table = (pdistd::TextureSet *)allocateHudVertices(3);
    table->header = 0x31786554 /* "Tex1" */;
    table->baseBlock = 0;
    table->blockCount = 2;
    table->texCount = 1;
    table->transferCount = 2;
    table->textures = (pdistd::TextureEntry *)&texture;
    table->transfers = transfers;
    table->extraTable = 0;
    table->animSet = 0;
    gVramPool.uploadTexTable((TexTable *)table);
    useStripTexture((PglTexture *)table->textures);
    pglPushMatrix();
    pglDisable(5);
    pglDisable(4);
    translateModel(params->x, params->y, 0.0f);
    scaleModel(params->width * 0.5f, params->height * 0.5f, 1.0f);
    pglColor4f(params->color.r * 2.0f, params->color.g * 2.0f, params->color.b * 2.0f, params->color.a * 2.0f);
    submitHudStrip(iconVertices, 0, 0, iconTexCoords, 4);
    pglPopMatrix();
}

} // namespace gt2k_menu

extern "C" {

CardFileBase *constructPS2CardFile(CardFileBase *file) {
    constructCardFileBase(reinterpret_cast<char *>(file));
    file->dispatch = vtablePtr(ps2FileVtable);
    return file;
}

PS2FileView *constructPS2CardFileFromEntry(PS2FileView *file, const FileEntryBlock *arg) {
    constructCardFileBaseFromEntry(reinterpret_cast<char *>(file), arg);
    file->title[0] = 0;
    file->dispatch = vtablePtr(ps2FileVtable);
    return file;
}

void constructCardFileBaseCopy(void *, const CardFileBase *) __asm__("__12CardFileBaseRC12CardFileBase");

char *copyFileBase(char *rawFile, const char *src) {
    constructCardFileBaseCopy(rawFile, reinterpret_cast<const CardFileBase *>(src));
    cardFile(rawFile)->dispatch = vtablePtr(ps2FileVtable);
    ((PS2FileLayout *)rawFile)->icon = ((const PS2FileLayout *)src)->icon;
    return rawFile;
}

} // extern "C"

namespace gt2k_menu {

int MemorycardPS2File::titleLineBreak() const {
    int offset = m_lineBreak;
    if (offset < 2 || offset > 32)
        offset = 64;
    return offset;
}

char *padTitle(char *out, int width) {
    width = (width + 3) / 4;
    for (int i = 0; i < width; ++i) {
        *out++ = ' ';
    }
    return out;
}

struct CardTitleView {
    unsigned char base[sizeof(IconPreviewFile)];
    CardIconSys icon;

    IconPreviewFile *asPreview() { return reinterpret_cast<IconPreviewFile *>(base); }
    void compactTitle();
    void markReady() { *reinterpret_cast<int *>(base + 0x5c) = 1; }
};

void CardTitleView::compactTitle() {
    int split = -1;
    char *start = asPreview()->title();
    char *out = start;
    char *p = start;
    int offset = asPreview()->titleSize();
    int spaces = 0;
    unsigned char c;
    while ((c = *p++) != 0) {
        if (c < 128) {
            if (c == ' ') ++spaces;
            else {
                if (spaces) {
                    out = padTitle(out, spaces);
                    spaces = 0;
                }
                *out++ = c;
            }
        } else {
            unsigned char trail = *p++;
            if (c == 0xa1 && (trail == 0xa0 || trail == 0xa1)) spaces += 2;
            else {
                if (spaces) {
                    out = padTitle(out, spaces);
                    spaces = 0;
                }
                *out++ = c;
                if (!trail) break;
                *out++ = trail;
            }
        }
        if (split < 0 && p - start >= offset) split = out - start;
    }
    *out = 0;
    icon.lineBreak = split;
}

int loadIconSys(CardTitleView *view, int handle) {
    char path[80];
    path[0] = '/';
    strcpy(path + 1, view->asPreview()->entry().name);
    strcat(path + 1, "/");
    strcat(path + 1, "icon.sys");
    if (mcSyncReadFile(handle, path, &view->icon, 0, sizeof(view->icon)) != 0) {
        return 0;
    }
    if (mcGetLastReadBytes(handle) < (int)sizeof(view->icon)) {
        return 0;
    }
    view->icon.title[64] = 0;
    view->icon.models[0][32] = 0;
    view->icon.models[1][32] = 0;
    view->icon.models[2][32] = 0;
    convertCardTitle(view->asPreview()->title());
    view->compactTitle();
    view->markReady();
    return 1;
}

} // namespace gt2k_menu

struct CardIconLayout {
    unsigned char header[52];
    char directory[32];
    int status[5];
    struct IconSys {
        unsigned char settings[192];
        char title[68];
        char names[3][64];
    } icon;
};

int writeIconSys(CardIconLayout *file, int port) __asm__("writeIconSys__FP12CardIconFilei");
int writeIconSys(CardIconLayout *file, int port) {
    char path[80];
    char buffer[964];
    path[0] = '/';
    strcpy(path + 1, file->directory);
    strcat(path + 1, "/");
    strcat(path + 1, "icon.sys");
    char *data = buffer;
    ee::memcpy(data, &file->icon, sizeof(file->icon));
    for (unsigned i = sizeof(file->icon); i < sizeof(buffer); ++i)
        data[i] = 0;
    encodeCardTitle(data + 192);
    return mcSyncWriteFile(port, path, data, sizeof(buffer)) == 0;
}

int writeIconModels(CardIconLayout *file, int port, const char **sources)
    __asm__("writeIconModels__FP12CardIconFileiPPCc");
int writeIconModels(CardIconLayout *file, int port, const char **sources) {
    char path[80];
    int count = 0;
    while (count < 3 && sources[count]) ++count;
    int i;
    for (i = 0; i < count; ++i) {
        char *name = file->icon.names[i];
        pdistd::sprintf(name, "icon%d.ico", i < count ? i : count - 1);
        path[0] = '/';
        strcpy(path + 1, file->directory);
        strcat(path + 1, "/");
        strcat(path + 1, name);
        int size = databaseFileSize(sources[i], 1, &databaseIoContext);
        void *storage = __builtin_alloca(size + 128);
        void *data = reinterpret_cast<void *>((reinterpret_cast<int>(storage) + 63) & ~63);
        readDatabaseFile(sources[i], data, 0, 1, &databaseIoContext);
        if (mcSyncWriteFile(port, path, data, size))
            return 0;
    }
    for (; i < 3; ++i)
        pdistd::sprintf(file->icon.names[i], "icon%d.ico", count - 1);
    return 1;
}

namespace gt2k_menu {

bool MemorycardFile::mkdir(int port) const {
    char path[34];
    path[0] = '/';
    strcpy(path + 1, m_entry.name);
    return mcSyncMkdir(port, path) == 0;
}

} // namespace gt2k_menu

extern "C" {

void setCardFileTitle(DisplayFile *file, const char *text) {
    char *out = file->title();
    const char *p = text;
    char c;
    while ((c = *p++) != 0) {
        if (c == 10)
            file->titleLineBreak = p - text - 1;
        else
            *out++ = c;
    }
    *out = 0;
}

OtherPS2FileView *constructOtherPS2CardFile(OtherPS2FileView *file) {
    constructPS2CardFile(file);
    file->iconRef = 0;
    file->dispatch = vtablePtr(otherPS2FileVtable);
    file->iconLoaded = 0;
    return file;
}

OtherPS2FileView *constructOtherPS2CardFileFromEntry(OtherPS2FileView *file, const FileEntryBlock *arg) {
    constructPS2CardFileFromEntry(file, arg);
    file->iconRef = 0;
    file->dispatch = vtablePtr(otherPS2FileVtable);
    file->iconLoaded = 0;
    return file;
}

OtherPS2FileView *copyOtherPS2File(OtherPS2FileView *cardObj, const OtherPS2FileView *src)
    __asm__("__Q29gt2k_menu22MemorycardOtherPS2FileRCQ29gt2k_menu22MemorycardOtherPS2File");
OtherPS2FileView *copyOtherPS2File(OtherPS2FileView *cardObj, const OtherPS2FileView *src) {
    copyFileBase(reinterpret_cast<char *>(cardObj), reinterpret_cast<const char *>(src));
    cardObj->dispatch = vtablePtr(otherPS2FileVtable);
    int *icon = src->iconRef;
    cardObj->iconRef = icon;
    cardObj->iconLoaded = src->iconLoaded;
    if (icon)
        ++*icon;
    return cardObj;
}

void releaseOtherPS2Icon(void *, int) __asm__("releaseIcon__Q29gt2k_menu22MemorycardOtherPS2Filei");

void destroyOtherPS2File(OtherPS2FileView *cardObj, int flags) {
    cardObj->dispatch = vtablePtr(otherPS2FileVtable);
    if (cardObj->iconRef)
        releaseOtherPS2Icon(cardObj, 0);
    destroyMcFileBase(cardObj, flags);
}

} // extern "C"

namespace gt2k_menu {

struct OtherIconFile {
    unsigned char base[sizeof(MemorycardFile)];
    CardIconSys icon;
    IconModel *model __attribute__((aligned(8)));
    int loaded;
    MemorycardFile *asFile() { return reinterpret_cast<MemorycardFile *>(base); }
    const char *directory() { return asFile()->entry().name; }
};

extern "C" int loadOtherIcon(OtherIconFile *file, int port, int variant) {
    if (!file->asFile()->isReady()) {
        file->loaded = 1;
        return 1;
    }
    if (file->model && (!variant || !strcmp(file->icon.models[variant], file->icon.models[0]))) return 1;
    char path[80];
    path[0] = '/';
    strcpy(path + 1, file->directory());
    strcat(path + 1, "/");
    strcat(path + 1, file->icon.models[variant]);
    McDirEntry entry;
    if (mcSyncGetDir(port, path, &entry, 0, 1)) return 0;
    if (mcGetDirEntryValid(port) != 1) return 0;
    int size = entry.fileSizeByte;
    if (size > 0x195d4c) {
        file->loaded = 1;
        return 1;
    }
    if (size <= 0) {
        file->loaded = 1;
        return 1;
    }
    void *data = pdistd::malloc(size);
    if (!data) {
        file->loaded = 1;
        return 1;
    }
    if (mcSyncReadFile(port, path, data, 0, size)) {
        pdistd::free(data);
        return 0;
    }
    IconLights lights(file->icon.lightDirections, file->icon.lightColors, &file->icon.ambient);
    IconModel *model;
    if (!variant) {
        IconModelError error = ICON_MODEL_OK;
        file->model = allocateIconModel(port, data, &lights, &error);
        pdistd::free(data);
        if (!file->model) {
            if (error == ICON_MODEL_INVALID) file->loaded = 1;
            return 1;
        }
        file->loaded = 1;
        model = file->model;
    } else {
        model = loadCardIconModel(0, data, &lights);
        pdistd::free(data);
        if (!model) return 0;
    }
    if (model) {
        setIconColors(reinterpret_cast<unsigned *>(model),
                      &file->icon.background[0].color, &file->icon.background[1].color,
                      &file->icon.background[2].color, &file->icon.background[3].color, file->icon.alpha);
    }
    return 1;
}

void clearMcFileChildState(char *obj) {
    int *model = reinterpret_cast<OtherFileLayout *>(obj)->model;
    if (model != 0) {
        model[1] = 0;
    }
}

void MemorycardOtherPS2File::releaseIcon(int skipSync) {
    if (m_iconRef != 0) {
        releaseMcIcon(m_iconRef, skipSync);
    }
    m_iconRef = 0;
    m_iconLoaded = 0;
}

extern "C" void drawOtherIcon(OtherIconFile *file, const IconDrawParams *params) {
    IconModel *model = file->model;
    if (params->variant > 0) {
        model = activeMemorycardPage(0);
        if (!model) model = file->model;
    }
    if (model) {
        if (model->loaded)
            drawIconModel(model, params->x, params->y, params->width, params->height,
                          params->color.r, params->color.g, params->color.b, params->color.a, params->time);
    } else {
        params->drawFlat(5);
    }
}

} // namespace gt2k_menu

extern "C" {

CardFileBase *constructDamageCardFile(CardFileBase *file) {
    constructCardFileBase(reinterpret_cast<char *>(file));
    file->dispatch = vtablePtr(damageFileVtable);
    return file;
}

char *constructDamageCardFileFromEntry(char *rawFile, const FileEntryBlock *arg) {
    constructCardFileBaseFromEntry(rawFile, arg);
    FileEntryLayout *file = entryOf(cardFile(rawFile));
    cardFile(rawFile)->dispatch = vtablePtr(damageFileVtable);
    file->record.attributes |= gt2k_menu::CARD_FILE_COPY_PROTECTED;
    return rawFile;
}

#if GT3_LOCALIZED_TEXT
// The name listed for a file whose contents are damaged.
const char *damagedFileLabel() {
    return DAMAGED_FILE_LABEL;
}
#endif

} // extern "C"

namespace gt2k_menu {

#if !GT3_LOCALIZED_TEXT
// Title of a damaged memory card file: EUC-JP for "damaged data".
const char *getMcDamageTitle() {
    return "\xc7\xcb\xc2\xbb\xa5\xc7\xa1\xbc\xa5\xbf";
}
#endif

} // namespace gt2k_menu

extern "C" {

void drawDamageFileIcon(void *, const gt2k_menu::IconDrawParams *event) {
    event->drawFlat(7);
}

// The placeholder entry clears a copy of its directory record, so the record
// inside the file keeps whatever the allocation held.
char *constructDummyCardFile(char *rawFile) __asm__("__Q29gt2k_menu13DummyCardFile");
char *constructDummyCardFile(char *rawFile) {
    constructCardFileBase(rawFile);
    entryOf(cardFile(rawFile))->index = -2;
    cardFile(rawFile)->dispatch = vtablePtr(dummyFileVtable);
    const FileDirRecord *stored = reinterpret_cast<const FileDirRecord *>(&entryOf(cardFile(rawFile))->record);
    FileDirRecord record(*stored);
    record.entry.attrFile = 0;
    record.entry.fileSizeByte = 0;
    *(long *)&record.entry.create = 0;
    *(long *)&record.entry.modify = 0;
    return rawFile;
}

} // extern "C"

namespace gt2k_menu {

const char *getMcDefaultName() {
    return g_mcDefaultName;
}

extern const char g_mcDefaultName[4] __attribute__((aligned(8), section(".sdata"))) = "";

} // namespace gt2k_menu

namespace gt2k_menu {

extern "C" void drawDummyFileIcon(void *, const IconDrawParams *event) {
    event->drawFlat(9);
}

int mcReturnZeroA() {
    return 0;
}

#if GT3_SAVED_GAME_RESUME
extern "C" void drawBlankIcon(void *, const IconDrawParams *params) {
    params->drawFlat(12);
}
#endif

} // namespace gt2k_menu

extern "C" {

char *constructGT3CardFileBase(char *rawFile) {
    constructPS2CardFile(reinterpret_cast<CardFileBase *>(rawFile));
    cardFile(rawFile)->dispatch = vtablePtr(gt3FileVtable);
    SaveFileLayout *file = (SaveFileLayout *)rawFile;
    file->icon = defaultIcon;
    file->metadataReady = 1;
    return rawFile;
}

char *constructGT3CardFileBaseFromEntry(char *rawFile, const FileEntryBlock *arg) {
    constructPS2CardFileFromEntry(reinterpret_cast<PS2FileView *>(rawFile), arg);
    cardFile(rawFile)->dispatch = vtablePtr(gt3FileVtable);
    SaveFileLayout *file = (SaveFileLayout *)rawFile;
    file->icon = defaultIcon;
    file->metadataReady = 0;
    return rawFile;
}

void destroyGT3File(void *rawFile, int flags) {
    cellLayout(rawFile)->dispatch = vtablePtr(gt3FileVtable);
    destroyMcFileBase(rawFile, flags);
}

struct IconSysBuffer {
    unsigned char storage[1088];
    IconSysBuffer() {}
    ~IconSysBuffer() {}
    gt2k_menu::CardIconSys *aligned() {
        return reinterpret_cast<gt2k_menu::CardIconSys *>((reinterpret_cast<int>(storage) + 63) & ~63);
    }
};

void loadDefaultIcon() {
    IconSysBuffer buffer;
    unsigned char *p = buffer.storage;
    for (unsigned i = 0; i < sizeof(buffer.storage); ++i) *p++ = 0;
    gt2k_menu::CardIconSys *icon = buffer.aligned();
    readDatabaseFile("menu/icon/icon.sys", icon, 0, 1, &databaseIoContext);
    defaultIcon = *icon;
}

} // extern "C"

/* The digits of a file name's key, six bits each. */
const char *g_mcBase64Chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+-";

namespace gt2k_menu {

const char *getMcRegionDir() {
    if (g_mcRegionDir[0] == '\0') {
        strcpy(g_mcRegionDir, g_mcBaseDir);
        strcat(g_mcRegionDir, g_mcRegionCode);
    }
    return g_mcRegionDir;
}

const char *getMcEntryName(const char *entry) {
    return entry + 12;
}

int matchesMcRegionDir(const char *path) {
    const char *dir = getMcRegionDir();
    while (*dir != '\0') {
        if (*dir++ != *path++) {
            return 0;
        }
    }
    return 1;
}

int getMcEntryPrefix(const char *entry) {
    return entry[12];
}

void buildMcSearchPattern(char *dst, int prefix) {
    *dst = '/';
    strcpy(dst + 1, getMcRegionDir());
    dst += 13;
    if (prefix >= 0) {
        *dst++ = (char)prefix;
    }
    *dst++ = '*';
    *dst = '\0';
}

int decodeBase64Char(char ch) {
    if (ch == '\0') {
        return -1;
    }
    const char *p = strchr(g_mcBase64Chars, ch);
    if (p == 0) {
        return -1;
    }
    return p - g_mcBase64Chars;
}

char getMcBase64Char(int index) {
    return g_mcBase64Chars[index];
}

long decodeBase64Id(const char *name) {
    const char *p = name + 13;
    long value = 0;
    long scale = 1;
    for (int i = 0; i < 7; ++i) {
        int digit = decodeBase64Char(*p++);
        if (digit < 0) {
            return -1;
        }
        value += scale * digit;
        scale <<= 6;
    }
    return value;
}

extern "C" void buildSaveName(char *out, signed char type, long key) {
    strcpy(out, getMcRegionDir());
    out += 12;
    *out++ = type;
    for (int i = 0; i < 7; ++i) {
        *out++ = getMcBase64Char(key & 63);
        key >>= 6;
    }
    *out = 0;
}

} // namespace gt2k_menu

typedef void (*CardProgress)(void *, float);

struct CardSaveFile : gt2k_menu::MemorycardGT3File {
    virtual char *title();
    virtual int titleSize();
    virtual int readMetadata(int port);
    virtual int hasIcon();
    virtual void prepareIcon();
    virtual int loadIcon(int port, int flags);
    virtual void releaseIcon(int skipSync);
    virtual void vslot15();
    virtual void vslot16();
    virtual void vslot17();
    virtual void vslot18();
    virtual void vslot19();
    virtual const char **iconModels();
    virtual long saveKey();

    Metadata *thumbnail() { return &m_metadata; }
    char *directory() { return m_entry.name; }
    int chooseName(int port, signed char type);
};

int CardSaveFile::chooseName(int port, signed char type) {
    long key = saveKey() & 0x3fffffff;
    long suffix = static_cast<long>(vu0Random() * 4095.0f);
    for (int i = 0; i < 4096; ++i, ++suffix) {
        McDirEntry entry;
        gt2k_menu::buildSaveName(directory(), type, key | ((suffix & 0xfff) << 30));
        if (mcSyncGetDir(port, directory(), &entry, 0, 1)) return 0;
        if (!mcGetDirEntryValid(port)) return 1;
    }
    return 0;
}

namespace gt2k_menu {

int decodeIdField1(const char *name) {
    long id = decodeBase64Id(name);
    if (id < 0) {
        return -1;
    }
    return (int)((id >> 12) & 0x1ff);
}

int decodeIdField0(const char *name) {
    long id = decodeBase64Id(name);
    if (id < 0) {
        return -1;
    }
    return (int)(id & 0xfff);
}

int decodeIdField2(const char *name) {
    long id = decodeBase64Id(name);
    if (id < 0) {
        return -1;
    }
    return (int)((id >> 21) & 0x1f);
}

int decodeIdField3(const char *name) {
    long id = decodeBase64Id(name);
    if (id < 0) {
        return -1;
    }
    return (int)((id >> 26) & 0xf);
}

extern "C" int countCardFiles(int port, signed char type) {
    char pattern[48];
    unsigned long entries[128];
    buildMcSearchPattern(pattern, type);
    int total = 0;
    int count;
    do {
        if (mcSyncGetDir(port, pattern, reinterpret_cast<McDirEntry *>(entries), 0, 16))
            return -1;
        count = mcGetDirEntryValid(port);
        total += count;
    } while (count >= 16);
    return total;
}

char *MemorycardFile::buildThumbnailPath(char *out) const {
    out[0] = '/';
    strcpy(out + 1, m_entry.name);
    strcat(out + 1, "/thumbnail");
    return out;
}

extern "C" bool readSaveMetadata(GT3FileView *cardObj, int port) {
    char path[80];
    reinterpret_cast<const MemorycardFile *>(cardObj)->buildThumbnailPath(path);
    if (mcSyncReadFile(port, path, cardObj->metadata, 0, 96))
        return false;
    if (mcGetLastReadBytes(port) < 96)
        return false;
    cardObj->ready = true;
    cardObj->metadataReady = 1;
    return true;
}

} // namespace gt2k_menu

extern "C" {

void estimateSaveClusters(CardSaveFile *file, int size) {
    int clusters = (size + 1023) / 1024;
    clusters += 2;
    int count = 0;
    const char **models = file->iconModels();
    while (*models) {
        int bytes = databaseFileSize(*models++, 1, &databaseIoContext);
        clusters += (bytes + 1023) / 1024;
        ++count;
    }
    clusters += (count + 4) / 2;
    ++clusters;
    file->setStatus(clusters);
}

int writeCardFileImpl(
    CardSaveFile *file, int port, void *data, int size, signed char type,
    int format, CardProgress progress, void *arg, int generateName)
    __asm__("writeCardFile__FP11DisplayFileiPviiT2T2ii");

// Existing save callers bind this entry with erased callback and context types.
int writeCardFileImpl(
    CardSaveFile *file, int port, void *data, int size, signed char type,
    int format, CardProgress progress, void *arg, int generateName) {
    char path[80];
    int total = 4;
    int step = 0;
    if (format) {
        const int formatSteps = cardFormatProgressSteps();
        total += formatSteps;
        step += formatSteps;
        if (progress) progress(arg, (float)step / total);
        if (mcGetFormatted(port) || mcSyncFormat(port)) return 0;
    }
    if (file->entryIndex() == -1) {
        total += 5;
        step += 1;
        if (progress) progress(arg, (float)step / total);
        if (generateName && !file->chooseName(port, type)) return 0;
        step += 1;
        if (progress) progress(arg, (float)step / total);
        if (!file->mkdir(port)) return 0;
        step += 2;
        if (progress) progress(arg, (float)step / total);
        CardIconLayout *icon = reinterpret_cast<CardIconLayout *>(file);
        if (!writeIconModels(icon, port, file->iconModels())) return 0;
        step += 1;
        if (progress) progress(arg, (float)step / total);
        if (!writeIconSys(icon, port)) return 0;
    } else if (file->entryIndex() < 0) {
        return 0;
    } else if (generateName) {
        total += 5;
        step += 1;
        if (progress) progress(arg, (float)step / total);
        step += 1;
        if (progress) progress(arg, (float)step / total);
        char oldName[33], oldPath[80];
        strcpy(oldName, file->directory());
        file->buildFilePath(oldPath);
        step += 1;
        if (progress) progress(arg, (float)step / total);
        if (!file->chooseName(port, type)) {
            strcpy(file->directory(), oldName);
            return 0;
        }
        step += 1;
        if (progress) progress(arg, (float)step / total);
        if (mcSyncDelete(port, oldPath)) return 0;
        step += 1;
        if (progress) progress(arg, (float)step / total);
        if (mcSyncRename(port, oldName, file->directory())) return 0;
    }
    step += 3;
    if (progress) progress(arg, (float)step / total);
    file->buildFilePath(path);
    if (mcSyncWriteFile(port, path, data, size)) return 0;
    step += 1;
    if (progress) progress(arg, (float)step / total);
    file->buildThumbnailPath(path);
    if (mcSyncWriteFile(port, path, file->thumbnail(), sizeof(*file->thumbnail()))) return 0;
    if (progress) progress(arg, (float)step / total);
    return 1;
}

void *readSaveData(CardSaveFile *file, int port, CardProgress progress, void *arg) {
    char path[80];
    McDirEntry entry;
    mcTakeResult(port);
    if (file->entryIndex() < 0) return 0;
    if (progress) progress(arg, 0.1f);
    file->buildFilePath(path);
    if (mcSyncGetDir(port, path, &entry, 0, 1)) return 0;
    if (mcGetDirEntryValid(port) != 1) return 0;
    int size = entry.fileSizeByte;
    if (progress) progress(arg, 1.0f);
    void *data = pdistd::memalign(64, size);
    if (!data) return 0;
    if (mcSyncReadFile(port, path, data, 0, size)) {
        pdistd::free(data);
        return 0;
    }
    if (progress) progress(arg, 1.0f);
    return data;
}

} // extern "C"

extern int writeCardFile(DisplayFile *, int, void *, int, int, void *, void *, int, int);

namespace gt2k_menu {

typedef void (*ProgressCallback)(void *, float);

int readCardDatabase(MemorycardFile *file, ProgressCallback callback, void *arg) {
    if (callback) callback(arg, 1.0f);
    int result = reinterpret_cast<int>(
        readDatabaseFile(reinterpret_cast<char *>(file) + 52, 0, 0, 1, &databaseIoContext));
    if (callback) callback(arg, 1.0f);
    return result;
}

int renameCardThumbnail(MemorycardFile *file, int handle, const char *name,
                        ProgressCallback callback, void *arg) {
    char path[80];
    if (callback) callback(arg, 1.0f);
    strcpy(reinterpret_cast<char *>(file) + 600, name);
    file->buildThumbnailPath(path);
    if (mcSyncWriteFile(handle, path, reinterpret_cast<char *>(file) + 560, 96) != 0) return 0;
    if (callback) callback(arg, 1.0f);
    return 1;
}

} // namespace gt2k_menu

// Construction view for MemorycardGameFile so base cleanup unwinds through GT3File.
struct GameFileBase {
    void *links[2];
    char *dispatch;
    char header[40];
    char name[33];
    char data[664 - 85];

    GameFileBase() { constructGT3CardFileBase(reinterpret_cast<char *>(this)); }
    ~GameFileBase() { destroyGT3File(this, 0); }
};

struct GameFileCtor : GameFileBase {
    GameFileCtor() __asm__("__Q29gt2k_menu18MemorycardGameFile");
};

GameFileCtor::GameFileCtor() {
    dispatch = vtablePtr(gameFileVtable);
    strcpy(name, gt2k_menu::getMcRegionDir());
    strcat(name, "GAMEDATA");
}

extern "C" {

CardFileBase *constructGameCardFileFromEntry(CardFileBase *file, const FileEntryBlock *arg) {
    constructGT3CardFileBaseFromEntry(reinterpret_cast<char *>(file), arg);
    file->dispatch = vtablePtr(gameFileVtable);
    return file;
}

} // extern "C"

namespace gt2k_menu {

void buildGameSearchPattern(char *dst) {
    buildMcSearchPattern(dst, 'G');
}

} // namespace gt2k_menu

extern "C" void drawGameFileIcon(void *, const gt2k_menu::IconDrawParams *event) {
    event->drawFlat(1);
}

namespace gt2k_menu {

const char *MemorycardGameFile::getInfoName() const {
    return "info_game";
}

} // namespace gt2k_menu

extern "C" {

const char *gameIconPath __attribute__((aligned(8))) = "menu/icon/ICON_a_spec.ico";

const char **gameFileIconPath() {
    return &gameIconPath;
}

} // extern "C"

// The Japanese release has a fixed title; later releases look it up by language.
int writeGameSave(DisplayFile *file, int port, void *data, int size, void *callback, void *arg, int flags) {
#if !GT3_LOCALIZED_TEXT
    setCardFileTitle(file, "\xa3\xc7\xa3\xd4\xa3\xb3\xa5\xb2\xa1\xbc\xa5\xe0\xa5\xc7\xa1\xbc\xa5\xbf\n");
#else
    char title[256];
    pdistd::sprintf(title, "%s\n", MemoryCardTranslations[10]);
    setCardFileTitle(file, title);
#endif
    return writeCardFile(file, port, data, size, 'G', callback, arg, flags, 0);
}

namespace gt2k_menu {

int mcReturnZeroB() {
    return 0;
}

extern "C" void filterGameFile(CardFileBase *file, int type, long, long, int, int)
    __asm__("filter__Q29gt2k_menu18MemorycardGameFileillii");
extern "C" void filterGameFile(CardFileBase *file, int type, long, long, int, int) {
    if (type == 'G' || !type)
        file->visible = true;
    else
        file->visible = false;
}

} // namespace gt2k_menu

extern "C" {

CardFileBase *constructReplayCardFile(CardFileBase *file)
    __asm__("__Q29gt2k_menu20MemorycardReplayFile");
CardFileBase *constructReplayCardFile(CardFileBase *file) {
    constructGT3CardFileBase(reinterpret_cast<char *>(file));
    file->dispatch = vtablePtr(replayFileVtable);
    return file;
}

CardFileBase *constructReplayCardFileFromEntry(CardFileBase *file, const FileEntryBlock *arg) {
    constructGT3CardFileBaseFromEntry(reinterpret_cast<char *>(file), arg);
    file->dispatch = vtablePtr(replayFileVtable);
    return file;
}

} // extern "C"

namespace gt2k_menu {

void buildReplaySearchPattern(char *dst) {
    buildMcSearchPattern(dst, 'R');
}

} // namespace gt2k_menu

extern "C" void drawReplayFileIcon(void *, const gt2k_menu::IconDrawParams *event) {
    event->drawFlat(2);
}

namespace gt2k_menu {

const char *MemorycardReplayFile::getInfoName() const {
    return "info_replay";
}

} // namespace gt2k_menu

extern "C" {

const char *replayIconPath __attribute__((aligned(8))) = "menu/icon/ICON_full.ico";
extern const char cardTitleSeparator[] __attribute__((aligned(8))) = "\n";

const char **replayFileIconPath() {
    return &replayIconPath;
}

} // extern "C"

int writeReplaySave(DisplayFile *file, int port, void *data, int size, void *callback, void *arg, int flags) {
    char title[80], encoded[80], name[48];
// Japan uses fixed EUC-JP replay title; export releases look it up in MemoryCardTranslations.
#if !GT3_LOCALIZED_TEXT
    strcpy(title, "\xa3\xc7\xa3\xd4\xa3\xb3\xa5\xea\xa5\xd7\xa5\xec\xa5\xa4\xa5\xc7\xa1\xbc\xa5\xbf\xa1\xa1");
#else
    strcpy(title, MemoryCardTranslations[11]);
#endif
    strcat(title, cardTitleSeparator);
    strncpy(name, reinterpret_cast<char *>(file) + 600, 16);
    name[16] = 0;
    encodeCardTitleSjis(encoded, reinterpret_cast<signed char *>(name));
    strcat(title, encoded);
    setCardFileTitle(file, title);
    return writeCardFile(file, port, data, size, 'R', callback, arg, flags, 1);
}

namespace gt2k_menu {

long MemorycardReplayFile::computeId() const {
    int category = regulationCategoryIndex(m_metadata.replayKey);
    int car = regulationCarIndex(m_metadata.sharedKey);
    int id = (category << 12) | (m_metadata.variant << 26);
    id |= (m_metadata.category << 21) | car;
    return id;
}

void MemorycardReplayFile::filter(int type, long firstKey, long secondKey,
        int category, int variant) {
    if ((type == 'R' &&
         (!firstKey || firstKey == m_metadata.replayKey) &&
         (!secondKey || secondKey == m_metadata.sharedKey) &&
         (!category || category == m_metadata.category) &&
         (!variant || variant == m_metadata.variant)) || !type)
        m_visible = 1;
    else
        m_visible = 0;
}

} // namespace gt2k_menu

extern "C" {

CardFileBase *constructBestlapCardFile(CardFileBase *file)
    __asm__("__Q29gt2k_menu27MemorycardBestlapReplayFile");
CardFileBase *constructBestlapCardFile(CardFileBase *file) {
    constructGT3CardFileBase(reinterpret_cast<char *>(file));
    file->dispatch = vtablePtr(bestlapReplayFileVtable);
    return file;
}

CardFileBase *constructBestlapCardFileFromEntry(CardFileBase *file, const FileEntryBlock *arg) {
    constructGT3CardFileBaseFromEntry(reinterpret_cast<char *>(file), arg);
    file->dispatch = vtablePtr(bestlapReplayFileVtable);
    return file;
}

} // extern "C"

namespace gt2k_menu {

void buildBestlapSearchPattern(char *dst) {
    buildMcSearchPattern(dst, 'B');
}

} // namespace gt2k_menu

extern "C" void drawBestlapReplayIcon(char *file, const gt2k_menu::IconDrawParams *event) {
    bool special = (unsigned)reinterpret_cast<const SaveFileLayout *>(file)->metadata.category - 9 < 6;
    gt2k_menu::MemorycardIconSet *icons = event->icons;
    icons->setPosition(event->x, event->y);
    icons->setSize(event->width, event->height);
    icons->setColor(event->color.r, event->color.g, event->color.b, event->color.a);
    if (special)
        icons->draw(10);
    else
        icons->draw(3);
}

namespace gt2k_menu {

const char *MemorycardBestlapReplayFile::getInfoName() const {
    return "info_best_replay";
}

} // namespace gt2k_menu

extern "C" {

const char *bestlapIconPath __attribute__((aligned(8))) = "menu/icon/ICON_best.ico";
const char *licenseIconPath __attribute__((aligned(8))) = "menu/icon/ICON_license.ico";

const char **bestlapFileIconPath(const char *pageObj) {
    unsigned index = reinterpret_cast<const SaveFileLayout *>(pageObj)->metadata.category;
    return index - 9 <= 5 ? &licenseIconPath : &bestlapIconPath;
}

} // extern "C"

int writeBestLapSave(DisplayFile *file, int port, void *data, int size, void *callback, void *arg, int flags) {
    char title[80], encoded[80], name[48];
    if (*reinterpret_cast<unsigned *>(reinterpret_cast<char *>(file) + 644) - 9 < 6) {
// Japan uses fixed EUC-JP license/best-lap replay titles; export releases look them up in MemoryCardTranslations.
#if !GT3_LOCALIZED_TEXT
        strcpy(title, "\xa3\xc7\xa3\xd4\xa3\xb3\xa5\xe9\xa5\xa4\xa5\xbb\xa5\xf3\xa5\xb9\xa5\xea\xa5\xd7\xa5\xec\xa5\xa4\xa5\xc7\xa1\xbc\xa5\xbf");
#else
        strcpy(title, MemoryCardTranslations[12]);
#endif
    } else {
#if !GT3_LOCALIZED_TEXT
        strcpy(title, "\xa3\xc7\xa3\xd4\xa3\xb3\xa5\xd9\xa5\xb9\xa5\xc8\xa5\xe9\xa5\xc3\xa5\xd7\xa5\xea\xa5\xd7\xa5\xec\xa5\xa4\xa5\xc7\xa1\xbc\xa5\xbf");
#else
        strcpy(title, MemoryCardTranslations[13]);
#endif
    }
    strcat(title, cardTitleSeparator);
    strncpy(name, reinterpret_cast<char *>(file) + 600, 16);
    name[16] = 0;
    encodeCardTitleSjis(encoded, reinterpret_cast<signed char *>(name));
    strcat(title, encoded);
    setCardFileTitle(file, title);
    return writeCardFile(file, port, data, size, 'B', callback, arg, flags, 1);
}

namespace gt2k_menu {

long MemorycardBestlapReplayFile::computeId() const {
    int category = regulationCategoryIndex(m_metadata.replayKey);
    int car = regulationCarIndex(m_metadata.sharedKey);
    int id = (category << 12) | (m_metadata.variant << 26);
    id |= (m_metadata.category << 21) | car;
    return id;
}

void MemorycardBestlapReplayFile::filter(int type, long firstKey, long secondKey,
        int category, int variant) {
    if (((type == 'B' || type == 'R') &&
         (!firstKey || firstKey == m_metadata.replayKey) &&
         (!secondKey || secondKey == m_metadata.sharedKey) &&
         (!category || category == m_metadata.category) &&
         (!variant || variant == m_metadata.variant)) || !type)
        m_visible = 1;
    else
        m_visible = 0;
}

} // namespace gt2k_menu

extern "C" {

CardFileBase *constructSettingCardFile(CardFileBase *file) {
    constructGT3CardFileBase(reinterpret_cast<char *>(file));
    file->dispatch = vtablePtr(settingFileVtable);
    return file;
}

CardFileBase *constructSettingCardFileFromEntry(CardFileBase *file, const FileEntryBlock *arg) {
    constructGT3CardFileBaseFromEntry(reinterpret_cast<char *>(file), arg);
    file->dispatch = vtablePtr(settingFileVtable);
    return file;
}

} // extern "C"

namespace gt2k_menu {

void buildSettingSearchPattern(char *dst) {
    buildMcSearchPattern(dst, 'S');
}

} // namespace gt2k_menu

extern "C" void drawSettingFileIcon(void *, const gt2k_menu::IconDrawParams *event) {
    event->drawFlat(4);
}

namespace gt2k_menu {

const char *MemorycardSettingFile::getInfoName() const {
    return "info_setting";
}

} // namespace gt2k_menu

extern "C" {

const char *settingIconPath __attribute__((aligned(8))) = "menu/icon/ICON_setting.ico";

const char **settingFileIconPath() {
    return &settingIconPath;
}

} // extern "C"

namespace gt2k_menu {

long MemorycardSettingFile::computeId() const {
    int category = regulationCategoryIndex(m_metadata.sharedKey);
    int car = regulationCarIndex(m_metadata.settingsKey);
    int id = (category << 12) | (m_metadata.variant << 26);
    id |= (m_metadata.category << 21) | car;
    return id;
}

void MemorycardSettingFile::filter(int type, long firstKey, long secondKey,
        int category, int variant) {
    if ((type == 'S' &&
         (!firstKey || firstKey == m_metadata.sharedKey) &&
         (!secondKey || secondKey == m_metadata.settingsKey) &&
         (!category || category == m_metadata.category) &&
         (!variant || variant == m_metadata.variant)) || !type)
        m_visible = 1;
    else
        m_visible = 0;
}

} // namespace gt2k_menu

int writeSettingSave(DisplayFile *file, int port, void *data, int size, void *callback, void *arg, int flags) {
    char title[80], encoded[80], name[48];
// Japan uses fixed EUC-JP setting title; export releases look it up in MemoryCardTranslations.
#if !GT3_LOCALIZED_TEXT
    strcpy(title, "\xa3\xc7\xa3\xd4\xa3\xb3\xa5\xbb\xa5\xc3\xa5\xc6\xa5\xa3\xa5\xf3\xa5\xb0\xa5\xc7\xa1\xbc\xa5\xbf");
#else
    strcpy(title, MemoryCardTranslations[14]);
#endif
    strcat(title, cardTitleSeparator);
    strncpy(name, reinterpret_cast<char *>(file) + 600, 16);
    name[16] = 0;
    encodeCardTitleSjis(encoded, reinterpret_cast<signed char *>(name));
    strcat(title, encoded);
    setCardFileTitle(file, title);
    return writeCardFile(file, port, data, size, 'S', callback, arg, flags, 1);
}

extern "C" {
void resetFileListPool(void *) __asm__("resetPool__Q29gt2k_menu18MemorycardFileList");
void clearFileList(gt2k_menu::MemorycardFileList *);
}

struct CardFileChain {
    void *head;
    void *tail;
    char *dispatch;
    CardFileChain() : head(0), tail(0) {}
    ~CardFileChain() {
        dispatch = vtablePtr(fileListBaseVtable);
        destroyListBase(this, 0);
    }
};

struct CardFilePool : CardFileChain {
    void *pool;
    unsigned stride;
    unsigned capacity;
    void *freeList;
    int (*score)(void *, gt2k_menu::MemorycardFile *);
    void *context;
    int port;

    CardFilePool(unsigned count);
};

CardFilePool::CardFilePool(unsigned count) {
    using namespace gt2k_menu;
    struct LegacyFile { unsigned long base[14]; unsigned char icon[512]; };
    dispatch = vtablePtr(fileListVtable);
    capacity = count;
    stride = 0;
    unsigned sizes[] = {sizeof(LegacyFile), sizeof(MemorycardOtherPS2File),
                        sizeof(MemorycardReplayFile), sizeof(MemorycardGameFile),
                        sizeof(MemorycardSettingFile), sizeof(MemorycardDamageFile)};
    for (int i = 0; i < 6; ++i)
        if (stride < sizes[i])
            stride = sizes[i];
    stride = (stride + 15) & ~15;
    pool = pdistd::memalign(16, stride * count);
    resetFileListPool(this);
    score = 0;
    context = 0;
}

extern "C" void destroyCardFileList(CardFileListView *cardObj, int flags) {
    cardObj->dispatch = vtablePtr(fileListVtable);
    clearFileList(reinterpret_cast<gt2k_menu::MemorycardFileList *>(cardObj));
    pdistd::free(cardObj->pool);
    cardObj->dispatch = vtablePtr(fileListBaseVtable);
    destroyListBase(cardObj, flags);
}

namespace gt2k_menu {

void MemorycardFileList::resetPool() {
    Block *block = m_free = m_pool;
    for (int i = 0; i < m_capacity - 1; ++i) {
        block->next = reinterpret_cast<Block *>(reinterpret_cast<char *>(block) + m_stride);
        block = block->next;
    }
    block->next = 0;
}

// Advance before handing out a file so the caller may recycle it.
class MemorycardFileIterator {
    MemorycardFile *m_next;
    MemorycardFileList *m_list;
public:
    MemorycardFileIterator(MemorycardFileList *list)
        : m_next(static_cast<MemorycardFile *>(list->m_head)), m_list(list) {}

    MemorycardFileIterator &operator++() {
        m_next = m_next ? static_cast<MemorycardFile *>(m_next->m_next) : 0;
        return *this;
    }

    MemorycardFile *next() {
        MemorycardFile *file = m_next;
        ++*this;
        return file;
    }
};

struct FileScanInterface : pCell {
    virtual void endScan();
    virtual void slot5();
    virtual void slot6();
    virtual void slot7();
    virtual void slot8();
    virtual void slot9();
    virtual void slot10();
    virtual void slot11();
    virtual int canScore();
    virtual void slot13();
    virtual void releaseIcon(int skipSync);
};

extern "C" void clearFileList(MemorycardFileList *list) {
    {
        MemorycardFileIterator it(list);
        while (MemorycardFile *file = it.next())
            reinterpret_cast<FileScanInterface *>(file)->endScan();
    }
    setPageMode(2);
    MemorycardFileIterator it(list);
    while (MemorycardFile *file = it.next()) {
        reinterpret_cast<FileScanInterface *>(file)->releaseIcon(1);
        list->recycle(file);
    }
}

MemorycardFile *MemorycardFileList::findByIndex(int index) {
    MemorycardFileIterator it(this);
    while (MemorycardFile *file = it.next()) {
        if (file->m_entry.index == index)
            return file;
    }
    return 0;
}

MemorycardFile *MemorycardFileList::findByName(const char *name) {
    MemorycardFileIterator it(this);
    while (MemorycardFile *file = it.next()) {
        if (!strcmp(file->m_entry.name, name))
            return file;
    }
    return 0;
}

void MemorycardFileList::markStale() {
    MemorycardFileIterator it(this);
    while (MemorycardFile *file = it.next()) {
        markEntryStale(file->m_entry);
    }
}

void MemorycardFileList::removeStale() {
    MemorycardFileIterator it(this);
    while (MemorycardFile *file = it.next()) {
        if (file->m_entry.isStale())
            recycle(file);
    }
}

McFileNode *McFileLinkPool::popHead() {
    McFileNode *node = head;
    if (node == 0) {
        return 0;
    }
    head = node->next;
    return node;
}

bool MemorycardFileList::hasSpace() const {
    return m_free != 0;
}

void MemorycardFileList::recycle(MemorycardFile *file) {
    remove(file);
    file->~MemorycardFile();
    Block *block = reinterpret_cast<Block *>(file);
    block->next = m_free;
    m_free = block;
}

void MemorycardFileList::setScore(Score score, void *context) {
    m_score = score;
    m_context = context;
}

MemorycardFile *MemorycardFileList::highestScore() {
    MemorycardFileIterator it(this);
    MemorycardFile *best = 0;
    int bestScore = -1;
    while (MemorycardFile *file = it.next()) {
        int score = m_score(m_context, file);
        if (bestScore < score) {
            bestScore = score;
            best = file;
        }
    }
    return best;
}

MemorycardFile *MemorycardFileList::highestEligibleScore() {
    MemorycardFileIterator it(this);
    MemorycardFile *best = 0;
    int bestScore = -1;
    while (MemorycardFile *file = it.next()) {
        if (reinterpret_cast<FileScanInterface *>(file)->canScore()) {
            int score = m_score(m_context, file);
            if (bestScore < score) {
                bestScore = score;
                best = file;
            }
        }
    }
    return best;
}

MemorycardFile *MemorycardFileList::addEntry(MemorycardFile::Entry *entry) {
    McFileLinkPool *pool = reinterpret_cast<McFileLinkPool *>(this);
    char *node = reinterpret_cast<char *>(pool->popHead());
    if (!node) {
        MemorycardFile *old = highestScore();
        if (!old) return 0;
        recycle(old);
        node = reinterpret_cast<char *>(pool->popHead());
        if (!node) return 0;
    }
    const FileEntryBlock *block = reinterpret_cast<const FileEntryBlock *>(entry);
    if (*reinterpret_cast<unsigned short *>(entry->attributes + 24) & 0x1000) {
        if (!node) return 0;
        node = reinterpret_cast<char *>(constructPS1CardFileFromEntry(reinterpret_cast<PS1FileView *>(node), block));
    } else if (matchesMcRegionDir(entry->name)) {
        switch (getMcEntryPrefix(entry->name)) {
        case 'G':
            if (!node) return 0;
            node = reinterpret_cast<char *>(constructGameCardFileFromEntry(reinterpret_cast<CardFileBase *>(node), block));
            break;
        case 'R':
            if (!node) return 0;
            node = reinterpret_cast<char *>(constructReplayCardFileFromEntry(reinterpret_cast<CardFileBase *>(node), block));
            break;
        case 'B':
            if (!node) return 0;
            node = reinterpret_cast<char *>(constructBestlapCardFileFromEntry(reinterpret_cast<CardFileBase *>(node), block));
            break;
        case 'S':
            if (!node) return 0;
            node = reinterpret_cast<char *>(constructSettingCardFileFromEntry(reinterpret_cast<CardFileBase *>(node), block));
            break;
        default:
            if (!node) return 0;
            node = constructDamageCardFileFromEntry(node, block);
            break;
        }
    } else {
        if (!node) return 0;
        node = reinterpret_cast<char *>(constructOtherPS2CardFileFromEntry(reinterpret_cast<OtherPS2FileView *>(node), block));
    }
    MemorycardFile *file = reinterpret_cast<MemorycardFile *>(node);
    if (!file) return 0;
    pushBack(file);
    return file;
}

void MemorycardFileList::walkEntries() {
    MemorycardFileIterator it(this);
    while (it.next()) {}
}

bool MemorycardFileList::markDamaged(MemorycardFile *file) {
    MemorycardFile::Entry entry;
    entry = file->m_entry;
    if (!dynamic_cast<MemorycardDamageFile *>(file)) {
        recycle(file);
        McFileNode *node = reinterpret_cast<McFileLinkPool *>(this)->popHead();
        if (!node) return false;
        pushBack(reinterpret_cast<MemorycardFile *>(constructDamageCardFileFromEntry(
            reinterpret_cast<char *>(node), reinterpret_cast<const FileEntryBlock *>(&entry))));
    }
    return true;
}

} // namespace gt2k_menu

extern "C" {

void destroyCardFileListBase(CardFileListView *file, int flags) {
    file->dispatch = vtablePtr(fileListBaseVtable);
    destroyListBase(file, flags);
}

void destroyCardFileCell(CardFileBase *file, int flags) {
    file->dispatch = vtablePtr(fileCellBaseVtable);
    destroyCellBase(file, flags);
}

} // extern "C"

namespace gt2k_menu {

struct McFileListFilterView {
    unsigned char base[36];
    int filterType;
};

void setMcListParam(char *list, int value) {
    reinterpret_cast<McFileListFilterView *>(list)->filterType = value;
}

} // namespace gt2k_menu

// The four GT3 file subclasses share the same 96-byte metadata payload.
template<const VirtualSlot *Table>
struct SaveCopy {
    unsigned long storage[83];

    explicit SaveCopy(const char *src) {
        char *dst = (char *)this;
        copyFileBase(dst, src);
        cardFile(dst)->dispatch = vtablePtr(gt3FileVtable);
        ((SaveFileLayout *)dst)->metadata = ((const SaveFileLayout *)src)->metadata;
        ((SaveFileLayout *)dst)->metadataReady = ((const SaveFileLayout *)src)->metadataReady;
        cardFile(dst)->dispatch = vtablePtr(Table);
    }
};

template<const VirtualSlot *Table>
struct EntryCopy : CardFileBase {
    explicit EntryCopy(const CardFileBase &src) : CardFileBase(src) {
        dispatch = vtablePtr(Table);
    }
};

struct LegacyCopy : CardFileBase {
    int titleState[2];
    struct Icon { unsigned words[128]; } icon;

    LegacyCopy(const LegacyCopy &src) : CardFileBase(src) {
        dispatch = vtablePtr(ps1FileVtable);
        icon = src.icon;
    }
};

extern "C" {

const VirtualSlot fileListVtable[] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(tf_FileList),
    VIRTUAL_SLOT(destroyCardFileList),
    VIRTUAL_SLOT(sortList),
};

const VirtualSlot fileListBaseVtable[] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(tf_ListFile),
    VIRTUAL_SLOT(destroyCardFileListBase),
    VIRTUAL_SLOT(sortList),
};

const VirtualSlot settingFileVtable[] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(tf_SettingFile),
    VIRTUAL_SLOT(destroySettingFile),
    VIRTUAL_SLOT(cellLt),
    VIRTUAL_SLOT(cellNe),
    VIRTUAL_SLOT(clearIconLoaded),
    VIRTUAL_SLOT(cloneSettingFile),
    VIRTUAL_SLOT(hasMetadata),
    VIRTUAL_SLOT(filterSetting),
    VIRTUAL_SLOT(getAuxData),
    VIRTUAL_SLOT(titleLineBreak),
    VIRTUAL_SLOT(readSaveMetadata),
    VIRTUAL_SLOT(fileRetOneB),
    VIRTUAL_SLOT(fileRetZeroA),
    VIRTUAL_SLOT(fileRetOneA),
    VIRTUAL_SLOT(releaseIconBase),
    VIRTUAL_SLOT(drawSettingIcon),
    VIRTUAL_SLOT(writeSettingSave),
    VIRTUAL_SLOT(readSaveData),
    VIRTUAL_SLOT(readCardDatabase),
    VIRTUAL_SLOT(infoSetting),
    VIRTUAL_SLOT(settingIconPath),
    VIRTUAL_SLOT(computeIdSetting),
};

const VirtualSlot bestlapReplayFileVtable[] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(tf_BestlapFile),
    VIRTUAL_SLOT(destroyBestlapFile),
    VIRTUAL_SLOT(cellLt),
    VIRTUAL_SLOT(cellNe),
    VIRTUAL_SLOT(clearIconLoaded),
    VIRTUAL_SLOT(cloneBestlapFile),
    VIRTUAL_SLOT(hasMetadata),
    VIRTUAL_SLOT(filterBestlap),
    VIRTUAL_SLOT(getAuxData),
    VIRTUAL_SLOT(titleLineBreak),
    VIRTUAL_SLOT(readSaveMetadata),
    VIRTUAL_SLOT(fileRetOneB),
    VIRTUAL_SLOT(fileRetZeroA),
    VIRTUAL_SLOT(fileRetOneA),
    VIRTUAL_SLOT(releaseIconBase),
    VIRTUAL_SLOT(drawBestlapIcon),
    VIRTUAL_SLOT(writeBestLapSave),
    VIRTUAL_SLOT(readSaveData),
    VIRTUAL_SLOT(readCardDatabase),
    VIRTUAL_SLOT(infoBestlap),
    VIRTUAL_SLOT(bestlapIconPath),
    VIRTUAL_SLOT(computeIdBestlap),
};

const VirtualSlot replayFileVtable[] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(tf_ReplayFile),
    VIRTUAL_SLOT(destroyReplayFile),
    VIRTUAL_SLOT(cellLt),
    VIRTUAL_SLOT(cellNe),
    VIRTUAL_SLOT(clearIconLoaded),
    VIRTUAL_SLOT(cloneReplayFile),
    VIRTUAL_SLOT(hasMetadata),
    VIRTUAL_SLOT(filterReplay),
    VIRTUAL_SLOT(getAuxData),
    VIRTUAL_SLOT(titleLineBreak),
    VIRTUAL_SLOT(readSaveMetadata),
    VIRTUAL_SLOT(fileRetOneB),
    VIRTUAL_SLOT(fileRetZeroA),
    VIRTUAL_SLOT(fileRetOneA),
    VIRTUAL_SLOT(releaseIconBase),
    VIRTUAL_SLOT(drawReplayIcon),
    VIRTUAL_SLOT(writeReplaySave),
    VIRTUAL_SLOT(readSaveData),
    VIRTUAL_SLOT(readCardDatabase),
    VIRTUAL_SLOT(infoReplay),
    VIRTUAL_SLOT(replayIconPath),
    VIRTUAL_SLOT(computeIdReplay),
};

const VirtualSlot gameFileVtable[] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(tf_GameFile),
    VIRTUAL_SLOT(destroyGameFile),
    VIRTUAL_SLOT(cellLt),
    VIRTUAL_SLOT(cellNe),
    VIRTUAL_SLOT(clearIconLoaded),
    VIRTUAL_SLOT(cloneGameFile),
    VIRTUAL_SLOT(hasMetadata),
    VIRTUAL_SLOT(filterGame),
    VIRTUAL_SLOT(getAuxData),
    VIRTUAL_SLOT(titleLineBreak),
    VIRTUAL_SLOT(readSaveMetadata),
    VIRTUAL_SLOT(fileRetOneB),
    VIRTUAL_SLOT(fileRetZeroA),
    VIRTUAL_SLOT(fileRetOneA),
    VIRTUAL_SLOT(releaseIconBase),
    VIRTUAL_SLOT(drawGameIcon),
    VIRTUAL_SLOT(writeGameSave),
    VIRTUAL_SLOT(readSaveData),
    VIRTUAL_SLOT(readCardDatabase),
    VIRTUAL_SLOT(infoGame),
    VIRTUAL_SLOT(gameIconPath),
    VIRTUAL_SLOT(retZeroB),
};

const VirtualSlot gt3FileVtable[] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(tf_GT3File),
    VIRTUAL_SLOT(destroyGT3File),
    VIRTUAL_SLOT(cellLt),
    VIRTUAL_SLOT(cellNe),
    VIRTUAL_SLOT(clearIconLoaded),
    VIRTUAL_SLOT(pureVirtual),
    VIRTUAL_SLOT(hasMetadata),
    VIRTUAL_SLOT(filterBase),
    VIRTUAL_SLOT(getAuxData),
    VIRTUAL_SLOT(titleLineBreak),
    VIRTUAL_SLOT(readSaveMetadata),
    VIRTUAL_SLOT(fileRetOneB),
    VIRTUAL_SLOT(fileRetZeroA),
    VIRTUAL_SLOT(fileRetOneA),
    VIRTUAL_SLOT(releaseIconBase),
    VIRTUAL_SLOT(drawIconBase),
    VIRTUAL_SLOT(retOneB),
    VIRTUAL_SLOT(readSaveData),
    VIRTUAL_SLOT(readCardDatabase),
    VIRTUAL_SLOT(infoBase),
    VIRTUAL_SLOT(pureVirtual),
    VIRTUAL_SLOT(pureVirtual),
};

#if GT3_SAVED_GAME_RESUME
const VirtualSlot deletedFileVtable[] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(tf_DeletedFile),
    VIRTUAL_SLOT(dtorDeletedFile),
    VIRTUAL_SLOT(cellLt),
    VIRTUAL_SLOT(cellNe),
    VIRTUAL_SLOT(clearIconLoaded),
    VIRTUAL_SLOT(cloneDummyFile),
    VIRTUAL_SLOT(getField5C),
    VIRTUAL_SLOT(filterBase),
    VIRTUAL_SLOT(getDefaultName),
    VIRTUAL_SLOT(titleLen32),
    VIRTUAL_SLOT(retOneA),
    VIRTUAL_SLOT(fileRetOneB),
    VIRTUAL_SLOT(fileRetZeroA),
    VIRTUAL_SLOT(fileRetOneA),
    VIRTUAL_SLOT(releaseIconBase),
    VIRTUAL_SLOT(drawBlankIcon),
    VIRTUAL_SLOT(retOneB),
    VIRTUAL_SLOT(retZeroD),
    VIRTUAL_SLOT(retZeroC),
    VIRTUAL_SLOT(retZeroA),
};
#endif

const VirtualSlot dummyFileVtable[] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(tf_DummyFile),
    VIRTUAL_SLOT(dtorDummyFile),
    VIRTUAL_SLOT(cellLt),
    VIRTUAL_SLOT(cellNe),
    VIRTUAL_SLOT(clearIconLoaded),
    VIRTUAL_SLOT(cloneDummyFile),
    VIRTUAL_SLOT(getField5C),
    VIRTUAL_SLOT(filterBase),
    VIRTUAL_SLOT(getDefaultName),
    VIRTUAL_SLOT(titleLen32),
    VIRTUAL_SLOT(retOneA),
    VIRTUAL_SLOT(fileRetOneB),
    VIRTUAL_SLOT(fileRetZeroA),
    VIRTUAL_SLOT(fileRetOneA),
    VIRTUAL_SLOT(releaseIconBase),
    VIRTUAL_SLOT(drawDummyIcon),
    VIRTUAL_SLOT(retOneB),
    VIRTUAL_SLOT(retZeroD),
    VIRTUAL_SLOT(retZeroC),
    VIRTUAL_SLOT(retZeroA),
};

const VirtualSlot damageFileVtable[] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(tf_DamageFile),
    VIRTUAL_SLOT(dtorDamageFile),
    VIRTUAL_SLOT(cellLt),
    VIRTUAL_SLOT(cellNe),
    VIRTUAL_SLOT(clearIconLoaded),
    VIRTUAL_SLOT(cloneDamageFile),
    VIRTUAL_SLOT(getField5C),
    VIRTUAL_SLOT(filterBase),
    VIRTUAL_SLOT(getDamageTitle),
    VIRTUAL_SLOT(titleLen64A),
    VIRTUAL_SLOT(markLoaded),
    VIRTUAL_SLOT(fileRetOneB),
    VIRTUAL_SLOT(fileRetZeroA),
    VIRTUAL_SLOT(fileRetOneA),
    VIRTUAL_SLOT(releaseIconBase),
    VIRTUAL_SLOT(drawDamageIcon),
    VIRTUAL_SLOT(retOneB),
    VIRTUAL_SLOT(retZeroD),
    VIRTUAL_SLOT(retZeroC),
    VIRTUAL_SLOT(infoBase),
};

const VirtualSlot otherPS2FileVtable[] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(tf_OtherPS2File),
    VIRTUAL_SLOT(destroyOtherPS2File),
    VIRTUAL_SLOT(cellLt),
    VIRTUAL_SLOT(cellNe),
    VIRTUAL_SLOT(clearChildState),
    VIRTUAL_SLOT(cloneOtherFile),
    VIRTUAL_SLOT(getField5C),
    VIRTUAL_SLOT(filterBase),
    VIRTUAL_SLOT(getAuxData),
    VIRTUAL_SLOT(titleLineBreak),
    VIRTUAL_SLOT(loadIconSys),
    VIRTUAL_SLOT(getIconLoaded),
    VIRTUAL_SLOT(hasIconData),
    VIRTUAL_SLOT(loadOtherIcon),
    VIRTUAL_SLOT(releaseIconOther),
    VIRTUAL_SLOT(drawOtherIcon),
    VIRTUAL_SLOT(retOneB),
    VIRTUAL_SLOT(retZeroD),
    VIRTUAL_SLOT(retZeroC),
    VIRTUAL_SLOT(infoBase),
};

const VirtualSlot ps2FileVtable[] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(tf_PS2File),
    VIRTUAL_SLOT(dtorPS2File),
    VIRTUAL_SLOT(cellLt),
    VIRTUAL_SLOT(cellNe),
    VIRTUAL_SLOT(clearIconLoaded),
    VIRTUAL_SLOT(pureVirtual),
    VIRTUAL_SLOT(getField5C),
    VIRTUAL_SLOT(filterBase),
    VIRTUAL_SLOT(getAuxData),
    VIRTUAL_SLOT(titleLineBreak),
    VIRTUAL_SLOT(loadIconSys),
    VIRTUAL_SLOT(fileRetOneB),
    VIRTUAL_SLOT(fileRetZeroA),
    VIRTUAL_SLOT(fileRetOneA),
    VIRTUAL_SLOT(releaseIconBase),
    VIRTUAL_SLOT(drawIconBase),
    VIRTUAL_SLOT(retOneB),
    VIRTUAL_SLOT(retZeroD),
    VIRTUAL_SLOT(retZeroC),
    VIRTUAL_SLOT(infoBase),
};

const VirtualSlot ps1FileVtable[] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(tf_PS1File),
    VIRTUAL_SLOT(dtorPS1File),
    VIRTUAL_SLOT(cellLt),
    VIRTUAL_SLOT(cellNe),
    VIRTUAL_SLOT(clearIconLoaded),
    VIRTUAL_SLOT(clonePS1File),
    VIRTUAL_SLOT(getField5C),
    VIRTUAL_SLOT(filterBase),
    VIRTUAL_SLOT(getDamageNamePtr),
    VIRTUAL_SLOT(titleLen64B),
    VIRTUAL_SLOT(readCardTitle),
    VIRTUAL_SLOT(fileRetOneB),
    VIRTUAL_SLOT(fileRetZeroA),
    VIRTUAL_SLOT(fileRetOneA),
    VIRTUAL_SLOT(releaseIconBase),
    VIRTUAL_SLOT(drawPS1Icon),
    VIRTUAL_SLOT(retOneB),
    VIRTUAL_SLOT(retZeroD),
    VIRTUAL_SLOT(retZeroC),
    VIRTUAL_SLOT(infoBase),
};

const VirtualSlot memorycardFileVtable[] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(tf_MemorycardFile),
    VIRTUAL_SLOT(destroyMcFileBase),
    VIRTUAL_SLOT(cellLt),
    VIRTUAL_SLOT(cellNe),
    VIRTUAL_SLOT(clearIconLoaded),
    VIRTUAL_SLOT(pureVirtual),
    VIRTUAL_SLOT(getField5C),
    VIRTUAL_SLOT(filterBase),
    VIRTUAL_SLOT(pureVirtual),
    VIRTUAL_SLOT(pureVirtual),
    VIRTUAL_SLOT(pureVirtual),
    VIRTUAL_SLOT(fileRetOneB),
    VIRTUAL_SLOT(fileRetZeroA),
    VIRTUAL_SLOT(fileRetOneA),
    VIRTUAL_SLOT(releaseIconBase),
    VIRTUAL_SLOT(drawIconBase),
    VIRTUAL_SLOT(retOneB),
    VIRTUAL_SLOT(retZeroD),
    VIRTUAL_SLOT(retZeroC),
    VIRTUAL_SLOT(infoBase),
};

const VirtualSlot fileCellBaseVtable[] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(tf_CellFile),
    VIRTUAL_SLOT(destroyCardFileCell),
    VIRTUAL_SLOT(cellLt),
    VIRTUAL_SLOT(cellNe),
};

} // extern "C"

__asm__(".comm __tiQ29gt2k_menut4Cell1ZQ29gt2k_menu14MemorycardFile,12,8\n"
        ".comm __tiQ29gt2k_menu14MemorycardFile,12,8\n"
        ".comm __tiQ29gt2k_menu17MemorycardPS1File,12,8\n"
        ".comm __tiQ29gt2k_menu17MemorycardPS2File,12,8\n"
        ".comm __tiQ29gt2k_menu22MemorycardOtherPS2File,12,8\n"
        ".comm __tiQ29gt2k_menu20MemorycardDamageFile,12,8\n"
        ".comm __tiQ29gt2k_menu19MemorycardDummyFile,12,8\n"
        ".comm __tiQ29gt2k_menu17MemorycardGT3File,12,8\n"
        ".comm __tiQ29gt2k_menu18MemorycardGameFile,12,8\n"
        ".comm __tiQ29gt2k_menu20MemorycardReplayFile,12,8\n"
        ".comm __tiQ29gt2k_menu27MemorycardBestlapReplayFile,12,8\n"
        ".comm __tiQ29gt2k_menu21MemorycardSettingFile,12,8\n"
        ".comm __tiQ29gt2k_menut4List1ZQ29gt2k_menu14MemorycardFile,12,8\n"
        ".comm __tiQ29gt2k_menu18MemorycardFileList,12,8");
#if GT3_SAVED_GAME_RESUME
__asm__(".comm __tiQ29gt2k_menu21MemorycardDeletedFile,12,8");
#endif

extern "C" {

extern int rtti_ti_Cell_MemorycardFile[3] __asm__("__tiQ29gt2k_menut4Cell1ZQ29gt2k_menu14MemorycardFile");
void *rtti_tf_Cell_MemorycardFile() __asm__("__tfQ29gt2k_menut4Cell1ZQ29gt2k_menu14MemorycardFile");

extern int rtti_ti_MemorycardFile[3] __asm__("__tiQ29gt2k_menu14MemorycardFile");
void *rtti_tf_MemorycardFile() __asm__("__tfQ29gt2k_menu14MemorycardFile");

extern int rtti_ti_MemorycardPS1File[3] __asm__("__tiQ29gt2k_menu17MemorycardPS1File");
void *rtti_tf_MemorycardPS1File() __asm__("__tfQ29gt2k_menu17MemorycardPS1File");

extern int rtti_ti_MemorycardPS2File[3] __asm__("__tiQ29gt2k_menu17MemorycardPS2File");
void *rtti_tf_MemorycardPS2File() __asm__("__tfQ29gt2k_menu17MemorycardPS2File");

extern int rtti_ti_MemorycardOtherPS2File[3] __asm__("__tiQ29gt2k_menu22MemorycardOtherPS2File");
void *rtti_tf_MemorycardOtherPS2File() __asm__("__tfQ29gt2k_menu22MemorycardOtherPS2File");

extern int rtti_ti_MemorycardDamageFile[3] __asm__("__tiQ29gt2k_menu20MemorycardDamageFile");
void *rtti_tf_MemorycardDamageFile() __asm__("__tfQ29gt2k_menu20MemorycardDamageFile");

extern int rtti_ti_MemorycardDummyFile[3] __asm__("__tiQ29gt2k_menu19MemorycardDummyFile");
void *rtti_tf_MemorycardDummyFile() __asm__("__tfQ29gt2k_menu19MemorycardDummyFile");

#if GT3_SAVED_GAME_RESUME
extern int rtti_ti_MemorycardDeletedFile[3] __asm__("__tiQ29gt2k_menu21MemorycardDeletedFile");
void *rtti_tf_MemorycardDeletedFile() __asm__("__tfQ29gt2k_menu21MemorycardDeletedFile");
#endif

extern int rtti_ti_MemorycardGT3File[3] __asm__("__tiQ29gt2k_menu17MemorycardGT3File");
void *rtti_tf_MemorycardGT3File() __asm__("__tfQ29gt2k_menu17MemorycardGT3File");

extern int rtti_ti_MemorycardGameFile[3] __asm__("__tiQ29gt2k_menu18MemorycardGameFile");
void *rtti_tf_MemorycardGameFile() __asm__("__tfQ29gt2k_menu18MemorycardGameFile");

extern int rtti_ti_MemorycardReplayFile[3] __asm__("__tiQ29gt2k_menu20MemorycardReplayFile");
void *rtti_tf_MemorycardReplayFile() __asm__("__tfQ29gt2k_menu20MemorycardReplayFile");

extern int rtti_ti_MemorycardBestlapReplayFile[3] __asm__("__tiQ29gt2k_menu27MemorycardBestlapReplayFile");
void *rtti_tf_MemorycardBestlapReplayFile() __asm__("__tfQ29gt2k_menu27MemorycardBestlapReplayFile");

extern int rtti_ti_MemorycardSettingFile[3] __asm__("__tiQ29gt2k_menu21MemorycardSettingFile");
void *rtti_tf_MemorycardSettingFile() __asm__("__tfQ29gt2k_menu21MemorycardSettingFile");

extern int rtti_ti_List_MemorycardFile[3] __asm__("__tiQ29gt2k_menut4List1ZQ29gt2k_menu14MemorycardFile");
void *rtti_tf_List_MemorycardFile() __asm__("__tfQ29gt2k_menut4List1ZQ29gt2k_menu14MemorycardFile");

extern int rtti_ti_MemorycardFileList[3] __asm__("__tiQ29gt2k_menu18MemorycardFileList");
void *rtti_tf_MemorycardFileList() __asm__("__tfQ29gt2k_menu18MemorycardFileList");

void *rtti_tf_MemorycardFileList() {
    if (!rtti_ti_MemorycardFileList[0]) {
        rtti_tf_List_MemorycardFile();
        __rtti_si(rtti_ti_MemorycardFileList, "Q29gt2k_menu18MemorycardFileList", rtti_ti_List_MemorycardFile);
    }
    return rtti_ti_MemorycardFileList;
}

void *rtti_tf_List_MemorycardFile() {
    if (!rtti_ti_List_MemorycardFile[0]) {
        rtti_base_tf_pList();
        __rtti_si(rtti_ti_List_MemorycardFile, "Q29gt2k_menut4List1ZQ29gt2k_menu14MemorycardFile", rtti_base_ti_pList);
    }
    return rtti_ti_List_MemorycardFile;
}

void *cloneSettingFile(const char *src) {
    return new SaveCopy<settingFileVtable>(src);
}

void *rtti_tf_MemorycardSettingFile() {
    if (!rtti_ti_MemorycardSettingFile[0]) {
        rtti_tf_MemorycardGT3File();
        __rtti_si(rtti_ti_MemorycardSettingFile, "Q29gt2k_menu21MemorycardSettingFile", rtti_ti_MemorycardGT3File);
    }
    return rtti_ti_MemorycardSettingFile;
}

} // extern "C"

namespace gt2k_menu {
void destroySettingFile(void *file, int flags) { destroyGT3File(file, flags); }
}

extern "C" {

void *cloneBestlapReplayFile(const char *src) {
    return new SaveCopy<bestlapReplayFileVtable>(src);
}

void *rtti_tf_MemorycardBestlapReplayFile() {
    if (!rtti_ti_MemorycardBestlapReplayFile[0]) {
        rtti_tf_MemorycardGT3File();
        __rtti_si(rtti_ti_MemorycardBestlapReplayFile, "Q29gt2k_menu27MemorycardBestlapReplayFile", rtti_ti_MemorycardGT3File);
    }
    return rtti_ti_MemorycardBestlapReplayFile;
}

} // extern "C"

namespace gt2k_menu {
void destroyBestlapReplayFile(void *file, int flags) { destroyGT3File(file, flags); }
}

extern "C" {

void *cloneReplayFile(const char *src) {
    return new SaveCopy<replayFileVtable>(src);
}

void *rtti_tf_MemorycardReplayFile() {
    if (!rtti_ti_MemorycardReplayFile[0]) {
        rtti_tf_MemorycardGT3File();
        __rtti_si(rtti_ti_MemorycardReplayFile, "Q29gt2k_menu20MemorycardReplayFile", rtti_ti_MemorycardGT3File);
    }
    return rtti_ti_MemorycardReplayFile;
}

} // extern "C"

namespace gt2k_menu {
void destroyReplayFile(void *file, int flags) { destroyGT3File(file, flags); }
}

extern "C" {

void *cloneGameFile(const char *src) {
    return new SaveCopy<gameFileVtable>(src);
}

void *rtti_tf_MemorycardGameFile() {
    if (!rtti_ti_MemorycardGameFile[0]) {
        rtti_tf_MemorycardGT3File();
        __rtti_si(rtti_ti_MemorycardGameFile, "Q29gt2k_menu18MemorycardGameFile", rtti_ti_MemorycardGT3File);
    }
    return rtti_ti_MemorycardGameFile;
}

} // extern "C"

namespace gt2k_menu {

void destroyGameFile(void *file, int flags) { destroyGT3File(file, flags); }

void MemorycardGT3File::setMetadata(const Metadata &data) {
    m_metadata = data;
}

char *getMcMetadataPtr(char *file) {
    return reinterpret_cast<char *>(&reinterpret_cast<SaveFileLayout *>(file)->metadata);
}

bool MemorycardGT3File::hasMetadata() const {
    return m_ready && m_metadataReady;
}

} // namespace gt2k_menu

extern "C" {

void *rtti_tf_MemorycardGT3File() {
    if (!rtti_ti_MemorycardGT3File[0]) {
        rtti_tf_MemorycardPS2File();
        __rtti_si(rtti_ti_MemorycardGT3File, "Q29gt2k_menu17MemorycardGT3File", rtti_ti_MemorycardPS2File);
    }
    return rtti_ti_MemorycardGT3File;
}

#if GT3_SAVED_GAME_RESUME
void *rtti_tf_MemorycardDeletedFile() {
    if (!rtti_ti_MemorycardDeletedFile[0]) {
        rtti_tf_MemorycardDummyFile();
        __rtti_si(rtti_ti_MemorycardDeletedFile, "Q29gt2k_menu21MemorycardDeletedFile", rtti_ti_MemorycardDummyFile);
    }
    return rtti_ti_MemorycardDeletedFile;
}
#endif

} // extern "C"

namespace gt2k_menu {

#if GT3_SAVED_GAME_RESUME
void destroyDeletedFile(void *file, int flags) { destroyMcFileBase(file, flags); }
#endif
int mcReturnOneA() { return 1; }
int mcGetTitleMaxLen32() { return 32; }

} // namespace gt2k_menu

extern "C" {

void *cloneDummyFile(const char *src) {
    return new EntryCopy<dummyFileVtable>(*reinterpret_cast<const CardFileBase *>(src));
}

void *rtti_tf_MemorycardDummyFile() {
    if (!rtti_ti_MemorycardDummyFile[0]) {
        rtti_tf_MemorycardFile();
        __rtti_si(rtti_ti_MemorycardDummyFile, "Q29gt2k_menu19MemorycardDummyFile", rtti_ti_MemorycardFile);
    }
    return rtti_ti_MemorycardDummyFile;
}

} // extern "C"

namespace gt2k_menu {

#if !GT3_SAVED_GAME_RESUME
void destroyDeletedFile(void *file, int flags) { destroyMcFileBase(file, flags); }
#else
void destroyDummyFile(void *file, int flags) { destroyMcFileBase(file, flags); }
#endif

int mcMarkLoaded(char *file) {
    cardFile(file)->ready = true;
    return 1;
}

int mcGetTitleMaxLen64A() { return 64; }

} // namespace gt2k_menu

extern "C" {

void *cloneDamageFile(const char *src) {
    return new EntryCopy<damageFileVtable>(*reinterpret_cast<const CardFileBase *>(src));
}

void *rtti_tf_MemorycardDamageFile() {
    if (!rtti_ti_MemorycardDamageFile[0]) {
        rtti_tf_MemorycardFile();
        __rtti_si(rtti_ti_MemorycardDamageFile, "Q29gt2k_menu20MemorycardDamageFile", rtti_ti_MemorycardFile);
    }
    return rtti_ti_MemorycardDamageFile;
}

} // extern "C"

namespace gt2k_menu {

#if !GT3_SAVED_GAME_RESUME
void destroyDummyFile(void *file, int flags) { destroyMcFileBase(file, flags); }
#else
void destroyDamageFile(void *file, int flags) { destroyMcFileBase(file, flags); }
#endif

int mcHasIconData(const char *file) {
    return reinterpret_cast<const OtherFileLayout *>(file)->model != 0;
}

int mcGetIconLoaded(const char *file) {
    return reinterpret_cast<const OtherFileLayout *>(file)->iconLoaded;
}

MemorycardOtherPS2File *cloneOtherFile(const MemorycardOtherPS2File *file) {
    return new MemorycardOtherPS2File(*file);
}

} // namespace gt2k_menu

extern "C" void *rtti_tf_MemorycardOtherPS2File() {
    if (!rtti_ti_MemorycardOtherPS2File[0]) {
        rtti_tf_MemorycardPS2File();
        __rtti_si(rtti_ti_MemorycardOtherPS2File, "Q29gt2k_menu22MemorycardOtherPS2File", rtti_ti_MemorycardPS2File);
    }
    return rtti_ti_MemorycardOtherPS2File;
}

namespace gt2k_menu {

void *getMcFileAuxData(char *file) {
    return reinterpret_cast<PS2FileLayout *>(file)->icon.title;
}

} // namespace gt2k_menu

extern "C" void *rtti_tf_MemorycardPS2File() {
    if (!rtti_ti_MemorycardPS2File[0]) {
        rtti_tf_MemorycardFile();
        __rtti_si(rtti_ti_MemorycardPS2File, "Q29gt2k_menu17MemorycardPS2File", rtti_ti_MemorycardFile);
    }
    return rtti_ti_MemorycardPS2File;
}

namespace gt2k_menu {

#if !GT3_SAVED_GAME_RESUME
void destroyDamageFile(void *file, int flags) { destroyMcFileBase(file, flags); }
#else
void destroyPS2File(void *file, int flags) { destroyMcFileBase(file, flags); }
#endif
int mcGetTitleMaxLen64B() { return 64; }

char *mcGetDamageNamePtr(char *file) {
    return reinterpret_cast<PS1FileLayout *>(file)->title;
}

} // namespace gt2k_menu

extern "C" {

void *clonePS1File(const char *src) {
    return new LegacyCopy(*reinterpret_cast<const LegacyCopy *>(src));
}

void *rtti_tf_MemorycardPS1File() {
    if (!rtti_ti_MemorycardPS1File[0]) {
        rtti_tf_MemorycardFile();
        __rtti_si(rtti_ti_MemorycardPS1File, "Q29gt2k_menu17MemorycardPS1File", rtti_ti_MemorycardFile);
    }
    return rtti_ti_MemorycardPS1File;
}

} // extern "C"

namespace gt2k_menu {

#if !GT3_SAVED_GAME_RESUME
void destroyPS2File(void *file, int flags) { destroyMcFileBase(file, flags); }
#else
void destroyPS1File(void *file, int flags) { destroyMcFileBase(file, flags); }
#endif

bool MemorycardFile::retry() {
    return m_retries++ < 5;
}

int mcReturnZeroC() { return 0; }
int mcReturnZeroD() { return 0; }
int mcReturnOneB() { return 1; }

void MemorycardFile::drawIcon(const IconDrawParams *) {}
void MemorycardFile::releaseIcon(int) {}

int mcFileReturnOneA() { return 1; }
int mcFileReturnZeroA() { return 0; }
int mcFileReturnOneB() { return 1; }

int getMcFileField60(const char *file) {
    return cardFile(file)->visible;
}

bool MemorycardFile::hasSpecialIndex() const {
    return m_entry.index == -2;
}

bool isMcFileKeyUnset(const char *file) {
    return entryOf(cardFile(file))->index == -1;
}

int getMcFileField5C(const char *file) {
    return cardFile(file)->ready;
}

bool MemorycardFile::isPending() const {
    return m_status == -3;
}

void MemorycardFile::markPending() {
    m_status = -3;
}

bool MemorycardFile::isUnavailable() const {
    return m_status == -2;
}

void MemorycardFile::markUnavailable() {
    m_status = -2;
}

void MemorycardFile::resetStatus() {
    m_status = -1;
}

int getMcFileField58(const char *file) {
    return cardFile(file)->status;
}

void *getMcFileKeyPtr(char *file) {
    return &cardFile(file)->entry;
}

int getMcFileKey(const char *file) {
    return entryOf(cardFile(file))->index;
}

void MemorycardFile::clearIconLoaded() {}

} // namespace gt2k_menu

extern "C" {

void *rtti_tf_MemorycardFile() {
    if (!rtti_ti_MemorycardFile[0]) {
        rtti_tf_Cell_MemorycardFile();
        __rtti_si(rtti_ti_MemorycardFile, "Q29gt2k_menu14MemorycardFile", rtti_ti_Cell_MemorycardFile);
    }
    return rtti_ti_MemorycardFile;
}

void *rtti_tf_Cell_MemorycardFile() {
    if (!rtti_ti_Cell_MemorycardFile[0]) {
        rtti_base_tf_pCell();
        __rtti_si(rtti_ti_Cell_MemorycardFile, "Q29gt2k_menut4Cell1ZQ29gt2k_menu14MemorycardFile", rtti_base_ti_pCell);
    }
    return rtti_ti_Cell_MemorycardFile;
}

} // extern "C"
