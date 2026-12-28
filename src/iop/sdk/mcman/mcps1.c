#include "sdk/mcman/mcman_internal.h"

typedef struct {
    u_int f0 : 8;
    u_int f1 : 8;
    u_int f2 : 8;
    u_int f3 : 8;
} Sio2Ctrl1;

typedef struct {
    u_int f0 : 16;
    u_int f1 : 8;
    u_int f2 : 2;
    u_int f3 : 6;
} Sio2Ctrl2;

typedef struct {
    u_int mode;
    u_int length;
    short linked_block;
    char name[21];
    u_char field_1f;
    sceMcStDateTime created;
    u_int field_28;
    u_short field_2c;
    u_short field_2e;
    sceMcStDateTime modified;
    u_int field_38;
    u_char unused[65];
    u_char field_7d;
    u_char field_7e;
    u_char edc;
} McFsEntryPS1;

typedef struct {
    u_int mode;
    u_int attr;
    u_int size;
    u_char ctime[8];
    u_char atime[8];
    u_char mtime[8];
    u_int hisize;
    u_int private_[6];
} ps1_io_stat_t;

typedef struct {
    ps1_io_stat_t stat;
    char name[256];
    u_int unknown;
} ps1_io_dirent_t;

u_char mcman_ps1_cmds[4][2] = {
    { 0x53, 0x0a },
    { 0x52, 0x8c },
    { 0x57, 0x8a },
    { 0x58, 0x05 },
};

static int ps1_curdir_idx;
static char ps1_curdirname[64];
static sio2_transfer_data_t sio2td_ps1;
static u_char ps1_inbuf[144];
static u_char ps1_outbuf[144];
static u_char ps1_secbuf[128];
static int ps1_semaid;
static struct SysClock ps1_sysclock;

static u_int ps1_alarm_cb(void *arg);
static int mcman_setdevinfos1(int port, int slot);
static int mcman_findfile1(int port, int slot, const char *filename, McFsEntryPS1 **pfse, int flag);
static int mcman_delete1_sub(int port, int slot, int cluster, int flag);
static int mcman_getcluster1(int fd);
static int mcman_alloccluster1(int fd);
static int mcman_linkcluster1(int port, int slot, MC_FHANDLE *fh);
static int mcman_checksector1(int port, int slot, int page);
static int mcman_checkps1chains(int port, int slot);

int mcman_init_ps1(void)
{
    int i;
    struct SemaParam sema;

    memset(&sio2td_ps1, 0, sizeof(sio2td_ps1));

    for (i = 0; i < 4; i++) {
        Sio2Ctrl1 *c1 = (Sio2Ctrl1 *)&sio2td_ps1.port_ctrl1[i];
        Sio2Ctrl2 *c2 = (Sio2Ctrl2 *)&sio2td_ps1.port_ctrl2[i];

        c1->f0 = 5;
        c1->f1 = 5;
        c1->f2 = 0xc0;
        c1->f3 = 0xff;
        c2->f1 = 2;
        c2->f0 = 500;
        c2->f2 = 0;
    }

    sio2td_ps1.in = ps1_inbuf;
    sio2td_ps1.out = ps1_outbuf;

    sema.attr = 1;
    sema.initCount = 1;
    sema.maxCount = 1;
    sema.option = 0;
    ps1_semaid = CreateSema(&sema);
    return ps1_semaid;
}

static u_int ps1_alarm_cb(void *arg)
{
    (void)arg;
    iSignalSema(ps1_semaid);
    return 0;
}

int McWritePS1PDACard(int port, int slot, int page, void *buf)
{
    int i;
    u_int regdata;

    regdata = (138 << 18) | (138 << 8) | 0x40;
    regdata |= ((port & 1) + 2) & 3;
    sio2td_ps1.regdata[0] = 0;
    sio2td_ps1.regdata[1] = 0;
    sio2td_ps1.regdata[0] = regdata;
    sio2td_ps1.in_size = 138;
    sio2td_ps1.out_size = 138;

    for (i = 0; i < 20; i++) {
        if (mcman_2_devinfos[port][slot].bad_block_list[i] == page)
            page = i + 36;
    }

    ps1_inbuf[0] = 0x81;
    ps1_inbuf[1] = 0x57;
    ps1_inbuf[4] = (u_char)(page >> 8);
    ps1_inbuf[5] = (u_char)page;

    for (i = 0; i < 128; i++)
        ps1_inbuf[6 + i] = ((u_char *)buf)[i];

    ps1_inbuf[134] = mcman_calcedc(&ps1_inbuf[4], 130);

    for (i = 0; i < 5; i++) {
        WaitSema(ps1_semaid);
        mcman_sio2_init_transfer(port, slot);
        sio2_transfer(&sio2td_ps1);
        mcman_sio2_end_transfer();
        USec2SysClock(20000, &ps1_sysclock);
        SetAlarm(&ps1_sysclock, ps1_alarm_cb, NULL);

        if ((sio2td_ps1.stat6c & 0xf000) == 0x1000 &&
            ps1_outbuf[2] == 0x5a &&
            ps1_outbuf[3] == 0x5d &&
            ps1_outbuf[137] == 0x47)
            break;
    }

    if (i == 5)
        return -4;

    if (ps1_outbuf[1] == 0 || ps1_outbuf[1] == 8)
        return 0;

    return -8;
}

