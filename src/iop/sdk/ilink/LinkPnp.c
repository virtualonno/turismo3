#include "iop/types.h"
#include "iop/thevent.h"
#include "iop/sysclib.h"
#include "iop/vxcompat.h"

/* External i.LINK transaction and ROM functions */
extern int sce1394TrAlloc(int a, int b);
extern int sce1394TrFree(int tr);
extern int sce1394TrSet(int tr, int cmd, int val);
extern int sce1394TrWrite(int tr, u_int addr_hi, u_int addr_lo, int len, void *buf);
extern int sce1394TrRead(int tr, u_int addr_hi, u_int addr_lo, int len, void *buf);
extern int sce1394SbReset(int flag);
extern int sce1394SbGenNumber(void);
extern int sce1394SbNodeId(void);
extern int sce1394SbNodeCount(void);
extern int sce1394SbEui64(u_int *eui64);
extern int sce1394RomAddLeaf(u_int crc, int crc_len, u_int *data);

#define ROM_CACHE_SIZE  256
#define MAX_NODES       63
#define MAX_UNITS       8

#define BSWAP32(x) ((((x) >> 8) & 0xff00) | (((x) & 0xff00) << 8) | ((x) << 24) | ((x) >> 24))

typedef struct UnitInfo {
    u_int off;
    int spec_id;
    int sw_vers;
} UnitInfo;

typedef struct NodeInfo {
    int state;
    int retry;
    int node_id;
    int crc_len;
    u_int crc;
    int read_off;
    int read_nquad;
    int max_speed;
    u_int hdr;
    u_int *rom_cache;
    u_int *valid_mask;
    int num_units;
    UnitInfo units[MAX_UNITS];
} NodeInfo;

/* Initialized PnP state */
static int rom_gen = 0;
static int pnp_tr = -1;
static int pnp_ef = -1;

/* File-scope PnP state */
static NodeInfo *highest_alive_node;

/* Shared PnP node table */
int node_info_valid __asm__("cmn_60_node_info_valid");
NodeInfo node_info[MAX_NODES] __asm__("cmn_61_node_info");

static int pnp_tr_read(int node_id, int off, int nquad, u_int *buf);

void pnp_free(void)
{
    int i;

    rom_gen = 0;
    if (pnp_ef > 0) {
        DeleteEventFlag(pnp_ef);
        pnp_ef = -1;
    }
    if (pnp_tr > 0) {
        sce1394TrFree(pnp_tr);
        pnp_tr = -1;
    }
    for (i = 0; i < MAX_NODES; i++) {
        node_info[i].state = 0;
        if (node_info[i].rom_cache != NULL) {
            sys_free(node_info[i].rom_cache);
            node_info[i].rom_cache = NULL;
        }
    }
}

static int pnp_init(void)
{
    struct EventFlagParam param;
    int i, j;

    if (pnp_ef <= 0) {
        param.attr = EA_MULTI;
        param.initPattern = 1;
        param.option = 0;
        pnp_ef = CreateEventFlag(&param);
        if (pnp_ef <= 0)
            return pnp_ef;
    }
    if (pnp_tr <= 0) {
        pnp_tr = sce1394TrAlloc(0, 0);
        if (pnp_tr <= 0) {
            link_dprintf("iLinkTrAlloc(): failed\n");
            pnp_free();
            return pnp_tr;
        }
    }
    rom_gen = sce1394SbGenNumber();
    i = sce1394TrSet(pnp_tr, 1, rom_gen);
    if (i < 0)
        return i;
    sce1394TrSet(pnp_tr, 3, 0);
    sce1394TrSet(pnp_tr, 4, 0);

    for (i = 0; i < MAX_NODES; i++) {
        node_info[i].state = 2;
        node_info[i].node_id = i | 0xffc0;
        node_info[i].retry = 4;
        node_info[i].crc_len = 0;
        node_info[i].crc = 0;
        node_info[i].read_off = 0;
        node_info[i].read_nquad = 1;
        node_info[i].max_speed = -1;
        node_info[i].hdr = 0;
        if (node_info[i].rom_cache != NULL)
            sys_free(node_info[i].rom_cache);
        node_info[i].rom_cache = NULL;
        node_info[i].num_units = 0;
        for (j = 0; j < MAX_UNITS; j++) {
            node_info[i].units[j].off = 0;
            node_info[i].units[j].spec_id = -1;
            node_info[i].units[j].sw_vers = -1;
        }
    }
    node_info_valid = 0;
    highest_alive_node = NULL;
    return 0;
}

