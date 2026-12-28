#include "iop/sif.h"
#include "iop/stdio.h"
#include "iop/thbase.h"
#include "iop/types.h"
#include "sdk/padman/padman.h"

typedef struct {
    int thid;
    sceSifQueueData qd;
    sceSifServeData sd;
    u_int buf[32];
} pad_sif_server_t;

static pad_sif_server_t sif_servers[2];

static void *rpc_pad_init(u_int *p) {
    p[3] = padInit((void *)p[4]);
    return p;
}

static void *rpc_pad_end(u_int *p) {
    p[3] = padEnd();
    return p;
}

static void *rpc_pad_set_warning_level(u_int *p) {
    p[2] = padSetWarningLevel(p[1]);
    return p;
}

static void *rpc_pad_get_mod_version(u_int *p) {
    p[3] = padGetModVersion();
    return p;
}

static void *rpc_pad_port_open(u_int *p) {
    p[3] = padPortOpen(p[1], p[2], p[4], &p[5]);
    return p;
}

static void *rpc_pad_port_close(u_int *p) {
    p[3] = padPortClose(p[1], p[2], p[4]);
    return p;
}

static void *rpc_pad_info_act(u_int *p) {
    p[5] = padInfoAct(p[1], p[2], p[3], p[4]);
    return p;
}

static void *rpc_pad_info_comb(u_int *p) {
    p[5] = padInfoComb(p[1], p[2], p[3], p[4]);
    return p;
}

static void *rpc_pad_info_mode(u_int *p) {
    p[5] = padInfoMode(p[1], p[2], p[3], p[4]);
    return p;
}

static void *rpc_pad_set_main_mode(u_int *p) {
    p[5] = padSetMainMode(p[1], p[2], p[3], p[4]);
    return p;
}

static void *rpc_pad_set_act_direct(u_int *p) {
    p[5] = padSetActDirect(p[1], p[2], (u_char *)&p[3]);
    return p;
}

static void *rpc_pad_set_act_align(u_int *p) {
    p[5] = padSetActAlign(p[1], p[2], (u_char *)&p[3]);
    return p;
}

static void *rpc_pad_info_press_mode(u_int *p) {
    p[3] = padInfoPressMode(p[1], p[2]);
    return p;
}

static void *rpc_pad_set_button_info(u_int *p) {
    p[4] = padSetButtonInfo(p[1], p[2], p[3]);
    return p;
}

static void *rpc_pad_set_vref_param(u_int *p) {
    p[7] = padSetVrefParam(p[1], p[2], (u_char *)&p[3]);
    return p;
}

static void *rpc_pad_get_port_max(u_int *p) {
    p[3] = padGetPortMax();
    return p;
}

static void *rpc_pad_get_slot_max(u_int *p) {
    p[3] = padGetSlotMax(p[1]);
    return p;
}

static void *pad_rpc_handler(u_int fno, void *data, int size) {
    u_int *p = (u_int *)data;

    (void)fno;
    (void)size;
    switch (p[0]) {
    case 0x10:
        rpc_pad_init(p);
        break;
    case 0x0f:
        rpc_pad_end(p);
        break;
    case 0x12:
        rpc_pad_get_mod_version(p);
        break;
    case 0x01:
        rpc_pad_port_open(p);
        break;
    case 0x0e:
        rpc_pad_port_close(p);
        break;
    case 0x03:
        rpc_pad_info_act(p);
        break;
    case 0x04:
        rpc_pad_info_comb(p);
        break;
    case 0x05:
        rpc_pad_info_mode(p);
        break;
    case 0x06:
        rpc_pad_set_main_mode(p);
        break;
    case 0x07:
        rpc_pad_set_act_direct(p);
        break;
    case 0x08:
        rpc_pad_set_act_align(p);
        break;
    case 0x09:
        rpc_pad_info_press_mode(p);
        break;
    case 0x0a:
        rpc_pad_set_button_info(p);
        break;
    case 0x0b:
        rpc_pad_set_vref_param(p);
        break;
    case 0x0c:
        rpc_pad_get_port_max(p);
        break;
    case 0x0d:
        rpc_pad_get_slot_max(p);
        break;
    case 0x14:
        rpc_pad_set_warning_level(p);
        break;
    case 0x13:
        break;
    default:
        printf("invalid function code (%03x)\n", *(u_int *)data);
        break;
    }
    return data;
}

static void pad_rpc_thread(void *arg) {
    (void)arg;
    if (!sceSifCheckInit()) {
        printf("yet sif hasn't been init\n");
        sceSifInit();
    }
    sceSifInitRpc(0);
    sceSifSetRpcQueue(&sif_servers[0].qd, GetThreadId());
    sceSifRegisterRpc(&sif_servers[0].sd, 0x80000100, pad_rpc_handler,
                      sif_servers[0].buf, NULL, NULL, &sif_servers[0].qd);
    sceSifRpcLoop(&sif_servers[0].qd);
}

static void *pad_ext_rpc_handler(u_int fno, void *data, int size) {
    (void)fno;
    (void)size;
    printf("Extend Service : this service is not support\n");
    return data;
}

static void pad_ext_rpc_thread(void *arg) {
    (void)arg;
    if (!sceSifCheckInit()) {
        printf("yet sif hasn't been init\n");
        sceSifInit();
    }
    sceSifInitRpc(0);
    sceSifSetRpcQueue(&sif_servers[1].qd, GetThreadId());
    sceSifRegisterRpc(&sif_servers[1].sd, 0x80000101, pad_ext_rpc_handler,
                      sif_servers[1].buf, NULL, NULL, &sif_servers[1].qd);
    sceSifRpcLoop(&sif_servers[1].qd);
}

int pad_sif_init(int prio) {
    struct ThreadParam param;

    if (prio == 0) {
        prio = 46;
    }

    param.attr = TH_C;
    param.entry = pad_rpc_thread;
    param.initPriority = prio;
    param.stackSize = 0x800;
    sif_servers[0].thid = CreateThread(&param);
    if (sif_servers[0].thid == 0) {
        return 0;
    }
    StartThread(sif_servers[0].thid, NULL);

    param.attr = TH_C;
    param.entry = pad_ext_rpc_thread;
    param.initPriority = prio;
    param.stackSize = 0x800;
    sif_servers[1].thid = CreateThread(&param);
    if (sif_servers[1].thid == 0) {
        return 0;
    }
    StartThread(sif_servers[1].thid, NULL);

    return 1;
}
