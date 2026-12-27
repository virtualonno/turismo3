#ifndef GT3_CORE_MENU_MEMORYCARD_DIRECTORY_ENTRY_H
#define GT3_CORE_MENU_MEMORYCARD_DIRECTORY_ENTRY_H

namespace gt2k_menu {

// The card library's time stamp, copied and cleared as one word.
union CardTimestamp {
    unsigned long raw;
    struct Fields {
        unsigned char reserved, second, minute, hour, day, month;
        unsigned short year;
    } fields;
};

// The bits of CardDirEntry::attributes the menu looks at.
enum CardFileAttribute {
    CARD_FILE_COPY_PROTECTED = 1 << 3,
    CARD_FILE_PS1 = 1 << 12
};

// A file in the card's directory, as the library lists it (McDirEntry).
struct CardDirEntry {
    CardTimestamp created, modified;
    unsigned int size;
    unsigned short attributes;
    unsigned short pad_0x16;
    unsigned int pad_0x18;
    char name[32];
    int nameEnd;                // zero, which ends a name of all 32 characters

    void clear() {
        created.raw = 0;
        modified.raw = 0;
        attributes = 0;
    }
    int copyProtected() const { return (attributes >> 3) & 1; }
};

} // namespace gt2k_menu

#endif
