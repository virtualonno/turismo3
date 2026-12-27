/* Clean-room PlayStation 2 Memory Card Library (libmc) client implementation. */
#include <stdio.h>
#include <string.h>
#include <eekernel.h>
#include <sifrpc.h>
#include <libmc.h>
#include "gt3/edition_manifest.h"

typedef struct {
    int fd;
    int port;
    int slot;
    int size;
    int offset;
    int origin;
    void *buffer;
    void *param;
    unsigned char data[16];
} McCmdParam;

typedef struct {
    int port;
    int slot;
    int flags;
    int maxent;
    void *table;
    char name[1024];
} McNameParam;

typedef struct {
    int len0, len1;
    char *dst0, *dst1;
    char buf0[64], buf1[64];
} McReadEnd;

char cardLibraryTag[16] = GT3_MC_LIBRARY_TAG;
static int mc_cur_cmd = 0;
static int mc_sema = -1;

/* The result pointers follow the RPC client. The name request follows the
 * command directly, without a cache-line boundary between the two. */
static sceSifClientData mc_cd __attribute__((aligned(64), section(".bss"))) = {0};
static int *mcType __attribute__((section(".bss"))) = 0;
static int *mcFreeClusters __attribute__((section(".bss"))) = 0;
static int *mcFormatted __attribute__((section(".bss"))) = 0;
static sceMcTblGetDir mc_tbl __attribute__((aligned(64), section(".bss"))) = {0};
static McCmdParam mc_cmd __attribute__((aligned(64), section(".bss"))) = {0};
static McNameParam mc_name __attribute__((section(".bss"))) = {0};
static unsigned char mc_end_param[192] __attribute__((aligned(64)));
static char mc_cur_dir[4096] __attribute__((aligned(64)));
static int mc_rdata[16] __attribute__((aligned(64)));

int sceMcInit(void)
{
    struct SemaParam sp;
    int i;
    int ret;

    if (mc_sema < 0) {
        sp.initCount = 1;
        sp.maxCount = 1;
        sp.option = 0;
        mc_sema = CreateSema(&sp);
    }

    sceMcSync(0, 0, 0);
    WaitSema(mc_sema);
    sceSifInitRpc(0);

    while (1) {
        if (sceSifBindRpc(&mc_cd, 0x80000400, 0) < 0) {
            printf("bind error libmc \n");
            while (1)
                ;
        }
        if (mc_cd.serve != 0)
            break;
        for (i = 0x100000; i != 0; i--)
            ;
    }

    ret = sceSifCallRpc(&mc_cd, 0xfe, 0, &mc_cmd, 48, mc_rdata, 12, 0, 0);
    SignalSema(mc_sema);
    if (ret < 0) {
        mc_cd.serve = 0;
        return ret - 100;
    }
    if (mc_rdata[1] < 0x20a) {
        printf("libmc: too old release of mcserv.irx\n");
        mc_cd.serve = 0;
        return -120;
    }
    if (mc_rdata[2] < 0x20e) {
        printf("libmc: too old release of mcman.irx\n");
        mc_cd.serve = 0;
        return -121;
    }
    return mc_rdata[0];
}

sceSifClientData *_sceMcGetClientData(int **rdata_out, int **cmd_out)
{
    *rdata_out = mc_rdata;
    *cmd_out = &mc_cur_cmd;
    mc_rdata[15] = mc_sema;
    return &mc_cd;
}

int sceMcChangeThreadPriority(int level)
{
    int ret;

    if (PollSema(mc_sema) < 0)
        return -200;
    if (mc_cd.serve == 0) {
        SignalSema(mc_sema);
        return -100;
    }
    mc_cmd.origin = level;
    ret = sceSifCallRpc(&mc_cd, sceMcFuncChgPrior, 1, &mc_cmd, 48, mc_rdata, 4, 0, 0);
    if (ret == 0)
        mc_cur_cmd = sceMcFuncChgPrior;
    else
        SignalSema(mc_sema);
    return ret;
}

