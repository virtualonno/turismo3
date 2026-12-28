#ifndef CORE_GARAGE_CAR_COLOR_DATABASE_H
#define CORE_GARAGE_CAR_COLOR_DATABASE_H

struct CarColorEntry {
    unsigned long carId;
    unsigned int count;
    unsigned int dataOffset;
};

struct CarColorNameEntry {
    unsigned int colorId;
    int localizedOffset;
    int defaultOffset;
    int pad;
};

struct CarColorNameTable {
    int count;
    CarColorNameEntry entries[1];
};

struct CarColorDbHeader {
    unsigned int magic;
    unsigned int version;
    int count;
    int dataOffset;
    int colorTableOffset;
    int dbSize;
    CarColorEntry entries[1];
};

class CarColorDatabase {
public:
    CarColorDbHeader *db;
    const char *sdb;

    CarColorDatabase();
    ~CarColorDatabase();

    void load();
    int loadFromBuffer(void *buf, int size);
    const CarColorEntry *findCarEntry(unsigned long carId) const;
    const CarColorNameEntry *findColorNameEntry(unsigned int colorId) const;
    int getColorCount(unsigned long carId) const;
    unsigned int getColorId(unsigned long carId, int index) const;
    int findColorIndex(unsigned long carId, unsigned int colorId) const;
    const char *getColorName(unsigned int colorId) const;
};

extern CarColorDatabase g_carColorDatabase;

#endif
