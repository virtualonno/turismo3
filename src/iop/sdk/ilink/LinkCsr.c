#include "iop/types.h"
#include "iop/sysclib.h"
#include "iop/vxcompat.h"

/* External declarations */
extern void link_get_guid(void *guid);
extern u_int link_get_model_id(void);
extern const char *link_get_model_name(void);
extern void link_cycle_master_disable(void);
extern int link_cycle_master_enable(void);
extern u_int link_get_cycle_time(void);
extern void link_set_cycle_time(u_int val);
extern void link_set_bus_time(u_int val);
extern u_int link_get_bus_time(void);
extern void link_set_priority_budget(u_int val);
extern void link_write_node_ids_reg(void *p);
extern void link_read_node_ids_reg(void *p);
extern void link_set_split_timeout(int retry, int cycle, int second);
extern const char *link_speed_str(int speed);
extern int pb_get_ext_tcode(void *ent);
extern void link_vprintf(const char *fmt, ...);
extern void link_err_print(int line, const char *name, u_int arg);
extern void *realloc_blk(void *ent, int size, int flags);
extern void free_blk(void *ent);
extern void tr_enable_dreq(void);
extern void tr_disable_dreq(void);
extern void tr_complete_pkt(void *ent, int arg);
extern void tr_set_split_timeout(u_int sec, u_int cyc);
extern int tr_enqueue_tx_res(void *ent);

extern int link_quiet;
extern const char **link_ack_str;

/* Macros & inline helpers */
#define ASSERT_AT(cond, expr_str, file, line) do { if (!(cond)) assert_fail(expr_str, file, line); } while (0)

#define BSWAP32(x) (((((u_int)(x)) >> 8) & 0xff00U) | ((((u_int)(x)) & 0xff00U) << 8) | (((u_int)(x)) << 24) | (((u_int)(x)) >> 24))

static __inline__ u_int GetGP(void)
{
    u_int gp;
    __asm__ volatile("addu %0, $28, $0" : "=r"(gp));
    return gp;
}

static __inline__ void SetGP(u_int gp)
{
    __asm__ volatile("addu $28, %0, $0" : : "r"(gp));
}

#define MAX_DIR_SIZE  32
#define MAX_LEAF_SIZE 32

/* Types */
typedef struct {
    u_short crc;
    u_char  crc_length;
    u_char  info_length;
} RomHeader;

typedef struct {
    u_int bus_name;
    u_int link_spd    : 3;
    u_int rsv0        : 1;
    u_int gen         : 4;
    u_int max_rom     : 2;
    u_int rsv1        : 2;
    u_int max_rec     : 4;
    u_int cyc_clk_acc : 8;
    u_int rsv2        : 3;
    u_int pmc         : 1;
    u_int bmc         : 1;
    u_int isc         : 1;
    u_int cmc         : 1;
    u_int irmc        : 1;
    u_int chip_id_hi     : 8;
    u_int node_vendor_id : 24;
    u_int chip_id_lo;
} BusInfoBlock;

typedef struct {
    u_int chip_id_hi     : 8;
    u_int node_vendor_id : 24;
    u_int chip_id_lo;
} NodeGuid;

typedef struct {
    u_int value    : 24;
    u_int key_id   : 6;
    u_int key_type : 2;
} RomEntry;

typedef struct {
    u_short crc;
    u_short len;
    u_int quad[MAX_DIR_SIZE];
} RomData;

typedef struct RomNode {
    struct RomNode *child;
    struct RomNode *next;
    struct RomNode *tail;
    int pos;
    union {
        RomEntry f;
        u_int raw;
    } entry;
    int raw_len;
    RomData data;
} RomNode;

typedef struct {
    u_int spec_id   : 24;
    u_int spec_type : 8;
    u_int lang_id;
    u_int text[1];
} TextLeaf;

typedef struct {
    int len;
    u_int *data;
} UnitDirSlot;

typedef struct {
    union {
        u_int raw;
        struct {
            u_int pri      : 4;
            u_int tcode    : 4;
            u_int rt       : 2;
            u_int tlabel   : 6;
            u_int dst_node : 6;
            u_int dst_bus  : 10;
        } f;
    } w0;
    union {
        u_int raw;
        struct {
            u_short hi;
            u_short src_id;
        } req;
        struct {
            u_int rsv      : 12;
            u_int rcode    : 4;
            u_int src_node : 6;
            u_int src_bus  : 10;
        } rsp;
    } w1;
    u_int offset_lo;
    union {
        u_int quad;
        struct {
            u_short ext_tcode;
            u_short data_len;
        } blk;
    } w3;
    u_int payload[1];
} AsyncPkt;

typedef struct Packet {
    AsyncPkt *pkt;
    u_int pad04[2];
    short len;
    short pad0e;
    u_int flags;
    u_int pad14;
    short ack;
    short speed;
    u_int pad1c[2];
    u_int timestamp;
} Packet;

typedef int (*ResponderCb)(u_int addr, int len, void *data, Packet *ent);
typedef Packet *(*ResponderHandler)(Packet *ent, ResponderCb cb);

typedef struct ResponderEntry {
    struct ResponderEntry *next;
    u_int gp;
    u_int addr_hi;
    u_int addr_lo;
    u_int addr_end;
    ResponderHandler wr_handler;
    ResponderHandler rd_handler;
    ResponderHandler lk_handler;
    ResponderCb wr_cb;
    ResponderCb rd_cb;
    ResponderCb lk_cb;
} ResponderEntry;

typedef union {
    u_int raw;
    struct {
        u_int low   : 2;
        u_int rsv2  : 4;
        u_int dreq  : 1;
        u_int lost  : 1;
        u_int cmstr : 1;
        u_int rsv9  : 23;
    } f;
} CsrState;

typedef union {
    u_int raw;
    struct {
        u_int rsv     : 16;
        u_int node_id : 6;
        u_int bus_id  : 10;
    } f;
} CsrNodeIds;

typedef union {
    u_int raw;
    struct {
        u_int pri_req : 6;
        u_int rsv0    : 2;
        u_int pri_max : 6;
        u_int rsv1    : 18;
    } f;
} CsrPriorityBudget;

typedef union {
    u_int raw;
    struct {
        u_int retry_limit  : 4;
        u_int rsv0         : 8;
        u_int cycle_limit  : 4;
        u_int second_limit : 12;
        u_int rsv1         : 4;
    } f;
} CsrBusyTimeout;

typedef union {
    struct {
        u_int hi;
        u_int lo;
    } w;
    struct {
        u_int sec  : 3;
        u_int rsv0 : 29;
        u_int rsv1 : 19;
        u_int cyc  : 13;
    } f;
} SplitTimeout;

typedef union {
    u_int raw;
    struct {
        u_int lo : 7;
        u_int hi : 25;
    } f;
} CsrBusTime;

typedef struct {
    u_int rsv_lo : 2;
    u_int ext    : 1;
    u_int elo    : 1;
    u_int init   : 1;
    u_int ded    : 1;
    u_int off    : 1;
    u_int atn    : 1;
    u_int state  : 1;
    u_int ms     : 1;
    u_int rsv1   : 5;
    u_int spt    : 1;
    u_short hi;
} NodeCaps;