int McReadPS1PDACard(int port, int slot, int page, void *buf)
{
    int i;
    u_int regdata;

    regdata = (140 << 18) | (140 << 8) | 0x40;
    regdata |= ((port & 1) + 2) & 3;
    sio2td_ps1.regdata[0] = 0;
    sio2td_ps1.regdata[1] = 0;
    sio2td_ps1.regdata[0] = regdata;
    sio2td_ps1.in_size = 140;
    sio2td_ps1.out_size = 140;

    for (i = 0; i < 20; i++) {
        if (mcman_2_devinfos[port][slot].bad_block_list[i] == page)
            page = i + 36;
    }

    ps1_inbuf[0] = 0x81;
    ps1_inbuf[1] = 0x52;
    ps1_inbuf[4] = (u_char)(page >> 8);
    ps1_inbuf[5] = (u_char)page;

    for (i = 0; i < 5; i++) {
        WaitSema(ps1_semaid);
        mcman_sio2_init_transfer(port, slot);
        sio2_transfer(&sio2td_ps1);
        mcman_sio2_end_transfer();
        USec2SysClock(10000, &ps1_sysclock);
        SetAlarm(&ps1_sysclock, ps1_alarm_cb, NULL);

        if ((sio2td_ps1.stat6c & 0xf000) == 0x1000 &&
            ps1_outbuf[2] == 0x5a &&
            ps1_outbuf[3] == 0x5d &&
            ps1_outbuf[4] == 0x00 &&
            ps1_outbuf[6] == 0x5c &&
            ps1_outbuf[7] == 0x5d &&
            ps1_outbuf[139] == 0x47 &&
            ps1_outbuf[138] == (u_char)mcman_calcedc(&ps1_outbuf[8], 130))
            break;
    }

    if (i == 5)
        return -4;

    for (i = 0; i < 128; i++)
        ((u_char *)buf)[i] = ps1_outbuf[10 + i];

    if (ps1_outbuf[1] == 0 || ps1_outbuf[1] == 8)
        return 0;

    return -5;
}

int mcman_probePS1Card(int port, int slot)
{
    int i;
    u_int regdata;

    regdata = (3 << 18) | (3 << 8) | 0x40;
    regdata |= ((port & 1) + 2) & 3;
    sio2td_ps1.regdata[0] = 0;
    sio2td_ps1.regdata[1] = 0;
    sio2td_ps1.regdata[0] = regdata;
    sio2td_ps1.in_size = 3;
    sio2td_ps1.out_size = 3;

    ps1_inbuf[0] = 0x81;
    ps1_inbuf[1] = 0x52;

    for (i = 0; i < 5; i++) {
        WaitSema(ps1_semaid);
        mcman_sio2_init_transfer(port, slot);
        sio2_transfer(&sio2td_ps1);
        mcman_sio2_end_transfer();
        USec2SysClock(100, &ps1_sysclock);
        SetAlarm(&ps1_sysclock, ps1_alarm_cb, NULL);

        if ((sio2td_ps1.stat6c & 0xf000) == 0x1000 && ps1_outbuf[2] == 0x5a)
            break;
    }

    if (i == 5)
        return -12;

    if (ps1_outbuf[1] == 0) {
        if (mcman_2_devinfos[port][slot].cardform > 0)
            return 0;
        if (mcman_2_devinfos[port][slot].cardform < 0)
            return -2;
    } else if (ps1_outbuf[1] != 8) {
        return -14;
    }

    return -13;
}

int mcman_probePS1Card2(int port, int slot)
{
    int i;
    int r;
    u_int regdata;

    regdata = (3 << 18) | (3 << 8) | 0x40;
    regdata |= ((port & 1) + 2) & 3;
    sio2td_ps1.regdata[0] = 0;
    sio2td_ps1.regdata[1] = 0;
    sio2td_ps1.regdata[0] = regdata;
    sio2td_ps1.in_size = 3;
    sio2td_ps1.out_size = 3;

    ps1_inbuf[0] = 0x81;
    ps1_inbuf[1] = 0x52;

    for (i = 0; i < 5; i++) {
        WaitSema(ps1_semaid);
        mcman_sio2_init_transfer(port, slot);
        sio2_transfer(&sio2td_ps1);
        mcman_sio2_end_transfer();
        USec2SysClock(100, &ps1_sysclock);
        SetAlarm(&ps1_sysclock, ps1_alarm_cb, NULL);

        if ((sio2td_ps1.stat6c & 0xf000) == 0x1000 && ps1_outbuf[2] == 0x5a)
            break;
    }

    if (i == 5)
        return -11;

    if (ps1_outbuf[1] == 0) {
        if (mcman_2_devinfos[port][slot].cardform != 0)
            return 0;
    } else if (ps1_outbuf[1] != 8) {
        return -15;
    }

    mcman_clearcache(port, slot);

    for (i = 31; i >= 0; i--)
        ((u_int *)ps1_outbuf)[i] = 0;

    if (McWritePS1PDACard(port, slot, 63, ps1_outbuf) < 0)
        return -13;

    r = mcman_setdevinfos1(port, slot);
    if (r == 0)
        return -1;
    if (r == -2)
        mcman_2_devinfos[port][slot].cardform = r;

    return r;
}

