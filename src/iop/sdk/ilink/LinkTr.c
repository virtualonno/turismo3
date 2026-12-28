#include "iop/types.h"
#include "iop/stdio.h"
#include "iop/sysclib.h"
#include "iop/vxcompat.h"

typedef char *va_list;
#define va_start(AP, LASTARG) ((AP) = ((char *) __builtin_next_arg (LASTARG)))
#define va_end(AP) ((void) 0)
#define __va_rounded_size(TYPE) (((sizeof(TYPE) + sizeof(int) - 1) / sizeof(int)) * sizeof(int))
#define va_arg(AP, TYPE) ((AP) = (char *)(((u_int)(AP) + __va_rounded_size(TYPE) - 1) & -__va_rounded_size(TYPE)) + __va_rounded_size(TYPE), *((TYPE *)((AP) - __va_rounded_size(TYPE))))

/* hexdump is called with 4 arguments (addr, ptr, len, width) */
extern int ilink_hexdump(u_int addr, void *ptr, int nbytes, int width) __asm__("hexdump");

#define ASSERT_LINE(line, cond, expr) ((cond) ? (void)0 : assert_fail(expr, "LinkTr.c", line))

/* External functions (LinkLk / LinkCsr) */
extern int link_get_guid(void *out);
extern void arx_intr_disable(void);
extern void atx_intr_disable(void);
extern int phy_read(int reg);
extern int phy_write(int reg, int val);
extern int phy_send_link_on(int a);
extern int phy_send_config(int a, int b);
extern int phy_bus_reset(int a, int b);
extern int link_disable(void);
extern int link_enable(void);
extern void link_phy_set_contender(int a);
extern int link_check_cycle_master(void);
extern u_int link_get_cycle_time(void);
extern u_int link_get_bus_time(void);
extern void link_arx_disable(void);
extern void link_atx_disable(void);
extern void link_read_node_ids_reg(void *buf);
extern int link_set_fifo_config(void *a, void *b, void *c, void *d);
extern int link_set_max_tx_size(int val);
extern int link_set_max_rx_size(int val);
extern int link_get_max_tx_size(void);
extern int link_get_max_rx_size(void);
extern int link_send_async_packet(void *ent);
extern int link_send_stream_packet(void *ent);
extern int link_send_packet(void *ent);
extern void link_shutdown(void);
extern int link_init(void);
extern void *link_recv_packet(int a);
extern int link_get_intr0(void);
extern int link_get_intr0_dup(void);
extern int link_get_tx_ack(void);
extern void link_loopback_trailer(void *ent);
extern int link_pht_write(u_int dst, u_int hi, u_int lo, int *total, int maxp, int cnt, void *iov, int spd, int *rcode, int gen);
extern int link_pht_read(u_int dst, u_int hi, u_int lo, int *total, int maxp, int cnt, void *iov, int spd, int *rcode, int gen);
extern void *pb_alloc(int size);
extern void pb_free(void *pkt);
extern int pb_get_status(void *pkt);
extern void pb_set_length(void *pkt, int len);
extern void pb_set_speed(void *pkt, int spd);
extern void pb_set_gen1(void *pkt, int gen);
extern int pb_get_tcode(void *pkt);
extern int pb_get_rcode(void *pkt);
extern int pb_get_data_len(void *pkt);
extern int pb_get_quad_data(void *pkt);
extern void *pb_get_payload(void *pkt);
extern void pb_set_src_id2(void *pkt, u_int dst);
extern void pb_set_addr_hi(void *pkt, u_int hi);
extern void pb_set_addr_lo(void *pkt, u_int lo);
extern void pb_set_tcode(void *pkt, int tcode);
extern void pb_set_ext_tcode(void *pkt, int ext);
extern void pb_set_data_len(void *pkt, int dlen);
extern void pb_set_quad_data(void *pkt, u_int qval);
extern void pb_set_payload_word(void *pkt, int nq, int pad);
extern int add_unit_dir(u_int len, void *data);
extern int del_unit_dir(int id);
extern int add_responder(int addr_hi, int addr_lo, int len, int wr_handler, int wr_cb, int rd_handler, int rd_cb, int lk_handler, int lk_cb);
extern int del_responder(int id);
extern void csr_reset(int a);
extern void csr_set_node_id(int a, int b);
extern void csr_enable_cmc(void);
extern void csr_disable_cmc(void);
extern void csr_set_max_rec(int a);
extern void csr_rebuild_rom(void);
extern void linkResponderTaskDelete(void);
extern int linkResponderTaskCreate(int a);

struct PktEnt;
struct IovEnt;
int link_post_event(int mask);
void ev_signal_all(int bits);
int sce1394SbGenNumber(void);
int tr_get_status(int handle, int *out_rcode);
int tr_pht_writev(int handle, u_int hi, u_int lo, int iovcnt, struct IovEnt *iov);
int tr_pht_readv(int handle, u_int hi, u_int lo, int iovcnt, struct IovEnt *iov);
static void linkRxTaskEntry(void *arg);
static void linkTxTaskEntry(void *arg);
static void linkTxResTaskEntry(void *arg);
static void linkRxResTaskEntry(void *arg);
static void linkEventTaskEntry(void *arg);
static void linkTaskEntry(void *arg);
int tr_release_pkt(struct PktEnt *ent, int do_free);

/* External link and CSR state */
extern int link_arx_fifo_max;
extern int link_node_id;
extern int link_bus_id;
extern int link_generation;
extern int link_tx_disabled;
extern int link_ack_mode;
extern int link_retry_mode;
extern int link_max_node_id;
extern int linkResponderTaskPriority;
extern int linkResponderTaskId;

extern int link_is_root __asm__("cmn_02_link_is_root");
extern int link_selfid_nodes __asm__("cmn_05_link_selfid_nodes");
extern int link_selfid_quads __asm__("cmn_07_link_selfid_quads");
extern int link_selfid_buf[252] __asm__("cmn_09_link_selfid_buf");
extern int link_split_timeout[2] __asm__("cmn_10_link_split_timeout");
extern MSG_Q_ID linkResponderMsgQ __asm__("cmn_46_linkResponderMsgQ");

/* Types */
typedef struct TrStat {
    int ack_lost;
    int retry_max;
    int dt_err;
    int compl;
    int tr_timeo;
    int rejected;
} TrStat;

typedef struct PktHdr {
    union {
        u_int word0;
        struct {
            u_int pri : 4;
            u_int tCode : 4;
            u_int rt : 2;
            u_int tLabel : 6;
            u_int dst_node : 6;
            u_int dst_bus : 10;
        } f;
        u_short hw[2];
        u_char b[4];
    } q0;
    union {
        u_int word1;
        struct {
            u_int offset_hi : 16;
            u_int src_node : 6;
            u_int src_bus : 10;
        } f;
        struct {
            u_int res : 12;
            u_int rcode : 4;
            u_int src_node : 6;
            u_int src_bus : 10;
        } rf;
        u_short hw[2];
    } q1;
    u_int offset_lo;
    union {
        u_int word3;
        u_short hw[2];
    } q3;
    u_int data[1];
} PktHdr;

typedef struct PktEnt {
    PktHdr *pkt;
    u_int pad04;
    u_int pad08;
    short len;
    short err;
    MSG_Q_ID replyQ;
    u_int user_arg;
    short ack;
    short dst_node;
    int gen;
    int res;
    u_int timestamp;
    struct PktEnt *next;
} PktEnt;

typedef struct TrReqVec {
    PktEnt *ent;
    int flag;
    MSG_Q_ID replyQ;
} TrReqVec;

typedef struct TrCtx {
    void *magic;
    int user_val;
    MSG_Q_ID reply_q;
    union {
        u_int word;
        u_short hw[2];
        struct {
            u_int node : 6;
            u_int bus : 10;
            u_int pad : 16;
        } f;
    } dst;
    int flags;
    int speed;
    int max_payload;
    int err;
    int rcode;
    int gen;
    int pad[8];
} TrCtx;

typedef struct IovEnt {
    int len;
    void *buf;
} IovEnt;

typedef struct EvSlot {
    SEM_ID sem;
    u_int mask;
    u_int bits;
} EvSlot;

#define BSWAP32(x) ((((x) >> 8) & 0xff00) | (((x) & 0xff00) << 8) | ((x) << 24) | (((x) >> 24) & 0xff))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

/* Shared transaction layer state */
SEM_ID tr_tx_done_sem __asm__("cmn_20_tx_done_sem");
MSG_Q_ID tr_rx_res_q __asm__("cmn_21a_rx_res_q");
int tr_cmn_pad_1 __asm__("cmn_21b_pad");
extern TrStat tr_stat __asm__("cmn_22_tr_stat");
SEM_ID tr_event_sem __asm__("cmn_23_event_flag");
SEM_ID tr_rx_sem __asm__("cmn_24_rx_sem");
MSG_Q_ID tr_aux_msg_q __asm__("cmn_25a_cmn_17b70");
int tr_cmn_pad_2 __asm__("cmn_25b_pad");
MSG_Q_ID tr_event_q __asm__("cmn_26a_cmn_17b78");
int tr_cmn_pad_3 __asm__("cmn_26b_pad");

/* Initialized transaction state */
#ifdef VERSION_JP
char _ilink_version[16] = "PsIIilink   2200";
#else
char _ilink_version[16] = "PsIIilink   2240";
#endif

static const char *linkTaskName = "link1394";
static int linkTaskPrio = 0x1c;
static int linkTaskOpt = 0;
static int linkTaskStack = 0x2000;
static int linkTaskId = -1;

static const char *linkEventTaskName = "linkEvent";
static int linkEventTaskPrio = 0x22;
static int linkEventTaskOpt = 0;
static int linkEventTaskStack = 0x2000;
static int linkEventTaskId = -1;

static const char *linkRxResTaskName = "linkRxRes";
static int linkRxResTaskPrio = 0x22;
static int linkRxResTaskOpt = 0;
static int linkRxResTaskStack = 0x2000;
static int linkRxResTaskId = -1;

static const char *linkRxTaskName = "linkRx";
static int linkRxTaskPrio = 0x22;
static int linkRxTaskOpt = 0;
static int linkRxTaskStack = 0x2000;
static int linkRxTaskId = -1;

static const char *linkTxResTaskName = "linkTxRes";
static int linkTxResTaskPrio = 0x22;
static int linkTxResTaskOpt = 0;
static int linkTxResTaskStack = 0x2000;
static int linkTxResTaskId = -1;

static const char *linkTxTaskName = "linkTx";
static int linkTxTaskPrio = 0x22;
static int linkTxTaskOpt = 0;
static int linkTxTaskStack = 0x2000;
static int linkTxTaskId = -1;

static int tr_debug_flag = 0;
int link_quiet = 1;
static int dprintf_enable = 0;

/* File-scope transaction state */
static SEM_ID tx_sem;
static SEM_ID blkSem;
static MSG_Q_ID tx_req_q;
static MSG_Q_ID tx_res_q;
static SEM_ID tlabel_sem;
static PktEnt *free_blk_head;
static int free_blk_cnt;
static void *pkt_buff;
static PktEnt *pkt_ent;
static int dreq_disable;
static int tr_bss_pad_1[2];
static PktEnt *tr_pend[64];
static WDOG_ID tr_pend_timer[64];
static char tr_pend_timer_started[64];
static char tlabel_used[64];
static char next_tlabel;
static int tr_timeout_ticks;
static int tr_bss_pad_2[6];
static void (*ev_cb[16])(int, int);
static int link_event_bits;
static int link_cmc_conf;
static int init_count;
static EvSlot ev_slots[8];

void tr_stat_clear(void) {
    bzero((void *)&tr_stat, sizeof(tr_stat));
}

void tr_stat_print(void) {
    TrStat *p = &tr_stat;
    link_dprintf("compl:%d, ack-lost:%d, retry-max:%d, d/t-err:%d, tr-timeo:%d, rejected: %d\n",
                 p->compl, p->ack_lost, p->retry_max,
                 p->dt_err, p->tr_timeo, p->rejected);
}

int tr_debug_stub_1(void) {
    return -1;
}

int tr_debug_stub_2(void) {
    return -1;
}

int tr_debug_stub_3(void) {
    return -1;
}

void link_dump_packet(void *buf, int len) {
    if (!link_quiet) {
        if (len > 1068) {
            len = 1068;
        }
        ilink_hexdump(0, buf, len, 4);
    }
}

int link_dprintf(const char *fmt, ...) {
    va_list ap;
    int args[8];
    int i;

    if (dprintf_enable != 0) {
        va_start(ap, fmt);
        for (i = 0; i < 8; i++) {
            args[i] = va_arg(ap, int);
        }
        va_end(ap);
        Kprintf(fmt, args[0], args[1], args[2], args[3],
                args[4], args[5], args[6], args[7]);
    }
}

