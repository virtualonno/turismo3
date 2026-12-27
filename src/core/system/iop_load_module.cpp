#include "core/system/iop_load_module.h"
#include <string.h>

IOPLoadModuleBase::IOPLoadModuleBase() {
    m_cdMedia = 0;
    m_prefix = 0;
    m_toUpper = 0;
    m_suffix = 0;
    m_argLen = 0;
    m_args = 0;
    m_loadedCount = 0;
}

IOPLoadModuleBase::~IOPLoadModuleBase() {}

char *IOPLoadModuleBase::makePath(char *dst, const char *name) {
    dst[0] = '\0';
    if (m_prefix != 0) {
        strcat(dst, m_prefix);
    }
    char *body = dst + strlen(dst);
    strcat(dst, name);
    if (m_toUpper != 0) {
        strupr(body);
    }
    if (m_suffix != 0) {
        strcat(dst, m_suffix);
    }
    return dst;
}

int IOPLoadModuleBase::registerModule(const char *path) {
    char *p = m_loadedNames;
    for (int i = 0; i < m_loadedCount; ++i) {
        if (strcmp(p, path) == 0) {
            return 1;
        }
        p += strlen(p) + 1;
    }
    strcpy(p, path);
    ++m_loadedCount;
    return 0;
}

void IOPLoadModuleBase::runTable(const Entry *table) {
    for (;;) {
        Action fn = table->fn;
        const char *arg = table->arg;
        if (fn == 0) {
            break;
        }
        (this->*fn)(arg);
        ++table;
    }
}

void IOPLoadModuleBase::setCdMedia(int media) {
    m_cdMedia = media;
}

void IOPLoadModuleBase::initCd(const char *) {
    sceSifInitRpc(0);
    sceCdInit(0);
    sceCdMmode(m_cdMedia);
    m_loadedCount = 0;
}

void IOPLoadModuleBase::initFs(const char *) {
    sceSifLoadFileReset();
    sceFsReset();
}

void IOPLoadModuleBase::initIopHeap(const char *) {
    sceSifInitIopHeap();
}

void IOPLoadModuleBase::setPrefix(const char *prefix) {
    m_prefix = prefix;
}

void IOPLoadModuleBase::setToUpper(int toUpper) {
    m_toUpper = toUpper;
}

void IOPLoadModuleBase::setSuffix(const char *suffix) {
    m_suffix = suffix;
}

void IOPLoadModuleBase::setArgLen(int argLen) {
    m_argLen = argLen;
}

void IOPLoadModuleBase::setArgs(const char *args) {
    m_args = args;
}

void IOPLoadModuleBase::clearArgs(const char *) {
    m_argLen = 0;
    m_args = 0;
}

void IOPLoadModuleBase::rebootIop(const char *img) {
    char buf[256];
    makePath(buf, img);
    while (!sceSifRebootIop(buf)) {
    }
    while (!sceSifSyncIop()) {
    }
}

void IOPLoadModuleBase::loadModule(const char *name) {
    char buf[256];
    makePath(buf, name);
    if (!registerModule(buf)) {
        while (sceSifLoadModule(buf, m_argLen, m_args) < 0) {
            pdistdYieldThread();
        }
    }
}