int mcman_probePS1Card_sub(int port, int slot)
{
    int i;
    u_int regdata;

    regdata = (5 << 18) | (5 << 8) | 0x40;
    regdata |= ((port & 1) + 2) & 3;
    sio2td_ps1.regdata[0] = 0;
    sio2td_ps1.regdata[1] = 0;
    sio2td_ps1.regdata[0] = regdata;
    sio2td_ps1.in_size = 5;
    sio2td_ps1.out_size = 5;

    ps1_inbuf[0] = 0x81;
    ps1_inbuf[1] = 0x58;

    for (i = 0; i < 5; i++) {
        mcman_sio2_init_transfer(port, slot);
        sio2_transfer(&sio2td_ps1);
        mcman_sio2_end_transfer();

        if ((sio2td_ps1.stat6c & 0xf000) == 0x1000)
            break;
    }

    if (i == 5)
        return -11;

    return 0;
}

static int mcman_setdevinfos1(int port, int slot)
{
    MCDevInfo *mdi = &mcman_2_devinfos[port][slot];
    int i;
    int r;

    memset(mdi, 0, sizeof(MCDevInfo));
    memset(mdi->bad_block_list, -1, sizeof(mdi->bad_block_list));

    mdi->pagesize = 128;
    mdi->pages_per_block = 128;
    mdi->blocksize = 64;
    mdi->flag = 0xff00;
    mdi->cluster_size = 8192;
    mdi->FATentries_per_cluster = 2048;
    mdi->clusters_per_card = 16;
    mdi->cardtype = 1;
    mdi->clusters_per_block = 0;
    mdi->cardform = 0;
    mdi->free_clusters = -1;

    if (McReadPS1PDACard(port, slot, 0, ps1_secbuf) < 0)
        return -14;
    if (ps1_outbuf[1] != 0)
        return -15;
    if (ps1_secbuf[0] != 'M' || ps1_secbuf[1] != 'C')
        return -2;

    for (i = 0; i < 20; i++) {
        if (McReadPS1PDACard(port, slot, i + 16, ps1_secbuf) != 0)
            return -43;
        if (ps1_secbuf[127] == (u_char)mcman_calcedc(ps1_secbuf, 127))
            mdi->bad_block_list[i] = *(int *)ps1_secbuf;
    }

    r = mcman_checkps1chains(port, slot);
    if (r != 0)
        return r;

    mdi->cardform = 1;
    return 0;
}

int mcman_format1(int port, int slot)
{
    MCDevInfo *mdi;
    McFsEntryPS1 *fse;
    int i;
    int r;

    mcman_invhandles(port, slot);
    mdi = &mcman_2_devinfos[port][slot];

    for (i = 0; i < 56; i++) {
        r = mcman_checksector1(port, slot, i);
        if (r == 0)
            return -2;
        if (r != 1)
            return -41;
    }

    fse = (McFsEntryPS1 *)ps1_secbuf;
    memset(fse, 0, 128);
    fse->mode = 0xa0;
    fse->linked_block = -1;
    fse->edc = mcman_calcedc(fse, 127);

    for (i = 0; i < 15; i++) {
        if (McWritePS1PDACard(port, slot, i + 1, fse) != 0)
            return -42;
    }

    memset(ps1_secbuf, 0, 128);
    for (i = 0; i < 20; i++) {
        *(int *)ps1_secbuf = mdi->bad_block_list[i];
        ps1_secbuf[127] = mcman_calcedc(ps1_secbuf, 127);
        if (McWritePS1PDACard(port, slot, i + 16, ps1_secbuf) != 0)
            return -43;
    }

    mcman_wmemset(ps1_secbuf, 128, 0);
    ps1_secbuf[0] = 'M';
    ps1_secbuf[1] = 'C';
    ps1_secbuf[127] = 0x0e;
    if (McWritePS1PDACard(port, slot, 0, ps1_secbuf) != 0)
        return -44;

    mdi->cardform = 1;
    return 0;
}

