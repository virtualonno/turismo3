#include "loader/filename.h"
#include <string.h>

FileName_Base::~FileName_Base() {
    delete[] name;
    delete[] cached;
}

char *FileName_Base::duplicate(const char *text) {
    if (!text)
        return 0;
    unsigned int size = strlen(text) + 1;
    char *copy = new char[size];
    memcpy(copy, text, size);
    return copy;
}

FileName_Base &FileName_Base::assign(const char *text) {
    delete[] name;
    name = duplicate(text);
    delete[] cached;
    cached = 0;
    return *this;
}

FileName_Base &FileName_Base::assign(const FileName_Base &other) {
    delete[] name;
    name = duplicate(other.name);
    delete[] cached;
    cached = 0;
    return *this;
}

const char *FileName_Base::path() const {
    return name;
}

extern const char *const discPrefix = "cdrom0:\\";
extern const unsigned int prefixLength __attribute__((section(".sdata"))) = strlen(discPrefix);
extern const char *const discSuffix = ";1";
extern const unsigned int suffixLength __attribute__((section(".sdata"))) = strlen(discSuffix);

const char *DiskFileName::path() const {
    if (!cached) {
        unsigned int len = strlen(name);
        unsigned int size = suffixLength + len + 1;
        char *result = new char[prefixLength + size];
        memcpy(result, discPrefix, prefixLength);
        for (unsigned int i = 0; i < len; ++i) {
            char c = name[i];
            if (c >= 'a' && c <= 'z')
                c -= 'a' - 'A';
            result[prefixLength + i] = c;
        }
        memcpy(result + prefixLength + len, discSuffix, suffixLength + 1);
        cached = result;
    }
    return cached;
}

MCardDirectory cardDirectory __attribute__((section(".sdata")));
extern char defaultHostDirectory[];
HostDirectory hostDirectory __attribute__((section(".sdata"))) = defaultHostDirectory;
char defaultHostDirectory[5] = "/tmp";

MCardDirectory::~MCardDirectory() {
    delete[] path;
}

MCardDirectory::MCardDirectory() : path(0) {
    const char *region = LOADER_MC_REGION;
    unsigned int regionLen = strlen(region);
    unsigned int productLen = strlen(discProduct);
    char *result = new char[regionLen + productLen + 1 + sizeof("GAMEDATA")];
    result[0] = '/';
    memcpy(result + 1, region, regionLen);
    memcpy(result + 1 + regionLen, discProduct, productLen);
    memcpy(result + 1 + regionLen + productLen, "GAMEDATA", sizeof("GAMEDATA"));
    path = result;
}

const char *MCardFileName::path() const {
    if (!cached) {
        const char *dir = cardDirectory.path;
        unsigned int dirLen = strlen(dir);
        unsigned int len = strlen(name);
        char *result = new char[dirLen + 1 + len + 1];
        memcpy(result, dir, dirLen);
        result[dirLen] = '/';
        memcpy(result + dirLen + 1, name, len + 1);
        cached = result;
    }
    return cached;
}

HostDirectory::~HostDirectory() {
    delete[] path;
}

HostDirectory::HostDirectory() : path(0) {}
HostDirectory::HostDirectory(const char *text) : path(duplicate(text)) {}
HostDirectory::HostDirectory(const HostDirectory &other) : path(duplicate(other.path)) {}

HostDirectory &HostDirectory::operator=(const char *text) {
    delete[] path;
    path = duplicate(text);
    return *this;
}

HostDirectory &HostDirectory::operator=(const HostDirectory &other) {
    delete[] path;
    path = duplicate(other.path);
    return *this;
}

char *HostDirectory::duplicate(const char *text) {
    if (!text)
        return 0;
    unsigned int len = strlen(text);
    char *result = new char[len + 2];
    memcpy(result, text, len + 1);
    // The host directory must be nonempty.
    if (result[len - 1] != '/') {
        result[len] = '/';
        result[len + 1] = 0;
    }
    return result;
}

const char *HostFileName::path() const {
    if (!cached) {
        const char *dir = hostDirectory.path;
        unsigned int dirLen = strlen(dir);
        unsigned int len = strlen(name);
        char *result = new char[dirLen + len + 1];
        memcpy(result, dir, dirLen);
        memcpy(result + dirLen, name, len + 1);
        cached = result;
    }
    return cached;
}
