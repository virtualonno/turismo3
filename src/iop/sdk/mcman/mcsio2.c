#include "sdk/mcman/mcman_internal.h"

static u_char sio2_cmd_tbl[18][2] = {
    { 0x11, 0x04 },
    { 0x12, 0x04 },
    { 0x21, 0x09 },
    { 0x22, 0x09 },
    { 0x23, 0x09 },
    { 0x24, 0x86 },
    { 0x25, 0x04 },
    { 0x26, 0x0d },
    { 0x27, 0x05 },
    { 0x28, 0x05 },
    { 0x42, 0x86 },
    { 0x43, 0x86 },
    { 0x81, 0x04 },
    { 0x82, 0x04 },
    { 0x42, 0x06 },
    { 0x43, 0x06 },
    { 0xbf, 0x05 },
    { 0xf3, 0x05 },
};

static u_char xortable[256] = {
    0x00, 0x87, 0x96, 0x11, 0xa5, 0x22, 0x33, 0xb4, 0xb4, 0x33, 0x22, 0xa5, 0x11, 0x96, 0x87, 0x00,
    0xc3, 0x44, 0x55, 0xd2, 0x66, 0xe1, 0xf0, 0x77, 0x77, 0xf0, 0xe1, 0x66, 0xd2, 0x55, 0x44, 0xc3,
    0xd2, 0x55, 0x44, 0xc3, 0x77, 0xf0, 0xe1, 0x66, 0x66, 0xe1, 0xf0, 0x77, 0xc3, 0x44, 0x55, 0xd2,
    0x11, 0x96, 0x87, 0x00, 0xb4, 0x33, 0x22, 0xa5, 0xa5, 0x22, 0x33, 0xb4, 0x00, 0x87, 0x96, 0x11,
    0xe1, 0x66, 0x77, 0xf0, 0x44, 0xc3, 0xd2, 0x55, 0x55, 0xd2, 0xc3, 0x44, 0xf0, 0x77, 0x66, 0xe1,
    0x22, 0xa5, 0xb4, 0x33, 0x87, 0x00, 0x11, 0x96, 0x96, 0x11, 0x00, 0x87, 0x33, 0xb4, 0xa5, 0x22,
    0x33, 0xb4, 0xa5, 0x22, 0x96, 0x11, 0x00, 0x87, 0x87, 0x00, 0x11, 0x96, 0x22, 0xa5, 0xb4, 0x33,
    0xf0, 0x77, 0x66, 0xe1, 0x55, 0xd2, 0xc3, 0x44, 0x44, 0xc3, 0xd2, 0x55, 0xe1, 0x66, 0x77, 0xf0,
    0xf0, 0x77, 0x66, 0xe1, 0x55, 0xd2, 0xc3, 0x44, 0x44, 0xc3, 0xd2, 0x55, 0xe1, 0x66, 0x77, 0xf0,
    0x33, 0xb4, 0xa5, 0x22, 0x96, 0x11, 0x00, 0x87, 0x87, 0x00, 0x11, 0x96, 0x22, 0xa5, 0xb4, 0x33,
    0x22, 0xa5, 0xb4, 0x33, 0x87, 0x00, 0x11, 0x96, 0x96, 0x11, 0x00, 0x87, 0x33, 0xb4, 0xa5, 0x22,
    0xe1, 0x66, 0x77, 0xf0, 0x44, 0xc3, 0xd2, 0x55, 0x55, 0xd2, 0xc3, 0x44, 0xf0, 0x77, 0x66, 0xe1,
    0x11, 0x96, 0x87, 0x00, 0xb4, 0x33, 0x22, 0xa5, 0xa5, 0x22, 0x33, 0xb4, 0x00, 0x87, 0x96, 0x11,
    0xd2, 0x55, 0x44, 0xc3, 0x77, 0xf0, 0xe1, 0x66, 0x66, 0xe1, 0xf0, 0x77, 0xc3, 0x44, 0x55, 0xd2,
    0xc3, 0x44, 0x55, 0xd2, 0x66, 0xe1, 0xf0, 0x77, 0x77, 0xf0, 0xe1, 0x66, 0xd2, 0x55, 0x44, 0xc3,
    0x00, 0x87, 0x96, 0x11, 0xa5, 0x22, 0x33, 0xb4, 0xb4, 0x33, 0x22, 0xa5, 0x11, 0x96, 0x87, 0x00,
};