void link_vprintf(const char *fmt, ...) {
    va_list ap;
    int args[6];
    int i;

    if (link_quiet == 0) {
        va_start(ap, fmt);
        for (i = 0; i < 6; i++) {
            args[i] = va_arg(ap, int);
        }
        va_end(ap);
        link_dprintf(fmt, args[0], args[1], args[2], args[3], args[4], args[5]);
    }
}

void link_putchar(int c) {
    if (link_quiet == 0) {
        putchar(c);
    }
}

void link_err_print(int line, const char *name, u_int arg) {
    link_dprintf("error at line %d: %s(0x%08x): 0x%08x\n", line, name, arg, errnoGet());
}

void free_blk_pool(void) {
    free_blk_head = NULL;
    free_blk_cnt = 0;
    if (blkSem != NULL) {
        if (semDelete(blkSem) == -1) {
            link_err_print(646, "semDelete", (u_int)blkSem);
        }
        blkSem = NULL;
    }
    if (pkt_buff != NULL) {
        ilink_free(pkt_buff);
        pkt_buff = NULL;
    }
    if (pkt_ent != NULL) {
        ilink_free(pkt_ent);
        pkt_ent = NULL;
    }
}

int init_blk_pool(int nblks) {
    int i;

    if (blkSem != NULL) {
        assert_fail("blkSem == NULL", "LinkTr.c", 669);
    }
    blkSem = semBCreate(0, 0);
    if (blkSem == NULL) {
        link_err_print(672, "semBCreate", 0);
        return -1;
    }

    pkt_buff = ilink_malloc(nblks * 2068);
    if (pkt_buff == NULL) {
        link_dprintf("can't alloc pkt_buff\n");
        return -1;
    }
    link_vprintf("pkt_buff = 0x%08x\n", pkt_buff);

    pkt_ent = (PktEnt *)ilink_malloc(nblks * sizeof(PktEnt));
    if (pkt_ent == NULL) {
        link_dprintf("can't alloc pkt_ent\n");
        ilink_free(pkt_buff);
        return -1;
    }
    link_vprintf("pkt_ent = 0x%08x\n", pkt_ent);

    bzero(pkt_ent, nblks * sizeof(PktEnt));
    for (i = 0; i < nblks; i++) {
        pkt_ent[i].pkt = (PktHdr *)((char *)pkt_buff + i * 2068);
        pkt_ent[i].next = &pkt_ent[i + 1];
    }
    pkt_ent[i - 1].next = NULL;
    free_blk_cnt = i;
    free_blk_head = pkt_ent;
    link_vprintf("%d block buff on DRAM\n", nblks);
    return 0;
}

PktEnt *alloc_blk(int size, int timeout) {
    PktEnt *blk;

    taskLock();
retry:
    blk = free_blk_head;
    if (blk == NULL) {
        if (semTake(blkSem, timeout) != -1) {
            goto retry;
        }
        switch (errnoGet()) {
        case -4:
        case -3:
            break;
        case -2:
            errnoSet(0x02580001);
            break;
        default:
            link_dprintf("alloc_blk: blkSem: 0x%x\n", errnoGet());
            break;
        }
        taskUnlock();
        return NULL;
    }
    free_blk_head = blk->next;
    blk->next = NULL;
    free_blk_cnt--;
    taskUnlock();
    return blk;
}

void *realloc_blk(void *p) {
    return p;
}

void free_blk(PktEnt *blk) {
    int lock_mode;
    int key;

    ASSERT_LINE(792, blk, "blk");
    lock_mode = 1;
    if (lock_mode == 1) {
        key = intLock();
    } else {
        taskLock();
    }
    blk->next = free_blk_head;
    free_blk_head = blk;
    free_blk_cnt++;
    if (blk->next == NULL) {
        if (semGive(blkSem) == -1) {
            link_dprintf("free_blk: semGive: 0x%x\n", errnoGet(), 0, 0, 0, 0, 0);
        }
    }
    if (lock_mode == 1) {
        intUnlock(key);
    } else {
        taskUnlock();
    }
}

void phy_print_id(void) {
    int val;
    val = phy_read(0);
    link_dprintf("PHY: id: 0x%02x\n", (val >> 2) & 0x3f);
}

void phy_print_status(void) {
    int r;
    const char *p0, *p1, *p2;

    r = phy_read(0);
    if (r < 0) {
        return;
    }
    link_dprintf("\tnode-id 0x%02x %s root, %scable powerd, ",
                 (r >> 2) & 0x3f,
                 (r & 2) ? "is " : "is not",
                 (r & 1) ? "" : "no ");

    r = phy_read(7);
    phy_write(7, 0);
    p0 = (phy_read(8) & 4) ? "o" : "x";
    phy_write(7, 1);
    p1 = (phy_read(8) & 4) ? "o" : "x";
    phy_write(7, 2);
    p2 = (phy_read(8) & 4) ? "o" : "x";
    link_dprintf("(CN1:CN2:CN3)=(%s:%s:%s)\n", p0, p1, p2);
    phy_write(7, r);
}

/* Debug string tables (ordered ahead of callers for .rodata layout) */
static const char *ack_str_tbl[17] = {
    "ack_lost",
    "ack_zero",
    "ack_cmpl",
    "ack_pend",
    "ack_res3",
    "ack_bsyX",
    "ack_bsyA",
    "ack_bsyB",
    "ack_res7",
    "ack_res8",
    "ack_res9",
    "ack_resA",
    "ack_tardy",
    "\x1b[7mack_conf_err\x1b[m",
    "\x1b[7mack_data_err\x1b[m",
    "\x1b[7mack_type_err\x1b[m",
    "\x1b[7mack_addr_err\x1b[m"
};
static char ack_chr_tbl[] = "-0CP3XAB789atCDTF";
static const char *spd_str_tbl[5] = {
    "???", "100", "200", "400", "---"
};
static const char *tcode_str_tbl[17] = {
    "unkn", "WQ", "WB", "Wr", "03", "RQ", "RB", "Rq", "Rb",
    "Cy", "LK", "IS", "Lk", "0c", "0d", "ID", "0f"
};
static const char *rcode_str_tbl[17] = {
    "unkn", "comp", "res1", "res2", "res3", "cerr", "derr", "terr", "aerr",
    "res8", "res9", "resa", "resb", "resc", "resd", "rese", "resf"
};
static char retry_chr_tbl[] = "-1XAB";

const char **link_ack_str = &ack_str_tbl[1];
const char *link_ack_chr  = &ack_chr_tbl[1];
static const char **link_spd_str   = &spd_str_tbl[1];
static const char **link_tcode_str = &tcode_str_tbl[1];
static const char **link_rcode_str = &rcode_str_tbl[1];
static const char *link_retry_chr  = &retry_chr_tbl[1];

static int rx_send_timeout = -1;
static int link_debug_opt_1 = 0;
static int link_debug_opt_2 = 64;
static signed char tcode_resp_tbl[16] = {
    2, 2, 2, 3, 6, 7, 6, 7, 8, 11, 10, 11, 12, 13, 14, 15
};
static int tr_rsv_data_0 = 0;
static u_char tr_speed_tbl[4] = { 1, 2, 3, 0 };
static int tr_rsv_data_1 = 0;
static int tr_rsv_data_2 = 0;
static int tx_req_send_timeout = -1;
static int tx_res_send_timeout = -1;
static int link_pkt_block_count = 16;
static int link_msg_queue_size = 64;
static int link_init_param = 0;
static int link_main_task_prio = 28;
static int link_worker_task_prio = 34;

void tr_enable_dreq(void) {
    dreq_disable = 0;
}

void tr_disable_dreq(void) {
    dreq_disable = 1;
}

void linkRxTaskDelete(void) {
    link_arx_disable();
    arx_intr_disable();
    taskLock();
    if (linkRxTaskId != -1) {
        if (taskDelete(linkRxTaskId) == -1) {
            link_err_print(986, "taskDelete", linkRxTaskId);
        }
        linkRxTaskId = -1;
    }
    if (tr_rx_sem != NULL) {
        if (semDelete(tr_rx_sem) == -1) {
            link_err_print(995, "semDelete", (u_int)tr_rx_sem);
        }
        tr_rx_sem = NULL;
    }
    taskUnlock();
}

int linkRxTaskCreate(int qsize) {
    tr_rx_sem = semBCreate(0, 0);
    if (tr_rx_sem == NULL) {
        link_err_print(1015, "semCCreate", 0);
        goto fail;
    }
    linkRxTaskId = taskSpawn(linkRxTaskName, linkRxTaskPrio,
                             linkRxTaskOpt, linkRxTaskStack,
                             linkRxTaskEntry, (void *)linkRxTaskName,
                             0, 0, 0, 0, 0, 0, 0, 0, 0);
    if (linkRxTaskId == -1) {
        link_dprintf("linkRxTask: taskSpawn: 0x%x\n", errnoGet());
        goto fail;
    }
    return 0;

fail:
    link_dprintf("linkRxTaskCreate() failed\n");
    linkRxTaskDelete();
    return -1;
}

static void linkRxTaskEntry(void *arg) {
    PktEnt *ent;
    int rx_ctx;
    u_int ts;
    MSG_Q_ID q;

    for (;;) {
        if (semTake(tr_rx_sem, -1) == -1) {
            link_err_print(1053, "semTake", (u_int)tr_rx_sem);
            break;
        }
        rx_ctx = link_get_intr0_dup();
        while ((ent = (PktEnt *)link_recv_packet(rx_ctx)) != NULL) {
            ent->timestamp = ts;
            switch (ent->pkt->q0.f.tCode) {
            case 2:
            case 6:
            case 7:
            case 11:
                q = tr_rx_res_q;
                break;
            case 14:
                link_post_event(8);
                goto drop;
            case 0:
            case 1:
            case 4:
            case 5:
            case 9:
            case 10:
                q = linkResponderMsgQ;
                break;
            default:
                link_dprintf("linkRxTask: Invalid tCode(0x%x)\n", ent->pkt->q0.f.tCode);
                tr_release_pkt(ent, 1);
                continue;
            }
            if (q != NULL) {
                if (msgQSend(q, &ent, 4, rx_send_timeout, 32) == -1) {
                    if (errnoGet() != -3) {
                        link_err_print(1127, "msgQSend", (u_int)q);
                    } else {
                        link_dprintf("linkRxTask: timeout\n");
                    }
                } else {
                    continue;
                }
            }
drop:
            free_blk(ent);
        }
    }
    link_dprintf("%s: exiting\n", arg);
    linkRxTaskId = -1;
    linkRxTaskDelete();
}

int tr_iso_not_supported(void) {
    link_dprintf("ISO_CAPABLE: not defined\n");
    return -1;
}

int tr_release_pkt(PktEnt *ent, int do_free) {
    if (do_free == 1) {
        free_blk(ent);
    }
    return 0;
}

void tr_complete_pkt(PktEnt *ent, int timeout) {
    int err;

    err = ent->err;
    if (ent->replyQ != NULL) {
        tr_release_pkt(ent, 0);
        if (msgQSend(ent->replyQ, &ent, 4, timeout, 32) == -1) {
            link_err_print(1538, "msgQSend", (u_int)ent->replyQ);
            free_blk(ent);
        }
    } else {
        tr_release_pkt(ent, 1);
    }
    if (err == 0) {
        return;
    }
    if (err == -1) {
        return;
    }
    link_post_event(1 << err);
}

void tr_dump_pending(void) {
    int i;
    PktEnt *ent;
    PktHdr *pkt;

    if (link_quiet == 0) {
        link_dprintf("tLabel    dst       src    tCode\n");
        for (i = 0; i < 64; i++) {
            ent = tr_pend[i];
            if (ent != NULL) {
                pkt = ent->pkt;
                link_dprintf("0x%x       %03x:%02x %03x:%02x   %x\n",
                             i,
                             pkt->q0.f.dst_bus, pkt->q0.f.dst_node,
                             pkt->q1.f.src_bus, pkt->q1.f.src_node,
                             pkt->q0.f.tCode);
            }
        }
        link_dprintf("---\n");
    }
}

void tr_pend_term(void) {
    int i;

    if (tlabel_sem != NULL) {
        if (semDelete(tlabel_sem) == -1) {
            link_err_print(1600, "semDelete", (u_int)tlabel_sem);
        }
        tlabel_sem = NULL;
    }
    for (i = 0; i < 64; i++) {
        if (tr_pend_timer_started[i] == 1) {
            if (wdCancel(tr_pend_timer[i]) == -1) {
                link_err_print(1607, "wdCancel", (u_int)tr_pend_timer[i]);
            }
            tr_pend_timer_started[i] = 0;
        }
        if (tr_pend_timer[i] != NULL) {
            if (wdDelete(tr_pend_timer[i]) == -1) {
                link_err_print(1614, "wdDelete", (u_int)tr_pend_timer[i]);
            }
            tr_pend_timer[i] = NULL;
        }
        tr_pend[i] = NULL;
        tlabel_used[i] = 0;
    }
}

