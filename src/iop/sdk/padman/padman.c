#include "iop/intrman.h"
#include "iop/loadcore.h"
#include "iop/sif.h"
#include "iop/sio2man.h"
#include "iop/stdio.h"
#include "iop/sysclib.h"
#include "iop/sysmem.h"
#include "iop/thbase.h"
#include "iop/thevent.h"
#include "iop/types.h"
#include "iop/vblank.h"
#include "sdk/padman/padman.h"

#define DPRINTF(x) do {} while (0)

char padman_version_tag[16] = "PsIIpadman  2200";

MODULE_ID("padman", 0x0402);

volatile u_int * const SB_STAT = (volatile u_int *)0xbd000040;

extern struct export_table _exp_padman;

#define EF_EXIT_THREAD  0x1000
#define EF_UPDATE_PAD   0x0001
#define EF_QUERY_PAD    0x0002
#define EF_SET_MAINMODE 0x0008
#define EF_SET_ACTALIGN 0x0010
#define EF_SET_BTNINFO  0x0020
#define EF_SET_VREF     0x0040
#define EF_SIO2_READY   0x0080
#define EF_SIO2_DONE    0x0100
#define EF_CMD_DONE     0x0200
#define EF_CLOSE_DONE   0x0400

#define TASK_NONE         0
#define TASK_UPDATE_PAD   1
#define TASK_QUERY_PAD    2
#define TASK_CLOSE_PORT   3
#define TASK_SET_MAINMODE 4
#define TASK_SET_ACTALIGN 5
#define TASK_SET_BTNINFO  6
#define TASK_SET_VREF     7

typedef struct {
    u_char data[32];
    u_char act_dir_data[8];
    u_char act_align_data[8];
    u_char act_data[4][4];
    u_char comb_data[4][4];
    u_short mode_table[4];
    u_int frame;
    u_int find_pad_retries;
    u_int length;
    u_char mode_config;
    u_char mode_cur_id;
    u_char model;
    u_char button_data_ready;
    u_char nr_of_modes;
    u_char mode_cur_offs;
    u_char nr_of_actuators;
    u_char num_act_combos;
    u_char press_mode;
    u_char mode_offs;
    u_char mode_lock;
    u_char act_dir_size;
    u_char state;
    u_char req_state;
    u_char current_task;
    u_char run_task;
    u_char stat70bit;
    u_char button_info[4];
    u_char button_mask[4];
    u_char pad[3];
} pad_ee_data_t;

typedef struct {
    u_int frame;
    u_int active;
    u_int reserved;
    u_char data[20];
} pad_ee_act_t;

typedef struct {
    pad_ee_data_t ee_data;
    pad_ee_act_t ee_act[2];
    u_char mode_config;
    u_char mode_cur_id;
    u_char model;
    u_char num_modes;
    u_char mode_cur_offs;
    u_char num_actuators;
    u_char num_act_combos;
    u_char is_init_mode;
    u_char act_data[4][4];
    u_char comb_data[4][4];
    u_short mode_table[4];
    u_char button_info[4];
    u_char button_mask[4];
    u_char vref_param[12];
    u_short pad_260;
    u_short press_mode;
    u_char in_buf[32];
    u_char out_buf[32];
    u_char button_status[32];
    u_short button_data_ready;
    u_char mode_offs;
    u_char mode_lock;
    u_char act_dir_data[8];
    u_short act_dir_size;
    u_char act_align_data[6];
    u_short state;
    u_short req_state;
    u_int frame;
    u_int ee_addr;
    u_int find_pad_retries;
    int update_thid;
    int query_thid;
    int unused_thid;
    int set_main_mode_thid;
    int set_act_align_thid;
    int set_btn_info_thid;
    int set_vref_param_thid;
    int ef;
    short port;
    short slot;
    u_int current_task;
    u_int run_task;
    int task_thid;
    int stat70bit;
    int unused_448;
    int close_wait;
} pad_state_t;

typedef struct {
    volatile int end_flag;
    volatile int ef;
    volatile int ready;
    volatile int busy;
    int update_thid;
    int main_thid;
    int reserved;
} pad_vblank_ctx_t;

typedef struct {
    pad_vblank_ctx_t vblank;
    int initialized;
    void *ee_addr;
    int prio_high;
    int prio_low;
} pad_mgr_t;

static int warning_level = 1;
static volatile int vblank_end_flag = 0;
static int vblank_count = 0;
static int dma_id = 0;
static int vblank_overlap_cnt = 0;
static int mtap_update_cnt = 0;

static pad_state_t pad_states[2][4];
static int open_ports[2];
static pad_mgr_t pad_mgr;
static sceSifDmaData dma_data[16];

static int vblank_end(void *arg) {
    (void)arg;
    vblank_end_flag = 1;
    return 1;
}

static int check_ee_act(pad_state_t *pad) {
    int idx;
    pad_ee_act_t *act;

    idx = (pad->ee_act[0].frame < pad->ee_act[1].frame);
    act = &pad->ee_act[idx];
    if (act->active != 0) {
        padSetActDirect(pad->port, pad->slot, act->data);
        act->active = 0;
    }
    return idx;
}

static void wait_event_or_exit(int ef, u_long bitpattern, int mode, u_long *res) {
    struct ThreadInfo info;
    u_long respat;

    (void)mode;
    (void)res;
    WaitEventFlag(ef, bitpattern | EF_EXIT_THREAD, WEF_OR, &respat);
    if (respat & EF_EXIT_THREAD) {
        ReferThreadStatus(TH_SELF, &info);
        SetEventFlag(ef, EF_EXIT_THREAD);
        ExitThread();
    }
    ClearEventFlag(ef, ~bitpattern);
}

static int count_active_main_threads(pad_vblank_ctx_t *ctx) {
    struct ThreadInfo info;
    int count = 0;

    if (iReferThreadStatus(ctx->update_thid, &info) == 0) {
        if ((info.status & THS_DORMANT) == 0) {
            count++;
        }
    }
    if (iReferThreadStatus(ctx->main_thid, &info) == 0) {
        if ((info.status & THS_DORMANT) == 0) {
            count++;
        }
    }
    return count;
}

static void delete_main_threads(pad_vblank_ctx_t *ctx) {
    DeleteThread(ctx->update_thid);
    DeleteThread(ctx->main_thid);
    DeleteEventFlag(ctx->ef);
}

static int check_pad_threads_dormant(pad_state_t *pad) {
    struct ThreadInfo info;
    int count = 0;

    if (ReferThreadStatus(pad->update_thid, &info) == 0) {
        if ((info.status & THS_DORMANT) == 0) {
            count++;
        }
    }
    if (ReferThreadStatus(pad->query_thid, &info) == 0) {
        if ((info.status & THS_DORMANT) == 0) {
            count++;
        }
    }
    if (ReferThreadStatus(pad->set_main_mode_thid, &info) == 0) {
        if ((info.status & THS_DORMANT) == 0) {
            count++;
        }
    }
    if (ReferThreadStatus(pad->set_act_align_thid, &info) == 0) {
        if ((info.status & THS_DORMANT) == 0) {
            count++;
        }
    }
    if (ReferThreadStatus(pad->set_btn_info_thid, &info) == 0) {
        if ((info.status & THS_DORMANT) == 0) {
            count++;
        }
    }
    if (ReferThreadStatus(pad->set_vref_param_thid, &info) == 0) {
        if ((info.status & THS_DORMANT) == 0) {
            count++;
        }
    }
    return count <= 0;
}

static void delete_pad_threads(pad_state_t *pad) {
    DeleteThread(pad->update_thid);
    DeleteThread(pad->query_thid);
    DeleteThread(pad->set_main_mode_thid);
    DeleteThread(pad->set_act_align_thid);
    DeleteThread(pad->set_btn_info_thid);
    DeleteThread(pad->set_vref_param_thid);
}

