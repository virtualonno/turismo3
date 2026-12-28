#include "iop/intrman.h"
#include "iop/loadcore.h"
#include "iop/mcman.h"
#include "iop/mcserv.h"
#include "iop/sif.h"
#include "iop/stdio.h"
#include "iop/sysclib.h"
#include "iop/thbase.h"
#include "iop/thsemap.h"
#include "iop/types.h"

#define MCSERV_DEFAULT_PRIORITY 104
#define MCSERV_MIN_PRIORITY     9
#define MCSERV_MAX_PRIORITY     123
#define MCSERV_STACK_SIZE       0x1000
#define MCSERV_IOBUF_SIZE       0x2000

typedef struct {
    int fd;
    int port;
    int slot;
    int size;
    int offset;
    int origin;
    void *buffer;
    void *param;
    u_char data[16];
} mcDescParam_t;

typedef struct {
    int port;
    int slot;
    int flags;
    int maxent;
    void *table;
    char name[1024];
} mcNameParam_t;

typedef union {
    mcDescParam_t desc;
    mcNameParam_t name;
} mcRpcCmd_t;

typedef struct {
    union {
        int size1;
        int type;
    } u1;
    union {
        int size2;
        int free;
    } u2;
    void *dest1;
    void *dest2;
    u_char src1[64];
    u_char src2[64];
    int format;
    u_char pad[44];
} mcEndParam_t;

#ifdef VERSION_JP
char mcserv_version_tag[16] = "PsIImcserv  2232";
#else
char mcserv_version_tag[16] = "PsIImcserv  2240";
#endif

MODULE_ID("mcserv", 0x020d);

extern struct export_table _exp_mcserv;

static int mcserv_ret[4];
static u_char mcserv_iobuf[MCSERV_IOBUF_SIZE];
static mcRpcCmd_t mcserv_rpc_buf;
static int mcserv_thid;

static void mcserv_thread(void *arg);
static void *mcserv_rpc_handler(u_int fno, void *data, int size);
static int rpc_mc_init(mcDescParam_t *p);
static int rpc_mc_changethreadpriority(mcDescParam_t *p);
static int rpc_mc_getslotmax(mcDescParam_t *p);
static int rpc_mc_open(mcNameParam_t *p);
static int rpc_mc_close(mcDescParam_t *p);
static int rpc_mc_seek(mcDescParam_t *p);
static int rpc_mc_read(mcDescParam_t *p);
static int rpc_mc_write(mcDescParam_t *p);
static int rpc_mc_getdir(mcNameParam_t *p);
static int rpc_mc_chdir(mcNameParam_t *p);
static int rpc_mc_format(mcDescParam_t *p);
static int rpc_mc_unformat(mcDescParam_t *p);
static int rpc_mc_getinfo(mcDescParam_t *p);
static int rpc_mc_getentspace(mcNameParam_t *p);
static int rpc_mc_delete(mcNameParam_t *p);
static int rpc_mc_flush(mcDescParam_t *p);
static int rpc_mc_setfileinfo(mcNameParam_t *p);
static int rpc_mc_checkblock(mcDescParam_t *p);

int start(int argc, char *argv[]) {
    struct ThreadParam param;
    int pri;
    int i;

    if (RegisterLibraryEntries(&_exp_mcserv) != 0)
        return NO_RESIDENT_END;

    CpuEnableIntr();

    pri = MCSERV_DEFAULT_PRIORITY;
    for (i = 0; i < argc; i++) {
        if (strncmp("thpri=", argv[i], 6) == 0) {
            pri = strtol(argv[i] + 6, NULL, 10);
            if (pri < MCSERV_MIN_PRIORITY || pri > MCSERV_MAX_PRIORITY) {
                printf("mcserv.irx: thread prority definition ignored.\n");
                pri = MCSERV_DEFAULT_PRIORITY;
            }
        }
    }

    param.attr = TH_C;
    param.stackSize = MCSERV_STACK_SIZE;
    param.initPriority = pri;
    param.option = 0;
    param.entry = mcserv_thread;

    mcserv_thid = CreateThread(&param);
    StartThread(mcserv_thid, NULL);

    return RESIDENT_END;
}

int sceMcChangeThreadPriority(int priority) {
    struct ThreadInfo info;
    int r;

    if (priority < MCSERV_MIN_PRIORITY || priority > MCSERV_MAX_PRIORITY)
        return KE_ILLEGAL_PRIORITY;

    ReferThreadStatus(TH_SELF, &info);
    ChangeThreadPriority(TH_SELF, 8);
    if (mcserv_thid > 0) {
        r = ChangeThreadPriority(mcserv_thid, priority);
        if (r < 0)
            return r;
    }
    ChangeThreadPriority(TH_SELF, info.currentPriority);

    return 0;
}

