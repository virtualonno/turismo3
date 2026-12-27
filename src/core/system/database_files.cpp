#include "core/system/database_io.h"
#include "core/system/host_file.h"
#include "core/system/iso_directory.h"
#include "core/system/rofs.h"
#include "core/system/unaligned_word.h"
#include <string.h>

static inline int isMounted(const RofsArchive *archive) {
    const unsigned char *p = (const unsigned char *)archive->header;
    if (!p) return 0;
    return p[0] == 'R' && p[1] == 'o' && p[2] == 'F' && p[3] == 'S';
}

int findDatabaseFile(const char *path, DatabaseFileInfo *info, DatabaseIoContext *context) {
    info->flags = 0;
    info->size = 0;
    info->unpackedSize = 0;
    info->sector = 0;
    switch (context->mode) {
    case DATABASE_ARCHIVE:
    case DATABASE_HOST_ARCHIVE: {
        RofsDirRef file = lookupRofsPath((RofsMount *)&context->options, path);
        if (!isMounted(file.archive)) return -1;
        if (file.isDirectory()) {
            info->flags = 2;
        } else {
            info->flags = 1;
            info->size = file.storedSize();
            info->unpackedSize = file.storedSize();
            info->sector = file.sector();
            if (file.isPacked()) {
                info->flags |= 4;
                info->unpackedSize = file.unpackedSize();
            }
        }
        return 0;
    }
    case DATABASE_HOST_FILES: {
        HostFileStatus status;
        char hostPath[256];
        strcpy(hostPath, "host:data/");
        strcat(hostPath, path);
        int result = pdistdStatFile(hostPath, &status);
        if (result >= 0) {
            if (status.mode & 0x20) {
                info->flags = 2;
            } else {
                char packedPath[256];
                info->flags = 1;
                info->unpackedSize = info->size = status.size;
                strcpy(packedPath, hostPath);
                strcat(packedPath, ".gz");
                if (pdistdStatFile(packedPath, &status) >= 0) {
                    info->flags |= 4;
                    info->size = status.size;
                }
            }
        }
        return result;
    }
    case DATABASE_DISC: {
        pdistd::DirectoryEntry *file = pdistd::lookupPath(path);
        if (!file) return -1;
        if (file->flags & 2) {
            info->flags = 2;
        } else {
            info->flags = 1;
            info->size = loadUnalignedWord(&file->size);
            info->unpackedSize = loadUnalignedWord(&file->size);
            info->sector = loadUnalignedWord(&file->sector);
        }
        return 0;
    }
    }
    return -1;
}

/* Finds a file and rewrites path as the device path to read it from. */
int readDatabaseFileAt(const char *path, char *devicePath, int *sector, int *size, DatabaseIoContext *context) {
    DatabaseFileInfo info, archive;
    if (findDatabaseFile(path, &info, context) == -1) return -1;
    *devicePath = 0;
    *sector = info.sector;
    *size = info.size;
    switch (context->mode) {
    case DATABASE_ARCHIVE:
        archive = context->archive;
        *sector += archive.sector;
        break;
    case DATABASE_HOST_ARCHIVE:
        strcpy(devicePath, "host:");
        strcat(devicePath, context->archivePath);
        *sector *= 2048;
        break;
    case DATABASE_HOST_FILES:
        strcpy(devicePath, "host:data/");
        strcat(devicePath, path);
        break;
    }
    return 0;
}

int databaseFileSize(const char *path, int inflated, DatabaseIoContext *context) {
    DatabaseFileInfo info;
    while (findDatabaseFile(path, &info, context) == -1) {}
    if (inflated && (info.flags & 4)) return info.size;
    return info.unpackedSize;
}
