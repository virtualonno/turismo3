#ifndef CORE_RACE_DATED_ENTRY_H
#define CORE_RACE_DATED_ENTRY_H

struct EntryDate {
    unsigned long reserved : 8;
    unsigned long second : 8;
    unsigned long minute : 8;
    unsigned long hour : 8;
    unsigned long day : 8;
    unsigned long month : 8;
    unsigned long year : 16;
};

// A race entry as saved with its replay: the record time, the player's
// comment and the date it was driven.
struct DatedEntry {
    unsigned char state[4596];
    int time;
    unsigned char record[0x2124 - 4600];
    char comment[20];
    EntryDate date;
};

void stampRaceEntry(DatedEntry *entry, const EntryDate *source);

#endif
