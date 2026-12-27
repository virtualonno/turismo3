#include "ee_hw.h"
#include "gt3/compiler.h"
#include "core/system/database_io.h"
#include "core/system/host_file.h"
#include "core/system/rofs.h"
#include "core/system/unaligned_word.h"
#include "core/system/iso_directory.h"
#include "core/system/pdistd_heap.h"
#include <string.h>

extern "C" int disableInterrupts();
namespace pdistd { int printf(const char *, ...); }
int hostFileSize(const char *name);

void releaseArchiveBuffer(DatabaseIoContext *context);
unsigned readArchiveWordAt(unsigned int param_0, unsigned int param_1);
void setDuration20(int *p);
int hasRoFSHeader(const unsigned char **header);

DatabaseIoContext *DatabaseIoContext::head = 0;

static inline RofsArchive *mountedArchive(DatabaseIoContext *context) {
    return (RofsArchive *)&context->options;
}

static inline unsigned directorySize(DatabaseIoContext *context) {
    if (!mountedArchive(context)->header) return 0;
    return readArchiveWordAt((unsigned)mountedArchive(context), 8);
}

static inline void mountArchive(DatabaseIoContext *context) {
    mountedArchive(context)->header = (RofsHeader *)context->buffer;
    if (!hasRoFSHeader((const unsigned char **)mountedArchive(context))) mountedArchive(context)->decrypt();
    setDuration20((int *)mountedArchive(context));
}

DatabaseIoContext *findDatabaseIoContext(const char *archivePath) {
    int enabled = disableInterrupts();
    DatabaseIoContext *context = DatabaseIoContext::head;
    while (context && strcmp(context->archivePath, archivePath)) context = context->next;
    if (enabled) ee_ei();
    return context;
}

DatabaseIoContext::DatabaseIoContext() {
    int enabled = disableInterrupts();
    previous = 0;
    next = head;
    head = this;
    if (enabled) ee_ei();
    buffer = 0;
}

DatabaseIoContext::~DatabaseIoContext() {
    releaseArchiveBuffer(this);
    int enabled = disableInterrupts();
    if (previous) previous->next = next;
    else head = next;
    if (next) next->previous = previous;
    if (enabled) ee_ei();
}

void openArchiveContext(DatabaseIoContext *context, DatabaseSource mode, const char *path, unsigned sectors) {
    char storage[127];
    unsigned *header = (unsigned *)(((int)storage + 63) & -64);
    context->mode = mode;
    context->archivePath = path;
    switch (mode) {
    case DATABASE_ARCHIVE: {
        pdistd::DirectoryEntry *file;
        do file = pdistd::lookupPath(path); while (!file);
        context->archive.flags = 1;
        context->archive.size = loadUnalignedWord(&file->size);
        context->archive.unpackedSize = loadUnalignedWord(&file->size);
        context->archive.sector = loadUnalignedWord(&file->sector);
        if (!sectors) {
            pdicdvd::readSync(header, context->archive.sector, 64, 1);
            sectors = (header[3] + header[4] + 2047) >> 11;
        }
        unsigned size = sectors << 11;
        context->buffer = pdistd::memalign(64, size);
        pdicdvd::readSync(context->buffer, context->archive.sector, size, 1);
        mountArchive(context);
        break;
    }
    case DATABASE_HOST_ARCHIVE: {
        context->archive.flags = 1;
        context->archive.unpackedSize = context->archive.size = hostFileSize(path);
        context->archive.sector = 0;
        if (!sectors) {
            readHostFile(context->archivePath, header, 0, 64);
            sectors = (header[3] + header[4] + 2047) >> 11;
        }
        unsigned size = sectors << 11;
        context->buffer = pdistd::memalign(64, size);
        readHostFile(context->archivePath, context->buffer, 0, size);
        if (directorySize(context) >= size)
            pdistd::printf("  FSO buffer overflow. (%d >= %d)\n", directorySize(context), size);
        mountArchive(context);
        break;
    }
    }
}

void releaseArchiveBuffer(DatabaseIoContext *context) {
    if (context->buffer) {
        pdistd::free(context->buffer);
        context->buffer = 0;
    }
}

unsigned readArchiveWordAt(unsigned int param_0, unsigned int param_1) {
    return *(unsigned int *)(*(unsigned char * *)(unsigned char *)(unsigned int)param_0 + param_1);
}

void setDuration20(int *p) {
    p[1] = 20;
}

int hasRoFSHeader(const unsigned char **header) {
    const unsigned char *p = *header;
    if (!p)
        return 0;
    return p[0] == 'R' && p[1] == 'o' && p[2] == 'F' && p[3] == 'S';
}
