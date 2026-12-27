#ifndef CORE_SYSTEM_CLASS_INFO_STORAGE_H
#define CORE_SYSTEM_CLASS_INFO_STORAGE_H

// Storage of a Serialize::ClassInfo whose constructor call is written out by hand.
struct ClassInfoStorage {
    void *next;
    const char *name;
    const void *ops;
};

#endif
