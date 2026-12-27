#ifndef CORE_SYSTEM_ISO_DIRECTORY_H
#define CORE_SYSTEM_ISO_DIRECTORY_H

#include "core/system/pdi_cdvd_rpc.h"

void setArchiveWorkspace(void *buffer, int bytes);

namespace pdistd {

enum { SectorSize = 2048 };

struct SectorEntry {
    unsigned int stamp, sector;
    unsigned char *data;
};

struct SectorCache {
    int capacity, count;
    unsigned int clock;
    SectorEntry *entries;
    unsigned char *sectors;
};

struct FileExtent {
    unsigned int sector, size;
};

// The little-endian extent and byte count each precede a big-endian copy.
struct DirectoryEntry {
    unsigned char length, attributes;
    unsigned int sector, sectorBE;
    unsigned int size, sizeBE;
    unsigned char date[7], flags;
    unsigned char unitSize, gapSize;
    unsigned short volume, volumeBE;
    unsigned char nameLength;
    char name[1];
} __attribute__((packed));

struct VolumeStamp {
    unsigned int sector, checksum;
};

extern SectorCache sectorCache;
extern DirectoryEntry rootEntry;
extern VolumeStamp volumeStamp;
extern unsigned char directoryBuffer[SectorSize];

void clearSectorCache();
unsigned char *readSector(unsigned int sector, int mode);
unsigned int sectorChecksum(const unsigned char *sector);
const char *skipSeparators(const char *path);
const char *componentEnd(const char *path);
int readVolume();
DirectoryEntry *findEntry(const char *name, unsigned int sector);
DirectoryEntry *lookupPath(const char *path);
int findExtent(const char *path, FileExtent *extent);

} // namespace pdistd

#endif