static int pnp_create_ef(void)
{
    struct EventFlagParam param;

    param.attr = EA_MULTI;
    param.initPattern = 1;
    param.option = 0;
    pnp_ef = CreateEventFlag(&param);
    if (pnp_ef <= 0)
        return pnp_ef;
}

static int pnp_lock(void)
{
    u_long respat;
    int ret;

    if (pnp_ef <= 0) {
        ret = pnp_create_ef();
        if (ret < 0)
            return ret;
    }
    return WaitEventFlag(pnp_ef, 1, WEF_OR | WEF_CLEAR, &respat);
}

static int pnp_unlock(void)
{
    int ret;

    if (pnp_ef <= 0) {
        ret = pnp_create_ef();
        if (ret < 0)
            return ret;
    }
    return SetEventFlag(pnp_ef, 1);
}

static int pnp_read_header(NodeInfo *ni)
{
    int ret;

    ni->hdr = 0;
    sce1394TrSet(pnp_tr, 2, ni->node_id);
    ret = sce1394TrRead(pnp_tr, 0xffff, 0xf0000400, 4, &ni->hdr);
    if (ret < 0) {
        switch (ret) {
        case -1021:
            return ret;
        case -1023:
            ni->state = 4;
            break;
        case -1027:
        case -1026:
        case -1025:
        case -1024:
            ni->state = 2;
            break;
        default:
            ni->state = -1;
            return ret;
        }
    } else {
        if (ni->hdr != 0) {
            u_int info_len;

            ni->hdr = BSWAP32(ni->hdr);
            if (ni->rom_cache != NULL)
                sys_free(ni->rom_cache);
            info_len = ni->hdr >> 24;
            if (info_len != 4) {
                ni->state = 0;
                return 0;
            }
            ni->crc_len = (ni->hdr >> 16) & 0xff;
            ni->crc = (u_short)ni->hdr;
            if (ni->crc_len < 4) {
                ni->state = 0;
                return 0;
            }
            ni->rom_cache = sys_malloc(1056);
            if (ni->rom_cache == NULL) {
                ni->state = 0;
                return -1002;
            }
            bzero(ni->rom_cache, 1056);
            ni->valid_mask = ni->rom_cache + ROM_CACHE_SIZE;
            ni->valid_mask[ni->read_off / 32] |= 1 << (ni->read_off % 32);
            ni->rom_cache[ni->read_off++] = ni->hdr;
            ni->state = 1;
            node_info->retry = info_len;
            return 1;
        }
        ni->state = 4;
    }

    if (ni->state == 2) {
        if (--ni->retry < 0) {
            ni->state = -1;
            return 0;
        }
    }
    if (ni->state == 4) {
        if (--ni->retry < 0) {
            ni->state = 0;
            return 0;
        }
    }
    return 1;
}