/* Forward declarations */
u_short sce1394RomAddDir(int len, u_int *buf);
static int nonexist_cb(u_int addr, int len, void *data, Packet *ent);
static int disabled_cb(u_int addr, int len, void *data, Packet *ent);
static int update_csr(u_int offset, u_int val);
static Packet *default_write_handler(Packet *ent, ResponderCb cb);
static Packet *default_read_handler(Packet *ent, ResponderCb cb);
static Packet *default_lock_handler(Packet *ent, ResponderCb cb);
void linkResponderTaskDelete(void);
static void linkResponderMain(void *arg);

/* File-scope state */
static int rom_max_quads;
static RomHeader *rom_buff;
static void *rom_ptr1;
static BusInfoBlock *bib;
static NodeCaps node_capabilities;
static int is_cycle_master_capable;
static SEM_ID responder_sem;
static ResponderEntry *responder_pool;

/* Shared CSR state */
ResponderEntry *responder_free_list __asm__("cmn_40_responderFreeList");
u_int csr_busy_timeout              __asm__("cmn_41_csrBusyTimeout");
CsrPriorityBudget csr_priority_budget __asm__("cmn_42_csrPriorityBudget");
ResponderEntry responder_list_unit  __asm__("cmn_43_responderListUnit");
u_int rom_image[256]                __asm__("cmn_44_configRomImage");
u_int csr_rsv_17fc0[2]              __asm__("cmn_44b_csrReserved17fc0");
u_int csr_bus_time                  __asm__("cmn_45_csrBusTime");
CsrNodeIds csr_node_ids             __asm__("cmn_45b_csrNodeIds");
MSG_Q_ID linkResponderMsgQ          __asm__("cmn_46_linkResponderMsgQ");
u_int csr_maint_utility             __asm__("cmn_47_csrMaintUtility");
ResponderEntry responder_list_csr   __asm__("cmn_48_responderListCsr");
UnitDirSlot unit_dirs[8]            __asm__("cmn_49_unitDirTable");
u_int csr_rsv_18050                 __asm__("cmn_50_csrReserved18050");
u_int csr_cycle_time                __asm__("cmn_51_csrCycleTime");
ResponderEntry responder_list_other __asm__("cmn_52_responderListOther");
CsrState csr_state                  __asm__("cmn_53_csrState");
SplitTimeout csr_split_timeout      __asm__("cmn_54_csrSplitTimeout");
ResponderEntry responder_list_serial __asm__("cmn_55_responderListSerial");
u_int csr_rsv_180cc                 __asm__("cmn_56_csrReserved180cc");

/* Initialized CSR state */
static int max_rec = 6;
static u_int rom_work[256] = { 0 };
static int data_pad_17174 = 0;
static char rom_generation = 0;
static u_short rom_prev_crc = 0xffff;

static ResponderEntry nonexist_opr = {
    NULL, 0, 0xffffffffU, 0, 0xffffffffU,
    default_write_handler, default_read_handler, default_lock_handler,
    nonexist_cb, nonexist_cb, nonexist_cb
};

static ResponderEntry disabled_opr = {
    NULL, 0, 0xffffffffU, 0, 0xffffffffU,
    default_write_handler, default_read_handler, default_lock_handler,
    disabled_cb, disabled_cb, disabled_cb
};

static int cm_active = 0;
static int data_pad_171d8 = 0;

/* Configuration ROM helpers */

int rom_copy_quads(void *src, void *dst, int nquad)
{
    bcopy(src, dst, nquad * 4);
    return nquad;
}

void rom_init(void *buff, int nquad)
{
    rom_buff = (RomHeader *)buff;
    ASSERT_AT(buff != NULL, "buff != NULL", "iLinkRom.h", 466);
    rom_max_quads = nquad;
    rom_ptr1 = rom_buff + 1;
    bib = (BusInfoBlock *)(rom_buff + 1);
}

RomNode *rom_alloc_node(void)
{
    RomNode *p = (RomNode *)ilink_malloc(sizeof(RomNode));
    if (p == NULL)
        return NULL;
    bzero(p, sizeof(RomNode));
    p->tail = p;
    return p;
}

void rom_free_node(RomNode *node)
{
    ilink_free(node);
}

RomNode *rom_add_entry(RomNode *dir, RomNode *item)
{
    if (dir->entry.f.key_type != 3)
        return NULL;
    ASSERT_AT(dir->data.len < MAX_DIR_SIZE, "dir->data.len < MAX_DIR_SIZE", "iLinkRom.h", 504);
    if (dir->child == NULL) {
        dir->child = item;
    } else {
        dir->child->tail->next = item;
        dir->child->tail = item;
    }
    dir->data.len++;
    return item;
}

RomNode *rom_add_immediate(RomNode *dir, u_int key_id, u_int val)
{
    int pad[6];
    RomNode *node = rom_alloc_node();
    (void)pad;
    node->entry.raw = ((key_id & 0x3f) << 24) | (val & 0xffffff);
    node->data.len = 0;
    return rom_add_entry(dir, node);
}

RomNode *rom_add_csr_offset(RomNode *dir, u_int key_id, u_int val)
{
    RomNode *node = rom_alloc_node();
    if (node == NULL)
        return NULL;
    node->data.len = 0;
    node->entry.f.key_type = 1;
    node->entry.f.key_id = key_id;
    node->entry.f.value = val;
    return rom_add_entry(dir, node);
}

RomNode *rom_add_leaf(RomNode *dir, u_int key_id, void *data, u_int nquad)
{
    RomNode *node = rom_alloc_node();
    if (node == NULL)
        return NULL;
    ASSERT_AT(nquad <= MAX_LEAF_SIZE, "nquad <= MAX_LEAF_SIZE", "iLinkRom.h", 552);
    node->entry.f.key_type = 2;
    node->entry.f.key_id = key_id;
    bcopy(data, node->data.quad, nquad * 4);
    node->data.len = nquad;
    node->data.crc = sce1394RomAddDir(node->data.len, node->data.quad);
    return rom_add_entry(dir, node);
}

RomNode *rom_add_text_leaf_1(RomNode *dir, u_int spec_type, u_int spec_id, u_int lang_id, const char *str)
{
    u_int str_len;
    u_int total;
    u_int nquad;
    TextLeaf *leaf;
    u_int *text;
    u_int i;
    RomNode *res;

    str_len = (strlen(str) + 3) & ~3;
    total = str_len + 8;
    leaf = (TextLeaf *)ilink_malloc(total);
    nquad = total >> 2;
    text = leaf->text;
    if (leaf == NULL)
        return NULL;
    bzero(leaf, total);
    leaf->spec_type = spec_type;
    leaf->spec_id = spec_id;
    leaf->lang_id = lang_id;
    bcopy(str, text, str_len);
    for (i = 0; i < (str_len >> 2); i++) {
        text[i] = BSWAP32(text[i]);
    }
    res = rom_add_leaf(dir, 1, leaf, nquad);
    ilink_free(leaf);
    return res;
}

RomNode *rom_add_text_leaf_2(RomNode *dir, u_int spec_type, u_int spec_id, u_int lang_id, const char *str)
{
    u_int str_len;
    u_int total;
    u_int nquad;
    TextLeaf *leaf;
    u_int *text;
    u_int i;
    RomNode *res;

    str_len = (strlen(str) + 3) & ~3;
    total = str_len + 8;
    leaf = (TextLeaf *)ilink_malloc(total);
    nquad = total >> 2;
    text = leaf->text;
    if (leaf == NULL)
        return NULL;
    bzero(leaf, total);
    leaf->spec_type = spec_type;
    leaf->spec_id = spec_id;
    leaf->lang_id = lang_id;
    bcopy(str, text, str_len);
    for (i = 0; i < (str_len >> 2); i++) {
        text[i] = BSWAP32(text[i]);
    }
    res = rom_add_leaf(dir, 2, leaf, nquad);
    ilink_free(leaf);
    return res;
}