static void send_ee_dma(void) {
    int oldstat = 0;
    int dma_cnt = 0;
    int stat;
    int port, slot;

    stat = sceSifDmaStat(dma_id);
    if (stat >= 0) {
        if ((vblank_count % 240) == 0) {
            if (warning_level != 0) {
                Kprintf("padman: DMA Busy ID = %08x ret = %d\n", dma_id, stat);
                Kprintf("        SB_STAT = %08x\n", *SB_STAT);
            }
        }
        return;
    }

    for (port = 0; port < 2; port++) {
        for (slot = 0; slot < 4; slot++) {
            int *open_slot = &open_ports[port];
            if ((*open_slot >> slot) & 1) {
                pad_ee_data_t *ee = &pad_states[port][slot].ee_data;
                pad_state_t *pad = &pad_states[port][slot];
                u_int frame;
                int buf_idx;

                frame = pad->frame;
                ee->frame = frame;
                pad->frame = frame + 1;
                ee->find_pad_retries = pad->find_pad_retries;
                ee->mode_config = pad->mode_config;
                ee->mode_cur_id = pad->mode_cur_id;
                ee->model = pad->model;
                ee->button_data_ready = (u_char)pad->button_data_ready;
                ee->nr_of_modes = pad->num_modes;
                ee->mode_cur_offs = pad->mode_cur_offs;
                ee->nr_of_actuators = pad->num_actuators;
                ee->num_act_combos = pad->num_act_combos;
                ee->press_mode = (u_char)pad->press_mode;
                ee->mode_offs = pad->mode_offs;
                ee->mode_lock = pad->mode_lock;
                ee->act_dir_size = (u_char)pad->act_dir_size;
                ee->state = (u_char)pad->state;
                ee->req_state = (u_char)pad->req_state;
                ee->current_task = (u_char)pad->current_task;
                ee->run_task = (u_char)pad->run_task;

                buf_idx = frame & 1;

                __builtin_memcpy(ee->act_dir_data, pad->act_dir_data, 8);
                __builtin_memcpy(ee->act_align_data, pad->act_align_data, 8);
                __builtin_memcpy(ee->act_data, pad->act_data, 16);
                __builtin_memcpy(ee->comb_data, pad->comb_data, 16);
                __builtin_memcpy(ee->mode_table, pad->mode_table, 8);
                __builtin_memcpy(ee->button_mask, pad->button_mask, 4);
                __builtin_memcpy(ee->button_info, pad->button_info, 4);

                ee->stat70bit = (u_char)pad->stat70bit;

                if (pad->button_data_ready == 1) {
                    ee->length = padReadData(port, slot, ee->data);
                } else {
                    ee->length = 0;
                }

                dma_data[dma_cnt].addr = pad->ee_addr;
                if (buf_idx != 0) {
                    dma_data[dma_cnt].addr += 128;
                }
                dma_data[dma_cnt].data = (u_int)ee;
                dma_data[dma_cnt].size = 128;
                dma_data[dma_cnt].mode = 0;
                dma_cnt++;
            }
        }
    }

    if (dma_cnt != 0) {
        int ret;
        CpuSuspendIntr(&oldstat);
        ret = sceSifSetDma(dma_data, dma_cnt);
        CpuResumeIntr(oldstat);
        dma_id = ret;
        if (ret == 0 && warning_level != 0) {
            Kprintf("padman: sceSifSetDma faild\n");
        }
    }
}

static void shift_rx_buf(u_char *buf) {
    u_char tmp[32];
    int i;

    for (i = 0; i < 32; i++) {
        tmp[i] = buf[i];
    }
    buf[0] = 0xff;
    for (i = 1; i < 32; i++) {
        buf[i] = tmp[i - 1];
    }
}

static int vblank_start(void *arg) {
    pad_vblank_ctx_t *ctx = (pad_vblank_ctx_t *)arg;

    vblank_end_flag = 0;
    vblank_count++;
    vblank_overlap_cnt++;
    if (ctx->ready == 1) {
        if (ctx->busy == 0) {
            ctx->busy = 1;
            iSetEventFlag(ctx->ef, 1);
        } else {
            if ((u_int)vblank_overlap_cnt >= 60) {
                if (warning_level != 0) {
                    Kprintf("padman: *** VBLANK OVERLAP ***\n");
                }
                vblank_overlap_cnt = 0;
            }
        }
    }
    if (ctx->end_flag == 1) {
        if (count_active_main_threads(ctx) == 0) {
            iSetEventFlag(ctx->ef, 8);
        }
    }
    return 1;
}

static void sio2_transfer_thread(void *arg) {
    (void)arg;
    for (;;) {
        wait_event_or_exit(pad_mgr.vblank.ef, 1, WEF_CLEAR, NULL);
        sio2tr_transfer();
        SetEventFlag(pad_mgr.vblank.ef, 4);
    }
}

static void main_update_thread(void *arg) {
    int port, slot;

    (void)arg;
    for (;;) {
        mtap_update_cnt++;
        if ((mtap_update_cnt % 30) == 0) {
            sio2_mtap_update_slots();
        }

        for (port = 0; port < 2; port++) {
            int *open_slot = &open_ports[port];
            for (slot = 0; slot < 4; slot++) {
                sio2tr_set_enable(port, slot, 0);
                if ((*open_slot >> slot) & 1) {
                    pad_state_t *pad = &pad_states[port][slot];
                    DPRINTF((""));

                    pad->stat70bit = sio2tr_get_stat70(port, slot);
                    if (pad->run_task != 0) {
                        if (pad->run_task == TASK_CLOSE_PORT) {
                            pad->current_task = pad->run_task;
                            pad->run_task = TASK_NONE;
                            pad->req_state = 2;
                            SetEventFlag(pad->ef, EF_EXIT_THREAD);
                        } else if (pad->current_task == TASK_UPDATE_PAD) {
                            StartThread(pad->task_thid, NULL);
                            pad->current_task = pad->run_task;
                            pad->run_task = TASK_NONE;
                            pad->req_state = 2;
                        } else {
                            pad->run_task = TASK_NONE;
                            pad->req_state = 1;
                        }
                    }

                    switch (pad->current_task) {
                    case TASK_UPDATE_PAD:
                        SetEventFlag(pad->ef, EF_UPDATE_PAD);
                        WaitEventFlag(pad->ef, EF_SIO2_READY, WEF_CLEAR, NULL);
                        sio2tr_set_enable(port, slot, 1);
                        break;
                    case TASK_QUERY_PAD:
                        pad->button_data_ready = 0;
                        SetEventFlag(pad->ef, EF_QUERY_PAD);
                        WaitEventFlag(pad->ef, EF_SIO2_READY, WEF_CLEAR, NULL);
                        sio2tr_set_enable(port, slot, 1);
                        break;
                    case TASK_CLOSE_PORT:
                        pad->button_data_ready = 0;
                        if (check_pad_threads_dormant(pad) == 1) {
                            pad->current_task = TASK_NONE;
                            pad->req_state = 0;
                            *open_slot ^= (1 << slot);
                            delete_pad_threads(pad);
                            if (pad->close_wait != 0) {
                                SetEventFlag(pad->ef, EF_CLOSE_DONE);
                            } else {
                                DeleteEventFlag(pad->ef);
                                pad->ef = 0;
                            }
                        }
                        break;
                    case TASK_SET_MAINMODE:
                        pad->button_data_ready = 0;
                        SetEventFlag(pad->ef, EF_SET_MAINMODE);
                        WaitEventFlag(pad->ef, EF_SIO2_READY, WEF_CLEAR, NULL);
                        sio2tr_set_enable(port, slot, 1);
                        break;
                    case TASK_SET_ACTALIGN:
                        pad->button_data_ready = 0;
                        SetEventFlag(pad->ef, EF_SET_ACTALIGN);
                        WaitEventFlag(pad->ef, EF_SIO2_READY, WEF_CLEAR, NULL);
                        sio2tr_set_enable(port, slot, 1);
                        break;
                    case TASK_SET_BTNINFO:
                        pad->button_data_ready = 0;
                        SetEventFlag(pad->ef, EF_SET_BTNINFO);
                        WaitEventFlag(pad->ef, EF_SIO2_READY, WEF_CLEAR, NULL);
                        sio2tr_set_enable(port, slot, 1);
                        break;
                    case TASK_SET_VREF:
                        pad->button_data_ready = 0;
                        SetEventFlag(pad->ef, EF_SET_VREF);
                        WaitEventFlag(pad->ef, EF_SIO2_READY, WEF_CLEAR, NULL);
                        sio2tr_set_enable(port, slot, 1);
                        break;
                    }
                }
            }
        }

        pad_mgr.vblank.busy = 0;
        wait_event_or_exit(pad_mgr.vblank.ef, 4, WEF_CLEAR, NULL);

        if (open_ports[0] != 0 || open_ports[1] != 0) {
            for (port = 0; port < 2; port++) {
                for (slot = 0; slot < 4; slot++) {
                    pad_state_t *pad = &pad_states[port][slot];
                    DPRINTF((""));
                    if (sio2tr_get_enable(port, slot) == 1) {
                        SetEventFlag(pad->ef, EF_SIO2_DONE);
                        WaitEventFlag(pad->ef, EF_CMD_DONE, WEF_CLEAR, NULL);
                    }
                }
            }
        }

        send_ee_dma();
    }
}

static int read_data_cmd(pad_state_t *pad) {
    int port = pad->port;
    int slot = pad->slot;
    int res = 0;
    int i;

    sio2tr_set_ctrl1(port, slot, sio2cmd_get_ctrl1(pad->mode_cur_id, pad->stat70bit, pad->model));
    sio2tr_set_ctrl2(port, slot, sio2cmd_get_ctrl2(pad->mode_cur_id, pad->stat70bit));
    sio2tr_set_regdata(port, slot, sio2cmd_get_reg_data(pad->mode_cur_id));
    sio2tr_set_tx_size(port, slot, sio2cmd_get_tx_size(pad->mode_cur_id));
    sio2tr_set_rx_size(port, slot, sio2cmd_get_rx_size(pad->mode_cur_id));

    for (i = 0; i < 32; i++) {
        pad->in_buf[i] = 0;
        pad->out_buf[i] = 0;
    }

    sio2cmd_set_read_data(pad->mode_cur_id, pad->in_buf);
    for (i = 0; i < pad->act_dir_size; i++) {
        if (pad->act_align_data[i] != 0xff) {
            pad->in_buf[i + 3] = pad->act_dir_data[i];
        } else {
            pad->in_buf[i + 3] = 0;
        }
    }

    sio2tr_set_tx_buf(port, slot, 0, pad->in_buf);
    SetEventFlag(pad->ef, EF_SIO2_READY);
    wait_event_or_exit(pad->ef, EF_SIO2_DONE, WEF_CLEAR, NULL);

    if (sio2tr_get_error(port, slot) == 0) {
        sio2tr_get_rx_buf(port, slot, 0, pad->out_buf);
        if (pad->stat70bit == 1) {
            shift_rx_buf(pad->out_buf);
        }
        res = 1;
    }

    SetEventFlag(pad->ef, EF_CMD_DONE);
    return res;
}

