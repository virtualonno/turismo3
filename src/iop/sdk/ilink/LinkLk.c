#include "iop/types.h"
#include "iop/cdvdman.h"
#include "iop/intrman.h"
#include "iop/loadcore.h"
#include "iop/sysclib.h"
#include "iop/thbase.h"
#include "iop/timrman.h"
#include "iop/vxcompat.h"
typedef char *va_list;
#define __va_rounded_size(TYPE) (((sizeof(TYPE) + sizeof(int) - 1) / sizeof(int)) * sizeof(int))
#define va_start(AP, LASTARG) ((AP) = ((char *)__builtin_next_arg(LASTARG)))
#define va_arg(AP, TYPE) ((AP) = (char *)(((int)(AP) + 3) & -4) + __va_rounded_size(TYPE), *(TYPE *)((AP) - __va_rounded_size(TYPE)))
#define va_end(AP) ((void)0)

/* i.LINK register word indices (base 0xbf808400) */
#define REG_NODE_ID         0   /* +0x00 */
#define REG_CYCLE_TIME      1   /* +0x04 */
#define REG_CTRL2           2   /* +0x08 */
#define REG_PHY_IF          4   /* +0x10 */
#define REG_PHY_ACCESS      5   /* +0x14 */
#define REG_INTR0           8   /* +0x20 */
#define REG_INTR0_MASK      9   /* +0x24 */
#define REG_INTR1           10  /* +0x28 */
#define REG_INTR1_MASK      11  /* +0x2c */
#define REG_INTR2           12  /* +0x30 */
#define REG_INTR2_MASK      13  /* +0x34 */
#define REG_DMAR            14  /* +0x38 */
#define REG_ACK_STATUS      15  /* +0x3c */
#define REG_ATF             16  /* +0x40 */
#define REG_ATF_LAST        17  /* +0x44 */
#define REG_ATF_CLEAR       18  /* +0x48 */
#define REG_ARF_CLEAR       19  /* +0x4c */
#define REG_ARF             20  /* +0x50 */
#define REG_ARF_SIZE        21  /* +0x54 */
#define REG_SROM_GUID       28  /* +0x70 */
#define REG_SROM_STAT       30  /* +0x78 */
#define REG_RESET_CTRL      31  /* +0x7c */

/* PHT register word indices (bases 0xbf808480 / 0xbf808500) */
#define PHT_CTRL            0   /* +0x00 */
#define PHT_SPLIT_TO        1   /* +0x04 */
#define PHT_DEST_HI         2   /* +0x08 */
#define PHT_DEST_LO         3   /* +0x0c */
#define PHT_PKT_CTRL        4   /* +0x10 */
#define PHT_REG_14          5   /* +0x14 */
#define PHT_REG_18          6   /* +0x18 */
#define PHT_LENGTH          9   /* +0x24 */
#define PHT_MODE            14  /* +0x38 */
#define PHT_FIFO_SIZE       16  /* +0x40 */
#define PHT_DTF             17  /* +0x44 */
#define PHT_DRF             18  /* +0x48 */

typedef struct PacketBuf {
    u_int *buf;
    u_int field_04;
    u_int field_08;
    short length;
    short status;
    int field_10;
    int field_14;
    short ack;
    u_short speed;
    int generation;
    u_int trailer;
} PacketBuf;

typedef struct LinkIov {
    int len;
    void *ptr;
} LinkIov;

typedef struct NodeId {
    u_short id;
} NodeId;

#define BSWAP32(x) ((((x) >> 8) & 0xff00) | (((x) & 0xff00) << 8) | ((x) << 24) | ((u_int)(x) >> 24))
#define LINK_REG_SYNC() ((void)*(volatile u_int *)0xbf808400)

/* External declarations from LinkTr / LinkCsr / srom */
extern int link_vprintf(const char *fmt, ...);
extern void link_err_print(int line, const char *name, u_int arg);
extern PacketBuf *alloc_blk(int size, int timeout);
extern void free_blk(PacketBuf *pb);
extern void phy_print_status(void);
extern int tr_send_async_hw(PacketBuf *pb);
extern int tr_enqueue_tx_req(PacketBuf *pb);
extern void link_post_event(u_int event);
extern void csr_set_max_rec(int size);
extern int srom_get_entry(int id, void *buf, int len);
extern int srom_get_string(const char *key, char *buf);

extern char *link_ack_chr;
extern SEM_ID linkTxIntrSem __asm__("cmn_20_tx_done_sem");
extern SEM_ID linkRxIntrSem __asm__("cmn_24_rx_sem");

/* PHT register base table */
static volatile u_int * const pht_regs[3] = {
    (volatile u_int *)0xbf808480,
    (volatile u_int *)0xbf808500,
    (volatile u_int *)0xbf808480,
};

/* Initialized link layer state */
volatile u_int *link_regs = (volatile u_int *)0xbf808400;
int link_arx_fifo_max = 112;
int link_max_tx_size = 112;
int link_max_rx_size = 112;
int link_pht0_max = -1;
int link_pht1_max = -1;
int link_chip_rev = -1;
int link_initialized = 0;
int link_node_id = 0x3f;
int link_bus_id = 0x3ff;
int link_generation = 1;
int link_rx_generation = 1;
int link_tx_disabled = 1;
int link_ack_mode = 2;
int link_retry_mode = 0;
int link_phy_reg5 = 0;
int link_max_node_id = 0x3e;
int link_root_hold_node = 0x3f;
int link_phy_type = -1;
static int link_model_id = -1;
static char link_model_name[32] = "";
static u_int link_guid[2] = { 0x08004607, 0 };

/* File-scope link layer state */
static WDOG_ID phy_wdog;
static int phy_wdog_ticks;
static SEM_ID pht_intr_sem[2];
static SEM_ID pht_mutex_sem[2];
static volatile int phy_read_val;
static int phy_page_reg;
static int link_bss_pad_17270;
static int timeout_sec_delta;
static int timeout_cyc_delta;
static u_int timeout_end_sec;
static int timeout_end_cyc;

/* Shared link layer state */
int link_retry_limit __asm__("cmn_01_link_retry_limit");
int link_is_root __asm__("cmn_02_link_is_root");
int link_selfid_gen __asm__("cmn_03_link_selfid_gen");
u_int link_cycle_hi __asm__("cmn_04_link_cycle_hi");
u_int link_cmn_pad_17710 __asm__("cmn_04b_pad_17710");
int link_selfid_nodes __asm__("cmn_05_link_selfid_nodes");
u_int link_bus_time __asm__("cmn_06_link_bus_time");
int link_selfid_quads __asm__("cmn_07_link_selfid_quads");
u_int link_cycle_sec __asm__("cmn_08_link_cycle_sec");
u_int link_cmn_pad_17724 __asm__("cmn_08b_pad_17724");
u_int link_cmn_pad_17728 __asm__("cmn_08c_pad_17728");
u_int link_cmn_pad_1772c __asm__("cmn_08d_pad_1772c");
u_int link_selfid_buf[252] __asm__("cmn_09_link_selfid_buf");
u_int link_split_timeout __asm__("cmn_10_link_split_timeout");
u_int link_cmn_pad_17b24 __asm__("cmn_10b_pad_17b24");
int link_pht_busy[2] __asm__("cmn_11_link_pht_busy");
int link_cmn_pad_17b30 __asm__("cmn_11b_pad_17b30");
u_int link_ctrl2_shadow __asm__("cmn_12_link_ctrl2_shadow");
u_int link_cmn_pad_17b38 __asm__("cmn_12b_pad_17b38");
u_int link_cmn_pad_17b3c __asm__("cmn_12c_pad_17b3c");
u_int link_cmn_pad_17b40 __asm__("cmn_12d_pad_17b40");

/* Forward declarations */
void link_intr(void *arg);
void link_phy_reset_pulse(void);
int link_disable(void);
u_int link_get_cycle_bit4(void);

static void get_dummy_srom_guid(u_int *guid)
{
    static u_int dummy_guid_lo = 0;
    int retry = 5;

    while ((link_regs[REG_SROM_STAT] & 1) == 0) {
        DelayThread(100000);
        if (--retry < 0)
            break;
    }

    if (retry >= 0) {
        guid[1] = link_regs[REG_SROM_GUID];
    } else {
        if (dummy_guid_lo == 0) {
            int tid = ReferHardTimer(1, 32, 0, 0);
            if (tid > 0) {
                dummy_guid_lo = GetTimerCounter(tid);
                FreeHardTimer(tid);
            } else {
                u_int t = link_regs[REG_CYCLE_TIME];
                guid[1] = t;
                if (t == link_regs[REG_CYCLE_TIME]) {
                    link_regs[REG_CYCLE_TIME] = 0;
                    guid[1] = link_regs[REG_CYCLE_TIME];
                }
            }
            dummy_guid_lo |= 0xffff0000;
        }
        guid[1] = dummy_guid_lo;
        link_vprintf("Dummy-");
    }

    guid[0] = 0x1a000107;
    link_vprintf("Selial-ROM GUID = 0x%08x:%08x\n", guid[0], guid[1]);
}

static int is_tool_unit(void)
{
    u_short *bm = (u_short *)QueryBootMode(6);
    if (bm != NULL && (*bm & 0xfffc) == 0x60) {
        return 1;
    }
    return 0;
}

static int is_cex_unit(void)
{
    return QueryBootMode(6) == NULL;
}

static int read_console_info(int type, void *buf, int len)
{
    union {
        u_char b[8];
        u_int w[2];
    } raw;
    u_int stat = 0xffffffff;
    int ret;

    if (is_tool_unit()) {
        ret = srom_get_entry(type, buf, len);
        if (ret == 0 && type == 11 && *(u_int *)buf == 0xffffffff) {
            *(u_int *)buf = 0x001a0002;
        }
        return ret;
    }

    if (type != 3 && type != 11) {
        return 1;
    }

    if (is_cex_unit()) {
        ret = sceCdRI(raw.b, &stat);
        if (ret < 0 || stat != 0) {
            link_dprintf("_sceCdRI(): failed (%d,%d)\n", ret, stat);
            return 1;
        }
    } else {
        get_dummy_srom_guid(raw.w);
    }

    if (type == 3) {
        ((u_int *)buf)[0] = 0x08004600 | raw.b[0];
        ((u_int *)buf)[1] = raw.w[1];
    } else {
        *(u_int *)buf = raw.w[0] >> 8;
    }
    return 0;
}

static int read_console_string(const char *key, char *buf)
{
    int model_id = -1;
    u_int stat = 0xffffffff;
    int ret;

    if (is_tool_unit()) {
        ret = srom_get_string(key, buf);
        if (ret != 0 && strcmp(key, "MODELNAME") == 0) {
            strncpy(buf, "DTL-T10000", 32);
            ret = 0;
        }
        return ret;
    }

    if (strcmp(key, "MODELNAME") != 0) {
        return 1;
    }

    if (read_console_info(11, &model_id, 4) != 0) {
        return 1;
    }

    switch (model_id) {
    case 0x001a0000:
        strncpy(buf, "SCPH-10000", 32);
        break;
    case 0x001a0001:
        strncpy(buf, "DTL-H10000", 32);
        break;
    case 0x001a0003:
        strncpy(buf, "SCPH-15000", 32);
        break;
    default:
        if (!is_cex_unit() || sceCdRM(buf, &stat) < 0 || stat != 0) {
            strncpy(buf, "Unknown", 32);
        }
        break;
    }
    return 0;
}

