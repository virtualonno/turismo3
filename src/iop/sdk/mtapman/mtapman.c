#include "iop/loadcore.h"
#include "iop/sio2man.h"
#include "iop/stdio.h"
#include "iop/sysclib.h"
#include "iop/thbase.h"
#include "iop/thevent.h"
#include "iop/types.h"
#include "sdk/mtapman/mtapman.h"

MODULE_ID("multitap_manager", 0x0301);

extern struct export_table _exp_mtapman;

typedef struct {
    u_int pad : 16;
    u_int b0 : 1;
    u_int b1 : 1;
    u_int b2 : 1;
    u_int b3 : 1;
    u_int b4 : 1;
    u_int b5 : 1;
    u_int b6 : 1;
    u_int b7 : 1;
    u_int b8 : 1;
    u_int b9 : 1;
    u_int b10 : 1;
    u_int b11 : 1;
    u_int b12 : 1;
    u_int b13 : 1;
    u_int b14 : 1;
    u_int b15 : 1;
} sio2_stat6c_bits_t;

typedef union {
    u_int raw;
    struct {
        u_int port : 2;
        u_int pad1 : 4;
        u_int flag : 1;
        u_int pad2 : 1;
        u_int tx : 9;
        u_int pad3 : 1;
        u_int rx : 9;
        u_int pad4 : 5;
    } b;
} mtap_regdata_t;

typedef union {
    u_int raw;
    struct {
        u_char attn_low;
        u_char attn_high;
        u_char baud_div;
        u_char ack_wait;
    } b;
} mtap_port_ctrl1_t;

typedef union {
    u_int raw;
    struct {
        u_short baud;
        u_char mode;
        u_char reserved;
    } b;
} mtap_port_ctrl2_t;

typedef struct {
    u_int stat6c;
    mtap_port_ctrl1_t port_ctrl1[4];
    mtap_port_ctrl2_t port_ctrl2[4];
    u_int stat70;
    mtap_regdata_t regdata[16];
    u_int stat74;
    int in_size;
    int out_size;
    u_char *in;
    u_char *out;
    sio2_dma_arg_t in_dma;
    sio2_dma_arg_t out_dma;
} mtap_sio2_td_t;

typedef struct {
    int slot[4];
    int res[4];
} mtap_change_slot_arg_t;

typedef struct {
    int ef;
    int thid;
    int priority;
    int opened[4];
    int connected[4];
    int slot_max[4];
    union {
        sio2_transfer_data_t raw;
        mtap_sio2_td_t bits;
    } td;
    u_char in_buf[256];
    u_char out_buf[256];
} mtap_work_t;

static mtap_work_t mtap_work;

static void dprintf(const char *fmt, ...) {
}

static int check_stat6c(int idx, sio2_transfer_data_t *td) {
    sio2_stat6c_bits_t *bits = (sio2_stat6c_bits_t *)&td->stat6c;
    int ret = 0;

    switch (idx) {
    case 0:
        ret = bits->b0;
        break;
    case 1:
        ret = bits->b1;
        break;
    case 2:
        ret = bits->b2;
        break;
    case 3:
        ret = bits->b3;
        break;
    case 4:
        ret = bits->b4;
        break;
    case 5:
        ret = bits->b5;
        break;
    case 6:
        ret = bits->b6;
        break;
    case 7:
        ret = bits->b7;
        break;
    case 8:
        ret = bits->b8;
        break;
    case 9:
        ret = bits->b9;
        break;
    case 10:
        ret = bits->b10;
        break;
    case 11:
        ret = bits->b11;
        break;
    case 12:
        ret = bits->b12;
        break;
    case 13:
        ret = bits->b13;
        break;
    case 14:
        ret = bits->b14;
        break;
    case 15:
        ret = bits->b15;
        break;
    }

    return ret;
}