static int find_pad_cmd(pad_state_t *pad) {
    int port = pad->port;
    int slot = pad->slot;
    int res = 0;

    sio2tr_set_ctrl1(port, slot, sio2cmd_get_ctrl1(0, pad->stat70bit, pad->model));
    sio2tr_set_ctrl2(port, slot, sio2cmd_get_ctrl2(0, pad->stat70bit));
    sio2tr_set_regdata(port, slot, sio2cmd_get_reg_data(0));
    sio2tr_set_tx_size(port, slot, sio2cmd_get_tx_size(0));
    sio2tr_set_rx_size(port, slot, sio2cmd_get_rx_size(0));

    sio2cmd_set_read_data(0, pad->in_buf);
    sio2tr_set_tx_buf(port, slot, 0, pad->in_buf);
    SetEventFlag(pad->ef, EF_SIO2_READY);
    wait_event_or_exit(pad->ef, EF_SIO2_DONE, WEF_CLEAR, NULL);

    if (sio2tr_get_error(port, slot) == 0) {
        sio2tr_get_rx_buf(port, slot, 0, pad->out_buf);
        if (pad->stat70bit == 1) {
            shift_rx_buf(pad->out_buf);
        }
        if (pad->out_buf[1] != 0 && sio2cmd_check_id(pad->out_buf[1]) == 1) {
            int id = pad->out_buf[1];
            if (id != 0 && sio2cmd_check_id(id) == 1) {
                pad->mode_cur_id = id;
                res = 1;
            }
        }
    }

    SetEventFlag(pad->ef, EF_CMD_DONE);
    return res;
}

static int enter_config_cmd(int id, pad_state_t *pad) {
    int port = pad->port;
    int slot = pad->slot;
    int res = 0;

    sio2tr_set_ctrl1(port, slot, sio2cmd_get_ctrl1(id, pad->stat70bit, pad->model));
    sio2tr_set_ctrl2(port, slot, sio2cmd_get_ctrl2(id, pad->stat70bit));
    sio2tr_set_regdata(port, slot, sio2cmd_get_reg_data(id));
    sio2tr_set_tx_size(port, slot, sio2cmd_get_tx_size(id));
    sio2tr_set_rx_size(port, slot, sio2cmd_get_rx_size(id));

    sio2cmd_set_enter_config(id, pad->in_buf);
    sio2tr_set_tx_buf(port, slot, 0, pad->in_buf);
    SetEventFlag(pad->ef, EF_SIO2_READY);
    wait_event_or_exit(pad->ef, EF_SIO2_DONE, WEF_CLEAR, NULL);

    if (sio2tr_get_error(port, slot) == 0) {
        sio2tr_get_rx_buf(port, slot, 0, pad->out_buf);
        if (pad->stat70bit == 1) {
            shift_rx_buf(pad->out_buf);
        }
        res = 1;
    }

    SetEventFlag(pad->ef, EF_CMD_DONE);
    return res;
}

static int exit_config_cmd(pad_state_t *pad) {
    int port = pad->port;
    int slot = pad->slot;
    int res = 0;

    sio2tr_set_ctrl1(port, slot, sio2cmd_get_ctrl1(0xf3, pad->stat70bit, pad->model));
    sio2tr_set_ctrl2(port, slot, sio2cmd_get_ctrl2(0xf3, pad->stat70bit));
    sio2tr_set_regdata(port, slot, sio2cmd_get_reg_data(0xf3));
    sio2tr_set_tx_size(port, slot, sio2cmd_get_tx_size(0xf3));
    sio2tr_set_rx_size(port, slot, sio2cmd_get_rx_size(0xf3));

    sio2cmd_set_exit_config(0xf3, pad->in_buf);
    sio2tr_set_tx_buf(port, slot, 0, pad->in_buf);
    SetEventFlag(pad->ef, EF_SIO2_READY);
    wait_event_or_exit(pad->ef, EF_SIO2_DONE, WEF_CLEAR, NULL);

    if (sio2tr_get_error(port, slot) == 0) {
        sio2tr_get_rx_buf(port, slot, 0, pad->out_buf);
        if (pad->stat70bit == 1) {
            shift_rx_buf(pad->out_buf);
        }
        res = 1;
    }

    SetEventFlag(pad->ef, EF_CMD_DONE);
    return res;
}

static int set_main_mode_cmd(pad_state_t *pad) {
    int port = pad->port;
    int slot = pad->slot;
    int res = 0;

    sio2tr_set_ctrl1(port, slot, sio2cmd_get_ctrl1(0xf3, pad->stat70bit, pad->model));
    sio2tr_set_ctrl2(port, slot, sio2cmd_get_ctrl2(0xf3, pad->stat70bit));
    sio2tr_set_regdata(port, slot, sio2cmd_get_reg_data(0xf3));
    sio2tr_set_tx_size(port, slot, sio2cmd_get_tx_size(0xf3));
    sio2tr_set_rx_size(port, slot, sio2cmd_get_rx_size(0xf3));

    sio2cmd_set_main_mode(0xf3, pad->in_buf);
    pad->in_buf[3] = pad->mode_offs;
    pad->in_buf[4] = pad->mode_lock;
    sio2tr_set_tx_buf(port, slot, 0, pad->in_buf);
    SetEventFlag(pad->ef, EF_SIO2_READY);
    wait_event_or_exit(pad->ef, EF_SIO2_DONE, WEF_CLEAR, NULL);

    if (sio2tr_get_error(port, slot) == 0) {
        sio2tr_get_rx_buf(port, slot, 0, pad->out_buf);
        if (pad->stat70bit == 1) {
            shift_rx_buf(pad->out_buf);
        }
        if (pad->out_buf[1] == 0xf3) {
            res = 1;
        }
    }

    SetEventFlag(pad->ef, EF_CMD_DONE);
    return res;
}

static int set_act_align_cmd(pad_state_t *pad) {
    int port = pad->port;
    int slot = pad->slot;
    int res = 0;
    int i;

    sio2tr_set_ctrl1(port, slot, sio2cmd_get_ctrl1(0xf3, pad->stat70bit, pad->model));
    sio2tr_set_ctrl2(port, slot, sio2cmd_get_ctrl2(0xf3, pad->stat70bit));
    sio2tr_set_regdata(port, slot, sio2cmd_get_reg_data(0xf3));
    sio2tr_set_tx_size(port, slot, sio2cmd_get_tx_size(0xf3));
    sio2tr_set_rx_size(port, slot, sio2cmd_get_rx_size(0xf3));

    sio2cmd_set_act_align(0xf3, pad->in_buf);
    for (i = 0; i < 6; i++) {
        pad->in_buf[i + 3] = pad->act_align_data[i];
    }
    sio2tr_set_tx_buf(port, slot, 0, pad->in_buf);
    SetEventFlag(pad->ef, EF_SIO2_READY);
    wait_event_or_exit(pad->ef, EF_SIO2_DONE, WEF_CLEAR, NULL);

    if (sio2tr_get_error(port, slot) == 0) {
        sio2tr_get_rx_buf(port, slot, 0, pad->out_buf);
        if (pad->stat70bit == 1) {
            shift_rx_buf(pad->out_buf);
        }
        if (pad->out_buf[1] == 0xf3) {
            res = 1;
        }
    }

    SetEventFlag(pad->ef, EF_CMD_DONE);
    return res;
}

static int query_model_cmd(pad_state_t *pad) {
    int port = pad->port;
    int slot = pad->slot;
    int res = 0;

    sio2tr_set_ctrl1(port, slot, sio2cmd_get_ctrl1(0xf3, pad->stat70bit, pad->model));
    sio2tr_set_ctrl2(port, slot, sio2cmd_get_ctrl2(0xf3, pad->stat70bit));
    sio2tr_set_regdata(port, slot, sio2cmd_get_reg_data(0xf3));
    sio2tr_set_tx_size(port, slot, sio2cmd_get_tx_size(0xf3));
    sio2tr_set_rx_size(port, slot, sio2cmd_get_rx_size(0xf3));

    sio2cmd_set_query_model(0xf3, pad->in_buf);
    sio2tr_set_tx_buf(port, slot, 0, pad->in_buf);
    SetEventFlag(pad->ef, EF_SIO2_READY);
    wait_event_or_exit(pad->ef, EF_SIO2_DONE, WEF_CLEAR, NULL);

    if (sio2tr_get_error(port, slot) == 0) {
        sio2tr_get_rx_buf(port, slot, 0, pad->out_buf);
        if (pad->stat70bit == 1) {
            shift_rx_buf(pad->out_buf);
        }
        if (pad->out_buf[1] == 0xf3) {
            pad->model = pad->out_buf[3];
            pad->num_modes = pad->out_buf[4];
            pad->mode_cur_offs = pad->out_buf[5];
            pad->num_actuators = pad->out_buf[6];
            pad->num_act_combos = pad->out_buf[7];
            if (pad->num_actuators >= 4) {
                pad->num_actuators = 4;
            }
            if (pad->num_act_combos >= 4) {
                pad->num_act_combos = 4;
            }
            if (pad->num_modes >= 4) {
                pad->num_modes = 4;
            }
            res = 1;
        }
    }

    SetEventFlag(pad->ef, EF_CMD_DONE);
    return res;
}

