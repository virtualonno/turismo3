#include "core/garage/entry_list.h"
#include "core/garage/record_entry_array.h"
#include <string.h>

namespace ee {
extern "C" void *memcpy(void *, const void *, unsigned);
}

struct CarEquipmentState;
CarEquipmentState *copyEquipment(CarEquipmentState *dest, const CarEquipmentState *src);

struct SavedEquipment;
unsigned char *writeSavedEquipment(const SavedEquipment *equipment, unsigned char *dest);
const unsigned char *readSavedEquipment(SavedEquipment *equipment, const unsigned char *src);

unsigned int resetEntryList(unsigned int championship);

RecordEntryArray::RecordEntryArray() {
    resetEntryList((unsigned int)this);
}

unsigned int resetEntryList(unsigned int championship) {
    EntryList *list = (EntryList *)championship;
    list->active = 0;
    list->profile[0] = 0;
    list->series[0] = 0;
    list->round[0] = 0;
    list->current = 0;
    list->limit = 0;
    int *points = &list->entries[7].points;
    int i = 7;
    do {
        *points = 0;
        i--;
        points -= sizeof(EntryList::Entry) / sizeof(int);
    } while (i >= 0);
    return (unsigned int)points;
}

void EntryList::setName(const char *name) {
    strcpy(profile, name);
}

void setEntryListSeries(unsigned int championship, const char *series) {
    strcpy(((EntryList *)championship)->series, series);
}

void setEntryListRound(unsigned int championship, const char *round) {
    strcpy(((EntryList *)championship)->round, round);
}

void setEntryListCurrent(unsigned int championship, unsigned int current) {
    ((EntryList *)championship)->current = current;
}

void setRosterWord136(unsigned int championship, unsigned int limit) {
    ((EntryList *)championship)->limit = limit;
}

void setEntryEquipment(EntryList *list, const CarEquipmentState *equipment, int index) {
    copyEquipment((CarEquipmentState *)list->entries[index].equipment, equipment);
}

void EntryList::setValue(int points, int index) {
    entries[index].points = points;
}

const char *entryListProfile(unsigned int championship) {
    return ((EntryList *)championship)->profile;
}

const char *entryListSeries(unsigned int championship) {
    return ((EntryList *)championship)->series;
}

const char *entryListRound(unsigned int championship) {
    return ((EntryList *)championship)->round;
}

int entryListCurrent(unsigned int championship) {
    return ((EntryList *)championship)->current;
}

int entryListLimit(unsigned int championship) {
    return ((EntryList *)championship)->limit;
}

EntryList::Entry *EntryList::entry(int index) {
    return &entries[index];
}

int entryListEntryPoints(unsigned int championship, unsigned int index) {
    return ((EntryList *)championship)->entries[index].points;
}

int entryListPackedSize(void) {
    return 3884;
}

const unsigned char *readSavedGrid(SavedGrid *grid, const unsigned char *src) {
    ee::memcpy(grid, src, 140);
    const unsigned char *end;
    src += 140;
    for (int i = 0; i < 8; ++i) {
        src = readSavedEquipment((SavedEquipment *)grid->entries[i].equipment, src);
        ee::memcpy(&grid->entries[i].points, src, 4);
        end = src + 4;
        src = end;
    }
    return end;
}

unsigned char *writeSavedGrid(const SavedGrid *grid, unsigned char *dest) {
    ee::memcpy(dest, grid, 140);
    unsigned char *end;
    dest += 140;
    for (int i = 0; i < 8; ++i) {
        dest = writeSavedEquipment((const SavedEquipment *)grid->entries[i].equipment, dest);
        ee::memcpy(dest, &grid->entries[i].points, 4);
        end = dest + 4;
        dest = end;
    }
    return end;
}
