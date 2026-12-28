#include <string.h>
#include "core/system/iso_directory.h"
#include "core/system/pdistd_print_format.h"
#include "core/system/unaligned_word.h"

namespace pdistd {

DirectoryEntry rootEntry __attribute__((section(".bss")));
VolumeStamp volumeStamp __attribute__((section(".sbss")));

unsigned int sectorChecksum(const unsigned char *sector) {
    unsigned int sum = 0;
    for (int i = 0; i < 2048; ++i)
        sum += sector[i] * (i + 1);
    return sum;
}

const char *skipSeparators(const char *path) {
    while (*path == '/' || *path == '\\')
        ++path;
    return path;
}

const char *componentEnd(const char *path) {
    path = skipSeparators(path);
    while (*path && *path != '/' && *path != '\\') ++path;
    return path;
}

struct PrimaryVolumeDescriptor {
    unsigned char type;
    char identifier[5];
    unsigned char headerFields[150];
    DirectoryEntry rootDirectory;
} __attribute__((packed));

int readVolume() {
    for (unsigned sector = 16; ; ++sector) {
        unsigned char *descriptor = readSector(sector, 0);
        if (!descriptor || strncmp((char *)descriptor + 1, "CD001", 5)) return 0;
        switch (descriptor[0]) {
        case 0:
        case 2:
        case 3:
            break;
        case 1:
            if (0) {
                pdistd::printf("creation    ");
                pdistd::printf("modification");
                pdistd::printf("expiration  ");
                pdistd::printf("effective   ");
            }
            rootEntry = reinterpret_cast<const PrimaryVolumeDescriptor *>(descriptor)->rootDirectory;
            volumeStamp.sector = sector;
            volumeStamp.checksum = sectorChecksum(descriptor);
            // The CDVD clock RPC carries both words of the volume stamp.
            pdicdvd::setClock((const CdClock *)&volumeStamp);
            return 1;
        case 255:
            return 0;
        default:
            return 0;
        }
    }
}

DirectoryEntry *findEntry(const char *name, unsigned sector) {
    int size = SectorSize;
    unsigned char *base = directoryBuffer;
    unsigned char *end = base + size;
    unsigned char *cursor = base;
    name = skipSeparators(name);
    for (;;) {
        void *src = readSector(sector, 1);
        memcpy(base, src, size);
        unsigned char *last = cursor;
        while (cursor < end) {
            DirectoryEntry *entry = (DirectoryEntry *)cursor;
            if (!strcasecmp(name, entry->name)) return entry;
            if (!entry->length) return 0;
            last = cursor;
            cursor += entry->length;
        }
        // Preserve the signed difference used by the original at a sector crossing.
        int bytes = last - end;
        cursor = base - bytes;
        memcpy(cursor, last, bytes);
        ++sector;
    }
}

DirectoryEntry *lookupPath(const char *path) {
    char name[260]; // Leaves room for the ";1" file version suffix.
    if (readVolume()) {
        unsigned int sector = loadUnalignedWord(&rootEntry.sector);
        for (;;) {
            const char *end = componentEnd(path);
            bool directory = *end != 0;
            int length = end - path;
            strncpy(name, path, length);
            name[length] = 0;
            if (!directory) strcat(name, ";1");
            DirectoryEntry *entry = findEntry(name, sector);
            if (!entry) break;
            if (!directory) return entry;
            if (!(entry->flags & 2)) break;
            path = end;
            sector = loadUnalignedWord(&entry->sector);
        }
    } else {
        clearSectorCache();
    }
    pdicdvd::stop();
    return 0;
}

int findExtent(const char *path, FileExtent *extent) {
    extent->sector = 0;
    extent->size = 0;
    DirectoryEntry *entry = lookupPath(path);
    if (!entry) return 0;
    extent->sector = loadUnalignedWord(&entry->sector);
    extent->size = loadUnalignedWord(&entry->size);
    return 1;
}

} // namespace pdistd