static int query_act_cmd(int actno, pad_state_t *pad) {
    int port = pad->port;
    int slot = pad->slot;
    int res = 0;

    sio2tr_set_ctrl1(port, slot, sio2cmd_get_ctrl1(0xf3, pad->stat70bit, pad->model));
    sio2tr_set_ctrl2(port, slot, sio2cmd_get_ctrl2(0xf3, pad->stat70bit));
    sio2tr_set_regdata(port, slot, sio2cmd_get_reg_data(0xf3));
    sio2tr_set_tx_size(port, slot, sio2cmd_get_tx_size(0xf3));
    sio2tr_set_rx_size(port, slot, sio2cmd_get_rx_size(0xf3));

    sio2cmd_set_query_act(0xf3, pad->in_buf);
    pad->in_buf[3] = (u_char)actno;
    sio2tr_set_tx_buf(port, slot, 0, pad->in_buf);
    SetEventFlag(pad->ef, EF_SIO2_READY);
    wait_event_or_exit(pad->ef, EF_SIO2_DONE, WEF_CLEAR, NULL);

    if (sio2tr_get_error(port, slot) == 0) {
        sio2tr_get_rx_buf(port, slot, 0, pad->out_buf);
        if (pad->stat70bit == 1) {
            shift_rx_buf(pad->out_buf);
        }
        if (pad->out_buf[1] == 0xf3) {
            pad->act_data[actno][0] = pad->out_buf[5];
            pad->act_data[actno][1] = pad->out_buf[6];
            pad->act_data[actno][2] = pad->out_buf[7];
            pad->act_data[actno][3] = pad->out_buf[8];
            res = 1;
        }
    }

    SetEventFlag(pad->ef, EF_CMD_DONE);
    return res;
}

static int query_comb_cmd(int combno, pad_state_t *pad) {
    int port = pad->port;
    int slot = pad->slot;
    int res = 0;

    sio2tr_set_ctrl1(port, slot, sio2cmd_get_ctrl1(0xf3, pad->stat70bit, pad->model));
    sio2tr_set_ctrl2(port, slot, sio2cmd_get_ctrl2(0xf3, pad->stat70bit));
    sio2tr_set_regdata(port, slot, sio2cmd_get_reg_data(0xf3));
    sio2tr_set_tx_size(port, slot, sio2cmd_get_tx_size(0xf3));
    sio2tr_set_rx_size(port, slot, sio2cmd_get_rx_size(0xf3));

    sio2cmd_set_query_comb(0xf3, pad->in_buf);
    pad->in_buf[3] = (u_char)combno;
    sio2tr_set_tx_buf(port, slot, 0, pad->in_buf);
    SetEventFlag(pad->ef, EF_SIO2_READY);
    wait_event_or_exit(pad->ef, EF_SIO2_DONE, WEF_CLEAR, NULL);

    if (sio2tr_get_error(port, slot) == 0) {
        sio2tr_get_rx_buf(port, slot, 0, pad->out_buf);
        if (pad->stat70bit == 1) {
            shift_rx_buf(pad->out_buf);
        }
        if (pad->out_buf[1] == 0xf3) {
            pad->comb_data[combno][0] = pad->out_buf[5];
            pad->comb_data[combno][1] = pad->out_buf[6];
            pad->comb_data[combno][2] = pad->out_buf[7];
            pad->comb_data[combno][3] = pad->out_buf[8];
            res = 1;
        }
    }

    SetEventFlag(pad->ef, EF_CMD_DONE);
    return res;
}

static int query_mode_cmd(int modeno, pad_state_t *pad) {
    int port = pad->port;
    int slot = pad->slot;
    int res = 0;

    sio2tr_set_ctrl1(port, slot, sio2cmd_get_ctrl1(0xf3, pad->stat70bit, pad->model));
    sio2tr_set_ctrl2(port, slot, sio2cmd_get_ctrl2(0xf3, pad->stat70bit));
    sio2tr_set_regdata(port, slot, sio2cmd_get_reg_data(0xf3));
    sio2tr_set_tx_size(port, slot, sio2cmd_get_tx_size(0xf3));
    sio2tr_set_rx_size(port, slot, sio2cmd_get_rx_size(0xf3));

    sio2cmd_set_query_mode(0xf3, pad->in_buf);
    pad->in_buf[3] = (u_char)modeno;
    sio2tr_set_tx_buf(port, slot, 0, pad->in_buf);
    SetEventFlag(pad->ef, EF_SIO2_READY);
    wait_event_or_exit(pad->ef, EF_SIO2_DONE, WEF_CLEAR, NULL);

    if (sio2tr_get_error(port, slot) == 0) {
        sio2tr_get_rx_buf(port, slot, 0, pad->out_buf);
        if (pad->stat70bit == 1) {
            shift_rx_buf(pad->out_buf);
        }
        if (pad->out_buf[1] == 0xf3) {
            pad->mode_table[modeno] = (pad->out_buf[5] << 8) + pad->out_buf[6];
            res = 1;
        }
    }

    SetEventFlag(pad->ef, EF_CMD_DONE);
    return res;
}

static int set_vref_param_cmd(int idx, pad_state_t *pad) {
    int port = pad->port;
    int slot = pad->slot;
    int res = 0;

    sio2tr_set_ctrl1(port, slot, sio2cmd_get_ctrl1(0xf3, pad->stat70bit, pad->model));
    sio2tr_set_ctrl2(port, slot, sio2cmd_get_ctrl2(0xf3, pad->stat70bit));
    sio2tr_set_regdata(port, slot, sio2cmd_get_reg_data(0xf3));
    sio2tr_set_tx_size(port, slot, 9);
    sio2tr_set_rx_size(port, slot, 9);

    sio2cmd_set_vref_param(0xf3, pad->in_buf);
    pad->in_buf[3] = (u_char)idx;
    pad->in_buf[4] = pad->vref_param[idx];
    sio2tr_set_tx_buf(port, slot, 0, pad->in_buf);
    SetEventFlag(pad->ef, EF_SIO2_READY);
    wait_event_or_exit(pad->ef, EF_SIO2_DONE, WEF_CLEAR, NULL);

    if (sio2tr_get_error(port, slot) == 0) {
        sio2tr_get_rx_buf(port, slot, 0, pad->out_buf);
        if (pad->stat70bit == 1) {
            shift_rx_buf(pad->out_buf);
        }
        if (pad->out_buf[1] == 0xf3) {
            res = 1;
        }
    }

    SetEventFlag(pad->ef, EF_CMD_DONE);
    return res;
}

static int query_button_mask_cmd(pad_state_t *pad) {
    int port = pad->port;
    int slot = pad->slot;
    int res = 0;

    sio2tr_set_ctrl1(port, slot, sio2cmd_get_ctrl1(0xf3, pad->stat70bit, pad->model));
    sio2tr_set_ctrl2(port, slot, sio2cmd_get_ctrl2(0xf3, pad->stat70bit));
    sio2tr_set_regdata(port, slot, sio2cmd_get_reg_data(0xf3));
    sio2tr_set_tx_size(port, slot, sio2cmd_get_tx_size(0xf3));
    sio2tr_set_rx_size(port, slot, sio2cmd_get_rx_size(0xf3));

    sio2cmd_set_query_button_mask(0xf3, pad->in_buf);
    sio2tr_set_tx_buf(port, slot, 0, pad->in_buf);
    SetEventFlag(pad->ef, EF_SIO2_READY);
    wait_event_or_exit(pad->ef, EF_SIO2_DONE, WEF_CLEAR, NULL);

    if (sio2tr_get_error(port, slot) == 0) {
        sio2tr_get_rx_buf(port, slot, 0, pad->out_buf);
        if (pad->stat70bit == 1) {
            shift_rx_buf(pad->out_buf);
        }
        if (pad->out_buf[8] == 0x5a) {
            pad->button_mask[0] = pad->out_buf[3];
            pad->button_mask[1] = pad->out_buf[4];
            pad->button_mask[2] = pad->out_buf[5];
            pad->button_mask[3] = pad->out_buf[6];
        } else {
            pad->button_mask[0] = 0;
            pad->button_mask[1] = 0;
            pad->button_mask[2] = 0;
            pad->button_mask[3] = 0;
        }
        res = 1;
    }

    SetEventFlag(pad->ef, EF_CMD_DONE);
    return res;
}

