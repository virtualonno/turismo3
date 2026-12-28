#ifndef PADMAN_H
#define PADMAN_H

#include "iop/types.h"

/* Public / exported padman API (TU 1: padman.c) */
extern int start(int argc, char *argv[]);
extern int padInit(void *ee_addr);
extern int padEnd(void);
extern int padPortOpen(int port, int slot, int pad_area, u_int *stat);
extern int padPortClose(int port, int slot, int wait);
extern int padReadData(int port, int slot, u_char *data);
extern int padGetModeConfig(int port, int slot);
extern u_int padInfoAct(int port, int slot, int actno, int term);
extern u_int padInfoComb(int port, int slot, int listno, int offs);
extern u_int padInfoMode(int port, int slot, int term, int offs);
extern int padSetMainMode(int port, int slot, int offs, int lock);
extern int padSetActDirect(int port, int slot, u_char *data);
extern int padSetActAlign(int port, int slot, u_char *data);
extern int padInfoPressMode(int port, int slot);
extern int padSetButtonInfo(int port, int slot, u_int info);
extern int padSetVrefParam(int port, int slot, u_char *param);
extern int padGetPortMax(void);
extern int padGetSlotMax(int port);
extern int padGetModVersion(void);
extern int padSetWarningLevel(int level);

/* SIO2 register packing unions */
typedef union {
    u_int raw;
    struct {
        u_char attn_low;
        u_char attn_high;
        u_char baud_div;
        u_char ack_wait;
    } b;
} pad_ctrl1_t;

typedef union {
    u_int raw;
    struct {
        u_short baud;
        u_char mode;
        u_char reserved;
    } b;
} pad_ctrl2_t;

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
} pad_regdata_t;

/* SIO2 transfer layer (TU 2: sio2tr.c) */
extern void sio2tr_init(void);
extern int sio2tr_set_enable(int port, int slot, int enable);
extern int sio2tr_get_enable(int port, int slot);
extern int sio2tr_set_stat70(int port, int slot, int flag);
extern int sio2tr_get_stat70(int port, int slot);
extern int sio2tr_transfer(void);
extern int sio2tr_set_ctrl1(int port, int slot, u_int val);
extern int sio2tr_set_ctrl2(int port, int slot, u_int val);
extern int sio2tr_set_regdata(int port, int slot, u_int val);
extern int sio2tr_get_error(int port, int slot);
extern int sio2tr_set_tx_size(int port, int slot, int size);
extern int sio2tr_set_tx_buf(int port, int slot, int size, u_char *buf);
extern int sio2tr_set_rx_size(int port, int slot, int size);
extern int sio2tr_get_rx_buf(int port, int slot, int size, u_char *buf);
extern int sio2tr_set_find_cmd(int port, int slot, int flag);
extern int sio2tr_transfer_single(int port, int slot);
extern int sio2tr_find_pad(int port, int slot);

/* SIO2 command registry (TU 3: sio2cmd.c) */
typedef struct {
    u_char id;
    void (*set_read_data)(u_char *buf);
    u_int (*get_ctrl1)(int flag, int mode);
    u_int (*get_ctrl2)(int flag);
    u_int (*get_reg_data)(void);
    int (*get_tx_size)(void);
    int (*get_rx_size)(void);
    int (*set_enter_config)(u_char *buf);
    int (*set_exit_config)(u_char *buf);
    int (*set_query_model)(u_char *buf);
    int (*set_query_act)(u_char *buf);
    int (*set_query_comb)(u_char *buf);
    int (*set_query_mode)(u_char *buf);
    int (*set_query_button_mask)(u_char *buf);
    int (*set_button_info)(u_char *buf);
    int (*set_vref_param)(u_char *buf);
    int (*set_main_mode)(u_char *buf);
    int (*set_act_align)(u_char *buf);
} sio2cmd_dev_t;

extern void sio2cmd_init(void);
extern int sio2cmd_register(sio2cmd_dev_t *dev);
extern int sio2cmd_check_id(u_char id);
extern void sio2cmd_set_read_data(u_char id, u_char *buf);
extern u_int sio2cmd_get_ctrl1(u_char id, int flag, int mode);
extern u_int sio2cmd_get_ctrl2(u_char id, int flag);
extern int sio2cmd_get_tx_size(u_char id);
extern int sio2cmd_get_rx_size(u_char id);
extern u_int sio2cmd_get_reg_data(u_char id);
extern int sio2cmd_set_enter_config(u_char id, u_char *buf);
extern int sio2cmd_set_exit_config(u_char id, u_char *buf);
extern int sio2cmd_set_query_model(u_char id, u_char *buf);
extern int sio2cmd_set_query_act(u_char id, u_char *buf);
extern int sio2cmd_set_query_comb(u_char id, u_char *buf);
extern int sio2cmd_set_query_mode(u_char id, u_char *buf);
extern int sio2cmd_set_query_button_mask(u_char id, u_char *buf);
extern int sio2cmd_set_button_info(u_char id, u_char *buf);
extern int sio2cmd_set_vref_param(u_char id, u_char *buf);
extern int sio2cmd_set_main_mode(u_char id, u_char *buf);
extern int sio2cmd_set_act_align(u_char id, u_char *buf);

/* Device command module initializers (TUs 4..13) */
extern int dev_find_init(void);
extern int dev_mouse_init(void);
extern int dev_digital_init(void);
extern int dev_analog_init(void);
extern int dev_negcon_init(void);
extern int dev_joystick_init(void);
extern int dev_konamigun_init(void);
extern int dev_guncon_init(void);
extern int dev_jogcon_init(void);
extern int dev_config_init(void);

/* SIF RPC server init (TU 14: padsif.c) */
extern int pad_sif_init(int prio);

#endif /* PADMAN_H */