int sceMcGetSlotMax(int port)
{
    int ret;

    if (PollSema(mc_sema) < 0)
        return -200;
    if (mc_cd.serve == 0) {
        SignalSema(mc_sema);
        return -100;
    }
    mc_cmd.port = port;
    ret = sceSifCallRpc(&mc_cd, sceMcFuncSlotMax, 0, &mc_cmd, 48, mc_rdata, 4, 0, 0);
    if (ret != 0) {
        SignalSema(mc_sema);
        return ret;
    }
    SignalSema(mc_sema);
    return mc_rdata[0];
}

int sceMcOpen(int port, int slot, char *name, int mode)
{
    int ret;

    if (PollSema(mc_sema) < 0)
        return -200;
    if (mc_cd.serve == 0) {
        SignalSema(mc_sema);
        return -100;
    }
    if (name == 0 || *name == '\0') {
        SignalSema(mc_sema);
        return -210;
    }
    strncpy(mc_name.name, name, 1023);
    mc_name.port = port;
    mc_name.flags = mode;
    mc_name.slot = slot;
    mc_name.name[1023] = '\0';
    ret = sceSifCallRpc(&mc_cd, sceMcFuncNoOpen, 1, &mc_name, 1044, mc_rdata, 4, 0, 0);
    if (ret == 0)
        mc_cur_cmd = sceMcFuncNoOpen;
    else
        SignalSema(mc_sema);
    return ret;
}

int sceMcMkdir(int port, int slot, char *name)
{
    int ret;

    ret = sceMcOpen(port, slot, name, 0x40);
    if (ret == 0)
        mc_cur_cmd = sceMcFuncNoMkdir;
    return ret;
}

int sceMcClose(int fd)
{
    int ret;

    if (PollSema(mc_sema) < 0)
        return -200;
    if (mc_cd.serve == 0) {
        SignalSema(mc_sema);
        return -100;
    }
    mc_cmd.fd = fd;
    ret = sceSifCallRpc(&mc_cd, sceMcFuncNoClose, 1, &mc_cmd, 48, mc_rdata, 4, 0, 0);
    if (ret == 0)
        mc_cur_cmd = sceMcFuncNoClose;
    else
        SignalSema(mc_sema);
    return ret;
}

int sceMcSeek(int fd, int offset, int origin)
{
    int ret;

    if (PollSema(mc_sema) < 0)
        return -200;
    if (mc_cd.serve == 0) {
        SignalSema(mc_sema);
        return -100;
    }
    mc_cmd.fd = fd;
    mc_cmd.offset = offset;
    mc_cmd.origin = origin;
    ret = sceSifCallRpc(&mc_cd, sceMcFuncNoSeek, 1, &mc_cmd, 48, mc_rdata, 4, 0, 0);
    if (ret == 0)
        mc_cur_cmd = sceMcFuncNoSeek;
    else
        SignalSema(mc_sema);
    return ret;
}

/* Copy the unaligned edges of a memory card read from the IOP reply. */
void mc_read_cb(void *arg)
{
    McReadEnd *end = (McReadEnd *)((unsigned int)arg | 0x20000000);
    char *dst;
    int i;
    if (end->len0 != 0) {
        dst = end->dst0;
        for (i = 0; i < end->len0; ++i)
            *dst++ = end->buf0[i];
    }
    if (end->len1 != 0) {
        dst = end->dst1;
        for (i = 0; i < end->len1; ++i)
            *dst++ = end->buf1[i];
    }
}

int sceMcRead(int fd, void *buffer, int size)
{
    int ret;

    if (PollSema(mc_sema) < 0)
        return -200;
    if (mc_cd.serve == 0) {
        SignalSema(mc_sema);
        return -100;
    }
    mc_cmd.fd = fd;
    mc_cmd.param = mc_end_param;
    mc_cmd.buffer = buffer;
    mc_cmd.size = size;
    sceSifWriteBackDCache(buffer, size);
    sceSifWriteBackDCache(mc_end_param, 192);
    ret = sceSifCallRpc(&mc_cd, sceMcFuncNoRead, 1, &mc_cmd, 48, mc_rdata, 4, mc_read_cb, mc_end_param);
    if (ret == 0)
        mc_cur_cmd = sceMcFuncNoRead;
    else
        SignalSema(mc_sema);
    return ret;
}

