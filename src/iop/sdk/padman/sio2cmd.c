#include "iop/types.h"
#include "sdk/padman/padman.h"

static sio2cmd_dev_t cmd_table[16];
static int cmd_count;

void sio2cmd_init(void) {
    int i;

    for (i = 15; i >= 0; i--) {
        cmd_table[i].id = 0;
    }
    cmd_count = 0;
}

int sio2cmd_register(sio2cmd_dev_t *dev) {
    int i;

    if (cmd_count + 1 >= 16 || dev == NULL) {
        return 0;
    }
    for (i = 0; i < cmd_count; i++) {
        if (dev->id == cmd_table[i].id) {
            return 0;
        }
    }
    cmd_table[cmd_count].id = dev->id;
    cmd_table[cmd_count].set_read_data = dev->set_read_data;
    cmd_table[cmd_count].get_ctrl1 = dev->get_ctrl1;
    cmd_table[cmd_count].get_ctrl2 = dev->get_ctrl2;
    cmd_table[cmd_count].get_reg_data = dev->get_reg_data;
    cmd_table[cmd_count].get_tx_size = dev->get_tx_size;
    cmd_table[cmd_count].get_rx_size = dev->get_rx_size;
    cmd_table[cmd_count].set_enter_config = dev->set_enter_config;
    cmd_table[cmd_count].set_exit_config = dev->set_exit_config;
    cmd_table[cmd_count].set_query_model = dev->set_query_model;
    cmd_table[cmd_count].set_query_act = dev->set_query_act;
    cmd_table[cmd_count].set_query_comb = dev->set_query_comb;
    cmd_table[cmd_count].set_query_mode = dev->set_query_mode;
    cmd_table[cmd_count].set_query_button_mask = dev->set_query_button_mask;
    cmd_table[cmd_count].set_button_info = dev->set_button_info;
    cmd_table[cmd_count].set_vref_param = dev->set_vref_param;
    cmd_table[cmd_count].set_main_mode = dev->set_main_mode;
    cmd_table[cmd_count].set_act_align = dev->set_act_align;
    cmd_count++;
    return 1;
}

int sio2cmd_check_id(u_char id) {
    int i;

    id >>= 4;
    for (i = 0; i < cmd_count; i++) {
        if (id == cmd_table[i].id) {
            return 1;
        }
    }
    return 0;
}

void sio2cmd_set_read_data(u_char id, u_char *buf) {
    int i;

    id >>= 4;
    for (i = 0; i < cmd_count; i++) {
        if (id == cmd_table[i].id) {
            if (cmd_table[i].set_read_data != NULL) {
                cmd_table[i].set_read_data(buf);
                return;
            }
        }
    }
}

u_int sio2cmd_get_ctrl1(u_char id, int flag, int mode) {
    int i;

    id >>= 4;
    for (i = 0; i < cmd_count; i++) {
        if (id == cmd_table[i].id) {
            if (cmd_table[i].get_ctrl1 != NULL) {
                return cmd_table[i].get_ctrl1(flag, mode);
            }
        }
    }
    return 0;
}

u_int sio2cmd_get_ctrl2(u_char id, int flag) {
    int i;

    id >>= 4;
    for (i = 0; i < cmd_count; i++) {
        if (id == cmd_table[i].id) {
            if (cmd_table[i].get_ctrl2 != NULL) {
                return cmd_table[i].get_ctrl2(flag);
            }
        }
    }
    return 0;
}

int sio2cmd_get_tx_size(u_char id) {
    if (id == 0) {
        id = 0x41;
    }
    return ((id & 0xf) * 2) + 3;
}

int sio2cmd_get_rx_size(u_char id) {
    if (id == 0) {
        id = 0x41;
    }
    return ((id & 0xf) * 2) + 3;
}

u_int sio2cmd_get_reg_data(u_char id) {
    pad_regdata_t r;

    r.raw = 0;
    r.b.tx = sio2cmd_get_tx_size(id);
    r.b.flag = 1;
    r.b.rx = sio2cmd_get_rx_size(id);
    return r.raw;
}