static u_char sio2_inbuf[11][144];
static u_char sio2_outbuf[11][144];

static int mcman_secr_cmd_handler(int port, int slot, void *buf);
static int mcman_secr_devid_handler(int port, int slot);

void mcman_sio2_init_transfer(int port, int slot)
{
    int arg[8];

    arg[0] = -1;
    arg[1] = -1;
    arg[2] = -1;
    arg[3] = -1;
    arg[(port & 1) + 2] = slot;
    sio2_mc_transfer_init();
    sio2_mtap_change_slot(arg);
}

void mcman_sio2_end_transfer(void)
{
    sio2_transfer_reset();
}

void mcman_init_sio2(void)
{
    int i;

    mcman_wmemset(&mcman_3_sio2td, sizeof(mcman_3_sio2td), 0);

    for (i = 2; i < 4; i++) {
        sio2_port_ctrl1_t *c1 = &mcman_3_sio2td.port_ctrl1[i];
        sio2_port_ctrl2_t *c2 = &mcman_3_sio2td.port_ctrl2[i];
        c1->b0 = 5;
        c1->b1 = 4;
        c1->b2 = 2;
        c1->b3 = 0xff;
        c2->b2 = 5;
        c2->h0 = 0xffff;
        c2->bits24_25 = 0;
    }

    mcman_3_sio2td.in_dma.addr = sio2_inbuf;
    mcman_3_sio2td.out_dma.addr = sio2_outbuf;
    mcman_3_sio2td.out_dma.size = 36;
    mcman_3_sio2td.in_dma.size = 36;

    SecrSetMcCommandHandler(mcman_secr_cmd_handler);
    SecrSetMcDevIDHandler(mcman_secr_devid_handler);
}

static void mcman_sio2_cmd(int port, int slot, int cmd, u_int arg)
{
    int count;
    sio2_regdata_t *reg;
    u_char *buf;
    int len;

    if (cmd == -1) {
        mcman_3_sio2td.in_dma.count = 0;
        return;
    }

    count = mcman_3_sio2td.in_dma.count;
    if (count >= 11)
        return;

    if (cmd == -2) {
        mcman_3_sio2td.regdata[count].word = 0;
        mcman_3_sio2td.out_dma.count = mcman_3_sio2td.in_dma.count;
        return;
    }

    mcman_3_sio2td.in_dma.count = count + 1;
    reg = &mcman_3_sio2td.regdata[count];
    reg->word = (((port & 1) + 2) & 3) | 0x70;
    reg->word = reg->word | (sio2_cmd_tbl[cmd][1] << 18) | (sio2_cmd_tbl[cmd][1] << 8);

    buf = sio2_inbuf[count];
    buf[0] = 0x81;
    buf[1] = sio2_cmd_tbl[cmd][0];

    switch (cmd) {
    case 2:
    case 3:
    case 4:
        buf[2] = arg;
        buf[3] = arg >> 8;
        buf[4] = arg >> 16;
        buf[5] = arg >> 24;
        buf[6] = mcman_calcedc(&buf[2], 4);
        break;
    case 11:
        buf[2] = 0x80;
        break;
    case 10:
        buf[2] = 0x80;
        memcpy(&buf[3], (void *)arg, 128);
        buf[131] = mcman_calcedc((void *)arg, 128);
        break;
    case 14:
        buf[2] = mcman_calc_eccsize(port, slot);
        memcpy(&buf[3], (void *)arg, buf[2]);
        buf[buf[2] + 3] = mcman_calcedc((void *)arg, buf[2]);
        len = sio2_cmd_tbl[cmd][1] + buf[2];
        reg->bits.out_len = len;
        reg->bits.in_len = len;
        break;
    case 15:
        buf[2] = mcman_calc_eccsize(port, slot);
        len = sio2_cmd_tbl[cmd][1] + buf[2];
        reg->bits.out_len = len;
        reg->bits.in_len = len;
        break;
    case 8:
        buf[2] = 0x55;
        break;
    case 1:
        buf[2] = 0;
        break;
    case 5:
    case 16:
        buf[2] = arg;
        break;
    default:
        break;
    }
}

