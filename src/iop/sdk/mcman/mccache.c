#include "sdk/mcman/mcman_internal.h"

static int max_cache = 36;

static u_char mcman_cachebuf[36][1024];
static McCacheEntry mcman_mccache[36];
static McCacheEntry *mcman_pmccache[36];
static u_char mcman_blockbuf[16384];
static int mcman_fatcache[2][4][513];
static u_char *mcman_pcachebuf __attribute__((unused));
static McCacheEntry *pmccache;
static McCacheEntry **ppmccache;

static McCacheEntry *mcman_getcacheentry_internal(int port, int slot, int cluster);
static int mcman_flushcacheentry(McCacheEntry *mce);
static int mcman_replace_backup_block(int port, int slot, int block);
static int mcman_handle_bad_block(int port, int slot, int block, void **pagebuf, u_char *eccbuf);
static int mcman_write_superblock(int port, int slot);

void mcman_freecluster(int port, int slot, int cluster);

void mcman_init_cache(void)
{
    int i, j;

    for (i = 0; i < 36; i++) {
        mcman_mccache[i].cl_data = mcman_cachebuf[i];
        mcman_mccache[i].cluster = -1;
        mcman_pmccache[i] = &mcman_mccache[35 - i];
    }

    pmccache = mcman_mccache;
    ppmccache = mcman_pmccache;

    for (j = 0; j < 4; j++) {
        mcman_2_devinfos[0][j].unknown3 = -1;
        mcman_2_devinfos[0][j].unknown4 = -1;
        mcman_2_devinfos[0][j].unknown5 = -1;
        mcman_2_devinfos[0][j].free_clusters = -1;
        mcman_2_devinfos[1][j].unknown3 = -1;
        mcman_2_devinfos[1][j].unknown4 = -1;
        mcman_2_devinfos[1][j].unknown5 = -1;
        mcman_2_devinfos[1][j].free_clusters = -1;
    }

    memset(mcman_fatcache, -1, sizeof(mcman_fatcache));

    for (j = 0; j < 4; j++) {
        mcman_fatcache[0][j][0] = 0;
        mcman_fatcache[1][j][0] = 0;
    }
}

int McRetOnly(int port)
{
    return 0;
}

int mcman_clearcache(int port, int slot)
{
    int i, j;
    McCacheEntry *mce;

    for (i = max_cache - 1; i >= 0; i--) {
        mce = ppmccache[i];
        if (mce->mc_port == port && mce->mc_slot == slot && mce->cluster >= 0) {
            mce->mc_port = -1;
            mce->mc_slot = -1;
            mce->wr_flag = 0;
            mce->cluster = -1;
        }
    }

    for (i = 0; i < max_cache - 1; i++) {
        mce = ppmccache[i];
        if (mce->cluster < 0) {
            for (j = i + 1; j < max_cache; j++) {
                if (ppmccache[j]->cluster >= 0)
                    break;
            }
            if (j == max_cache)
                break;
            ppmccache[i] = ppmccache[j];
            ppmccache[j] = mce;
        }
    }

    memset(mcman_fatcache[port][slot], -1, sizeof(mcman_fatcache[0][0]));
    mcman_fatcache[port][slot][0] = 0;
    return 0;
}

static McCacheEntry *mcman_getcacheentry_internal(int port, int slot, int cluster)
{
    int i;
    McCacheEntry *mce;

    for (i = 0; i < max_cache; i++) {
        mce = &pmccache[i];
        if (mce->mc_port == port && mce->mc_slot == slot && mce->cluster == cluster)
            return mce;
    }
    return NULL;
}

void mcman_freecluster(int port, int slot, int cluster)
{
    int i;

    for (i = 0; i < max_cache; i++) {
        if (pmccache[i].mc_port == port && pmccache[i].mc_slot == slot && pmccache[i].cluster == cluster) {
            pmccache[i].cluster = -1;
            pmccache[i].wr_flag = 0;
        }
    }
}

int mcman_getFATindex(int port, int slot, int num)
{
    if (num >= 513)
        return -1;
    return mcman_fatcache[port][slot][num];
}

void Mc1stCacheEntSetWrFlagOff(void)
{
    ppmccache[0]->wr_flag = -1;
}