int mcman_open1(int port, int slot, const char *filename, int flags)
{
    int fd;
    int i;
    int r;
    int ret;
    int freecluster;
    MC_FHANDLE *fh;
    McFsEntryPS1 *fse;
    McCacheEntry *mce;

    if (flags & 0x200)
        flags |= 0x02;

    for (fd = 0; fd < 3; fd++) {
        if (mcman_1_fdhandles[fd].status == 0)
            break;
    }
    if (fd == 3)
        return -7;

    fh = &mcman_1_fdhandles[fd];
    mcman_wmemset(fh, sizeof(MC_FHANDLE), 0);
    fh->port = port;
    fh->slot = slot;

    if (*(const u_char *)filename == '/')
        filename++;

    if (*(const u_char *)filename == '\0' ||
        (*(const u_char *)filename == '.' && ((const u_char *)filename)[1] == '\0')) {
        fh->filesize = 15;
        fh->drdflag = 1;
        fh->status = 1;
        return fd;
    }

    r = mcman_findfile1(port, slot, filename, &fse, 1);
    if ((fse->mode & 0xf0) == 0xa0)
        r = -4;

    fh->freeclink = r;
    if (r >= 0) {
        if (fse->field_7d != 0)
            fh->filesize = fse->field_38;
        else
            fh->filesize = fse->length;
    } else {
        fh->filesize = 0;
    }

    fh->rdflag = flags & 1;
    fh->wrflag = flags & 2;
    fh->unknown1 = 0;

    if (!(flags & 0x200)) {
        if (r < 0)
            return -4;
        fh->status = 1;
        return fd;
    }

    if (flags & 2) {
        int j;
        for (j = 0; j < 3; j++) {
            if (mcman_1_fdhandles[j].status != 0 &&
                mcman_1_fdhandles[j].port == port &&
                mcman_1_fdhandles[j].slot == slot &&
                mcman_1_fdhandles[j].freeclink == r &&
                mcman_1_fdhandles[j].wrflag != 0)
                return -5;
        }
    }

    if (r >= 0) {
        ret = mcman_delete1_sub(port, slot, r, 0);
        if (ret != 0)
            return ret;
    }

    freecluster = -1;
    for (i = 0; i < 15; i++) {
        ret = mcman_readclusterPS1(port, slot, i, (McCacheEntry **)&fse);
        if (ret != 0)
            return ret;
        if ((fse->mode & 0xf0) == 0xa0) {
            if (freecluster < 0)
                freecluster = i;
            if (fse->mode != 0xa0) {
                mcman_wmemset(fse, 128, 0);
                fse->mode = 0xa0;
                fse->linked_block = -1;
                fse->edc = mcman_calcedc(fse, 127);
                mce = mcman_get1stcacheEntp();
                *(u_char *)&mce->wr_flag |= 1 << ((i + 1) % 8);
            }
        }
    }

    ret = McFlushCache(port, slot);
    if (ret != 0)
        return ret;
    if (freecluster < 0)
        return -3;

    mcman_2_devinfos[port][slot].free_clusters--;
    ret = mcman_readclusterPS1(port, slot, freecluster, (McCacheEntry **)&fse);
    if (ret != 0)
        return ret;

    mcman_wmemset(fse, 128, 0);
    fse->mode = 0x51;
    fse->length = 0;
    fse->linked_block = -1;
    strncpy(fse->name, filename, 20);
    if (flags & 0x800)
        fse->field_7e = 1;
    fse->edc = mcman_calcedc(fse, 127);

    fh->freeclink = freecluster;
    mce = mcman_get1stcacheEntp();
    *(u_char *)&mce->wr_flag |= 1 << ((freecluster + 1) % 8);

    ret = McFlushCache(port, slot);
    if (ret != 0)
        return ret;

    fh->unknown2 = 1;
    fh->status = 1;
    return fd;
}

int mcman_read1(int fd, void *buffer, int nbyte)
{
    MC_FHANDLE *fh = &mcman_1_fdhandles[fd];
    int port = mcman_1_fdhandles[fd].port;
    int slot = mcman_1_fdhandles[fd].slot;
    int rpos;
    int offset;
    int size;
    int cluster;
    int r;
    McCacheEntry *mce;

    if (fh->position >= fh->filesize)
        return 0;

    nbyte = (nbyte < fh->filesize - fh->position) ? nbyte : (fh->filesize - fh->position);

    rpos = 0;
    while (nbyte != 0) {
        offset = fh->position % 1024;
        size = ((1024 - offset) < nbyte) ? (1024 - offset) : nbyte;

        cluster = mcman_getcluster1(fd);
        if (cluster < 0)
            return cluster;

        r = mcman_readclusterPS1_b(port, slot, cluster, &mce);
        if (r != 0)
            return r;

        memcpy((u_char *)buffer + rpos, mce->cl_data + offset, size);
        rpos += size;
        fh->position += size;
        nbyte -= size;
    }

    return rpos;
}

int mcman_write1(int fd, void *buffer, int nbyte)
{
    MC_FHANDLE *fh = &mcman_1_fdhandles[fd];
    int port = mcman_1_fdhandles[fd].port;
    int slot = mcman_1_fdhandles[fd].slot;
    int wpos;
    int offset;
    int size;
    int cluster;
    int r;
    McCacheEntry *mce;

    if (nbyte != 0 && fh->unknown2 == 0) {
        fh->unknown2 = 1;
        r = mcman_close1(fd);
        if (r != 0)
            return r;
        r = McFlushCache(port, slot);
        if (r != 0)
            return r;
    }

    wpos = 0;
    while (nbyte != 0) {
        cluster = mcman_getcluster1(fd);
        if (cluster == -3) {
            r = mcman_alloccluster1(fd);
            if (r == -3)
                return -3;
            if (r != 0)
                return r;
            cluster = mcman_getcluster1(fd);
        } else if (cluster < 0) {
            return cluster;
        }

        r = mcman_readclusterPS1_b(port, slot, cluster, &mce);
        if (r != 0)
            return r;

        offset = fh->position % 1024;
        size = ((1024 - offset) < nbyte) ? (1024 - offset) : nbyte;

        memcpy(mce->cl_data + offset, (u_char *)buffer + wpos, size);
        mce->wr_flag = -1;

        fh->position += size;
        fh->filesize = (fh->position >= fh->filesize) ? fh->position : fh->filesize;

        wpos += size;
        nbyte -= size;
    }

    mcman_close1(fd);
    return wpos;
}