static int set_button_info_cmd(pad_state_t *pad) {
    int port = pad->port;
    int slot = pad->slot;
    int res = 0;
    int i;

    sio2tr_set_ctrl1(port, slot, sio2cmd_get_ctrl1(0xf3, pad->stat70bit, pad->model));
    sio2tr_set_ctrl2(port, slot, sio2cmd_get_ctrl2(0xf3, pad->stat70bit));
    sio2tr_set_regdata(port, slot, sio2cmd_get_reg_data(0xf3));
    sio2tr_set_tx_size(port, slot, sio2cmd_get_tx_size(0xf3));
    sio2tr_set_rx_size(port, slot, sio2cmd_get_rx_size(0xf3));

    sio2cmd_set_button_info(0xf3, pad->in_buf);
    for (i = 0; i < 4; i++) {
        pad->in_buf[i + 3] = pad->button_info[i];
    }
    sio2tr_set_tx_buf(port, slot, 0, pad->in_buf);
    SetEventFlag(pad->ef, EF_SIO2_READY);
    wait_event_or_exit(pad->ef, EF_SIO2_DONE, WEF_CLEAR, NULL);

    if (sio2tr_get_error(port, slot) == 0) {
        sio2tr_get_rx_buf(port, slot, 0, pad->out_buf);
        if (pad->stat70bit == 1) {
            shift_rx_buf(pad->out_buf);
        }
        if (pad->out_buf[1] == 0xf3) {
            res = 1;
        }
    }

    SetEventFlag(pad->ef, EF_CMD_DONE);
    return res;
}

static int get_total_act_current(int skip_port, int skip_slot) {
    int total = 0;
    int port, slot, i;

    for (port = 0; port < padGetPortMax(); port++) {
        int *open_slot = &open_ports[port];
        for (slot = 0; slot < padGetSlotMax(port); slot++) {
            if (skip_port == port && skip_slot == slot) {
                continue;
            }
            if ((*open_slot >> slot) & 1) {
                pad_state_t *pad = &pad_states[port][slot];
                if (pad->mode_cur_id != 0) {
                    for (i = 0; i < pad->act_dir_size; i++) {
                        int actno = pad->act_align_data[i];
                        if (actno != 0xff && pad->act_dir_data[actno] != 0) {
                            total += pad->act_data[actno][3];
                        }
                    }
                }
            }
        }
    }
    return total;
}

static int check_act_current(int port, int slot, u_char *data) {
    int total;
    pad_state_t *pad;
    int i;

    total = get_total_act_current(port, slot);
    pad = &pad_states[port][slot];
    for (i = 0; i < 6; i++) {
        int actno = pad->act_align_data[i];
        if (actno != 0xff && data[actno] != 0) {
            if (total + pad->act_data[actno][3] > 60) {
                if (warning_level != 0) {
                    Kprintf("padman: Over Consumpt Max [%d][%d]\n", port, slot);
                }
                data[actno] = 0;
            } else {
                total += pad->act_data[actno][3];
            }
        }
    }
    return 1;
}

static void update_pad_thread(void *arg) {
    struct ThreadInfo info;
    pad_state_t *pad;
    int port, slot;
    int err_cnt = 0;
    int i;

    (void)arg;
    ReferThreadStatus(TH_SELF, &info);
    pad = (pad_state_t *)info.option;
    port = pad->port;
    slot = pad->slot;

    for (;;) {
        wait_event_or_exit(pad->ef, EF_UPDATE_PAD, WEF_CLEAR, NULL);
        check_ee_act(pad);
        if (read_data_cmd(pad) == 1) {
            err_cnt = 0;
            if (pad->out_buf[2] != 0x5a) {
                pad->button_data_ready = 0;
                pad->state = 5;
                pad->current_task = TASK_QUERY_PAD;
                StartThread(pad->query_thid, NULL);
            } else if (pad->out_buf[1] != pad->mode_cur_id) {
                pad->button_data_ready = 0;
                pad->state = 5;
                pad->current_task = TASK_QUERY_PAD;
                StartThread(pad->query_thid, NULL);
            } else if (pad->out_buf[1] == 0xf3) {
                pad->button_data_ready = 0;
                pad->state = 5;
                pad->current_task = TASK_QUERY_PAD;
                StartThread(pad->query_thid, NULL);
            } else {
                for (i = 0; i < 32; i++) {
                    pad->button_status[i] = pad->out_buf[i];
                }
                pad->button_data_ready = 1;
                if (pad->mode_config == 1) {
                    pad->state = 2;
                } else {
                    pad->state = 6;
                }
                if (pad->req_state == 2 && pad->run_task == 0) {
                    pad->req_state = 0;
                }
            }
        } else {
            pad->button_data_ready = 0;
            pad->state = 7;
            pad->find_pad_retries++;
            err_cnt += sio2tr_get_error(port, slot);
            if (err_cnt >= 10) {
                err_cnt = 0;
                pad->current_task = TASK_QUERY_PAD;
                StartThread(pad->query_thid, NULL);
            }
        }
    }
}

static void query_pad_thread(void *arg) {
    struct ThreadInfo info;
    pad_state_t *pad;
    int id;
    int i, retry;
    u_char j;

    (void)arg;
    ReferThreadStatus(TH_SELF, &info);
    pad = (pad_state_t *)info.option;

    pad->mode_cur_id = 0;
    pad->mode_config = 0;
    pad->model = 0;
    pad->num_modes = 0;
    pad->num_actuators = 0;
    pad->num_act_combos = 0;
    pad->button_data_ready = 0;
    pad->act_dir_size = 0;
    pad->find_pad_retries = 0;

    for (i = 0; i < 4; i++) {
        pad->button_info[i] = 0;
        pad->button_mask[i] = 0;
    }

    pad->act_align_data[0] = 0;
    pad->act_align_data[1] = 1;
    for (i = 2; i < 6; i++) {
        pad->act_align_data[i] = 0xff;
    }
    for (i = 0; i < 6; i++) {
        pad->act_dir_data[i] = 0;
    }

    pad->mode_cur_id = 0;

    for (;;) {
        wait_event_or_exit(pad->ef, EF_QUERY_PAD, WEF_CLEAR, NULL);
        if (find_pad_cmd(pad) == 1) {
            int tmp = pad->mode_cur_id;
            if (tmp != 0xff) {
                id = tmp;
                pad->mode_cur_id = 0;
                pad->state = 5;
                break;
            }
        }
        pad->state = 0;
        pad->is_init_mode = 1;
    }

    if (pad->is_init_mode != 0) {
        for (i = 0; i < 6; i++) {
            pad->act_align_data[i] = 0xff;
        }
    }

    retry = 0;
    while (retry < 10) {
        wait_event_or_exit(pad->ef, EF_QUERY_PAD, WEF_CLEAR, NULL);
        if (enter_config_cmd(id, pad) == 1) {
            pad->mode_config = 2;
            break;
        }
        retry++;
        if (retry >= 10) {
            pad->mode_config = 1;
            pad->mode_cur_id = id;
            pad->current_task = TASK_UPDATE_PAD;
            ExitThread();
        }
    }

    retry = 0;
    for (;;) {
        wait_event_or_exit(pad->ef, EF_QUERY_PAD, WEF_CLEAR, NULL);
        if (query_model_cmd(pad) == 1) {
            break;
        }
        retry++;
        if (retry >= 10) {
            pad->mode_cur_id = 0;
            pad->current_task = TASK_UPDATE_PAD;
            ExitThread();
        }
    }

    if (pad->is_init_mode == 1 && pad->mode_cur_offs != 0) {
        pad->mode_offs = 0;
        pad->mode_lock = 0;
        retry = 0;
        for (;;) {
            wait_event_or_exit(pad->ef, EF_QUERY_PAD, WEF_CLEAR, NULL);
            if (set_main_mode_cmd(pad) == 1) {
                break;
            }
            retry++;
            if (retry >= 10) {
                pad->req_state = 1;
                pad->current_task = TASK_UPDATE_PAD;
                ExitThread();
            }
        }
        pad->mode_cur_id = 0;
        pad->current_task = TASK_UPDATE_PAD;
        pad->is_init_mode = 0;
        ExitThread();
    }

    for (j = 0; j < pad->num_actuators; j++) {
        retry = 0;
        for (;;) {
            wait_event_or_exit(pad->ef, EF_QUERY_PAD, WEF_CLEAR, NULL);
            if (query_act_cmd(j, pad) == 1) {
                break;
            }
            retry++;
            if (retry >= 10) {
                pad->mode_cur_id = 0;
                pad->current_task = TASK_UPDATE_PAD;
                ExitThread();
            }
        }
    }

    for (j = 0; j < pad->num_act_combos; j++) {
        retry = 0;
        for (;;) {
            wait_event_or_exit(pad->ef, EF_QUERY_PAD, WEF_CLEAR, NULL);
            if (query_comb_cmd(j, pad) == 1) {
                break;
            }
            retry++;
            if (retry >= 10) {
                pad->mode_cur_id = 0;
                pad->current_task = TASK_UPDATE_PAD;
                ExitThread();
            }
        }
    }

    for (j = 0; j < pad->num_modes; j++) {
        retry = 0;
        for (;;) {
            wait_event_or_exit(pad->ef, EF_QUERY_PAD, WEF_CLEAR, NULL);
            if (query_mode_cmd(j, pad) == 1) {
                break;
            }
            retry++;
            if (retry >= 10) {
                pad->mode_cur_id = 0;
                pad->current_task = TASK_UPDATE_PAD;
                ExitThread();
            }
        }
    }

    retry = 0;
    for (;;) {
        wait_event_or_exit(pad->ef, EF_QUERY_PAD, WEF_CLEAR, NULL);
        if (set_act_align_cmd(pad) == 1) {
            break;
        }
        retry++;
        if (retry >= 10) {
            pad->req_state = 1;
            pad->current_task = TASK_UPDATE_PAD;
            ExitThread();
        }
    }

    if (pad->mode_config == 2 && (pad->model & 2)) {
        retry = 0;
        for (;;) {
            wait_event_or_exit(pad->ef, EF_QUERY_PAD, WEF_CLEAR, NULL);
            if (query_button_mask_cmd(pad) == 1) {
                break;
            }
            retry++;
            if (retry >= 10) {
                pad->mode_cur_id = 0;
                pad->current_task = TASK_UPDATE_PAD;
                ExitThread();
            }
        }
    }

    retry = 0;
    for (;;) {
        wait_event_or_exit(pad->ef, EF_QUERY_PAD, WEF_CLEAR, NULL);
        if (exit_config_cmd(pad) == 1) {
            break;
        }
        retry++;
        if (retry >= 10) {
            pad->mode_cur_id = 0;
            pad->current_task = TASK_UPDATE_PAD;
            ExitThread();
        }
    }

    retry = 0;
    for (;;) {
        wait_event_or_exit(pad->ef, EF_QUERY_PAD, WEF_CLEAR, NULL);
        if (find_pad_cmd(pad) == 1) {
            id = pad->mode_cur_id;
            pad->state = 5;
            pad->mode_cur_id = 0;
            pad->current_task = TASK_UPDATE_PAD;
            pad->is_init_mode = 0;
            pad->mode_cur_id = id;
            ExitThread();
            return;
        }
        retry++;
        if (retry >= 10) {
            pad->mode_cur_id = 0;
            pad->current_task = TASK_UPDATE_PAD;
            ExitThread();
        }
    }
}

