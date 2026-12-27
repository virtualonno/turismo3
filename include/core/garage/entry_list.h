#ifndef CORE_GARAGE_ENTRY_LIST_H
#define CORE_GARAGE_ENTRY_LIST_H

/* A championship put aside between two races: who drives it, the round it has reached, and the
   car and points of every competitor. */
struct EntryList {
    struct Entry {
        unsigned char equipment[488];   // a CarEquipmentState
        int points;
        int reserved;
    };

    int active;
    char profile[64];
    char series[32], round[32];
    int current, limit;
    int reserved;
    Entry entries[8];

    void setName(const char *);
    void setValue(int, int);
    Entry *entry(int);
};

struct SavedGrid : EntryList {};

#endif
