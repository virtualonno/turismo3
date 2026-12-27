#include "core/system/database_io.h"

/* Repeats the search until the database directory can be read. */
int readDatabaseFileRetry(const char *path, int *sector, int *size, char *devicePath) {
    int result;
    do {
        result = readDatabaseFileAt(path, devicePath, sector, size, &databaseIoContext);
    } while (result == -1);
    return result;
}