static void set_main_mode_thread(void *arg) {
    struct ThreadInfo info;
    pad_state_t *pad;
    int retry = 0;

    (void)arg;
    ReferThreadStatus(TH_SELF, &info);
    pad = (pad_state_t *)info.option;
    pad->button_data_ready = 0;
    pad->state = 5;

    for (;;) {
        wait_event_or_exit(pad->ef, EF_SET_MAINMODE, WEF_CLEAR, NULL);
        if (enter_config_cmd(pad->mode_cur_id, pad) == 1) {
            break;
        }
        retry++;
        if (retry >= 10) {
            pad->req_state = 1;
            pad->current_task = TASK_UPDATE_PAD;
            ExitThread();
        }
    }

    retry = 0;
    for (;;) {
        wait_event_or_exit(pad->ef, EF_SET_MAINMODE, WEF_CLEAR, NULL);
        if (set_main_mode_cmd(pad) == 1) {
            break;
        }
        retry++;
        if (retry >= 10) {
            pad->req_state = 1;
            pad->current_task = TASK_UPDATE_PAD;
            ExitThread();
        }
    }

    retry = 0;
    for (;;) {
        wait_event_or_exit(pad->ef, EF_SET_MAINMODE, WEF_CLEAR, NULL);
        if (exit_config_cmd(pad) == 1) {
            break;
        }
        retry++;
        if (retry >= 10) {
            pad->req_state = 1;
            pad->current_task = TASK_UPDATE_PAD;
            ExitThread();
        }
    }

    pad->current_task = TASK_UPDATE_PAD;
    ExitThread();
}

static void set_act_align_thread(void *arg) {
    struct ThreadInfo info;
    pad_state_t *pad;
    int retry = 0;

    (void)arg;
    ReferThreadStatus(TH_SELF, &info);
    pad = (pad_state_t *)info.option;
    pad->button_data_ready = 0;
    pad->state = 5;

    for (;;) {
        wait_event_or_exit(pad->ef, EF_SET_ACTALIGN, WEF_CLEAR, NULL);
        if (enter_config_cmd(pad->mode_cur_id, pad) == 1) {
            break;
        }
        retry++;
        if (retry >= 10) {
            pad->req_state = 1;
            pad->current_task = TASK_UPDATE_PAD;
            ExitThread();
        }
    }

    retry = 0;
    for (;;) {
        wait_event_or_exit(pad->ef, EF_SET_ACTALIGN, WEF_CLEAR, NULL);
        if (set_act_align_cmd(pad) == 1) {
            break;
        }
        retry++;
        if (retry >= 10) {
            pad->req_state = 1;
            pad->current_task = TASK_UPDATE_PAD;
            ExitThread();
        }
    }

    retry = 0;
    for (;;) {
        wait_event_or_exit(pad->ef, EF_SET_ACTALIGN, WEF_CLEAR, NULL);
        if (exit_config_cmd(pad) == 1) {
            break;
        }
        retry++;
        if (retry >= 10) {
            pad->req_state = 1;
            pad->current_task = TASK_UPDATE_PAD;
            ExitThread();
        }
    }

    pad->current_task = TASK_UPDATE_PAD;
    ExitThread();
}

static void set_btn_info_thread(void *arg) {
    struct ThreadInfo info;
    pad_state_t *pad;
    int i, retry = 0;

    (void)arg;
    ReferThreadStatus(TH_SELF, &info);
    pad = (pad_state_t *)info.option;
    pad->button_data_ready = 0;
    pad->state = 5;

    for (;;) {
        wait_event_or_exit(pad->ef, EF_SET_BTNINFO, WEF_CLEAR, NULL);
        if (enter_config_cmd(pad->mode_cur_id, pad) == 1) {
            break;
        }
        retry++;
        if (retry >= 10) {
            pad->req_state = 1;
            pad->current_task = TASK_UPDATE_PAD;
            ExitThread();
        }
    }

    retry = 0;
    for (;;) {
        wait_event_or_exit(pad->ef, EF_SET_BTNINFO, WEF_CLEAR, NULL);
        if (set_button_info_cmd(pad) == 1) {
            break;
        }
        retry++;
        if (retry >= 10) {
            pad->req_state = 1;
            pad->current_task = TASK_UPDATE_PAD;
            ExitThread();
        }
    }

    for (i = 0; i < 12; i++) {
        retry = 0;
        for (;;) {
            wait_event_or_exit(pad->ef, EF_SET_BTNINFO, WEF_CLEAR, NULL);
            if (set_vref_param_cmd(i, pad) == 1) {
                break;
            }
            retry++;
            if (retry >= 10) {
                pad->req_state = 1;
                pad->current_task = TASK_UPDATE_PAD;
                ExitThread();
            }
        }
    }

    retry = 0;
    for (;;) {
        wait_event_or_exit(pad->ef, EF_SET_BTNINFO, WEF_CLEAR, NULL);
        if (exit_config_cmd(pad) == 1) {
            break;
        }
        retry++;
        if (retry >= 10) {
            pad->req_state = 1;
            pad->current_task = TASK_UPDATE_PAD;
            ExitThread();
        }
    }

    pad->press_mode = 1;
    pad->current_task = TASK_UPDATE_PAD;
    ExitThread();
}

static void set_vref_param_thread(void *arg) {
    struct ThreadInfo info;
    pad_state_t *pad;
    int i, retry = 0;

    (void)arg;
    ReferThreadStatus(TH_SELF, &info);
    pad = (pad_state_t *)info.option;
    pad->button_data_ready = 0;
    pad->state = 5;

    for (;;) {
        wait_event_or_exit(pad->ef, EF_SET_VREF, WEF_CLEAR, NULL);
        if (enter_config_cmd(pad->mode_cur_id, pad) == 1) {
            break;
        }
        retry++;
        if (retry >= 10) {
            pad->req_state = 1;
            pad->current_task = TASK_UPDATE_PAD;
            ExitThread();
        }
    }

    for (i = 0; i < 12; i++) {
        retry = 0;
        for (;;) {
            wait_event_or_exit(pad->ef, EF_SET_VREF, WEF_CLEAR, NULL);
            if (set_vref_param_cmd(i, pad) == 1) {
                break;
            }
            retry++;
            if (retry >= 10) {
                pad->req_state = 1;
                pad->current_task = TASK_UPDATE_PAD;
                ExitThread();
            }
        }
    }

    retry = 0;
    for (;;) {
        wait_event_or_exit(pad->ef, EF_SET_VREF, WEF_CLEAR, NULL);
        if (exit_config_cmd(pad) == 1) {
            break;
        }
        retry++;
        if (retry >= 10) {
            pad->req_state = 1;
            pad->current_task = TASK_UPDATE_PAD;
            ExitThread();
        }
    }

    pad->current_task = TASK_UPDATE_PAD;
    ExitThread();
}