static int pnp_read_rom(NodeInfo *ni)
{
    u_int *p;
    u_int addr;
    int ret;
    int i;

    addr = 0xf0000400 + ni->read_off * 4;
    p = &ni->rom_cache[ni->read_off];
    sce1394TrSet(pnp_tr, 2, ni->node_id);
    ret = sce1394TrRead(pnp_tr, 0xffff, addr, ni->read_nquad * 4, p);
    if (ret < 0) {
        switch (ret) {
        case -1021:
            return ret;
        case -1027:
        case -1026:
        case -1025:
        case -1024:
        case -1023:
            ni->state = 4;
            break;
        default:
            ni->state = 4;
            break;
        }
        return 1;
    }
    ret /= sizeof(u_int);
    for (i = 0; i < ret; i++) {
        *p = BSWAP32(*p);
        p++;
        ni->valid_mask[ni->read_off / 32] |= 1 << (ni->read_off % 32);
        ni->read_off++;
    }
    if (ni->read_off > ni->crc_len) {
        if (sce1394RomAddLeaf(ni->crc, ni->crc_len, &ni->rom_cache[1]) != 0)
            link_dprintf("BAD CRC:  0x%02x:\n", ni->node_id);
        ni->state = 3;
        ni->read_off = 0;
    }
    return 1;
}

static int pnp_probe_speed(NodeInfo *ni)
{
    u_int dummy = 0;
    u_int addr = 0xf0000000;
    int spd;
    int retry;

    sce1394TrSet(pnp_tr, 2, ni->node_id);
    for (spd = 5; spd > 0; spd--) {
        if (sce1394TrSet(pnp_tr, 3, spd) < 0)
            continue;
        for (retry = 0; retry < 1; retry++) {
            if (sce1394TrWrite(pnp_tr, 0xffff, addr, 4, &dummy) >= 0)
                goto done;
        }
    }
done:
    sce1394TrSet(pnp_tr, 3, 0);
    ni->max_speed = spd;
    return spd;
}

static int pnp_read_quadlet(NodeInfo *ni, int off, u_int *val)
{
    int ret;

    if (off >= ROM_CACHE_SIZE) {
        ret = pnp_tr_read(ni->node_id, off, 1, val);
    } else if (ni->valid_mask[off / 32] & (1 << (off % 32))) {
        *val = ni->rom_cache[off];
        ret = 1;
    } else {
        ret = pnp_tr_read(ni->node_id, off, 1, val);
        if (ret > 0) {
            ni->rom_cache[off] = *val;
            ni->valid_mask[off / 32] |= 1 << (off % 32);
        }
    }
    return ret;
}

static int pnp_read_leaf(NodeInfo *ni, int off)
{
    u_int quad;
    int len;
    int ret;

    ret = pnp_read_quadlet(ni, off, &quad);
    if (ret < 0)
        return ret;
    off++;
    len = quad >> 16;
    while (--len >= 0) {
        ret = pnp_read_quadlet(ni, off, &quad);
        if (ret < 0)
            return ret;
        off++;
    }
    return 0;
}

static void pnp_add_unit(NodeInfo *ni, u_int off)
{
    ni->units[ni->num_units].off = off;
    ni->num_units++;
}

static void pnp_set_unit_entry(NodeInfo *ni, u_int entry)
{
    switch (entry >> 24) {
    case 0x12:
        ni->units[ni->num_units - 1].spec_id = entry & 0xffffff;
        break;
    case 0x13:
        ni->units[ni->num_units - 1].sw_vers = entry & 0xffffff;
        break;
    }
}

static int pnp_parse_dir(NodeInfo *ni, int off, int key)
{
    u_int quad;
    int len;
    int ret;

    ret = pnp_read_quadlet(ni, off, &quad);
    if (ret < 0)
        return ret;
    if (key == 0xd1)
        pnp_add_unit(ni, off);
    len = quad >> 16;
    off++;
    while (--len >= 0) {
        ret = pnp_read_quadlet(ni, off, &quad);
        if (ret < 0)
            return ret;
        switch (quad >> 30) {
        case 0:
            if (key == 0xd1)
                pnp_set_unit_entry(ni, quad);
            break;
        case 1:
            break;
        case 2:
            quad &= 0xffffff;
            ret = pnp_read_leaf(ni, off + quad);
            break;
        case 3:
            ret = pnp_parse_dir(ni, (off + quad) & 0xffffff, quad >> 24);
            break;
        }
        if (ret < 0)
            return ret;
        off++;
    }
    if (key == 0)
        ni->state = 5;
    return 0;
}