McCacheEntry *mcman_get1stcacheEntp(void)
{
    return ppmccache[0];
}

void mcman_addcacheentry(McCacheEntry *mce)
{
    int i;

    for (i = max_cache - 1; i >= 0; i--) {
        if (ppmccache[i] == mce)
            break;
    }
    for (; i != 0; i--) {
        ppmccache[i] = ppmccache[i - 1];
    }
    ppmccache[0] = mce;
}

int McFlushCache(int port, int slot)
{
    int i, r;
    McCacheEntry *mce;

    for (i = max_cache - 1; i >= 0; i--) {
        mce = ppmccache[i];
        if (mce->mc_port == port && mce->mc_slot == slot && mce->wr_flag != 0) {
            r = mcman_flushcacheentry(mce);
            if (r != 0)
                return r;
        }
    }
    return 0;
}

static int mcman_flushcacheentry(McCacheEntry *mce)
{
    int i, j, block, clusters_per_block, pages_per_block, pagesize, eccsize, need_backup, blocksize;
    int cardtype;
    union { int v; } r;
    MCDevInfo *devinfo;
    McCacheEntry *cache_ptrs[16];
    u_char eccbuf[32];

    if (mce->wr_flag == 0)
        return 0;

    devinfo = &mcman_2_devinfos[(int)mce->mc_port][(int)mce->mc_slot];
    pagesize = devinfo->pagesize;
    cardtype = devinfo->cardtype;
    if (cardtype == 0) {
    clear_flag:
        mce->wr_flag = 0;
        return 0;
    }

    if (cardtype == 1 || cardtype == 3) {
        int page = mce->cluster;
        for (i = 0; i < 1024 / pagesize; i++, page++) {
        retry_ps1:
            if ((mce->wr_flag >> i) & 1) {
                r.v = McWritePS1PDACard(mce->mc_port, mce->mc_slot, page, &mce->cl_data[i * pagesize]);
                if (r.v == -8)
                    break;
                if (r.v != 0)
                    return -50;
            }
        }
        if (i == 1024 / pagesize) {
            r.v = mcman_probePS1Card(mce->mc_port, mce->mc_slot);
            if (r.v == -14)
                r.v = -8;
        }
        if (cardtype != 1) {
            if (r.v == -8)
                return -8;
            goto clear_flag;
        }
        if (r.v == -8) {
            if ((mce->wr_flag & ~(-1 << i)) != 0) {
                while (i != 0) {
                    i--;
                    page--;
                    if ((mce->wr_flag >> i) & 1) {
                        r.v = mcman_writecluster_ps1(mce->mc_port, mce->mc_slot, page);
                        if (r.v == 0)
                            goto retry_ps1;
                        return -8;
                    }
                }
            }
        }
        goto clear_flag;
    }

    clusters_per_block = devinfo->clusters_per_block;
    block = mce->cluster / clusters_per_block;
    blocksize = (short)devinfo->blocksize;
    pages_per_block = devinfo->pages_per_block;
    eccsize = mcman_calc_eccsize(mce->mc_port, mce->mc_slot);

    memset(cache_ptrs, 0, sizeof(cache_ptrs));
    need_backup = 0;

    for (i = 0; i < max_cache; i++) {
        McCacheEntry *pmce = &pmccache[i];
        if ((*(u_int *)&pmce->mc_slot & 0xff00ffff) == (*(u_int *)&mce->mc_slot & 0xff00ffff)) {
            if (pmce->cluster / clusters_per_block == block) {
                cache_ptrs[pmce->cluster % clusters_per_block] = pmce;
                if (pmce->rd_flag == 0)
                    need_backup = 1;
            }
        }
    }

    for (i = 0; i < clusters_per_block; i++) {
        if (cache_ptrs[i] != NULL) {
            for (j = 0; j < blocksize; j++) {
                mcman_5_sparebuf[i * blocksize + j] = &cache_ptrs[i]->cl_data[j * pagesize];
            }
        } else {
            for (j = 0; j < blocksize; j++) {
                mcman_5_sparebuf[i * blocksize + j] = &mcman_blockbuf[(i * blocksize + j) * pagesize];
                if (McReadPage(mce->mc_port, mce->mc_slot, (block * clusters_per_block + i) * blocksize + j,
                               mcman_5_sparebuf[i * blocksize + j]) != 0)
                    return -51;
            }
        }
    }

retry_backup:
    if (need_backup != 0 && mcman_6_badblock.wr_flag <= 0) {
        r.v = McEraseBlock(mce->mc_port, mce->mc_slot, devinfo->backup_block1, mcman_5_sparebuf, mcman_4_eccdata);
        if (r.v == -8) {
            devinfo->backup_block1 = mcman_replace_backup_block(mce->mc_port, mce->mc_slot, devinfo->backup_block1);
            goto retry_backup;
        }
        if (r.v != 0)
            return -52;

        *(int *)mcman_0_pagebuf = block | 0x80000000;
        for (i = 0; i < pagesize / 128; i++) {
            McDataChecksum(&mcman_0_pagebuf[i * 128], &eccbuf[i * 3]);
        }

        r.v = McWritePage(mce->mc_port, mce->mc_slot, devinfo->backup_block2 * pages_per_block, mcman_0_pagebuf, eccbuf);
        if (r.v == -8) {
            devinfo->backup_block2 = mcman_replace_backup_block(mce->mc_port, mce->mc_slot, devinfo->backup_block2);
            goto retry_backup;
        }
        if (r.v != 0)
            return -53;

        for (j = 0; j < devinfo->pages_per_block; j++) {
            r.v = McWritePage(mce->mc_port, mce->mc_slot, devinfo->backup_block1 * pages_per_block + j,
                            mcman_5_sparebuf[j], &mcman_4_eccdata[j * eccsize]);
            if (r.v == -8) {
                devinfo->backup_block1 = mcman_replace_backup_block(mce->mc_port, mce->mc_slot, devinfo->backup_block1);
                goto retry_backup;
            }
            if (r.v != 0)
                return -54;
        }

        r.v = McWritePage(mce->mc_port, mce->mc_slot, devinfo->backup_block2 * pages_per_block + 1, mcman_0_pagebuf, eccbuf);
        if (r.v == -8) {
            devinfo->backup_block2 = mcman_replace_backup_block(mce->mc_port, mce->mc_slot, devinfo->backup_block2);
            goto retry_backup;
        }
        if (r.v != 0)
            return -55;
    }

    r.v = McEraseBlock(mce->mc_port, mce->mc_slot, block, mcman_5_sparebuf, mcman_4_eccdata);
    if (r.v == -8) {
        r.v = mcman_handle_bad_block(mce->mc_port, mce->mc_slot, block, mcman_5_sparebuf, mcman_4_eccdata);
        for (i = 0; i < clusters_per_block; i++) {
            if (cache_ptrs[i] != NULL)
                cache_ptrs[i]->wr_flag = 0;
        }
        if (r.v == -8)
            return r.v;
        return -58;
    }
    if (r.v != 0)
        return -56;

    for (j = 0; j < devinfo->pages_per_block; j++) {
        if (cache_ptrs[j / blocksize] == NULL) {
            r.v = McWritePage(mce->mc_port, mce->mc_slot, block * pages_per_block + j,
                            mcman_5_sparebuf[j], &mcman_4_eccdata[j * eccsize]);
            if (r.v == -8) {
                r.v = mcman_handle_bad_block(mce->mc_port, mce->mc_slot, block, mcman_5_sparebuf, mcman_4_eccdata);
                for (i = 0; i < clusters_per_block; i++) {
                    if (cache_ptrs[i] != NULL)
                        cache_ptrs[i]->wr_flag = 0;
                }
                if (r.v == -8)
                    return r.v;
                return -58;
            }
            if (r.v != 0)
                return -57;
        }
    }

    for (j = 0; j < devinfo->pages_per_block; j++) {
        if (cache_ptrs[j / blocksize] != NULL) {
            r.v = McWritePage(mce->mc_port, mce->mc_slot, block * pages_per_block + j,
                            mcman_5_sparebuf[j], &mcman_4_eccdata[j * eccsize]);
            if (r.v == -8) {
                r.v = mcman_handle_bad_block(mce->mc_port, mce->mc_slot, block, mcman_5_sparebuf, mcman_4_eccdata);
                for (i = 0; i < clusters_per_block; i++) {
                    if (cache_ptrs[i] != NULL)
                        cache_ptrs[i]->wr_flag = 0;
                }
                if (r.v == -8)
                    return r.v;
                return -58;
            }
            if (r.v != 0)
                return -57;
        }
    }

    for (i = 0; i < clusters_per_block; i++) {
        if (cache_ptrs[i] != NULL)
            cache_ptrs[i]->wr_flag = 0;
    }

    if (need_backup != 0 && mcman_6_badblock.wr_flag <= 0) {
        r.v = McEraseBlock(mce->mc_port, mce->mc_slot, devinfo->backup_block2, NULL, NULL);
        if (r.v == -8) {
            devinfo->backup_block2 = mcman_replace_backup_block(mce->mc_port, mce->mc_slot, devinfo->backup_block2);
            goto retry_backup;
        }
        if (r.v != 0)
            return -57;
    }

    return 0;
}

