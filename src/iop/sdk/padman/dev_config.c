#include "iop/types.h"
#include "sdk/padman/padman.h"

static void set_read_data(u_char *buf) {
    buf[0] = 0x01;
    buf[1] = 0x42;
    buf[2] = 0x00;
    buf[3] = 0x5a;
    buf[4] = 0x5a;
    buf[5] = 0x5a;
    buf[6] = 0x5a;
    buf[7] = 0x5a;
    buf[8] = 0x5a;
}

static u_int get_ctrl1(int flag, int mode) {
    pad_ctrl1_t c;

    (void)mode;
    c.raw = 0;
    if (flag == 0) {
        c.b.attn_low = 5;
        c.b.attn_high = 5;
        c.b.baud_div = 0xc0;
        c.b.ack_wait = 0xff;
    } else {
        c.b.attn_low = 5;
        c.b.attn_high = 5;
        c.b.baud_div = 0x06;
        c.b.ack_wait = 0xff;
    }
    return c.raw;
}

static u_int get_ctrl2(int flag) {
    pad_ctrl2_t c;

    c.raw = 0;
    if (flag == 0) {
        c.b.baud = 20;
        c.b.mode = 2;
    } else {
        c.b.baud = 300;
        c.b.mode = 2;
    }
    return c.raw;
}

static u_int get_reg_data(void) {
    return 0x00240940;
}

static int get_tx_size(void) {
    return 9;
}

static int get_rx_size(void) {
    return 9;
}

static int set_exit_config(u_char *buf) {
    buf[0] = 0x01;
    buf[1] = 0x43;
    buf[2] = 0x00;
    buf[3] = 0x00;
    buf[4] = 0x5a;
    buf[5] = 0x5a;
    buf[6] = 0x5a;
    buf[7] = 0x5a;
    buf[8] = 0x5a;
    return 9;
}

static int set_query_model(u_char *buf) {
    buf[0] = 0x01;
    buf[1] = 0x45;
    buf[2] = 0x00;
    buf[3] = 0x5a;
    buf[4] = 0x5a;
    buf[5] = 0x5a;
    buf[6] = 0x5a;
    buf[7] = 0x5a;
    buf[8] = 0x5a;
    return 9;
}

static int set_query_act(u_char *buf) {
    buf[0] = 0x01;
    buf[1] = 0x46;
    buf[2] = 0x00;
    buf[3] = 0x00;
    buf[4] = 0x5a;
    buf[5] = 0x5a;
    buf[6] = 0x5a;
    buf[7] = 0x5a;
    buf[8] = 0x5a;
    return 9;
}

static int set_query_comb(u_char *buf) {
    buf[0] = 0x01;
    buf[1] = 0x47;
    buf[2] = 0x00;
    buf[3] = 0x00;
    buf[4] = 0x5a;
    buf[5] = 0x5a;
    buf[6] = 0x5a;
    buf[7] = 0x5a;
    buf[8] = 0x5a;
    return 9;
}

static int set_query_mode(u_char *buf) {
    buf[0] = 0x01;
    buf[1] = 0x4c;
    buf[2] = 0x00;
    buf[3] = 0x00;
    buf[4] = 0x5a;
    buf[5] = 0x5a;
    buf[6] = 0x5a;
    buf[7] = 0x5a;
    buf[8] = 0x5a;
    return 9;
}

static int set_query_button_mask(u_char *buf) {
    buf[0] = 0x01;
    buf[1] = 0x41;
    buf[2] = 0x00;
    buf[3] = 0x5a;
    buf[4] = 0x5a;
    buf[5] = 0x5a;
    buf[6] = 0x5a;
    buf[7] = 0x5a;
    buf[8] = 0x5a;
    return 9;
}

static int set_button_info(u_char *buf) {
    buf[0] = 0x01;
    buf[1] = 0x4f;
    buf[2] = 0x00;
    buf[3] = 0x00;
    buf[4] = 0x00;
    buf[5] = 0x00;
    buf[6] = 0x00;
    buf[7] = 0x00;
    buf[8] = 0x00;
    return 9;
}

static int set_vref_param(u_char *buf) {
    buf[0] = 0x01;
    buf[1] = 0x40;
    buf[2] = 0x00;
    buf[3] = 0x00;
    buf[4] = 0x00;
    buf[5] = 0x00;
    buf[6] = 0x00;
    buf[7] = 0x00;
    buf[8] = 0x00;
    return 9;
}

static int set_main_mode(u_char *buf) {
    buf[0] = 0x01;
    buf[1] = 0x44;
    buf[2] = 0x00;
    buf[3] = 0x00;
    buf[4] = 0x00;
    buf[5] = 0x00;
    buf[6] = 0x00;
    buf[7] = 0x00;
    buf[8] = 0x00;
    return 9;
}

static int set_act_align(u_char *buf) {
    buf[0] = 0x01;
    buf[1] = 0x4d;
    buf[2] = 0x00;
    buf[3] = 0x00;
    buf[4] = 0x00;
    buf[5] = 0x00;
    buf[6] = 0x00;
    buf[7] = 0x00;
    buf[8] = 0x00;
    return 9;
}

int dev_config_init(void) {
    sio2cmd_dev_t dev;

    dev.id = 0x0f;
    dev.set_read_data = set_read_data;
    dev.get_ctrl1 = get_ctrl1;
    dev.get_ctrl2 = get_ctrl2;
    dev.get_reg_data = get_reg_data;
    dev.get_tx_size = get_tx_size;
    dev.get_rx_size = get_rx_size;
    dev.set_enter_config = NULL;
    dev.set_exit_config = set_exit_config;
    dev.set_query_model = set_query_model;
    dev.set_query_act = set_query_act;
    dev.set_query_comb = set_query_comb;
    dev.set_query_mode = set_query_mode;
    dev.set_query_button_mask = set_query_button_mask;
    dev.set_button_info = set_button_info;
    dev.set_vref_param = set_vref_param;
    dev.set_main_mode = set_main_mode;
    dev.set_act_align = set_act_align;
    return sio2cmd_register(&dev);
}