RomNode *rom_add_dir(RomNode *parent, u_int key_id)
{
    RomNode *node = rom_alloc_node();
    if (node == NULL)
        return NULL;
    node->data.len = 0;
    node->entry.f.key_type = 3;
    node->entry.f.key_id = key_id;
    if (parent == NULL)
        return node;
    return rom_add_entry(parent, node);
}

RomNode *rom_add_raw_dir(RomNode *parent, u_int key_id, void *data, int nquad)
{
    RomNode *node = rom_alloc_node();
    if (node == NULL)
        return NULL;
    node->raw_len = nquad;
    node->entry.f.key_type = 3;
    node->entry.f.key_id = key_id;
    bcopy(data, &node->data, nquad * 4);
    if (parent == NULL)
        return node;
    return rom_add_entry(parent, node);
}

int rom_finalize_bib(void)
{
    BusInfoBlock *p = bib;
    p->bus_name = 0x31333934;
    if (!p->cmc)
        p->cyc_clk_acc = 255;
    return 4;
}

int rom_layout_dirs(RomNode *node, int pos, int next_free)
{
    if (node->entry.f.key_type == 3) {
        RomNode *c;

        node->pos = pos;
        node->entry.f.value = next_free - pos;
        pos = ++next_free;
        if (node->raw_len != 0)
            next_free += node->raw_len;
        else
            next_free += node->data.len;
        for (c = node->child; c != NULL; c = c->next) {
            next_free = rom_layout_dirs(c, pos++, next_free);
        }
    } else {
        node->pos = pos;
    }
    return next_free;
}

int rom_layout_leaves(RomNode *node, int pos, int next_free)
{
    if (node->entry.f.key_type == 2) {
        node->pos = pos;
        node->entry.f.value = next_free - pos;
        next_free++;
        next_free += node->data.len;
    } else if (node->entry.f.key_type == 3) {
        RomNode *c;
        int i = 0;

        pos = node->pos + node->entry.f.value + 1;
        if (node->raw_len != 0)
            next_free += node->raw_len;
        for (c = node->child; c != NULL; c = c->next) {
            next_free = rom_layout_leaves(c, pos++, next_free);
            node->data.quad[i++] = c->entry.raw;
        }
        node->data.crc = sce1394RomAddDir(node->data.len, node->data.quad);
    }
    return next_free;
}

int rom_layout(RomNode *root)
{
    int n = rom_layout_dirs(root, 0, 0);
    return n + rom_layout_leaves(root, 0, n);
}

int rom_write_tree(u_char *base, RomNode *node)
{
    int written;
    int off;

    written = rom_copy_quads(&node->entry, base + node->pos * 4, 1);
    off = node->pos + node->entry.f.value;
    if (node->entry.f.key_type == 2) {
        written += rom_copy_quads(&node->data, base + off * 4, node->data.len + 1);
    } else if (node->entry.f.key_type == 3) {
        RomNode *c;
        int boff = off * 4;
        written += rom_copy_quads(&node->data, base + boff, 1);
        if (node->raw_len != 0)
            written += rom_copy_quads(node->data.quad, base + (boff + 4), node->raw_len);
        c = node->child;
        while (c != NULL) {
            RomNode *next = c->next;
            written += rom_write_tree(base, c);
            c = next;
        }
    }
    rom_free_node(node);
    return written;
}

void rom_update_hdr_crc(void)
{
    RomHeader *hdr = rom_buff;
    hdr->crc = sce1394RomAddDir(hdr->crc_length, (u_int *)(hdr + 1));
}

int rom_finish(RomNode *root)
{
    RomHeader *hdr = rom_buff;
    int total;

    rom_layout(root);
    total = rom_finalize_bib() + rom_write_tree((u_char *)rom_buff + 20, root);
    hdr->crc_length = 4;
    hdr->crc = sce1394RomAddDir(hdr->crc_length, (u_int *)rom_buff + 1);
    total++;
    hdr->info_length = 4;
    return total;
}

/* CSR responder and bus management */

void *rom_get_bib(void)
{
    return &rom_work[1];
}

void *rom_get_hdr(void)
{
    return &rom_work[0];
}

/* IEEE 1394 CRC-16 (ilink#18) */
u_short sce1394RomAddDir(int len, u_int *buf)
{
    u_int crc = 0;

    for (; len > 0; len--, buf++) {
        u_int data = *buf;
        int shift;
        for (shift = 28; shift >= 0; shift -= 4) {
            u_int sum = ((crc >> 12) ^ (data >> shift)) & 0xf;
            crc = (crc << 4) ^ (sum << 12) ^ (sum << 5) ^ sum;
        }
        crc &= 0xffff;
    }
    return crc;
}

/* Legacy 1394-1995 CRC-16 with shift > 0 quirk */
u_short rom_crc16_old(int len, u_int *buf)
{
    u_int crc = 0;

    for (; len > 0; len--, buf++) {
        u_int data = *buf;
        int shift;
        for (shift = 28; shift > 0; shift -= 4) {
            u_int sum = ((crc >> 12) ^ (data >> shift)) & 0xf;
            crc = (crc << 4) ^ (sum << 12) ^ (sum << 5) ^ sum;
        }
        crc &= 0xffff;
    }
    return crc;
}

/* Verify IEEE 1394 CRC-16 (ilink#19) */
int sce1394RomAddLeaf(u_short crc, int len, u_int *buf)
{
    if (sce1394RomAddDir(len, buf) == crc)
        return 0;
    if (rom_crc16_old(len, buf) == crc)
        return 0;
    return -1;
}

u_short rom_calc_crc16(u_int *buf, int len)
{
    return sce1394RomAddDir(len, buf);
}

u_short rom_calc_crc16_old(u_int *buf, int len)
{
    return rom_crc16_old(len, buf);
}

void rom_activate(void)
{
    if (rom_work[0] != 0)
        rom_image[0] = BSWAP32(rom_work[0]);
}

void rom_noop_1(void)
{
}

void rom_noop_2(void)
{
}