int McReadCluster(int port, int slot, int cluster, void **pmce)
{
    int i, j, r, blocksize;
    MCDevInfo *devinfo = &mcman_2_devinfos[port][slot];
    McCacheEntry *mce;

    if (mcman_6_badblock.wr_flag > 0
        && cluster / (int)devinfo->clusters_per_block == mcman_6_badblock.wr_flag
        && mcman_6_badblock.port == port
        && mcman_6_badblock.slot == slot) {
        cluster = devinfo->backup_block1 * (int)devinfo->clusters_per_block
                  + cluster % (int)devinfo->clusters_per_block;
    } else if (mcman_6_badblock.wr_flag > 0) {
        for (j = 0; j < (int)devinfo->clusters_per_block; j++) {
            if (mcman_6_badblock.blocks[j] != 0 && mcman_6_badblock.blocks[j] == cluster) {
                cluster = devinfo->backup_block1 * (int)devinfo->clusters_per_block
                          + j % (int)devinfo->clusters_per_block;
            }
        }
    }

    mce = mcman_getcacheentry_internal(port, slot, cluster);
    if (mce == NULL) {
        mce = ppmccache[max_cache - 1];
        if (mce->wr_flag != 0) {
            r = mcman_flushcacheentry(mce);
            if (r != 0)
                return r;
        }
        mce->mc_port = port;
        mce->mc_slot = slot;
        mce->cluster = cluster;
        mce->rd_flag = 0;

        blocksize = (short)devinfo->blocksize;
        for (i = 0; i < blocksize; i++) {
            if (McReadPage(port, slot, cluster * blocksize + i, &mce->cl_data[i * devinfo->pagesize]) != 0)
                return -59;
        }
    }

    mcman_addcacheentry(mce);
    *pmce = mce;
    return 0;
}

