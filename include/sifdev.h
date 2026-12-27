/* Clean-room PlayStation 2 SIF Device / File / IOP Loader ABI header. */
#ifndef _PS2SDK_SIFDEV_H
#define _PS2SDK_SIFDEV_H

#include <eetypes.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SCE_RDONLY  0x0001
#define SCE_WRONLY  0x0002
#define SCE_RDWR    0x0003
#define SCE_NOBLOCK 0x0010
#define SCE_APPEND  0x0100
#define SCE_CREAT   0x0200
#define SCE_TRUNC   0x0400
#define SCE_NOWAIT  0x8000
#define SCE_NOWBDC  0x20000000

#define SCE_FS_EXECUTING 0x1

#define SCE_SIF_TYPECHAR  0
#define SCE_SIF_TYPESHORT 1
#define SCE_SIF_TYPEINT   2

#define SCE_SEEK_SET 0
#define SCE_SEEK_CUR 1
#define SCE_SEEK_END 2

typedef struct {
    u_int epc;
    u_int gp;
} sceExecData;

int sceFsInit(void);
int sceFsReset(void);
int sceOpen(const char *filename, int flag, ...);
int sceClose(int fd);
int sceLseek(int fd, int offset, int where);
int sceRead(int fd, void *buf, int nbyte);
int sceWrite(int fd, const void *buf, int nbyte);
int sceIoctl(int fd, int req, void *arg);

int sceSifInitIopHeap(void);
void *sceSifAllocIopHeap(u_int size);
int sceSifFreeIopHeap(void *addr);
int sceSifLoadIopHeap(const char *path, void *addr);

int sceSifLoadFileReset(void);
int sceSifLoadModule(const char *filename, int args, const char *argp);
int sceSifLoadModuleBuffer(const void *addr, int args, const char *argp);
int sceSifLoadElf(const char *name, sceExecData *data);
int sceSifLoadElfPart(const char *name, const char *secname, sceExecData *data);
int sceSifGetIopAddr(const char *name, void *addr, int mode);
int sceSifSetIopAddr(const char *name, const void *addr, int mode);

int sceSifResetIop(const char *arg, int flag);
int sceSifIsAliveIop(void);
int sceSifSyncIop(void);
int sceSifRebootIop(const char *arg);

#ifdef __cplusplus
}
#endif

#endif /* _PS2SDK_SIFDEV_H */