static int pnp_scan(void)
{
    int n_nodes;
    int active;
    int i;
    NodeInfo *ni;
    int ret;

restart:
    if (pnp_init() != 0)
        return -1;
    n_nodes = sce1394SbNodeCount();
    if (n_nodes == 0) {
        sce1394SbReset(0);
        n_nodes = sce1394SbNodeCount();
        if (n_nodes == 0)
            return -1;
    }

    do {
        active = 0;
        ni = node_info;
        for (i = n_nodes; --i >= 0; ni++) {
            if (ni->state == 5) {
                highest_alive_node = ni;
                continue;
            } else if (ni->state == -1) {
                continue;
            } else if (ni->state == 0) {
                continue;
            } else if (ni->state == 1) {
                ret = pnp_read_rom(ni);
            } else if (ni->state == 3) {
                highest_alive_node = ni;
                ret = pnp_parse_dir(ni, 5, 0);
            } else {
                ret = pnp_read_header(ni);
            }
            if (ret > 0) {
                active += ret;
            } else if (ret == -1021) {
                link_dprintf("SCAN ABORTED\n");
                goto restart;
            }
        }
    } while (active > 0);

    if (active == 0) {
        link_dprintf("SCAN DONE\n");
        node_info_valid = 1;
    }
    for (i = 0; i < n_nodes; i++) {
        if (node_info[i].state != -1)
            pnp_probe_speed(&node_info[i]);
    }
    if (rom_gen != sce1394SbGenNumber())
        goto restart;
    return node_info_valid ? 0 : -1;
}

static int pnp_find_node(u_int *eui64)
{
    u_int pad[2];
    NodeInfo *ni;

    (void)pad;
    if (!node_info_valid || rom_gen != sce1394SbGenNumber()) {
        if (pnp_scan() != 0)
            return -1;
    }
    for (ni = node_info; ni <= highest_alive_node; ni++) {
        if ((ni->state == 3 || ni->state == 5) && ni->rom_cache != NULL) {
            if (ni->rom_cache[3] == eui64[0] && ni->rom_cache[4] == eui64[1])
                return ni->node_id;
        }
    }
    return -1;
}

static int pnp_find_unit(int index, int spec_id, int sw_vers, u_int *unit_off)
{
    NodeInfo *ni;
    int found;
    int i;

    if (!node_info_valid || rom_gen != sce1394SbGenNumber()) {
        if (pnp_scan() != 0)
            return -1;
    }
    found = 0;
    for (ni = node_info; ni <= highest_alive_node; ni++) {
        if (ni->state != 3 && ni->state != 5)
            continue;
        if (spec_id == -1) {
            if (ni->num_units == 0) {
                if (found == index)
                    return ni->node_id;
                found++;
            }
        } else {
            for (i = 0; i < ni->num_units; i++) {
                if (ni->units[i].spec_id == spec_id && ni->units[i].sw_vers == sw_vers) {
                    if (found == index) {
                        *unit_off = ni->units[i].off;
                        return ni->node_id;
                    }
                    found++;
                }
            }
        }
    }
    return -1;
}

static int pnp_eui64(int node, u_int *eui64)
{
    if (node == 63)
        return sce1394SbEui64(eui64);
    if (!node_info_valid || rom_gen != sce1394SbGenNumber()) {
        if (pnp_scan() != 0)
            return -1;
    }
    if (node_info[node].state != 3 && node_info[node].state != 5)
        return -1;
    eui64[0] = node_info[node].rom_cache[3];
    eui64[1] = node_info[node].rom_cache[4];
    return 0;
}

static int pnp_max_speed(int node)
{
    if (!node_info_valid || rom_gen != sce1394SbGenNumber()) {
        if (pnp_scan() != 0)
            return -1;
    }
    return node_info[node].max_speed;
}

