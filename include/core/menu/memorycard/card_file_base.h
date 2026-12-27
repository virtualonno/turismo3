#ifndef GT3_CORE_MENU_MEMORYCARD_CARD_FILE_BASE_H
#define GT3_CORE_MENU_MEMORYCARD_CARD_FILE_BASE_H

#include "core/menu/memorycard/directory_entry.h"
#include "core/menu/memorycard/icon_sys.h"

struct FileEntryBlock { unsigned long words[9]; };

// How the words of an entry are used.
struct FileEntryLayout {
    int index;
    gt2k_menu::CardDirEntry record;
};

// The part every memory card file shares: list links, dispatch table, directory entry and state.
struct CardFileBase {
    CardFileBase *next, *prev;
    char *dispatch;
    int reserved;
    FileEntryBlock entry;
    int status;
    bool ready, visible;
    int retries;

    // A copy keeps the entry and state but never joins the list its source is in.
    CardFileBase(const CardFileBase &other);
};

// What the files add to that part, for the constructors written out as functions.
struct PS1FileLayout {
    unsigned long base[sizeof(CardFileBase) / 8];
    int reserved[2];
    char magic[2];
    unsigned char display, blocks;
    char title[64];
    int titleEnd;
};

struct PS2FileLayout {
    unsigned long base[sizeof(CardFileBase) / 8];
    gt2k_menu::CardIconSys icon;
};

struct OtherFileLayout : PS2FileLayout {            // a save of another game
    int *model;                                     // counts the files that share it
    int iconLoaded;
};

struct SaveFileLayout : PS2FileLayout {             // a save of this one
    struct Metadata {
        unsigned long summary[10];
        int raceCodeEnd, category;
        int variant, flags;
    } metadata;
    int metadataReady;
};

inline CardFileBase *cardFile(void *ptr) { return static_cast<CardFileBase *>(ptr); }
inline const CardFileBase *cardFile(const void *ptr) { return static_cast<const CardFileBase *>(ptr); }
inline FileEntryLayout *entryOf(CardFileBase *file) {
    return reinterpret_cast<FileEntryLayout *>(&file->entry);
}
inline const FileEntryLayout *entryOf(const CardFileBase *file) {
    return reinterpret_cast<const FileEntryLayout *>(&file->entry);
}

struct CardFileListView {
    void *head;
    void *tail;
    char *dispatch;
    void *pool;
};

struct PS1FileView : CardFileBase {
    int titleState[2];
    char magic[2];
    unsigned char display;
    unsigned char blocks;
    char title[92];
    PS1FileView();
};

struct PS2FileView : CardFileBase {
    unsigned char iconSettings[192];
    char title[68];
    char iconNames[3][64];
    PS2FileView();
};

struct OtherPS2FileView : PS2FileView {
    int *iconRef __attribute__((aligned(8)));
    int iconLoaded;
    OtherPS2FileView();
};

struct GT3FileView : PS2FileView {
    unsigned long metadata[12] __attribute__((aligned(8)));
    int metadataReady;
    GT3FileView();
};

#endif