int link_init_console_info(void)
{
    if (read_console_info(3, link_guid, 8) != 0) {
        link_dprintf("Can't get GUID\n");
        return -1;
    }
    if (read_console_info(11, &link_model_id, 4) != 0) {
        link_dprintf("Can't get MODELID\n");
    }
    if (link_model_id == -1) {
        link_dprintf("Invalid MODELID\n");
        link_model_id = 0;
    }
    if (read_console_string("MODELNAME", link_model_name) != 0) {
        link_dprintf("Can't get MODELNAME\n");
        strncpy(link_model_name, "Unknown", 32);
    }
    link_model_name[31] = '\0';
    link_vprintf("guid  = 0x%08x:%08x\n", link_guid[0], link_guid[1]);
    link_vprintf("model = 0x%08x (%s)\n", link_model_id, link_model_name);
    return 0;
}

int link_get_guid(u_int *guid)
{
    if (link_model_id >= 0 && link_guid[1] != 0) {
        guid[0] = link_guid[0];
        guid[1] = link_guid[1];
        return 0;
    }
    return -1;
}

int link_get_model_id(void)
{
    return link_model_id;
}

char *link_get_model_name(void)
{
    return link_model_name;
}

int link_hw_preinit_stub(void)
{
    return 0;
}

int link_hw_init(void)
{
    int val;
    int i;

    DisableIntr(IOP_IRQ_ILINK, &val);

    link_regs[REG_INTR0_MASK] = 0;
    link_regs[REG_INTR1_MASK] = 0;
    link_regs[REG_INTR2_MASK] = 0;
    link_regs[REG_INTR0] = 0xffffffff;
    link_regs[REG_INTR1] = 0xffffffff;
    link_regs[REG_INTR2] = 0xffffffff;

    val = 0x80a0f020;
    link_regs[REG_CTRL2] = val;
    link_ctrl2_shadow = val;

    val = 0x00050000;
    pht_regs[0][PHT_MODE] = val;
    pht_regs[1][PHT_MODE] = val;

    for (i = 0; i < 2; i++) {
        if ((pht_intr_sem[i] = semBCreate(0, SEM_EMPTY)) == NULL)
            goto fail;
        if ((pht_mutex_sem[i] = semBCreate(0, SEM_FULL)) == NULL)
            goto fail;
    }
    return 0;

fail:
    for (i = 1; i >= 0; i--) {
        if (pht_mutex_sem[i] != NULL) {
            semDelete(pht_mutex_sem[i]);
            pht_mutex_sem[i] = NULL;
            semDelete(pht_intr_sem[i]);
            pht_intr_sem[i] = NULL;
        }
    }
    return -1;
}

void link_intr_connect(void)
{
    u_int gp;
    __asm__("move %0, $gp" : "=r"(gp));
    intrConnect(0, link_intr, NULL, gp);
    ((void (*)(int))vx_noop_0)(0);
    intrEnable(0);
}

void link_intr_enable(void)
{
    u_int mask = 0x40000000 | 0x08000000 | 0x04000000 | 0x00100000 | 0x00000001;
    volatile u_int *r = link_regs;
    r[REG_INTR0_MASK] = mask;
    mask = 2;
    r[REG_INTR1_MASK] = mask;
    link_vprintf("link_intr_enable(0x%08x:%08x)\n", r[REG_INTR0_MASK], r[REG_INTR1_MASK]);
}

void link_intr_disable(void)
{
    link_regs[REG_INTR0_MASK] = 0;
    link_regs[REG_INTR1_MASK] = 0;
    link_regs[REG_INTR2_MASK] = 0;
    LINK_REG_SYNC();
    link_vprintf("link_intr_disable(0x%08x)\n", link_regs[REG_INTR0_MASK]);
}

static u_int exception_intr_mask = 0x6f008fc2;

void exception_intr_enable(void)
{
    link_regs[REG_INTR0_MASK] |= exception_intr_mask;
    link_vprintf("exception_intr_enable(0x%08x)\n", link_regs[REG_INTR0_MASK]);
}

void exception_intr_disable(void)
{
    link_regs[REG_INTR0_MASK] &= ~exception_intr_mask;
    LINK_REG_SYNC();
    link_vprintf("exception_intr_disable(0x%08x)\n", link_regs[REG_INTR0_MASK]);
}

void arx_intr_enable(void)
{
    link_regs[REG_INTR0_MASK] |= 0x00400000;
    link_vprintf("arx_intr_enable(0x%08x)\n", link_regs[REG_INTR0_MASK]);
}

void arx_intr_disable(void)
{
    link_regs[REG_INTR0_MASK] &= ~0x00400000;
    LINK_REG_SYNC();
    link_vprintf("arx_intr_disable(0x%08x)\n", link_regs[REG_INTR0_MASK]);
}

void atx_intr_enable(void)
{
    link_regs[REG_INTR1_MASK] |= 2;
    link_vprintf("atx_intr_enable(0x%08x)\n", link_regs[REG_INTR1_MASK]);
}

void atx_intr_disable(void)
{
    link_regs[REG_INTR1_MASK] &= ~2;
    LINK_REG_SYNC();
    link_vprintf("atx_intr_disable(0x%08x)\n", link_regs[REG_INTR1_MASK]);
}

static void phy_timeout(void *arg)
{
    phy_read_val = -1;
    link_dprintf("phy_timeout()\n");
}

void phy_intr_enable(void)
{
    link_regs[REG_INTR0_MASK] |= 0x40000000;
    link_vprintf("phy_intr_enable(0x%08x)\n", link_regs[REG_INTR0_MASK]);
}

void phy_intr_disable(void)
{
    link_regs[REG_INTR0_MASK] &= ~0x40000000;
    LINK_REG_SYNC();
    link_vprintf("phy_intr_disable(0x%08x)\n", link_regs[REG_INTR0_MASK]);
}

int phy_read_raw(int reg)
{
    int retry = 50;
    int val;

    reg &= 0xf;
retry_read:
    phy_read_val = 0;
    if (wdStart(phy_wdog, phy_wdog_ticks, phy_timeout, NULL) == -1) {
        link_err_print(869, "wdStart", (u_int)phy_wdog);
        return -1;
    }
    link_regs[REG_PHY_ACCESS] = (reg << 24) | 0x80000000;
    while (((val = phy_read_val) & 0x80000000) == 0) {
        if (!intContext())
            taskDelay(1);
    }
    if (wdCancel(phy_wdog) == -1) {
        link_err_print(882, "wdCancel", (u_int)phy_wdog);
    }
    if (val == -1) {
        link_dprintf("phy read timeout\n");
        if (--retry >= 0)
            goto retry_read;
        link_phy_reset_pulse();
        return -1;
    }
    if (((val >> 8) & 0xf) == reg) {
        return val & 0xff;
    }
    link_vprintf("regno mismatch!!\n");
    goto retry_read;
}

int phy_write_raw(int reg, int val)
{
    volatile u_int *phy = &link_regs[REG_PHY_ACCESS];

    reg &= 0xf;
    val &= 0xff;
    while ((phy_read_val = *phy) & 0x2000)
        ;

    while (*phy & 0x80000000) {
        if (!intContext())
            taskDelay(1);
        link_dprintf("?");
    }

    *phy = 0x40000000 | (reg << 24) | (val << 16);

    while (*phy & 0x40000000) {
        if (!intContext())
            taskDelay(1);
        link_dprintf("?");
    }
    return 0;
}

int phy_read(int reg)
{
    static u_char page1_type0[8] = { 0x00, 0x00, 0x00, 0xc0, '-', '0', '2', ' ' };
    static u_char page1_type1[8] = { 0x00, 0x00, 0x00, 0xc0, '-', '0', '4', ' ' };
    int val = 0;

    if (link_phy_type == 2) {
        return phy_read_raw(reg);
    }

    if ((u_int)reg < 8) {
        switch (reg) {
        case 0:
        case 1:
        case 2:
            val = phy_read_raw(reg);
            break;
        case 3:
            val = phy_read_raw(2);
            if (val != -1)
                val &= 0xc0;
            break;
        case 4:
            if (link_phy_type == 1) {
                val = phy_read_raw(7);
                if (val != -1) {
                    int b7 = val & 0x80;
                    int b6 = (val & 0x10) << 2;
                    int b20 = (val & 0x0e) >> 1;
                    val = b7 | b6 | b20;
                }
            } else {
                val = link_get_cycle_bit4() ? 0x84 : 0x04;
            }
            break;
        case 5:
            val = phy_read_raw(6);
            if (val != -1) {
                int x, b5, b4;
                x = val & 0x80;
                b5 = x >> 2;
                x = val & 0x40;
                b4 = x >> 2;
                val = 0;
                if (link_phy_type == 1) {
                    val = phy_read_raw(10);
                    if (val == -1) {
                        val = b5 | b4;
                        break;
                    }
                }
                val &= 3;
                val |= b5 | b4;
            }
            break;
        case 6:
            val = 0;
            break;
        case 7:
            val = phy_page_reg;
            break;
        }
    } else {
        int page = phy_page_reg >> 5;
        reg -= 8;
        if (page == 0) {
            if (reg == 0) {
                int port = phy_page_reg & 0xf;
                if (port < 3) {
                    val = phy_read_raw(port + 3);
                }
            } else if (reg == 1 && link_phy_type == 1) {
                int port = phy_page_reg & 0xf;
                if (port < 3) {
                    val = phy_read_raw(10);
                    if (val == -1) {
                        val = 0;
                    } else {
                        val <<= port * 2;
                        val &= 0xc0;
                        val >>= 1;
                    }
                }
            } else {
                val = 0;
            }
        } else if (page == 1) {
            if (link_phy_type == 1) {
                val = page1_type1[reg & 0xf];
            } else {
                val = page1_type0[reg & 0xf];
            }
        }
    }
    return val;
}

int phy_write(int reg, int val)
{
    if (link_phy_type == 2) {
        return phy_write_raw(reg, val);
    }

    if ((u_int)reg < 8) {
        switch (reg) {
        case 0:
        case 1:
            return phy_write_raw(reg, val);
        case 4:
            if (link_phy_type == 1) {
                int b7 = val & 0x80;
                int b4 = (val & 0x40) >> 2;
                int b31 = (val & 7) << 1;
                return phy_write_raw(7, b7 | b4 | b31);
            }
            return 0;
        case 5: {
            int isbr = (val & 0x40) >> 6;
            phy_write_raw(6, ((val & 0x20) << 2) | ((val & 0x10) << 2));
            if (link_phy_type == 1) {
                phy_write_raw(10, val & 3);
                phy_write_raw(9, isbr);
            }
            return 0;
        }
        case 7:
            phy_page_reg = val;
            return 0;
        default:
            return 0;
        }
    } else {
        int page = phy_page_reg >> 5;
        reg -= 8;
        if (page == 0) {
            if (reg == 0 && link_phy_type == 1) {
                int port = phy_page_reg & 0xf;
                if (port < 3) {
                    phy_write_raw(port + 3, val & 1);
                }
            }
        }
    }
    return 0;
}