int tr_pend_init(void) {
    int i;
    WDOG_ID *p;

    if (tlabel_sem == NULL) {
        tlabel_sem = semBCreate(0, 0);
        if (tlabel_sem == NULL) {
            link_err_print(1632, "semBCreate", 0);
            goto fail;
        }
    }
    for (i = 0, p = tr_pend_timer; i < 64; i++, p++) {
        *p = wdCreate();
        if (*p == NULL) {
            link_err_print(1638, "wdCreate", i);
            tr_pend_term();
            goto fail;
        }
    }
    next_tlabel = 0;
    return 0;

fail:
    tr_pend_term();
    return -1;
}

int tr_alloc_tlabel(void) {
    int tlabel;
    int cnt;

retry:
    tlabel = next_tlabel;
    ASSERT_LINE(1657, 0 <= tlabel && tlabel < link_max_node_id,
                "0 <= tlabel && tlabel < link_max_tlabel");
    cnt = link_max_node_id;
    while (--cnt >= 0) {
        if (tlabel_used[tlabel] == 0) {
            next_tlabel = (tlabel + 1) % link_max_node_id;
            tlabel_used[tlabel] = 1;
            return tlabel;
        }
        tlabel = (tlabel + 1) % link_max_node_id;
    }
    next_tlabel = -1;
    while (semTake(tlabel_sem, -1) != -1) {
        goto retry;
    }
    link_err_print(1670, "semTake", (u_int)tlabel_sem);
    return -1;
}

int tr_free_tlabel(int tlabel) {
    if (tlabel < link_max_node_id) {
        tlabel_used[tlabel] = 0;
        if (next_tlabel < 0) {
            next_tlabel = tlabel;
            if (semGive(tlabel_sem) == -1) {
                link_err_print(1689, "semGive", (u_int)tlabel_sem);
                return -1;
            }
        }
    }
    return 0;
}

void tr_set_split_timeout(int sec, int sub) {
    int us;

    link_split_timeout[0] = (sec << 13) | sub;
    if (sec == 0 && sub == 0) {
        tr_timeout_ticks = -1;
    } else {
        if (sub < 800) {
            sub = 800;
        }
        us = (sec & 7) * 1000000 + sub * 125;
        tr_timeout_ticks = (sysClkRateGet() * us) / 1000000;
        if (tr_timeout_ticks == 0) {
            tr_timeout_ticks = 1;
        }
    }
}

int tr_pend_register(PktEnt *ent) {
    int tlabel;

    ASSERT_LINE(1729, ent, "ent");
    tlabel = tr_alloc_tlabel();
    if (tlabel < 0) {
        return -1;
    }
    tr_pend[tlabel] = ent;
    return tlabel;
}

static void tr_tlabel_release_cb(int tlabel) {
    ASSERT_LINE(1745, tr_pend_timer_started[tlabel], "tr_pend_timer_started[tlabel]");
    tr_pend_timer_started[tlabel] = 0;
    tr_free_tlabel(tlabel);
}

static void tr_timeout_cb(int tlabel) {
    PktEnt *ent;

    ent = tr_pend[tlabel];
    ASSERT_LINE(1755, 0 <= tlabel && tlabel < 64, "0 <= tlabel && tlabel < MAX_TRANSACTION");
    ASSERT_LINE(1756, tr_pend_timer_started[tlabel], "tr_pend_timer_started[tlabel]");
    if (tr_timeout_ticks >= 0) {
        if (wdStart(tr_pend_timer[tlabel], tr_timeout_ticks,
                    (void (*)(void *))tr_tlabel_release_cb, (void *)tlabel) == -1) {
            link_err_print(1762, "wdStart", (u_int)tr_pend_timer[tlabel]);
            tr_tlabel_release_cb(tlabel);
        }
    } else {
        tr_tlabel_release_cb(tlabel);
    }
    tr_pend[tlabel] = NULL;
    if (ent != NULL) {
        ent->err = -1024;
        ent->res = -1;
        tr_complete_pkt(ent, 0);
    }
    {
        TrStat *s = &tr_stat;
        s->tr_timeo++;
    }
}

int tr_pend_start_timer(int tlabel) {
    ASSERT_LINE(1781, (0 <= tlabel && tlabel < 64), "0 <= tlabel && tlabel < MAX_TRANSACTION");
    ASSERT_LINE(1782, tr_pend_timer[tlabel], "tr_pend_timer[tlabel]");
    ASSERT_LINE(1783, !tr_pend_timer_started[tlabel], "!tr_pend_timer_started[tlabel]");
    if (tr_timeout_ticks >= 0) {
        taskLock();
        tr_pend_timer_started[tlabel] = 1;
        if (wdStart(tr_pend_timer[tlabel], tr_timeout_ticks,
                    (void (*)(void *))tr_timeout_cb, (void *)tlabel) == -1) {
            link_err_print(1790, "wdStart", (u_int)tr_pend_timer[tlabel]);
            tr_pend[tlabel] = NULL;
            tr_tlabel_release_cb(tlabel);
            taskUnlock();
            return -1;
        }
        taskUnlock();
    }
    return 0;
}

PktEnt *tr_pend_remove(PktEnt *new_ent, int is_resp) {
    PktHdr *new_pkt;
    u_int tlabel;
    PktEnt *pend_ent;
    int line;
    int old_key;

    ASSERT_LINE(1830, new_ent, "new_ent");
    new_pkt = new_ent->pkt;
    tlabel = (new_pkt->q0.word0 >> 10) & 0x3f;
    if (is_resp == 1) {
        int key = intLock();
        pend_ent = tr_pend[tlabel];
        if (pend_ent == NULL) {
            line = 1837;
            goto no_pend;
        }
        {
            PktHdr *pend_pkt = pend_ent->pkt;
            u_int nw, pw;
            if (pend_pkt->q1.hw[1] != new_pkt->q1.hw[1]) {
                line = 1843;
                goto no_pend;
            }
            nw = new_pkt->q0.word0;
            pw = pend_pkt->q0.word0;
            if ((int)((nw >> 4) & 0xf) != (int)tcode_resp_tbl[(pw >> 4) & 0xf]) {
                if (!((pw & 0xf0) == 0x50 && pend_pkt->q3.hw[1] == 4 && (nw & 0xf0) == 0x60)) {
                    line = 1862;
                    link_dprintf("%d: tCode 0x%x -> 0x%x\n", line, pend_pkt->q0.f.tCode, new_pkt->q0.f.tCode);
                    goto no_pend;
                }
            }
        }
        tr_pend[tlabel] = NULL;
        if (wdCancel(tr_pend_timer[tlabel]) == -1) {
            link_err_print(1870, "wdCancel", (u_int)tr_pend_timer[tlabel]);
        }
        tr_pend_timer_started[tlabel] = 0;
        intUnlock(key);
        tr_free_tlabel(tlabel);
    } else {
        pend_ent = tr_pend[tlabel];
        ASSERT_LINE(1878, pend_ent == new_ent, "pend_ent == new_ent");
        ASSERT_LINE(1879, tr_pend[tlabel], "tr_pend[tlabel]");
        tr_pend[tlabel] = NULL;
        tr_free_tlabel(tlabel);
    }
    return pend_ent;

no_pend:
    intUnlock(old_key);
    link_vprintf("at %d: no pending trans.(tL=%d)\n", line, tlabel);
    return NULL;
}

void tr_pend_flush_all(void) {
    int i;
    int key;
    PktEnt *ent;

    for (i = 0; i < 64; i++) {
        key = intLock();
        if (tr_pend_timer_started[i] == 1) {
            if (wdCancel(tr_pend_timer[i]) == -1) {
                link_err_print(1901, "wdCancel", (u_int)tr_pend_timer[i]);
            }
            tr_pend_timer_started[i] = 0;
        }
        ent = tr_pend[i];
        tr_pend[i] = NULL;
        intUnlock(key);
        tr_free_tlabel(i);
        if (ent != NULL) {
            ent->err = -1021;
            tr_complete_pkt(ent, 0);
        }
    }
}

int tr_check_retry(int ack, int *rt) {
    ASSERT_LINE(1943, ack >= 0, "ack >= 0");
    if (link_retry_mode == 0) {
        if (ack >= 4 && ack <= 6) {
            TrStat *s = &tr_stat;
            ack = 0;
            link_dprintf("R");
            s->rejected++;
        } else {
            ack = 0;
        }
        return ack;
    } else {
        if (ack >= 4 && ack <= 6) {
            link_dprintf("R");
        }
        return 0;
    }
}

int tr_get_retry_code(void) {
    return link_retry_mode != 1;
}

int tr_send_loopback(PktEnt *ent) {
    PktEnt *copy;
    int ret;
    MSG_Q_ID q;
    PktHdr *pkt;

    ent->res = 0;
    pkt = ent->pkt;
    if (ent->gen != link_generation) {
        ent->err = -1021;
        return -1;
    }
    switch (pkt->q0.f.tCode) {
    case 0:
    case 1:
        ent->ack = link_ack_mode;
        q = linkResponderMsgQ;
        break;
    case 4:
    case 5:
    case 9:
        q = linkResponderMsgQ;
        ent->ack = 2;
        break;
    case 2:
    case 6:
    case 7:
    case 11:
        q = tr_rx_res_q;
        ent->ack = 1;
        break;
    default:
        ent->err = -1062;
        return 0;
    }
    {
        PktEnt *p;
        {
            PktEnt *n = alloc_blk(ent->len + 4, -1);
            copy = n;
            bcopy(ent->pkt, n->pkt, ent->len);
        }
        {
            short len = ent->len;
            p = copy;
            p->len = len;
        }
        p->ack = ent->ack;
        p->gen = link_generation;
        link_loopback_trailer(ent);
        ret = msgQSend(q, &copy, 4, 0, 32);
        if (ret == -1) {
            link_err_print(2123, "msgQSend", (u_int)q);
            p = copy;
            free_blk(p);
            if (errnoGet() != -4) {
                ent->err = ret;
                return -1;
            }
            ent->ack = 4;
            return 0;
        }
    }
    return 0;
}

int tr_send_async_hw(PktEnt *ent) {
    int ret;

    if (semTake(tx_sem, -1) == -1) {
        link_err_print(2152, "semTake", (u_int)tx_sem);
        ent->err = -1;
        return -1;
    }
    ret = link_send_async_packet(ent);
    if (ret != 0) {
        ent->err = -1021;
    } else {
        int r = semTake(tr_tx_done_sem, -1);
        if (r == -1) {
            link_err_print(2185, "semTake", (u_int)tr_tx_done_sem);
            ent->err = r;
            ret = -1;
        } else {
            ent->timestamp = link_get_cycle_time();
            if ((ent->pkt->q1.word1 & 0x003f0000) == 0x003f0000) {
                ent->ack = 0;
            } else {
                ent->ack = link_get_tx_ack();
            }
            ret = 0;
        }
    }
    {
        int r = semGive(tx_sem);
        if (r == -1) {
            link_err_print(2205, "semGive", (u_int)tx_sem);
            ent->err = r;
        }
    }
    return ret;
}

int tr_send_packet(PktEnt *ent, int is_req) {
    PktHdr *pkt;
    int is_local;
    u_int rt;
    int ret;

    pkt = ent->pkt;
    if (pkt->q1.f.src_node == link_node_id &&
        ((pkt->q1.word1 & 0xffc00000) == 0xffc00000 || pkt->q1.f.src_bus == link_bus_id)) {
        is_local = 1;
    } else {
        is_local = 0;
    }
    if (is_req == 1) {
        int tlabel = tr_pend_register(ent);
        if (tlabel < 0) {
            ent->err = -1;
            goto send_err;
        }
        pkt->q0.f.tLabel = tlabel;
    } else {
        ent->gen = link_generation;
    }
    rt = tr_get_retry_code();
retry:
    if (link_tx_disabled != 0 || (dreq_disable != 0 && is_req != 0 && !is_local)) {
        ent->ack = -1;
        ent->err = -1022;
        goto fail;
    }
    pkt->q0.f.rt = (u_char)rt;
    if (is_local) {
        if (tr_send_loopback(ent) == -1) {
            goto fail;
        }
    } else if (is_req == 0) {
        if (link_send_packet(ent) == -1) {
            goto fail;
        }
    } else {
        if (tr_send_async_hw(ent) == -1) {
            goto fail;
        }
    }
    if (ent->ack != -1) {
        if (tr_check_retry(ent->ack, (int *)&rt) > 0) {
            goto retry;
        }
    }
    return 0;

fail:
    if (is_req == 1) {
        tr_pend_remove(ent, 0);
    }
send_err:
    tr_complete_pkt(ent, -1);
    return -1;
}

void tr_send_phy_packet(PktEnt *ent) {
    int r;

    if (semTake(tx_sem, -1) == -1) {
        link_err_print(2352, "semTake", (u_int)tx_sem);
        ent->err = -1;
        tr_complete_pkt(ent, -1);
        return;
    }
    if (link_send_async_packet(ent) != 0) {
        ent->err = -1021;
    } else {
        r = semTake(tr_tx_done_sem, -1);
        if (r == -1) {
            link_err_print(2369, "semTake", (u_int)tr_tx_done_sem);
            ent->err = r;
        } else {
            ent->err = 0;
        }
        ent->res = link_get_intr0();
        ent->ack = link_get_tx_ack();
        ent->dst_node = 0;
    }
    r = semGive(tx_sem);
    if (r == -1) {
        link_err_print(2386, "semGive", (u_int)tx_sem);
        ent->err = r;
    }
    tr_complete_pkt(ent, -1);
}