static int mcman_findfile1(int port, int slot, const char *filename, McFsEntryPS1 **pfse, int flag)
{
    int i;
    int r;

    if (*(const u_char *)filename == '/')
        filename++;

    if (mcman_chrpos(filename, '/') >= 0)
        return -4;

    if (mcman_checkpath(filename) == 0)
        return -4;

    for (i = 0; i < 15; i++) {
        r = mcman_readclusterPS1(port, slot, i, (McCacheEntry **)pfse);
        if (r != 0)
            return r;

        if (flag != 0) {
            if ((*pfse)->mode != 0x51)
                continue;
        } else {
            if ((*pfse)->mode != 0xa1)
                continue;
        }

        if (strcmp(filename, (*pfse)->name) == 0)
            return i;
    }

    return -4;
}

int mcman_dread1(int fd, mc_io_dirent_t *dirent)
{
    ps1_io_dirent_t *d = (ps1_io_dirent_t *)dirent;
    MC_FHANDLE *fh = &mcman_1_fdhandles[fd];
    int port = mcman_1_fdhandles[fd].port;
    int slot = mcman_1_fdhandles[fd].slot;
    McFsEntryPS1 *fse;
    int r;

    while (fh->position < fh->filesize) {
        r = mcman_readclusterPS1(port, slot, fh->position, (McCacheEntry **)&fse);
        if (r != 0)
            return r;
        if (fse->mode == 0x51)
            break;
        fh->position++;
    }

    if (fh->position >= fh->filesize)
        return 0;

    fh->position++;
    mcman_wmemset(d, sizeof(ps1_io_dirent_t), 0);
    strncpy(d->name, fse->name, 20);
    d->name[20] = 0;

    d->stat.mode = 0x101f;
    if (fse->field_7e != 0)
        d->stat.mode = 0x181f;

    if (fse->field_7d != 0) {
        memcpy(d->stat.ctime, &fse->created, 8);
        memcpy(d->stat.mtime, &fse->modified, 8);
        d->stat.size = fse->field_38;
        d->stat.attr = fse->field_28;
    } else {
        d->stat.size = fse->length;
    }

    return 1;
}

int mcman_getstat1(int port, int slot, const char *filename, mc_io_stat_t *stat)
{
    McFsEntryPS1 *fse;
    int r;

    r = mcman_findfile1(port, slot, filename, &fse, 1);
    if ((fse->mode & 0xf0) == 0xa0)
        r = -4;
    if (r < 0)
        return r;

    mcman_wmemset(stat, sizeof(ps1_io_stat_t), 0);
    stat->mode = 0x1f;
    if (fse->field_7d != 0) {
        if (fse->field_2c & 0x80)
            stat->mode = 0x9f;
        memcpy(stat->ctime, &fse->created, 8);
        memcpy(stat->mtime, &fse->modified, 8);
        stat->size = fse->field_38;
        stat->attr = fse->field_28;
    } else {
        stat->size = fse->length;
    }

    return 0;
}

int mcman_setinfo1(int port, int slot, const char *filename, sceMcTblGetDir *info, int flags)
{
    McFsEntryPS1 *fse1;
    McFsEntryPS1 *fse2;
    McCacheEntry *mce;
    int r;
    int ret = 0;

    if (flags & 0x10) {
        r = mcman_findfile1(port, slot, (char *)info->EntryName, &fse2, 1);
        if (r >= 0) {
            ret = -4;
        } else if (r != -4) {
            ret = r;
        } else if (strcmp(".", (char *)info->EntryName) == 0 ||
                   strcmp("..", (char *)info->EntryName) == 0 ||
                   info->EntryName[0] == 0 ||
                   mcman_chrpos((char *)info->EntryName, '/') >= 0 ||
                   mcman_checkpath((char *)info->EntryName) == 0) {
            ret = -4;
        }
    }

    r = mcman_findfile1(port, slot, filename, &fse1, 1);
    if ((fse1->mode & 0xf0) == 0xa0)
        r = -4;
    if (r < 0)
        return r;
    if (ret != 0)
        return ret;

    mce = mcman_get1stcacheEntp();
    *(u_char *)&mce->wr_flag |= 1 << ((r + 1) % 8);

    fse1->field_7d = 0;
    flags &= ~0x0b;
    fse1->field_2c = 0;

    if (flags & 4) {
        if (info->AttrFile & 0x800)
            fse1->field_7e = 1;
        else
            fse1->field_7e = 0;
    }
    if (flags & 8) {
        fse1->field_28 = info->Reserve2;
    }
    if (flags & 1) {
        memcpy(&fse1->created, &info->_Create, 8);
    }
    if (flags & 2) {
        memcpy(&fse1->modified, &info->_Modify, 8);
    }
    if (flags & 0x10) {
        strncpy(fse1->name, (char *)info->EntryName, 20);
        fse1->name[20] = 0;
    }

    fse1->edc = mcman_calcedc(fse1, 127);
    return McFlushCache(port, slot);
}

