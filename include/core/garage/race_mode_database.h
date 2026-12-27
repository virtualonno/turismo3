#ifndef CORE_GARAGE_RACE_MODE_DATABASE_H
#define CORE_GARAGE_RACE_MODE_DATABASE_H

struct ModeTable {
    unsigned int header[2];
    unsigned short count, stride;
    unsigned int reserved;

    unsigned char *row(int i) {
        unsigned char *record = reinterpret_cast<unsigned char *>(this + 1);
        record += stride * i;
        return record;
    }
};

struct ModeRecord {
    unsigned long key;
    unsigned char id;
    unsigned char reserved[7];
    unsigned long details[32];
};

struct RaceModeDatabase {
    ModeTable *modes, *details;
    ModeRecord *mode;
    unsigned char *detail;

    RaceModeDatabase();
    virtual ~RaceModeDatabase();
    ModeTable *readTable(const char *, void *, int);
    int load();
    void release();
    int selectName(const char *);
    int selectKey(unsigned long);
    int selectId(int);
    int detailCount();
    int selectDetail(int);
};

extern RaceModeDatabase raceModeDatabase;

#endif