void build_config_rom(void)
{
    static struct {
        u_short crc;
        u_short rsv0;
        int rsv[6];
    } last_crc_state;
    NodeGuid guid;
    RomNode *root;
    RomNode *dir;
    int i;
    int len;
    u_short crc;

    bzero(rom_work, sizeof(rom_work));
    link_get_guid(&guid);
    rom_init(rom_work, 256);

    bib->node_vendor_id = guid.node_vendor_id;
    bib->chip_id_hi = guid.chip_id_hi;
    bib->chip_id_lo = guid.chip_id_lo;

    if (is_cycle_master_capable) {
        ASSERT_AT(bib, "bib", "LinkCsr.c", 406);
        bib->cyc_clk_acc = 100;
    } else {
        ASSERT_AT(bib, "bib", "LinkCsr.c", 410);
        bib->cyc_clk_acc = 255;
    }

    ASSERT_AT(bib, "bib", "LinkCsr.c", 412);
    bib->max_rec = max_rec;

    ASSERT_AT(bib, "bib", "LinkCsr.c", 414);
    bib->gen = rom_generation;

    ASSERT_AT(bib, "bib", "LinkCsr.c", 415);
    bib->max_rom = 1;

    ASSERT_AT(bib, "bib", "LinkCsr.c", 422);
    bib->link_spd = 2;

    ASSERT_AT(bib, "bib", "LinkCsr.c", 431);
    bib->isc = 0;

    ASSERT_AT(bib, "bib", "LinkCsr.c", 435);
    bib->cmc = is_cycle_master_capable;

    if (is_cycle_master_capable) {
        ASSERT_AT(bib, "bib", "LinkCsr.c", 437);
        bib->isc = 1;
    }

    ASSERT_AT(bib, "bib", "LinkCsr.c", 446);
    bib->irmc = 0;

    ASSERT_AT(bib, "bib", "LinkCsr.c", 452);
    bib->bmc = 0;

    ASSERT_AT(bib, "bib", "LinkCsr.c", 459);
    bib->pmc = 0;

    root = rom_add_dir(NULL, 0);
    rom_add_immediate(root, 0x03, 0x00080046);
    rom_add_text_leaf_1(root, 0, 0, 0, "Sony");
    rom_add_immediate(root, 0x0c, 0x83c0);
    rom_add_leaf(root, 0x0d, &guid, 2);

    dir = rom_add_dir(root, 0x03);
    rom_add_immediate(dir, 0x17, link_get_model_id());
    rom_add_text_leaf_1(dir, 0, 0, 0, link_get_model_name());

    for (i = 1; i < 8; i++) {
        if (unit_dirs[i].data != NULL && unit_dirs[i].len > 0) {
            rom_add_raw_dir(root, 0x11, unit_dirs[i].data, unit_dirs[i].len);
        }
    }

    len = rom_finish(root);
    i = 256;
    ASSERT_AT(len < i, "len < i", "LinkCsr.c", 593);

    crc = rom_calc_crc16(rom_image, 256);
    last_crc_state.crc = crc;
    if (crc != rom_prev_crc) {
        rom_prev_crc = crc;
        rom_generation++;
        if ((rom_generation & 0xf) == 0)
            rom_generation = 2;
    }

    ASSERT_AT(bib, "bib", "LinkCsr.c", 602);
    bib->gen = rom_generation;
    rom_update_hdr_crc();

    rom_image[0] = 0;
    for (i--; i > 0; i--) {
        rom_image[i] = BSWAP32(rom_work[i]);
    }
    rom_activate();
}

void free_unit_dirs(void)
{
    int i;
    for (i = 1; i < 8; i++) {
        if (unit_dirs[i].data != NULL) {
            sys_free(unit_dirs[i].data);
            unit_dirs[i].data = NULL;
        }
    }
}

int add_unit_dir(u_int len, void *data)
{
    int i;
    u_int *buf;

    if (len > 32)
        return -1006;
    for (i = 1; i < 8; i++) {
        if (unit_dirs[i].data == NULL)
            break;
    }
    if (i == 8)
        return -1003;
    buf = (u_int *)sys_malloc(len);
    if (buf == NULL)
        return -1002;
    buf[len - 1] = 0;
    unit_dirs[i].len = len;
    bcopy(data, buf, len * 4);
    unit_dirs[i].data = buf;
    build_config_rom();
    return i;
}

int del_unit_dir(int id)
{
    u_int *ptr;

    if (id < 1 || id >= 8 || (ptr = unit_dirs[id].data) == NULL)
        return -1004;
    unit_dirs[id].data = NULL;
    unit_dirs[id].len = 0;
    sys_free(ptr);
    build_config_rom();
    return 0;
}

void copy_and_swap_dst(void *src, u_int *dst, int nbytes)
{
    int nquads = (nbytes + 3) >> 2;

    if (((u_int)src & 3) != 0 || (nbytes & 3) != 0)
        bcopy(src, dst, nbytes);
    else
        bcopyLongs(src, dst, nquads);
    for (nquads--; nquads >= 0; nquads--, dst++) {
        *dst = BSWAP32(*dst);
    }
}

void swap_src_and_copy(u_int *src, void *dst, int nbytes)
{
    int nquads = (nbytes + 3) >> 2;
    u_int *p = src;

    for (nquads--; nquads >= 0; nquads--, p++) {
        *p = BSWAP32(*p);
    }
    if (((u_int)dst & 3) != 0 || (nbytes & 3) != 0)
        bcopy(src, dst, nbytes);
    else
        bcopyLongs(src, dst, (nbytes + 3) >> 2);
}

static int nonexist_cb(u_int addr, int len, void *data, Packet *ent)
{
    (void)addr; (void)len; (void)data; (void)ent;
    return 7;
}

static int disabled_cb(u_int addr, int len, void *data, Packet *ent)
{
    link_vprintf("disabled_opr(%#x,%d,%#x,%d)\n", addr, len, data, ent);
    return 6;
}

int init_responder_pool(void)
{
    int i;
    ResponderEntry *p;

    responder_pool = (ResponderEntry *)ilink_malloc(16 * sizeof(ResponderEntry));
    if (responder_pool == NULL) {
        errnoSet(0x02580004);
        return -1002;
    }
    p = responder_pool;
    for (i = 0; i < 16; i++) {
        p[i].gp = 0;
        p[i].addr_hi = 0xffffffffU;
        p[i].addr_lo = 0xffffffffU;
        p[i].addr_end = 0;
        p[i].wr_handler = NULL;
        p[i].rd_handler = NULL;
        p[i].lk_handler = NULL;
        p[i].wr_cb = NULL;
        p[i].rd_cb = NULL;
        p[i].lk_cb = NULL;
        p[i].next = &p[i + 1];
    }
    responder_pool[i - 1].next = NULL;
    responder_free_list = responder_pool;
    return 0;
}

void free_responder_pool(void)
{
    ilink_free(responder_pool);
    responder_pool = NULL;
    responder_free_list = NULL;
}

ResponderEntry *add_responder(u_int hi, u_int lo, u_int len,
                              ResponderHandler wr_h, ResponderCb wr_cb,
                              ResponderHandler rd_h, ResponderCb rd_cb,
                              ResponderHandler lk_h, ResponderCb lk_cb)
{
    ResponderEntry *ent;
    ResponderEntry *head;

    link_vprintf("add_responder: 0x%04x:%08x, 0x%x\n", hi, lo, len);
    taskLock();
    ent = responder_free_list;
    if (ent == NULL) {
        taskUnlock();
        link_dprintf("add_responder: no more table\n");
        return (ResponderEntry *)-1003;
    }
    responder_free_list = ent->next;
    taskUnlock();

    ent->gp = GetGP();
    ent->addr_hi = hi;
    ent->addr_lo = lo;
    ent->addr_end = lo + len - 1;
    ent->wr_handler = wr_h;
    ent->wr_cb = wr_cb;
    ent->rd_handler = rd_h;
    ent->rd_cb = rd_cb;
    ent->lk_handler = lk_h;
    ent->lk_cb = lk_cb;

    if (hi == 0xffff) {
        if (lo >= 0xf0000000U) {
            if (lo <= 0xf00007ffU)
                head = &responder_list_csr;
            else
                head = &responder_list_unit;
        } else if (lo >= 0xe0000000U) {
            head = &responder_list_serial;
        } else {
            head = &responder_list_other;
        }
    } else {
        head = &responder_list_other;
    }

    taskLock();
    ent->next = head->next;
    head->next = ent;
    taskUnlock();
    return ent;
}