static int mcman_probe_card(int port, int slot)
{
    int retries;

    mcman_sio2_cmd(port, slot, -1, 0);
    mcman_sio2_cmd(port, slot, 0, 0);
    mcman_sio2_cmd(port, slot, -2, 0);

    for (retries = 0; retries < 5; retries++) {
        mcman_sio2_init_transfer(port, slot);
        sio2_transfer((sio2_transfer_data_t *)&mcman_3_sio2td);
        mcman_sio2_end_transfer();
        if ((mcman_3_sio2td.stat6c & 0xf000) == 0x1000) {
            if (sio2_outbuf[0][3] != 0x66)
                return 0;
        }
    }

    return -1;
}

int McEraseBlock(int port, int slot, int block, void **pagebuf, void *eccbuf)
{
    MCDevInfo *mcdi = &mcman_2_devinfos[port][slot];
    int i, j;

    mcman_sio2_cmd(port, slot, -1, 0);
    mcman_sio2_cmd(port, slot, 2, block * mcdi->pages_per_block);
    mcman_sio2_cmd(port, slot, 13, 0);
    mcman_sio2_cmd(port, slot, -2, 0);

    for (i = 0; i < 5; i++) {
        mcman_sio2_init_transfer(port, slot);
        sio2_transfer((sio2_transfer_data_t *)&mcman_3_sio2td);
        mcman_sio2_end_transfer();
        if ((mcman_3_sio2td.stat6c & 0xf000) == 0x1000) {
            if (sio2_outbuf[0][8] == 0x55 && sio2_outbuf[1][3] == 0x55)
                break;
        }
    }
    if (i >= 5)
        return -1;

    if (pagebuf != NULL && eccbuf != NULL) {
        mcman_wmemset(eccbuf, 32, 0);
        for (j = 0; j < mcdi->pages_per_block; j++) {
            u_char *p_ecc = (u_char *)eccbuf + (j * mcdi->pagesize) / 32;
            for (i = 0; i < mcdi->pagesize; i += 128, p_ecc += 3) {
                if (pagebuf[j] != NULL) {
                    McDataChecksum((u_char *)pagebuf[j] + i, p_ecc);
                }
            }
        }
    }

    mcman_sio2_cmd(port, slot, -1, 0);
    mcman_sio2_cmd(port, slot, 1, 0);
    mcman_sio2_cmd(port, slot, -2, 0);

    for (i = 0; i < 100; i++) {
        mcman_sio2_init_transfer(port, slot);
        sio2_transfer((sio2_transfer_data_t *)&mcman_3_sio2td);
        mcman_sio2_end_transfer();
        if ((mcman_3_sio2td.stat6c & 0xf000) == 0x1000) {
            if (sio2_outbuf[0][3] == 0x55)
                return 0;
        }
    }

    if (sio2_outbuf[0][3] == 0x66)
        return -8;
    return -2;
}