void tr_send_stream_packet(PktEnt *ent) {
    int r;

    if (semTake(tx_sem, -1) == -1) {
        link_err_print(2399, "semTake", (u_int)tx_sem);
        ent->err = -1;
        tr_complete_pkt(ent, -1);
        return;
    }
    if (link_send_stream_packet(ent) != 0) {
        ent->err = -1021;
    } else {
        r = semTake(tr_tx_done_sem, -1);
        if (r == -1) {
            link_err_print(2416, "semTake", (u_int)tr_tx_done_sem);
            ent->err = r;
        } else {
            ent->err = 0;
        }
        ent->res = link_get_intr0();
        ent->ack = 0;
        ent->dst_node = 0;
    }
    r = semGive(tx_sem);
    if (r == -1) {
        link_err_print(2433, "semGive", (u_int)tx_sem);
        ent->err = r;
    }
    tr_complete_pkt(ent, -1);
}

PktEnt *wait_tr_conf(MSG_Q_ID q) {
    PktEnt *ent;

    if (q != NULL) {
        if (msgQReceive(q, &ent, 4, -1) == -1) {
            link_dprintf("wait_tr_conf: msgQReceive(0x%08x): 0x%x\n", q, errnoGet());
            return NULL;
        }
        switch (ent->err) {
        case -1024:
            link_vprintf("wait_tr_conf: split trans. timeout\n");
            break;
        case -1025:
            link_vprintf("wait_tr_conf: ack missing\n");
            break;
        case -1026:
            link_vprintf("wait_tr_conf: retry exceeds\n");
            break;
        case -1027:
            link_vprintf("wait_tr_conf: req. data crc error\n");
            break;
        case -1028:
            link_vprintf("wait_tr_conf: invalid parameter detected\n");
            break;
        case -1:
            link_dprintf("wait_tr_conf: syscall failed\n");
            /* fallthrough */
        case -1029:
        default:
            link_dprintf("invalid error code(%d)\n", ent->err);
            break;
        case 0:
            break;
        }
    } else {
        ent = NULL;
    }
    return ent;
}

void tr_data_res_done(PktEnt *ent) {
    ASSERT_LINE(2500, ent, "ent");
    switch (ent->ack) {
    case -1:
        ent->err = -1044;
        break;
    case 1:
        ent->err = 0;
        break;
    case 4:
    case 5:
    case 6:
        ent->err = -1046;
        break;
    case 11:
    case 12:
        break;
    case 13:
        ent->err = -1041;
        break;
    case 14:
        ent->err = -1042;
        break;
    default:
        link_dprintf("tr_data_res_done: Invalid ack_code(%x)\n", ent->ack);
        ent->err = -1;
        break;
    }
    tr_complete_pkt(ent, -1);
}

void tr_data_req_done(PktEnt *ent) {
    ASSERT_LINE(2545, ent, "ent");
    switch (ent->ack) {
    case 2:
        if (tr_pend_start_timer(ent->pkt->q0.f.tLabel) == 0) {
            return;
        }
        ent->err = -1;
        break;
    case 4:
    case 5:
    case 6:
        ent->err = -1026;
        {
            TrStat *s = &tr_stat;
            s->retry_max++;
        }
        break;
    case 0:
        switch (ent->pkt->q0.f.tCode) {
        case 4:
        case 5:
        case 9:
            ent->err = -1028;
            {
                TrStat *s = &tr_stat;
                s->dt_err++;
            }
            break;
        default:
            goto ack_complete;
        }
        break;
    case 1:
    ack_complete:
        ent->err = 0;
        ent->pkt->q1.rf.rcode = 0;
        {
            TrStat *s = &tr_stat;
            s->compl++;
        }
        break;
    case 12:
        ent->err = 0;
        ent->pkt->q1.rf.rcode = 4;
        {
            TrStat *s = &tr_stat;
            s->dt_err++;
        }
        break;
    case 13:
        ent->err = 0;
        ent->pkt->q1.rf.rcode = 5;
        {
            TrStat *s = &tr_stat;
            s->dt_err++;
        }
        break;
    case 14:
        ent->err = 0;
        ent->pkt->q1.rf.rcode = 6;
        {
            TrStat *s = &tr_stat;
            s->dt_err++;
        }
        break;
    case -1:
        ent->err = -1025;
        {
            TrStat *s = &tr_stat;
            s->ack_lost++;
        }
        break;
    default:
        link_dprintf("tr_data_req_done: Unknown ack (0x%x)\n", ent->ack);
    case 11:
        ent->err = -1025;
        break;
    }
    if (tr_pend_remove(ent, 0) == NULL) {
        link_dprintf("wait_tr_data_req: no such req. (tL=%d)\n", ent->pkt->q0.f.tLabel);
    }
    tr_complete_pkt(ent, -1);
}

void tr_tx_req_dispatch(PktEnt *ent) {
    PktHdr *pkt = ent->pkt;

    switch (pkt->q0.f.tCode) {
    case 1:
    case 5:
        if (pkt->q3.hw[1] == 4 && (pkt->offset_lo & 3) == 0) {
            if ((pkt->q0.word0 & 0xf0) == 0x10) {
                pkt->q0.f.tCode = 0;
                ent->len = 16;
                pkt->q3.word3 = pkt->data[0];
            } else {
                pkt->q0.f.tCode = 4;
                ent->len = 12;
            }
        }
        goto send_req;
    case 0:
    case 4:
        if ((pkt->offset_lo & 3) != 0) {
            if ((pkt->q0.word0 & 0xf0) == 0) {
                pkt->q0.f.tCode = 1;
                pkt->q3.hw[1] = 4;
                pkt->q3.hw[0] = 0;
                ent->len = 20;
                pkt->data[0] = pkt->q3.word3;
            } else {
                pkt->q0.f.tCode = 5;
                pkt->q3.hw[1] = 4;
                pkt->q3.hw[0] = 0;
                ent->len = 16;
            }
        }
    case 9:
    send_req:
        if (tr_send_packet(ent, 1) == 0) {
            tr_data_req_done(ent);
        }
        break;
    case 14:
        tr_send_phy_packet(ent);
        break;
    case 10:
        tr_send_stream_packet(ent);
        break;
    case 8:
        link_dprintf("linkTxTask: ISO packet(%x)\n", pkt->q0.f.tCode);
        tr_release_pkt(ent, 1);
        break;
    default:
        link_dprintf("link_send: unknown tCode(%x)\n", pkt->q0.f.tCode);
        tr_release_pkt(ent, 1);
        break;
    }
}

void tr_tx_res_dispatch(PktEnt *ent) {
    PktHdr *pkt = ent->pkt;

    switch (pkt->q0.f.tCode) {
    case 2:
    case 6:
    case 7:
    case 11:
        if (tr_send_packet(ent, 0) == 0) {
            tr_data_res_done(ent);
        }
        break;
    default:
        link_dprintf("link_send: unknown tCode(%x)\n", pkt->q0.f.tCode);
        tr_release_pkt(ent, 1);
        break;
    }
}

void linkTxTaskDelete(void) {
    atx_intr_disable();
    link_atx_disable();
    taskLock();
    if (linkTxTaskId != -1) {
        if (taskDelete(linkTxTaskId) == -1) {
            link_err_print(2861, "taskDelete", linkTxTaskId);
        }
        linkTxTaskId = -1;
    }
    if (linkTxResTaskId != -1) {
        if (taskDelete(linkTxResTaskId) == -1) {
            link_err_print(2870, "taskDelete", linkTxResTaskId);
        }
        linkTxResTaskId = -1;
    }
    if (tx_sem != NULL) {
        if (semDelete(tx_sem) == -1) {
            link_err_print(2878, "semDelete", (u_int)tx_sem);
        }
        tx_sem = NULL;
    }
    if (tx_req_q != NULL) {
        if (msgQDelete(tx_req_q) == -1) {
            link_err_print(2884, "msgQDelete", (u_int)tx_req_q);
        }
        tx_req_q = NULL;
    }
    if (tx_res_q != NULL) {
        if (msgQDelete(tx_res_q) == -1) {
            link_err_print(2891, "msgQDelete", (u_int)tx_res_q);
        }
        tx_res_q = NULL;
    }
    if (tr_tx_done_sem != NULL) {
        if (semDelete(tr_tx_done_sem) == -1) {
            link_err_print(2898, "semDelete", (u_int)tr_tx_done_sem);
        }
        tr_tx_done_sem = NULL;
    }
    taskUnlock();
}

int linkTxTaskCreate(int qsize) {
    tx_sem = semBCreate(0, 1);
    if (tx_sem == NULL) {
        link_err_print(2909, "semBCreate", 0);
        goto fail;
    }
    tx_req_q = msgQCreate(qsize, 4, 0);
    if (tx_req_q == NULL) {
        link_err_print(2914, "msgQCreate", 0);
        goto fail;
    }
    tx_res_q = msgQCreate(qsize, 4, 0);
    if (tx_res_q == NULL) {
        link_err_print(2920, "msgQCreate", 0);
        goto fail;
    }
    tr_tx_done_sem = semBCreate(0, 0);
    if (tr_tx_done_sem == NULL) {
        link_err_print(2925, "semBCreate", 0);
        goto fail;
    }
    linkTxTaskId = taskSpawn(linkTxTaskName, linkTxTaskPrio,
                             linkTxTaskOpt, linkTxTaskStack,
                             linkTxTaskEntry, (void *)linkTxTaskName,
                             0, 0, 0, 0, 0, 0, 0, 0, 0);
    if (linkTxTaskId == -1) {
        link_dprintf("linkTxTaskCreate: taskSpawn: 0x%x\n", errnoGet());
        goto fail;
    }
    linkTxResTaskId = taskSpawn(linkTxResTaskName, linkTxResTaskPrio,
                                linkTxResTaskOpt, linkTxResTaskStack,
                                linkTxResTaskEntry, (void *)linkTxResTaskName,
                                0, 0, 0, 0, 0, 0, 0, 0, 0);
    if (linkTxResTaskId == -1) {
        link_dprintf("linkTxResTaskCreate: taskSpawn: 0x%x\n", errnoGet());
        goto fail;
    }
    return 0;

fail:
    link_dprintf("linkTxTaskCreate() failed\n");
    linkTxTaskDelete();
    return -1;
}

static void linkTxTaskEntry(void *arg) {
    PktEnt *ent;

    for (;;) {
        if (msgQReceive(tx_req_q, &ent, 4, -1) == -1) {
            link_err_print(2968, "msgQReceive", (u_int)tx_req_q);
            break;
        }
        tr_tx_req_dispatch(ent);
    }
    link_dprintf("%s: exiting\n", arg);
    linkTxTaskId = -1;
    linkTxTaskDelete();
}

static void linkTxResTaskEntry(void *arg) {
    PktEnt *ent;

    for (;;) {
        if (msgQReceive(tx_res_q, &ent, 4, -1) == -1) {
            link_err_print(3001, "msgQReceive", (u_int)tx_res_q);
            break;
        }
        tr_tx_res_dispatch(ent);
    }
    link_dprintf("%s: exiting\n", arg);
    linkTxResTaskId = -1;
    linkTxTaskDelete();
}

void linkRxResTaskDelete(void) {
    taskLock();
    if (linkRxResTaskId != -1) {
        if (taskDelete(linkRxResTaskId) == -1) {
            link_err_print(3023, "taskDelete", linkRxResTaskId);
        }
        linkRxResTaskId = -1;
    }
    if (tr_rx_res_q != NULL) {
        if (msgQDelete(tr_rx_res_q) == -1) {
            link_err_print(3030, "msgQDelete", (u_int)tr_rx_res_q);
        }
        tr_rx_res_q = NULL;
    }
    taskUnlock();
}

int linkRxResTaskCreate(int qsize) {
    tr_rx_res_q = msgQCreate(qsize, 4, 0);
    if (tr_rx_res_q == NULL) {
        link_err_print(3042, "msgQCreate", 0);
        goto fail;
    }
    linkRxResTaskId = taskSpawn(linkRxResTaskName, linkRxResTaskPrio,
                                linkRxResTaskOpt, linkRxResTaskStack,
                                linkRxResTaskEntry, (void *)linkRxResTaskName,
                                (void *)qsize, 0, 0, 0, 0, 0, 0, 0, 0);
    if (linkRxResTaskId == -1) {
        link_dprintf("linkRxResTaskCreate: taskSpawn: 0x%x\n", errnoGet());
        goto fail;
    }
    return 0;

fail:
    link_dprintf("linkRxResTaskCreate() failed\n");
    linkRxResTaskDelete();
    return -1;
}

