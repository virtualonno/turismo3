#ifndef CORE_SYSTEM_IOP_LOAD_MODULE_H
#define CORE_SYSTEM_IOP_LOAD_MODULE_H

#include <sifdev.h>
#include <sifrpc.h>
#include "core/system/pdi_client_rpc.h"

extern "C" {
int sceCdInit(int initMode);
int sceCdMmode(int media);
char *strcat(char *dst, const char *src);
int strcmp(const char *a, const char *b);
char *strcpy(char *dst, const char *src);
}

class IOPLoadModuleBase {
public:
    typedef void (IOPLoadModuleBase::*Action)(const char *);
    struct Entry {
        Action fn;
        const char *arg;
    };

    int m_cdMedia;
    int m_cdReserved;
    const char *m_prefix;
    int m_toUpper;
    const char *m_suffix;
    int m_argLen;
    const char *m_args;
    int m_loadedCount;
    char m_loadedNames[0x4000];

    IOPLoadModuleBase();
    virtual ~IOPLoadModuleBase();
    virtual void load() = 0;

    char *makePath(char *dst, const char *name);
    int registerModule(const char *path);
    void runTable(const Entry *table);
    void setCdMedia(int media);
    void initCd(const char *arg);
    void initFs(const char *arg);
    void initIopHeap(const char *arg);
    void setPrefix(const char *prefix);
    void setToUpper(int toUpper);
    void setSuffix(const char *suffix);
    void setArgLen(int argLen);
    void setArgs(const char *args);
    void clearArgs(const char *arg);
    void rebootIop(const char *img);
    void loadModule(const char *name);
};

#endif /* CORE_SYSTEM_IOP_LOAD_MODULE_H */