int sio2cmd_set_enter_config(u_char id, u_char *buf) {
    int i;

    id >>= 4;
    for (i = 0; i < cmd_count; i++) {
        if (id == cmd_table[i].id) {
            if (cmd_table[i].set_enter_config != NULL) {
                return cmd_table[i].set_enter_config(buf);
            }
        }
    }
    return 0;
}

int sio2cmd_set_exit_config(u_char id, u_char *buf) {
    int i;

    id >>= 4;
    for (i = 0; i < cmd_count; i++) {
        if (id == cmd_table[i].id) {
            if (cmd_table[i].set_exit_config != NULL) {
                return cmd_table[i].set_exit_config(buf);
            }
        }
    }
    return 0;
}

int sio2cmd_set_query_model(u_char id, u_char *buf) {
    int i;

    id >>= 4;
    for (i = 0; i < cmd_count; i++) {
        if (id == cmd_table[i].id) {
            if (cmd_table[i].set_query_model != NULL) {
                return cmd_table[i].set_query_model(buf);
            }
        }
    }
    return 0;
}

int sio2cmd_set_query_act(u_char id, u_char *buf) {
    int i;

    id >>= 4;
    for (i = 0; i < cmd_count; i++) {
        if (id == cmd_table[i].id) {
            if (cmd_table[i].set_query_act != NULL) {
                return cmd_table[i].set_query_act(buf);
            }
        }
    }
    return 0;
}

int sio2cmd_set_query_comb(u_char id, u_char *buf) {
    int i;

    id >>= 4;
    for (i = 0; i < cmd_count; i++) {
        if (id == cmd_table[i].id) {
            if (cmd_table[i].set_query_comb != NULL) {
                return cmd_table[i].set_query_comb(buf);
            }
        }
    }
    return 0;
}

int sio2cmd_set_query_mode(u_char id, u_char *buf) {
    int i;

    id >>= 4;
    for (i = 0; i < cmd_count; i++) {
        if (id == cmd_table[i].id) {
            if (cmd_table[i].set_query_mode != NULL) {
                return cmd_table[i].set_query_mode(buf);
            }
        }
    }
    return 0;
}

int sio2cmd_set_query_button_mask(u_char id, u_char *buf) {
    int i;

    id >>= 4;
    for (i = 0; i < cmd_count; i++) {
        if (id == cmd_table[i].id) {
            if (cmd_table[i].set_query_button_mask != NULL) {
                return cmd_table[i].set_query_button_mask(buf);
            }
        }
    }
    return 0;
}

int sio2cmd_set_button_info(u_char id, u_char *buf) {
    int i;

    id >>= 4;
    for (i = 0; i < cmd_count; i++) {
        if (id == cmd_table[i].id) {
            if (cmd_table[i].set_button_info != NULL) {
                return cmd_table[i].set_button_info(buf);
            }
        }
    }
    return 0;
}

int sio2cmd_set_vref_param(u_char id, u_char *buf) {
    int i;

    id >>= 4;
    for (i = 0; i < cmd_count; i++) {
        if (id == cmd_table[i].id) {
            if (cmd_table[i].set_vref_param != NULL) {
                return cmd_table[i].set_vref_param(buf);
            }
        }
    }
    return 0;
}

int sio2cmd_set_main_mode(u_char id, u_char *buf) {
    int i;

    id >>= 4;
    for (i = 0; i < cmd_count; i++) {
        if (id == cmd_table[i].id) {
            if (cmd_table[i].set_main_mode != NULL) {
                return cmd_table[i].set_main_mode(buf);
            }
        }
    }
    return 0;
}

int sio2cmd_set_act_align(u_char id, u_char *buf) {
    int i;

    id >>= 4;
    for (i = 0; i < cmd_count; i++) {
        if (id == cmd_table[i].id) {
            if (cmd_table[i].set_act_align != NULL) {
                return cmd_table[i].set_act_align(buf);
            }
        }
    }
    return 0;
}