int McReadDirEntry(int port, int slot, int cluster, int fsindex, void **pfs)
{
    int i, max_fat, fat_index, fat_entry;
    MCDevInfo *devinfo = &mcman_2_devinfos[port][slot];
    McCacheEntry *mce;

    max_fat = 1026 / (devinfo->cluster_size / sizeof(McFsEntry));
    fat_index = fsindex / (devinfo->cluster_size / sizeof(McFsEntry));
    fat_entry = cluster;
    i = 0;

    if (cluster == 0 && fat_index != 0) {
        if (fat_index < max_fat && mcman_fatcache[port][slot][fat_index] >= 0) {
            fat_entry = mcman_fatcache[port][slot][fat_index];
            i = fat_index;
        } else {
            for (i = 0; i < fat_index; i++) {
                if (i >= max_fat)
                    break;
                if (mcman_fatcache[port][slot][i] < 0)
                    break;
                fat_entry = mcman_fatcache[port][slot][i];
            }
            i--;
        }
    }

    while (i < fat_index) {
        if (McGetFATentry(port, slot, fat_entry, &fat_entry) != 0)
            return -70;
        if (fat_entry == -1)
            return -4;
        fat_entry &= ~0x80000000;
        i++;
        if (cluster == 0) {
            if (i < max_fat)
                mcman_fatcache[port][slot][i] = fat_entry;
        }
    }

    if (McReadCluster(port, slot, fat_entry + mcman_2_devinfos[port][slot].alloc_offset, (void **)&mce) != 0)
        return -71;

    *pfs = &mce->cl_data[(fsindex % (mcman_2_devinfos[port][slot].cluster_size / sizeof(McFsEntry))) * sizeof(McFsEntry)];
    return 0;
}