static void prepare_get_slot_cmd(int port, int reg_idx) {
    int p;
    int in_off;
    int i;

    p = port | 2;
    mtap_work.td.bits.port_ctrl1[p].raw = 0;
    mtap_work.td.bits.port_ctrl1[p].b.attn_low = 5;
    mtap_work.td.bits.port_ctrl1[p].b.attn_high = 5;
    mtap_work.td.bits.port_ctrl1[p].b.baud_div = 2;
    mtap_work.td.bits.port_ctrl1[p].b.ack_wait = 0xff;

    mtap_work.td.bits.port_ctrl2[p].raw = 0;
    mtap_work.td.bits.port_ctrl2[p].b.baud = 0x64;
    mtap_work.td.bits.port_ctrl2[p].b.mode = 3;

    mtap_work.td.raw.regdata[reg_idx] = (p & 3) | 0x00180640;

    in_off = mtap_work.td.raw.in_size;
    for (i = 0; i < 6; i++) {
        mtap_work.td.raw.in[in_off + i] = 0;
    }
    mtap_work.td.raw.in[in_off] = 0x21;
    if (port == 0 || port == 1) {
        mtap_work.td.raw.in[in_off + 1] = 0x12;
    } else {
        mtap_work.td.raw.in[in_off + 1] = 0x13;
    }

    mtap_work.td.raw.in_size += 6;
    mtap_work.td.raw.out_size += 6;
    mtap_work.td.raw.in_dma.addr = NULL;
    mtap_work.td.raw.out_dma.addr = NULL;
}

static int parse_get_slot_reply(int idx) {
    int ret;
    int i;

    if (check_stat6c(idx, &mtap_work.td.raw) == 1) {
        ret = -1;
    } else if (mtap_work.td.raw.out[5] == 0x66) {
        ret = -2;
    } else {
        ret = mtap_work.td.raw.out[3];
    }

    for (i = 0; i < 250; i++) {
        mtap_work.td.raw.out[i] = mtap_work.td.raw.out[i + 6];
    }
    mtap_work.td.raw.out_size -= 6;
    return ret;
}

static int get_slot_number(int port, int max_retry) {
    int retry;
    int ret;
    int i;
    int r;

    if (port < 0 || port >= 4) {
        return -3;
    }
    if (mtap_work.opened[port] == 0) {
        return -4;
    }

    retry = 0;
    ret = -4;
    do {
        sio2_mtap_transfer_init();
        mtap_work.td.raw.in_size = 0;
        mtap_work.td.raw.out_size = 0;
        for (i = 0; i < 16; i++) {
            mtap_work.td.raw.regdata[i] = 0;
        }
        prepare_get_slot_cmd(port, 0);
        sio2_transfer(&mtap_work.td.raw);
        r = parse_get_slot_reply(0);
        if (r == -2) {
            ret = -4;
            sio2_transfer_reset();
            break;
        }
        if (r >= 0) {
            ret = r;
            sio2_transfer_reset();
            break;
        }
        retry++;
        dprintf("get_slot_number retry %d\n", retry);
        sio2_transfer_reset();
    } while (retry <= max_retry);

    return ret;
}

static int change_slot_hw(int port, int slot) {
    int retry;
    int p;
    int i;

    retry = 0;
    do {
        p = port | 2;
        mtap_work.td.bits.port_ctrl1[p].raw = 0;
        mtap_work.td.bits.port_ctrl1[p].b.baud_div = 2;
        mtap_work.td.bits.port_ctrl1[p].b.ack_wait = 0xff;

        mtap_work.td.bits.port_ctrl2[p].raw = 0;
        mtap_work.td.bits.port_ctrl2[p].b.baud = 0x64;
        mtap_work.td.bits.port_ctrl2[p].b.mode = 3;

        mtap_work.td.bits.port_ctrl1[p].b.attn_low = 5;
        mtap_work.td.bits.port_ctrl1[p].b.attn_high = 5;

        mtap_work.td.bits.regdata[0].raw = 0;
        mtap_work.td.bits.regdata[0].b.port = p;
        mtap_work.td.bits.regdata[0].b.flag = 1;
        mtap_work.td.bits.regdata[0].b.tx = 7;
        mtap_work.td.bits.regdata[0].b.rx = 7;
        mtap_work.td.raw.regdata[1] = 0;

        for (i = 0; i < 7; i++) {
            mtap_work.td.raw.in[i] = 0;
        }
        mtap_work.td.raw.in[0] = 0x21;
        if (port == 0 || port == 1) {
            mtap_work.td.raw.in[1] = 0x21;
        } else {
            mtap_work.td.raw.in[1] = 0x22;
        }
        mtap_work.td.raw.in[2] = (u_char)slot;

        mtap_work.td.raw.in_size = 7;
        mtap_work.td.raw.out_size = 7;
        mtap_work.td.raw.in_dma.addr = NULL;
        mtap_work.td.raw.out_dma.addr = NULL;

        sio2_transfer(&mtap_work.td.raw);
        if (check_stat6c(0, &mtap_work.td.raw) == 1) {
            retry++;
        } else if (mtap_work.td.raw.out[5] == 0x66) {
            retry++;
        } else {
            break;
        }
    } while (retry < 10);

    return retry < 10;
}