int mcman_getdir1(int port, int slot, const char *dirname, int flags, int maxent, sceMcTblGetDir *info)
{
    int count = 0;
    int r;
    McFsEntryPS1 *fse;

    flags &= 0xffff;
    if (flags == 0) {
        ps1_curdir_idx = 0;
        while (mcman_chrpos(dirname, '/') >= 0)
            dirname += mcman_chrpos(dirname, '/') + 1;
        strncpy(ps1_curdirname, dirname, 63);
        ps1_curdirname[63] = 0;
    }

    while (maxent != 0) {
        if (ps1_curdir_idx >= 15)
            break;

        r = mcman_readclusterPS1(port, slot, ps1_curdir_idx, (McCacheEntry **)&fse);
        if (r != 0)
            return r;

        ps1_curdir_idx++;
        if (fse->mode != 0x51)
            continue;
        if (mcman_checkdirpath(fse->name, ps1_curdirname) == 0)
            continue;

        memset(&info[count], 0, sizeof(sceMcTblGetDir));
        info[count].AttrFile = 0x9417;
        if (fse->field_7e != 0)
            info[count].AttrFile = 0x9c17;

        if (fse->field_7d != 0) {
            if (fse->field_2c & 0x80)
                info[count].AttrFile |= 0x80;
            info[count].Reserve1 = fse->field_2e;
            memcpy(&info[count]._Create, &fse->created, 8);
            memcpy(&info[count]._Modify, &fse->modified, 8);
            info[count].FileSizeByte = fse->field_38;
            info[count].Reserve2 = fse->field_28;
            info[count].PdaAplNo = ps1_curdir_idx;
        } else {
            info[count].FileSizeByte = fse->length;
        }

        strncpy((char *)info[count].EntryName, fse->name, 20);
        info[count].EntryName[20] = 0;
        info[count].PdaAplNo = ps1_curdir_idx;
        count++;
        maxent--;
    }

    return count;
}

static int mcman_delete1_sub(int port, int slot, int cluster, int flag)
{
    McFsEntryPS1 *fse;
    McCacheEntry *mce;
    int i;
    int r;

    r = mcman_readclusterPS1(port, slot, cluster, (McCacheEntry **)&fse);
    if (r != 0)
        return r;

    for (i = 0; i < 3; i++) {
        if (mcman_1_fdhandles[i].status != 0 &&
            mcman_1_fdhandles[i].port == port &&
            mcman_1_fdhandles[i].slot == slot &&
            mcman_1_fdhandles[i].freeclink == cluster)
            return -5;
    }

    if ((flag == 0 && fse->mode != 0x51) || (flag != 0 && fse->mode != 0xa1))
        return -4;

    while (1) {
        mce = mcman_get1stcacheEntp();
        *(u_char *)&mce->wr_flag |= 1 << ((cluster + 1) % 8);

        fse->mode = (fse->mode & 0x0f) | (flag ? 0x50 : 0xa0);

        fse->edc = mcman_calcedc(fse, 127);
        cluster = fse->linked_block;

        if (flag != 0)
            mcman_2_devinfos[port][slot].free_clusters--;
        else
            mcman_2_devinfos[port][slot].free_clusters++;

        if (cluster < 0)
            break;

        if (mcman_readclusterPS1(port, slot, cluster, (McCacheEntry **)&fse) != 0)
            return r;

        if ((flag == 0 && (fse->mode & 0xf0) != 0x50) || (flag != 0 && (fse->mode & 0xf0) != 0xa0)) {
            r = McFlushCache(port, slot);
            if (r != 0)
                return r;
            return -4;
        }
    }

    r = McFlushCache(port, slot);
    if (r != 0)
        return r;
    return 0;
}

int mcman_delete1(int port, int slot, const char *filename, int flags)
{
    McFsEntryPS1 *fse;
    int r;

    r = mcman_findfile1(port, slot, filename, &fse, flags == 0);
    if (r < 0)
        return r;
    return mcman_delete1_sub(port, slot, r, flags);
}

int mcman_close1(int fd)
{
    MC_FHANDLE *fh = &mcman_1_fdhandles[fd];
    int port = mcman_1_fdhandles[fd].port;
    int slot = mcman_1_fdhandles[fd].slot;
    McFsEntryPS1 *fse;
    McCacheEntry *mce;
    int r;

    r = mcman_readclusterPS1(port, slot, fh->freeclink, (McCacheEntry **)&fse);
    if (r != 0)
        return r;

    mce = mcman_get1stcacheEntp();
    *(u_char *)&mce->wr_flag |= 1 << ((fh->freeclink + 1) % 8);

    if (fh->filesize == 0)
        fse->length = 0;
    else
        fse->length = (((fh->filesize - 1) / 8192) + 1) * 8192;

    fse->field_2c = 0;
    fse->field_7d = 0;
    fse->field_38 = 0;
    memset(&fse->created, 0, 8);
    memset(&fse->modified, 0, 8);
    fse->edc = mcman_calcedc(fse, 127);

    r = McFlushCache(port, slot);
    if (r != 0)
        return r;
    return 0;
}

