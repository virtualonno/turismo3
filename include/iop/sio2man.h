#ifndef IOP_SIO2MAN_H
#define IOP_SIO2MAN_H

#include "iop/types.h"

/*
 * Sony PS2 IOP SIO2 hardware manager (sio2man, library v2.3 / module v2.4).
 *
 * Exported ordinals (library "sio2man", version 0x0203, 61 slots):
 *   0  : start                       (module entry)
 *   1  : _retonly
 *   2  : sio2_shutdown               (module stop/cleanup)
 *   3  : _retonly
 *
 *   Legacy v1.x slots (used by PADMAN [11,23,25], MCMAN [24,25,26]):
 *   4  : sio2_ctrl_set               (alias of 27)
 *   5  : sio2_ctrl_get               (alias of 28)
 *   6  : sio2_stat6c_get             (alias of 29)
 *   7  : sio2_portN_ctrl1_set        (alias of 30)
 *   8  : sio2_portN_ctrl1_get        (alias of 31)
 *   9  : sio2_portN_ctrl2_set        (alias of 32)
 *   10 : sio2_portN_ctrl2_get        (alias of 33)
 *   11 : sio2_stat70_get             (alias of 34) [PADMAN]
 *   12 : sio2_regN_set               (alias of 35)
 *   13 : sio2_regN_get               (alias of 36)
 *   14 : sio2_stat74_get             (alias of 37)
 *   15 : sio2_unkn78_set             (alias of 38)
 *   16 : sio2_unkn78_get             (alias of 39)
 *   17 : sio2_unkn7c_set             (alias of 40)
 *   18 : sio2_unkn7c_get             (alias of 41)
 *   19 : sio2_data_out               (alias of 42)
 *   20 : sio2_data_in                (alias of 43)
 *   21 : sio2_stat_set               (alias of 44)
 *   22 : sio2_stat_get               (alias of 45)
 *   23 : sio2_pad_transfer_init      (alias of 46) [PADMAN]
 *   24 : sio2_mc_transfer_init       (alias of 47) [MCMAN]
 *   25 : sio2_transfer               (alias of 51) [PADMAN, MCMAN]
 *   26 : sio2_transfer_reset         (alias of 52) [MCMAN]
 *
 *   Extended v2.x slots (used by PADMAN [52,57,58,60], MCMAN [57,59],
 *   MTAPMAN [48,51,52,53,54,55,56]):
 *   27 : sio2_ctrl_set
 *   28 : sio2_ctrl_get
 *   29 : sio2_stat6c_get
 *   30 : sio2_portN_ctrl1_set
 *   31 : sio2_portN_ctrl1_get
 *   32 : sio2_portN_ctrl2_set
 *   33 : sio2_portN_ctrl2_get
 *   34 : sio2_stat70_get
 *   35 : sio2_regN_set
 *   36 : sio2_regN_get
 *   37 : sio2_stat74_get
 *   38 : sio2_unkn78_set
 *   39 : sio2_unkn78_get
 *   40 : sio2_unkn7c_set
 *   41 : sio2_unkn7c_get
 *   42 : sio2_data_out
 *   43 : sio2_data_in
 *   44 : sio2_stat_set
 *   45 : sio2_stat_get
 *   46 : sio2_pad_transfer_init
 *   47 : sio2_mc_transfer_init
 *   48 : sio2_mtap_transfer_init     [MTAPMAN]
 *   49 : sio2_rm_transfer_init
 *   50 : sio2_unk_transfer_init
 *   51 : sio2_transfer               [MTAPMAN]
 *   52 : sio2_transfer_reset         [PADMAN, MTAPMAN]
 *   53 : sio2_mtap_change_slot_set   [MTAPMAN]
 *   54 : sio2_mtap_get_slot_max_set  [MTAPMAN]
 *   55 : sio2_mtap_get_slot_max2_set [MTAPMAN]
 *   56 : sio2_mtap_update_slots_set  [MTAPMAN]
 *   57 : sio2_mtap_change_slot       [PADMAN, MCMAN]
 *   58 : sio2_mtap_get_slot_max      [PADMAN]
 *   59 : sio2_mtap_get_slot_max2     [MCMAN]
 *   60 : sio2_mtap_update_slots      [PADMAN]
 */

#define SIO2MAN_MODULE_VERSION  0x0204
#define SIO2MAN_EXPORT_VERSION  0x0203

typedef struct sio2_dma_arg {
    void *addr;
    int size;
    int count;
} sio2_dma_arg_t;

typedef struct sio2_transfer_data {
    u_int stat6c;
    u_int port_ctrl1[4];
    u_int port_ctrl2[4];
    u_int stat70;
    u_int regdata[16];
    u_int stat74;
    int in_size;
    int out_size;
    u_char *in;
    u_char *out;
    sio2_dma_arg_t in_dma;
    sio2_dma_arg_t out_dma;
} sio2_transfer_data_t;

typedef int (*sio2_mtap_change_slot_cb_t)(int *arg);
typedef int (*sio2_mtap_get_slot_max_cb_t)(int port);
typedef int (*sio2_mtap_get_slot_max2_cb_t)(int port);
typedef void (*sio2_mtap_update_slots_cb_t)(void);

/* Module lifecycle (ordinals 0, 2) */
extern int start(int argc, char *argv[]);
extern void sio2_shutdown(void);

/* SIO2 hardware register accessors (ordinals 4..22 and 27..45) */
extern void sio2_ctrl_set(u_int val);
extern u_int sio2_ctrl_get(void);
extern u_int sio2_stat6c_get(void);
extern void sio2_portN_ctrl1_set(int port, u_int val);
extern u_int sio2_portN_ctrl1_get(int port);
extern void sio2_portN_ctrl2_set(int port, u_int val);
extern u_int sio2_portN_ctrl2_get(int port);
extern u_int sio2_stat70_get(void);
extern void sio2_regN_set(int index, u_int val);
extern u_int sio2_regN_get(int index);
extern u_int sio2_stat74_get(void);
extern void sio2_unkn78_set(u_int val);
extern u_int sio2_unkn78_get(void);
extern void sio2_unkn7c_set(u_int val);
extern u_int sio2_unkn7c_get(void);
extern void sio2_data_out(u_char val);
extern u_char sio2_data_in(void);
extern void sio2_stat_set(u_int val);
extern u_int sio2_stat_get(void);

/* Exclusive bus arbitration & transfer API (ordinals 23..26 and 46..52) */
extern void sio2_pad_transfer_init(void);
extern void sio2_mc_transfer_init(void);
extern void sio2_mtap_transfer_init(void);
extern void sio2_rm_transfer_init(void);
extern void sio2_unk_transfer_init(void);
extern int sio2_transfer(sio2_transfer_data_t *td);
extern void sio2_transfer_reset(void);

/* Multitap hook registration & dispatch (ordinals 53..60) */
extern void sio2_mtap_change_slot_set(sio2_mtap_change_slot_cb_t cb);
extern void sio2_mtap_get_slot_max_set(sio2_mtap_get_slot_max_cb_t cb);
extern void sio2_mtap_get_slot_max2_set(sio2_mtap_get_slot_max2_cb_t cb);
extern void sio2_mtap_update_slots_set(sio2_mtap_update_slots_cb_t cb);
extern int sio2_mtap_change_slot(int *arg);
extern int sio2_mtap_get_slot_max(int port);
extern int sio2_mtap_get_slot_max2(int port);
extern void sio2_mtap_update_slots(void);

#endif /* IOP_SIO2MAN_H */
