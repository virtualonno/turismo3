#ifndef GT3_CORE_MENU_MEMORYCARD_MANAGER_TABLES_H
#define GT3_CORE_MENU_MEMORYCARD_MANAGER_TABLES_H

#include "gt3/edition.h"

#include "core/system/virtual_slot.h"

// Virtual tables of the objects that list the files of a card, for the units that build and
// destroy them field by field. The three managers share the order of MemorycardFileManagerBase.
extern "C" {
extern const VirtualSlot fileManagerBaseDispatch[] __asm__("pageTable");
extern const VirtualSlot demoFileManagerDispatch[] __asm__("pageType");
extern const VirtualSlot managerDispatch[];
#if GT3_SAVED_GAME_RESUME
extern const VirtualSlot deletedFileDispatch[];
#define MANAGER_DIRECTORY_SLOTS VIRTUAL_SLOT(buildDirectory), VIRTUAL_SLOT(updateDirectory)
#else
#define MANAGER_DIRECTORY_SLOTS VIRTUAL_SLOT(buildDirectory)
#endif

// The defaults MemorycardFileManagerBase defines inline, for a card with nothing to scan. Each
// release holds them under its own names, and the first one cannot rescan a directory.
#if !GT3_SAVED_GAME_RESUME
void base_port() __asm__("fileManagerBasePortJp__Fv");
void base_isPS2Card() __asm__("fileManagerBaseCardReady__9gt2k_menuv");
void base_status() __asm__("fileManagerBaseStatus__Fv");
void base_phase() __asm__("fileManagerBaseIdleState__9gt2k_menuv");
void base_result() __asm__("fileManagerBaseResult__Fv");
void base_resetScan() __asm__("fileManagerBaseResetDirectoryJp");
void base_requestIdle() __asm__("fileManagerBaseRequestIdleJp");
void base_buildDirectory() __asm__("fileManagerBaseDirectoryReady__9gt2k_menuv");
void base_clearResult() __asm__("fileManagerBaseClearResultJp");
void base_pollResult() __asm__("fileManagerBasePollResult__9gt2k_menuv");
void base_setPendingStart() __asm__("fileManagerBaseSetPendingStartJp");
void base_setPendingEnd() __asm__("fileManagerBaseSetPendingEndJp");
void base_setPendingIndex() __asm__("fileManagerBaseSetPendingIndexJp");
void base_setFirstKey() __asm__("fileManagerBaseSetFirstKeyJp");
void base_setSecondKey() __asm__("fileManagerBaseSetSecondKeyJp");
void base_setCategory() __asm__("fileManagerBaseSetCategoryJp");
void base_setVariant() __asm__("fileManagerBaseSetVariantJp");
void base_openBuffer() __asm__("fileManagerBaseActivateDirectoryJp");
void base_closeBuffer() __asm__("fileManagerBaseFlushIfDirtyJp");
void base_buffer() __asm__("fileManagerBaseBuffer__9gt2k_menuv");
void base_pollScan() __asm__("fileManagerBasePollScan__9gt2k_menuv");
void base_pollIdle() __asm__("fileManagerBasePollIdle__9gt2k_menuv");
void base_refresh() __asm__("fileManagerBaseReleaseIconsJp");
void base_setScanMode() __asm__("fileManagerBaseSetScanModeJp");
void base_filterFiles() __asm__("fileManagerBaseChangeSearchJp");
void base_setType() __asm__("fileManagerBaseSetTypeJp");
#else
void base_port() __asm__("fileManagerBasePort__Fv");
void base_isPS2Card() __asm__("fileManagerBaseIsPS2Card__9gt2k_menuv");
void base_status() __asm__("fileManagerBaseCardReady__9gt2k_menuv");
void base_phase() __asm__("fileManagerBaseScanPhase__9gt2k_menuv");
void base_result() __asm__("fileManagerBaseIdleState__9gt2k_menuv");
void base_resetScan() __asm__("fileManagerBaseResetDirectory");
void base_requestIdle() __asm__("fileManagerBaseRequestIdle");
void base_buildDirectory() __asm__("fileManagerBaseBuildDirectory__9gt2k_menuv");
void base_updateDirectory() __asm__("fileManagerBaseDirectoryReady__9gt2k_menuv");
void base_clearResult() __asm__("fileManagerBaseClearResult");
void base_pollResult() __asm__("fileManagerBasePollResult__9gt2k_menuv");
void base_setPendingStart() __asm__("fileManagerBaseSetPendingStart");
void base_setPendingEnd() __asm__("fileManagerBaseSetPendingEnd");
void base_setPendingIndex() __asm__("fileManagerBaseSetPendingIndex");
void base_setFirstKey() __asm__("fileManagerBaseSetFirstKey");
void base_setSecondKey() __asm__("fileManagerBaseSetSecondKey");
void base_setCategory() __asm__("fileManagerBaseSetCategory");
void base_setVariant() __asm__("fileManagerBaseSetVariant");
void base_openBuffer() __asm__("fileManagerBaseActivateDirectory");
void base_closeBuffer() __asm__("fileManagerBaseFlushIfDirty");
void base_buffer() __asm__("fileManagerBaseBuffer__9gt2k_menuv");
void base_pollScan() __asm__("fileManagerBasePollScan__9gt2k_menuv");
void base_pollIdle() __asm__("fileManagerBasePollIdle__9gt2k_menuv");
void base_refresh() __asm__("fileManagerBaseReleaseIcons");
void base_setScanMode() __asm__("fileManagerBaseSetScanMode");
void base_filterFiles() __asm__("fileManagerBaseChangeSearch");
void base_setType() __asm__("fileManagerBaseSetType");
#endif
void base_pageSize() __asm__("getMaxSlots__CQ29gt2k_menu26MemorycardFileManagerState");
void base_pureVirtual() __asm__("__pure_virtual");
void base_baseType() __asm__("__tfQ29gt2k_menu25MemorycardFileManagerBase");
}

#define BASE_VIRTUAL_SLOT(name) { 0, 0, base_##name }
#if GT3_SAVED_GAME_RESUME
#define BASE_MANAGER_DIRECTORY_SLOTS BASE_VIRTUAL_SLOT(buildDirectory), BASE_VIRTUAL_SLOT(updateDirectory)
#else
#define BASE_MANAGER_DIRECTORY_SLOTS BASE_VIRTUAL_SLOT(buildDirectory)
#endif

#endif