int mcman_getfreeclusters1(int port, int slot, int flag)
{
    int i;
    int free_cnt;
    int r;
    McFsEntryPS1 *fse;

    free_cnt = 0;
    for (i = 0; i < 15; i++) {
        r = mcman_readclusterPS1(port, slot, i, (McCacheEntry **)&fse);
        if (r != 0)
            return r;
        if ((fse->mode & 0xf0) == 0xa0) {
            if (flag != 0)
                return i;
            free_cnt++;
        }
    }

    if (flag == 0) {
        mcman_2_devinfos[port][slot].free_clusters = free_cnt;
        if (free_cnt != 0)
            return free_cnt;
    }

    return -3;
}

static int mcman_getcluster1(int fd)
{
    int port = mcman_1_fdhandles[fd].port;
    int slot = mcman_1_fdhandles[fd].slot;
    MCDevInfo *mdi = &mcman_2_devinfos[port][slot];
    MC_FHANDLE *fh = &mcman_1_fdhandles[fd];
    McFsEntryPS1 *fse;
    int cluster_idx;
    int cluster;
    int r;

    cluster_idx = fh->position / (int)mdi->cluster_size;
    cluster = fh->freeclink;

    while (cluster_idx-- != 0) {
        if (cluster < 0)
            return -3;
        r = mcman_readclusterPS1(port, slot, cluster, (McCacheEntry **)&fse);
        if (r != 0)
            return r;
        cluster = fse->linked_block;
    }

    if (cluster < 0)
        return -3;

    return ((cluster + 1) << 6) + ((fh->position % (int)mdi->cluster_size) / 1024) * (1024 / mdi->pagesize);
}

static int mcman_alloccluster1(int fd)
{
    int port = mcman_1_fdhandles[fd].port;
    int slot = mcman_1_fdhandles[fd].slot;
    MCDevInfo *mdi = &mcman_2_devinfos[port][slot];
    MC_FHANDLE *fh = &mcman_1_fdhandles[fd];
    McFsEntryPS1 *fse;
    int count;
    int cluster;
    int r;

    count = fh->position / (int)mdi->cluster_size;
    cluster = fh->freeclink;

    while (count != 0) {
        r = mcman_readclusterPS1(port, slot, cluster, (McCacheEntry **)&fse);
        if (r != 0)
            return r;
        cluster = fse->linked_block;
        if (cluster < 0) {
            cluster = mcman_linkcluster1(port, slot, fh);
            if (cluster < 0)
                return cluster;
        }
        count--;
    }

    return McFlushCache(port, slot);
}

static int mcman_linkcluster1(int port, int slot, MC_FHANDLE *fh)
{
    int clusters_per_block;
    int pages_per_cluster;
    int freecluster;
    int curcluster;
    int prevcluster;
    int i;
    int r;
    McCacheEntry *mce;
    McFsEntryPS1 *fse1;
    McFsEntryPS1 *fse2;
    McFsEntryPS1 *fse3;

    clusters_per_block = (int)mcman_2_devinfos[port][slot].cluster_size / 1024;
    pages_per_cluster = 1024 / mcman_2_devinfos[port][slot].pagesize;

    freecluster = mcman_getfreeclusters1(port, slot, 1);
    if (freecluster < 0)
        return freecluster;

    curcluster = fh->freeclink;
    prevcluster = -1;

    while (curcluster >= 0) {
        if (freecluster < curcluster) {
            for (i = 0; i < clusters_per_block; i++) {
                mcman_freecluster(port, slot, (freecluster * clusters_per_block + i) * pages_per_cluster);
                r = mcman_readclusterPS1_b(port, slot, (curcluster * clusters_per_block + i) * pages_per_cluster, &mce);
                if (r != 0)
                    return r;
                mce->wr_flag = -1;
                mce->cluster -= (curcluster - freecluster) * clusters_per_block;
            }

            r = mcman_readclusterPS1(port, slot, curcluster, (McCacheEntry **)&fse1);
            if (r != 0)
                return r;
            r = mcman_readclusterPS1(port, slot, freecluster, (McCacheEntry **)&fse2);
            if (r != 0)
                return r;

            mce = mcman_get1stcacheEntp();
            *(u_char *)&mce->wr_flag |= 1 << ((freecluster + 1) % 8);

            *fse2 = *fse1;

            if (prevcluster >= 0) {
                r = mcman_readclusterPS1(port, slot, prevcluster, (McCacheEntry **)&fse3);
                if (r != 0)
                    return r;
                mce = mcman_get1stcacheEntp();
                *(u_char *)&mce->wr_flag |= 1 << ((prevcluster + 1) % 8);
                fse3->linked_block = freecluster;
                fse3->edc = mcman_calcedc(fse3, 127);
            } else {
                fh->freeclink = freecluster;
            }

            prevcluster = freecluster;
            freecluster = curcluster;
        } else {
            prevcluster = curcluster;
            r = mcman_readclusterPS1(port, slot, prevcluster, (McCacheEntry **)&fse1);
            if (r != 0)
                return r;
        }

        curcluster = fse1->linked_block;
    }

    r = mcman_readclusterPS1(port, slot, freecluster, (McCacheEntry **)&fse2);
    if (r != 0)
        return r;

    mce = mcman_get1stcacheEntp();
    *(u_char *)&mce->wr_flag |= 1 << ((freecluster + 1) % 8);

    mcman_wmemset(fse2, 128, 0);
    fse2->mode = 0x53;
    fse2->linked_block = -1;
    fse2->edc = mcman_calcedc(fse2, 127);

    mcman_2_devinfos[port][slot].free_clusters--;

    r = mcman_readclusterPS1(port, slot, prevcluster, (McCacheEntry **)&fse3);
    if (r != 0)
        return r;

    mce = mcman_get1stcacheEntp();
    *(u_char *)&mce->wr_flag |= 1 << ((prevcluster + 1) % 8);

    if (fse3->mode == 0x53)
        fse3->mode = 0x52;
    fse3->linked_block = freecluster;
    fse3->edc = mcman_calcedc(fse3, 127);

    return freecluster;
}