int sceMcWrite(int fd, void *buffer, int size)
{
    unsigned int i;
    int ret;

    if (PollSema(mc_sema) < 0)
        return -200;
    if (mc_cd.serve == 0) {
        SignalSema(mc_sema);
        return -100;
    }
    mc_cmd.fd = fd;
    if (size < 17) {
        mc_cmd.origin = size;
        mc_cmd.size = 0;
        mc_cmd.buffer = 0;
    } else {
        int align = (int)((((unsigned int)buffer - 1) & 0xfffffff0U) + 16U - (unsigned int)buffer);
        mc_cmd.size = size - align;
        mc_cmd.origin = align;
        mc_cmd.buffer = (char *)buffer + align;
    }
    for (i = 0; i < (unsigned int)mc_cmd.origin; i++) {
        mc_cmd.data[i] = ((unsigned char *)buffer)[i];
    }
    FlushCache(0);
    ret = sceSifCallRpc(&mc_cd, sceMcFuncNoWrite, 1, &mc_cmd, 48, mc_rdata, 4, 0, 0);
    if (ret == 0)
        mc_cur_cmd = sceMcFuncNoWrite;
    else
        SignalSema(mc_sema);
    return ret;
}

static void mc_alarm_cb(int id, u_short time, void *arg)
{
    (void)id;
    (void)time;
    iWakeupThread((int)arg);
    __asm__ volatile("sync\n\tei");
}

static void mc_delay(u_short time)
{
    SetAlarm(time, mc_alarm_cb, (void *)GetThreadId());
    SleepThread();
}

int sceMcSync(int mode, int *command, int *result)
{
    int status;
    if (!mc_cur_cmd)
        return -1;
    status = sceSifCheckStatRpc(&mc_cd.rpcd);
    if (!mode && status) {
        while (sceSifCheckStatRpc(&mc_cd.rpcd))
            mc_delay(60);
        status = 0;
    }
    status = !status;
    if (command)
        *command = mc_cur_cmd;
    if (status) {
        mc_cur_cmd = 0;
        if (result)
            *result = mc_rdata[0];
        SignalSema(mc_sema);
    }
    return status;
}

static void mcInfoCallback(void *arg)
{
    int *data = (int *)((unsigned int)arg | 0x20000000);
    if (mcType)
        *mcType = data[0];
    if (mcFreeClusters)
        *mcFreeClusters = data[1];
    if (mcFormatted)
        *mcFormatted = data[36];
}

int sceMcGetInfo(int port, int slot, int *type, int *freeClusters, int *formatted)
{
    int ret;
    if (PollSema(mc_sema) < 0)
        return -200;
    if (!mc_cd.serve) {
        SignalSema(mc_sema);
        return -100;
    }
    mc_cmd.port = port;
    mc_cmd.slot = slot;
    mc_cmd.param = mc_end_param;
    if (type)
        mc_cmd.origin = 1;
    else
        mc_cmd.origin = 0;
    if (freeClusters)
        mc_cmd.offset = 1;
    else
        mc_cmd.offset = 0;
    if (formatted)
        mc_cmd.size = 1;
    else
        mc_cmd.size = 0;
    mcType = type;
    mcFreeClusters = freeClusters;
    mcFormatted = formatted;
    sceSifWriteBackDCache(mc_end_param, 192);
    ret = sceSifCallRpc(&mc_cd, sceMcFuncNoCardInfo, 1, &mc_cmd, sizeof(mc_cmd),
                        mc_rdata, 4, mcInfoCallback, mc_end_param);
    if (!ret)
        mc_cur_cmd = sceMcFuncNoCardInfo;
    else
        SignalSema(mc_sema);
    return ret;
}