int del_responder(int id)
{
    ResponderEntry *lists[5] = {
        &responder_list_other,
        &responder_list_unit,
        &responder_list_csr,
        &responder_list_serial,
        NULL
    };
    ResponderEntry *ent = (ResponderEntry *)id;
    ResponderEntry **lp;
    ResponderEntry *p;

    link_vprintf("del_responder(0x%08x)\n", id);
    if (id == 0 || id == -1) {
        errnoSet(0x02580002);
        return -1;
    }

    taskLock();
    lp = lists;
    while ((p = *lp++) != NULL) {
        while (p != NULL) {
            if (p->next == ent)
                goto found;
            p = p->next;
        }
    }
    taskUnlock();
    errnoSet(0x02580002);
    return -1;

found:
    p->next = ent->next;
    ent->next = responder_free_list;
    responder_free_list = ent;
    ent->gp = 0;
    ent->addr_hi = 0xffffffffU;
    ent->addr_lo = 0xffffffffU;
    ent->addr_end = 0;
    ent->wr_handler = NULL;
    ent->rd_handler = NULL;
    ent->lk_handler = NULL;
    ent->wr_cb = NULL;
    ent->rd_cb = NULL;
    ent->lk_cb = NULL;
    taskUnlock();
    return 0;
}

Packet *call_obj(Packet *ent)
{
    AsyncPkt *pkt = ent->pkt;
    u_int hi = pkt->w1.req.hi;
    u_int lo = pkt->offset_lo;
    ResponderEntry *r;

    if (hi == 0xffff) {
        if (lo >= 0xf0000000U) {
            if (lo <= 0xf00007ffU) {
                r = responder_list_csr.next;
            } else if (csr_state.f.lost) {
                r = &disabled_opr;
                link_vprintf("disabled by STATE_CLEAR.lost\n");
            } else {
                r = responder_list_unit.next;
            }
        } else if (lo >= 0xe0000000U) {
            r = responder_list_serial.next;
        } else {
            r = responder_list_other.next;
        }
        while (r != NULL) {
            if (lo >= r->addr_lo && lo <= r->addr_end)
                break;
            r = r->next;
        }
    } else {
        if (csr_state.f.lost) {
            r = &disabled_opr;
            hi = r->addr_hi;
            link_vprintf("disabled by STATE_CLEAR.lost is 1\n");
        } else {
            r = responder_list_other.next;
        }
        while (r != NULL) {
            if (r->addr_hi == hi && lo >= r->addr_lo && lo <= r->addr_end)
                break;
            r = r->next;
        }
    }

    if (r == NULL) {
        link_vprintf("\tnonexist_opr\n");
        r = &nonexist_opr;
    }

    switch (pkt->w0.f.tcode) {
    case 0:
    case 1:
        if (r->wr_handler != NULL) {
            u_int saved_gp = GetGP();
            SetGP(r->gp);
            ent = r->wr_handler(ent, r->wr_cb);
            SetGP(saved_gp);
        } else {
            ent = nonexist_opr.wr_handler(ent, r->wr_cb);
        }
        break;
    case 4:
    case 5:
        if (r->rd_handler != NULL) {
            u_int saved_gp = GetGP();
            SetGP(r->gp);
            ent = r->rd_handler(ent, r->rd_cb);
            SetGP(saved_gp);
        } else {
            ent = nonexist_opr.rd_handler(ent, r->rd_cb);
        }
        break;
    case 9:
        if (r->lk_handler != NULL) {
            u_int saved_gp = GetGP();
            SetGP(r->gp);
            ent = r->lk_handler(ent, r->lk_cb);
            SetGP(saved_gp);
        } else {
            ent = nonexist_opr.lk_handler(ent, r->lk_cb);
        }
        break;
    default:
        link_dprintf("call_obj(): invalid tCode(%x)\n", pkt->w0.f.tcode);
        free_blk(ent);
        ent = NULL;
        break;
    }
    return ent;
}

Packet *make_write_resp(Packet *ent, int rcode)
{
    AsyncPkt *pkt = ent->pkt;

    pkt->offset_lo = 0;
    pkt->w1.req.hi = 0;
    pkt->w0.f.tcode = 2;
    pkt->w1.rsp.rcode = rcode;
    pkt->w0.f.dst_node = (u_short)ent->speed;
    ent->len = 12;
    return ent;
}

int lock32(int ex_tcode, u_int *addr, u_int *arg_data, u_int *old_out, u_int *masks)
{
    u_int arg = arg_data[0];
    u_int data = arg_data[1];
    u_int old = *addr & masks[0];
    u_int new_val;

    link_vprintf("ex_T=0x%x, arg=0x%08x, data=0x%08x\n\told=0x%08x, addr=0x%08x, ",
             ex_tcode, arg, data, old, addr);

    switch (ex_tcode) {
    case 1:
        new_val = data | (old & ~arg);
        break;
    case 2:
        if (old != arg)
            goto no_write;
        new_val = data;
        break;
    case 3:
        new_val = old + arg;
        break;
    case 5:
        if (old == arg)
            goto no_write;
        new_val = old + data;
        break;
    case 6:
        if (old != arg)
            new_val = old + data;
        else
            new_val = data;
        break;
    case 4:
    case 7:
    default:
        link_dprintf("lock req: unknown (ex_Tcode=%d)\n", ex_tcode);
        return 6;
    }

    *addr = new_val & masks[1];
no_write:
    *old_out = old;
    link_vprintf("new=0x%08x\n", *addr);
    return 0;
}

int lock64(int ex_tcode, u_int *addr, u_int *arg_data, u_int *old_out, u_int *masks)
{
    u_long64 arg = ((u_long64)arg_data[0] << 32) | arg_data[1];
    u_long64 data = ((u_long64)arg_data[2] << 32) | arg_data[3];
    u_long64 old = ((u_long64)(addr[0] & masks[0]) << 32) | (addr[1] & masks[1]);
    u_long64 new_val;

    switch (ex_tcode) {
    case 1:
        new_val = data | (old & ~arg);
        break;
    case 2:
        if (old != arg)
            goto no_write;
        new_val = data;
        break;
    case 3:
        new_val = old + arg;
        break;
    case 5:
        if (old == arg)
            goto no_write;
        new_val = old + data;
        break;
    case 6:
        if (old != arg)
            new_val = old + data;
        else
            new_val = data;
        break;
    case 4:
    case 7:
    default:
        link_dprintf("lock req: unknown (ex_Tcode=%d)\n", ex_tcode);
        return 6;
    }

    addr[0] = (u_int)(new_val >> 32) & masks[2];
    addr[1] = (u_int)new_val & masks[3];
no_write:
    old_out[0] = (u_int)(old >> 32);
    old_out[1] = (u_int)old;
    return 0;
}

void init_node_capabilities(void)
{
    bzero(&node_capabilities, sizeof(node_capabilities));
    node_capabilities.hi = 0;
    node_capabilities.spt = 1;
    node_capabilities.ms = 1;
    node_capabilities.state = 1;
    node_capabilities.atn = 1;
    node_capabilities.off = 1;
    node_capabilities.ded = 0;
    node_capabilities.init = 0;
    node_capabilities.elo = 0;
    node_capabilities.ext = 0;
    node_capabilities.rsv_lo = 0;
}

void csr_noop_1(void)
{
}

