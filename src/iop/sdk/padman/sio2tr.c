#include "iop/sio2man.h"
#include "iop/types.h"
#include "sdk/padman/padman.h"

typedef struct {
    int enable;
    int reserved[2];
    int stat70;
    int tx_size;
    int rx_size;
    u_char tx_buf[32];
    u_char rx_buf[32];
    u_int ctrl1;
    u_int ctrl2;
    u_int regdata;
    int err;
} sio2_slot_t;

typedef struct {
    int slot[4];
    int res[4];
} mtap_slot_arg_t;

static sio2_slot_t sio2_slots[2][4];
static sio2_transfer_data_t sio2_td;
static mtap_slot_arg_t mtap_slot_arg;
static u_char sio2_in_buf[256];
static u_char sio2_out_buf[256];

static int transfer_count = 0;

static int check_stat6c(int idx, sio2_transfer_data_t *td) {
    return (td->stat6c & (0x10000 << idx)) != 0;
}

void sio2tr_init(void) {
    int port, slot;

    for (port = 0; port < 2; port++) {
        for (slot = 0; slot < 4; slot++) {
            sio2_slots[port][slot].enable = 0;
        }
        sio2_slots[port][slot].stat70 = 0;
    }
    sio2_td.in = sio2_in_buf;
    sio2_td.out = sio2_out_buf;
}

int sio2tr_set_enable(int port, int slot, int enable) {
    int old = sio2_slots[port][slot].enable;
    sio2_slots[port][slot].enable = enable;
    return old;
}

int sio2tr_get_enable(int port, int slot) {
    return sio2_slots[port][slot].enable;
}

int sio2tr_set_stat70(int port, int slot, int flag) {
    int old = sio2_slots[port][slot].stat70;
    sio2_slots[port][slot].stat70 = flag;
    return old;
}

int sio2tr_get_stat70(int port, int slot) {
    return sio2_slots[port][slot].stat70;
}

static int pack_transfer(int idx, int port, int slot) {
    int i;

    for (i = 0; i < sio2_slots[port][slot].tx_size; i++) {
        sio2_td.in[sio2_td.in_size++] = sio2_slots[port][slot].tx_buf[i];
    }
    sio2_td.out_size += sio2_slots[port][slot].rx_size;
    sio2_td.port_ctrl1[port] = sio2_slots[port][slot].ctrl1;
    sio2_td.port_ctrl2[port] = sio2_slots[port][slot].ctrl2;
    sio2_td.regdata[idx++] = (sio2_slots[port][slot].regdata & ~3u) | (port & 3);
    sio2_td.regdata[idx] = 0;
    return idx;
}

typedef struct {
    u_int pad0 : 13;
    u_int err13 : 1;
    u_int pad1 : 18;
} sio2_stat6c_err_t;

static int unpack_transfer(int idx, int port, int slot) {
    int i;
    sio2_stat6c_err_t *s6c = (sio2_stat6c_err_t *)&sio2_td.stat6c;

    if (s6c->err13 == 1) {
        sio2_slots[port][slot].err = 1;
        return 0;
    }
    if (check_stat6c(idx, &sio2_td) == 1) {
        sio2_slots[port][slot].err = 1;
        return 0;
    }
    sio2_slots[port][slot].err = 0;
    for (i = 0; i < sio2_slots[port][slot].rx_size; i++) {
        sio2_slots[port][slot].rx_buf[i] = sio2_td.out[sio2_td.out_size++];
    }
    return 1;
}

static int transfer_slot(int slot) {
    int p1_active = 0;
    int p0_active = 0;
    int p1_idx = 0;
    int p0_idx = 0;
    int idx = 0;
    u_int stat70;

    sio2_td.in_size = 0;
    sio2_td.out_size = 0;
    sio2_td.out_dma.addr = NULL;
    sio2_td.in_dma.addr = NULL;

    stat70 = sio2_stat70_get();
    sio2tr_set_stat70(0, slot, (stat70 >> 4) & 1);
    sio2tr_set_stat70(1, slot, (stat70 >> 5) & 1);

    if (sio2_slots[0][slot].enable == 1 && mtap_slot_arg.res[0] == 1) {
        p0_active = 1;
        p0_idx = idx;
        idx = pack_transfer(idx, 0, slot);
    }
    if (sio2_slots[1][slot].enable == 1 && mtap_slot_arg.res[1] == 1) {
        p1_active = 1;
        p1_idx = idx;
        idx = pack_transfer(idx, 1, slot);
    }
    if (sio2_slots[0][slot].enable == 1 && mtap_slot_arg.res[0] != 1) {
        sio2_slots[0][slot].err = 10;
    }
    if (sio2_slots[1][slot].enable == 1 && mtap_slot_arg.res[1] != 1) {
        sio2_slots[1][slot].err = 10;
    }
    if (idx == 0) {
        return 0;
    }

    sio2_transfer(&sio2_td);
    sio2_td.out_size = 0;
    if (p0_active == 1) {
        unpack_transfer(p0_idx, 0, slot);
        sio2_td.out_size = sio2_slots[0][slot].rx_size;
    }
    if (p1_active == 1) {
        unpack_transfer(p1_idx, 1, slot);
        sio2_td.out_size = sio2_slots[1][slot].rx_size;
    }
    return 1;
}

static int change_mtap_slot(int slot) {
    mtap_slot_arg.slot[0] = -1;
    mtap_slot_arg.slot[1] = -1;
    mtap_slot_arg.slot[2] = -1;
    mtap_slot_arg.slot[3] = -1;

    if (sio2_slots[0][slot].enable == 0 && sio2_slots[1][slot].enable == 0) {
        return 0;
    }
    if (sio2_slots[0][slot].enable == 1) {
        mtap_slot_arg.slot[0] = slot;
    }
    if (sio2_slots[1][slot].enable == 1) {
        mtap_slot_arg.slot[1] = slot;
    }
    sio2_mtap_change_slot(mtap_slot_arg.slot);
    return 1;
}

