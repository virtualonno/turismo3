#include "core/system/iso_directory.h"

namespace pdistd {

SectorCache sectorCache = { 0 };
// Prefix sector immediately precedes directoryBuffer so sector-crossing directory copies stay in-bounds.
unsigned char directoryPrefixBuffer[SectorSize] __attribute__((aligned(64))) = { 0 };
unsigned char directoryBuffer[SectorSize] __attribute__((aligned(64))) = { 0 };

} // namespace pdistd

void setArchiveWorkspace(void *buffer, int bytes) {
    using namespace pdistd;
    sectorCache.count = 0;
    sectorCache.capacity = (bytes - 64) / (sizeof(SectorEntry) + SectorSize);
    sectorCache.entries = (SectorEntry *)buffer;
    int start = (int)(sectorCache.entries + sectorCache.capacity);
    sectorCache.sectors = (unsigned char *)((start + 63) & -64);
}

namespace pdistd {

void clearSectorCache() {
    sectorCache.count = 0;
}

unsigned char *readSector(unsigned int sector, int mode) {
    SectorCache *cache = &sectorCache;
    SectorEntry *entries = cache->entries;
    SectorEntry *entry;
    int high = cache->count, low = 0;
    int mid;
    int victim;
    int index;
    while (low < high) {
        mid = (low + high) >> 1;
        entry = &entries[mid];
        if (sector == entry->sector) {
            entry->stamp = cache->clock++;
            return entry->data;
        }
        if (sector < entry->sector) high = mid;
        else low = mid + 1;
    }

    SectorEntry fresh;
    fresh.sector = sector;
    fresh.stamp = cache->clock++;
    high = cache->count;
    mid = cache->capacity;
    if (mid != high) {
        fresh.data = cache->sectors + high * SectorSize;
    } else {
        unsigned oldest = 0;
        victim = 0;
        for (index = 0; index < high; ++index) {
            unsigned age = cache->clock - entries[index].stamp;
            if (age > oldest) {
                oldest = age;
                victim = index;
                fresh.data = entries[index].data;
            }
        }
        --high;
        for (; victim < high - 1; ++victim)
            entries[victim] = entries[victim + 1];
    }
    for (index = 0; index < high; ++index)
        if (fresh.sector < entries[index].sector) break;
    entry = &entries[index];
    for (victim = high - 1; victim > index; --victim)
        entries[victim] = entries[victim - 1];
    *entry = fresh;
    cache->count = ++high;
    if (!pdicdvd::readSync(entry->data, sector, SectorSize, mode)) {
        entry->sector = -1;
        entry->stamp = cache->clock + 1;
        return 0;
    }
    return entry->data;
}

} // namespace pdistd
