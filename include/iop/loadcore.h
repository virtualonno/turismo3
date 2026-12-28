#ifndef IOP_LOADCORE_H
#define IOP_LOADCORE_H

#include "iop/types.h"

#define RESIDENT_END    0
#define NO_RESIDENT_END 1

typedef struct ModuleInfo {
    char *name;
    u_short version;
} ModuleInfo;

#define MODULE_ID(name, ver) ModuleInfo Module = { (name), (ver) }

struct export_table {
    u_int magic;
    struct export_table *next;
    u_short version;
    u_short mode;
    u_char name[8];
    void *entry[0];
};

struct libhead {
    void *next;
    void *reserved;
    u_short version;
    u_short flags;
    char name[8];
};

extern void FlushDcache(void);
extern int RegisterLibraryEntries(struct export_table *lib);
extern int ReleaseLibraryEntries(struct export_table *lib);
extern void *QueryLibraryEntryTable(struct libhead *library);
extern u_short *QueryBootMode(int id);

#endif /* IOP_LOADCORE_H */
