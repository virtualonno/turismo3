#include "sdk/mcman/mcman_internal.h"

static int mcdev_null_ok(iop_device_t *dev);
static int mcdev_unsupported(void);
static int mcdev_deinit(iop_device_t *dev);
static int mcdev_open(iop_file_t *f, const char *name, int mode);
static int mcdev_close(iop_file_t *f);
static int mcdev_lseek(iop_file_t *f, int offset, int whence);
static int mcdev_read(iop_file_t *f, void *buf, int size);
static int mcdev_write(iop_file_t *f, void *buf, int size);
static int mcdev_format(iop_file_t *f);
static int mcdev_remove(iop_file_t *f, const char *name);
static int mcdev_mkdir(iop_file_t *f, const char *path);
static int mcdev_rmdir(iop_file_t *f, const char *path);
static int mcdev_dopen(iop_file_t *f, const char *path);
static int mcdev_dclose(iop_file_t *f);
static int mcdev_dread(iop_file_t *f, void *buf);
static int mcdev_getstat(iop_file_t *f, const char *name, void *stat);
static int mcdev_chstat(iop_file_t *f, const char *name, mc_io_stat_t *st, u_int statmask);
static int mcdev_rename(iop_file_t *f, const char *oldname, const char *newname);
static int mcdev_devctl(iop_file_t *f, const char *name, int cmd, void *arg,
                        u_int arglen, void *buf, u_int buflen);
static int mcdev_ioctl(iop_file_t *f, int cmd, void *param);

static iop_device_ops_t mcman_io_ops = {
    mcdev_null_ok,
    mcdev_deinit,
    (void *)mcdev_format,
    mcdev_open,
    mcdev_close,
    mcdev_read,
    mcdev_write,
    mcdev_lseek,
    mcdev_ioctl,
    mcdev_remove,
    mcdev_mkdir,
    mcdev_rmdir,
    mcdev_dopen,
    mcdev_dclose,
    mcdev_dread,
    mcdev_getstat,
    (void *)mcdev_chstat,
    mcdev_rename,
    (void *)mcdev_unsupported,
    (void *)mcdev_unsupported,
    (void *)mcdev_unsupported,
    (void *)mcdev_unsupported,
    (void *)mcdev_unsupported,
    mcdev_devctl,
    (void *)mcdev_unsupported,
    (void *)mcdev_unsupported,
    (void *)mcdev_unsupported,
};

static iop_device_t mcman_io_device = {
    "mc",
    IOP_DT_FS | IOP_DT_FSEXT,
    1,
    "Memory Card",
    &mcman_io_ops,
};

typedef struct {
    int port;
    int slot;
} mcdev_port_slot_t;

static mcdev_port_slot_t mcdev_ps;
static int mcdev_sema;

static int mcdev_null_ok(iop_device_t *dev)
{
    (void)dev;
    return 0;
}

static int mcdev_unsupported(void)
{
    return -48;
}

int McGetSema(void)
{
    return mcdev_sema;
}

static int mcdev_errconv(int err)
{
    if (err >= 0)
        return err;

    switch (err) {
    case -2:
        return -47;
    case -3:
        return -28;
    case -4:
        return -2;
    case -5:
        return -13;
    case -6:
        return -17;
    case -7:
        return -24;
    case -8:
        return -5;
    default:
        return -6;
    }
}

static int mcdev_check_kelf_path(const char *path, int *port, int *slot)
{
    int pos;

    while (*path == ' ')
        path++;

    if ((char)((u_char)path[0] | 0x20) != mcman_io_device.name[0])
        return 0;
    if ((char)((u_char)path[1] | 0x20) != mcman_io_device.name[1])
        return 0;
    if (strlen(path) < 2)
        return 0;

    pos = mcman_chrpos(path, ':');
    if (pos < 0)
        pos = strlen(path);
    pos--;

    if (port != NULL) {
        if ((u_int)((u_char)path[pos] - '0') < 10) {
            *port = path[pos] - '0';
            pos--;
        } else {
            *port = 0;
        }
        *port += 2;
    }

    if (slot != NULL) {
        int mult = 1;
        *slot = 0;
        while ((u_int)((u_char)path[pos] - '0') < 10) {
            *slot += mult * (path[pos] - '0');
            pos--;
            mult *= 10;
        }
    }

    return 1;
}

static void mcdev_decode_unit(u_int unit)
{
    u_int mask;

    for (mask = 0xf0000000; (unit & mask) == 0; ) {
        mask >>= 4;
        if (mask < 0x10)
            break;
    }

    mcdev_ps.port = unit & 0xf;
    if (mask >= 0x0f) {
        mcdev_ps.slot = 0;
        return;
    }

    mcdev_ps.slot = 0;
    while (mask != 0) {
        mcdev_ps.slot = mcdev_ps.slot * 10 + ((unit & mask) / (mask & (mask >> 3)));
        mask >>= 4;
    }
}

