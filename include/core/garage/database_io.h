#ifndef CORE_GARAGE_DATABASE_IO_H
#define CORE_GARAGE_DATABASE_IO_H

/* Database files pair a binary table with an indexed string table (.sdb). */

extern "C" {
const char *stringsTableEntryAt(const char *strTable, int index);
}

#endif