int mcman_readclusterPS1(int port, int slot, int cluster, McCacheEntry **pmce)
{
    int pages_per_cluster;
    McCacheEntry *mce;
    u_char *p;

    if ((u_int)cluster >= 15)
        return -73;

    pages_per_cluster = 1024 / mcman_2_devinfos[port][slot].pagesize;
    if (mcman_readclusterPS1_b(port, slot, ((cluster + 1) / pages_per_cluster) * pages_per_cluster, &mce) != 0)
        return -74;

    p = &mce->cl_data[((cluster + 1) % pages_per_cluster) * 128];
    *pmce = (McCacheEntry *)p;
    p[125] = 0;
    return 0;
}

int McSetFATentry(int port, int slot, int fat_index, int fat_entry)
{
    int fat_per_cluster, fat_cluster, fat_offset, ifc_index, ifc_offset;
    McCacheEntry *mce;

    fat_per_cluster = mcman_2_devinfos[port][slot].FATentries_per_cluster;
    fat_cluster = fat_index / fat_per_cluster;
    fat_offset = fat_index % fat_per_cluster;
    ifc_index = fat_cluster / fat_per_cluster;
    ifc_offset = fat_cluster % fat_per_cluster;

    if (McReadCluster(port, slot, mcman_2_devinfos[port][slot].ifc_list[ifc_index], (void **)&mce) != 0)
        return -75;

    fat_cluster = ((int *)mce->cl_data)[ifc_offset];
    if (McReadCluster(port, slot, fat_cluster, (void **)&mce) != 0)
        return -76;

    ((int *)mce->cl_data)[fat_offset] = fat_entry;
    mce->wr_flag = 1;
    return 0;
}

int McGetFATentry(int port, int slot, int fat_index, int *fat_entry)
{
    int fat_per_cluster, fat_cluster, fat_offset, ifc_index, ifc_offset;
    McCacheEntry *mce;

    fat_per_cluster = mcman_2_devinfos[port][slot].FATentries_per_cluster;
    fat_cluster = fat_index / fat_per_cluster;
    fat_offset = fat_index % fat_per_cluster;
    ifc_index = fat_cluster / fat_per_cluster;
    ifc_offset = fat_cluster % fat_per_cluster;

    if (McReadCluster(port, slot, mcman_2_devinfos[port][slot].ifc_list[ifc_index], (void **)&mce) != 0)
        return -78;

    fat_cluster = ((int *)mce->cl_data)[ifc_offset];
    if (McReadCluster(port, slot, fat_cluster, (void **)&mce) != 0)
        return -79;

    *fat_entry = ((int *)mce->cl_data)[fat_offset];
    return 0;
}

int mcman_readclusterPS1_b(int port, int slot, int cluster, McCacheEntry **pmce)
{
    McCacheEntry *mce;
    int i, pages_per_cluster, r;

    mce = mcman_getcacheentry_internal(port, slot, cluster);
    if (mce == NULL) {
        mce = ppmccache[max_cache - 1];
        if (mce->wr_flag != 0) {
            r = mcman_flushcacheentry(mce);
            if (r != 0)
                return r;
        }
        mce->mc_port = port;
        mce->mc_slot = slot;
        mce->cluster = cluster;
        pages_per_cluster = 1024 / mcman_2_devinfos[port][slot].pagesize;
        for (i = 0; i < pages_per_cluster; i++) {
            if (McReadPS1PDACard(port, slot, cluster + i,
                                 &mce->cl_data[i * mcman_2_devinfos[port][slot].pagesize]) != 0)
                return -59;
        }
    }

    mcman_addcacheentry(mce);
    *pmce = mce;
    return 0;
}