int update_state(int is_set, u_int mask)
{
    taskLock();
    if (is_set == 0)
        csr_state.raw &= ~mask;
    else
        csr_state.raw |= mask;

    if (csr_state.f.dreq)
        tr_disable_dreq();
    else
        tr_enable_dreq();

    if (csr_state.f.cmstr) {
        if (!is_cycle_master_capable || link_cycle_master_enable() == -1)
            csr_state.f.cmstr = 0;
    } else {
        link_cycle_master_disable();
    }
    taskUnlock();
    return 0;
}

void csr_reset_poweron(void)
{
    SplitTimeout st;

    update_state(0, ~0U);
    update_state(4, 1);
    update_csr(0x008, 0xffc00000U);
    st.w.hi = 0;
    st.w.lo = 0;
    st.w.hi = 0;
    st.w.lo = 0x19000000U;
    update_csr(0x018, st.w.hi);
    update_csr(0x01c, st.w.lo);
    update_csr(0x200, 0);
    update_csr(0x204, 0);
    update_csr(0x210, 0);
    csr_priority_budget.raw = 0x3f00;
    update_csr(0x218, 0x3f00);
    update_csr(0x230, 0);
}

void csr_reset_bus(void)
{
    SplitTimeout st;
    (void)st;

    rom_noop_1();
    update_state(4, 0x8001);
    update_csr(0x008, 0xffc00000U);
    update_csr(0x210, 0);
    csr_priority_budget.raw = 0x3f00;
    update_csr(0x218, csr_priority_budget.raw);
    update_csr(0x230, 0);
}

void csr_reset_command(void)
{
    SplitTimeout st;
    (void)st;

    rom_noop_1();
    update_state(4, 0x8001);
    update_csr(0x210, 0);
    csr_priority_budget.raw = 0x3f00;
    update_csr(0x218, csr_priority_budget.raw);
    update_csr(0x230, 0);
}

void csr_reset(int mode)
{
    if (mode == 0) {
        link_vprintf("csr_reset(POEWRON) started\n", 0);
        build_config_rom();
        init_node_capabilities();
    } else if (mode == 1) {
        link_vprintf("csr_reset(BUS) started\n", 1);
    } else if (mode == 2) {
        link_vprintf("csr_reset(COMMAND) started\n", 2);
    } else if (mode == 3) {
        link_vprintf("csr_reset(DONE)\n");
    } else {
        link_dprintf("csr_reset(%d):  unknown mode\n", mode);
    }

    switch (mode) {
    case 0:
        csr_reset_poweron();
        break;
    case 1:
        csr_reset_bus();
        break;
    case 2:
        csr_reset_command();
        break;
    }

    if (csr_state.raw & 3)
        update_state(0, 0x8003);
}

void csr_reset_done(void)
{
    csr_reset(3);
}

void csr_clear_state_low(void)
{
    update_state(0, 3);
}

void csr_set_node_id(int node_id, int is_root)
{
    csr_node_ids.f.node_id = node_id;
    if (is_cycle_master_capable) {
        if (!is_root) {
            update_state(0, 0x100);
            cm_active = 0;
        } else if (!cm_active) {
            update_state(4, 0x100);
            cm_active = 1;
        }
    }
}

void csr_set_bus_time(u_int sec_hi, u_int sec_lo)
{
    u_int pad[2];
    (void)pad;
    sec_hi = (sec_hi << 7) | (sec_lo & 0x7f);
    csr_bus_time = sec_hi;
}

void csr_enable_cmc(void)
{
    is_cycle_master_capable = 1;
    update_state(4, 0x100);
}

void csr_disable_cmc(void)
{
    update_state(0, 0x100);
    is_cycle_master_capable = 0;
}

int csr_set_max_rec(int size)
{
    int rec = 13;

    if (size > (2 << rec))
        size = 2 << rec;
    else if (size < 4)
        size = 4;

    while (size < (2 << rec))
        rec--;
    max_rec = rec;
    return 2 << rec;
}

void csr_rebuild_rom(void)
{
    build_config_rom();
}

static int update_csr(u_int offset, u_int val)
{
    int rc;
    u_int tmp;

    link_vprintf("update_csr(0x%05x:0x%08x): ", offset, val);
    if (offset >= 0x400)
        return 6;

    rc = 0;
    switch (offset) {
    case 0x000:
    case 0x004:
        link_vprintf("STATE_%s\n", (offset & 4) ? "SET" : "CLEAR");
        rc = update_state(offset, val & 0xffff87d0U);
        break;
    case 0x008:
        link_vprintf("NODE_IDS\n");
        csr_node_ids.raw = val & 0xffc00000U;
        link_write_node_ids_reg(&csr_node_ids);
        break;
    case 0x00c:
        link_vprintf("RESET_START\n");
        break;
    case 0x200:
        link_vprintf("CYCLE_TIME\n");
        if (!csr_state.f.cmstr)
            link_set_cycle_time(val);
        break;
    case 0x204:
        link_vprintf("BUS_TIME\n");
        link_set_bus_time(val & ~0x7fU);
        break;
    case 0x210:
        link_vprintf("BUSY_TIMEOUT\n");
        tmp = val & 0xf;
        csr_busy_timeout = tmp;
        link_set_split_timeout(tmp, 0, 0);
        break;
    case 0x018:
        link_vprintf("SPLIT_TIMEOUT_HI\n");
        csr_split_timeout.w.hi = val & 7;
        tr_set_split_timeout(csr_split_timeout.w.hi, csr_split_timeout.w.lo >> 19);
        break;
    case 0x01c:
        link_vprintf("SPLIT_TIMEOUT_LO\n");
        csr_split_timeout.w.lo = val & 0xfff80000U;
        tr_set_split_timeout(csr_split_timeout.w.hi & 7, csr_split_timeout.w.lo >> 19);
        break;
    case 0x218:
        link_vprintf("CSR_PRIORITY_BUDGET\n");
        tmp = (csr_priority_budget.raw & ~0x3fU) | (val & 0x3fU);
        csr_priority_budget.raw = tmp;
        link_set_priority_budget(tmp & 0x3fU);
        break;
    case 0x230:
        link_vprintf("MAINT_UTILITY\n");
        csr_maint_utility = val;
        break;
    default:
        link_vprintf("NONEXIST csr\n");
        rc = 7;
        break;
    }
    return rc;
}

int csr_opr_writeq(u_int offset, u_int val)
{
    link_vprintf("csr_opr_writeq(%#x,0x%08x)\n", offset, val);
    switch (offset) {
    case 0x000:
    case 0x004:
    case 0x008:
    case 0x00c:
    case 0x018:
    case 0x01c:
    case 0x200:
    case 0x204:
    case 0x210:
    case 0x218:
    case 0x230:
        return update_csr(offset, val);
    default:
        return 7;
    }
}

int csr_opr_writeb(u_int offset, u_int *data)
{
    link_vprintf("csr_opr_writeb(%#x,0x%08x:0x%08x)\n", offset, data[0], data[1]);
    switch (offset) {
    case 0x018:
    {
        u_int hi, lo, mask = 0xfff80000U;
        taskLock();
        hi = (csr_split_timeout.w.hi & ~7U) | (data[0] & 7U);
        lo = (csr_split_timeout.w.lo & ~mask) | (data[1] & mask);
        csr_split_timeout.w.hi = hi;
        csr_split_timeout.w.lo = lo;
        tr_set_split_timeout(hi & 7U, lo >> 19);
        taskUnlock();
        return 0;
    }
    case 0x000:
    case 0x004:
    case 0x008:
    case 0x00c:
    case 0x01c:
    case 0x200:
    case 0x204:
    case 0x210:
    case 0x218:
    case 0x230:
        return 6;
    default:
        return 7;
    }
}

