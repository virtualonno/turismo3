#ifndef CORE_SYSTEM_DATABASE_IO_H
#define CORE_SYSTEM_DATABASE_IO_H

struct DatabaseFileInfo {
    unsigned flags, size, unpackedSize, sector;
};

struct DatabaseIoOptions {
    unsigned values[2];

    DatabaseIoOptions() { values[0] = 0; values[1] = 0; }
    ~DatabaseIoOptions() {}
};

/* Where database files are read from. */
enum DatabaseSource {
    DATABASE_ARCHIVE, DATABASE_DISC, DATABASE_HOST_ARCHIVE, DATABASE_HOST_FILES
};

struct DatabaseIoContext {
    DatabaseIoContext *previous, *next;
    DatabaseSource mode;
    const char *archivePath;
    DatabaseIoOptions options;
    DatabaseFileInfo archive;
    void *buffer;

    static DatabaseIoContext *head;

    DatabaseIoContext();
    ~DatabaseIoContext();
    static void *operator new(unsigned, DatabaseIoContext *storage) { return storage; }
};

void resolveDatabasePath(DatabaseIoContext *, const char **, unsigned *, int, char *, int);
/* Mounts an archive; a sector count of zero takes the directory's own size. */
void openArchiveContext(DatabaseIoContext *context, DatabaseSource mode, const char *path, unsigned sectors);
int findDatabaseFile(const char *path, DatabaseFileInfo *info, DatabaseIoContext *context);
extern DatabaseIoContext databaseIoContext;
extern "C" void *readDatabaseFile(const char *, void *, int, int, DatabaseIoContext *);
int readDatabaseFileAt(const char *path, char *devicePath, int *sector, int *size,
                       DatabaseIoContext *context);

#endif
