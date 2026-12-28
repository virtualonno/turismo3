#include "iop/types.h"
#include "sdk/padman/padman.h"

static void set_read_data(u_char *buf) {
    buf[0] = 0x01;
    buf[1] = 0x42;
    buf[2] = 0x00;
    buf[3] = 0x00;
    buf[4] = 0x00;
    buf[5] = 0x00;
    buf[6] = 0x00;
    buf[7] = 0x00;
    buf[8] = 0x00;
    buf[9] = 0x00;
    buf[10] = 0x00;
    buf[11] = 0x00;
    buf[12] = 0x00;
    buf[13] = 0x00;
    buf[14] = 0x00;
}

static u_int get_ctrl1(int flag, int mode) {
    pad_ctrl1_t c;

    if (flag == 0) {
        c.raw = 0;
        c.b.attn_low = (mode & 2) ? 10 : 5;
        c.b.attn_high = (mode & 2) ? 10 : 5;
        c.b.baud_div = (mode & 2) ? 96 : 192;
        c.b.ack_wait = 0xff;
    } else {
        c.raw = 0xff060505;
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

static int set_enter_config(u_char *buf) {
    buf[0] = 0x01;
    buf[1] = 0x43;
    buf[2] = 0x00;
    buf[3] = 0x01;
    buf[4] = 0x00;
    buf[5] = 0x00;
    buf[6] = 0x00;
    buf[7] = 0x00;
    buf[8] = 0x00;
    buf[9] = 0x00;
    buf[10] = 0x00;
    buf[11] = 0x00;
    buf[12] = 0x00;
    buf[13] = 0x00;
    buf[14] = 0x00;
    return 21;
}

int dev_analog_init(void) {
    sio2cmd_dev_t dev;

    dev.id = 0x07;
    dev.set_read_data = set_read_data;
    dev.get_ctrl1 = get_ctrl1;
    dev.get_ctrl2 = get_ctrl2;
    dev.get_reg_data = NULL;
    dev.get_tx_size = NULL;
    dev.get_rx_size = NULL;
    dev.set_enter_config = set_enter_config;
    dev.set_exit_config = NULL;
    dev.set_query_model = NULL;
    dev.set_query_act = NULL;
    dev.set_query_comb = NULL;
    dev.set_query_mode = NULL;
    dev.set_query_button_mask = NULL;
    dev.set_button_info = NULL;
    dev.set_vref_param = NULL;
    dev.set_main_mode = NULL;
    dev.set_act_align = NULL;
    return sio2cmd_register(&dev);
}
