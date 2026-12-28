#ifndef CORE_GARAGE_PARAMETER_DATABASE_H
#define CORE_GARAGE_PARAMETER_DATABASE_H

/* The parameter database: a file of tables, and two files with the strings that its records
   name by index. Each release ships its own copy of the three. */

/* One table, which the retail class DataBlock lies over. Its records are sorted by key. */
struct ParameterTable {
    int magic;
    unsigned short version, flags;
    unsigned short count, stride;
    int reserved;
    char records[1];
};

/* The file of tables. An entry, less the bits of the mask, is an offset past dataOffset. */
struct ParameterFile {
    int magic;
    int version;
    unsigned int dataOffset, offsetMask;
    unsigned int entries[1];
};

/* A file of strings, which the retail class StringsDataBase lies over. The offsets count from
   its start. Each leads to the length of a string in bytes, and the string follows. */
struct ParameterStrings {
    int magic;
    int version;
    unsigned short characterSize, flags;
    int reserved;
    unsigned int offsets[1];
};

/* The three files in memory: the data of the retail class CarDataBase. */
struct ParameterFiles {
    ParameterFile *tables;
    const char *names;
    const char *descriptions;
};

struct RegulationDatabase : ParameterFiles {
    virtual ~RegulationDatabase();
};

extern RegulationDatabase g_regulationDatabase;

int copyDatabaseView(void *view, const RegulationDatabase *database);

extern "C" {
/* The 64-bit key that a record is stored under, folded from a name of any length. */
unsigned long carDatabaseKey(const char *name);

/* Tables take a CarPartTable; see car_part_records.h. */
void *carDatabaseTable(const void *database, int table);
int carDatabaseIndex(const void *database, int table, unsigned long key);
void *findCarDatabaseRecord(const void *database, int table, unsigned long key);

/* The place of a key among a table's records, or -1. */
int findDatabaseKeyIndex(const void *table, unsigned long key);

/* The text of a string, and its length in bytes. */
const char *stringsTableEntryAt(const char *strings, int index);
int stringsTableEntryLength(const char *strings, int index);
}

#endif