int send_phy_packet(u_int pkt)
{
    PacketBuf *pb = alloc_blk(12, -1);
    int ret;
    if (pb != NULL) {
        pb->buf[0] = 0xe0;
        pb->buf[1] = pkt;
        pb->buf[2] = ~pkt;
        pb->length = 12;
        pb->field_10 = 0;
        ret = tr_enqueue_tx_req(pb);
    } else {
        ret = -1;
    }
    return ret;
}

int phy_send_link_on(int node_id)
{
    u_int pkt = 0x40000000;
    pkt |= (node_id & 0x3f) << 24;
    return send_phy_packet(pkt);
}

int phy_send_ping(int node_id)
{
    return send_phy_packet((node_id & 0x3f) << 24);
}

int phy_send_config(int root_id, int gap_count)
{
    int r0;

    if (root_id < 0 && gap_count < 0)
        return -1;

    r0 = phy_read(0);
    if (r0 == -1)
        return -1;

    if ((r0 & ~1) == 2)
        root_id = -1;

    return send_phy_packet(((root_id & 0x3f) << 24) |
                           (((u_int)~root_id >> 31) << 23) |
                           (((u_int)~gap_count >> 31) << 22) |
                           ((gap_count & 0x3f) << 16));
}

int phy_set_gap_count(int gap_count)
{
    return phy_send_config(-1, gap_count);
}

int phy_set_root_hold(int root_id)
{
    return phy_send_config(root_id, -1);
}

int phy_bus_reset(int want_root, int disable_link)
{
    if (link_phy_type != 0) {
        int phy_reg5;
        link_dprintf("phy_bus_reset(%swant root)\n", want_root ? "" : "not ");
        if (want_root) {
            phy_set_root_hold(link_node_id);
        }
        phy_reg5 = link_phy_reg5;
        phy_reg5 |= 0x40;
        if (disable_link) {
            taskLock();
            phy_write(5, phy_reg5);
            link_disable();
            taskUnlock();
        } else {
            phy_write(5, phy_reg5);
        }
        return phy_read(1);
    } else {
        int phy_reg1 = phy_read(1);
        if (phy_reg1 != -1) {
            want_root = (u_int)phy_reg1 >> 7;
            want_root &= 1;
        } else {
            phy_reg1 = 0x3f;
        }
        link_dprintf("phy_bus_reset(%swant root)\n", want_root ? "" : "not ");
        if (want_root)
            phy_reg1 |= 0xc0;
        else
            phy_reg1 |= 0x40;
        if (disable_link) {
            taskLock();
            phy_write(1, phy_reg1);
            link_disable();
            taskUnlock();
        } else {
            phy_write(1, phy_reg1);
        }
        return phy_reg1;
    }
}

void link_wait_bus_reset(int notify)
{
    int retry;
    int phy_event;

    if ((link_regs[REG_NODE_ID] & 1) == 0) {
        retry = 5;
        do {
            if (phy_read(0) != -1)
                break;
            if (--retry < 0)
                break;
            link_dprintf(".");
            taskDelay(10);
        } while ((link_regs[REG_NODE_ID] & 1) == 0);
    }

    link_is_root = (link_regs[REG_CTRL2] >> 19) & 1;
    link_node_id = (link_regs[REG_NODE_ID] >> 16) & 0x3f;
    link_regs[REG_NODE_ID] = link_bus_id << 22;

    retry = 5;
    while ((phy_event = phy_read(5)) == -1) {
        if (--retry < 0)
            break;
        link_dprintf(".");
        taskDelay(10);
    }

    if (notify) {
        phy_print_status();
    }
    link_vprintf("phy event: 0x%02x\n", phy_event);
}

u_int link_ctrl2_set(u_int bits)
{
    u_int prev = link_ctrl2_shadow;
    link_ctrl2_shadow |= bits;

    if (link_ctrl2_shadow & 0x00400000) {
        volatile u_int *r = link_regs;
        if ((r[REG_NODE_ID] & 1) == 0) {
            link_ctrl2_shadow &= ~0x00400000;
            r[REG_CTRL2] = link_ctrl2_shadow;
        } else {
            r[REG_CTRL2] = link_ctrl2_shadow;
            if ((r[REG_NODE_ID] & 1) == 0 || (r[REG_CTRL2] & 0x00080000) == 0) {
                link_ctrl2_shadow &= ~0x00400000;
                r[REG_CTRL2] = link_ctrl2_shadow;
            }
        }
    } else {
        link_regs[REG_CTRL2] = link_ctrl2_shadow;
    }
    return prev;
}

u_int link_ctrl2_clear(u_int bits)
{
    u_int prev = link_ctrl2_shadow;
    u_int cur = prev & ~bits;
    link_ctrl2_shadow = cur;
    link_regs[REG_CTRL2] = cur;
    return prev;
}

int link_disable(void)
{
    int prev;
    taskLock();
    link_ctrl2_clear(0x0c000000);
    prev = link_tx_disabled;
    link_tx_disabled = 1;
    taskUnlock();
    link_vprintf("link_disable(0x%08x)\n", link_regs[REG_CTRL2]);
    return prev == 0;
}

int link_enable(void)
{
    int prev;
    taskLock();
    link_ctrl2_set(0x0c000000);
    prev = link_tx_disabled;
    link_tx_disabled = 0;
    taskUnlock();
    link_vprintf("link_enable(0x%08x)\n", link_regs[REG_CTRL2]);
    return prev == 0;
}

void link_reset(void)
{
    link_ctrl2_set(0x03000000);
    link_ctrl2_clear(0x03000000);
    link_regs[REG_ATF_CLEAR] = 0;
    link_regs[REG_ARF_CLEAR] = 0;
    pht_regs[0][PHT_CTRL] |= 0x00200000;
    pht_regs[1][PHT_CTRL] |= 0x00200000;
    pht_regs[0][PHT_MODE] &= ~0x00080000;
    pht_regs[1][PHT_MODE] &= ~0x00080000;
    pht_regs[0][PHT_FIFO_SIZE] = 0x80008000;
    pht_regs[1][PHT_FIFO_SIZE] = 0x80008000;
    link_vprintf("link_reset(0x%08x)\n", link_regs[REG_CTRL2]);
}

void link_phy_enable(void)
{
    link_regs[REG_PHY_IF] = 2;
    while ((link_regs[REG_PHY_IF] & 8) == 0)
        ;
}

void link_phy_disable(void)
{
    link_regs[REG_PHY_IF] &= ~2;
}

int link_phy_init(void)
{
    static u_int phy_reset_val = 0x40;

    link_phy_type = 2;
    link_regs[REG_RESET_CTRL] = phy_reset_val;
    if (phy_reset_val & 0x40) {
        DelayThread(400000);
        phy_reset_val &= ~0x40;
        link_regs[REG_RESET_CTRL] = phy_reset_val;
    }
    link_phy_enable();
    if (phy_wdog == NULL) {
        phy_wdog = wdCreate();
        if (phy_wdog == NULL) {
            link_err_print(1429, "wdCreate", 0);
            return -1;
        }
        {
            int t = sysClkRateGet() * 100;
            phy_wdog_ticks = t / 1000;
        }
    }
    return 0;
}

int link_phy_set_contender(int enable)
{
    static int phy_reg4_cache = -1;

    if (phy_reg4_cache == -1) {
        phy_reg4_cache = phy_read(4);
        if (phy_reg4_cache == -1) {
            phy_reg4_cache = 4;
        }
        phy_reg4_cache &= ~0x40;
        phy_write(5, link_phy_reg5);
    }
    if (enable) {
        phy_reg4_cache |= 0x80;
    } else {
        phy_reg4_cache &= ~0x80;
    }
    phy_write(4, phy_reg4_cache);
    if (enable) {
        taskDelay(1);
    }
    return phy_reg4_cache;
}

void link_phy_reset_pulse(void)
{
    link_regs[REG_PHY_IF] |= 1;
}

int link_phy_event_clear(void)
{
    int retry = 5;
    int phy_event;

    while ((phy_event = phy_read(5)) == -1) {
        if (--retry < 0)
            return -1;
        link_dprintf(".");
        taskDelay(10);
    }
    link_vprintf("link_phy_event_clear(0x%x)\n", phy_event);
    if (phy_event & 0x3c) {
        link_phy_set_contender(1);
        link_phy_set_contender(0);
    }
    return phy_event;
}

u_int link_reg_read(int offset)
{
    return link_regs[offset / 4];
}

void link_reg_write(int offset, u_int val)
{
    link_regs[offset / 4] = val;
}

void link_set_ack_mode(int mode)
{
    if (mode != 2) {
        link_dprintf("un supported ack mode for write\n");
    }
}

int link_get_ack_mode(void)
{
    return 2;
}

void link_set_retry_limit(int limit)
{
    if (limit >= 0) {
        taskLock();
        limit &= 0xf;
        link_retry_mode = 0;
        link_ctrl2_clear(0xf000);
        link_ctrl2_set(limit << 12);
        link_retry_limit = limit;
        taskUnlock();
    } else {
        link_dprintf("dual-phase retry mode not supported\n");
    }
}

void link_cycle_timer_enable(void)
{
    taskLock();
    link_ctrl2_set(0x00200000);
    taskUnlock();
}

void link_cycle_timer_disable(void)
{
    taskLock();
    link_ctrl2_clear(0x00200000);
    taskUnlock();
}

void link_cycle_master_disable(void)
{
    taskLock();
    link_ctrl2_clear(0x00400000);
    taskUnlock();
    link_vprintf("cycle master disabled\n");
}

int link_cycle_master_enable(void)
{
    if (link_is_root == 1) {
        int ret = -1;
        taskLock();
        link_regs[REG_INTR0] = 0x00200000;
        link_ctrl2_set(0x00400000);
        if (link_ctrl2_shadow & 0x00400000) {
            ret = 0;
        }
        taskUnlock();
        if (ret == 0) {
            link_vprintf("cycle master enabled\n");
        } else {
            link_dprintf("can not enable cycle master\n");
        }
        return ret;
    } else {
        link_vprintf("link_cycle_master_enable(): not root\n");
        link_cycle_master_disable();
        return -1;
    }
}

int link_check_cycle_master(void)
{
    u_int intr = link_regs[REG_INTR0];
    link_regs[REG_INTR0] = 0x00010000;
    if (link_regs[REG_CTRL2] & 0x00400000) {
        return 1;
    }
    if (intr & 0x00010000) {
        return -1;
    }
    return 0;
}

u_int link_get_cycle_time(void)
{
    volatile u_int t = link_regs[REG_CYCLE_TIME];
    if (t == link_regs[REG_CYCLE_TIME]) {
        link_regs[REG_CYCLE_TIME] = 0;
        t = link_regs[REG_CYCLE_TIME];
    }
    return t;
}

void link_set_cycle_time(u_int val)
{
    link_regs[REG_CYCLE_TIME] = val;
}

void link_set_bus_time(u_int val)
{
    link_cycle_hi = val >> 3;
}

u_int link_get_bus_time(void)
{
    return link_bus_time;
}

void link_set_priority_budget(int val)
{
    val &= 0x3f;
    taskLock();
    link_ctrl2_clear(0xfc0);
    link_ctrl2_set(val << 6);
    taskUnlock();
}

u_int link_get_priority_budget(void)
{
    return (link_regs[REG_CTRL2] >> 6) & 0x3f;
}

void link_arx_enable(void)
{
    taskLock();
    link_ctrl2_set(0x04000000);
    taskUnlock();
    link_vprintf("link_arx_enable(0x%08x)\n", link_regs[REG_CTRL2]);
}