static void linkRxResTaskEntry(void *arg) {
    PktEnt *ent;
    PktEnt *pend;

    for (;;) {
        if (msgQReceive(tr_rx_res_q, &ent, 4, -1) == -1) {
            link_err_print(3071, "msgQReceive", (u_int)tr_rx_res_q);
            break;
        }
        pend = tr_pend_remove(ent, 1);
        if (pend == NULL) {
            ent->err = -1045;
            ent->replyQ = NULL;
            tr_complete_pkt(ent, 0);
            continue;
        }
        if (pend->ack != 2) {
            link_dprintf("%s: ack(%x) != PEND\n", arg, pend->ack);
        }
        ent->replyQ = pend->replyQ;
        ent->user_arg = pend->user_arg;
        tr_release_pkt(pend, 1);
        switch (ent->ack) {
        case 1:
        case 11:
        case 12:
        case 14:
            ent->err = 0;
            break;
        case 0:
        case 2:
            link_dprintf("%s: resp-ack(%x) invalid\n", arg, ent->ack);
            ent->err = 0;
            break;
        default:
            link_dprintf("%s: resp-ack(%x) unknown\n", arg, ent->ack);
            ent->err = 0;
            break;
        }
        {
            TrStat *s = &tr_stat;
            s->compl++;
        }
        tr_complete_pkt(ent, -1);
    }
    link_dprintf("%s: exiting\n", arg);
    linkRxResTaskId = -1;
    linkRxResTaskDelete();
}

void tr_event_cb_init(void) {
    int i;

    for (i = 0; i < 16; i++) {
        ev_cb[i] = NULL;
    }
}

int tr_event_cb_register(void (*cb)(int, int)) {
    int i;

    for (i = 0; i < 16; i++) {
        if (ev_cb[i] == NULL) {
            ev_cb[i] = cb;
            return 0;
        }
    }
    errnoSet(0x02580003);
    return -1;
}

void tr_event_cb_notify(int ev, int arg) {
    int i;

    for (i = 0; i < 16; i++) {
        if (ev_cb[i] != NULL) {
            ev_cb[i](ev, arg);
        }
    }
}

void linkEventTaskDelete(void) {
    taskLock();
    if (linkEventTaskId != -1) {
        if (taskDelete(linkEventTaskId) == -1) {
            link_err_print(3195, "taskDelete", linkEventTaskId);
        }
        linkEventTaskId = -1;
    }
    if (tr_event_q != NULL) {
        if (msgQDelete(tr_event_q) == -1) {
            link_err_print(3202, "msgQDelete", (u_int)tr_event_q);
        }
        tr_event_q = NULL;
    }
    taskUnlock();
}

int linkEventTaskCreate(int qsize) {
    tr_event_q = msgQCreate(qsize, 4, 0);
    if (tr_event_q == NULL) {
        link_err_print(3214, "msgQCreate", 0);
        goto fail;
    }
    linkEventTaskId = taskSpawn(linkEventTaskName, linkEventTaskPrio,
                                linkEventTaskOpt, linkEventTaskStack,
                                linkEventTaskEntry, (void *)linkEventTaskName,
                                0, 0, 0, 0, 0, 0, 0, 0, 0);
    if (linkEventTaskId == -1) {
        link_dprintf("linkEventTaskCreate: taskSpawn: 0x%x\n", errnoGet());
        goto fail;
    }
    return 0;

fail:
    link_dprintf("linkEventTaskCreate() failed\n");
    linkEventTaskDelete();
    return -1;
}

static void linkEventTaskEntry(void *arg) {
    int code;
    int ev;
    int ev_arg;

    for (;;) {
        if (msgQReceive(tr_event_q, &code, 4, -1) == -1) {
            link_err_print(3242, "msgQReceive", (u_int)tr_event_q);
            break;
        }
        link_vprintf("Ev(%#x)", code);
        switch (code) {
        case -1043:
            ev = 13;
            ev_arg = 0;
            break;
        case -1044:
            ev = 14;
            ev_arg = 0;
            break;
        case -1041:
            ev = 15;
            ev_arg = 0;
            break;
        case -1042:
            ev = 16;
            ev_arg = 0;
            break;
        case -1046:
            ev = 17;
            ev_arg = 0;
            break;
        case -1045:
            ev = 20;
            ev_arg = 0;
            break;
        case -1061:
            ev = 12;
            ev_arg = 0;
            break;
        case -1062:
            ev = 19;
            ev_arg = 0;
            break;
        case -1063:
            ev = 9;
            ev_arg = 0;
            break;
        default:
            ev = 0;
            ev_arg = 0;
            break;
        }
        if (ev != 0) {
            tr_event_cb_notify(ev, ev_arg);
        }
    }
    link_dprintf("%s: exiting\n", arg);
    linkEventTaskId = -1;
    linkEventTaskDelete();
}

int tr_enqueue_tx_req(PktEnt *ent) {
    int r;

    ASSERT_LINE(3315, ent, "ent");
    ent->dst_node = ent->pkt->q0.f.dst_node;
    ent->err = 0;
    r = msgQSend(tx_req_q, &ent, 4, tx_req_send_timeout, 32);
    if (r == -1) {
        link_err_print(3338, "msgQSend", (u_int)tx_req_q);
        ent->err = r;
        return -1;
    }
    return 0;
}

int tr_enqueue_tx_res(PktEnt *ent) {
    MSG_Q_ID q = tx_res_q;
    int r;

    ASSERT_LINE(3357, ent, "ent");
    ent->dst_node = ent->pkt->q0.f.dst_node;
    ent->err = 0;
    r = msgQSend(q, &ent, 4, tx_res_send_timeout, 32);
    if (r == -1) {
        link_err_print(3362, "msgQSend", (u_int)q);
        ent->err = r;
        return -1;
    }
    return 0;
}

void linkTaskDelete(void) {
    link_shutdown();
    linkResponderTaskDelete();
    linkRxResTaskDelete();
    linkRxTaskDelete();
    linkTxTaskDelete();
    linkEventTaskDelete();
    free_blk_pool();
    tr_pend_term();
    taskLock();
    if (linkTaskId != -1) {
        if (taskDelete(linkTaskId) == -1) {
            link_err_print(3397, "taskDelete", linkTaskId);
        }
        linkTaskId = -1;
    }
    taskUnlock();
}

int linkTaskCreate(int nblks, int qsize) {
    int before;

    before = vx_zero_0();
    if (linkTaskId != -1) {
        link_dprintf("linkTask already created... restarting linkTask\n");
        linkTaskDelete();
    }
    if (init_blk_pool(nblks) == -1) {
        goto fail;
    }
    if (tr_pend_init() == -1) {
        goto fail;
    }
    tr_event_cb_init();
    tr_aux_msg_q = msgQCreate(32, 4, 0);
    if (tr_aux_msg_q == NULL) {
        link_err_print(3424, "msgQCreate", 0);
        goto fail;
    }
    tr_event_sem = semBCreate(0, 0);
    if (tr_event_sem == NULL) {
        link_err_print(3428, "semBCreate", 0);
        goto fail;
    }
    if (linkEventTaskCreate(qsize) == -1) {
        goto fail;
    }
    if (linkResponderTaskCreate(qsize) == -1) {
        goto fail;
    }
    if (linkRxResTaskCreate(qsize) == -1) {
        goto fail;
    }
    if (linkRxTaskCreate(qsize) == -1) {
        goto fail;
    }
    if (linkTxTaskCreate(qsize) == -1) {
        goto fail;
    }
    linkTaskId = taskSpawn(linkTaskName, linkTaskPrio,
                           linkTaskOpt, linkTaskStack,
                           linkTaskEntry, (void *)linkTaskName,
                           (void *)nblks, (void *)qsize,
                           0, 0, 0, 0, 0, 0, 0);
    if (linkTaskId == -1) {
        link_dprintf("linkTask: taskSpawn: 0x%x\n", errnoGet());
        goto fail;
    }
    if (link_init() == -1) {
        goto fail;
    }
    csr_reset(0);
    link_vprintf("allocated  %d bytes\n", before - vx_zero_0());
    return 0;

fail:
    link_dprintf("linkTaskCreate() failed\n");
    linkTaskDelete();
    return -1;
}

void link_on_bus_reset_done(void) {
    csr_set_node_id(link_node_id, link_is_root);
    tr_event_cb_notify(1, 0);
    tr_event_cb_notify(2, 0);
}

int link_drop_packet(PktEnt *ent) {
    free_blk(ent);
    return 0;
}

int link_on_cmd_reset(void) {
    tr_pend_flush_all();
    tr_event_cb_notify(4, 0);
    return 0;
}

int link_post_event(int mask) {
    int key;

    if (tr_event_sem == NULL) {
        return -1;
    }
    key = intLock();
    if (mask & 2) {
        link_event_bits &= ~0xc;
    }
    link_event_bits |= mask;
    if (semGive(tr_event_sem) == -1) {
        link_err_print(3633, "semGive", (u_int)tr_event_sem);
        intUnlock(key);
        return -1;
    }
    intUnlock(key);
    return 0;
}

static void linkTaskEntry(void *arg) {
    int bits;
    int key;
    const char *msg = "linkTask: detect reset";

    for (;;) {
        if (semTake(tr_event_sem, -1) == -1) {
            link_err_print(3651, "semTake", (u_int)tr_event_sem);
            break;
        }
        key = intLock();
        bits = link_event_bits;
        link_event_bits = 0;
        intUnlock(key);
        if (bits & 2) {
            link_dprintf("%s: bus-reset start\n", msg);
            csr_reset(1);
        }
        if (bits & 4) {
            link_dprintf("%s: bus-reset done\n", msg);
            csr_reset(3);
            link_on_bus_reset_done();
        }
        if (bits & 0x10) {
            link_dprintf("%s: command-reset start\n", msg);
            csr_reset(2);
            link_on_cmd_reset();
        }
        if (bits & 8) {
            link_dprintf("%s: selfID done\n", msg);
        }
        ev_signal_all(bits);
    }
    link_dprintf("%s: exiting\n", arg);
    linkTaskId = -1;
    linkTaskDelete();
}

int sce1394ErrorMessage(int cmd, void *arg) {
    int ret;

    switch (cmd) {
    case 1:
        if (linkTaskId != -1) {
            ret = 0;
            break;
        }
        if (arg != NULL) {
            int *p = (int *)arg;
            u_int n = p[0];
            link_init_param = n;
            if (n >= 4916) {
                goto inv_arg;
            }
            if (link_set_fifo_config(&p[1], &p[2], &p[3], &p[4]) == -1) {
                goto inv_arg;
            }
        }
        ret = linkTaskCreate(link_pkt_block_count, link_msg_queue_size);
        break;
    case 2:
        linkTaskDelete();
        ret = 0;
        break;
    case 3:
        if (arg != NULL) {
            *(int *)arg = phy_bus_reset(*(int *)arg & 1, 0);
        } else {
            phy_bus_reset(0, 0);
        }
        ret = 0;
        break;
    case 4:
        if (arg == NULL) {
            goto inv_arg;
        }
        if (*(int *)arg >= 63) {
            goto inv_arg;
        }
        ret = phy_send_link_on(*(int *)arg);
        break;
    case 5:
        if (arg == NULL) {
            goto inv_arg;
        }
        {
            int a = ((int *)arg)[0];
            int b = ((int *)arg)[1];
            if (a >= 64 || b >= 64) {
                goto inv_arg;
            }
            ret = phy_send_config(a, b);
        }
        break;
    case 6:
        if (arg == NULL) {
            goto inv_arg;
        }
        {
            int *p = (int *)arg;
            int id = link_node_id;
            int is_root = link_is_root;
            p[5] = 0;
            p[2] = 63;
            p[4] = 63;
            p[6] = 0;
            p[7] = 63;
            p[3] = 63;
            p[0] = id;
            if (is_root != 0) {
                p[1] = id;
            } else {
                p[1] = 63;
            }
            ret = 0;
        }
        break;
    case 7:
        ret = tr_event_cb_register((void (*)(int, int))arg);
        break;
    case 8:
        if (arg == NULL) {
            goto inv_arg;
        }
        *(int *)arg = link_generation;
        ret = 0;
        break;
    case 9:
        link_phy_set_contender(1);
        link_enable();
        ret = 0;
        break;
    case 10:
        link_phy_set_contender(0);
        if (arg != NULL && (*(int *)arg & 1)) {
            phy_bus_reset(0, 1);
        } else {
            link_disable();
        }
        ret = 0;
        break;
    default:
        goto inv_arg;
    }
    return ret;

inv_arg:
    errnoSet(0x02580008);
    return -1006;
}