static void mcserv_thread(void *arg) {
    sceSifQueueData qd;
    sceSifServeData sd;

    (void)arg;

    WaitSema(McGetSema());

    if (!sceSifCheckInit())
        sceSifInit();

    sceSifInitRpc(0);
    sceSifSetRpcQueue(&qd, GetThreadId());
    sceSifRegisterRpc(&sd, MCSERV_RPC_SID, mcserv_rpc_handler, &mcserv_rpc_buf,
                      NULL, NULL, &qd);
    sceSifRpcLoop(&qd);
}

static void *mcserv_rpc_handler(u_int fno, void *data, int size) {
    (void)data;
    (void)size;

    switch (fno) {
    case MC_RPCCMD_INIT:
        mcserv_ret[0] = rpc_mc_init(&mcserv_rpc_buf.desc);
        mcserv_ret[1] = Module.version;
        mcserv_ret[2] = McGetModuleInfo()->version;
        break;
    case MC_RPCCMD_OPEN:
        mcserv_ret[0] = rpc_mc_open(&mcserv_rpc_buf.name);
        break;
    case MC_RPCCMD_CLOSE:
        mcserv_ret[0] = rpc_mc_close(&mcserv_rpc_buf.desc);
        break;
    case MC_RPCCMD_READ:
        mcserv_ret[0] = rpc_mc_read(&mcserv_rpc_buf.desc);
        break;
    case MC_RPCCMD_WRITE:
        mcserv_ret[0] = rpc_mc_write(&mcserv_rpc_buf.desc);
        break;
    case MC_RPCCMD_SEEK:
        mcserv_ret[0] = rpc_mc_seek(&mcserv_rpc_buf.desc);
        break;
    case MC_RPCCMD_GET_DIR:
        mcserv_ret[0] = rpc_mc_getdir(&mcserv_rpc_buf.name);
        break;
    case MC_RPCCMD_FORMAT:
        mcserv_ret[0] = rpc_mc_format(&mcserv_rpc_buf.desc);
        break;
    case MC_RPCCMD_UNFORMAT:
        mcserv_ret[0] = rpc_mc_unformat(&mcserv_rpc_buf.desc);
        break;
    case MC_RPCCMD_GET_INFO:
        mcserv_ret[0] = rpc_mc_getinfo(&mcserv_rpc_buf.desc);
        break;
    case MC_RPCCMD_DELETE:
        mcserv_ret[0] = rpc_mc_delete(&mcserv_rpc_buf.name);
        break;
    case MC_RPCCMD_FLUSH:
        mcserv_ret[0] = rpc_mc_flush(&mcserv_rpc_buf.desc);
        break;
    case MC_RPCCMD_CH_DIR:
        mcserv_ret[0] = rpc_mc_chdir(&mcserv_rpc_buf.name);
        break;
    case MC_RPCCMD_SET_INFO:
        mcserv_ret[0] = rpc_mc_setfileinfo(&mcserv_rpc_buf.name);
        break;
    case MC_RPCCMD_GET_ENT:
        mcserv_ret[0] = rpc_mc_getentspace(&mcserv_rpc_buf.name);
        break;
    case MC_RPCCMD_CHECK_BLOCK:
        mcserv_ret[0] = rpc_mc_checkblock(&mcserv_rpc_buf.desc);
        break;
    case MC_RPCCMD_CHG_PRIO:
        mcserv_ret[0] = rpc_mc_changethreadpriority(&mcserv_rpc_buf.desc);
        break;
    case MC_RPCCMD_GET_SLOT_MAX:
        mcserv_ret[0] = rpc_mc_getslotmax(&mcserv_rpc_buf.desc);
        break;
    }

    McReplaceBadBlock();
    SignalSema(McGetSema());

    return mcserv_ret;
}

static int rpc_mc_init(mcDescParam_t *p) {
    return McRetOnly(p->fd);
}

static int rpc_mc_changethreadpriority(mcDescParam_t *p) {
    int pri;

    pri = p->origin;
    if (pri < MCSERV_MIN_PRIORITY || pri > MCSERV_MAX_PRIORITY)
        return KE_ILLEGAL_PRIORITY;

    ChangeThreadPriority(TH_SELF, pri);
    return 0;
}

static int rpc_mc_getslotmax(mcDescParam_t *p) {
    return McGetSlotMax(p->port);
}

static int rpc_mc_open(mcNameParam_t *p) {
    return McOpen(p->port, p->slot, p->name, p->flags);
}