int McWritePage(int port, int slot, int page, void *pagebuf, void *eccbuf)
{
    int retries;
    int i;
    int pagesize = mcman_2_devinfos[port][slot].pagesize;

    for (retries = 0; retries < 5; retries++) {
        if (retries != 0)
            mcman_probe_card(port, slot);

        mcman_sio2_cmd(port, slot, -1, 0);
        mcman_sio2_cmd(port, slot, 3, page);
        for (i = 0; i < pagesize; i += 128) {
            mcman_sio2_cmd(port, slot, 10, (u_int)((u_char *)pagebuf + i));
        }
        if (mcman_2_devinfos[port][slot].cardflags & 1) {
            mcman_sio2_cmd(port, slot, 14, (u_int)eccbuf);
        }
        mcman_sio2_cmd(port, slot, -2, 0);

        mcman_sio2_init_transfer(port, slot);
        sio2_transfer((sio2_transfer_data_t *)&mcman_3_sio2td);
        mcman_sio2_end_transfer();

        if ((mcman_3_sio2td.stat6c & 0xf000) != 0x1000)
            continue;
        if (sio2_outbuf[0][8] != 0x55)
            continue;

        for (i = 0; i < pagesize / 128; i++) {
            if (sio2_outbuf[i + 1][133] != 0x55)
                break;
        }
        if (i < pagesize / 128)
            continue;

        if (mcman_2_devinfos[port][slot].cardflags & 1) {
            if (sio2_outbuf[i + 1][mcman_calc_eccsize(port, slot) + 5] != 0x55)
                continue;
        }

        mcman_sio2_cmd(port, slot, -1, 0);
        mcman_sio2_cmd(port, slot, 12, 0);
        mcman_sio2_cmd(port, slot, -2, 0);

        mcman_sio2_init_transfer(port, slot);
        sio2_transfer((sio2_transfer_data_t *)&mcman_3_sio2td);
        mcman_sio2_end_transfer();

        if ((mcman_3_sio2td.stat6c & 0xf000) != 0x1000)
            continue;
        if (sio2_outbuf[0][3] == 0x55)
            return 0;
    }

    if (sio2_outbuf[0][3] == 0x66)
        return -8;
    return -2;
}

int mcman_readpage_ecc(int port, int slot, int page, void *buf, void *eccbuf)
{
    int count = mcman_2_devinfos[port][slot].pagesize / 128;
    int retries;
    int i;

    for (retries = 0; retries < 5; retries++) {
        if (mcman_probe_card(port, slot) != 0)
            continue;

        mcman_sio2_cmd(port, slot, -1, 0);
        mcman_sio2_cmd(port, slot, 4, page);
        for (i = 0; i < count; i++) {
            mcman_sio2_cmd(port, slot, 11, 0);
        }
        if (mcman_2_devinfos[port][slot].cardflags & 1) {
            mcman_sio2_cmd(port, slot, 15, 0);
        }
        mcman_sio2_cmd(port, slot, 12, 0);
        mcman_sio2_cmd(port, slot, -2, 0);

        mcman_3_sio2td.port_ctrl2[(port & 1) + 2].h0 = 0x7fff;
        mcman_sio2_init_transfer(port, slot);
        sio2_transfer((sio2_transfer_data_t *)&mcman_3_sio2td);
        mcman_sio2_end_transfer();
        mcman_3_sio2td.port_ctrl2[(port & 1) + 2].h0 = 0xffff;

        if ((mcman_3_sio2td.stat6c & 0xf000) != 0x1000)
            continue;
        if (sio2_outbuf[0][8] != 0x55)
            continue;
        if (sio2_outbuf[6][3] != 0x55)
            continue;

        for (i = 0; i < count; i++) {
            if ((u_char)mcman_calcedc(&sio2_outbuf[i + 1][4], 128) != sio2_outbuf[i + 1][132])
                break;
        }
        if (i < count)
            continue;

        for (i = 0; i < count; i++) {
            memcpy((u_char *)buf + i * 128, &sio2_outbuf[i + 1][4], 128);
        }
        memcpy(eccbuf, &sio2_outbuf[count + 1][4], mcman_calc_eccsize(port, slot));
        break;
    }

    if (retries >= 5)
        return -1;
    return 0;
}

int McReadPage(int port, int slot, int page, void *buf)
{
    u_char eccbuf[32];
    int count = mcman_2_devinfos[port][slot].pagesize / 128;
    int r = 0;
    int erased_val;
    int retries;
    int i;

    erased_val = 0;
    if (!(mcman_2_devinfos[port][slot].cardflags & 0x10))
        erased_val = 0xff;

    for (retries = 0; retries < 5; retries++) {
        if (mcman_readpage_ecc(port, slot, page, buf, eccbuf) != 0)
            continue;
        if (!(mcman_2_devinfos[port][slot].cardflags & 1))
            break;
        if (eccbuf[mcman_calc_eccsize(port, slot) - 1] == erased_val)
            break;

        r = 0;
        for (i = 0; i < count; i++) {
            int res = mcman_correctdata((u_char *)buf + i * 128, &eccbuf[i * 3]);
            if (res < r)
                r = res;
        }
        if (r == 0)
            break;
        if (retries == 4 && r >= -2)
            break;
    }

    if (retries >= 5) {
        if (r != 0)
            return -2;
        return -1;
    }
    return 0;
}