const char *tr_event_strerror(int code) {
    switch (code) {
    case 0:  return "No error";
    case 8:  return "Bus occupancy violation";
    case 1:  return "Bus reset start";
    case 2:  return "Bus reset complete";
    case 9:  return "Cycle too long";
    case 10: return "Cable power fail";
    case 11: return "Duplicate channel";
    case 12: return "Header crc error";
    case 13: return "Request data error";
    case 14: return "Response ack missing";
    case 15: return "Response data error";
    case 16: return "Response format error";
    case 17: return "Response retry failed";
    case 18: return "Unexpected channel";
    case 19: return "Unknown tcode";
    case 20: return "Unsolicited response";
    default: return "Unknown error code";
    }
}

const char *tr_err_strerror(int err) {
    switch (err) {
    case -1:    return "Syscall failed";
    case 0:     return "Complete";
    case -1021: return "(Bus or Command) reset";
    case -1022: return "Request disabled(dreq=0)";
    case -1000: return "Not initialized";
    case -1001: return "Not supported";
    case -1002: return "No memory";
    case -1003: return "Resource unavailable";
    case -1004: return "Invalid ID";
    case -1005: return "Invalid request";
    case -1006: return "Invalid argument";
    case -1007: return "Invalid size";
    case -1008: return "Invalid address";
    case -1020: return "Transaction error";
    case -1023: return "Bad response/ack code";
    case -1024: return "Transaction timeout";
    case -1025: return "Acknowledge missing";
    case -1026: return "Retry limit exceeds";
    case -1027: return "Data CRC error";
    case -1028: return "Invalid parameter";
    case -1041: return "Response data CRC error";
    case -1042: return "Response format error";
    case -1043: return "Request data CRC error";
    case -1044: return "Response acknowledge missing";
    case -1045: return "Unsolicited response";
    case -1046: return "Response retry limit exceeds";
    case -1061: return "Header CRC error";
    case -1062: return "Unknown tcode";
    case -1063: return "Cycle too long";
    default:    return "Unknown error code";
    }
}

int tr_data_req(PktEnt *ent, int flag, MSG_Q_ID replyQ) {
    if (linkTaskId == -1) {
        errnoSet(0x02580001);
        return -1000;
    }
    if (ent == NULL) {
        errnoSet(0x02580002);
        return -1004;
    }
    if ((u_short)(ent->len - 1) >= 2068) {
        errnoSet(0x02580006);
        return -1007;
    }
    ent->replyQ = replyQ;
    ent->user_arg = 0;
    return tr_enqueue_tx_req(ent);
}

int tr_data_req_vec(TrReqVec *vec, int count) {
    int rem;

    if (linkTaskId == -1) {
        errnoSet(0x02580001);
        return -1000;
    }
    if (vec == NULL) {
        errnoSet(0x02580002);
        return -1004;
    }
    if (count <= 0) {
        errnoSet(0x02580006);
        return -1007;
    }
    rem = count;
    do {
        if (tr_data_req(vec->ent, vec->flag, vec->replyQ) != 0) {
            break;
        }
        vec++;
    } while (--rem > 0);
    return count - rem;
}

int tr_data_res(PktEnt *ent, int flag, MSG_Q_ID replyQ) {
    if (linkTaskId == -1) {
        errnoSet(0x02580001);
        return -1000;
    }
    if (ent == NULL) {
        errnoSet(0x02580002);
        return -1004;
    }
    if ((u_short)(ent->len - 1) >= 2068) {
        errnoSet(0x02580006);
        return -1007;
    }
    ent->replyQ = replyQ;
    ent->user_arg = 0;
    return tr_enqueue_tx_res(ent);
}

int sce1394TrDataInd(int addr_hi, int addr_lo, int len, int wr_handler, int wr_cb, int rd_handler, int rd_cb, int lk_handler, int lk_cb) {
    if (linkTaskId == -1) {
        errnoSet(0x02580001);
        return -1000;
    }
    return add_responder(addr_hi, addr_lo, len, wr_handler, wr_cb, rd_handler, rd_cb, lk_handler, lk_cb);
}

int sce1394TrDataIndUnreg(int id) {
    if (linkTaskId == -1) {
        errnoSet(0x02580001);
        return -1000;
    }
    return del_responder(id);
}

int sce1394TrAlloc(u_int node, int flags) {
    TrCtx *ctx;
    int speed;
    int err;

    speed = flags & 0xf;
    if (linkTaskId == -1) {
        errnoSet(0x02580001);
        err = -1000;
        goto fail;
    }
    ctx = (TrCtx *)sys_malloc(sizeof(TrCtx));
    if (ctx == NULL) {
        errnoSet(0x02580004);
        err = -1002;
        goto fail;
    }
    ctx->reply_q = msgQCreate(1, 4, 0);
    if (ctx->reply_q == NULL) {
        err = -1003;
        goto fail;
    }
    ctx->magic = (void *)sce1394TrAlloc;
    if (node > 0xffff) {
        errnoSet(0x02580008);
        err = -1006;
        goto fail;
    }
    ctx->dst.f.bus = node >> 6;
    ctx->dst.f.node = node & 0x3f;
    if (speed >= 3) {
        errnoSet(0x02580008);
        err = -1006;
        goto fail;
    }
    if (speed < 0) {
        speed = 0;
    }
    ctx->speed = speed;
    ctx->max_payload = 0;
    ctx->err = 0;
    ctx->rcode = -1;
    ctx->gen = sce1394SbGenNumber();
    ctx->flags = flags;
    ctx->user_val = 0;
    return (int)ctx;

fail:
    if (ctx != NULL) {
        if (ctx->reply_q != NULL) {
            msgQDelete(ctx->reply_q);
        }
        ctx->magic = NULL;
        sys_free(ctx);
    }
    return err;
}

TrCtx *tr_ctx_from_handle(int handle) {
    TrCtx *ctx = (TrCtx *)handle;

    if (ctx == NULL || ctx->magic != (void *)sce1394TrAlloc) {
        return (TrCtx *)-1004;
    }
    return ctx;
}

int sce1394TrFree(int handle) {
    TrCtx *ctx;

    ctx = tr_ctx_from_handle(handle);
    if ((int)ctx <= 0) {
        return (int)ctx;
    }
    if (msgQDelete(ctx->reply_q) == -1) {
        ctx->magic = NULL;
        sys_free(ctx);
        return -1;
    }
    ctx->magic = NULL;
    sys_free(ctx);
    return 0;
}

int sce1394TrGet(int handle, int cmd, ...) {
    TrCtx *ctx;
    va_list ap;
    int ret;

    ctx = tr_ctx_from_handle(handle);
    if ((int)ctx <= 0) {
        return (int)ctx;
    }
    switch (cmd) {
    case 1:
        ret = ctx->gen;
        break;
    case 2:
        ret = ctx->dst.hw[0];
        break;
    case 3:
        ret = ctx->speed;
        break;
    case 4:
        ret = ctx->max_payload;
        break;
    case 5:
        ret = ctx->flags;
        break;
    case 6:
        va_start(ap, cmd);
#ifdef VERSION_JP
        return tr_get_status(handle, va_arg(ap, int *));
#else
        ret = tr_get_status(handle, va_arg(ap, int *));
        va_end(ap);
        break;
#endif
    case 7:
        {
            int *p;
            va_start(ap, cmd);
            p = va_arg(ap, int *);
            va_end(ap);
#ifdef VERSION_JP
            *p = ctx->user_val;
#else
            if (p == NULL) {
                ret = -1006;
            } else {
                *p = ctx->user_val;
                ret = 0;
            }
#endif
        }
        break;
    default:
        ret = -1006;
        break;
    }
#ifndef VERSION_JP
    return ret;
#endif
}

int sce1394TrSet(int handle, int cmd, int val) {
    TrCtx *ctx;
    int ret;

    ctx = tr_ctx_from_handle(handle);
    if ((int)ctx <= 0) {
        return (int)ctx;
    }
    switch (cmd) {
    case 1:
        if (val < 0) {
            ret = -1006;
            break;
        }
        ret = ctx->gen;
        ctx->gen = val;
        break;
    case 2:
        if ((u_int)val > 0xffff) {
            ret = -1006;
            break;
        }
        ret = ctx->dst.hw[0];
        ctx->dst.f.bus = val >> 6;
        ctx->dst.f.node = val & 0x3f;
        break;
    case 3:
        if (val >= 3) {
            ret = -1006;
            break;
        }
        if (val < 0) {
            ret = -1006;
            break;
        }
        ret = ctx->speed;
        ctx->speed = val;
        break;
    case 4:
        if (val > 0x10000) {
            ret = -1006;
            break;
        }
        if (val < 0) {
            ret = -1006;
            break;
        }
        if ((val & 3) != 0) {
            ret = -1006;
            break;
        }
        ret = ctx->max_payload;
        ctx->max_payload = val;
        break;
    case 5:
        ret = ctx->flags;
        ctx->flags = val;
        break;
    case 6:
        ret = -1006;
        break;
    case 7:
        if (val == 0) {
            ret = -1006;
            break;
        }
        {
            int old = ctx->user_val;
            ctx->user_val = *(int *)val;
            *(int *)val = old;
            ret = 0;
        }
        break;
    default:
        ret = -1006;
        break;
    }
    return ret;
}

int tr_ctx_update_status(TrCtx *ctx, void *pkt) {
    if (pkt != NULL) {
        ctx->err = pb_get_status(pkt);
        ctx->rcode = pb_get_rcode(pkt);
    }
    if (ctx->err == 0 && ctx->rcode != 0) {
        ctx->err = -1023;
    }
    return ctx->err;
}

int tr_get_status(int handle, int *out_rcode) {
    TrCtx *ctx;

    ctx = tr_ctx_from_handle(handle);
    if ((int)ctx <= 0) {
        return (int)ctx;
    }
    if (ctx->err == 0 && ctx->rcode != 0) {
        ctx->err = -1023;
    }
    if (out_rcode != NULL) {
        if (ctx->err == 0 || ctx->err == -1023) {
            *out_rcode = ctx->rcode;
        }
#ifndef VERSION_JP
        else {
            *out_rcode = -1;
        }
#endif
    }
    return ctx->err;
}

const char *tr_strerror(int err) {
    return tr_err_strerror(err);
}

int tr_is_local_node(TrCtx *ctx) {
    if ((ctx->dst.hw[0] & 0x3f) == link_node_id &&
        ((ctx->dst.word & 0xffc0) == 0xffc0 || ctx->dst.f.bus == link_bus_id)) {
        return 1;
    }
    return 0;
}

int tr_should_use_pht(TrCtx *ctx, int len) {
    if (len > link_arx_fifo_max &&
        (ctx->max_payload == 0 || ctx->max_payload >= link_arx_fifo_max) &&
        !tr_is_local_node(ctx)) {
        return 1;
    }
    return 0;
}

int tr_vec_should_use_pht(TrCtx *ctx, int len) {
    if (len > link_arx_fifo_max && !tr_is_local_node(ctx)) {
        return 1;
    }
    return 0;
}

int sce1394TrWrite(int handle, u_int addr_hi, u_int addr_lo, int len, void *buf) {
    TrCtx *ctx;
    void *pkt;
    u_int qval;
    int chunk;
    int ret;
    int done = 0;

    ctx = tr_ctx_from_handle(handle);
    if ((int)ctx <= 0) {
        return (int)ctx;
    }
    if (len < 0 || buf == NULL) {
        ctx->err = -1006;
        return -1006;
    }
    if (tr_should_use_pht(ctx, len)) {
        IovEnt iov;
        iov.buf = buf;
        iov.len = len;
        return tr_pht_writev(handle, addr_hi, addr_lo, 1, &iov);
    }
    do {
        chunk = len;
        if (ctx->max_payload > 0 && ctx->max_payload < len) {
            chunk = ctx->max_payload;
        }
        if (addr_lo + chunk < addr_lo) {
            ret = -1028;
            break;
        }
        if (chunk == 4) {
            pkt = pb_alloc(16);
            if (pkt == NULL) {
                ret = -1003;
                break;
            }
            pb_set_tcode(pkt, 0);
            pb_set_length(pkt, 16);
            bcopy(buf, &qval, 4);
            pb_set_quad_data(pkt, BSWAP32(qval));
        } else {
            pkt = pb_alloc(chunk + 16);
            if (pkt == NULL) {
                ret = -1003;
                break;
            }
            pb_set_tcode(pkt, 1);
            pb_set_data_len(pkt, chunk);
            pb_set_ext_tcode(pkt, 0);
            pb_set_length(pkt, chunk + 16);
            pb_set_payload_word(pkt, chunk >> 2, 0);
            bcopy(buf, pb_get_payload(pkt), chunk);
        }
        pb_set_addr_hi(pkt, addr_hi);
        pb_set_addr_lo(pkt, addr_lo);
        pb_set_speed(pkt, ctx->speed);
        pb_set_src_id2(pkt, ctx->dst.hw[0] << 16);
        pb_set_gen1(pkt, ctx->gen);
        ret = tr_data_req(pkt, 0, ctx->reply_q);
        if (ret < 0) {
#ifndef VERSION_JP
            pb_free(pkt);
#endif
            break;
        }
        ret = msgQReceive(ctx->reply_q, &pkt, 4, -1);
        if ((u_int)ret < 4) {
#ifdef VERSION_JP
            pkt = NULL;
#endif
            break;
        }
        ret = tr_ctx_update_status(ctx, pkt);
        if (ret != 0) {
#ifndef VERSION_JP
            pb_free(pkt);
#endif
            break;
        }
#ifndef VERSION_JP
        pb_free(pkt);
        done += chunk;
        len -= chunk;
#else
        len -= chunk;
        done += chunk;
#endif
        addr_lo += chunk;
        buf = (char *)buf + chunk;
    } while (len > 0);
    ctx->err = ret;
    if (ret == 0 || done > 0) {
        ret = done;
    }
#ifdef VERSION_JP
    if (pkt != NULL) {
        pb_free(pkt);
    }
#endif
    return ret;
}