static int mcman_replace_backup_block(int port, int slot, int block)
{
    MCDevInfo *devinfo = &mcman_2_devinfos[port][slot];
    int i;

    if (mcman_6_badblock.wr_flag > 0)
        return -8;

    for (i = 0; i < 16; i++) {
        if (devinfo->bad_block_list[i] == -1)
            break;
    }
    if (i >= 16 || (int)(devinfo->alloc_end - devinfo->max_allocatable_clusters) < 8)
        return -3;

    devinfo->alloc_end -= 8;
    devinfo->bad_block_list[i] = block;
    mcman_6_badblock.port = port;
    mcman_6_badblock.slot = slot;
    mcman_6_badblock.wr_flag = -1;

    return (int)(devinfo->alloc_end + devinfo->alloc_offset) / (int)devinfo->clusters_per_block;
}

static int mcman_handle_bad_block(int port, int slot, int block, void **pagebuf, u_char *eccbuf)
{
    MCDevInfo *devinfo = &mcman_2_devinfos[port][slot];
    int pages_per_block = devinfo->pages_per_block;
    int eccsize = mcman_calc_eccsize(port, slot);
    int i, j, r, page;

    if (mcman_6_badblock.wr_flag != 0) {
        if (mcman_6_badblock.wr_flag != block || mcman_6_badblock.port != port || mcman_6_badblock.slot != slot)
            return -8;
    }

    if (block == (int)devinfo->alloc_offset / (int)devinfo->clusters_per_block)
        return -8;

    r = McEraseBlock(port, slot, devinfo->backup_block2, NULL, NULL);
    if (r != 0)
        return r;

    r = McEraseBlock(port, slot, devinfo->backup_block1, NULL, NULL);
    if (r != 0)
        return r;

    for (j = 0; j < 16; j++) {
        if (devinfo->bad_block_list[j] == -1)
            break;
    }
    if (j >= 16)
        return -8;

    page = devinfo->backup_block1 * pages_per_block;
    for (i = 0; i < pages_per_block; i++) {
        r = McWritePage(port, slot, page + i, pagebuf[i], &eccbuf[i * eccsize]);
        if (r != 0)
            return r;
    }

    mcman_6_badblock.port = port;
    mcman_6_badblock.slot = slot;
    mcman_6_badblock.wr_flag = block;
    for (j = 0; j < 16; j++) {
        mcman_6_badblock.blocks[j] = 0;
    }
    return 0;
}