static int parse_args(int argc, char *argv[]) {
    int high = 20;
    int low = 46;
    int i;

    for (i = 1; i < argc; i++) {
        if (strncmp("thpri=", argv[i], 6) == 0) {
            char *p = argv[i] + 6;
            if (isdigit(*p)) {
                int val = strtol(p, NULL, 10);
                if (val < 9 || val >= 124) {
                    printf("PADMAN : invalid priority %d\n", val);
                    return 0;
                }
                high = val;
            }
            while (isdigit(*p)) {
                p++;
            }
            if (*p == ',') {
                if (isdigit(p[1])) {
                    int val = strtol(p + 1, NULL, 10);
                    if (val < 9 || val >= 124) {
                        printf(" SDR driver error: invalid priority %d\n", val);
                        return 0;
                    }
                    low = val;
                }
            }
            if (low < high) {
                printf("PADMAN : high prio thread must be higher than low prio thread\n");
                low = high;
            }
        }
    }

    pad_mgr.prio_high = high;
    pad_mgr.prio_low = low;
    return 1;
}

int start(int argc, char *argv[]) {
    pad_mgr.initialized = 0;
    vblank_end_flag = 0;
    pad_mgr.prio_high = 20;
    pad_mgr.prio_low = 46;

    if (argc >= 2) {
        parse_args(argc, argv);
    }

    if (pad_mgr.prio_high != 20 || pad_mgr.prio_low != 46) {
        if (warning_level != 0) {
            Kprintf("padman: thread priority: high=%d, low=%d\n",
                    pad_mgr.prio_high, pad_mgr.prio_low);
        }
    }

    if (RegisterLibraryEntries(&_exp_padman) != 0) {
        if (warning_level != 0) {
            Kprintf("padman: RegisterLibraryEntries Faild\n");
        }
        return NO_RESIDENT_END;
    }

    if (pad_sif_init(pad_mgr.prio_low) == 0) {
        if (warning_level != 0) {
            Kprintf("padman: sif_init Faild\n");
        }
        return NO_RESIDENT_END;
    }

    return RESIDENT_END;
}

int padInit(void *ee_addr) {
    struct EventFlagParam ef_param;
    struct ThreadParam th_param;
    int oldstat;

    if (pad_mgr.initialized == 1) {
        padEnd();
    }

    warning_level = 1;
    pad_mgr.vblank.ready = 0;
    pad_mgr.vblank.busy = 1;
    pad_mgr.vblank.end_flag = 0;
    pad_mgr.ee_addr = ee_addr;

    sio2cmd_init();
    dev_find_init();
    dev_mouse_init();
    dev_negcon_init();
    dev_konamigun_init();
    dev_digital_init();
    dev_joystick_init();
    dev_guncon_init();
    dev_analog_init();
    dev_jogcon_init();
    dev_config_init();
    sio2tr_init();

    open_ports[0] = 0;
    open_ports[1] = 0;

    ef_param.attr = EA_MULTI;
    ef_param.initPattern = 0;
    pad_mgr.vblank.ef = CreateEventFlag(&ef_param);
    if (pad_mgr.vblank.ef == 0) {
        goto err;
    }

    th_param.attr = TH_C;
    th_param.entry = sio2_transfer_thread;
    th_param.stackSize = 0x800;
    th_param.initPriority = pad_mgr.prio_high;
    pad_mgr.vblank.main_thid = CreateThread(&th_param);
    if (pad_mgr.vblank.main_thid == 0) {
        goto err;
    }
    StartThread(pad_mgr.vblank.main_thid, NULL);

    th_param.attr = TH_C;
    th_param.entry = main_update_thread;
    th_param.stackSize = 0x1000;
    th_param.initPriority = pad_mgr.prio_low;
    pad_mgr.vblank.update_thid = CreateThread(&th_param);
    if (pad_mgr.vblank.update_thid == 0) {
err:
        return 0;
    }
    StartThread(pad_mgr.vblank.update_thid, NULL);

    CpuSuspendIntr(&oldstat);
    RegisterVblankHandler(VB_START, 16, vblank_start, &pad_mgr.vblank);
    RegisterVblankHandler(VB_END, 16, vblank_end, &pad_mgr.vblank);
    CpuEnableIntr(oldstat);

    pad_mgr.vblank.ready = 1;
    pad_mgr.initialized = 1;
    return 1;
}

int padEnd(void) {
    int port, slot;

    if (pad_mgr.initialized == 0) {
        return 1;
    }

    for (port = 0; port < 2; port++) {
        int *open_slot = &open_ports[port];
        for (slot = 0; slot < 4; slot++) {
            if ((*open_slot >> slot) & 1) {
                padPortClose(port, slot, 1);
            }
        }
    }

    SetEventFlag(pad_mgr.vblank.ef, EF_EXIT_THREAD);
    pad_mgr.vblank.end_flag = 1;
    WaitEventFlag(pad_mgr.vblank.ef, 8, WEF_OR | WEF_CLEAR, NULL);
    delete_main_threads(&pad_mgr.vblank);

    while (ReleaseVblankHandler(VB_START, vblank_start) != 0) {
    }
    while (ReleaseVblankHandler(VB_END, vblank_end) != 0) {
    }

    pad_mgr.initialized = 0;
    return 1;
}

int padPortOpen(int port, int slot, int pad_area, u_int *stat) {
    struct EventFlagParam ef_param;
    struct ThreadParam th_param;
    pad_state_t *pad;
    int *open_slot;

    if (port < 0 || port >= 2) {
        return 0;
    }
    if (slot < 0 || slot >= 4) {
        return 0;
    }

    pad = &pad_states[port][slot];
    *stat = (u_int)&pad->ee_act[0];
    open_slot = &open_ports[port];
    pad->ee_act[0].frame = 0;
    pad->ee_act[1].frame = 0;
    pad->ee_act[0].active = 0;
    pad->ee_act[1].active = 0;
    pad->ee_act[0].reserved = 0;
    pad->ee_act[1].reserved = 0;

    if ((*open_slot >> slot) & 1) {
        return 0;
    }

    pad->port = (short)port;
    pad->slot = (short)slot;
    *open_slot |= (1 << slot);

    pad->state = 5;
    pad->mode_cur_id = 0;
    pad->req_state = 0;
    pad->frame = 0;
    pad->ee_addr = pad_area;
    pad->button_data_ready = 0;
    pad->act_dir_size = 0;
    pad->press_mode = 0;
    pad->current_task = TASK_NONE;
    pad->run_task = TASK_NONE;
    pad->unused_448 = 0;
    pad->is_init_mode = 1;
    pad->stat70bit = 0;

    ef_param.attr = EA_MULTI;
    ef_param.initPattern = 0;
    pad->ef = CreateEventFlag(&ef_param);
    if (pad->ef == 0) {
        return 0;
    }

    th_param.option = (u_int)pad;
    th_param.attr = TH_C;
    th_param.entry = update_pad_thread;
    th_param.stackSize = 0x600;
    th_param.initPriority = pad_mgr.prio_low;
    pad->update_thid = CreateThread(&th_param);
    if (pad->update_thid == 0) {
        return 0;
    }

    th_param.option = (u_int)pad;
    th_param.attr = TH_C;
    th_param.entry = query_pad_thread;
    th_param.stackSize = 0x600;
    th_param.initPriority = pad_mgr.prio_low;
    pad->query_thid = CreateThread(&th_param);
    if (pad->query_thid == 0) {
        return 0;
    }

    th_param.option = (u_int)pad;
    th_param.attr = TH_C;
    th_param.entry = set_main_mode_thread;
    th_param.stackSize = 0x400;
    th_param.initPriority = pad_mgr.prio_low;
    pad->set_main_mode_thid = CreateThread(&th_param);
    if (pad->set_main_mode_thid == 0) {
        return 0;
    }

    th_param.option = (u_int)pad;
    th_param.attr = TH_C;
    th_param.entry = set_act_align_thread;
    th_param.stackSize = 0x400;
    th_param.initPriority = pad_mgr.prio_low;
    pad->set_act_align_thid = CreateThread(&th_param);
    if (pad->set_act_align_thid == 0) {
        return 0;
    }

    th_param.option = (u_int)pad;
    th_param.attr = TH_C;
    th_param.entry = set_btn_info_thread;
    th_param.stackSize = 0x400;
    th_param.initPriority = pad_mgr.prio_low;
    pad->set_btn_info_thid = CreateThread(&th_param);
    if (pad->set_btn_info_thid == 0) {
        return 0;
    }

    th_param.option = (u_int)pad;
    th_param.attr = TH_C;
    th_param.entry = set_vref_param_thread;
    th_param.stackSize = 0x400;
    th_param.initPriority = pad_mgr.prio_low;
    pad->set_vref_param_thid = CreateThread(&th_param);
    if (pad->set_vref_param_thid == 0) {
        return 0;
    }

    if (pad->current_task >= 2) {
        return 0;
    }

    pad->current_task = TASK_UPDATE_PAD;
    StartThread(pad->update_thid, NULL);
    return 1;
}

int padPortClose(int port, int slot, int wait) {
    u_long respat = 0;
    int *open_slot = &open_ports[port];
    pad_state_t *pad = &pad_states[port][slot];

    if (!((*open_slot >> slot) & 1)) {
        return 0;
    }
    if (pad->req_state == 2) {
        return 0;
    }

    pad->run_task = TASK_CLOSE_PORT;
    pad->task_thid = 0;
    pad->req_state = 2;
    pad->close_wait = wait;

    if (wait != 0) {
        WaitEventFlag(pad->ef, EF_CLOSE_DONE, WEF_CLEAR, &respat);
        DeleteEventFlag(pad->ef);
        pad->ef = 0;
    }
    return 1;
}