void link_arx_disable(void)
{
    volatile u_int *pht = pht_regs[1];
    link_regs[REG_DMAR] = 0;
    pht[PHT_REG_14] = 0;
    pht[PHT_REG_18] = 0;
    pht[PHT_CTRL] = 0x00200000;
    taskLock();
    link_ctrl2_clear(0x04000000);
    taskUnlock();
    link_vprintf("link_arx_disable(0x%08x)\n", link_regs[REG_CTRL2]);
}

void link_atx_enable(void)
{
    taskLock();
    link_ctrl2_set(0x08000000);
    link_tx_disabled = 0;
    taskUnlock();
    link_vprintf("link_atx_enable(0x%08x)\n", link_regs[REG_CTRL2]);
}

void link_atx_disable(void)
{
    taskLock();
    link_ctrl2_clear(0x08000000);
    link_tx_disabled = 1;
    taskUnlock();
    link_vprintf("link_atx_disable(0x%08x)\n", link_regs[REG_CTRL2]);
}

void link_iso_tx_enable_stub(void) {}
int link_iso_tx_disable_stub(void) { return -1; }
void link_iso_rx_enable_stub(void) {}
void link_iso_rx_disable_stub(void) {}
void link_iso_ch_enable_stub(void) {}
void link_iso_ch_disable_stub(void) {}

void link_set_bus_id(int bus_id)
{
    bus_id &= 0x3ff;
    link_bus_id = bus_id;
    link_regs[REG_NODE_ID] = bus_id << 22;
    link_vprintf("link_set_bus_id: 0x%03x:%02x (0x%08x)\n",
                 link_bus_id, link_node_id, link_regs[REG_NODE_ID]);
}

void link_set_node_id(int node_id)
{
    if ((u_int)node_id >= 64) {
        link_dprintf("link_set_node_id: bad node-id (0x%x)\n", node_id);
    } else {
        link_node_id = node_id;
        link_dprintf("\tnode-id: 0x%03x:%02x\n", link_bus_id, node_id);
    }
}

void link_write_node_ids_reg(u_int *reg)
{
    link_set_bus_id(*reg >> 22);
    *reg = (*reg & 0xffc0ffff) | ((link_node_id & 0x3f) << 16);
}

typedef struct {
    u_int offset : 16;
    u_int node_id : 6;
    u_int bus_id : 10;
} NodeIdBits;

void link_read_node_ids_reg(u_int *reg)
{
    NodeIdBits *n = (NodeIdBits *)reg;
    n->bus_id = link_bus_id;
    n->node_id = link_node_id;
}

void link_wait_id_valid(void)
{
    while ((link_regs[REG_NODE_ID] & 1) == 0) {
        phy_read(0);
    }
    link_is_root = (link_regs[REG_PHY_IF] >> 19) & 1;
}

int link_update_node_id(int notify)
{
    while ((link_regs[REG_NODE_ID] & 1) == 0) {
        phy_read(0);
    }
    link_is_root = (link_regs[REG_CTRL2] >> 19) & 1;
    link_node_id = (link_regs[REG_NODE_ID] >> 16) & 0x3f;
    link_dprintf("\tNODE-ID: 0x%03x:%02x\n",
                 link_regs[REG_NODE_ID] >> 22,
                 (link_regs[REG_NODE_ID] >> 16) & 0x3f);
    if (notify) {
        phy_print_status();
    }
    return 0;
}

void link_fifo_reset_stub(void) {}
int link_fifo_status_stub_1(void) { return 0; }
int link_fifo_status_stub_2(void) { return 0; }
void link_set_fifo_config(void) {}

int link_pht_acquire(int ch)
{
    int old = intLock();
    int ret;
    if (link_pht_busy[ch] == 0) {
        link_pht_busy[ch] = 1;
        ret = 0;
    } else {
        ret = -1;
    }
    intUnlock(old);
    return ret;
}

void link_pht_release(int ch)
{
    link_pht_busy[ch] = 0;
}

void link_pht_stop(int ch)
{
    volatile u_int *pht = pht_regs[ch];
    pht[PHT_REG_14] = 0;
    pht[PHT_REG_18] = 0;
    pht[PHT_CTRL] = 0x00200000;
}

void link_pht_start_rx(int ch)
{
    volatile u_int *pht = pht_regs[ch];
    if (pht[PHT_CTRL] & 0x400) {
        pht[PHT_CTRL] = 0x00200000;
        pht[PHT_FIFO_SIZE] = 0x8000;
    }
    pht[PHT_REG_14] = 0xffffffff;
    pht[PHT_REG_18] = 0xffffffff;
    pht[PHT_CTRL] = 0x02401000;
    link_regs[REG_DMAR] = 0xffffffff;
}

int link_set_max_tx_size(int size)
{
    int prev = link_max_tx_size;
    if ((u_int)size > 512) {
        return -1006;
    }
    if ((u_int)size > 112) {
        if (link_pht0_max < 0) {
            int ret = link_pht_acquire(0);
            if (ret != -1) {
                link_pht0_max = size;
            } else {
                link_pht0_max = ret;
                return -1003;
            }
        } else {
            link_pht0_max = size;
        }
    } else {
        if (link_pht0_max >= 0) {
            link_pht_release(0);
        }
        link_pht0_max = -1;
    }
    if (size == 0) {
        size = 112;
    }
    link_max_tx_size = size;
    return prev;
}

int link_set_max_rx_size(int size)
{
    int prev = link_max_rx_size;
    if ((u_int)size > 2048) {
        return -1006;
    }
    if (size > link_arx_fifo_max) {
        if (link_pht1_max >= 0) {
            link_pht1_max = size;
        } else {
            int ret = link_pht_acquire(1);
            if (ret != -1) {
                link_pht1_max = size;
                link_pht_start_rx(1);
            } else {
                link_pht1_max = ret;
                return -1003;
            }
        }
    } else {
        if (link_pht1_max >= 0) {
            link_pht_stop(1);
            link_pht_release(1);
        }
        link_pht1_max = -1;
    }
    if (size == 0) {
        size = link_arx_fifo_max;
    }
    link_max_rx_size = size;
    return prev;
}

int link_get_max_tx_size(void)
{
    return link_max_tx_size;
}

int link_get_max_rx_size(void)
{
    return link_max_rx_size;
}

void link_arf_clear(void)
{
    link_regs[REG_ARF_CLEAR] = 0;
}

void link_pht_rx_clear(int ch)
{
    pht_regs[ch][PHT_FIFO_SIZE] = 0x80000000;
}

int link_atf_kick(int gen, u_int last_word)
{
    int old = intLock();
    if (gen == link_generation && (link_regs[REG_INTR0] & 0x20000000) == 0) {
        link_regs[REG_INTR1] = 2;
        link_regs[REG_ATF_LAST] = last_word;
        if ((link_regs[REG_INTR0] & 0x20000000) == 0) {
            intUnlock(old);
            return 0;
        }
        link_ctrl2_set(0x02000000);
    }
    link_regs[REG_ATF_CLEAR] = 0;
    intUnlock(old);
    return -1;
}

int link_send_async_packet(PacketBuf *pb)
{
    int quads = (pb->length + 3) >> 2;
    u_int *p = pb->buf;
    int hdr = quads < 5 ? quads : 4;
    u_int last;

    quads -= hdr;
    p += hdr;
    link_regs[REG_ATF_CLEAR] = 0;

    switch (hdr) {
    case 4:
        link_regs[REG_ATF] = p[-4];
    case 3:
        link_regs[REG_ATF] = p[-3];
    case 2:
        link_regs[REG_ATF] = p[-2];
    case 1:
        if (quads == 0) {
            last = p[-1];
        } else {
            int i;
            link_regs[REG_ATF] = p[-1];
            for (i = quads - 2; i >= 0; i--) {
                u_int w = *p++;
                link_regs[REG_ATF] = BSWAP32(w);
            }
            {
                u_int w = *p;
                last = BSWAP32(w);
            }
        }
        break;
    case 0:
        assert_fail("FALSE", "LinkLk.c", 2066);
        break;
    }
    return link_atf_kick(pb->generation, last);
}

int link_send_stream_packet(PacketBuf *pb)
{
    u_int *p = pb->buf;
    int quads = (pb->length + 3) / 4;
    u_int last;

    link_regs[REG_ATF_CLEAR] = 0;
    last = *p;
    if (quads >= 2) {
        int i;
        link_regs[REG_ATF] = last;
        p++;
        for (i = 2; i < quads; i++) {
            u_int w = *p++;
            link_regs[REG_ATF] = BSWAP32(w);
        }
        {
            u_int w = *p;
            last = BSWAP32(w);
        }
    }
    return link_atf_kick(pb->generation, last);
}

int link_pht_kick_cmd(volatile u_int *pht, int gen, u_int ctrl_val)
{
    int old = intLock();
    if (gen == link_generation && (link_regs[REG_INTR0] & 0x20000000) == 0) {
        pht[PHT_CTRL] = ctrl_val;
        if ((link_regs[REG_INTR0] & 0x20000000) == 0) {
            intUnlock(old);
            return 0;
        }
        if ((pht[PHT_CTRL] & 0x200) == 0) {
            link_ctrl2_set(0x02000000);
            pht[PHT_CTRL] = 0x00200000;
        }
    }
    intUnlock(old);
    return -1;
}

int link_pht_kick_dtf(volatile u_int *pht, int gen, u_int last_word)
{
    int old = intLock();
    if (gen == link_generation && (pht[PHT_CTRL] & 0x200) == 0) {
        pht[PHT_DTF] = last_word;
        intUnlock(old);
        return 0;
    }
    pht[PHT_FIFO_SIZE] = 0x8000;
    intUnlock(old);
    return -1;
}

int link_pht1_send_packet(PacketBuf *pb)
{
    volatile u_int saved_ctrl = 0;
    u_int *p = pb->buf;
    int quads = (pb->length + 3) >> 2;
    volatile u_int *pht = pht_regs[1];
    u_int last;
    int hdr;
    int ret;

    {
        int tret = semTake(pht_mutex_sem[1], -1);
        if (tret == -1) {
            link_err_print(2307, "semTake", 0);
            pb->status = tret;
            return -1;
        }
    }

    saved_ctrl = pht[PHT_CTRL];
    if ((saved_ctrl & 0x1000) == 0) {
        pht[PHT_CTRL] = 0x00200000;
        link_regs[REG_DMAR] = 0;
        pht[PHT_CTRL] = 0x02401000;
    }
    pht[PHT_FIFO_SIZE] = 0x8000;

    hdr = quads < 5 ? quads : 4;
    quads -= hdr;
    p += hdr;

    switch (hdr) {
    case 4:
        pht[PHT_DTF] = p[-4];
    case 3:
        pht[PHT_DTF] = p[-3];
    case 2:
        pht[PHT_DTF] = p[-2];
    case 1:
        if (quads == 0) {
            last = p[-1];
        } else {
            int i;
            pht[PHT_DTF] = p[-1];
            for (i = quads - 2; i >= 0; i--) {
                u_int w = *p++;
                pht[PHT_DTF] = BSWAP32(w);
            }
            {
                u_int w = *p;
                last = BSWAP32(w);
            }
        }
        break;
    case 0:
        assert_fail("FALSE", "LinkLk.c", 2340);
        break;
    }

    ret = link_pht_kick_dtf(pht, pb->generation, last);
    if (ret == 0) {
        pb->ack = 1;
    } else {
        pb->status = -1021;
    }

    if (saved_ctrl != 0) {
        pht[PHT_CTRL] = saved_ctrl;
    }

    {
        int sret = semGive(pht_mutex_sem[1]);
        if (sret == -1) {
            link_err_print(2354, "semTake", 0);
            pb->status = sret;
            ret = -1;
        }
    }
    return ret;
}