static int pnp_decode_max_rec(int max_rec)
{
    if (max_rec >= 14)
        max_rec = 0;
    if (max_rec != 0)
        max_rec = 1 << (max_rec + 1);
    return max_rec;
}

static int pnp_max_rec(int node)
{
    if (!node_info_valid || rom_gen != sce1394SbGenNumber()) {
        if (pnp_scan() != 0)
            return -1;
    }
    if (node_info[node].state != 3 && node_info[node].state != 5)
        return -1;
    return pnp_decode_max_rec((node_info[node].rom_cache[2] >> 12) & 0xf);
}

static int pnp_unit(int node)
{
    if (!node_info_valid || rom_gen != sce1394SbGenNumber()) {
        if (pnp_scan() != 0)
            return -1;
    }
    if (node_info[node].state != 3 && node_info[node].state != 5)
        return -1;
    return (node_info[node].rom_cache[2] >> 24) & 0xff;
}

static int pnp_tr_read(int node_id, int off, int nquad, u_int *buf)
{
    int old_gen;
    int total = 0;
    int retry = 4;
    int ret;
    int i;

    off *= 4;
    old_gen = sce1394TrSet(pnp_tr, 1, rom_gen);
    sce1394TrSet(pnp_tr, 2, node_id);
    sce1394TrSet(pnp_tr, 4, 4);
    while (nquad > 0) {
        ret = sce1394TrRead(pnp_tr, 0xffff, 0xf0000400 + off, nquad * 4, buf);
        if (ret >= 0) {
            off += ret;
            total += ret;
            ret /= sizeof(u_int);
            for (i = 0; i < ret; i++) {
                buf[i] = BSWAP32(buf[i]);
            }
            buf += ret;
            nquad -= ret;
        } else {
            if (--retry < 0) {
                total = ret;
                break;
            }
        }
    }
    sce1394TrSet(pnp_tr, 4, 0);
    sce1394TrSet(pnp_tr, 1, old_gen);
    return total;
}

static int pnp_read_cache(int node, int off, int nquad, u_int *buf)
{
    if (!(off >= 0 && off < ROM_CACHE_SIZE && off + nquad <= ROM_CACHE_SIZE))
        assert_fail("off >= 0 && off < ROM_CACHE_SIZE && off + nquad <= ROM_CACHE_SIZE",
                    "LinkPnp.c", 832);
    if (!node_info_valid || rom_gen != sce1394SbGenNumber()) {
        if (pnp_scan() != 0)
            return -1;
    }
    if (node_info[node].rom_cache == NULL)
        return -1;
    bcopy(&node_info[node].rom_cache[off], buf, nquad * 4);
    return nquad;
}

void pnp_dump(int count)
{
    int i, j;

    link_dprintf("rom gen number = 0x%08x\n", rom_gen);
    if (!node_info_valid)
        link_dprintf("node_info is not valid\n");
    link_dprintf("highest alive node = 0x%04x\n", highest_alive_node->node_id);
    for (i = 0; i < count; i++) {
        link_dprintf("node 0x%02x: %d: ", node_info[i].node_id, node_info[i].state);
        if (node_info[i].state == 5 || node_info[i].state == 3) {
            link_dprintf("spd = %d: 0x%08x:%08x\n",
                         node_info[i].max_speed,
                         node_info[i].rom_cache[3],
                         node_info[i].rom_cache[4]);
            if (node_info[i].num_units == 0) {
                link_dprintf("\tno unit-dir\n");
            } else {
                link_dprintf("\tunit\tspec:vers\toff\n");
                for (j = 0; j < node_info[i].num_units; j++) {
                    link_dprintf("\t%d\t0x%06x:%06x\t0x%0x\n",
                                 j,
                                 node_info[i].units[j].spec_id,
                                 node_info[i].units[j].sw_vers,
                                 node_info[i].units[j].off);
                }
            }
        } else if (node_info[i].state == 0) {
            link_dprintf("no ROM or bad CRC\n");
        } else if (node_info[i].state == -1) {
            link_dprintf("no LINK\n");
        } else {
            link_dprintf("\n");
        }
    }
}

