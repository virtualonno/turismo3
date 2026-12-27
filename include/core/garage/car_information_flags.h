#ifndef CORE_GARAGE_CAR_INFORMATION_FLAGS_H
#define CORE_GARAGE_CAR_INFORMATION_FLAGS_H

#include "core/race/race_entry.h"

struct GarageCarInfo;
void resetCarInfo(GarageCarInfo *car);
int carInfoPackedSize();

/* The parts a car can take: what each costs and which it has. */
struct CarParts : EntryCarSpec {
    int category(int index) const;
    int lookup(int category, unsigned long partId) const;
    int lookup(int index) const;
    int hasPart(int index) const;
};

struct CarInformationFlags {
    void set(int bit);
    void clear(int bit);
    int test(int bit) const;
    int isAvailable(int partId) const;
    int getPrice(int partId) const;
    void fitPart(int partId);
    void collectFlags();
    int load(unsigned long key);
    const unsigned char *read(const unsigned char *src);
    unsigned char *write(unsigned char *dst) const;
    void copyEquipment(const CarInformationFlags &src);
    CarInformationFlags &operator=(const CarInformationFlags &src);
};

#endif