int mcman_init_dev(void)
{
    struct SemaParam sp;

    SetCheckKelfPathCallback(mcdev_check_kelf_path);
    DelDrv(mcman_io_device.name);
    if (AddDrv(&mcman_io_device) != 0) {
        McCloseAll();
        return 1;
    }

    sp.attr = SA_THPRI;
    sp.initCount = 1;
    sp.maxCount = 1;
    sp.option = 0;
    mcdev_sema = CreateSema(&sp);
    return 0;
}

static int mcdev_deinit(iop_device_t *dev)
{
    (void)dev;
    DeleteSema(mcdev_sema);
    McCloseAll();
    return 0;
}

static int mcdev_open(iop_file_t *f, const char *name, int mode)
{
    int r;

    WaitSema(mcdev_sema);
    mcdev_decode_unit(f->unit);
    r = McDetectCard2(mcdev_ps.port, mcdev_ps.slot);
    if (r >= -1) {
        r = McOpen(mcdev_ps.port, mcdev_ps.slot, name, mode);
        if (r >= 0)
            f->privdata = (void *)r;
    }
    SignalSema(mcdev_sema);
    return mcdev_errconv(r);
}

static int mcdev_close(iop_file_t *f)
{
    int r;

    WaitSema(mcdev_sema);
    r = McClose((int)f->privdata);
    SignalSema(mcdev_sema);
    return mcdev_errconv(r);
}

static int mcdev_lseek(iop_file_t *f, int offset, int whence)
{
    int r;

    WaitSema(mcdev_sema);
    r = McSeek((int)f->privdata, offset, whence);
    SignalSema(mcdev_sema);
    return mcdev_errconv(r);
}

static int mcdev_read(iop_file_t *f, void *buf, int size)
{
    int r;

    WaitSema(mcdev_sema);
    r = McRead((int)f->privdata, buf, size);
    SignalSema(mcdev_sema);
    return mcdev_errconv(r);
}

static int mcdev_write(iop_file_t *f, void *buf, int size)
{
    int r;

    WaitSema(mcdev_sema);
    r = McWrite((int)f->privdata, buf, size);
    SignalSema(mcdev_sema);
    return mcdev_errconv(r);
}

static int mcdev_format(iop_file_t *f)
{
    int r;

    WaitSema(mcdev_sema);
    mcdev_decode_unit(f->unit);
    r = McDetectCard2(mcdev_ps.port, mcdev_ps.slot);
    if (r < -2) {
        SignalSema(mcdev_sema);
        return mcdev_errconv(r);
    }
    r = McFormat(mcdev_ps.port, mcdev_ps.slot);
    SignalSema(mcdev_sema);
    return mcdev_errconv(r);
}

static int mcdev_remove(iop_file_t *f, const char *name)
{
    int r;

    WaitSema(mcdev_sema);
    mcdev_decode_unit(f->unit);
    r = McDetectCard2(mcdev_ps.port, mcdev_ps.slot);
    if (r < -1) {
        SignalSema(mcdev_sema);
        return mcdev_errconv(r);
    }
    r = McDelete(mcdev_ps.port, mcdev_ps.slot, name, 0);
    SignalSema(mcdev_sema);
    return mcdev_errconv(r);
}

static int mcdev_mkdir(iop_file_t *f, const char *path)
{
    int r;

    WaitSema(mcdev_sema);
    mcdev_decode_unit(f->unit);
    r = McDetectCard2(mcdev_ps.port, mcdev_ps.slot);
    if (r < -1) {
        SignalSema(mcdev_sema);
        return mcdev_errconv(r);
    }
    r = McOpen(mcdev_ps.port, mcdev_ps.slot, path, 0x40);
    SignalSema(mcdev_sema);
    return mcdev_errconv(r);
}

static int mcdev_rmdir(iop_file_t *f, const char *path)
{
    int r;

    WaitSema(mcdev_sema);
    mcdev_decode_unit(f->unit);
    r = McDetectCard2(mcdev_ps.port, mcdev_ps.slot);
    if (r < -1) {
        SignalSema(mcdev_sema);
        return mcdev_errconv(r);
    }
    r = McDelete(mcdev_ps.port, mcdev_ps.slot, path, 0);
    SignalSema(mcdev_sema);
    return mcdev_errconv(r);
}

static int mcdev_dopen(iop_file_t *f, const char *path)
{
    int r;

    WaitSema(mcdev_sema);
    mcdev_decode_unit(f->unit);
    r = McDetectCard2(mcdev_ps.port, mcdev_ps.slot);
    if (r >= -1) {
        r = McOpen(mcdev_ps.port, mcdev_ps.slot, path, 0);
        if (r >= 0)
            f->privdata = (void *)r;
    }
    SignalSema(mcdev_sema);
    return mcdev_errconv(r);
}