static int rpc_mc_close(mcDescParam_t *p) {
    return McClose(p->fd);
}

static int rpc_mc_seek(mcDescParam_t *p) {
    return McSeek(p->fd, p->offset, p->origin);
}

static int rpc_mc_read(mcDescParam_t *p) {
    mcEndParam_t endparam;
    sceSifDmaData dma;
    int oldstat;
    int total;
    int size;
    int rsize;
    int r;
    u_int ee_addr;
    u_int dma_id;

    ee_addr = (u_int)p->buffer;
    total = 0;
    endparam.dest1 = NULL;
    endparam.dest2 = NULL;
    endparam.u2.size2 = 0;
    endparam.u1.size1 = 0;

    size = p->size;
    r = 0;

    if (size <= 64) {
        endparam.u1.size1 = size;
    } else {
        endparam.u1.size1 = (((ee_addr - 1) & ~63U) + 64) - ee_addr;
    }

    size -= endparam.u1.size1;
    endparam.u2.size2 = size & 63;
    size -= endparam.u2.size2;
    if (endparam.u2.size2 != 0) {
        endparam.dest2 = (void *)(ee_addr + endparam.u1.size1 + size);
    }

    if (endparam.u1.size1 != 0) {
        r = McRead(p->fd, endparam.src1, endparam.u1.size1);
        if (r < 0) {
            endparam.u1.size1 = 0;
            endparam.u2.size2 = 0;
            goto dma_endparam;
        }
        total = r;
        endparam.dest1 = (void *)ee_addr;
        ee_addr += total;
        if (endparam.u1.size1 != total) {
            endparam.u1.size1 = total;
            endparam.u2.size2 = 0;
            r = 0;
            goto dma_endparam;
        }
        r = 0;
    }

    while (size != 0) {
        rsize = (size <= MCSERV_IOBUF_SIZE) ? size : MCSERV_IOBUF_SIZE;
        r = McRead(p->fd, mcserv_iobuf, rsize);
        if (r < 0) {
            endparam.u2.size2 = 0;
            goto dma_endparam;
        }
        if (r != rsize) {
            endparam.u2.size2 = r & 63;
            if (endparam.u2.size2 != 0) {
                endparam.dest2 = (void *)(ee_addr + (r & ~63));
                memcpy(endparam.src2, mcserv_iobuf + (r & ~63), endparam.u2.size2);
            }
            if (r != endparam.u2.size2) {
                dma.data = (u_int)mcserv_iobuf;
                dma.addr = ee_addr;
                dma.size = r - endparam.u2.size2;
                dma.mode = 0;
                CpuSuspendIntr(&oldstat);
                sceSifSetDma(&dma, 1);
                CpuResumeIntr(oldstat);
            }
        } else {
            dma.data = (u_int)mcserv_iobuf;
            dma.addr = ee_addr;
            dma.size = r;
            dma.mode = 0;
            CpuSuspendIntr(&oldstat);
            sceSifSetDma(&dma, 1);
            CpuResumeIntr(oldstat);
        }
        total += r;
        size -= r;
        ee_addr += r;
        if (r != rsize) {
            r = 0;
            goto dma_endparam;
        }
        r = 0;
    }

    if (endparam.u2.size2 != 0) {
        r = McRead(p->fd, endparam.src2, endparam.u2.size2);
        if (r < 0) {
            endparam.u2.size2 = 0;
            goto dma_endparam;
        }
        total += r;
        endparam.u2.size2 = r;
        r = 0;
    }

dma_endparam:
    dma.data = (u_int)&endparam;
    dma.addr = (u_int)p->param;
    dma.size = sizeof(endparam);
    dma.mode = 0;
    CpuSuspendIntr(&oldstat);
    dma_id = sceSifSetDma(&dma, 1);
    CpuResumeIntr(oldstat);

    while (sceSifDmaStat(dma_id) >= 0)
        DelayThread(100);

    if (r != 0)
        return r;
    return total;
}

static int rpc_mc_write(mcDescParam_t *p) {
    sceSifReceiveData rd;
    int total;
    int wsize;
    int r;

    total = 0;
    if (p->origin != 0) {
        r = McWrite(p->fd, p->data, p->origin);
        if (r != p->origin)
            return r;
        total = r;
    }

    while (p->size != 0) {
        if (p->size > MCSERV_IOBUF_SIZE)
            wsize = MCSERV_IOBUF_SIZE;
        else
            wsize = p->size;

        sceSifGetOtherData(&rd, p->buffer, mcserv_iobuf, wsize, 0);
        r = McWrite(p->fd, mcserv_iobuf, wsize);
        if (r != wsize) {
            if (r >= 0)
                return r + total;
            return r;
        }
        total += wsize;
        p->size -= wsize;
        p->buffer = (u_char *)p->buffer + wsize;
    }

    return total;
}