static int mcman_checksector1(int port, int slot, int page)
{
    u_int i;

    for (i = 0; i < 32; i++)
        ((u_int *)ps1_secbuf)[i] = 0xffffffff;

    if (McWritePS1PDACard(port, slot, page, ps1_secbuf) != 0)
        return -5;
    if (McReadPS1PDACard(port, slot, page, ps1_secbuf) != 0)
        return -6;

    for (i = 0; i < 32; i++) {
        if (((u_int *)ps1_secbuf)[i] != 0xffffffff)
            return 0;
    }

    for (i = 0; i < 32; i++)
        ((u_int *)ps1_secbuf)[i] = 0;

    if (McWritePS1PDACard(port, slot, page, ps1_secbuf) != 0)
        return -5;
    if (McReadPS1PDACard(port, slot, page, ps1_secbuf) != 0)
        return -6;

    for (i = 0; i < 32; i++) {
        if (((u_int *)ps1_secbuf)[i] != 0)
            return 0;
    }

    return 1;
}

int mcman_unformat1(int port, int slot)
{
    int i;

    for (i = 0; i < sizeof(ps1_secbuf) / sizeof(u_int); i++)
        ((u_int *)ps1_secbuf)[i] = 0;

    for (i = 0; i < 1024; i++) {
        if (McWritePS1PDACard(port, slot, i, ps1_secbuf) != 0)
            return -41;
    }

    return 0;
}

static int mcman_checkps1chains(int port, int slot)
{
    McFsEntryPS1 *fse_list[15];
    McCacheEntry *mce_list[2];
    int owner[15];
    int i, j;
    int mode_hi;
    int r;

    for (i = 0; i < 15; i++) {
        r = mcman_readclusterPS1(port, slot, i, (McCacheEntry **)&fse_list[i]);
        if (r != 0)
            return r;
        if (i == 0)
            mce_list[0] = mcman_get1stcacheEntp();
        else if (i == 7)
            mce_list[1] = mcman_get1stcacheEntp();
    }

    memset(owner, -1, sizeof(owner));

    for (i = 0; i < 15; i++) {
        if ((fse_list[i]->mode & 0x0f) == 1) {
            mode_hi = fse_list[i]->mode & 0xf0;
            j = fse_list[i]->linked_block;
            owner[i] = i;

            while (j >= 0) {
                if ((fse_list[j]->mode & 0xf0) != mode_hi)
                    mode_hi = 0;
                if (fse_list[j]->mode == 0xa0)
                    break;
                if (owner[j] != -1)
                    break;
                owner[j] = i;
                j = fse_list[j]->linked_block;
            }

            if (j >= 0 || mode_hi == 0) {
                for (j = 0; j < 15; j++) {
                    if (owner[j] == i) {
                        memset(fse_list[j], 0, 128);
                        fse_list[j]->mode = 0xa0;
                        fse_list[j]->linked_block = -1;
                        fse_list[j]->edc = mcman_calcedc(fse_list[j], 127);
                        *(u_char *)&mce_list[j >= 7]->wr_flag |= 1 << ((j + 1) % 8);
                    }
                }
            }
        }
    }

    for (i = 0; i < 15; i++) {
        if (owner[i] == -1 && fse_list[i]->mode != 0xa0) {
            memset(fse_list[i], 0, 128);
            fse_list[i]->mode = 0xa0;
            fse_list[i]->linked_block = -1;
            fse_list[i]->edc = mcman_calcedc(fse_list[i], 127);
            *(u_char *)&mce_list[i >= 7]->wr_flag |= 1 << ((i + 1) % 8);
        }
    }

    return 0;
}

int mcman_writecluster_ps1(int port, int slot, int cluster)
{
    int i;
    int bad_val;

    memset(ps1_secbuf, 0, 128);

    for (i = 0; i < 20; i++) {
        bad_val = mcman_2_devinfos[port][slot].bad_block_list[i];
        if (bad_val == cluster) {
            mcman_2_devinfos[port][slot].bad_block_list[i] = cluster | 0x01000000;
            *(int *)ps1_secbuf = cluster | 0x01000000;
            ps1_secbuf[127] = mcman_calcedc(ps1_secbuf, 127);
            if (McWritePS1PDACard(port, slot, i + 16, ps1_secbuf) != 0)
                return -43;
        } else if (bad_val < 0) {
            *(int *)ps1_secbuf = cluster;
            ps1_secbuf[127] = mcman_calcedc(ps1_secbuf, 127);
            if (McWritePS1PDACard(port, slot, i + 16, ps1_secbuf) != 0)
                return -43;
            mcman_2_devinfos[port][slot].bad_block_list[i] = cluster;
            return 0;
        }
    }

    return -8;
}
