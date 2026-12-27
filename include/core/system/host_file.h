#ifndef CORE_SYSTEM_HOST_FILE_H
#define CORE_SYSTEM_HOST_FILE_H

// What the development host reports about one of its files.
struct HostFileStatus {
    unsigned mode, size;
};
extern "C" int pdistdStatFile(const char *path, HostFileStatus *status);

int writeHostFile(const char *name, const void *memory, int size);
void *readHostFile(const char *name, void *memory, unsigned offset, unsigned count);

#endif