int sce1394TrRead(int handle, u_int addr_hi, u_int addr_lo, int len, void *buf) {
    TrCtx *ctx;
    void *pkt;
    u_int qval;
    int chunk;
    int ret;
    int done = 0;

    ctx = tr_ctx_from_handle(handle);
    if ((int)ctx <= 0) {
        return (int)ctx;
    }
    if (len < 0 || buf == NULL) {
        ctx->err = -1006;
        return -1006;
    }
    if (tr_should_use_pht(ctx, len)) {
        IovEnt iov;
        iov.buf = buf;
        iov.len = len;
        return tr_pht_readv(handle, addr_hi, addr_lo, 1, &iov);
    }
    do {
        chunk = len;
        if (ctx->max_payload > 0 && ctx->max_payload < len) {
            chunk = ctx->max_payload;
        }
        if (addr_lo + chunk < addr_lo) {
            ret = -1028;
            break;
        }
        if (chunk == 4) {
            pkt = pb_alloc(12);
            if (pkt == NULL) {
                ret = -1003;
                break;
            }
            pb_set_tcode(pkt, 4);
            pb_set_length(pkt, 12);
        } else {
            pkt = pb_alloc(16);
            if (pkt == NULL) {
                ret = -1003;
                break;
            }
            pb_set_tcode(pkt, 5);
            pb_set_data_len(pkt, chunk);
            pb_set_ext_tcode(pkt, 0);
            pb_set_length(pkt, 16);
        }
        pb_set_addr_hi(pkt, addr_hi);
        pb_set_addr_lo(pkt, addr_lo);
        pb_set_speed(pkt, ctx->speed);
        pb_set_src_id2(pkt, ctx->dst.hw[0] << 16);
        pb_set_gen1(pkt, ctx->gen);
        ret = tr_data_req(pkt, 0, ctx->reply_q);
        if (ret < 0) {
#ifndef VERSION_JP
            pb_free(pkt);
#endif
            break;
        }
        ret = msgQReceive(ctx->reply_q, &pkt, 4, -1);
        if ((u_int)ret < 4) {
#ifdef VERSION_JP
            pkt = NULL;
#endif
            break;
        }
        ret = tr_ctx_update_status(ctx, pkt);
        if (ret != 0) {
#ifndef VERSION_JP
            pb_free(pkt);
#endif
            break;
        }
        if (pb_get_tcode(pkt) == 6) {
            qval = BSWAP32(pb_get_quad_data(pkt));
            bcopy(&qval, buf, 4);
        } else {
            chunk = MIN(chunk, pb_get_data_len(pkt));
            bcopy(pb_get_payload(pkt), buf, chunk);
        }
#ifndef VERSION_JP
        pb_free(pkt);
#endif
        done += chunk;
        len -= chunk;
        addr_lo += chunk;
        buf = (char *)buf + chunk;
    } while (len > 0);
    ctx->err = ret;
    if (ret == 0 || done > 0) {
        ret = done;
    }
#ifdef VERSION_JP
    if (pkt != NULL) {
        pb_free(pkt);
    }
#endif
    return ret;
}

int sce1394TrLock(int handle, u_int addr_hi, u_int addr_lo, int len, void *buf, int ext_tcode) {
    TrCtx *ctx;
    void *pkt;
    int ret;

    ctx = tr_ctx_from_handle(handle);
    if ((int)ctx <= 0) {
        return (int)ctx;
    }
    if (len < 0 || ext_tcode < 0) {
        errnoSet(0x02580008);
        ctx->err = -1006;
        return -1006;
    }
    pkt = pb_alloc(len + 16);
    if (pkt == NULL) {
        ret = -1003;
        goto done;
    }
    pb_set_tcode(pkt, 9);
    pb_set_addr_hi(pkt, addr_hi);
    pb_set_addr_lo(pkt, addr_lo);
    pb_set_data_len(pkt, len);
    pb_set_ext_tcode(pkt, ext_tcode);
    pb_set_length(pkt, len + 16);
    bcopy(buf, pb_get_payload(pkt), len);
    pb_set_speed(pkt, ctx->speed);
    pb_set_src_id2(pkt, ctx->dst.hw[0] << 16);
    pb_set_gen1(pkt, ctx->gen);
    ret = tr_data_req(pkt, 0, ctx->reply_q);
    if (ret < 0) {
        goto done;
    }
    ret = msgQReceive(ctx->reply_q, &pkt, 4, -1);
    if ((u_int)ret < 4) {
        pkt = NULL;
        goto done;
    inv_arg:
        ctx->err = -1006;
        return -1006;
    }
    ret = tr_ctx_update_status(ctx, pkt);
    if (ret != 0) {
        goto done;
    }
    len = MIN(pb_get_data_len(pkt), len);
    bcopy(pb_get_payload(pkt), buf, len);

done:
    ctx->err = ret;
    if (ret == 0) {
        ret = len;
    }
    if (pkt != NULL) {
        pb_free(pkt);
    }
    return ret;
}

int tr_pht_writev(int handle, u_int addr_hi, u_int addr_lo, int iovcnt, IovEnt *iov) {
    TrCtx *ctx;
    int total[1];
    int i;
    int ret;

    ctx = tr_ctx_from_handle(handle);
    if ((int)ctx <= 0) {
        return (int)ctx;
    }
    if (iovcnt == 0) {
        ctx->err = 0;
        ctx->rcode = 0;
        return 0;
    }
    if (iovcnt < 0 || iov == NULL || tr_is_local_node(ctx) != 0) {
        goto inv_arg;
    }
    total[0] = 0;
    i = 0;
    if (iovcnt - 1 > 0) {
        u_int bad = (u_int)iov->buf & 3;
        do {
            if (bad || (iov[i].len & 3)) {
                goto inv_arg;
            }
            total[0] += iov[i].len;
            i++;
        } while (i < iovcnt - 1);
    }
    if ((u_int)iov[i].buf & 3) {
    inv_arg:
        ctx->err = -1006;
        return -1006;
    }
    total[0] += iov[i].len;
    ctx->err = link_pht_write(ctx->dst.hw[0], addr_hi, addr_lo, total,
                        ctx->max_payload, iovcnt, iov,
                        ctx->speed, &ctx->rcode, ctx->gen);
    ret = tr_ctx_update_status(ctx, NULL);
    if (ret == 0 || total[0] > 0) {
        ret = total[0];
    }
    return ret;
}

int tr_pht_readv(int handle, u_int addr_hi, u_int addr_lo, int iovcnt, IovEnt *iov) {
    TrCtx *ctx;
    int total[1];
    int i;
    int ret;

    ctx = tr_ctx_from_handle(handle);
    if ((int)ctx <= 0) {
        return (int)ctx;
    }
    if (iovcnt < 0 || ctx->dst.f.node == 63 || iov == NULL) {
        goto inv_arg;
    }
    if (iovcnt == 0) {
        ctx->err = 0;
        ctx->rcode = 0;
        return 0;
    }
    if (tr_is_local_node(ctx) != 0) {
        goto inv_arg;
    }
    total[0] = 0;
    i = 0;
    if (iovcnt - 1 > 0) {
        do {
            if (((u_int)iov[i].buf & 3) || (iov[i].len & 3)) {
                goto inv_arg;
            }
            total[0] += iov[i].len;
            i++;
        } while (i < iovcnt - 1);
    }
    if ((u_int)iov[i].buf & 3) {
    inv_arg:
        ctx->err = -1006;
        return -1006;
    }
    total[0] += iov[i].len;
    ctx->err = link_pht_read(ctx->dst.hw[0], addr_hi, addr_lo, total,
                        ctx->max_payload, iovcnt, iov,
                        ctx->speed, &ctx->rcode, ctx->gen);
    ret = tr_ctx_update_status(ctx, NULL);
    if (ret == 0 || total[0] > 0) {
        ret = total[0];
    }
    return ret;
}

int tr_iov_copy_from(void *dst, int len, int iovcnt, IovEnt *iov) {
    int orig_len = len;

    while (--iovcnt >= 0 && len > 0) {
        if (len < iov->len) {
            bcopy(iov->buf, dst, len);
            len = 0;
            break;
        }
        bcopy(iov->buf, dst, iov->len);
        dst = (char *)dst + (((u_int)iov->len >> 2) << 2);
        len -= iov->len;
        iov++;
    }
    return orig_len - len;
}

int tr_iov_copy_to(void *src, int len, int iovcnt, IovEnt *iov) {
    int orig_len = len;

    while (--iovcnt >= 0 && len > 0) {
        if (len < iov->len) {
            bcopy(src, iov->buf, len);
            len = 0;
            break;
        }
        bcopy(src, iov->buf, iov->len);
        src = (char *)src + (((u_int)iov->len >> 2) << 2);
        len -= iov->len;
        iov++;
    }
    return orig_len - len;
}

int sce1394TrWriteV(int handle, u_int addr_hi, u_int addr_lo, int iovcnt, IovEnt *iov) {
    TrCtx *ctx;
    int total;
    u_int qval;
    void *pkt;
    int i;
    int ret;

    ctx = tr_ctx_from_handle(handle);
    if ((int)ctx <= 0) {
        return (int)ctx;
    }
    if (iovcnt == 0) {
        ctx->err = 0;
        ctx->rcode = 0;
        return 0;
    }
    if (iovcnt < 0 || iov == NULL) {
        goto inv_arg;
    }
    total = 0;
    i = 0;
    if (iovcnt - 1 > 0) {
        do {
            if (((u_int)iov->buf & 3) || (iov[i].len & 3)) {
                goto inv_arg;
            }
            total += iov[i].len;
            i++;
        } while (i < iovcnt - 1);
    }
    if ((u_int)iov[i].buf & 3) {
        goto inv_arg;
    }
    total += iov[i].len;
    if (tr_vec_should_use_pht(ctx, total)) {
        ctx->err = link_pht_write(ctx->dst.hw[0], addr_hi, addr_lo, &total,
                            0, iovcnt, iov,
                            ctx->speed, &ctx->rcode, ctx->gen);
        ret = tr_ctx_update_status(ctx, NULL);
        if (ret == 0 || total > 0) {
            ret = total;
        }
        return ret;
    }
    if (total == 4) {
        pkt = pb_alloc(16);
        if (pkt == NULL) {
            ret = -1003;
            goto done;
        }
        pb_set_tcode(pkt, 0);
        pb_set_length(pkt, 16);
        total = tr_iov_copy_from(&qval, 4, iovcnt, iov);
        pb_set_quad_data(pkt, BSWAP32(qval));
    } else {
        pkt = pb_alloc(total + 16);
        if (pkt == NULL) {
            ret = -1003;
            goto done;
        }
        pb_set_tcode(pkt, 1);
        pb_set_data_len(pkt, total);
        pb_set_ext_tcode(pkt, 0);
        pb_set_length(pkt, total + 16);
        pb_set_payload_word(pkt, total >> 2, 0);
        total = tr_iov_copy_from(pb_get_payload(pkt), total, iovcnt, iov);
    }
    pb_set_addr_hi(pkt, addr_hi);
    pb_set_addr_lo(pkt, addr_lo);
    pb_set_speed(pkt, ctx->speed);
    pb_set_src_id2(pkt, ctx->dst.hw[0] << 16);
    pb_set_gen1(pkt, ctx->gen);
    ctx->err = -1;
    ret = tr_data_req(pkt, 0, ctx->reply_q);
    if (ret < 0) {
        goto done;
    }
    ret = msgQReceive(ctx->reply_q, &pkt, 4, -1);
    if ((u_int)ret < 4) {
        pkt = NULL;
        goto done;
    inv_arg:
        ctx->err = -1006;
        return -1006;
    }
    ret = tr_ctx_update_status(ctx, pkt);

done:
    ctx->err = ret;
    if (ret == 0) {
        ret = total;
    }
    if (pkt != NULL) {
        pb_free(pkt);
    }
    return ret;
}