int sceMcGetDir(int port, int slot, char *name, unsigned mode, int maxent, sceMcTblGetDir *table)
{
    int ret;

    if (PollSema(mc_sema) < 0)
        return -200;
    if (mc_cd.serve == 0) {
        SignalSema(mc_sema);
        return -100;
    }
    if (name == 0 || *name == '\0') {
        SignalSema(mc_sema);
        return -210;
    }
    mc_name.port = port;
    mc_name.slot = slot;
    mc_name.flags = mode;
    mc_name.maxent = maxent;
    mc_name.table = table;
    strncpy(mc_name.name, name, 1023);
    mc_name.name[1023] = '\0';
    if (maxent >= 0) {
        sceSifWriteBackDCache(table, maxent * sizeof(sceMcTblGetDir));
    }
    ret = sceSifCallRpc(&mc_cd, sceMcFuncNoGetDir, 1, &mc_name, 1044, mc_rdata, 4, 0, 0);
    if (ret == 0)
        mc_cur_cmd = sceMcFuncNoGetDir;
    else
        SignalSema(mc_sema);
    return ret;
}

static void mc_chdir_cb(void *arg)
{
    int len;
    char *uncached;

    if (arg != 0) {
        uncached = (char *)((unsigned int)mc_cur_dir | 0x20000000U);
        len = (strlen(uncached) < 1024) ? (int)strlen(uncached) : 1023;
        memcpy(arg, (char *)((unsigned int)mc_cur_dir | 0x20000000U), len);
        ((char *)arg)[len] = '\0';
    }
}

int sceMcChdir(int port, int slot, char *newdir, char *currentdir)
{
    int ret;

    if (PollSema(mc_sema) < 0)
        return -200;
    if (mc_cd.serve == 0) {
        SignalSema(mc_sema);
        return -100;
    }
    if (newdir == 0 || *newdir == '\0') {
        SignalSema(mc_sema);
        return -210;
    }
    mc_name.port = port;
    mc_name.table = mc_cur_dir;
    mc_name.slot = slot;
    strncpy(mc_name.name, newdir, 1023);
    mc_name.name[1023] = '\0';
    sceSifWriteBackDCache(mc_cur_dir, 1024);
    ret = sceSifCallRpc(&mc_cd, sceMcFuncNoChDir, 1, &mc_name, 1044, mc_rdata, 4, mc_chdir_cb, currentdir);
    if (ret == 0)
        mc_cur_cmd = sceMcFuncNoChDir;
    else
        SignalSema(mc_sema);
    return ret;
}

int sceMcFormat(int port, int slot)
{
    int ret;
    if (PollSema(mc_sema) < 0)
        return -200;
    if (!mc_cd.serve) {
        SignalSema(mc_sema);
        return -100;
    }
    mc_cmd.slot = slot;
    mc_cmd.port = port;
    ret = sceSifCallRpc(&mc_cd, sceMcFuncNoFormat, 1, &mc_cmd, sizeof(mc_cmd),
                        mc_rdata, 4, 0, 0);
    if (!ret)
        mc_cur_cmd = sceMcFuncNoFormat;
    else
        SignalSema(mc_sema);
    return ret;
}

int sceMcDelete(int port, int slot, char *path)
{
    int ret;
    if (PollSema(mc_sema) < 0)
        return -200;
    if (!mc_cd.serve) {
        SignalSema(mc_sema);
        return -100;
    }
    if (!path || !*path) {
        SignalSema(mc_sema);
        return -210;
    }
    strncpy(mc_name.name, path, 1023);
    mc_name.port = port;
    mc_name.slot = slot;
    mc_name.name[1023] = 0;
    mc_name.flags = 0;
    ret = sceSifCallRpc(&mc_cd, sceMcFuncNoDelete, 1, &mc_name, sizeof(mc_name),
                        mc_rdata, 4, 0, 0);
    if (!ret)
        mc_cur_cmd = sceMcFuncNoDelete;
    else
        SignalSema(mc_sema);
    return ret;
}

