#include "loader/filename.h"
#include "loader/io.h"
#include <sifcmd.h>
#include <string.h>
#include <sifrpc.h>
#include <sifdev.h>
#include <libcdvd.h>
#include <libpad.h>
#include <eekernel.h>

namespace pdistd {
    int waitVBlank(int count);
}

namespace Boot {
u_long128 padBuffer[16] __attribute__((aligned(64), section(".bss"))) = {0};
int startHeld = 0;
unsigned int readButtons();

static inline char upper(char c) {
    if (c >= 'a' && c <= 'z')
        return c - ('a' - 'A');
    return c;
}

void loadModule(const char *name) {
    unsigned int len = strlen(name);
    static const char *const prefix = "cdrom0:\\";
    static const char *const suffix = ";1";
    const unsigned int prefixLen = strlen(prefix);
    const unsigned int suffixLen = strlen(suffix);
    char *path = (char *)__builtin_alloca(prefixLen + len + suffixLen + 1);
    memcpy(path, prefix, prefixLen);
    for (unsigned int i = 0; i < len; ++i) {
        path[prefixLen + i] = upper(name[i]);
    }
    memcpy(path + prefixLen + len, suffix, suffixLen + 1);
    while (sceSifLoadModule(path, 0, 0) < 0) {}
}

void initDevices() {
    sceSifInitRpc(0);
    sceCdInit(0);
    while (!sceSifRebootIop(LOADER_IOP_IMAGE)) {}
    while (!sceSifSyncIop()) {}
    sceSifInitRpc(0);
    sceCdInit(0);
    sceCdMmode(2);
    sceCdDiskReady(1);
    sceFsReset();
    loadModule("sio2man.irx");
    loadModule("mtapman.irx");
    loadModule("mcman.irx");
    loadModule("mcserv.irx");
    loadModule("padman.irx");
    scePadInit(0);
    scePadPortOpen(0, 0, padBuffer);
    pdistd::initMemoryCards();
    for (int i = 0; i < 16; ++i) {
        int state = scePadGetState(0, 0);
        if (state == scePadStateDiscon || state == scePadStateFindCTP1 || state == scePadStateStable) {
            if (readButtons() & SCE_PADstart)
                startHeld = 1;
            break;
        }
        pdistd::waitVBlank(1);
    }
}

void endDevices() {
    pdistd::endMemoryCards();
    scePadEnd();
    sceSifExitCmd();
}

unsigned int readButtons() {
    unsigned char data[32];
    if (scePadRead(0, 0, data))
        return ((data[2] << 8) | data[3]) ^ 0xffff;
    return 0;
}

}
