#ifndef LOADER_FILENAME_H
#define LOADER_FILENAME_H

#include "gt3/edition_manifest.h"

// The reset image follows the IOP library revision on disc. Memory card
// directories use the territory prefix followed by the disc product code.
#define LOADER_IOP_IMAGE GT3_LOADER_IOP_IMAGE
#define LOADER_MC_REGION GT3_LOADER_MC_REGION
#define LOADER_MC_PRODUCT GT3_LOADER_MC_PRODUCT

class FileName_Base {
    static char *duplicate(const char *text);

protected:
    char *name;
    mutable char *cached;

public:
    FileName_Base() : name(0), cached(0) {}
    FileName_Base(const char *text) : name(duplicate(text)), cached(0) {}
    FileName_Base(const FileName_Base &other) : name(duplicate(other.name)), cached(0) {}
    virtual ~FileName_Base();

    FileName_Base &assign(const char *text);
    FileName_Base &assign(const FileName_Base &other);
    FileName_Base &operator=(const FileName_Base &other) { return assign(other); }
    const char *fileName() const { return name; }
    virtual const char *path() const;
    operator const char *() const { return path(); }
};

class DiskFileName : public FileName_Base {
public:
    DiskFileName() {}
    DiskFileName(const char *text) : FileName_Base(text) {}
    DiskFileName(const DiskFileName &other) : FileName_Base(other) {}
    virtual const char *path() const;
};

class MCardFileName : public FileName_Base {
public:
    MCardFileName() {}
    MCardFileName(const char *text) : FileName_Base(text) {}
    MCardFileName(const MCardFileName &other) : FileName_Base(other) {}
    virtual const char *path() const;
};

class HostFileName : public FileName_Base {
public:
    HostFileName() {}
    HostFileName(const char *text) : FileName_Base(text) {}
    HostFileName(const HostFileName &other) : FileName_Base(other) {}
    virtual const char *path() const;
};

// Product code of the disc, the middle part of the save directory name.
extern const char discProduct[sizeof(LOADER_MC_PRODUCT)];

class MCardDirectory {
public:
    char *path;
    MCardDirectory();
    ~MCardDirectory();
};

class HostDirectory {
    static char *duplicate(const char *text);
public:
    char *path;
    HostDirectory();
    HostDirectory(const char *text);
    HostDirectory(const HostDirectory &other);
    ~HostDirectory();
    HostDirectory &operator=(const char *text);
    HostDirectory &operator=(const HostDirectory &other);
};

#endif
