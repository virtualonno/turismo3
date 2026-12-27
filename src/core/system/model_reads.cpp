#include "ee_hw.h"
#include "core/system/database_io.h"
#include "core/system/sound_instrument.h"
#include <string.h>

extern "C" int disableInterrupts();
#define enableInterrupts() ee_ei()
typedef void (*ModelLoadCallback)(void *context, void *data);
/* One queued read; the list is kept in disc order. */
struct ModelRead {
    ModelRead *next;
    int kind, sector;
    const char *path;
    void *buffer;
    int size;
    ModelLoadCallback callback;
    void *context;
};
ModelRead modelReads[32] __attribute__((section(".bss"), aligned(8)));
volatile int modelReadCount = 0;
ModelRead *volatile firstModelRead = 0;
extern "C" void *readInstrumentFile(const char *path, unsigned sampleAddress, void *memory, int capacity);

extern "C" void queueModelRead(const char *path, void *buffer, int size, ModelLoadCallback callback,
                    void *context, int kind) {
    DatabaseFileInfo info;
    int enabled = disableInterrupts();
    ModelRead *read = &modelReads[modelReadCount++];
    if (enabled) enableInterrupts();
    while (findDatabaseFile(path, &info, &databaseIoContext) == -1) {}
    read->kind = kind;
    read->path = path;
    read->buffer = buffer;
    read->size = size;
    read->callback = callback;
    read->context = context;
    read->sector = info.sector;
    enabled = disableInterrupts();
    ModelRead *previous = 0;
    ModelRead *next = firstModelRead;
    while (next) {
        if (read->sector < next->sector) break;
        previous = next;
        next = next->next;
    }
    read->next = next;
    if (previous) previous->next = read;
    else firstModelRead = read;
    if (enabled) enableInterrupts();
}

static inline ModelRead *takeModelRead() {
    int enabled = disableInterrupts();
    ModelRead *read = firstModelRead;
    if (read) {
        firstModelRead = read->next;
        --modelReadCount;
    }
    if (enabled) enableInterrupts();
    return read;
}
void processModelReads() {
    ModelRead *read;
    while ((read = takeModelRead()) != 0) {
        void *data = 0;
        switch (read->kind) {
        case 0:
            data = readDatabaseFile(read->path, read->buffer, read->size, 1, &databaseIoContext);
            break;
        case 1:
            data = readInstrumentFile(read->path, ((GTSOUNDINSTRUMENT *)read->context)->sampleAddress(),
                                      read->buffer, read->size);
            break;
        }
        if (read->callback) read->callback(read->context, data);
    }
}