int csr_opr_readq(u_int offset, u_int *out)
{
    link_vprintf("csr_opr_readq(0x%08x)\n", offset);
    if (offset & 3)
        return 7;
    switch (offset) {
    case 0x000:
    case 0x004:
        *out = csr_state.raw & 0xffff87d3U;
        break;
    case 0x008:
        link_read_node_ids_reg(&csr_node_ids);
        *out = csr_node_ids.raw & 0xffff0000U;
        break;
    case 0x200:
        csr_cycle_time = link_get_cycle_time();
        *out = csr_cycle_time;
        break;
    case 0x204:
        csr_bus_time = link_get_bus_time();
        *out = csr_bus_time;
        break;
    case 0x210:
        *out = csr_busy_timeout & 0x0ffff00fU;
        break;
    case 0x018:
        *out = csr_split_timeout.w.hi & 7;
        break;
    case 0x01c:
        *out = csr_split_timeout.w.lo & 0xfff80000U;
        break;
    case 0x218:
        *out = csr_priority_budget.raw & 0x3f3f;
        break;
    case 0x230:
        *out = csr_maint_utility;
        break;
    default:
        *out = 0;
        return 7;
    }
    return 0;
}

int csr_opr_readb(u_int offset, u_int *out)
{
    int rc;

    link_vprintf("csr_opr_readb(0x%08x)\n", offset);
    if (offset & 3)
        return 7;
    switch (offset) {
    case 0x018:
        out[0] = csr_split_timeout.w.hi & 7;
        out[1] = csr_split_timeout.w.lo & 0xfff80000U;
        rc = 0;
        break;
    case 0x000:
    case 0x004:
    case 0x008:
    case 0x01c:
    case 0x200:
    case 0x204:
    case 0x210:
    case 0x218:
    case 0x230:
        rc = 6;
        break;
    default:
        rc = 7;
        break;
    }
    return rc;
}

int csr_opr_nonexist(u_int addr, int len, void *data)
{
    link_vprintf("csr_opr_nonexist(%#x,%d,%#x)\n", addr, len, data);
    return 7;
}

int csr_opr_write(u_int addr, int len, u_int *data, Packet *ent)
{
    (void)ent;
    link_vprintf("csr_opr_write(%#x,%d,%#x)\n", addr, len, data);
    if (addr & 3)
        return 7;
    addr -= 0xf0000000U;
    if (len == 4) {
        return csr_opr_writeq(addr, BSWAP32(data[0]));
    } else if (len == 8) {
        data[0] = BSWAP32(data[0]);
        data[1] = BSWAP32(data[1]);
        return csr_opr_writeb(addr, data);
    } else {
        switch (addr) {
        case 0x000:
        case 0x004:
        case 0x008:
        case 0x018:
        case 0x01c:
        case 0x200:
        case 0x204:
        case 0x210:
        case 0x218:
        case 0x230:
            return 6;
        default:
            return 7;
        }
    }
}

int csr_opr_read(u_int addr, int len, u_int *data, Packet *ent)
{
    int rc;

    (void)ent;
    link_vprintf("csr_opr_read(%#x,%d,%#x)\n", addr, len, data);
    if (addr & 3)
        return 7;
    addr -= 0xf0000000U;
    if (len == 4) {
        rc = csr_opr_readq(addr, data);
        data[0] = BSWAP32(data[0]);
    } else if (len == 8) {
        rc = csr_opr_readb(addr, data);
        data[0] = BSWAP32(data[0]);
        data[1] = BSWAP32(data[1]);
    } else {
        switch (addr) {
        case 0x000:
        case 0x004:
        case 0x008:
        case 0x018:
        case 0x01c:
        case 0x200:
        case 0x204:
        case 0x210:
        case 0x218:
        case 0x230:
            rc = 6;
            break;
        default:
            rc = 7;
            break;
        }
    }
    return rc;
}

int csr_opr_lock(u_int addr, int len, u_int *data, Packet *ent)
{
    int ex_tcode;
    u_int masks[4];
    int rc;

    ex_tcode = pb_get_ext_tcode(ent);
    link_vprintf("csr_opr_lock(%#x,%d,%d,%#x,%#x)\n", addr, len, ex_tcode, data[0], data[1]);
    if (addr & 3)
        return 7;
    addr -= 0xf0000000U;

    if (len == 4) {
        data[0] = BSWAP32(data[0]);
        data[1] = BSWAP32(data[1]);
        switch (addr) {
        case 0x230:
            masks[0] = 0xffffffffU;
            masks[1] = 0xffffffffU;
            break;
        case 0x000:
        case 0x004:
        case 0x008:
        case 0x018:
        case 0x01c:
        case 0x200:
        case 0x204:
        case 0x210:
        case 0x218:
            return 6;
        default:
            return 7;
        }
    } else if (len == 8) {
        data[0] = BSWAP32(data[0]);
        data[1] = BSWAP32(data[1]);
        data[2] = BSWAP32(data[2]);
        data[3] = BSWAP32(data[3]);
        switch (addr) {
        case 0x000:
        case 0x004:
        case 0x008:
        case 0x018:
        case 0x01c:
        case 0x200:
        case 0x204:
        case 0x210:
        case 0x218:
            return 6;
        default:
            return 7;
        }
    } else {
        return 6;
    }

    taskLock();
    rc = lock32(ex_tcode, &csr_maint_utility, data, data, masks);
    data[0] = BSWAP32(data[0]);
    if ((u_int)len > 4)
        data[1] = BSWAP32(data[1]);
    taskUnlock();
    return rc;
}

int rom_opr_read(u_int addr, int len, void *buf, Packet *ent)
{
    (void)ent;
    link_vprintf("rom_opr_read(%#x,%d,%#x)\n", addr, len, buf);
    addr -= 0xf0000400U;
    if (addr + len > 1024)
        return 6;
    ((u_int *)buf)[len >> 2] = 0;
    bcopy((u_char *)rom_image + addr, buf, len);
    return 0;
}

static Packet *default_write_handler(Packet *ent, ResponderCb cb)
{
    AsyncPkt *pkt = ent->pkt;
    void *data;
    int len;
    int rcode;

    if ((pkt->w0.raw & 0xf0) == 0) {
        data = &pkt->w3.quad;
        len = 4;
        pkt->w3.quad = BSWAP32(pkt->w3.quad);
    } else {
        if (pkt->w3.blk.ext_tcode == 0) {
            len = pkt->w3.blk.data_len;
            data = pkt->payload;
        } else {
            cb = NULL;
        }
    }

    if (cb != NULL)
        rcode = cb(ent->pkt->offset_lo, len, data, ent);
    else
        rcode = 6;

    if (ent->ack == 2 && (ent->pkt->w0.raw & 0x003f0000U) != 0x003f0000U) {
        ent = make_write_resp(ent, rcode);
    } else {
        free_blk(ent);
        ent = NULL;
    }
    return ent;
}