int link_send_packet(PacketBuf *pb)
{
    u_int *hdr = pb->buf;
    u_short dlen;
    if ((hdr[0] & 0xf0) != 0x70 || (dlen = ((u_short *)hdr)[7]) <= 112) {
        return tr_send_async_hw(pb);
    }
    if (link_pht1_max < 0 || dlen > link_pht1_max) {
        ((u_short *)hdr)[7] = 0;
        pb->buf[1] = (pb->buf[1] & 0xffff0fff) | 0x6000;
        tr_send_async_hw(pb);
        pb->status = -1007;
        return -1;
    }
    return link_pht1_send_packet(pb);
}

u_int link_data_16b48 = 0x00ffffff;

/* Forward declarations */
int link_read_selfid(int avail);

void link_intr(void *arg)
{
    static int bus_reset_pending = 0;
    u_int event = 0;

intr_loop:
    {
        volatile u_int *r = link_regs;
        u_int i0 = r[REG_INTR0];
        u_int m0 = r[REG_INTR0_MASK];
        u_int i1 = r[REG_INTR1];
        u_int m1 = r[REG_INTR1_MASK];
        u_int cyc = r[REG_CYCLE_TIME];
        u_int intr0 = i0 & m0;
        u_int intr1 = i1 & m1;

        if (intr0 == 0 && intr1 == 0) {
            if (event != 0) {
                link_post_event(event);
            }
            return;
        }

        link_regs[REG_INTR0] = intr0;
        link_regs[REG_INTR1] = intr1;

        if (cyc == link_regs[REG_CYCLE_TIME]) {
            link_regs[REG_CYCLE_TIME] = 0;
            cyc = link_regs[REG_CYCLE_TIME];
        }

        if (intr0 & 0x20000000) {
            bus_reset_pending = 1;
            if (++link_generation < 0) {
                link_generation = 1;
            }
            link_rx_generation = link_generation;
            event |= 2;
        }

        if (bus_reset_pending && (link_regs[REG_NODE_ID] & 1)) {
            event |= 4;
            if (link_pht1_max >= 0) {
                link_pht_start_rx(1);
            }
        }

        if (intr0 & 0x40000000) {
            int val = link_regs[REG_PHY_ACCESS];
            phy_read_val = val | 0x80000000;
            if (((val >> 8) & 0xf) == 0) {
                val &= 0xff;
                link_set_node_id((u_int)val >> 2);
                link_is_root = ((u_int)val >> 1) & 1;
            }
        }

        if (intr0 & 0x08000000) {
            event |= 0x10;
        }

        if (intr0 & 0x04000001) {
            int n0 = (pht_regs[0][PHT_FIFO_SIZE] >> 16) & 0x1fff;
            int n1 = (pht_regs[1][PHT_FIFO_SIZE] >> 16) & 0x1fff;

            if (n0 != 0) {
                u_int c0 = pht_regs[0][PHT_CTRL];
                if (bus_reset_pending || (c0 & 0x600) || (c0 & 0x00030000) == 0) {
                    if (link_read_selfid(n0) > 0) {
                        event |= 8;
                    }
                    bus_reset_pending = 0;
                    n0 = (pht_regs[0][PHT_FIFO_SIZE] >> 16) & 0x1fff;
                }
                if (n0 != 0 && pht_intr_sem[0] != NULL) {
                    if (semGive(pht_intr_sem[0]) == -1) {
                        link_dprintf("at %d: semGive(PhtIntr0:%08x): 0x%x\n",
                                     2517, pht_intr_sem[0], errnoGet(), 0, 0, 0);
                    }
                }
            }
            if (n1 != 0 && pht_intr_sem[1] != NULL) {
                if (semGive(pht_intr_sem[1]) == -1) {
                    link_dprintf("at %d: semGive(PhtIntr1:%08x): 0x%x\n",
                                 2522, pht_intr_sem[1], errnoGet(), 0, 0, 0);
                }
            }
            if (n0 != 0 || n1 != 0) {
                intr0 &= ~0x00400000;
                if (linkRxIntrSem != NULL) {
                    if (semGive(linkRxIntrSem) == -1) {
                        link_dprintf("at %d: semGive(linkRxIntrSem): 0x%x\n",
                                     2530, errnoGet(), 0, 0, 0, 0);
                    }
                }
            }
        }

        if (intr0 & 0x00400000) {
            if (linkRxIntrSem != NULL) {
                if (semGive(linkRxIntrSem) == -1) {
                    link_dprintf("at %d: semGive(linkRxIntrSem): 0x%x\n",
                                 2552, errnoGet(), 0, 0, 0, 0);
                }
            }
        }

        if (intr0 & 0x40) {
            link_ctrl2_set(0x02000000);
        }

        if (intr1 & 2) {
            if (linkTxIntrSem != NULL) {
                if (semGive(linkTxIntrSem) == -1) {
                    link_dprintf("at %d: semGive(linkTxIntrSem:%08x): 0x%x\n",
                                 2580, linkTxIntrSem, errnoGet(), 0, 0, 0);
                }
            }
        }

        if (intr0 & 0x200) {
            volatile u_int *pht0 = pht_regs[0];
            if ((pht0[PHT_CTRL] & 0x00030000) && (pht0[PHT_LENGTH] & 0xffff) == 0) {
                if (pht_intr_sem[0] != NULL) {
                    if (semGive(pht_intr_sem[0]) == -1) {
                        link_dprintf("at %d: semGive(linkPhtIntrSem1:%08x): 0x%x\n",
                                     2596, pht_intr_sem[0], errnoGet(), 0, 0, 0);
                    }
                }
            }
        }

        if (intr0 & 0xd00) {
            if (pht_regs[0][PHT_CTRL] & 0x00030400) {
                if (pht_intr_sem[0] != NULL) {
                    if (semGive(pht_intr_sem[0]) == -1) {
                        link_dprintf("at %d: semGive(linkPhtIntrSem:%08x): 0x%x\n",
                                     2612, pht_intr_sem[0], errnoGet(), 0, 0, 0);
                    }
                }
            }
        }

        if (intr0 & 0x00100000) {
            u_int sec = cyc >> 25;
            link_cycle_sec &= ~0x7f;
            if (sec == 0) {
                link_cycle_sec += 128;
                link_cycle_hi++;
                link_bus_time = link_cycle_hi << 7;
            } else {
                link_cycle_sec += sec;
                link_bus_time = (link_cycle_hi << 7) | sec;
            }
        }

        if (intr0 & 0x02000000) {
            event |= 0x1000;
        }
        goto intr_loop;
    }
}

int link_init_defaults(void)
{
    link_ack_mode = 2;
    link_retry_mode = 0;
    return link_hw_init();
}

void link_shutdown(void)
{
    link_disable();
    link_phy_event_clear();
    link_phy_disable();
    link_intr_disable();
    intrDisable(0);
    if (phy_wdog != NULL) {
        if (wdDelete(phy_wdog) == -1) {
            link_err_print(2700, "wdDelete", (u_int)phy_wdog);
        }
        phy_wdog = NULL;
    }
}

int link_init(void)
{
    link_initialized = 0;
    link_vprintf("link chip revision: %d\n", link_chip_rev);
    link_ack_mode = 2;
    link_retry_mode = 0;
    if (link_init_console_info() == -1) {
        return -1;
    }
    link_intr_disable();
    if (link_phy_init() == -1) {
        return -1;
    }
    if (link_hw_init() == -1) {
        return -1;
    }
    link_intr_connect();
    link_intr_enable();
    link_cycle_timer_enable();
    link_phy_set_contender(0);
    link_update_node_id(1);
    csr_set_max_rec(112);
    exception_intr_enable();
    arx_intr_enable();
    atx_intr_enable();
    link_initialized = 1;
    return 0;
}

int link_pht1_flush_rx(int len)
{
    int aligned = (len + 3) & ~3;
    int avail = (pht_regs[1][PHT_FIFO_SIZE] >> 16) & 0x1fff;

    if (avail >= aligned) {
        while (aligned > 0) {
            (void)pht_regs[1][PHT_DRF];
            aligned -= 4;
        }
    } else {
        pht_regs[1][PHT_DRF] = 0x40000000;
    }
    return (pht_regs[1][PHT_FIFO_SIZE] >> 16) & 0x1fff;
}

int link_read_selfid(int avail)
{
    u_int *dst = NULL;
    int count = 0;
    int last_phy = -1;

    link_selfid_nodes = 0;
    link_selfid_quads = 0;
    link_selfid_gen = link_generation;

    do {
        while (avail > 0) {
            u_int w = *(volatile u_int *)0xbf8084c8;
            avail -= 4;
            if (w == 0xe1) {
                dst = link_selfid_buf;
                count = 0;
            } else if (dst != NULL) {
                if ((w >> 30) == 2) {
                    last_phy = (w >> 24) & 0x3f;
                    *dst++ = w;
                    count++;
                } else if (w == 1) {
                    link_selfid_quads = count;
                    link_selfid_nodes = last_phy + 1;
                    dst = NULL;
                    break;
                } else {
                    count = 0;
                    dst = NULL;
                }
            }
        }
        avail = (*(volatile u_int *)0xbf8084c0 >> 16) & 0x1fff;
    } while (avail > 0);

    return link_selfid_quads;
}

void link_selfid_post_stub(void) {}

PacketBuf *link_recv_selfid_packet(int len)
{
    return NULL;
}

