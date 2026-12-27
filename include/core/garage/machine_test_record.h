#ifndef CORE_GARAGE_MACHINE_TEST_RECORD_H
#define CORE_GARAGE_MACHINE_TEST_RECORD_H

struct RecordDriverName {
    char name[32];
};

class CourseRecordTable {
public:
    unsigned int times[12];
    char carCodes[12][16];
    unsigned long carIds[12];
    unsigned int dates[12];
    RecordDriverName driverNames[12];

    void clearEntry(int index);
    void clearAll();
    void clearSpeedEntry(int index);
    void clearSpeedAll();
    int findTimeRank(unsigned int time) const;
    int insertTime(unsigned int time);
    unsigned int getTime(int index) const;
    int findMaxSpeedRank(float speed) const;
    int insertMaxSpeed(float speed);
    float getMaxSpeed(int index) const;
    void insertCarCode(const char *code, int rank);
    const char *getCarCode(int index) const;
    void insertCarId(unsigned long carId, int rank);
    unsigned long getCarId(int index) const;
    void insertDriverName(const char *name, int rank);
    const char *getDriverName(int index) const;
    void insertDate(int rank);
    unsigned int getDate(int index) const;
    void eraseEntry(int rank, int isMaxSpeed);
    static int serializedSize();
    const void *load(const void *src, int = 0);
    void *save(void *dst) const;
};

class MachineTestRecordSet {
public:
    CourseRecordTable tables[3];

    MachineTestRecordSet();
    void clearAll();
    CourseRecordTable *getTable(int mode);
    int findTimeRank(int mode, unsigned int time);
    int insertTime(int mode, unsigned int time);
    unsigned int getTime(int mode, int index);
    int findMaxSpeedRank(int mode, float speed);
    int insertMaxSpeed(int mode, float speed);
    float getMaxSpeed(int mode, int index);
    void insertCarCode(int mode, const char *code, int rank);
    const char *getCarCode(int mode, int index);
    void insertCarId(int mode, unsigned long carId, int rank);
    unsigned long getCarId(int mode, int index);
    void insertDriverName(int mode, const char *name, int rank);
    const char *getDriverName(int mode, int index);
    unsigned int getDate(int mode, int index);
    void eraseEntry(int mode, int rank);
    static int serializedSize();
    const void *load(const void *src);
    void *save(void *dst) const;
};

#endif