static int sio2_mtap_change_slot_cb(int *arg) {
    int i;

    for (i = 0; i < 4; i++) {
        if (arg[i] == -1) {
            arg[i + 4] = 0;
        } else if (arg[i] < 0) {
            arg[i + 4] = -1;
        } else if (mtap_work.opened[i] == 0) {
            if (arg[i] == 0) {
                arg[i + 4] = 1;
            } else {
                arg[i + 4] = -1;
            }
        } else if (mtap_work.connected[i] == 0) {
            if (arg[i] == 0) {
                arg[i + 4] = 1;
            } else {
                arg[i + 4] = -1;
            }
        } else if (arg[i] >= mtap_work.slot_max[i]) {
            arg[i + 4] = -1;
        } else {
            if (change_slot_hw(i, arg[i]) == 1) {
                arg[i + 4] = 1;
            } else {
                arg[i + 4] = -1;
                mtap_work.connected[i] = 0;
            }
        }
    }

    for (i = 0; i < 4; i++) {
        if (arg[i + 4] < 0) {
            return 0;
        }
    }
    return 1;
}

static void mtap_main_thread(void *arg) {
    u_long res;
    int i;
    int r;

    (void)arg;
    while (1) {
        WaitEventFlag(mtap_work.ef, 3, WEF_OR | WEF_CLEAR, &res);
        if (res & 2) {
            SetEventFlag(mtap_work.ef, 4);
            ExitThread();
        }
        for (i = 0; i < 4; i++) {
            if (mtap_work.opened[i] == 1) {
                if (mtap_work.connected[i] == 1) {
                    r = get_slot_number(i, 10);
                } else {
                    r = get_slot_number(i, 0);
                }
                if (r >= 0) {
                    mtap_work.connected[i] = 1;
                    mtap_work.slot_max[i] = r;
                } else {
                    mtap_work.connected[i] = 0;
                    mtap_work.slot_max[i] = 1;
                }
            }
        }
    }
}

static int sio2_mtap_get_slot_max_cb(int port) {
    return mtap_work.slot_max[port];
}

static int sio2_mtap_get_slot_max2_cb(int port) {
    return mtap_work.slot_max[port];
}

static void sio2_mtap_update_slots_cb(void) {
    SetEventFlag(mtap_work.ef, 1);
}