static int rpc_mc_getdir(mcNameParam_t *p) {
    sceSifDmaData dma;
    int oldstat;
    int flags;
    int count;
    u_int dma_id;
    int r;

    count = 0;
    dma_id = 0;
    flags = p->flags;

    if (p->maxent < 0) {
        return McGetDir(p->port, p->slot, p->name, flags, -1, NULL);
    }

    while (p->maxent--) {
        r = McGetDir(p->port, p->slot, p->name, flags, 1, (sceMcTblGetDir *)mcserv_iobuf);
        if (r < 0)
            return r;
        if (r == 0)
            break;

        dma.data = (u_int)mcserv_iobuf;
        dma.addr = (u_int)p->table;
        dma.size = sizeof(sceMcTblGetDir);
        dma.mode = 0;

        CpuSuspendIntr(&oldstat);
        dma_id = sceSifSetDma(&dma, 1);
        CpuResumeIntr(oldstat);

        count++;
        flags = 1;
        p->table = (u_char *)p->table + sizeof(sceMcTblGetDir);
    }

    if (dma_id != 0) {
        while (sceSifDmaStat(dma_id) >= 0)
            DelayThread(100);
    }

    return count;
}

static int rpc_mc_chdir(mcNameParam_t *p) {
    sceSifDmaData dma;
    int oldstat;
    int ret;
    u_int dma_id;

    ret = McChDir(p->port, p->slot, p->name, (char *)mcserv_iobuf);

    dma.data = (u_int)mcserv_iobuf;
    dma.addr = (u_int)p->table;
    dma.size = 1024;
    dma.mode = 0;

    CpuSuspendIntr(&oldstat);
    dma_id = sceSifSetDma(&dma, 1);
    CpuResumeIntr(oldstat);

    while (sceSifDmaStat(dma_id) >= 0)
        DelayThread(100);

    return ret;
}

static int rpc_mc_format(mcDescParam_t *p) {
    return McFormat(p->port, p->slot);
}

static int rpc_mc_unformat(mcDescParam_t *p) {
    return McUnformat(p->port, p->slot);
}

static int rpc_mc_getinfo(mcDescParam_t *p) {
    mcEndParam_t endparam;
    sceSifDmaData dma;
    int oldstat;
    int ret;
    int r;
    u_int dma_id;

    r = 0;
    ret = McDetectCard2(p->port, p->slot);

    if (p->origin != 0) {
        endparam.u1.type = McGetMcType(p->port, p->slot);
    }

    if (ret < -1) {
        endparam.u2.free = 0;
        endparam.format = 0;
    } else {
        if (p->offset != 0) {
            r = McGetFreeClusters(p->port, p->slot);
            if (r < 0) {
                r = -11;
                endparam.u2.free = 0;
                endparam.u1.type = 0;
                endparam.format = 0;
            } else {
                endparam.u2.free = r;
            }
        }

        if (p->size != 0 && r >= 0) {
            endparam.format = (McGetFormat(p->port, p->slot) > 0);
        }
    }

    dma.data = (u_int)&endparam;
    dma.addr = (u_int)p->param;
    dma.size = sizeof(endparam);
    dma.mode = 0;

    CpuSuspendIntr(&oldstat);
    dma_id = sceSifSetDma(&dma, 1);
    CpuResumeIntr(oldstat);

    while (sceSifDmaStat(dma_id) >= 0)
        DelayThread(100);

    if (r < 0)
        return r;
    return ret;
}

static int rpc_mc_getentspace(mcNameParam_t *p) {
    return McGetEntSpace(p->port, p->slot, p->name);
}

static int rpc_mc_delete(mcNameParam_t *p) {
    return McDelete(p->port, p->slot, p->name, p->flags);
}

static int rpc_mc_flush(mcDescParam_t *p) {
    return McFlush(p->fd);
}

static int rpc_mc_setfileinfo(mcNameParam_t *p) {
    sceSifReceiveData rd;

    sceSifGetOtherData(&rd, p->table, mcserv_iobuf, sizeof(sceMcTblGetDir), 0);
    return McSetFileInfo(p->port, p->slot, p->name, (sceMcTblGetDir *)mcserv_iobuf, p->flags);
}

static int rpc_mc_checkblock(mcDescParam_t *p) {
    return McCheckBlock(p->port, p->slot, p->offset);
}