int padReadData(int port, int slot, u_char *data) {
    pad_state_t *pad = &pad_states[port][slot];
    int i;

    if (pad->button_data_ready == 1) {
        data[0] = 0;
        data[1] = pad->mode_cur_id;
        data[31] = pad->button_status[2];
        for (i = 2; i < 31; i++) {
            data[i] = pad->button_status[i + 1];
        }

        if (pad->mode_cur_id == 0x12) {
            data[2] = 0xff;
            data[3] = 0xff;
            data[4] = 0;
            data[5] = 0;
        }

        if (pad->mode_cur_id == 0x79) {
            u_short btns = (u_short)~((data[2] << 8) | data[3]);

            if (btns & 0x2000) { if (data[8] == 0) data[8] = 1; } else if (data[8] != 0) data[8] = 0;
            if (btns & 0x8000) { if (data[9] == 0) data[9] = 1; } else if (data[9] != 0) data[9] = 0;
            if (btns & 0x1000) { if (data[10] == 0) data[10] = 1; } else if (data[10] != 0) data[10] = 0;
            if (btns & 0x4000) { if (data[11] == 0) data[11] = 1; } else if (data[11] != 0) data[11] = 0;
            if (btns & 0x0010) { if (data[12] == 0) data[12] = 1; } else if (data[12] != 0) data[12] = 0;
            if (btns & 0x0020) { if (data[13] == 0) data[13] = 1; } else if (data[13] != 0) data[13] = 0;
            if (btns & 0x0040) { if (data[14] == 0) data[14] = 1; } else if (data[14] != 0) data[14] = 0;
            if (btns & 0x0080) { if (data[15] == 0) data[15] = 1; } else if (data[15] != 0) data[15] = 0;
            if (btns & 0x0004) { if (data[16] == 0) data[16] = 1; } else if (data[16] != 0) data[16] = 0;
            if (btns & 0x0008) { if (data[17] == 0) data[17] = 1; } else if (data[17] != 0) data[17] = 0;
            if (btns & 0x0001) { if (data[18] == 0) data[18] = 1; } else if (data[18] != 0) data[18] = 0;
            if (btns & 0x0002) { if (data[19] == 0) data[19] = 1; } else if (data[19] != 0) data[19] = 0;
        }

        return 32;
    } else {
        data[0] = 0xff;
        for (i = 1; i < 32; i++) {
            data[i] = 0;
        }
        return 0;
    }
}

int padGetModeConfig(int port, int slot) {
    pad_state_t *pad = &pad_states[port][slot];
    return pad->mode_config;
}

u_int padInfoAct(int port, int slot, int actno, int term) {
    pad_state_t *pad = &pad_states[port][slot];

    if (pad->current_task != TASK_UPDATE_PAD) {
        return 0;
    }
    if (pad->mode_config < 2) {
        return 0;
    }
    if (actno == -1) {
        return pad->num_actuators;
    }
    if (actno >= pad->num_actuators) {
        return -1;
    }
    if (term == 1) {
        return pad->act_data[actno][0];
    }
    if (term == 2) {
        return pad->act_data[actno][1];
    }
    if (term == 3) {
        return pad->act_data[actno][2];
    }
    if (term == 4) {
        return pad->act_data[actno][3];
    }
    return -1;
}

u_int padInfoComb(int port, int slot, int listno, int offs) {
    pad_state_t *pad = &pad_states[port][slot];

    if (pad->current_task != TASK_UPDATE_PAD) {
        return 0;
    }
    if (pad->mode_config < 2) {
        return -1;
    }
    if (listno == -1) {
        return pad->num_act_combos;
    }
    if (listno >= pad->num_act_combos) {
        return -1;
    }
    if (offs == -1) {
        return pad->comb_data[listno][0];
    }
    if (offs == 0) {
        return pad->comb_data[listno][1];
    }
    if (offs == 1) {
        return pad->comb_data[listno][2];
    }
    if (offs == 2) {
        return pad->comb_data[listno][3];
    }
    return -1;
}

u_int padInfoMode(int port, int slot, int term, int offs) {
    pad_state_t *pad = &pad_states[port][slot];

    if (pad->current_task != TASK_UPDATE_PAD) {
        return 0;
    }
    if (pad->req_state == 2) {
        return 0;
    }

    switch (term) {
    case 1:
        if (pad->mode_cur_id == 0xf3) {
            return 0;
        }
        return pad->mode_cur_id >> 4;
    case 2:
        if (pad->mode_config == 1) {
            return 0;
        }
        return pad->mode_table[pad->mode_cur_offs];
    case 3:
        if (pad->mode_config == 1) {
            return 0;
        }
        return pad->mode_cur_offs;
    case 4:
        if (pad->mode_config == 1) {
            return 0;
        }
        if (offs == -1) {
            return pad->num_modes;
        }
        if (offs >= pad->num_modes) {
            return 0;
        }
        return pad->mode_table[offs];
    default:
        return -1;
    }
}

int padSetActDirect(int port, int slot, u_char *data) {
    pad_state_t *pad = &pad_states[port][slot];
    int i;

    if (pad->current_task != TASK_UPDATE_PAD) {
        return 0;
    }
    check_act_current(port, slot, data);
    for (i = 0; i < 6; i++) {
        pad->act_dir_data[i] = data[i];
    }
    pad->act_dir_size = 6;
    return 1;
}

int padSetMainMode(int port, int slot, int offs, int lock) {
    pad_state_t *pad = &pad_states[port][slot];

    if (pad->current_task != TASK_UPDATE_PAD) {
        return 0;
    }
    if (pad->mode_config < 2) {
        return 0;
    }
    if (offs >= pad->num_modes) {
        return 0;
    }
    if (pad->req_state == 2) {
        return 0;
    }

    pad->mode_offs = (u_char)offs;
    pad->mode_lock = (u_char)lock;
    pad->run_task = TASK_SET_MAINMODE;
    pad->req_state = 2;
    pad->task_thid = pad->set_main_mode_thid;
    return 1;
}

int padSetActAlign(int port, int slot, u_char *data) {
    pad_state_t *pad = &pad_states[port][slot];
    int i;

    if (pad->current_task != TASK_UPDATE_PAD) {
        return 0;
    }
    if (pad->mode_config < 2) {
        return 0;
    }
    if (pad->req_state == 2) {
        return 0;
    }

    for (i = 0; i < 6; i++) {
        pad->act_align_data[i] = data[i];
    }
    pad->req_state = 2;
    pad->run_task = TASK_SET_ACTALIGN;
    pad->task_thid = pad->set_act_align_thid;
    return 1;
}

int padSetVrefParam(int port, int slot, u_char *param) {
    pad_state_t *pad = &pad_states[port][slot];
    int i;

    if (pad->current_task != TASK_UPDATE_PAD) {
        return 0;
    }
    if (pad->mode_config < 2 || pad->model < 2 || pad->req_state == 2) {
        return 0;
    }

    for (i = 0; i < 12; i++) {
        pad->vref_param[i] = param[i];
    }
    pad->run_task = TASK_SET_VREF;
    pad->req_state = 2;
    pad->task_thid = pad->set_vref_param_thid;
    return 1;
}

int padSetButtonInfo(int port, int slot, u_int info) {
    pad_state_t *pad = &pad_states[port][slot];
    int i;

    if (pad->current_task != TASK_UPDATE_PAD) {
        return 0;
    }
    if (pad->mode_config < 2) {
        return 0;
    }
    if (!(pad->model & 2)) {
        return 0;
    }
    if (pad->req_state == 2) {
        return 0;
    }

    info = (info << 6) | 0x3f;
    pad->button_info[0] = (u_char)(info & 0xff);
    pad->button_info[1] = (u_char)((info >> 8) & 0xff);
    pad->button_info[2] = (u_char)((info >> 16) & 0xff);
    pad->button_info[3] = (u_char)((info >> 24) & 0xff);

    for (i = 0; i < 12; i++) {
        pad->vref_param[i] = 2;
    }
    pad->run_task = TASK_SET_BTNINFO;
    pad->req_state = 2;
    pad->task_thid = pad->set_btn_info_thid;
    return 1;
}

int padInfoPressMode(int port, int slot) {
    pad_state_t *pad = &pad_states[port][slot];

    if (pad->current_task != TASK_UPDATE_PAD) {
        return 0;
    }
    if (pad->mode_config < 2 || pad->model < 2) {
        return 0;
    }
    return pad->button_mask[0]
           + (pad->button_mask[1] << 8)
           + (pad->button_mask[2] << 16)
           + (pad->button_mask[3] << 24);
}

int padGetPortMax(void) {
    return 2;
}

int padGetSlotMax(int port) {
    return sio2_mtap_get_slot_max(port);
}

int padGetModVersion(void) {
    return Module.version;
}

int padSetWarningLevel(int level) {
    warning_level = level;
    return 1;
}