static int mcdev_dclose(iop_file_t *f)
{
    int r;

    WaitSema(mcdev_sema);
    r = McClose((int)f->privdata);
    SignalSema(mcdev_sema);
    return mcdev_errconv(r);
}

static int mcdev_dread(iop_file_t *f, void *buf)
{
    int r;

    WaitSema(mcdev_sema);
    r = mcman_dread((int)f->privdata, (mc_io_dirent_t *)buf);
    SignalSema(mcdev_sema);
    return mcdev_errconv(r);
}

static int mcdev_getstat(iop_file_t *f, const char *name, void *stat)
{
    int r;

    WaitSema(mcdev_sema);
    mcdev_decode_unit(f->unit);
    r = McDetectCard2(mcdev_ps.port, mcdev_ps.slot);
    if (r < -1) {
        SignalSema(mcdev_sema);
        return mcdev_errconv(r);
    }
    r = mcman_getstat(mcdev_ps.port, mcdev_ps.slot, name, (mc_io_stat_t *)stat);
    SignalSema(mcdev_sema);
    return mcdev_errconv(r);
}

static int mcdev_chstat(iop_file_t *f, const char *name, mc_io_stat_t *st, u_int statmask)
{
    sceMcTblGetDir tbl;
    u_int flags;
    int r;

    WaitSema(mcdev_sema);
    mcdev_decode_unit(f->unit);
    r = McDetectCard2(mcdev_ps.port, mcdev_ps.slot);
    if (r < -1) {
        SignalSema(mcdev_sema);
        return mcdev_errconv(r);
    }

    flags = 0;
    if (statmask & 0x02) {
        flags = 8;
        tbl.Reserve2 = st->attr;
    }
    if (statmask & 0x01) {
        flags |= 0x200;
        if (st->mode & 0x01)
            tbl.AttrFile |= 0x01;
        else
            tbl.AttrFile &= ~0x01;
        if (st->mode & 0x02)
            tbl.AttrFile |= 0x02;
        else
            tbl.AttrFile &= ~0x02;
        if (st->mode & 0x04)
            tbl.AttrFile |= 0x04;
        else
            tbl.AttrFile &= ~0x04;
        if (st->mode & 0x08)
            tbl.AttrFile |= 0x08;
        else
            tbl.AttrFile &= ~0x08;
        if (st->mode & 0x1000)
            tbl.AttrFile |= 0x1000;
        else
            tbl.AttrFile &= ~0x1000;
        if (st->mode & 0x800)
            tbl.AttrFile |= 0x800;
        else
            tbl.AttrFile &= ~0x800;
    }
    if (statmask & 0x08) {
        memcpy(&tbl._Create, (u_int *)st->ctime, 8);
        flags |= 0x01;
    }
    if (statmask & 0x20) {
        memcpy(&tbl._Modify, (u_int *)st->mtime, 8);
        flags |= 0x02;
    }
    r = McSetFileInfo(mcdev_ps.port, mcdev_ps.slot, name, &tbl, flags);
    SignalSema(mcdev_sema);
    return mcdev_errconv(r);
}

static int mcdev_rename(iop_file_t *f, const char *oldname, const char *newname)
{
    int r;

    WaitSema(mcdev_sema);
    mcdev_decode_unit(f->unit);
    r = McDetectCard2(mcdev_ps.port, mcdev_ps.slot);
    if (r < -1) {
        SignalSema(mcdev_sema);
        return mcdev_errconv(r);
    }
    r = mcman_rename(mcdev_ps.port, mcdev_ps.slot, oldname, newname);
    SignalSema(mcdev_sema);
    return mcdev_errconv(r);
}

static int mcdev_devctl(iop_file_t *f, const char *name, int cmd, void *arg,
                        u_int arglen, void *buf, u_int buflen)
{
    int r;
    int type;

    (void)name;
    (void)arg;
    (void)arglen;
    (void)buf;
    (void)buflen;

    WaitSema(mcdev_sema);
    mcdev_decode_unit(f->unit);
    r = McDetectCard2(mcdev_ps.port, mcdev_ps.slot);
    if (r < -1) {
        SignalSema(mcdev_sema);
        return mcdev_errconv(r);
    }

    type = McGetMcType(mcdev_ps.port, mcdev_ps.slot);
    switch (cmd) {
    case 0x5001:
        if (type == 2)
            r = 1024;
        if (type == 1 || type == 3)
            r = 8192;
        break;
    case 0x5002:
        r = McGetFreeClusters(mcdev_ps.port, mcdev_ps.slot);
        break;
    default:
        r = -22;
        break;
    }

    SignalSema(mcdev_sema);
    if (r < 0)
        return -22;
    return r;
}

static int mcdev_ioctl(iop_file_t *f, int cmd, void *param)
{
    (void)f;
    (void)cmd;
    (void)param;
    WaitSema(mcdev_sema);
    return 0;
}
