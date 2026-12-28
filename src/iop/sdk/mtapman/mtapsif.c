#include "iop/sif.h"
#include "iop/stdio.h"
#include "iop/thbase.h"
#include "iop/types.h"
#include "sdk/mtapman/mtapman.h"

char mtapman_version_tag[16] = "PsIImtapman 2200";
static int priority_sif = 46;

static sceSifQueueData qd_open;
static sceSifQueueData qd_close;
static sceSifQueueData qd_getconn;
static sceSifQueueData qd_chpri;
static sceSifQueueData qd_getver;

static sceSifServeData sd_open;
static sceSifServeData sd_close;
static sceSifServeData sd_getconn;
static sceSifServeData sd_chpri;
static sceSifServeData sd_getver;

static int thid_open;
static int thid_close;
static int thid_getconn;
static int thid_chpri;
static int thid_getver;

static u_int rpc_buf[32];

int mtap_set_sif_priority(int pri) {
    priority_sif = pri;
    return 0;
}

int mtap_change_sif_priority(int pri) {
    int r;

    r = ChangeThreadPriority(thid_open, pri);
    if (r < 0) {
        return r;
    }
    r = ChangeThreadPriority(thid_close, pri);
    if (r < 0) {
        return r;
    }
    r = ChangeThreadPriority(thid_getconn, pri);
    if (r < 0) {
        return r;
    }
    r = ChangeThreadPriority(thid_chpri, pri);
    if (r < 0) {
        return r;
    }
    return 0;
}

static void *rpc_port_open(u_int fno, void *data, int size) {
    int *p = (int *)data;

    (void)fno;
    (void)size;
    p[1] = mtapPortOpen(p[0]);
    return data;
}

static void thread_port_open(void *arg) {
    (void)arg;
    if (!sceSifCheckInit()) {
        printf("yet sif hasn't been init\n");
        sceSifInit();
    }
    sceSifInitRpc(0);
    sceSifSetRpcQueue(&qd_open, GetThreadId());
    sceSifRegisterRpc(&sd_open, 0x80000901, rpc_port_open, rpc_buf, NULL, NULL, &qd_open);
    sceSifRpcLoop(&qd_open);
}

static void *rpc_port_close(u_int fno, void *data, int size) {
    int *p = (int *)data;

    (void)fno;
    (void)size;
    p[1] = mtapPortClose(p[0]);
    return data;
}

static void thread_port_close(void *arg) {
    (void)arg;
    if (!sceSifCheckInit()) {
        printf("yet sif hasn't been init\n");
        sceSifInit();
    }
    sceSifInitRpc(0);
    sceSifSetRpcQueue(&qd_close, GetThreadId());
    sceSifRegisterRpc(&sd_close, 0x80000902, rpc_port_close, rpc_buf, NULL, NULL, &qd_close);
    sceSifRpcLoop(&qd_close);
}

static void *rpc_get_connection(u_int fno, void *data, int size) {
    int *p = (int *)data;

    (void)fno;
    (void)size;
    p[1] = mtapGetConnection(p[0]);
    return data;
}

static void thread_get_connection(void *arg) {
    (void)arg;
    if (!sceSifCheckInit()) {
        printf("yet sif hasn't been init\n");
        sceSifInit();
    }
    sceSifInitRpc(0);
    sceSifSetRpcQueue(&qd_getconn, GetThreadId());
    sceSifRegisterRpc(&sd_getconn, 0x80000903, rpc_get_connection, rpc_buf, NULL, NULL, &qd_getconn);
    sceSifRpcLoop(&qd_getconn);
}

static void *rpc_change_priority(u_int fno, void *data, int size) {
    int *p = (int *)data;

    (void)fno;
    (void)size;
    if (p[0] < 9 || p[0] > 123) {
        printf("MTAPMAN:invalid priority_main %d\n", p[0]);
        p[2] = 0;
        return p;
    }
    if (p[1] < 9 || p[1] > 123) {
        printf("MTAPMAN:invalid priority_sif %d\n", p[1]);
        p[2] = 0;
        return p;
    }
    ChangeThreadPriority(TH_SELF, 8);
    if (mtap_change_main_priority(p[0]) < 0) {
        printf("MTAPMAN:error to set priority_main\n");
        p[2] = 0;
        return p;
    }
    if (mtap_change_sif_priority(p[1]) < 0) {
        printf("MTAPMAN:error to set priority_sif\n");
        p[2] = 0;
        return p;
    }
    p[2] = 1;
    return p;
}

static void thread_change_priority(void *arg) {
    (void)arg;
    if (!sceSifCheckInit()) {
        printf("yet sif hasn't been init\n");
        sceSifInit();
    }
    sceSifInitRpc(0);
    sceSifSetRpcQueue(&qd_chpri, GetThreadId());
    sceSifRegisterRpc(&sd_chpri, 0x80000904, rpc_change_priority, rpc_buf, NULL, NULL, &qd_chpri);
    sceSifRpcLoop(&qd_chpri);
}

static void *rpc_get_version(u_int fno, void *data, int size) {
    int *p = (int *)data;

    (void)fno;
    (void)size;
    p[0] = mtap_get_module_version();
    return data;
}

static void thread_get_version(void *arg) {
    (void)arg;
    if (!sceSifCheckInit()) {
        printf("yet sif hasn't been init\n");
        sceSifInit();
    }
    sceSifInitRpc(0);
    sceSifSetRpcQueue(&qd_getver, GetThreadId());
    sceSifRegisterRpc(&sd_getver, 0x80000905, rpc_get_version, rpc_buf, NULL, NULL, &qd_getver);
    sceSifRpcLoop(&qd_getver);
}

int mtap_init_sif_routines(void) {
    struct ThreadParam param;

    param.attr = TH_C;
    param.entry = thread_port_open;
    param.stackSize = 0x1000;
    param.initPriority = priority_sif;
    thid_open = CreateThread(&param);
    if (thid_open == 0) {
        return 0;
    }
    StartThread(thid_open, NULL);

    param.attr = TH_C;
    param.entry = thread_port_close;
    param.stackSize = 0x1000;
    param.initPriority = priority_sif;
    thid_close = CreateThread(&param);
    if (thid_close == 0) {
        return 0;
    }
    StartThread(thid_close, NULL);

    param.attr = TH_C;
    param.entry = thread_get_connection;
    param.stackSize = 0x1000;
    param.initPriority = priority_sif;
    thid_getconn = CreateThread(&param);
    if (thid_getconn == 0) {
        return 0;
    }
    StartThread(thid_getconn, NULL);

    param.attr = TH_C;
    param.entry = thread_change_priority;
    param.stackSize = 0x1000;
    param.initPriority = priority_sif;
    thid_chpri = CreateThread(&param);
    if (thid_chpri == 0) {
        return 0;
    }
    StartThread(thid_chpri, NULL);

    param.attr = TH_C;
    param.entry = thread_get_version;
    param.stackSize = 0x1000;
    param.initPriority = priority_sif;
    thid_getver = CreateThread(&param);
    if (thid_getver != 0) {
        StartThread(thid_getver, NULL);
    } else {
        return 0;
    }
    return 1;
}
