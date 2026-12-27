#include "core/system/rofs.h"

struct RofsHeader {
    unsigned char magic[4];
    int pad04;
    int pad08;
    unsigned int dataOffset;
    unsigned int dataSize;
};

struct RofsDirectory {
    unsigned char **image;
    unsigned offset;

    unsigned *table() const { return (unsigned *)(offset + (unsigned)*image); }
    const char *name(unsigned index) const {
        unsigned record = ((unsigned *)(index * 4 + offset + (unsigned)*image))[3];
        unsigned key = *(unsigned *)(*image + record);
        return (const char *)(*image + (key & 0xffffff));
    }
};

RofsMount RofsMount::unmounted;

RofsDirRef resolveRofsPath(const RofsDirRef *dir, const char *path);
int rofsCompareRange(const unsigned char *begin, const unsigned char *end, const char *name);
int findRofsEntry(const RofsDirectory *dir, const unsigned char *start, const unsigned char *end);

// The directory words after the header are the parent offset (zero at root)
// and the offsets of the sorted child records.
static inline RofsDirRef parentDir(const RofsDirRef *dir) {
    unsigned parent = ((unsigned *)(dir->offset + (unsigned)dir->archive->header))[2];
    if (!parent) return RofsDirRef(dir->archive, dir->offset);
    return RofsDirRef(dir->archive, parent);
}

static inline RofsDirRef childDir(const RofsDirRef *dir, int index) {
    return RofsDirRef(dir->archive, ((unsigned *)(4 * index + dir->offset + (unsigned)dir->archive->header))[3]);
}

void RofsArchive::decrypt() {
    unsigned char *magic = (unsigned char *)header;
    if (magic[0] != 0xad || magic[1] != 0x90 ||
        magic[2] != 0xb9 || magic[3] != 0xac) {
        return;
    }
    RofsHeader *hdr = header;
    unsigned char *ptr = (unsigned char *)hdr + hdr->dataOffset;
    unsigned char *end = ptr + hdr->dataSize;
    while (ptr < end) {
        *ptr = ~(*ptr);
        ptr++;
    }
    header->magic[0] = 'R';
    header->magic[1] = 'o';
    header->magic[2] = 'F';
    header->magic[3] = 'S';
}

RofsDirRef::RofsDirRef(RofsArchive *arc) : archive(arc), offset(20) {
}

RofsDirRef lookupRofsPath(RofsMount *archive, const char *path) {
    if (*path == '/') {
        RofsDirRef root(archive);
        return resolveRofsPath(&root, path + 1);
    }
    RofsDirRef current(archive, archive->currentDirectory);
    return resolveRofsPath(&current, path);
}

RofsDirRef resolveRofsPath(const RofsDirRef *dir, const char *path) {
    const char *start = path;
    if (*path == '/') {
        RofsDirRef root(dir->archive);
        return resolveRofsPath(&root, path + 1);
    }
    const char *end = path;
    while (*end && *end != '/') ++end;
    if (end - path == 2 && start[0] == '.' && start[1] == '.') {
        if (!*end) return parentDir(dir);
        RofsDirRef parent = parentDir(dir);
        return resolveRofsPath(&parent, end + 1);
    }
    int index = findRofsEntry((const RofsDirectory *)dir, (const unsigned char *)start,
                              (const unsigned char *)end);
    if (index < 0) return RofsDirRef(&RofsMount::unmounted, 0);
    if (!*end) return childDir(dir, index);
    RofsDirRef child = childDir(dir, index);
    return resolveRofsPath(&child, end + 1);
}

int rofsCompareRange(const unsigned char *begin, const unsigned char *end, const char *name) {
    while (begin != end) {
        char ch = *name;
        if (ch == 0)
            return 1;
        int diff = *begin - (ch & 0xff);
        if (diff != 0)
            return diff;
        begin++;
        name++;
    }
    return *name == 0 ? 0 : -1;
}

int findRofsEntry(const RofsDirectory *dir, const unsigned char *start, const unsigned char *end) {
    unsigned low = 0, high = dir->table()[1] - 2;
    while (high - low >= 8) {
        unsigned mid = (high + low) / 2;
        int order = rofsCompareRange(start, end, dir->name(mid));
        if (!order)
            return mid;
        if (order < 0)
            high = mid;
        else
            low = mid;
    }
    for (; low <= high; ++low)
        if (!rofsCompareRange(start, end, dir->name(low)))
            return low;
    return -1;
}

extern "C" void coreEmptyHookSixteen(void) {
}