int McReplaceBadBlock(void)
{
    MCDevInfo *devinfo;
    int port, slot, i, val, fat_clusters, clusters_per_block, ifc_clusters, alloc_offset, dir_len, bad_cluster_base;
    u_int mask, prev_mask;
    int cur_cluster, cur_index;
    McCacheEntry *mce;
    McFsEntry *fse;
    int fat_entries[16];

    port = mcman_6_badblock.port;
    slot = mcman_6_badblock.slot;
    devinfo = &mcman_2_devinfos[port][slot];

    if (mcman_6_badblock.wr_flag == 0)
        return 0;

    if (mcman_6_badblock.wr_flag < 0) {
        mcman_6_badblock.wr_flag = 0;
        return mcman_write_superblock(port, slot);
    }

    McFlushCache(port, slot);
    mcman_clearcache(port, slot);

    for (i = 0; i < 16; i++) {
        if (devinfo->bad_block_list[i] == -1)
            break;
    }
    if (i >= 16)
        goto err;

    if ((int)devinfo->alloc_end >= (int)devinfo->max_allocatable_clusters + 8) {
        devinfo->max_allocatable_clusters += 8;
        devinfo->bad_block_list[i] = mcman_6_badblock.wr_flag;
    }

    fat_clusters = ((devinfo->clusters_per_card * 4 - 1) / devinfo->cluster_size) + 1;
    ifc_clusters = ((fat_clusters * 4 - 1) / devinfo->cluster_size) + 1;
    if (ifc_clusters > 32) {
        ifc_clusters = 32;
        fat_clusters = devinfo->FATentries_per_cluster * 32;
    }

    clusters_per_block = devinfo->clusters_per_block;
    bad_cluster_base = mcman_6_badblock.wr_flag * clusters_per_block;
    alloc_offset = devinfo->alloc_offset;
    mask = ~(-1 << clusters_per_block);

    for (val = 0; val < clusters_per_block; val++) {
        if (bad_cluster_base + val < alloc_offset) {
            fat_entries[val] = 0;
        } else {
            if (McGetFATentry(port, slot, bad_cluster_base + val - alloc_offset, &fat_entries[val]) != 0)
                goto err;
            if ((fat_entries[val] & 0x80000000) != 0) {
                if (fat_entries[val] >= -1)
                    continue;
                if (fat_entries[val] < -9)
                    continue;
            }
            mask &= ~(1 << val);
        }
    }

    for (val = 0; val < clusters_per_block; val++) {
        if ((mask & (1 << val)) != 0) {
            mcman_6_badblock.blocks[val] = mcman_getfreeclusters2(port, slot, 1);
            if (mcman_6_badblock.blocks[val] < 0)
                goto err;
            mcman_6_badblock.blocks[val] += alloc_offset;
        }
    }

    for (val = 0; val < clusters_per_block; val++) {
        if (((mask & (1 << val)) != 0) && fat_entries[val] != 0) {
            if ((int)(((fat_entries[val] & ~0x80000000) + alloc_offset) / clusters_per_block) == mcman_6_badblock.wr_flag) {
                fat_entries[val] = (mcman_6_badblock.blocks[((fat_entries[val] & ~0x80000000) + alloc_offset) % clusters_per_block] - alloc_offset) | 0x80000000;
            }
        }
    }

    for (val = 0; val < clusters_per_block; val++) {
        if (mcman_6_badblock.blocks[val] != 0 && fat_entries[val] != 0) {
            if (McSetFATentry(port, slot, mcman_6_badblock.blocks[val] - alloc_offset, fat_entries[val]) != 0)
                goto err;
        }
    }

    for (i = 0; i < ifc_clusters; i++) {
        if ((int)devinfo->ifc_list[i] / clusters_per_block == mcman_6_badblock.wr_flag) {
            mask &= ~(1 << ((int)devinfo->ifc_list[i] % clusters_per_block));
            devinfo->ifc_list[i] = mcman_6_badblock.blocks[i];
        }
    }

    if (mask == 0)
        goto done_remap;

    prev_mask = mask;
    for (i = 0; i < fat_clusters; i++) {
        if (i % (int)devinfo->FATentries_per_cluster == 0) {
            if (McReadCluster(port, slot, devinfo->ifc_list[i / (int)devinfo->FATentries_per_cluster], (void **)&mce) != 0)
                goto err;
        }
        if (((int *)mce->cl_data)[i % (int)devinfo->FATentries_per_cluster] / clusters_per_block == mcman_6_badblock.wr_flag) {
            int rem = ((int *)mce->cl_data)[i % (int)devinfo->FATentries_per_cluster] % clusters_per_block;
            mask &= ~(1 << rem);
            ((int *)mce->cl_data)[i % (int)devinfo->FATentries_per_cluster] = mcman_6_badblock.blocks[rem];
            mce->wr_flag = 1;
        }
    }
    if (mask != prev_mask) {
        McFlushCache(port, slot);
        mcman_clearcache(port, slot);
    }
    if (mask == 0)
        goto done_remap;

    prev_mask = mask;
    for (i = 0; i < (int)devinfo->alloc_end; i++) {
        if (McGetFATentry(port, slot, i, &val) != 0)
            goto err;
        if ((int)(((val & ~0x80000000) + alloc_offset) / clusters_per_block) == mcman_6_badblock.wr_flag) {
            int rem = ((val & ~0x80000000) + alloc_offset) % clusters_per_block;
            mask &= ~(1 << rem);
            if (McSetFATentry(port, slot, i, (mcman_6_badblock.blocks[rem] - alloc_offset) | 0x80000000) != 0)
                goto err;
        }
    }
    if (mask != prev_mask) {
        McFlushCache(port, slot);
    }
    if (mask == 0)
        goto done_remap;

    cur_cluster = 0;
    if (McReadDirEntry(port, slot, cur_cluster, 0, (void **)&fse) != 0)
        goto err;
    cur_index = 2;
    dir_len = fse->length;

    {
        int root_end = 1;
        while (1) {
            if (cur_index < dir_len) {
                int ent_cluster, ent_len;
                if (McReadDirEntry(port, slot, cur_cluster, cur_index, (void **)&fse) != 0)
                    goto err;
                ent_cluster = fse->cluster;
                ent_len = fse->length;
                if ((ent_cluster + alloc_offset) / clusters_per_block == mcman_6_badblock.wr_flag) {
                    fse->cluster = mcman_6_badblock.blocks[(ent_cluster + alloc_offset) % clusters_per_block] - alloc_offset;
                    Mc1stCacheEntSetWrFlagOff();
                }
                if (fse->mode & 0x20) {
                    if (McReadDirEntry(port, slot, ent_cluster, 0, (void **)&fse) != 0)
                        goto err;
                    if ((fse->mode & 0x20)
                        && (int)fse->cluster == cur_cluster
                        && (int)fse->dir_entry == cur_index
                        && strcmp(fse->name, ".") == 0) {
                        cur_cluster = ent_cluster;
                        cur_index = 2;
                        dir_len = ent_len;
                        continue;
                    }
                }
                cur_index++;
                continue;
            }
            if (McReadDirEntry(port, slot, cur_cluster, 1, (void **)&fse) != 0)
                goto err;
            if (((int)fse->cluster + alloc_offset) / clusters_per_block == mcman_6_badblock.wr_flag) {
                fse->cluster = mcman_6_badblock.blocks[((int)fse->cluster + alloc_offset) % clusters_per_block] - alloc_offset;
                Mc1stCacheEntSetWrFlagOff();
            }
            if (McReadDirEntry(port, slot, fse->cluster, fse->dir_entry, (void **)&fse) != 0)
                goto err;
            dir_len = fse->length;

            if (McReadDirEntry(port, slot, cur_cluster, 0, (void **)&fse) != 0)
                goto err;
            cur_cluster = fse->cluster;
            cur_index = fse->dir_entry + 1;
            if ((cur_cluster + alloc_offset) / clusters_per_block == mcman_6_badblock.wr_flag) {
                fse->cluster = mcman_6_badblock.blocks[(cur_cluster + alloc_offset) % clusters_per_block] - alloc_offset;
                Mc1stCacheEntSetWrFlagOff();
            }
            if (cur_cluster == 0 && cur_index == root_end)
                break;
        }
    }

done_remap:
    for (val = 0; val < clusters_per_block; val++) {
        if (bad_cluster_base + val >= alloc_offset) {
            if (McSetFATentry(port, slot, bad_cluster_base + val - alloc_offset, -3) != 0)
                goto err;
        }
    }
    McFlushCache(port, slot);
    mcman_clearcache(port, slot);
    mcman_6_badblock.wr_flag = 0;

    for (val = 0; val < clusters_per_block; val++) {
        if (mcman_6_badblock.blocks[val] != 0) {
            if (McReadCluster(port, slot, devinfo->backup_block1 * (int)devinfo->clusters_per_block + val, (void **)&mce) != 0)
                goto err;
            mce->cluster = mcman_6_badblock.blocks[val];
            mce->wr_flag = 1;
        }
    }
    McFlushCache(port, slot);
    return mcman_write_superblock(port, slot);

err:
    mcman_6_badblock.wr_flag = 0;
    return -8;
}

static int mcman_write_superblock(int port, int slot)
{
    MCDevInfo *devinfo = &mcman_2_devinfos[port][slot];
    int i;
    McCacheEntry *mce;

    memset(devinfo->magic, 0, 40);
    strcpy((char *)devinfo->magic, "Sony PS2 Memory Card Format ");
    strcat((char *)devinfo->magic, "1.2.0.0");

    for (i = 0; i < sizeof(MCDevInfo); i += 1024) {
        if (McReadCluster(port, slot, i / 1024, (void **)&mce) != 0)
            return -48;
        mce->wr_flag = 1;
        memcpy(mce->cl_data, (u_char *)devinfo + i,
               (sizeof(MCDevInfo) - i > 1024) ? 1024 : sizeof(MCDevInfo) - i);
    }
    return McFlushCache(port, slot);
}