int sceMcFlush(int fd)
{
    int ret;
    if (PollSema(mc_sema) < 0)
        return -200;
    if (!mc_cd.serve) {
        SignalSema(mc_sema);
        return -100;
    }
    mc_cmd.fd = fd;
    ret = sceSifCallRpc(&mc_cd, sceMcFuncNoFlush, 1, &mc_cmd, sizeof(mc_cmd),
                        mc_rdata, 4, 0, 0);
    if (!ret)
        mc_cur_cmd = sceMcFuncNoFlush;
    else
        SignalSema(mc_sema);
    return ret;
}

int sceMcSetFileInfo(int port, int slot, char *name, unsigned char *info, unsigned valid)
{
    int ret;

    if (PollSema(mc_sema) < 0)
        return -200;
    if (mc_cd.serve == 0) {
        SignalSema(mc_sema);
        return -100;
    }
    if (name == 0 || *name == '\0') {
        SignalSema(mc_sema);
        return -210;
    }
    valid &= 7;
    mc_name.port = port;
    mc_name.slot = slot;
    mc_name.flags = valid;
    memcpy(&mc_tbl, info, sizeof(sceMcTblGetDir));
    mc_name.table = &mc_tbl;
    strncpy(mc_name.name, name, 1023);
    mc_name.name[1023] = '\0';
    FlushCache(0);
    ret = sceSifCallRpc(&mc_cd, sceMcFuncNoFileInfo, 1, &mc_name, 1044, mc_rdata, 4, 0, 0);
    if (ret == 0)
        mc_cur_cmd = sceMcFuncNoFileInfo;
    else
        SignalSema(mc_sema);
    return ret;
}

int sceMcRename(int port, int slot, char *org, char *newname)
{
    int ret;

    if (PollSema(mc_sema) < 0)
        return -200;
    if (mc_cd.serve == 0) {
        SignalSema(mc_sema);
        return -100;
    }
    if (org == 0 || *org == '\0' || newname == 0) {
        SignalSema(mc_sema);
        return -210;
    }
    mc_name.port = port;
    mc_name.slot = slot;
    mc_name.flags = 0x10;
    strncpy(mc_name.name, org, 1023);
    mc_name.name[1023] = '\0';
    strncpy((char *)mc_tbl.EntryName, newname, 32);
    mc_tbl.EntryName[31] = '\0';
    mc_name.table = &mc_tbl;
    FlushCache(0);
    ret = sceSifCallRpc(&mc_cd, sceMcFuncNoFileInfo, 1, &mc_name, 1044, mc_rdata, 4, 0, 0);
    if (ret == 0)
        mc_cur_cmd = sceMcFuncNoRename;
    else
        SignalSema(mc_sema);
    return ret;
}

int sceMcUnformat(int port, int slot)
{
    int ret;
    if (PollSema(mc_sema) < 0)
        return -200;
    if (!mc_cd.serve) {
        SignalSema(mc_sema);
        return -100;
    }
    mc_cmd.slot = slot;
    mc_cmd.port = port;
    ret = sceSifCallRpc(&mc_cd, sceMcFuncNoUnformat, 1, &mc_cmd, sizeof(mc_cmd),
                        mc_rdata, 4, 0, 0);
    if (!ret)
        mc_cur_cmd = sceMcFuncNoUnformat;
    else
        SignalSema(mc_sema);
    return ret;
}

int sceMcGetEntSpace(int port, int slot, char *path)
{
    int ret;
    if (PollSema(mc_sema) < 0)
        return -200;
    if (!mc_cd.serve) {
        SignalSema(mc_sema);
        return -100;
    }
    if (!path || !*path) {
        SignalSema(mc_sema);
        return -210;
    }
    mc_name.port = port;
    mc_name.slot = slot;
    strncpy(mc_name.name, path, 1023);
    mc_name.name[1023] = 0;
    ret = sceSifCallRpc(&mc_cd, sceMcFuncNoEntSpace, 1, &mc_name, sizeof(mc_name),
                        mc_rdata, 4, 0, 0);
    if (!ret)
        mc_cur_cmd = sceMcFuncNoEntSpace;
    else
        SignalSema(mc_sema);
    return ret;
}
