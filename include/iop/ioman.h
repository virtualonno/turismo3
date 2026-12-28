#ifndef IOP_IOMAN_H
#define IOP_IOMAN_H

#include "iop/types.h"

#define SCE_RDONLY   0x0001
#define SCE_WRONLY   0x0002
#define SCE_RDWR     0x0003
#define SCE_NBLOCK   0x0010
#define SCE_APPEND   0x0100
#define SCE_CREAT    0x0200
#define SCE_TRUNC    0x0400

#define SCE_SEEK_SET 0
#define SCE_SEEK_CUR 1
#define SCE_SEEK_END 2

#define IOP_DT_FS    0x00000010
#define IOP_DT_FSEXT 0x10000000

struct _iop_device;

typedef struct _iop_file {
    int mode;
    int unit;
    struct _iop_device *device;
    void *privdata;
} iop_file_t;

typedef struct _iop_device_ops {
    int (*init)(struct _iop_device *dev);
    int (*deinit)(struct _iop_device *dev);
    int (*format)(iop_file_t *f, ...);
    int (*open)(iop_file_t *f, const char *name, int mode);
    int (*close)(iop_file_t *f);
    int (*read)(iop_file_t *f, void *buf, int size);
    int (*write)(iop_file_t *f, void *buf, int size);
    int (*lseek)(iop_file_t *f, int offset, int whence);
    int (*ioctl)(iop_file_t *f, int cmd, void *param);
    int (*remove)(iop_file_t *f, const char *name);
    int (*mkdir)(iop_file_t *f, const char *path);
    int (*rmdir)(iop_file_t *f, const char *path);
    int (*dopen)(iop_file_t *f, const char *path);
    int (*dclose)(iop_file_t *f);
    int (*dread)(iop_file_t *f, void *buf);
    int (*getstat)(iop_file_t *f, const char *name, void *stat);
    int (*chstat)(iop_file_t *f, const char *name, void *stat, u_int statmask);
    int (*rename)(iop_file_t *f, const char *oldname, const char *newname);
    int (*chdir)(iop_file_t *f, const char *name);
    int (*sync)(iop_file_t *f, const char *dev, int flag);
    int (*mount)(iop_file_t *f, const char *fsname, const char *devname, int flag, void *arg, int arglen);
    int (*umount)(iop_file_t *f, const char *fsname);
    int (*lseek64)(iop_file_t *f, long long offset, int whence);
    int (*devctl)(iop_file_t *f, const char *name, int cmd, void *arg, u_int arglen, void *buf, u_int buflen);
    int (*symlink)(iop_file_t *f, const char *oldname, const char *newname);
    int (*readlink)(iop_file_t *f, const char *path, char *buf, u_int buflen);
    int (*ioctl2)(iop_file_t *f, int cmd, void *arg, u_int arglen, void *buf, u_int buflen);
} iop_device_ops_t;

typedef struct _iop_device {
    const char *name;
    u_int type;
    u_int version;
    const char *desc;
    iop_device_ops_t *ops;
} iop_device_t;

extern int open(const char *name, int flags, ...);
extern int close(int fd);
extern int read(int fd, void *buf, int nbyte);
extern int write(int fd, const void *buf, int nbyte);
extern int lseek(int fd, int offset, int whence);
extern int AddDrv(iop_device_t *device);
extern int DelDrv(const char *name);

#endif /* IOP_IOMAN_H */