PacketBuf *link_recv_packet(void)
{
    union {
        u_int w[4];
        u_short h[8];
        u_char b[16];
    } hdr0;
    volatile u_int *fifo;
    u_int avail;
    int ack_mode;
    PacketBuf *pb;
    int hdr_len;
    int payload_len;
    u_int *dst;
    u_int ts;

    (void)link_regs[REG_CYCLE_TIME];

    avail = (pht_regs[0][PHT_FIFO_SIZE] >> 16) & 0x1fff;
    if (avail != 0 && ((pht_regs[0][PHT_CTRL] & 0x600) != 0 || (pht_regs[0][PHT_CTRL] & 0x00070000) == 0)) {
        fifo = &pht_regs[0][PHT_DRF];
        ack_mode = 1;
    } else {
        avail = (pht_regs[1][PHT_FIFO_SIZE] >> 16) & 0x1fff;
        if (avail != 0) {
            fifo = &pht_regs[1][PHT_DRF];
            ack_mode = 1;
        } else {
            avail = link_regs[REG_ARF_SIZE];
            fifo = &link_regs[REG_ARF];
            if (avail == 0) {
                return NULL;
            }
            avail <<= 2;
            ack_mode = 2;
        }
    }

    avail -= 4;
    hdr0.w[0] = *fifo;
    if (hdr0.w[0] == 0xe1) {
        if (++link_rx_generation < 0) {
            link_rx_generation = 1;
        }
        pb = link_recv_selfid_packet(avail);
        if (pb == NULL) {
            goto ret_pb;
        }
        goto set_gen;
    }

    switch ((hdr0.w[0] >> 4) & 0xf) {
    case 2:
        ack_mode = 1;
    case 4:
        if (avail < 12) {
            hdr_len = -1;
            break;
        }
        pb = alloc_blk(12, -1);
        pb->buf[0] = hdr0.w[0];
        pb->buf[1] = *fifo;
        pb->buf[2] = *fifo;
        hdr_len = 12;
        dst = (u_int *)((char *)pb->buf + hdr_len);
        payload_len = 0;
        break;
    case 6:
        ack_mode = 1;
    case 0:
    case 5:
        if (avail < 16) {
            hdr_len = -1;
            break;
        }
        pb = alloc_blk(16, -1);
        pb->buf[0] = hdr0.w[0];
        pb->buf[1] = *fifo;
        pb->buf[2] = *fifo;
        pb->buf[3] = *fifo;
        hdr_len = 16;
        dst = (u_int *)((char *)pb->buf + hdr_len);
        payload_len = 0;
        break;
    case 7:
    case 11:
        ack_mode = 1;
    case 1:
    case 9:
        if (avail < 16) {
            hdr_len = -1;
            break;
        }
        pb = alloc_blk(2068, -1);
        pb->buf[0] = hdr0.w[0];
        pb->buf[1] = *fifo;
        pb->buf[2] = *fifo;
        pb->buf[3] = *fifo;
        payload_len = (((u_short *)pb->buf)[7] + 3) & ~3;
        hdr_len = 16;
        if ((u_int)payload_len > 2048) {
            assert_fail("payload <= NOTRAILER_BUFF_SIZE - I3E1394_HSIZE_REQ_WB", "LinkLk.c", 3091);
        }
        if (avail - 16 < (u_int)payload_len) {
            payload_len = -1;
            break;
        }
        dst = pb->buf + 4;
        break;
    case 10:
        ack_mode = 0;
        if (avail < 4) {
            hdr_len = -1;
            break;
        }
        pb = alloc_blk(2068, -1);
        pb->buf[0] = hdr0.w[0];
        payload_len = (hdr0.h[1] + 3) & ~3;
        hdr_len = 4;
        if ((u_int)payload_len > 2060) {
            assert_fail("payload <= NOTRAILER_BUFF_SIZE - I3E1394_HSIZE_STR_DB", "LinkLk.c", 3110);
        }
        if (avail - 4 < (u_int)payload_len) {
            payload_len = -1;
            break;
        }
        dst = pb->buf + 1;
        break;
    default:
        if (hdr0.w[0] == 0xe0) {
            union {
                u_int raw;
                struct {
                    u_int res : 16;
                    u_int gap : 6;
                    u_int t : 1;
                    u_int r : 1;
                    u_int root : 6;
                    u_int type : 2;
                } f;
            } pkt;
            pkt.raw = *fifo;
            if ((pkt.raw & 0xc040ffff) == 0x00400000) {
                link_root_hold_node = pkt.f.gap;
            }
            link_vprintf("PHY-PACKET(0x%08x)\n", pkt.raw);
            pb = NULL;
            goto ret_pb;
        }
        if (fifo == &pht_regs[0][PHT_DRF]) {
            link_pht_rx_clear(0);
        } else if (fifo == &pht_regs[1][PHT_DRF]) {
            link_pht_rx_clear(1);
        } else {
            link_arf_clear();
        }
        link_dprintf("Unknown tCode(0x%08x), packet flushed\n", hdr0.b[0] >> 4);
        link_post_event(0x00080000);
        return NULL;
    }

    if (hdr_len < 0) {
        link_dprintf("partial packet flushed\n");
        return NULL;
    }

    avail -= hdr_len;
    if (payload_len < 0) {
        while ((int)avail > 0) {
            volatile u_int dummy;
            dummy = *fifo;
            avail -= 4;
        }
        link_dprintf("partial payload flushed\n");
        *dst = 0xffffffff;
        pb->speed = 0;
        pb->ack = -1;
        pb->trailer = 0;
        pb->length = hdr_len;
    } else {
        if (payload_len > 0) {
            int i = (u_int)payload_len >> 2;
            while (--i >= 0) {
                u_int w = *fifo;
                *dst++ = BSWAP32(w);
            }
        }
        {
            u_int tr = (*fifo & 0x00070000) | ack_mode;
            *dst = tr;
            pb->speed = tr >> 16;
            pb->ack = ack_mode;
            pb->trailer = ts;
            pb->length = hdr_len + payload_len;
        }
    }

set_gen:
    pb->generation = link_rx_generation;
ret_pb:
    return pb;
}

void link_set_split_timeout(int retry, int sec, int cyc)
{
    if (sec > 0 || cyc > 0) {
        retry = -1;
        timeout_sec_delta = sec;
        timeout_cyc_delta = cyc;
    }
    link_set_retry_limit(retry);
}

void link_timeout_start(void)
{
    u_int ct = link_regs[REG_CYCLE_TIME];
    u_int sec = link_cycle_sec;
    u_int hw_sec = ct >> 25;
    int cyc;

    ct >>= 12;
    cyc = ct & 0x1fff;

    if ((sec & 0x7f) != hw_sec) {
        sec &= ~0x7f;
        if (hw_sec == 0) {
            sec += 128;
        } else {
            sec += hw_sec;
        }
    }
    cyc += timeout_cyc_delta;
    timeout_end_cyc = cyc;
    if (cyc >= 8000) {
        sec++;
        timeout_end_cyc = cyc % 8000;
    }
    timeout_end_sec = sec + timeout_sec_delta;
}

int link_timeout_check(void)
{
    u_int ct = link_regs[REG_CYCLE_TIME];
    u_int sec = link_cycle_sec;
    u_int hw_sec = ct >> 25;
    int cyc = (ct >> 12) & 0x1fff;

    if ((sec & 0x7f) != hw_sec) {
        sec &= ~0x7f;
        if (hw_sec == 0) {
            sec += 128;
        } else {
            sec += hw_sec;
        }
    }
    if (sec == timeout_end_sec) {
        if (cyc >= timeout_end_cyc)
            return -1;
    } else if (sec > timeout_end_sec) {
        return -1;
    }
    link_vprintf("{%d:%d}", sec, cyc);
    return 1;
}

u_int link_get_intr0(void)
{
    return link_regs[REG_INTR0];
}

u_int link_get_intr0_dup(void)
{
    return link_regs[REG_INTR0];
}

u_int link_get_cycle_bit4(void)
{
    return link_regs[REG_CYCLE_TIME] & 0x10;
}

int link_get_tx_ack(void)
{
    int ack;
    u_int intr = link_regs[REG_INTR0];
    link_regs[REG_INTR0] = 0x4000;
    if (intr & 0x4000) {
        ack = link_regs[REG_ACK_STATUS] >> 28;
        if (ack >= 7) {
            link_dprintf("<%c>", link_ack_chr[ack]);
        } else {
            link_vprintf("<%c>", link_ack_chr[ack]);
        }
    } else if (intr & 0x2000) {
        link_vprintf("L");
        ack = -1;
    }
    return ack;
}

u_int link_loopback_trailer(PacketBuf *src, PacketBuf *dst)
{
    u_short *buf = (u_short *)src->buf;
    int quads = (src->length + 3) / 4;
    dst->buf[quads] = BSWAP32(((buf[1] & 7) << 16) | src->ack);
    dst->trailer = (src->ack << 16) | (buf[1] & 7);
    dst->speed = buf[1] & 7;
    buf = (u_short *)dst->buf;
    buf[1] = buf[3];
    return link_regs[REG_CYCLE_TIME];
}

int link_pht_wait_tx_fifo(volatile u_int *pht, int max_used)
{
    int used;
    do {
        RotateThreadReadyQueue(0);
        if (pht[PHT_CTRL] & 0x600) {
            return -1;
        }
        used = pht[PHT_FIFO_SIZE] & 0x1fff;
    } while (used > max_used);
    return used;
}

int link_iov_skip(LinkIov *rem, int skip, int iovcnt, LinkIov *iov)
{
    int cur_len = 0;
    char *cur_ptr;
    LinkIov *orig_iov = iov;
    int orig_cnt = iovcnt;

    while (iovcnt > 0) {
        int n;
        if (cur_len == 0) {
            iovcnt--;
            cur_ptr = (char *)iov->ptr;
            cur_len = iov->len;
            iov++;
        }
        n = (skip < cur_len) ? skip : cur_len;
        skip -= n;
        cur_len -= n;
        cur_ptr += n;
        if (skip == 0) {
            rem->ptr = cur_ptr;
            rem->len = cur_len;
            return orig_iov - iov;
        }
    }
    return orig_cnt;
}

int link_pht_write_iov(volatile u_int *pht, int total_len, int iovcnt, LinkIov *iov, int skip)
{
    LinkIov rem;
    int cur_len = 0;
    u_int *cur_ptr;
    int avail;

    if (skip > 0) {
        int n = link_iov_skip(&rem, skip, iovcnt, iov);
        iovcnt -= n;
        iov += n;
        cur_ptr = (u_int *)rem.ptr;
        cur_len = rem.len;
    }

    while (iovcnt > 0) {
        int chunk;
        if (total_len <= 0) {
            break;
        }
        if (cur_len <= 0) {
            iovcnt--;
            cur_ptr = (u_int *)iov->ptr;
            cur_len = iov->len;
            iov++;
        }
        if ((u_int)total_len < 4) {
            u_int w;
            int bits = total_len * 8;
            if (link_pht_wait_tx_fifo(pht, 504) < 0) {
                return -1;
            }
            w = *cur_ptr;
            pht[PHT_DTF] = BSWAP32(w) & ~(0xffffffffU >> bits);
            return 0;
        }
        chunk = cur_len;
        if (total_len < chunk) {
            chunk = total_len;
        }
        total_len -= chunk;
        cur_len -= chunk;
        avail = 512 - (pht[PHT_FIFO_SIZE] & 0x1fff);
        while (avail < chunk) {
            chunk -= avail;
            while (avail > 0) {
                u_int w = *cur_ptr++;
                avail -= 4;
                pht[PHT_DTF] = BSWAP32(w);
            }
            if (link_pht_wait_tx_fifo(pht, 256) < 0) {
                return -1;
            }
            avail = 256;
        }
        while (chunk > 0) {
            u_int w = *cur_ptr++;
            chunk -= 4;
            pht[PHT_DTF] = BSWAP32(w);
        }
    }

    if (total_len > 0) {
        avail = 512 - (pht[PHT_FIFO_SIZE] & 0x1fff);
        while (avail < total_len) {
            total_len -= avail;
            while (avail > 0) {
                pht[PHT_DTF] = 0;
                avail -= 4;
            }
            if (link_pht_wait_tx_fifo(pht, 256) < 0) {
                return -1;
            }
            avail = 256;
        }
        while (total_len > 0) {
            pht[PHT_DTF] = 0;
            total_len -= 4;
        }
    }
}

/* Forward declarations */
int pb_get_speed(PacketBuf *pb);
void pb_set_speed(PacketBuf *pb, int speed);

