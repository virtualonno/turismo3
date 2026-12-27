#ifndef GT3_CORE_MENU_RACE_RECORD_DIALOG_H
#define GT3_CORE_MENU_RACE_RECORD_DIALOG_H

#include "core/system/unit_arena.h"

// The arena a race keeps its course in, lent to a save dialog as working memory.
struct CourseArena {
    void *m_buffer;
    int m_unitSize;
    int m_capacity;
    void *m_freeHead;
    int m_usedCount;
    int m_freeCount;
    const void *m_vtable;

    void *alloc(int index = 0) { return reinterpret_cast<_UnitArenaBase *>(this)->alloc(index); }
    void free(void *ptr) { reinterpret_cast<_UnitArenaBase *>(this)->free(ptr); }
    int capacity() const { return m_capacity; }
};

// Unloads the race's course and hands out the arena that held it.
extern "C" CourseArena *lendCourseArena(void *race);

namespace gt2k_menu {

// What the memory card dialog is opened for. Saving needs working memory from the caller.
enum RecordDialogMode {
    RECORD_DIALOG_PLAY_REPLAY = 12,
    RECORD_DIALOG_SAVE_REPLAY = 16,
    RECORD_DIALOG_LOAD_REPLAY = 17,
    RECORD_DIALOG_SAVE_GHOST = 18,
    RECORD_DIALOG_LOAD_GHOST = 19,
    RECORD_DIALOG_SAVE_SETTING = 22,
    RECORD_DIALOG_LOAD_SETTING = 23,
    RECORD_DIALOG_SAVE_GAME = 25
};

// The parts of a race code that name a saved file.
struct RaceRecordCode {
    const char *prefix;
    int index;
    int category;
};

int runRecordDialog(int mode, unsigned long courseKey, unsigned long carKey, RaceRecordCode *code, void *memory,
                    int capacity, int category, int index, void *selection);

} // namespace gt2k_menu

#endif