static Packet *default_read_handler(Packet *ent, ResponderCb cb)
{
    AsyncPkt *pkt;
    u_int *data;
    int len;
    u_int addr;
    u_int tcode;
    int rcode;

    if ((ent->pkt->w0.raw & 0x003f0000U) == 0x003f0000U) {
        free_blk(ent);
        return NULL;
    }

    addr = ent->pkt->offset_lo;
    tcode = (ent->pkt->w0.raw >> 4) & 0xf;
    if (tcode == 4) {
        len = 4;
        pkt = ent->pkt;
        data = &pkt->w3.quad;
    } else {
        if (ent->pkt->w3.blk.ext_tcode == 0) {
            len = ent->pkt->w3.blk.data_len;
            ent = (Packet *)realloc_blk(ent, len + 16, 0);
            if (ent == NULL)
                return NULL;
            pkt = ent->pkt;
            data = pkt->payload;
        } else {
            cb = NULL;
        }
    }

    if (cb != NULL)
        rcode = cb(addr, len, data, ent);
    else
        rcode = 6;

    pkt->w1.req.hi = 0;
    pkt->offset_lo = 0;
    pkt->w1.rsp.rcode = rcode;
    pkt->w0.f.dst_node = (u_short)ent->speed;

    if (tcode == 4) {
        pkt->w0.f.tcode = 6;
        if (rcode != 0)
            *data = 0;
        else
            *data = BSWAP32(*data);
        ent->len = 16;
    } else {
        pkt->w0.f.tcode = 7;
        if (rcode != 0) {
            len = 0;
            pkt->w3.blk.data_len = 0;
        }
        ent->len = len + 16;
    }
    return ent;
}

static Packet *default_lock_handler(Packet *ent, ResponderCb cb)
{
    u_int pad[4];
    AsyncPkt *pkt;
    int len;
    u_short ex;
    u_int addr;
    int rcode;
    ResponderCb fn = cb;

    (void)pad;
    if ((ent->pkt->w0.raw & 0x003f0000U) == 0x003f0000U) {
        free_blk(ent);
        return NULL;
    }

    len = ent->pkt->w3.blk.data_len;
    ex = ent->pkt->w3.blk.ext_tcode;
    pkt = ent->pkt;
    addr = pkt->offset_lo;
    if (ex != 3 && ex != 4)
        len >>= 1;

    if (cb != NULL && (len == 4 || len == 8))
        rcode = fn(addr, len, pkt->payload, ent);
    else
        rcode = 6;

    if (rcode != 0) {
        link_vprintf("RC_ERR(%x,0x%08x)\n", rcode, addr);
        len = 0;
    }

    pkt->w1.req.hi = 0;
    pkt->offset_lo = 0;
    pkt->w3.blk.data_len = len;
    pkt->w0.f.tcode = 0xb;
    pkt->w1.rsp.rcode = rcode;
    pkt->w0.f.dst_node = (u_short)ent->speed;
    ent->len = len + 16;
    return ent;
}

int csr_writeq_wrap(u_int offset, u_int val)
{
    return csr_opr_writeq(offset, val);
}

int csr_read_wrap(u_int offset, int len, u_int *out)
{
    if (len == 4)
        return csr_opr_readq(offset, out);
    else
        return csr_opr_readb(offset, out);
}

void log_rx_packet(Packet *ent)
{
    static int rx_count;
    u_int tlabel;

    tlabel = (ent->pkt->w0.raw >> 10) & 0x3f;
    rx_count++;
    if (link_quiet == 0) {
        link_dprintf("RX:%d:%08x: %d bytes, tL=%d, %sMHz, %s\n",
                 rx_count, ent->timestamp, ent->len, tlabel,
                 link_speed_str(ent->speed), link_ack_str[ent->ack]);
    }
}

/* Shared responder task state (priority and thread id referenced by LinkTr) */
const char *linkResponderTaskName = "linkResponder";
int linkResponderTaskPriority     = 0x1c;
int linkResponderTaskOptions      = 0;
int linkResponderTaskStackSize    = 0x8000;
int linkResponderTaskId           = -1;

void linkResponderTaskDelete(void)
{
    free_responder_pool();
    free_unit_dirs();
    taskLock();
    if (linkResponderTaskId != -1) {
        if (taskDelete(linkResponderTaskId) == -1)
            link_err_print(3143, "taskDelete", linkResponderTaskId);
        linkResponderTaskId = -1;
    }
    if (responder_sem != NULL) {
        if (semDelete(responder_sem) == -1)
            link_err_print(3150, "semDelete", (u_int)responder_sem);
        responder_sem = NULL;
    }
    if (linkResponderMsgQ != NULL) {
        if (msgQDelete(linkResponderMsgQ) == -1)
            link_err_print(3156, "msgQDelete", (u_int)linkResponderMsgQ);
        linkResponderMsgQ = NULL;
    }
    taskUnlock();
}

int linkResponderTaskCreate(int max_msgs)
{
    if ((responder_sem = semBCreate(0, 1)) == NULL) {
        link_err_print(3168, "semBCreate", 0);
        goto fail;
    }
    if ((linkResponderMsgQ = msgQCreate(max_msgs, 4, 0)) == NULL) {
        link_err_print(3174, "msgQCreate", 0);
        goto fail;
    }
    if (init_responder_pool() == -1)
        goto fail;

    if ((int)add_responder(0xffff, 0xf0000400U, 0x400,
                           NULL, NULL,
                           default_read_handler, (ResponderCb)rom_opr_read,
                           NULL, NULL) < 0) {
        link_dprintf("add_responder() failed(errno=%x)\n", errnoGet());
        goto fail;
    }
    if ((int)add_responder(0xffff, 0xf0000000U, 0x400,
                           default_write_handler, (ResponderCb)csr_opr_write,
                           default_read_handler, (ResponderCb)csr_opr_read,
                           default_lock_handler, (ResponderCb)csr_opr_lock) < 0) {
        link_dprintf("add_responder() failed(errno=%x)\n", errnoGet());
        goto fail;
    }

    linkResponderTaskId = taskSpawn(linkResponderTaskName,
                                    linkResponderTaskPriority,
                                    linkResponderTaskOptions,
                                    linkResponderTaskStackSize,
                                    linkResponderMain,
                                    (void *)linkResponderTaskName,
                                    max_msgs, 0, 0, 0, 0, 0, 0, 0, 0);
    if (linkResponderTaskId == -1) {
        link_dprintf("linkResponderTaskCreate: taskSpawn:0x%x\n", errnoGet());
        goto fail;
    }
    return 0;

fail:
    link_dprintf("linkResponderTaskCreate() failed\n");
    linkResponderTaskDelete();
    return -1;
}

static void linkResponderMain(void *arg)
{
    const char *name = (const char *)arg;
    Packet *ent;

    for (;;) {
        if (msgQReceive(linkResponderMsgQ, &ent, 4, -1) == -1) {
            link_err_print(3266, "msgQReceive", (u_int)linkResponderMsgQ);
            break;
        }
        ASSERT_AT(ent, "ent", "LinkCsr.c", 3269);
        log_rx_packet(ent);

        if ((ent->pkt->w0.raw & 0xf0) == 0xa0) {
            link_vprintf("async stream detected !!\n");
            free_blk(ent);
            continue;
        }
        if ((ent->pkt->w1.raw & 0x003f0000U) == 0x003f0000U) {
            link_vprintf("src node-id is broadcast !!\n");
            free_blk(ent);
            continue;
        }
        if (ent->ack >= 3) {
            free_blk(ent);
            continue;
        }
        ent = call_obj(ent);
        if (ent != NULL) {
            ent->flags = 0;
            if (tr_enqueue_tx_res(ent) == -1)
                tr_complete_pkt(ent, 0);
        }
    }

    link_dprintf("%s: exiting\n", name);
    linkResponderTaskId = -1;
    linkResponderTaskDelete();
}