int McGetCardSpec(int port, int slot, short *pagesize, u_short *blocksize, int *cardsize, u_char *flags)
{
    int retries;
    u_char *p;

    mcman_sio2_cmd(port, slot, -1, 0);
    mcman_sio2_cmd(port, slot, 7, 0);
    mcman_sio2_cmd(port, slot, -2, 0);

    p = sio2_outbuf[0];
    for (retries = 0; retries < 5; retries++) {
        mcman_sio2_init_transfer(port, slot);
        sio2_transfer((sio2_transfer_data_t *)&mcman_3_sio2td);
        mcman_sio2_end_transfer();
        if ((mcman_3_sio2td.stat6c & 0xf000) == 0x1000) {
            if (p[12] == 0x55) {
                if (p[11] == (u_char)mcman_calcedc(&p[3], 8))
                    break;
            }
        }
    }

    if (retries == 5)
        return -1;

    *pagesize = p[3] + (p[4] << 8);
    *blocksize = p[5] + (p[6] << 8);
    *cardsize = p[7] + (p[8] << 8) + (p[9] << 16) + (p[10] << 24);
    *flags = p[2];
    return 0;
}

static int mcman_reset_auth(int port, int slot)
{
    mcman_sio2_cmd(port, slot, -1, 0);
    mcman_sio2_cmd(port, slot, 17, 0);
    mcman_sio2_cmd(port, slot, -2, 0);

    mcman_sio2_init_transfer(port, slot);
    sio2_transfer((sio2_transfer_data_t *)&mcman_3_sio2td);
    mcman_sio2_end_transfer();

    if ((mcman_3_sio2td.stat6c & 0xf000) != 0x1000)
        return -1;
    return 0;
}

int mcman_probePS2Card(int port, int slot)
{
    int retries;

    for (retries = 0; retries < 5; retries++) {
        mcman_sio2_cmd(port, slot, -1, 0);
        mcman_sio2_cmd(port, slot, 9, 0);
        mcman_sio2_cmd(port, slot, -2, 0);

        mcman_sio2_init_transfer(port, slot);
        sio2_transfer((sio2_transfer_data_t *)&mcman_3_sio2td);
        mcman_sio2_end_transfer();

        if ((mcman_3_sio2td.stat6c & 0xf000) == 0x1000) {
            if (sio2_outbuf[0][4] != 0x66)
                break;
        }
    }

    if (retries == 5)
        return -12;
    if (sio2_outbuf[0][3] == 0x55) {
        if (McGetFormat(port, slot) > 0)
            return 0;
        if (McGetFormat(port, slot) < 0)
            return -2;
    }
    return -13;
}

int mcman_probePS2Card2(int port, int slot)
{
    int retries;
    int r;

    if (mcman_probe_card(port, slot) == 0) {
        if (McGetFormat(port, slot) != 0)
            return 0;
    }

    if (mcman_reset_auth(port, slot) != 0)
        return -11;

    if (SecrAuthCard(port + 2, slot, mcman_secr_devid_handler(port, slot)) == 0)
        return -90;

    for (retries = 0; retries < 5; retries++) {
        mcman_sio2_cmd(port, slot, -1, 0);
        mcman_sio2_cmd(port, slot, 9, 0);
        mcman_sio2_cmd(port, slot, -2, 0);

        mcman_sio2_init_transfer(port, slot);
        sio2_transfer((sio2_transfer_data_t *)&mcman_3_sio2td);
        mcman_sio2_end_transfer();

        if ((mcman_3_sio2td.stat6c & 0xf000) == 0x1000) {
            if (sio2_outbuf[0][4] != 0x66)
                break;
        }
    }
    if (retries == 5)
        return -12;

    mcman_clearcache(port, slot);

    mcman_sio2_cmd(port, slot, -1, 0);
    mcman_sio2_cmd(port, slot, 8, 0);
    mcman_sio2_cmd(port, slot, -2, 0);

    for (retries = 0; retries < 5; retries++) {
        mcman_sio2_init_transfer(port, slot);
        sio2_transfer((sio2_transfer_data_t *)&mcman_3_sio2td);
        mcman_sio2_end_transfer();

        if ((mcman_3_sio2td.stat6c & 0xf000) == 0x1000) {
            if (sio2_outbuf[0][4] == 0x55)
                break;
        }
    }
    if (retries == 5)
        return -13;

    r = mcman_checkformat_ps2(port, slot);
    if (r == 0)
        return -1;
    if (r == -2)
        mcman_2_devinfos[port][slot].cardform = r;
    return r;
}