int link_pht_write(int node_id, u_int addr_hi, u_int addr_lo, u_int *len_inout,
                   u_int max_pkt, int iovcnt, LinkIov *iov, int speed,
                   u_int *rcode_out, int gen)
{
    u_int rem = *len_inout;
    volatile u_int *pht = pht_regs[0];
    u_int ctrl_val;
    int ret;
    u_int rcode, ack;

    *len_inout = 0;
    if (link_pht0_max < 0) {
        return -1005;
    }

    if (max_pkt == 0) {
        max_pkt = rem;
        if (rem > (u_int)link_max_tx_size) {
            return -1006;
        }
    } else {
        if (max_pkt > (u_int)link_max_tx_size) {
            return -1006;
        }
    }

    if (rem > 0xffff) {
        return -1006;
    }

    if (addr_lo + rem < addr_lo) {
        rem = ((0U - addr_lo) / max_pkt) * max_pkt;
        if (rem == 0) {
            return -1006;
        }
    } else if (rem == 0) {
        max_pkt = 0;
        rem = 1;
        ctrl_val = 0x00110000;
        goto take_sem_w;
    }
    ctrl_val = 0x00018000;
take_sem_w:

    if (semTake(pht_mutex_sem[0], -1) == -1) {
        link_err_print(3593, "semTake", (u_int)pht_mutex_sem[0]);
        return -1;
    }

next_broadcast:
    pht[PHT_CTRL] = 0x00200000;
    pht[PHT_MODE] = 0;
    pht[PHT_LENGTH] = rem;
    if ((node_id & 0x3f) == 63) {
        pht[PHT_SPLIT_TO] = 0;
    } else {
        pht[PHT_SPLIT_TO] = link_split_timeout;
    }
    speed = (speed << 1) & 7;
    max_pkt &= 0xffff;
    pht[PHT_DEST_HI] = (node_id << 16) | (addr_hi & 0xffff);
    pht[PHT_DEST_LO] = addr_lo;
    pht[PHT_PKT_CTRL] = (speed << 16) | 0x01f80000 | max_pkt;
    pht[PHT_FIFO_SIZE] = 0x8000;

    if (link_pht_kick_cmd(pht, gen, ctrl_val) == -1) {
        ret = -1021;
        goto done;
    }

    if (max_pkt != 0) {
        ret = link_pht_write_iov(pht, rem, iovcnt, iov, *len_inout);
    } else {
        ret = 0;
    }

wait_loop:
    {
        u_int st;
        u_int left;
        if (ret == 0) {
            if (semTake(pht_intr_sem[0], -1) == -1) {
                link_err_print(3651, "semTake", (u_int)pht_intr_sem[0]);
                ret = -1;
                pht[PHT_CTRL] = 0x00200000;
                pht[PHT_MODE] = 0;
                goto done;
            }
        }
        st = pht[PHT_CTRL];
        rcode = st & 0xf;
        ack = (st >> 4) & 0xf;
        if (max_pkt != 0) {
            left = pht[PHT_LENGTH] & 0xffff;
            *len_inout += rem - left;
        } else {
            left = pht[PHT_LENGTH] & 0xffff;
        }
        rem = left;
        if (st & 0x400) {
            if (st & 0x200) {
                ret = -1021;
            } else {
                switch (ack) {
                case 2:
                    if (rcode == 15) {
                        ret = -1024;
                    } else {
                        *rcode_out = rcode;
                        ret = 0;
                    }
                    break;
                case 4:
                case 5:
                case 6:
                    ret = -1026;
                    break;
                case 13:
                    *rcode_out = 5;
                    ret = 0;
                    break;
                case 14:
                    *rcode_out = 6;
                    ret = 0;
                    break;
                case 12:
                    *rcode_out = 4;
                    ret = 0;
                    break;
                case 15:
                    if ((node_id & 0x3f) == 63) {
                        if (max_pkt != 0) {
                            rem -= max_pkt;
                            *len_inout += max_pkt;
                            if (rem != 0) {
                                addr_lo += max_pkt;
                                goto next_broadcast;
                            }
                        }
                        *rcode_out = 0;
                        ret = 0;
                    } else {
                        ret = -1025;
                    }
                    break;
                default:
                    ret = -1025;
                    break;
                }
            }
            pht[PHT_CTRL] = 0x00200000;
            goto done;
        }
    }
    if (rem != 0) {
        goto wait_loop;
    }

    if (ack == 2) {
        *rcode_out = rcode;
    } else {
        *rcode_out = 0;
    }
    ret = 0;

done:
    if (semGive(pht_mutex_sem[0]) == -1) {
        link_err_print(3770, "semTake", (u_int)pht_mutex_sem[0]);
        return -1;
    }
    return ret;
}

int link_pht_wait_rx_fifo(volatile u_int *pht, int need)
{
    int avail = (pht[PHT_FIFO_SIZE] >> 16) & 0x1fff;
    while (avail < need) {
        if (semTake(pht_intr_sem[0], -1) == -1) {
            link_err_print(3786, "semTake", (u_int)pht_intr_sem[0]);
            pht[PHT_CTRL] = 0x00200000;
            pht[PHT_MODE] = 0;
            return -1;
        }
        if (pht[PHT_CTRL] & 0x600) {
            return 0;
        }
        avail = (pht[PHT_FIFO_SIZE] >> 16) & 0x1fff;
    }
    return avail;
}

int link_pht_read_iov(volatile u_int *pht, int total_len, int iovcnt, LinkIov *iov)
{
    int avail = 0;
    int cur_len = 0;
    int total_read = 0;
    u_int *cur_ptr;

    while (iovcnt > 0) {
        int chunk;
        if (total_len <= 0) {
            return total_read;
        }
        if (cur_len <= 0) {
            iovcnt--;
            cur_ptr = (u_int *)iov->ptr;
            cur_len = iov->len;
            iov++;
        }
        chunk = cur_len;
        if (total_len < chunk) {
            chunk = total_len;
        }
        if (avail < chunk) {
            avail = link_pht_wait_rx_fifo(pht, chunk);
            if (avail < 0) {
                return -1;
            }
            if (avail == 0) {
                return total_read;
            }
        }
        if ((u_int)total_len < 4) {
            u_int w = pht[PHT_DRF];
            u_char *p = (u_char *)cur_ptr + 4;
            w = BSWAP32(w);
            switch (total_len) {
            case 3:
                p[-3] = w;
                w >>= 8;
            case 2:
                p[-2] = w;
                w >>= 8;
            case 1:
                p[-1] = w;
                break;
            }
            return total_read + total_len;
        }
        total_len -= chunk;
        cur_len -= chunk;
        total_read += chunk;
        while (chunk > 0) {
            u_int w = pht[PHT_DRF];
            chunk -= 4;
#ifdef VERSION_JP
            *cur_ptr++ = w;
#else
            *cur_ptr++ = BSWAP32(w);
#endif
        }
    }

    if (total_len > 0) {
        goto drain_wait;
        do {
            total_len -= avail;
            while (avail > 0) {
                (void)pht[PHT_DRF];
                avail -= 4;
            }
        drain_wait:
            avail = link_pht_wait_rx_fifo(pht, 4);
            if (avail < 0) {
                return -1;
            }
            if (avail == 0) {
                goto ret_read;
            }
        } while (avail < total_len);
        while (total_len > 0) {
            (void)pht[PHT_DRF];
            total_len -= 4;
        }
    }
ret_read:
    return total_read;
}

int link_pht_read(int node_id, u_int addr_hi, u_int addr_lo, int *len_inout,
                  u_int max_pkt, int iovcnt, LinkIov *iov, int speed,
                  u_int *rcode_out, int gen)
{
    int rem = *len_inout;
    volatile u_int *pht = pht_regs[0];
    u_int ctrl_val;
    int ret;
    u_int rcode;

    *len_inout = 0;
    if (link_pht0_max < 0) {
        return -1005;
    }

    if (rem > 0xffff) {
        return -1006;
    } else if (max_pkt == 0) {
        max_pkt = rem;
        if (rem > link_max_tx_size) {
            return -1006;
        }
    } else if (max_pkt > (u_int)link_max_tx_size) {
        return -1006;
    }

    if (addr_lo + (u_int)rem < addr_lo) {
        rem = ((0U - addr_lo) / max_pkt) * max_pkt;
        if (rem <= 0) {
            return -1006;
        }
    } else if (rem == 0) {
        max_pkt = 0;
        rem = 1;
        ctrl_val = 0x00120000;
        goto take_sem_r;
    }
    ctrl_val = 0x00028000;
take_sem_r:

    if (semTake(pht_mutex_sem[0], -1) == -1) {
        link_err_print(3941, "semTake", (u_int)pht_mutex_sem[0]);
        return -1;
    }

    speed = (speed << 1) & 7;
    max_pkt &= 0xffff;
    pht[PHT_CTRL] = 0x00200000;
    pht[PHT_MODE] = 0;
    pht[PHT_LENGTH] = rem;
    pht[PHT_SPLIT_TO] = link_split_timeout;
    pht[PHT_DEST_HI] = (node_id << 16) | (addr_hi & 0xffff);
    pht[PHT_DEST_LO] = addr_lo;
    pht[PHT_PKT_CTRL] = (speed << 16) | 0x01f80000 | max_pkt;
    pht[PHT_FIFO_SIZE] = 0x80008000;

    if (link_pht_kick_cmd(pht, gen, ctrl_val) == -1) {
        ret = -1021;
        goto done;
    }

    {
        u_int ack;
        int left;
    read_loop:
        {
            u_int st;
            if (max_pkt != 0) {
                ret = link_pht_read_iov(pht, rem, iovcnt, iov);
                if (ret < 0) {
                    goto done;
                }
                rem -= ret;
                *len_inout += ret;
            }
            left = pht[PHT_LENGTH] & 0xffff;
            st = pht[PHT_CTRL];
            ack = (st >> 4) & 0xf;
            rcode = st & 0xf;
            if (st & 0x400) {
                if (st & 0x200) {
                    ret = -1021;
                } else {
                    switch (ack) {
                    case 2:
                        if (rcode == 15) {
                            ret = -1024;
                        } else {
                            *rcode_out = rcode;
                            ret = 0;
                        }
                        break;
                    case 4:
                    case 5:
                    case 6:
                        ret = -1026;
                        break;
                    case 13:
                        *rcode_out = 5;
                        ret = 0;
                        break;
                    case 14:
                        *rcode_out = 6;
                        ret = 0;
                        break;
                    case 12:
                        *rcode_out = 4;
                        ret = 0;
                        break;
                    case 15:
                        ret = -1025;
                        break;
                    default:
                        ret = -1025;
                        break;
                    }
                }
                pht[PHT_CTRL] = 0x00200000;
                goto done;
            }
        }
        if (left > 0) {
            goto read_loop;
        }
    }

    *rcode_out = rcode;
    ret = 0;

done:
    if (semGive(pht_mutex_sem[0]) == -1) {
        link_err_print(4067, "semTake", (u_int)pht_mutex_sem[0]);
        return -1;
    }
    return ret;
}

PacketBuf *pb_alloc(int size)
{
    return alloc_blk(size, -1);
}

PacketBuf *pb_alloc_dup(int size)
{
    return alloc_blk(size, -1);
}

void pb_free(PacketBuf *pb)
{
    free_blk(pb);
}

const char *link_speed_str(u_int speed)
{
    static const char *speed_str[8] = {
        "100", "---", "200", "---", "400", "---", "---", "---"
    };
    if (speed >= 5) {
        return "???";
    }
    return speed_str[speed];
}

PacketBuf *sce1394PbAlloc(int size)
{
    return pb_alloc(size);
}