int sio2tr_transfer(void) {
    int slot;

    sio2_pad_transfer_init();
    transfer_count++;
    for (slot = 0; slot < 4; slot++) {
        if (sio2_slots[0][slot].enable == 1 || sio2_slots[1][slot].enable == 1) {
            change_mtap_slot(slot);
            transfer_slot(slot);
        }
    }
    change_mtap_slot(0);
    sio2_transfer_reset();
    return 1;
}

int sio2tr_set_ctrl1(int port, int slot, u_int val) {
    if (port < 0 || port >= 2) {
        return 0;
    }
    sio2_slots[port][slot].ctrl1 = val;
    return 1;
}

int sio2tr_set_ctrl2(int port, int slot, u_int val) {
    if (port < 0 || port >= 2) {
        return 0;
    }
    sio2_slots[port][slot].ctrl2 = val;
    return 1;
}

int sio2tr_set_regdata(int port, int slot, u_int val) {
    if (port < 0 || port >= 2) {
        return 0;
    }
    sio2_slots[port][slot].regdata = val;
    return 1;
}

int sio2tr_get_error(int port, int slot) {
    if (port < 0 || port >= 2) {
        return -1;
    }
    return sio2_slots[port][slot].err;
}

int sio2tr_set_tx_size(int port, int slot, int size) {
    if (port < 0 || port >= 2) {
        return 0;
    }
    sio2_slots[port][slot].tx_size = size;
    return size;
}

int sio2tr_set_tx_buf(int port, int slot, int size, u_char *buf) {
    int i;

    if (port < 0 || port >= 2) {
        return 0;
    }
    if (size == 0) {
        size = sio2_slots[port][slot].tx_size;
    }
    for (i = 0; i < size; i++) {
        sio2_slots[port][slot].tx_buf[i] = buf[i];
    }
    return size;
}

int sio2tr_set_rx_size(int port, int slot, int size) {
    if (port < 0 || port >= 2) {
        return 0;
    }
    sio2_slots[port][slot].rx_size = size;
    return size;
}

int sio2tr_get_rx_buf(int port, int slot, int size, u_char *buf) {
    int i;

    if (port < 0 || port >= 2) {
        return 0;
    }
    if (size == 0) {
        size = sio2_slots[port][slot].rx_size;
    }
    for (i = 0; i < size; i++) {
        buf[i] = sio2_slots[port][slot].rx_buf[i];
    }
    return size;
}

int sio2tr_set_find_cmd(int port, int slot, int flag) {
    u_char buf[32];

    sio2tr_set_ctrl1(port, slot, sio2cmd_get_ctrl1(0, flag, 0));
    sio2tr_set_ctrl2(port, slot, sio2cmd_get_ctrl2(0, flag));
    sio2tr_set_regdata(port, slot, sio2cmd_get_reg_data(0));
    sio2tr_set_tx_size(port, slot, sio2cmd_get_tx_size(0));
    sio2tr_set_rx_size(port, slot, sio2cmd_get_rx_size(0));
    sio2cmd_set_read_data(0, buf);
    sio2tr_set_tx_buf(port, slot, 0, buf);
    return 1;
}

int sio2tr_transfer_single(int port, int slot) {
    u_int stat70;

    sio2_td.in_size = 0;
    sio2_td.out_size = 0;
    sio2_td.out_dma.addr = NULL;
    sio2_td.in_dma.addr = NULL;

    if (mtap_slot_arg.res[port] != 1) {
        return 0;
    }

    stat70 = sio2_stat70_get();
    if (port == 0) {
        sio2tr_set_stat70(0, slot, (stat70 >> 4) & 1);
    }
    if (port == 1) {
        sio2tr_set_stat70(1, slot, (stat70 >> 5) & 1);
    }

    pack_transfer(0, port, slot);
    sio2_transfer(&sio2_td);
    sio2_td.out_size = 0;
    unpack_transfer(0, port, slot);
    sio2_td.out_size = sio2_slots[port][slot].rx_size;
    if (mtap_slot_arg.res[port] != 1) {
        sio2_slots[port][slot].err = 10;
    }
    return 1;
}

int sio2tr_find_pad(int port, int slot) {
    int ret = 0;

    sio2_pad_transfer_init();
    mtap_slot_arg.slot[0] = -1;
    mtap_slot_arg.slot[1] = -1;
    mtap_slot_arg.slot[2] = -1;
    mtap_slot_arg.slot[3] = -1;
    mtap_slot_arg.slot[0] = slot;
    mtap_slot_arg.slot[1] = slot;
    sio2_mtap_change_slot(mtap_slot_arg.slot);

    sio2tr_set_find_cmd(0, slot, sio2tr_get_stat70(0, slot));
    sio2tr_set_find_cmd(1, slot, sio2tr_get_stat70(1, slot));

    if (sio2tr_transfer_single(port, slot) == 1) {
        if (sio2_slots[port][slot].err == 0) {
            ret = 1;
        }
    }

    mtap_slot_arg.slot[0] = -1;
    mtap_slot_arg.slot[1] = -1;
    mtap_slot_arg.slot[2] = -1;
    mtap_slot_arg.slot[3] = -1;
    mtap_slot_arg.slot[0] = 0;
    mtap_slot_arg.slot[1] = 0;
    sio2_mtap_change_slot(mtap_slot_arg.slot);
    sio2_transfer_reset();
    return ret;
}