int McTestCard(int port, int slot, int page, void *buf)
{
    int r;

    r = SecrAuthCard(port + 2, slot, mcman_secr_devid_handler(port, slot));
    printf(" authentication %d \n", r);

    mcman_sio2_cmd(port, slot, -1, 0);
    mcman_sio2_cmd(port, slot, 4, page);
    mcman_sio2_cmd(port, slot, 11, 0);
    mcman_sio2_cmd(port, slot, 12, 0);
    mcman_sio2_cmd(port, slot, -2, 0);

    mcman_sio2_init_transfer(port, slot);
    sio2_transfer((sio2_transfer_data_t *)&mcman_3_sio2td);
    mcman_sio2_end_transfer();

    printf(" ecc size %d \n", mcman_calc_eccsize(port, slot));
    memset(buf, 0, 512);
    memcpy(buf, sio2_outbuf[0], 9);
    memcpy((u_char *)buf + 16, sio2_outbuf[1], 22);
    memcpy((u_char *)buf + 48, sio2_outbuf[2], 4);

    if ((mcman_3_sio2td.stat6c & 0xf000) != 0x1000 ||
        sio2_outbuf[0][8] != 0x55 ||
        sio2_outbuf[2][3] != 0x55)
        return -1;
    return 0;
}

static int mcman_secr_cmd_handler(int port, int slot, void *buf)
{
    int r;

    mcman_sio2_init_transfer(port, slot);
    r = sio2_transfer((sio2_transfer_data_t *)buf);
    mcman_sio2_end_transfer();
    return r;
}

static int mcman_secr_devid_handler(int port, int slot)
{
    return ((port & 1) << 3) + slot;
}

void McDataChecksum(void *buf, void *ecc)
{
    u_char *p = (u_char *)buf;
    u_char *e = (u_char *)ecc;
    int i, cp0, cp1, cp2;

    cp0 = cp1 = cp2 = 0;
    for (i = 0; i < 128; i++) {
        int c = xortable[*p++];
        cp0 ^= c;
        if (c & 0x80) {
            cp1 ^= ~i;
            cp2 ^= i;
        }
    }
    e[0] = ~cp0 & 0x77;
    e[1] = ~cp1 & 0x7f;
    e[2] = ~cp2 & 0x7f;
}

int mcman_correctdata(void *buf, void *ecc)
{
    u_char cecc[3];
    u_char *e = (u_char *)ecc;
    int xor0, xor1, xor2, xor3, xor4;
    int i, bits;

    McDataChecksum(buf, cecc);

    xor1 = e[1] ^ cecc[1];
    xor2 = e[2] ^ cecc[2];
    xor3 = xor2 ^ xor1;
    xor0 = e[0] ^ cecc[0];
    xor4 = (xor0 & 0xf) ^ (xor0 >> 4);

    if (xor2 == 0 && xor1 == 0 && xor0 == 0)
        return 0;

    if (xor3 == 0x7f && xor4 == 7) {
        ((u_char *)buf)[xor2] ^= (1 << (xor0 >> 4));
        return -1;
    }

    bits = 0;
    for (i = 7; i >= 0; i--) {
        if (xor3 & 1)
            bits++;
        xor3 >>= 1;
    }
    for (i = 3; i >= 0; i--) {
        if (xor4 & 1)
            bits++;
        xor4 >>= 1;
    }
    if (bits == 1)
        return -2;
    return -3;
}

int mcman_calc_eccsize(int port, int slot)
{
    return mcman_2_devinfos[port][slot].pagesize / 32;
}