int sce1394CrFindNode(u_int *eui64)
{
    u_int local_eui64[2];
    int ret;

    if (eui64 == NULL) {
        ret = sce1394SbEui64(local_eui64);
        if (ret < 0)
            return ret;
        eui64 = local_eui64;
    }
    pnp_lock();
    ret = pnp_find_node(eui64);
    pnp_unlock();
    return ret;
}

int sce1394CrFindUnit(int index, int spec_id, int sw_vers, u_int *unit_off)
{
    u_int dummy_off;
    int ret;

    if (unit_off == NULL)
        unit_off = &dummy_off;
    pnp_lock();
    ret = pnp_find_unit(index, spec_id, sw_vers, unit_off);
    pnp_unlock();
    return ret;
}

int sce1394CrEui64(int node_id, u_int *eui64)
{
    int ret;

    if (node_id < 0 || eui64 == NULL)
        return -1006;
    pnp_lock();
    if (node_id >= 0xffc0 && node_id <= 0xffff)
        ret = pnp_eui64(node_id & 0x3f, eui64);
    else
        ret = pnp_tr_read(node_id, 12, 2, eui64);
    pnp_unlock();
    return ret;
}

int sce1394CrMaxSpeed(int node_id)
{
    int ret;

    if (node_id < 0)
        return -1006;
    pnp_lock();
    if (node_id >= 0xffc0 && node_id <= 0xffff)
        ret = pnp_max_speed(node_id & 0x3f);
    else
        ret = 0;
    pnp_unlock();
    return ret;
}

int sce1394CrMaxRec(int node_id)
{
    int ret;

    if (node_id < 0)
        return -1006;
    pnp_lock();
    if (node_id >= 0xffc0 && node_id <= 0xffff) {
        ret = pnp_max_rec(node_id & 0x3f);
    } else {
        u_int quad = 0;
        ret = pnp_tr_read(node_id, 8, 1, &quad);
        if (ret > 0)
            ret = pnp_decode_max_rec((quad >> 12) & 0xf);
    }
    pnp_unlock();
    return ret;
}

int sce1394CrUnit(int node_id)
{
    int ret;

    if (node_id < 0)
        return -1006;
    pnp_lock();
    if (node_id >= 0xffc0 && node_id <= 0xffff)
        ret = pnp_unit(node_id & 0x3f);
    else
        ret = -1001;
    pnp_unlock();
    return ret;
}

int sce1394CrUnitDirectory(int node_id, u_int off, int nquad, void *buf)
{
    int ret;
    u_int n = nquad;
    u_int *p = (u_int *)buf;

    pnp_lock();
    if (node_id == 0xffff) {
        ret = sce1394SbNodeId();
        if (ret >= 0) {
            ret = pnp_tr_read(ret | 0xffc0, off, n, p);
        }
    } else if (node_id >= 0xffc0 && node_id <= 0xffff && off < ROM_CACHE_SIZE) {
        if (off + n > ROM_CACHE_SIZE) {
            int r;
            r = pnp_read_cache(node_id & 0x3f, off, ROM_CACHE_SIZE - off, p);
            if (r <= 0)
                return r;
            pnp_tr_read(node_id, off + r, n - r, p + r);
        } else {
            ret = pnp_read_cache(node_id & 0x3f, off, n, p);
        }
    } else {
        ret = pnp_tr_read(node_id, off, n, p);
    }
    pnp_unlock();
    return ret;
}

int sce1394CrRead(void)
{
    int old_gen;

    pnp_lock();
    old_gen = rom_gen;
    rom_gen = 0;
    node_info_valid = 0;
    pnp_unlock();
    return old_gen;
}

int sce1394CrGenNumber(void)
{
    int gen;

    pnp_lock();
    gen = rom_gen;
    if (gen != sce1394SbGenNumber())
        pnp_scan();
    pnp_unlock();
    return rom_gen;
}