int sce1394TrReadV(int handle, u_int addr_hi, u_int addr_lo, int iovcnt, IovEnt *iov) {
    TrCtx *ctx;
    int total;
    void *pkt;
    u_int qval;
    int i;
    int ret;

    ctx = tr_ctx_from_handle(handle);
    if ((int)ctx <= 0) {
        return (int)ctx;
    }
    if (iovcnt < 0 || ctx->dst.f.node == 63) {
        ctx->err = -1006;
        return -1006;
    }
    if (iovcnt == 0) {
        ctx->err = 0;
        ctx->rcode = 0;
        return 0;
    }
    if (iov == NULL) {
        ctx->err = -1006;
        return -1006;
    }
    total = 0;
    for (i = 0; i < iovcnt; i++) {
        total += iov[i].len;
    }
    if (tr_vec_should_use_pht(ctx, total)) {
        ctx->err = link_pht_read(ctx->dst.hw[0], addr_hi, addr_lo, &total,
                            0, iovcnt, iov,
                            ctx->speed, &ctx->rcode, ctx->gen);
        ret = tr_ctx_update_status(ctx, NULL);
        if (ret == 0 || total > 0) {
            ret = total;
        }
        return ret;
    }
    if (total == 4) {
        pkt = pb_alloc(12);
        if (pkt == NULL) {
            ret = -1003;
            goto done;
        }
        pb_set_tcode(pkt, 4);
        pb_set_length(pkt, 12);
    } else {
        pkt = pb_alloc(16);
        if (pkt == NULL) {
            ret = -1003;
            goto done;
        }
        pb_set_tcode(pkt, 5);
        pb_set_data_len(pkt, total);
        pb_set_ext_tcode(pkt, 0);
        pb_set_length(pkt, 16);
    }
    pb_set_addr_hi(pkt, addr_hi);
    pb_set_addr_lo(pkt, addr_lo);
    pb_set_speed(pkt, ctx->speed);
    pb_set_src_id2(pkt, ctx->dst.hw[0] << 16);
    pb_set_gen1(pkt, ctx->gen);
    ret = tr_data_req(pkt, 0, ctx->reply_q);
    if (ret < 0) {
        goto done;
    }
    ret = msgQReceive(ctx->reply_q, &pkt, 4, -1);
    if ((u_int)ret < 4) {
        pkt = NULL;
        goto done;
    inv_arg:
        ctx->err = -1006;
        return -1006;
    }
    ret = tr_ctx_update_status(ctx, pkt);
    if (ret != 0) {
        goto done;
    }
    if (pb_get_tcode(pkt) == 6) {
        qval = BSWAP32(pb_get_quad_data(pkt));
        total = tr_iov_copy_to(&qval, 4, iovcnt, iov);
    } else {
        total = MIN(total, pb_get_data_len(pkt));
        total = tr_iov_copy_to(pb_get_payload(pkt), total, iovcnt, iov);
    }

done:
    ctx->err = ret;
    if (ret == 0) {
        ret = total;
    }
    if (pkt != NULL) {
        pb_free(pkt);
    }
    return ret;
}

int sce1394UnitAdd(u_int len, void *data) {
    return add_unit_dir(len, data);
}

int sce1394UnitDelete(int id) {
    return del_unit_dir(id);
}

void tr_apply_task_priorities(void) {
    linkTaskPrio = link_main_task_prio;
    linkEventTaskPrio = link_worker_task_prio;
    linkResponderTaskPriority = link_worker_task_prio;
    linkRxResTaskPrio = link_worker_task_prio;
    linkRxTaskPrio = link_worker_task_prio;
    linkTxResTaskPrio = link_worker_task_prio;
    linkTxTaskPrio = link_worker_task_prio;
    if (linkTaskId != -1) {
        taskPrioritySet(linkTaskId, linkTaskPrio);
        taskPrioritySet(linkEventTaskId, linkEventTaskPrio);
        taskPrioritySet(linkResponderTaskId, linkResponderTaskPriority);
        taskPrioritySet(linkRxResTaskId, linkRxResTaskPrio);
        taskPrioritySet(linkRxTaskId, linkRxTaskPrio);
        taskPrioritySet(linkTxResTaskId, linkTxResTaskPrio);
        taskPrioritySet(linkTxTaskId, linkTxTaskPrio);
    }
}

int tr_set_main_priority(int prio) {
    int old;
    int key;

    old = link_main_task_prio;
    if (prio < 9 || prio >= 124 || prio >= link_worker_task_prio) {
        return -1006;
    }
    key = intLock();
    link_main_task_prio = prio;
    tr_apply_task_priorities();
    intUnlock(key);
    return old;
}

int tr_set_worker_priority(int prio) {
    int old;
    int key;

    old = link_worker_task_prio;
    if (prio < 9 || prio >= 124 || prio <= link_main_task_prio) {
        return -1006;
    }
    key = intLock();
    link_worker_task_prio = prio;
    tr_apply_task_priorities();
    intUnlock(key);
    return old;
}

int tr_set_task_priorities(int p1, int p2) {
    int key;

    if (p1 >= 9 && p1 <= 123) {
        if (p2 < 9) {
            return -403;
        }
        if (p2 <= 123 && p1 < p2) {
            key = intLock();
            link_worker_task_prio = p2;
            link_main_task_prio = p1;
            tr_apply_task_priorities();
            intUnlock(key);
            return 0;
        }
    }
    return -403;
}

int tr_set_cmc_config(int val) {
    int old;

    old = link_cmc_conf;
    if (val & ~0x40) {
        old = -1006;
    } else {
        link_cmc_conf = val;
        if (val & 0x40) {
            csr_enable_cmc();
        } else {
            csr_disable_cmc();
        }
        csr_rebuild_rom();
    }
    return old;
}

int sce1394Initialize(void) {
    int r;

    taskLock();
    if (init_count <= 0) {
        r = sce1394ErrorMessage(1, NULL);
        if (r < 0) {
            goto out;
        }
        taskLock();
    }
    r = init_count++;
    taskUnlock();
out:
    return r;
}

int sce1394Destroy(void) {
    if (init_count <= 0) {
        return -1000;
    }
    taskLock();
    if (--init_count == 0) {
        sce1394ErrorMessage(2, NULL);
        taskUnlock();
    }
    return init_count;
}

int sce1394Version(int p1, int p2) {
    return tr_set_task_priorities(p1, p2);
}

int sce1394ConfSet(int cmd, int val) {
    int ret;

    if (init_count <= 0) {
        return -1000;
    }
    switch (cmd) {
    case 1:
        ret = tr_set_main_priority(val);
        break;
    case 2:
        ret = tr_set_worker_priority(val);
        break;
    case 3:
        ret = link_set_max_tx_size(val);
        break;
    case 4:
        ret = link_set_max_rx_size(val);
        if (ret >= 0) {
            csr_set_max_rec(val);
            csr_rebuild_rom();
        }
        break;
    case 5:
        ret = tr_set_cmc_config(val);
        break;
    }
    return ret;
}

int sce1394ConfGet(int cmd, ...) {
    int ret;

    if (init_count <= 0) {
        return -1000;
    }
    switch (cmd) {
    case 1:
        ret = link_main_task_prio;
        break;
    case 2:
        ret = link_worker_task_prio;
        break;
    case 3:
        ret = link_get_max_tx_size();
        break;
    case 4:
        ret = link_get_max_rx_size();
        break;
    case 5:
        ret = link_cmc_conf;
        break;
    }
    return ret;
}

int sce1394Reset(int cmd, int *arg) {
    int old;

    switch (cmd) {
    case 4097:
        if (arg != NULL) {
            old = dprintf_enable;
            dprintf_enable = *arg;
            *arg = old;
        }
        break;
    case 4098:
        if (arg != NULL) {
            old = link_quiet;
            link_quiet = *arg;
            *arg = old;
        }
        break;
    case 4099:
        if (arg != NULL) {
            old = link_debug_opt_1;
            link_debug_opt_1 = *arg;
            *arg = old;
        }
        break;
    case 4100:
        if (arg != NULL) {
            old = link_debug_opt_2;
            link_debug_opt_2 = *arg;
            *arg = old;
        }
        break;
    default:
        return -1001;
    }
    return 0;
}

int sce1394SbEnable(void) {
    if (init_count <= 0) {
        return -1000;
    }
    link_phy_set_contender(1);
    return link_enable();
}

int sce1394SbDisable(int flags) {
    int ret;

    if (init_count <= 0) {
        return -1000;
    }
    link_phy_set_contender(0);
    if (flags & 1) {
        phy_bus_reset(0, 1);
        ret = 1;
    } else {
        ret = link_disable();
    }
    return ret;
}

int sce1394SbReset(void) {
    if (init_count <= 0) {
        return -1000;
    }
    phy_bus_reset(0, 0);
    return 0;
}

int sce1394SbGenNumber(void) {
    if (init_count <= 0) {
        return -1000;
    }
    return link_generation;
}

int sce1394SbNodeId(void) {
    u_short buf[4];

    if (init_count <= 0) {
        return -1000;
    }
    link_read_node_ids_reg(buf);
    return buf[1];
}

int sce1394SbNodeCount(void) {
    return link_selfid_nodes;
}

int sce1394SbSelfId(int count, void *buf) {
    if (buf == NULL) {
        return -1006;
    }
    if (count > link_selfid_quads) {
        count = link_selfid_quads;
    }
    bcopy(link_selfid_buf, buf, count << 2);
    return link_selfid_quads;
}

int sce1394SbCycleTime(void) {
    if (init_count <= 0) {
        return -1000;
    }
    return -1001;
}

int sce1394SbEui64(void *out) {
    if (init_count <= 0) {
        return -1000;
    }
    if (out == NULL) {
        return -1006;
    }
    return link_get_guid(out);
}

int sce1394SbSpeed(u_int *out) {
    u_int sec;
    u_int ct;

    if (init_count <= 0) {
        return -1000;
    }
    do {
        sec = link_get_bus_time();
        ct = link_get_cycle_time();
    } while ((ct >> 25) != (sec & 0x7f));
    if (link_check_cycle_master() < 0) {
        ct = (u_int)-1003;
    }
    if (out != NULL) {
        *out = sec;
    }
    return (int)ct;
}

int sce1394EvAlloc(void) {
    int i;

    if (init_count <= 0) {
        return -1000;
    }
    for (i = 1; i < 8; i++) {
        if (ev_slots[i].sem == NULL) {
            break;
        }
    }
    if (i == 8) {
        return -1003;
    }
    ev_slots[i].sem = semBCreate(0, 0);
    if (ev_slots[i].sem == NULL) {
        return -1002;
    }
    ev_slots[i].mask = 0;
    ev_slots[i].bits = 0;
    return i;
}

int sce1394EvFree(int id) {
    if (init_count <= 0) {
        return -1000;
    }
    if (id < 1 || id >= 8 || ev_slots[id].sem == NULL) {
        return -1004;
    }
    if (semDelete(ev_slots[id].sem) == -1) {
        return -1;
    }
    ev_slots[id].sem = NULL;
    return 0;
}

void ev_signal_all(int bits) {
    int i;

    for (i = 1; i < 8; i++) {
        if (ev_slots[i].sem != NULL) {
            taskLock();
            if (bits & 2) {
                ev_slots[i].bits &= ~0xc;
            }
            ev_slots[i].bits |= bits;
            if (ev_slots[i].mask & ev_slots[i].bits) {
                semGive(ev_slots[i].sem);
            }
            taskUnlock();
        }
    }
}

int sce1394EvWait(int id, u_int mask) {
    if (init_count <= 0) {
        return -1000;
    }
    if (id < 1 || id >= 8 || ev_slots[id].sem == NULL) {
        return -1004;
    }
    if (mask == 0) {
        return 0;
    }
    taskLock();
    if (ev_slots[id].mask != 0) {
        taskUnlock();
        return -1003;
    }
    ev_slots[id].mask = mask;
    while ((mask & ev_slots[id].bits) == 0) {
        if (semTake(ev_slots[id].sem, -1) == -1) {
            ev_slots[id].mask = 0;
            taskUnlock();
            return -1;
        }
    }
    ev_slots[id].mask = 0;
    mask &= ev_slots[id].bits;
    ev_slots[id].bits &= ~mask;
    taskUnlock();
    return (int)mask;
}

int sce1394EvPoll(int id, u_int mask) {
    if (init_count <= 0) {
        return -1000;
    }
    if (id < 1 || id >= 8 || ev_slots[id].sem == NULL) {
        return -1004;
    }
    if (mask == 0) {
        return 0;
    }
    taskLock();
    if (ev_slots[id].mask != 0) {
        taskUnlock();
        return -1003;
    }
    mask &= ev_slots[id].bits;
    if (mask != 0) {
        ev_slots[id].bits &= ~mask;
    }
    taskUnlock();
    return (int)mask;
}

u_int sce1394Crc32(u_int *data, int count) {
    u_int crc = 0xffffffff;
    u_int mask;
    int i;

    for (i = 0; i < count; i++) {
        u_int word = data[i];
        for (mask = 0x80000000; mask != 0; mask >>= 1) {
            u_int top = crc >> 31;
            crc <<= 1;
            if (top != ((word & mask) != 0)) {
                crc ^= 0x04c11db7;
            }
        }
    }
    return ~crc;
}

TrStat tr_stat __asm__("cmn_22_tr_stat");