int sce1394PbFree(PacketBuf *pb)
{
    pb_free(pb);
    return 0;
}

int sce1394PbGet(PacketBuf *pb, int item, ...)
{
    va_list ap;
    int ret;

    if (item < 16) {
        u_int *out;
        va_start(ap, item);
        out = va_arg(ap, u_int *);
        *out = pb->buf[item];
        va_end(ap);
        return 0;
    }

    switch (item) {
    case 16: {
        u_int **out;
        va_start(ap, item);
        out = va_arg(ap, u_int **);
        *out = pb->buf;
        va_end(ap);
        ret = 0;
        break;
    }
    case 17:
        ret = pb->generation;
        break;
    case 18:
        ret = pb->length;
        break;
    case 19:
        ret = pb_get_speed(pb);
        break;
    case 20:
        ret = pb->ack;
        break;
    case 21:
        ret = pb->status;
        break;
    case 32:
        ret = ((u_char *)pb->buf)[0] >> 4;
        break;
    case 33:
        ret = (pb->buf[0] >> 10) & 0x3f;
        break;
    case 34:
        ret = ((u_short *)pb->buf)[1];
        break;
    case 35:
        ret = ((u_short *)pb->buf)[3];
        break;
    case 36:
        ret = ((u_short *)pb->buf)[2];
        break;
    case 37: {
        u_int *out;
        va_start(ap, item);
        out = va_arg(ap, u_int *);
        *out = pb->buf[2];
        va_end(ap);
        ret = 0;
        break;
    }
    case 38:
        ret = ((u_short *)pb->buf)[7];
        break;
    case 39:
        ret = ((u_short *)pb->buf)[6];
        break;
    case 40:
        ret = (pb->buf[1] >> 12) & 0xf;
        break;
    case 41: {
        u_int *out;
        va_start(ap, item);
        out = va_arg(ap, u_int *);
        *out = pb->buf[3];
        va_end(ap);
        ret = 0;
        break;
    }
    case 42: {
        u_int **out;
        va_start(ap, item);
        out = va_arg(ap, u_int **);
        *out = pb->buf + 4;
        va_end(ap);
        ret = 0;
        break;
    }
    default:
        ret = -1006;
        break;
    }
    return ret;
}

int sce1394PbSet(PacketBuf *pb, int item, u_int val)
{
    int ret = 0;

    if (item < 16) {
        pb->buf[item] = val;
        return 0;
    }

    switch (item) {
    case 18:
        pb->length = val;
        break;
    case 19:
        pb_set_speed(pb, val);
        break;
    case 32:
        pb->buf[0] = (pb->buf[0] & ~0xf0) | ((val & 0xf) << 4);
        break;
    case 33:
        pb->buf[0] = (pb->buf[0] & 0xffff03ff) | ((val & 0x3f) << 10);
        break;
    case 34:
        ((u_short *)pb->buf)[1] = val;
        break;
    case 35:
        ((u_short *)pb->buf)[3] = val;
        break;
    case 36:
        ((u_short *)pb->buf)[2] = val;
        break;
    case 37:
        pb->buf[2] = val;
        break;
    case 38:
        ((u_short *)pb->buf)[7] = val;
        break;
    case 39:
        ((u_short *)pb->buf)[6] = val;
        break;
    case 40:
        pb->buf[1] = (pb->buf[1] & 0xffff0fff) | ((val & 0xf) << 12);
        break;
    case 41:
        pb->buf[3] = val;
        break;
    default:
        ret = -1006;
        break;
    }
    return ret;
}

u_int *pb_get_buf(PacketBuf *pb)
{
    return pb->buf;
}

int pb_get_status(PacketBuf *pb)
{
    return pb->status;
}

int pb_get_length(PacketBuf *pb)
{
    return pb->length;
}

int pb_get_speed(PacketBuf *pb)
{
    static signed char speed_map[8] = { 0, 0, 1, 0, 2, 0, 0, 0 };
    return speed_map[pb->speed & 7];
}

int pb_get_ack(PacketBuf *pb)
{
    return pb->ack;
}

int pb_get_gen1(PacketBuf *pb)
{
    return pb->generation;
}

int pb_get_gen2(PacketBuf *pb)
{
    return pb->generation;
}

void pb_set_length(PacketBuf *pb, short len)
{
    pb->length = len;
}

void pb_set_speed(PacketBuf *pb, int speed)
{
    pb->buf[0] = (pb->buf[0] & 0x003fffff) | ((u_int)(u_short)link_bus_id << 22);
    pb->buf[0] = (pb->buf[0] & 0xffc0ffff) | (((speed << 1) & 0x3e) << 16);
}

void pb_set_gen1(PacketBuf *pb, int gen)
{
    pb->generation = gen;
}

void pb_set_gen2(PacketBuf *pb, int gen)
{
    pb->generation = gen;
}

NodeId pb_get_dest_id1(PacketBuf *pb)
{
    NodeId r;
    r.id = ((u_short *)pb->buf)[1];
    return r;
}

NodeId pb_get_dest_id2(PacketBuf *pb)
{
    NodeId r;
    r.id = ((u_short *)pb->buf)[1];
    return r;
}

u_int pb_get_dest_bus(PacketBuf *pb)
{
    return pb->buf[0] >> 22;
}

u_int pb_get_dest_node1(PacketBuf *pb)
{
    return ((u_short *)pb->buf)[1] & 0x3f;
}

u_int pb_get_dest_node2(PacketBuf *pb)
{
    return ((u_short *)pb->buf)[1] & 0x3f;
}

NodeId pb_get_src_id1(PacketBuf *pb)
{
    NodeId r;
    r.id = ((u_short *)pb->buf)[3];
    return r;
}

NodeId pb_get_src_id2(PacketBuf *pb)
{
    NodeId r;
    r.id = ((u_short *)pb->buf)[3];
    return r;
}

u_int pb_get_src_bus(PacketBuf *pb)
{
    return pb->buf[1] >> 22;
}

u_int pb_get_src_node1(PacketBuf *pb)
{
    return ((u_short *)pb->buf)[3] & 0x3f;
}

u_int pb_get_src_node2(PacketBuf *pb)
{
    return ((u_short *)pb->buf)[3] & 0x3f;
}

u_int pb_get_addr_hi(PacketBuf *pb)
{
    return ((u_short *)pb->buf)[2];
}

u_int pb_get_addr_lo(PacketBuf *pb)
{
    return pb->buf[2];
}

u_int pb_get_tlabel(PacketBuf *pb)
{
    return (pb->buf[0] >> 10) & 0x3f;
}

u_int pb_get_tcode(PacketBuf *pb)
{
    return ((u_char *)pb->buf)[0] >> 4;
}

u_int pb_get_ext_tcode(PacketBuf *pb)
{
    return ((u_short *)pb->buf)[6];
}

u_int pb_get_rcode(PacketBuf *pb)
{
    return (pb->buf[1] >> 12) & 0xf;
}

u_int pb_get_data_len(PacketBuf *pb)
{
    return ((u_short *)pb->buf)[7];
}

u_int pb_get_quad_data(PacketBuf *pb)
{
    return pb->buf[3];
}

u_int *pb_get_payload(PacketBuf *pb)
{
    return pb->buf + 4;
}

u_int pb_get_payload_word(PacketBuf *pb, int idx)
{
    u_int w = pb->buf[idx + 4];
    return BSWAP32(w);
}

void pb_set_src_id1(PacketBuf *pb, int id)
{
    ((u_short *)pb->buf)[3] = id >> 16;
}

void pb_set_src_id2(PacketBuf *pb, int id)
{
    ((u_short *)pb->buf)[3] = id >> 16;
}

void pb_set_src_bus(PacketBuf *pb, u_int bus)
{
    pb->buf[1] = (pb->buf[1] & 0x003fffff) | (bus << 22);
}

void pb_set_src_node1(PacketBuf *pb, u_int node)
{
    pb->buf[1] = (pb->buf[1] & 0xffc0ffff) | ((node & 0x3f) << 16);
}

void pb_set_src_node2(PacketBuf *pb, u_int node)
{
    pb->buf[1] = (pb->buf[1] & 0xffc0ffff) | ((node & 0x3f) << 16);
}

void pb_set_dest_bus(PacketBuf *pb, u_int bus)
{
    pb->buf[0] = (pb->buf[0] & 0x003fffff) | (bus << 22);
}

void pb_set_addr_hi(PacketBuf *pb, u_short hi)
{
    ((u_short *)pb->buf)[2] = hi;
}

void pb_set_addr_lo(PacketBuf *pb, u_int lo)
{
    pb->buf[2] = lo;
}

void pb_set_tlabel(PacketBuf *pb, u_int tl)
{
    pb->buf[0] = (pb->buf[0] & 0xffff03ff) | ((tl & 0x3f) << 10);
}

void pb_set_tcode(PacketBuf *pb, u_int tc)
{
    pb->buf[0] = (pb->buf[0] & ~0xf0) | ((tc & 0xf) << 4);
    pb->buf[0] &= ~0xf;
}

void pb_set_ext_tcode(PacketBuf *pb, u_short etc)
{
    ((u_short *)pb->buf)[6] = etc;
}

void pb_set_rcode(PacketBuf *pb, u_int rc)
{
    pb->buf[1] = (pb->buf[1] & 0xffff0fff) | ((rc & 0xf) << 12);
    pb->buf[1] &= ~0xf00;
    ((u_char *)pb->buf)[4] = 0;
    pb->buf[2] = 0;
}

void pb_set_data_len(PacketBuf *pb, u_short dlen)
{
    ((u_short *)pb->buf)[7] = dlen;
}

void pb_set_quad_data(PacketBuf *pb, u_int data)
{
    pb->buf[3] = data;
}

void pb_set_payload_word(PacketBuf *pb, int idx, u_int w)
{
    pb->buf[idx + 4] = BSWAP32(w);
}

void pb_stream_init_stub(void) {}

void pb_set_stream_len(PacketBuf *pb, short len)
{
    pb->length = len;
}

void pb_set_stream_tcode(PacketBuf *pb)
{
    ((u_short *)pb->buf)[0] = (((u_short *)pb->buf)[0] & 0xff0f) | 0xa0;
}

void pb_set_stream_speed(PacketBuf *pb, u_short spd)
{
    pb->speed = spd << 1;
}

void pb_set_stream_chan(PacketBuf *pb, u_int ch)
{
    ((u_short *)pb->buf)[0] = (((u_short *)pb->buf)[0] & 0xc0ff) | ((ch & 0x3f) << 8);
}

void pb_set_stream_tag(PacketBuf *pb, u_int tag)
{
    ((u_short *)pb->buf)[0] = (((u_short *)pb->buf)[0] & 0x3fff) | ((tag & 0xff) << 14);
}

void pb_set_stream_sy(PacketBuf *pb, u_int sy)
{
    ((u_short *)pb->buf)[0] = (((u_short *)pb->buf)[0] & 0xfff0) | (sy & 0xf);
}

void pb_set_stream_dlen(PacketBuf *pb, u_short dlen)
{
    ((u_short *)pb->buf)[1] = dlen;
}

void pb_set_stream_word(PacketBuf *pb, int idx, u_int w)
{
    pb->buf[idx + 1] = BSWAP32(w);
}

u_int *pb_get_stream_payload(PacketBuf *pb)
{
    return pb->buf + 1;
}
