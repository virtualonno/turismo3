#ifndef GT3_CORE_MENU_MEMORYCARD_OPERATION_PAGE_H
#define GT3_CORE_MENU_MEMORYCARD_OPERATION_PAGE_H

#include "gt3/edition.h"

#include "core/menu/control_base.h"
#include "core/menu/memorycard/control.h"
#include "core/menu/memorycard/demo_file_manager.h"
#include "core/menu/page_manager.h"
#include "core/menu/records_navigation.h"
#include "core/menu/race_record_dialog.h"
#include "core/menu/render_base.h"

namespace gt2k_menu {

struct MemorycardSlotMenu {
    unsigned char fields[24];
    void open(MemorycardControl *, bool);
    void update(MemorycardControl *);
};

struct CardOperationPage : ControlBase {
    RenderBase render;
    RecordsNavigation navigation;
    MemorycardDemoFileManager demos;
    struct ManagerSlot {
#if !GT3_SAVED_GAME_RESUME
        unsigned char directory[0x17b80];
#else
        unsigned char directory[0x17be8];
#endif
        MemorycardFileManager *manager() { return reinterpret_cast<MemorycardFileManager *>(directory); }
    } __attribute__((aligned(8))) storage[2];
    MemorycardFileManagerBase *managers[2];
    MemorycardSlots slots;
    MemorycardSlotMenu menu;
    int operation, state, result, paused;
    MemorycardGT3File *sourceFile;
    void *data;
    int dataSize;
    MemorycardGT3File::Metadata metadata;
    int option;
    unsigned char progress[4];
    long firstKey, secondKey;
    int category, variant;
    RaceRecordCode *record;
    unsigned char view[0x77c - 0x74c];
    char comment[64];

    CardOperationPage();
    void initialize(int, long, long, int, int, int);
    void runFileOperation(int mode);
    void runSlotMenu(int mode);
    int execute(int mode, long key, long otherKey, int type, int category, int variant, int flags);
    virtual void onUpdate();
};

} // namespace gt2k_menu
#endif