int start(int argc, char *argv[]) {
    struct EventFlagParam ef_param;
    struct ThreadParam th_param;
    int i;

    if (RegisterLibraryEntries(&_exp_mtapman) != 0) {
        return NO_RESIDENT_END;
    }

    mtap_work.priority = 20;
    for (i = 1; i < argc; i++) {
        if (strncmp("thpri=", argv[i], 6) == 0) {
            int pri_sif = -1;
            int pri_main = -1;
            char *p = argv[i] + 6;

            if (isdigit(*p)) {
                pri_main = strtol(p, NULL, 10);
            }
            while (isdigit(*p)) {
                p++;
            }
            if (*p == ',') {
                if (isdigit(p[1])) {
                    pri_sif = strtol(p + 1, NULL, 10);
                }
            }
            if (pri_main < 9 || pri_main > 123) {
                printf("MTAPMAN:invalid priority_main %d\n", pri_main);
                return NO_RESIDENT_END;
            }
            if (pri_sif < 9 || pri_sif > 123) {
                printf("MTAPMAN:invalid priority_sif %d\n", pri_sif);
                return NO_RESIDENT_END;
            }
            mtap_work.priority = pri_main;
            mtap_set_sif_priority(pri_sif);
        }
    }

    if (!mtap_init_sif_routines()) {
        dprintf("fail to launch sif routines\n");
        return NO_RESIDENT_END;
    }

    ef_param.attr = EA_MULTI;
    ef_param.initPattern = 0;
    mtap_work.ef = CreateEventFlag(&ef_param);
    if (mtap_work.ef <= 0) {
        dprintf("cannot create event flag %d\n", mtap_work.ef);
        return NO_RESIDENT_END;
    }

    th_param.attr = TH_C;
    th_param.entry = mtap_main_thread;
    th_param.stackSize = 0x800;
    th_param.initPriority = mtap_work.priority;
    mtap_work.thid = CreateThread(&th_param);
    if (mtap_work.thid <= 0) {
        dprintf("cannot create thread %d\n", mtap_work.thid);
        return NO_RESIDENT_END;
    }

    StartThread(mtap_work.thid, NULL);

    for (i = 0; i < 4; i++) {
        mtap_work.opened[i] = 0;
        mtap_work.connected[i] = 0;
        mtap_work.slot_max[i] = 1;
    }

    sio2_mtap_change_slot_set(sio2_mtap_change_slot_cb);
    sio2_mtap_get_slot_max_set(sio2_mtap_get_slot_max_cb);
    sio2_mtap_get_slot_max2_set(sio2_mtap_get_slot_max2_cb);
    sio2_mtap_update_slots_set(sio2_mtap_update_slots_cb);

    mtap_work.td.raw.in = mtap_work.in_buf;
    mtap_work.td.raw.out = mtap_work.out_buf;

    return RESIDENT_END;
}

void mtap_shutdown(void) {
    int i;

    sio2_mtap_change_slot_set(NULL);
    sio2_mtap_get_slot_max_set(NULL);
    sio2_mtap_get_slot_max2_set(NULL);
    sio2_mtap_update_slots_set(NULL);

    for (i = 0; i < 4; i++) {
        mtap_work.opened[i] = 0;
        mtap_work.connected[i] = 0;
        mtap_work.slot_max[i] = 1;
    }
}

int mtapPortOpen(int port) {
    int r;

    if (port < 0 || port >= 4) {
        return 0;
    }
    mtap_work.opened[port] = 1;
    r = get_slot_number(port, 10);
    if (r >= 0) {
        mtap_work.connected[port] = 1;
        mtap_work.slot_max[port] = r;
    } else {
        mtap_work.connected[port] = 0;
        mtap_work.slot_max[port] = 1;
    }
    return 1;
}

int mtapPortClose(int port) {
    mtap_work.opened[port] = 0;
    mtap_work.connected[port] = 0;
    return 1;
}

int mtapGetConnection(int port) {
    return mtap_work.connected[port];
}

int mtapGetSlotNumber(int port) {
    int r;

    if (port < 0 || port >= 4) {
        return -1;
    }
    if (mtap_work.opened[port] != 1) {
        return 1;
    }
    r = get_slot_number(port, 10);
    if (r >= 0) {
        return r;
    }
    return 1;
}

int mtapChangeSlot(int port, int slot) {
    mtap_change_slot_arg_t arg;
    int i;

    if (port < 0 || port >= 4) {
        return 0;
    }
    if (mtap_work.opened[port] == 1) {
        for (i = 0; i < 4; i++) {
            arg.slot[i] = -1;
        }
        arg.slot[port] = slot;
        sio2_mtap_transfer_init();
        sio2_mtap_change_slot_cb(arg.slot);
        sio2_transfer_reset();
        if (arg.res[port] < 0) {
            dprintf("fail to change slot\n");
            return 0;
        }
        dprintf("change slot complete\n");
        return 1;
    } else {
        dprintf("mtapman doesn't work\n");
        return 1;
    }
}

int mtap_change_main_priority(int pri) {
    int r;

    r = ChangeThreadPriority(mtap_work.thid, pri);
    if (r < 0) {
        return r;
    }
    return 0;
}

int mtap_get_module_version(void) {
    return Module.version;
}
