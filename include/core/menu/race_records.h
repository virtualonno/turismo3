#ifndef GT3_CORE_MENU_RACE_RECORDS_H
#define GT3_CORE_MENU_RACE_RECORDS_H

struct RaceEntryList;
struct RaceListData;

/* The distance and wear a car carries between the garage and a race. */
struct RaceSnapshotBlock {
    int words[8];
};

/* A garage car as a race borrows it. */
struct RaceRecordHolder {
    unsigned char car[0x204];
    RaceSnapshotBlock block;

    void storeToEntry(RaceEntryList *list, int index) const;
    int loadFromEntry(RaceEntryList *list, int index);
};

/* A race, by the list of its entries in running order. */
struct RaceListOwner {
    unsigned char reserved[0x18];
    RaceListData *data;

    int findIndex(int key) const;
};

#endif
