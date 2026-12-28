#include "sdk/mcman/mcman_internal.h"

/*
 * Local view of MCDevInfo with signed short blocksize and signed int counters
 * matching PS2 memory card sector and cluster arithmetic.
 */
typedef struct {
    u_char magic[28];
    u_char version[12];
    short pagesize;
    short blocksize;
    short pages_per_block;
    u_short flag;
    int clusters_per_card;
    int alloc_offset;
    int alloc_end;
    int rootdir_cluster;
    int backup_block1;
    int backup_block2;
    u_char unused[8];
    int ifc_list[32];
    int bad_block_list[32];
    u_char cardtype;
    u_char cardflags;
    u_short unused2;
    int cluster_size;
    int FATentries_per_cluster;
    int clusters_per_block;
    int cardform;
    int rootdir_cluster2;
    int unknown1;
    int unknown2;
    int max_allocatable_clusters;
    int unknown3;
    int unknown4;
    int unknown5;
    int free_clusters;
} MCDevInfoS;

typedef struct {
    u_int mode;
    u_int attr;
    u_int size;
    u_char ctime[8];
    u_char atime[8];
    u_char mtime[8];
    u_int hisize;
    u_int private_[6];
} mc_iox_stat_t;

typedef struct {
    mc_iox_stat_t stat;
    char name[256];
    u_int unknown;
} mc_iox_dirent_t;

static int s_check_port = -1;
static int s_check_slot = -1;
static int s_check_block = -1;
static int s_check_result = -10;
static int s_getdir_cluster = -1;

static int mcman_setdevspec(int port, int slot);
static int mcman_checkbadblocks(int port, int slot);
static int mcman_getcluster(int fd);
static int mcman_alloccluster(int fd);
static int mcman_cachedirentry(int port, int slot, const char *filename, McCacheDir *pcacheDir, McFsEntry **pfse, int unknown_flag);
static int mcman_getdirinfo(int port, int slot, McFsEntry *pfse, const char *filename, McCacheDir *pcd, int unknown_flag);
static int mcman_checkblock_format(int port, int slot, int cluster, int flag);
static int mcman_checkBackupBlocks(int port, int slot);
int mcman_clear_direntries(int port, int slot, int cluster, int fsindex, int count);

static int mcman_setdevspec(int port, int slot)
{
    int cardsize;
    MCDevInfoS *mcdi = (MCDevInfoS *)&mcman_2_devinfos[port][slot];

    if (McGetCardSpec(port, slot, &mcdi->pagesize, (u_short *)&mcdi->pages_per_block, &cardsize, &mcdi->cardflags) != 0)
        return -3;

    mcdi->cluster_size = 1024;
    mcdi->blocksize = 1024 / mcdi->pagesize;
    cardsize /= mcdi->pages_per_block;
    mcdi->clusters_per_block = mcdi->pages_per_block / mcdi->blocksize;
    mcdi->clusters_per_card = cardsize * mcdi->clusters_per_block;
    mcdi->flag = 0xff00;
    mcdi->FATentries_per_cluster = 256;
    mcdi->rootdir_cluster2 = mcdi->rootdir_cluster;
    mcdi->unknown1 = 0;
    mcdi->unknown2 = 0;
    mcdi->free_clusters = -1;
    mcdi->unknown5 = -1;

    return 0;
}

static int mcman_checkbadblocks(int port, int slot)
{
    MCDevInfoS *mcdi = (MCDevInfoS *)&mcman_2_devinfos[port][slot];
    int i, j, k;
    int bad_count;
    int half_pagesize;
    int badval;
    int bad_bytes;
    int r;

    mcman_wmemset(mcdi->bad_block_list, 128, -1);
    bad_count = 0;

    if ((mcdi->cardflags & 8) == 0)
        return 0;

    half_pagesize = mcdi->pagesize / 2;
    badval = 0;
    if (mcdi->cardflags & 0x10)
        badval = 0xff;

    for (i = 0; i < mcdi->clusters_per_card / mcdi->clusters_per_block && bad_count < 16; i++) {
        bad_bytes = 0;
        for (j = 0; j < 2; j++) {
            r = McReadPage(port, slot, i * mcdi->pages_per_block + j, mcman_0_pagebuf);
            if (r == -2) {
                mcdi->bad_block_list[bad_count++] = i;
                break;
            }
            if (r != 0)
                return r;

            if ((mcdi->cardflags & 1) == 0) {
                for (k = 0; k < mcdi->pagesize; k++) {
                    if (mcman_0_pagebuf[k] == badval)
                        bad_bytes++;
                    if (bad_bytes >= half_pagesize) {
                        mcdi->bad_block_list[bad_count++] = i;
                        goto next_block;
                    }
                }
            }
        }
next_block:
        ;
    }

    return 0;
}

int mcman_checkformat_ps2(int port, int slot)
{
    MCDevInfoS *mcdi = (MCDevInfoS *)&mcman_2_devinfos[port][slot];
    McFsEntry *fse;
    int r;
    int v_maj, v_min;
    int max_clusters;
    int i, j, count;

    mcman_wmemset(mcdi, sizeof(MCDevInfoS), 0);

    if (mcman_setdevspec(port, slot) != 0)
        return -49;

    r = McReadPage(port, slot, 0, mcman_0_pagebuf);
    if (r == -2)
        return -2;
    if (r != 0)
        return -48;

    if (strncmp("Sony PS2 Memory Card Format ", (char *)mcman_0_pagebuf, 28) != 0)
        return -2;

    v_maj = mcman_0_pagebuf[28] - '0';
    v_min = mcman_0_pagebuf[30] - '0';
    if (v_maj == 1 && v_min == 0)
        return -2;

    memcpy(mcdi, mcman_0_pagebuf, 340);

    if (mcman_checkBackupBlocks(port, slot) != 0)
        return -47;

    if (McReadDirEntry(port, slot, 0, 0, (void **)&fse) != 0)
        return -46;
    if (strcmp(fse->name, ".") != 0)
        return -2;

    if (McReadDirEntry(port, slot, 0, 1, (void **)&fse) != 0)
        return -45;
    if (strcmp(fse->name, "..") != 0)
        return -2;

    mcdi->cardform = 1;
    mcdi->cardtype = 2;

    if (v_maj == 1 && v_min == 1) {
        if (mcdi->backup_block2 * mcdi->clusters_per_block == mcdi->alloc_end) {
            mcdi->alloc_end = mcdi->backup_block2 * mcdi->clusters_per_block - mcdi->alloc_offset;
        }
    }

    max_clusters = (mcdi->clusters_per_card / 1000) * 1000 + 1;
    i = mcdi->alloc_offset;
    count = 0;
    while (count < max_clusters && i < mcdi->alloc_end + mcdi->alloc_offset) {
        if ((i % mcdi->clusters_per_block) == 0 || i == mcdi->alloc_offset) {
            r = 1;
            for (j = 0; j < 16; j++) {
                if (mcdi->bad_block_list[j] == i / mcdi->clusters_per_block)
                    r = 0;
            }
        }
        if (r == 1)
            count++;
        i++;
    }
    mcdi->max_allocatable_clusters = i - mcdi->alloc_offset;

    return 0;
}

int mcman_format2(int port, int slot)
{
    int r;
    int i, j, n;
    int fat_clusters, ifc_clusters;
    int max_alloc, max_cluster, good_clusters, fat_entry;
    MCDevInfoS *mcdi = (MCDevInfoS *)&mcman_2_devinfos[port][slot];
    McCacheEntry *mce;

    if (mcdi->cardform > 0) {
        int ver_major = mcdi->version[0] - '0';
        int ver_minor = mcdi->version[2] - '0';
        if (ver_major < 2 && ver_minor < 2) {
            r = mcman_checkbadblocks(port, slot);
            if (r != 0 && r != -2)
                return -1;
        }
    } else {
        r = mcman_checkbadblocks(port, slot);
        if (r != 0 && r != -2)
            return -1;
    }

    memset(mcdi->magic, 0, 40);
    strcpy((char *)mcdi->magic, "Sony PS2 Memory Card Format ");
    strcat((char *)mcdi->magic, "1.2.0.0");

    n = 8192 / mcdi->cluster_size;
    mcdi->cardform = -1;
    s_check_port = -1;
    s_check_slot = -1;
    s_check_block = -1;
    s_check_result = -10;
    if (n <= 0)
        n = 1;

    for (j = 0; j < n; j++) {
        r = mcman_checkblock_format(port, slot, j, 1);
        if (r == 0)
            return -2;
        if (r != 1)
            return -40;
    }

    fat_clusters = (mcdi->clusters_per_card * sizeof(u_int) - 1) / mcdi->cluster_size + 1;
    ifc_clusters = (fat_clusters * sizeof(u_int) - 1) / mcdi->cluster_size + 1;
    if (ifc_clusters > 32) {
        ifc_clusters = 32;
        fat_clusters = mcdi->FATentries_per_cluster * 32;
    }

    for (i = 0; i < ifc_clusters; i++) {
        if (j >= mcdi->clusters_per_card)
            return -2;
        for (; j < mcdi->clusters_per_card; j++) {
            if (mcman_checkblock_format(port, slot, j, 1) != 0)
                break;
        }
        if (j >= mcdi->clusters_per_card)
            return -2;
        mcdi->ifc_list[i] = j;
        j++;
    }

    for (i = 0; i < fat_clusters; i++) {
        if ((i % mcdi->FATentries_per_cluster) == 0) {
            if (McReadCluster(port, slot, mcdi->ifc_list[i / mcdi->FATentries_per_cluster], (void **)&mce) != 0)
                return -42;
            mce->wr_flag = 1;
        }
        if (j >= mcdi->clusters_per_card)
            return -2;
        for (; j < mcdi->clusters_per_card; j++) {
            r = mcman_checkblock_format(port, slot, j, 1);
            if (r == 1)
                break;
            if (r < 0)
                return -43;
        }
        if (j >= mcdi->clusters_per_card)
            return -2;
        ((int *)mce->cl_data)[i % mcdi->FATentries_per_cluster] = j;
        j++;
    }

    mcdi->backup_block1 = 0;
    mcdi->backup_block2 = 0;
    for (i = (mcdi->clusters_per_card / mcdi->clusters_per_block) - 1; i != 0; i--) {
        r = mcman_checkblock_format(port, slot, i * mcdi->clusters_per_block, 1);
        if (r < 0)
            return -44;
        if (r != 0) {
            if (mcdi->backup_block1 == 0) {
                mcdi->backup_block1 = i;
            } else if (mcdi->backup_block2 == 0) {
                mcdi->backup_block2 = i;
                break;
            }
        }
    }

    if (McEraseBlock(port, slot, mcdi->backup_block2, NULL, NULL) != 0)
        return -45;

    max_alloc = (mcdi->clusters_per_card / 1000) * 1000 + 1;
    max_cluster = i * mcdi->clusters_per_block;
    good_clusters = 0;
    for (; j < max_cluster; j++) {
        r = mcman_checkblock_format(port, slot, j, 0);
        if (r == 1) {
            if (good_clusters == 0) {
                mcdi->alloc_offset = j;
                mcdi->rootdir_cluster = 0;
                fat_entry = -1;
            } else {
                fat_entry = 0x7fffffff;
            }
            good_clusters++;
            if (good_clusters == max_alloc) {
                mcdi->max_allocatable_clusters = j - mcdi->alloc_offset + 1;
            }
        } else if (r == 0) {
            fat_entry = -3;
        } else {
            return -45;
        }
        if (McSetFATentry(port, slot, j - mcdi->alloc_offset, fat_entry) != 0)
            return -46;
    }

    mcdi->alloc_end = i * mcdi->clusters_per_block - mcdi->alloc_offset;
    if (mcdi->max_allocatable_clusters == 0)
        mcdi->max_allocatable_clusters = max_cluster;

    if (good_clusters < mcdi->clusters_per_block)
        return -2;

    for (i = 0; i < sizeof(MCDevInfoS); i += 1024) {
        if (McReadCluster(port, slot, i / 1024, (void **)&mce) != 0)
            return -48;
        mce->wr_flag = 1;
        memcpy(mce->cl_data, (u_char *)mcdi + i,
               (sizeof(MCDevInfoS) - i > 1024) ? 1024 : (sizeof(MCDevInfoS) - i));
    }

    mcdi->rootdir_cluster2 = mcdi->rootdir_cluster;
    mcdi->unknown1 = 0;
    mcdi->unknown2 = 0;
    mcdi->free_clusters = -1;
    mcdi->unknown5 = -1;

    if (McCacheDirEntry(port, slot, (const char *)0, (void *)0, (void *)0, 0) != 0)
        return -49;

    r = McFlushCache(port, slot);
    if (r != 0)
        return r;

    mcdi->cardform = 1;
    return 0;
}

int McCacheDirEntry(int port, int slot, const char *filename, void *cachedir, void *fse, int unknown_flag)
{
    McCacheEntry *mce;
    McFsEntry *pfse;
    McFsEntry *pfse2;
    int r;

    r = McReadCluster(port, slot, (int)fse + mcman_2_devinfos[port][slot].alloc_offset, (void **)&mce);
    if (r != 0)
        return r;

    mcman_wmemset(mce->cl_data, 1024, 0);

    pfse = (McFsEntry *)mce->cl_data;
    pfse->mode = 0x8427;
    if ((sceMcStDateTime *)unknown_flag != NULL) {
        pfse->created = *(sceMcStDateTime *)unknown_flag;
    } else {
        mcman_getmcrtime(&pfse->created);
    }

    memcpy(&pfse->modified, &pfse->created, sizeof(sceMcStDateTime));
    pfse->length = 0;
    pfse->dir_entry = (int)cachedir;
    pfse->cluster = (int)filename;
    strcpy(pfse->name, ".");

    if ((int)filename == 0 && (int)cachedir == 0) {
        pfse[1].created = pfse[0].created;
        pfse->length = 2;
        pfse++;
        pfse->mode = 0xa426;
        pfse->dir_entry = 0;
        pfse->cluster = 0;
    } else {
        McReadDirEntry(port, slot, (int)filename, 0, (void **)&pfse2);
        pfse[1].created = pfse2->created;
        pfse++;
        pfse->mode = 0x8427;
        pfse->dir_entry = pfse2->dir_entry;
        pfse->cluster = pfse2->cluster;
    }

    memcpy(&pfse->modified, &pfse->created, sizeof(sceMcStDateTime));
    pfse->length = 0;
    strcpy(pfse->name, "..");
    mce->wr_flag = 1;

    return 0;
}

static int mcman_getcluster(int fd)
{
    MC_FHANDLE *fh = &mcman_1_fdhandles[fd];
    int port = fh->port;
    int slot = fh->slot;
    MCDevInfoS *mcdi = (MCDevInfoS *)&mcman_2_devinfos[port][slot];
    int cluster;
    int clink;
    int fat;
    int r;

    cluster = fh->position / mcdi->cluster_size;
    if (cluster >= fh->clust_offset) {
        clink = fh->clink;
        cluster -= fh->clust_offset;
    } else {
        clink = fh->freeclink;
    }

    if (clink < 0)
        return -3;

    while (cluster != 0) {
        int offset;
        r = McGetFATentry(port, slot, clink, &fat);
        if (r != 0)
            return r;
        if (fat >= -1)
            return -3;
        cluster--;
        offset = fh->position / mcdi->cluster_size;
        clink = fat & 0x7fffffff;
        fh->clink = clink;
        fh->clust_offset = offset - cluster;
    }

    return clink + mcdi->alloc_offset;
}

static int mcman_alloccluster(int fd)
{
    MC_FHANDLE *fh = &mcman_1_fdhandles[fd];
    int port = fh->port;
    int slot = fh->slot;
    MCDevInfoS *mcdi = (MCDevInfoS *)&mcman_2_devinfos[port][slot];
    McCacheEntry *mce;
    int cluster;
    int clink;
    int fat;
    int r;

    cluster = fh->position / mcdi->cluster_size;
    if (fh->freeclink >= 0 && fh->clust_offset != 0 && cluster >= fh->clust_offset) {
        clink = fh->clink;
        cluster -= fh->clust_offset;
    } else {
        clink = fh->freeclink;
        if (clink < 0) {
            clink = mcman_getfreeclusters2(port, slot, 1);
            if (clink < 0)
                return clink;
            mcman_get1stcacheEntp();
            fh->freeclink = clink;
            r = mcman_close2(fd);
            if (r != 0)
                return r;
            McFlushCache(port, slot);
        }
    }

    while (cluster != 0) {
        r = McGetFATentry(port, slot, clink, &fat);
        if (r != 0)
            return r;
        if (fat >= -1) {
            fat = mcman_getfreeclusters2(port, slot, 1);
            if (fat < 0)
                return fat;
            fat |= 0x80000000;
            mce = mcman_get1stcacheEntp();
            r = McSetFATentry(port, slot, clink, fat);
            if (r != 0)
                return r;
            mcman_addcacheentry(mce);
        }
        clink = fat & 0x7fffffff;
        cluster--;
    }

    {
        int offset = fh->position / mcdi->cluster_size;
        fh->clink = clink;
        fh->clust_offset = offset;
    }
    return 0;
}

int mcman_getfreeclusters2(int port, int slot, int flag)
{
    MCDevInfoS *mcdi = (MCDevInfoS *)&mcman_2_devinfos[port][slot];
    McCacheEntry *mce1, *mce2;
    int free_cnt;
    int i;
    int fat_cluster;
    int r;

    free_cnt = 0;
    for (i = mcdi->unknown2; i < mcdi->max_allocatable_clusters; i++) {
        fat_cluster = i / mcdi->FATentries_per_cluster;
        if ((i % mcdi->FATentries_per_cluster) == 0 || i == mcdi->unknown2) {
            r = McReadCluster(port, slot, mcdi->ifc_list[fat_cluster / mcdi->FATentries_per_cluster], (void **)&mce1);
            if (r != 0)
                return r;
        }
        if ((i % mcdi->FATentries_per_cluster) == 0 || i == mcdi->unknown2) {
            r = McReadCluster(port, slot, ((int *)mce1->cl_data)[fat_cluster % mcdi->FATentries_per_cluster], (void **)&mce2);
            if (r != 0)
                return r;
        }
        if (((int *)mce2->cl_data)[i % mcdi->FATentries_per_cluster] >= 0) {
            if ((i + mcdi->alloc_offset) / mcdi->clusters_per_block != mcman_6_badblock.wr_flag) {
                if (flag != 0) {
                    ((int *)mce2->cl_data)[i % mcdi->FATentries_per_cluster] = -1;
                    mce2->wr_flag = 1;
                    mcdi->unknown2 = i;
                    mcdi->free_clusters--;
                    return i;
                }
                free_cnt++;
            }
        }
    }

    if (flag == 0) {
        mcdi->free_clusters = free_cnt;
        if (free_cnt != 0)
            return free_cnt;
    }
    return -3;
}

int mcman_dread2(int fd, mc_io_dirent_t *dirent)
{
    MC_FHANDLE *fh = &mcman_1_fdhandles[fd];
    int port = mcman_1_fdhandles[fd].port;
    int slot = mcman_1_fdhandles[fd].slot;
    McFsEntry *fse;
    int r;

    while (fh->position < fh->filesize) {
        r = McReadDirEntry(port, slot, fh->freeclink, fh->position, (void **)&fse);
        if (r != 0)
            return r;
        if (fse->mode & 0x8000)
            break;
        fh->position++;
    }

    if (fh->position >= fh->filesize)
        return 0;

    fh->position++;
    mcman_wmemset(dirent, sizeof(mc_iox_dirent_t), 0);

    strcpy(((mc_iox_dirent_t *)dirent)->name, fse->name);
    ((mc_iox_dirent_t *)dirent)->name[32] = 0;

    if (fse->mode & 0x0001) dirent->stat.mode |= 0x0001;
    if (fse->mode & 0x0002) dirent->stat.mode |= 0x0002;
    if (fse->mode & 0x0004) dirent->stat.mode |= 0x0004;
    if (fse->mode & 0x1000) dirent->stat.mode |= 0x1000;
    if (fse->mode & 0x0800) dirent->stat.mode |= 0x0800;
    if (fse->mode & 0x0008) dirent->stat.mode |= 0x0008;
    if (fse->mode & 0x0020)
        dirent->stat.mode |= 0x0020;
    else
        dirent->stat.mode |= 0x0010;

    dirent->stat.attr = fse->attr;
    dirent->stat.size = fse->length;
    memcpy(dirent->stat.ctime, &fse->created, sizeof(sceMcStDateTime));
    memcpy(dirent->stat.mtime, &fse->modified, sizeof(sceMcStDateTime));

    return 1;
}

int mcman_getstat2(int port, int slot, const char *filename, mc_io_stat_t *stat)
{
    mc_iox_stat_t *s = (mc_iox_stat_t *)stat;
    McFsEntry *fse;
    int r;

    r = mcman_cachedirentry(port, slot, filename, NULL, &fse, 1);
    if (r != 0)
        return r;

    mcman_wmemset(s, sizeof(mc_iox_stat_t), 0);

    if (fse->mode & 0x0001) s->mode |= 0x0001;
    if (fse->mode & 0x0002) s->mode |= 0x0002;
    if (fse->mode & 0x0004) s->mode |= 0x0004;
    if (fse->mode & 0x1000) s->mode |= 0x1000;
    if (fse->mode & 0x0800) s->mode |= 0x0800;
    if (fse->mode & 0x0008) s->mode |= 0x0008;
    if (fse->mode & 0x0020)
        s->mode |= 0x0020;
    else
        s->mode |= 0x0010;

    s->attr = fse->attr;
    if ((fse->mode & 0x0020) == 0)
        s->size = fse->length;

    memcpy(s->ctime, &fse->created, sizeof(sceMcStDateTime));
    memcpy(s->mtime, &fse->modified, sizeof(sceMcStDateTime));

    return 0;
}

int mcman_setinfo2(int port, int slot, const char *filename, sceMcTblGetDir *info, int flags)
{
    McFsEntry fse_copy;
    McCacheDir cacheDir;
    McFsEntry *fse;
    int r;

    r = mcman_cachedirentry(port, slot, filename, &cacheDir, &fse, 1);
    if (r == 3)
        return -5;
    if (r > 0)
        return -4;
    if (r != 0)
        return r;

    if (cacheDir.cluster == 0 && cacheDir.fsindex < 2)
        return -5;

    if (flags & 0x10) {
        if (strcmp(".", (char *)info->EntryName) == 0 ||
            strcmp("..", (char *)info->EntryName) == 0 ||
            info->EntryName[0] == 0 ||
            mcman_chrpos((char *)info->EntryName, '/') >= 0 ||
            cacheDir.fsindex < 2 ||
            mcman_checkpath((char *)info->EntryName) == 0)
            return -4;

        r = McReadDirEntry(port, slot, cacheDir.cluster, 0, (void **)&fse);
        if (r != 0)
            return r;
        r = McReadDirEntry(port, slot, fse->cluster, fse->dir_entry, (void **)&fse);
        if (r != 0)
            return r;

        fse_copy = *fse;
        r = mcman_getdirinfo(port, slot, &fse_copy, (char *)info->EntryName, NULL, 1);
        switch (r) {
        case 0:
            return -4;
        case 1:
            break;
        case 2:
            return -5;
        default:
            return r;
        }
    }

    r = McReadDirEntry(port, slot, cacheDir.cluster, cacheDir.fsindex, (void **)&fse);
    if (r != 0)
        return r;

    Mc1stCacheEntSetWrFlagOff();

    if (flags & 0x08) {
        fse->attr = info->Reserve2;
    }
    if (flags & 0x04) {
        if (fse->mode & 0x20) {
            int mask = (mcman_dreadResv == 0) ? 0x180f : -1;
            fse->mode = (fse->mode & ~mask) | (info->AttrFile & mask);
        }
    }
    if (flags & 0x200) {
        if (fse->mode & 0x20) {
            int mask = (mcman_dreadResv != 0) ? -1 : 0x180f;
            fse->mode = (fse->mode & ~mask) | (info->AttrFile & mask);
        }
    }
    if (flags & 0x01) {
        memcpy(&fse->created, &info->_Create, sizeof(sceMcStDateTime));
    }
    if (flags & 0x02) {
        memcpy(&fse->modified, &info->_Modify, sizeof(sceMcStDateTime));
    }
    if (flags & 0x10) {
        strncpy(fse->name, (char *)info->EntryName, 32);
        fse->name[31] = 0;
    }

    return 0;
}
int mcman_read2(int fd, void *buffer, int nbyte)
{
    int port = mcman_1_fdhandles[fd].port;
    int slot = mcman_1_fdhandles[fd].slot;
    MCDevInfoS *mcdi = (MCDevInfoS *)&mcman_2_devinfos[port][slot];
    MC_FHANDLE *fh = &mcman_1_fdhandles[fd];
    McCacheEntry *mce;
    int rpos;
    int offset;
    int size;
    int cluster;
    int r;

    if (fh->position >= fh->filesize)
        return 0;

    nbyte = (nbyte < fh->filesize - fh->position) ? nbyte : (fh->filesize - fh->position);

    rpos = 0;
    while (nbyte != 0) {
        offset = fh->position % mcdi->cluster_size;
        size = (mcdi->cluster_size - offset < nbyte) ? (mcdi->cluster_size - offset) : nbyte;

        cluster = mcman_getcluster(fd);
        if (cluster <= 0)
            return cluster;

        r = McReadCluster(port, slot, cluster, (void **)&mce);
        if (r != 0)
            return r;

        memcpy((u_char *)buffer + rpos, mce->cl_data + offset, size);
        mce->rd_flag = 1;
        rpos += size;
        fh->position += size;
        nbyte -= size;
    }

    return rpos;
}

int mcman_write2(int fd, void *buffer, int nbyte)
{
    int port = mcman_1_fdhandles[fd].port;
    int slot = mcman_1_fdhandles[fd].slot;
    MCDevInfoS *mcdi = (MCDevInfoS *)&mcman_2_devinfos[port][slot];
    MC_FHANDLE *fh = &mcman_1_fdhandles[fd];
    McCacheEntry *mce;
    int wpos;
    int cluster;
    int offset;
    int size;
    int r;

    if (nbyte != 0 && fh->unknown2 == 0) {
        fh->unknown2 = 1;
        r = mcman_close2(fd);
        if (r != 0)
            return r;
        r = McFlushCache(fh->port, fh->slot);
        if (r != 0)
            return r;
    }

    wpos = 0;
    while (nbyte != 0) {
        cluster = mcman_getcluster(fd);
        if (cluster == -3) {
            r = mcman_alloccluster(fd);
            if (r == -3) {
                McFlushCache(port, slot);
                return -3;
            }
            if (r != 0)
                return r;
            cluster = mcman_getcluster(fd);
        } else if (cluster < 0) {
            return cluster;
        }

        r = McReadCluster(port, slot, cluster, (void **)&mce);
        if (r != 0)
            return r;

        mce->rd_flag = 1;
        offset = fh->position % mcdi->cluster_size;
        size = (mcdi->cluster_size - offset < nbyte) ? (mcdi->cluster_size - offset) : nbyte;

        memcpy(mce->cl_data + offset, (u_char *)buffer + wpos, size);
        mce->wr_flag = 1;

        fh->position += size;
        fh->filesize = (fh->position >= fh->filesize) ? fh->position : fh->filesize;

        nbyte -= size;
        wpos += size;
    }

    r = mcman_close2(fd);
    if (r != 0)
        return r;

    return wpos;
}

int mcman_close2(int fd)
{
    static McFsEntry fse_close;
    int port = mcman_1_fdhandles[fd].port;
    int slot = mcman_1_fdhandles[fd].slot;
    MC_FHANDLE *fh = &mcman_1_fdhandles[fd];
    McFsEntry *fse1;
    McFsEntry *fse2;
    int r;

    if (McReadDirEntry(port, slot, fh->cluster, fh->fsindex, (void **)&fse1) != 0)
        return -31;

    if (fh->unknown2 == 0)
        fse1->mode |= 0x80;
    else
        fse1->mode &= ~0x80;

    mcman_getmcrtime(&fse1->modified);
    fse1->cluster = fh->freeclink;
    fse1->length = fh->filesize;
    Mc1stCacheEntSetWrFlagOff();

    memcpy(&fse_close.modified, &fse1->modified, sizeof(sceMcStDateTime));

    r = McReadDirEntry(port, slot, fh->parent_cluster, fh->field_2c, (void **)&fse2);
    if (r != 0)
        return r;

    memcpy(&fse2->modified, &fse_close.modified, sizeof(sceMcStDateTime));
    Mc1stCacheEntSetWrFlagOff();

    return 0;
}

int mcman_getentspace2(int port, int slot, const char *dirname)
{
    McFsEntry fse_copy;
    McCacheDir cacheDir;
    McFsEntry *fse;
    int i, space;
    int r;

    r = mcman_cachedirentry(port, slot, dirname, &cacheDir, &fse, 1);
    if (r > 0)
        return -4;
    if (r < 0)
        return r;

    fse_copy = *fse;
    space = fse_copy.length & 1;
    for (i = 0; i < (int)fse_copy.length; i++) {
        r = McReadDirEntry(port, slot, fse_copy.cluster, i, (void **)&fse);
        if (r != 0)
            return r;
        if ((fse->mode & 0x8000) == 0)
            space++;
    }

    return space;
}

static int mcman_cachedirentry(int port, int slot, const char *filename, McCacheDir *pcacheDir, McFsEntry **pfse, int unknown_flag)
{
    static McFsEntry fse_cache;
    McCacheDir curDir;
    McCacheDir dummyDir;
    McFsEntry *fse;
    MCDevInfoS *mcdi = (MCDevInfoS *)&mcman_2_devinfos[port][slot];
    int r;

    if (pcacheDir == NULL) {
        pcacheDir = &dummyDir;
        dummyDir.maxent = -1;
    }

    if (*(const u_char *)filename == '/') {
        filename++;
        curDir.cluster = 0;
        curDir.fsindex = 0;
    } else {
        curDir.cluster = mcdi->rootdir_cluster2;
        curDir.fsindex = mcdi->unknown1;
    }

    r = McReadDirEntry(port, slot, curDir.cluster, curDir.fsindex, (void **)&fse);
    if (r != 0)
        return r;

    if (*(const u_char *)filename == 0) {
        if ((fse->mode & 0x8000) == 0)
            return 2;
        if ((fse->mode & 0x2000) && mcman_dreadResv == 0)
            return 3;
        if (pcacheDir != NULL) {
            fse_cache = *fse;
            r = mcman_getdirinfo(port, slot, &fse_cache, ".", pcacheDir, unknown_flag);
            if (r < 0)
                return r;
            McReadDirEntry(port, slot, pcacheDir->cluster, pcacheDir->fsindex, (void **)pfse);
            if (r > 0)
                return 2;
            return r;
        }
        *pfse = fse;
        return 0;
    }

    while (*(const u_char *)filename != 0) {
        int pos;

        if ((fse->mode & 0x05) != 0x05 && mcman_dreadResv == 0)
            return -5;
        if (mcman_chrpos(filename, '/') < 0)
            strlen(filename);

        fse_cache = *fse;
        r = mcman_getdirinfo(port, slot, &fse_cache, filename, pcacheDir, unknown_flag);
        if (r < 0)
            return r;
        if (r > 0) {
            if (mcman_chrpos(filename, '/') >= 0)
                return 2;
            pcacheDir->cluster = curDir.cluster;
            pcacheDir->fsindex = curDir.fsindex;
            if (r == 1)
                return 1;
            return 3;
        }

        pos = mcman_chrpos(filename, '/');
        if (pos >= 0 && ((const u_char *)filename)[pos + 1] != 0) {
            filename += mcman_chrpos(filename, '/') + 1;
            curDir.cluster = pcacheDir->cluster;
            curDir.fsindex = pcacheDir->fsindex;
            McReadDirEntry(port, slot, pcacheDir->cluster, pcacheDir->fsindex, (void **)&fse);
            if ((fse->mode & 0x20) == 0)
                return 2;
        } else {
            McReadDirEntry(port, slot, pcacheDir->cluster, pcacheDir->fsindex, (void **)pfse);
            return 0;
        }
    }

    return 0;
}

static int mcman_getdirinfo(int port, int slot, McFsEntry *pfse, const char *filename, McCacheDir *pcd, int unknown_flag)
{
    McFsEntry *fse;
    int pos;
    int ret;
    int i;
    int r;

    pos = mcman_chrpos(filename, '/');
    if (pos < 0)
        pos = strlen(filename);

    ret = 0;
    if (pos == 2 && strncmp(filename, "..", 2) == 0) {
        r = McReadDirEntry(port, slot, pfse->cluster, 0, (void **)&fse);
        if (r != 0)
            return r;
        r = McReadDirEntry(port, slot, fse->cluster, 0, (void **)&fse);
        if (r != 0)
            return r;
        if (pcd != NULL) {
            pcd->cluster = fse->cluster;
            pcd->fsindex = fse->dir_entry;
        }
        r = McReadDirEntry(port, slot, fse->cluster, fse->dir_entry, (void **)&fse);
        if (r != 0)
            return r;
        *pfse = *fse;
        if ((fse->mode & 0x2000) && mcman_dreadResv == 0) {
            ret = 2;
            if (pcd == NULL || pcd->maxent < 0)
                return 3;
        } else {
            ret = 1;
            if (pcd == NULL || pcd->maxent < 0)
                return 0;
        }
    } else if (pos == 1 && strncmp(filename, ".", 1) == 0) {
        r = McReadDirEntry(port, slot, pfse->cluster, 0, (void **)&fse);
        if (r != 0)
            return r;
        if (pcd != NULL) {
            pcd->cluster = fse->cluster;
            pcd->fsindex = fse->dir_entry;
        }
        if ((fse->mode & 0x2000) && mcman_dreadResv == 0) {
            ret = 2;
            if (pcd == NULL || pcd->maxent < 0)
                return 3;
        } else {
            ret = 1;
            if (pcd == NULL || pcd->maxent < 0)
                return 0;
        }
    }

    if (pcd != NULL && pcd->maxent >= 0) {
        pcd->maxent = pfse->length;
    }

    for (i = 0; i < (int)pfse->length; i++) {
        r = McReadDirEntry(port, slot, pfse->cluster, i, (void **)&fse);
        if (r != 0)
            return r;

        if ((fse->mode & 0x8000) == 0) {
            if (pcd != NULL && i < pcd->maxent)
                pcd->maxent = i;
        }

        if (unknown_flag != 0) {
            if ((fse->mode & 0x8000) == 0)
                continue;
        } else {
            if (fse->mode & 0x8000)
                continue;
        }

        if (ret != 0)
            continue;

        if ((pos >= 11 && strncmp(filename + 10, fse->name + 10, pos - 10) == 0 &&
             strncmp(filename, fse->name, (strlen(fse->name) < (size_t)pos) ? (size_t)pos : strlen(fse->name)) == 0) ||
            strncmp(filename, fse->name, (strlen(fse->name) < (size_t)pos) ? (size_t)pos : strlen(fse->name)) == 0) {
            if ((fse->mode & 0x2000) && mcman_dreadResv == 0)
                ret = 2;
            else
                ret = 1;

            if (pcd == NULL)
                break;

            pcd->cluster = pfse->cluster;
            pcd->fsindex = i;
            if (pcd->maxent < 0)
                break;
        }
    }

    if (ret == 2)
        return 2;
    return (ret != 0) ? 0 : 1;
}
int mcman_open2(int port, int slot, const char *filename, int flags)
{
    static McFsEntry fse_open1;
    static McFsEntry fse_open2;
    McCacheDir cacheDir;
    McFsEntry *fse1;
    McFsEntry *fse2;
    int fat_entry;
    int fd;
    MC_FHANDLE *fh;
    MCDevInfoS *mcdi;
    int r;
    int i;
    int cluster;
    McCacheEntry *mce;

    if (flags & 0x200)
        flags |= 0x2;

    if (*(const u_char *)filename == 0 || mcman_checkpath(filename) == 0)
        return -4;

    for (fd = 0; fd < 3; fd++) {
        if (mcman_1_fdhandles[fd].status == 0)
            break;
    }
    if (fd == 3)
        return -7;

    fh = &mcman_1_fdhandles[fd];
    mcdi = (MCDevInfoS *)&mcman_2_devinfos[port][slot];
    mcman_wmemset(fh, sizeof(MC_FHANDLE), 0);

    cacheDir.maxent = 0;
    if ((flags & 0x240) == 0)
        cacheDir.maxent = -1;

    fse1 = NULL;
    r = mcman_cachedirentry(port, slot, filename, &cacheDir, &fse1, 1);
    if (r < 0)
        return r;

    if (fse1 != NULL)
        fse_open1 = *fse1;

    if (flags == 0) {
        if ((fse1->mode & 0x8000) == 0)
            r = 1;
    }

    if (r == 2)
        return -4;
    if (r == 3)
        return -5;

    if (r == 0) {
        if (flags & 0x40)
            return -4;
    } else if (flags & 0x40) {
        if (cacheDir.cluster != mcdi->rootdir_cluster || cacheDir.fsindex != 0)
            return -5;
    }

    if ((flags & 0x240) && r != 0) {
        if (cacheDir.maxent >= 20 && cacheDir.cluster != mcdi->rootdir_cluster)
            return -5;
    }

    if (r == 1 && (flags & 0x240) == 0)
        return -4;

    fh->freeclink = -1;
    fh->clink = -1;
    fh->clust_offset = 0;
    fh->filesize = 0;
    fh->position = 0;
    fh->port = port;
    fh->slot = slot;
    fh->unknown2 = 0;
    fh->rdflag = flags & 0x1;
    fh->wrflag = flags & 0x2;
    fh->unknown1 = 0;
    fh->cluster = cacheDir.cluster;
    fh->fsindex = cacheDir.fsindex;

    if (r == 0) {
        if (mcman_dreadResv == 0 && (flags & 0x2) && (fse_open1.mode & 0x2) == 0)
            return -5;
        if (mcman_dreadResv == 0 && (flags & 0x1) && (fse_open1.mode & 0x1) == 0)
            return -5;

        r = McReadDirEntry(port, slot, cacheDir.cluster, 0, (void **)&fse2);
        if (r != 0)
            return r;

        fh->parent_cluster = fse2->cluster;
        fh->field_2c = fse2->dir_entry;

        if ((fse_open1.mode & 0x20) && mcman_dreadResv == 0) {
            if ((fse_open1.mode & 0x1) == 0 || (fse_open1.mode & 0x4) == 0)
                return -5;
            fh->freeclink = fse_open1.cluster;
            fh->filesize = fse_open1.length;
            fh->clink = fh->freeclink;
            fh->rdflag = 0;
            fh->wrflag = 0;
            fh->unknown1 = 0;
            fh->drdflag = 1;
            fh->status = 1;
            return fd;
        }

        if (flags & 0x2) {
            for (i = 0; i < 3; i++) {
                if (mcman_1_fdhandles[i].status != 0 &&
                    mcman_1_fdhandles[i].port == port &&
                    mcman_1_fdhandles[i].slot == slot &&
                    mcman_1_fdhandles[i].cluster == cacheDir.cluster &&
                    mcman_1_fdhandles[i].fsindex == cacheDir.fsindex &&
                    mcman_1_fdhandles[i].wrflag != 0)
                    return -5;
            }
        }

        if (flags & 0x200) {
            r = McEraseBlock2(port, slot, cacheDir.cluster, (void **)cacheDir.fsindex, (void *)0);
            McFlushCache(port, slot);
            if (r != 0)
                return -43;
            if (cacheDir.maxent > cacheDir.fsindex)
                cacheDir.maxent = cacheDir.fsindex;
        } else {
            fh->freeclink = fse_open1.cluster;
            fh->filesize = fse_open1.length;
            fh->clink = fh->freeclink;
            fh->rdflag = fh->rdflag && (fse_open1.mode & 1);
            fh->wrflag = fh->wrflag && (fse_open1.mode & 2);
            fh->status = 1;
            return fd;
        }
    } else {
        fh->parent_cluster = cacheDir.cluster;
        fh->field_2c = cacheDir.fsindex;
    }

    r = McReadDirEntry(port, slot, fh->parent_cluster, fh->field_2c, (void **)&fse1);
    if (r != 0)
        return r;

    fse_open2 = *fse1;

    if (fse_open2.length == (u_int)cacheDir.maxent) {
        if ((fse_open2.length % (mcdi->cluster_size / sizeof(McFsEntry))) == 0) {
            int cl_cnt = fse_open2.length / (mcdi->cluster_size / sizeof(McFsEntry));
            cluster = fse_open2.cluster;
            if (cluster == 0 && cl_cnt >= 2) {
                if (mcman_getFATindex(port, slot, cl_cnt - 1) >= 0) {
                    cluster = mcman_getFATindex(port, slot, cl_cnt - 1);
                    cl_cnt = 1;
                }
            }
            while (cl_cnt-- != 0) {
                r = McGetFATentry(port, slot, cluster, &fat_entry);
                if (r != 0)
                    return r;
                if (fat_entry >= -1) {
                    fat_entry = mcman_getfreeclusters2(port, slot, 1);
                    if (fat_entry < 0)
                        return fat_entry;
                    mce = mcman_get1stcacheEntp();
                    fat_entry |= 0x80000000;
                    r = McSetFATentry(port, slot, cluster, fat_entry);
                    if (r != 0)
                        return r;
                    mcman_addcacheentry(mce);
                }
                cluster = fat_entry & 0x7fffffff;
            }
        }
        r = McFlushCache(port, slot);
        if (r != 0)
            return r;
        fse_open2.length++;
    }

    i = -1;
    while (1) {
        r = mcman_chrpos(filename + i + 1, '/');
        if (r < 0)
            break;
        i += r + 1;
    }
    filename += i + 1;

    cluster = 0;
    if (flags & 0x40) {
        cluster = mcman_getfreeclusters2(port, slot, 1);
        if (cluster < 0)
            return cluster;
    }

    mce = mcman_get1stcacheEntp();
    mcman_getmcrtime(&fse_open2.modified);

    r = McReadDirEntry(port, slot, fse_open2.cluster, cacheDir.maxent, (void **)&fse2);
    if (r != 0)
        return r;

    mcman_wmemset(fse2, sizeof(McFsEntry), 0);
    strncpy(fse2->name, filename, 32);
    memcpy(&fse2->created, &fse_open2.modified, sizeof(sceMcStDateTime));
    memcpy(&fse2->modified, &fse_open2.modified, sizeof(sceMcStDateTime));
    Mc1stCacheEntSetWrFlagOff();
    mcman_addcacheentry(mce);

    if (mcman_dreadResv == 0)
        flags &= ~0x2000;

    if (flags & 0x40) {
        fse2->mode = (flags & 0x2000) | ((flags & 0x1800) | 0x8427U);
        fse2->length = 2;
        fse2->cluster = cluster;
        if (McCacheDirEntry(port, slot, (const char *)(int)fse_open2.cluster,
                            (void *)cacheDir.maxent, (void *)cluster,
                            (int)&fse2->created) != 0)
            return -46;
        r = McReadDirEntry(port, slot, fh->parent_cluster, fh->field_2c, (void **)&fse1);
        if (r != 0)
            return r;
        *fse1 = fse_open2;
        Mc1stCacheEntSetWrFlagOff();
        r = McFlushCache(port, slot);
        if (r != 0)
            return r;
        return 0;
    } else {
        fse2->mode = (flags & 0x2000) | ((flags & 0x1800) | 0x8417U);
        fse2->cluster = -1;
        fh->cluster = fse_open2.cluster;
        fh->fsindex = cacheDir.maxent;
        r = McReadDirEntry(port, slot, fh->parent_cluster, fh->field_2c, (void **)&fse1);
        if (r != 0)
            return r;
        *fse1 = fse_open2;
        Mc1stCacheEntSetWrFlagOff();
        r = McFlushCache(port, slot);
        if (r != 0)
            return r;
        fh->unknown2 = 1;
        fh->status = 1;
        return fd;
    }
}

int mcman_chdir(int port, int slot, const char *newdir, char *currentdir)
{
    McCacheDir cacheDir;
    McFsEntry *fse1;
    McFsEntry *fse2;
    MCDevInfoS *mcdi;
    int cluster;
    int len;
    int i;
    int r;

    if (mcman_checkpath(newdir) == 0)
        return -4;

    cacheDir.maxent = -1;
    mcdi = (MCDevInfoS *)&mcman_2_devinfos[port][slot];
    r = mcman_cachedirentry(port, slot, newdir, &cacheDir, &fse1, 1);
    if (r < 0)
        return r;
    if (r == 1 || r == 2)
        return -4;

    mcdi->rootdir_cluster2 = cacheDir.cluster;
    mcdi->unknown1 = cacheDir.fsindex;
    cluster = cacheDir.cluster;

    if (strcmp(fse1->name, "..") == 0) {
        r = McReadDirEntry(port, slot, fse1->cluster, 0, (void **)&fse1);
        if (r != 0)
            return r;
    }
    if (strcmp(fse1->name, ".") == 0) {
        mcdi->rootdir_cluster2 = fse1->cluster;
        mcdi->unknown1 = fse1->dir_entry;
        cluster = fse1->cluster;
        r = McReadDirEntry(port, slot, cluster, fse1->dir_entry, (void **)&fse1);
        if (r != 0)
            return r;
    }

    r = McReadDirEntry(port, slot, cluster, mcdi->unknown1, (void **)&fse2);
    if (r != 0)
        return r;
    r = McReadDirEntry(port, slot, fse2->cluster, 0, (void **)&fse2);
    if (r != 0)
        return r;

    if (mcdi->rootdir_cluster2 != (int)fse2->cluster || mcdi->unknown1 != (int)fse2->dir_entry)
        return -6;

    currentdir[0] = 0;
    while (strcmp(fse1->name, ".") != 0) {
        len = (strlen(fse1->name) < 32) ? strlen(fse1->name) : 32;
        if (strlen(currentdir) != 0) {
            for (i = strlen(currentdir); i >= 0; i--)
                ((u_char *)currentdir)[i + len + 1] = ((u_char *)currentdir)[i];
            currentdir[len] = '/';
            strncpy(currentdir, fse1->name, len);
        } else {
            strncpy(currentdir, fse1->name, 32);
            currentdir[32] = 0;
        }
        r = McReadDirEntry(port, slot, cluster, 0, (void **)&fse1);
        if (r != 0)
            return r;
        cluster = fse1->cluster;
        r = McReadDirEntry(port, slot, cluster, fse1->dir_entry, (void **)&fse1);
        if (r != 0)
            return r;
    }

    strlen(fse1->name);
    for (i = strlen(currentdir); i >= 0; i--)
        ((u_char *)currentdir)[i + 1] = ((u_char *)currentdir)[i];
    currentdir[0] = '/';

    return 0;
}

static int mcman_checkblock_format(int port, int slot, int cluster, int flag)
{
    MCDevInfoS *mcdi = (MCDevInfoS *)&mcman_2_devinfos[port][slot];
    int block;
    int page_base;
    int words;
    u_int fill;
    int i, j;
    int r;

    block = cluster / mcdi->clusters_per_block;

    if (s_check_port == port && s_check_slot == slot && s_check_block == block)
        return s_check_result;

    s_check_port = port;
    s_check_slot = slot;
    s_check_block = block;
    s_check_result = -9;

    for (j = 0; j < 16; j++) {
        if (mcdi->bad_block_list[j] < 0)
            break;
        if (mcdi->bad_block_list[j] == block) {
            s_check_result = 0;
            return 0;
        }
    }

    if (flag == 0) {
        s_check_result = 1;
        return 1;
    }

    for (i = 1; i < mcdi->pages_per_block; i++)
        mcman_5_sparebuf[i] = NULL;
    mcman_5_sparebuf[0] = mcman_0_pagebuf;

    page_base = block * mcdi->pages_per_block;
    words = mcdi->pagesize / sizeof(u_int);
    fill = 0xffffffff;
    if ((mcdi->cardflags & 0x10) == 0)
        fill = 0;

    for (j = 0; j < words; j++)
        ((u_int *)mcman_0_pagebuf)[j] = fill;

    r = McEraseBlock(port, slot, block, mcman_5_sparebuf, mcman_4_eccdata);
    if (r == -8)
        return 0;
    if (r != 0)
        return -1;

    for (i = 1; i < mcdi->pages_per_block; i++) {
        r = McWritePage(port, slot, i + page_base, mcman_0_pagebuf, mcman_4_eccdata);
        if (r == -8)
            return 0;
        if (r != 0)
            return -2;
    }

    for (i = 1; i < mcdi->pages_per_block; i++) {
        r = McReadPage(port, slot, i + page_base, mcman_0_pagebuf);
        if (r == -2)
            return 0;
        if (r != 0)
            return -3;
        for (j = 0; j < words; j++) {
            if (((u_int *)mcman_0_pagebuf)[j] != fill) {
                s_check_result = 0;
                return 0;
            }
        }
    }

    r = McEraseBlock(port, slot, block, NULL, NULL);
    if (r == -8)
        return 0;
    if (r != 0)
        return -1;

    r = McWritePage(port, slot, page_base, mcman_0_pagebuf, mcman_4_eccdata);
    if (r == -8)
        return 0;
    if (r != 0)
        return -2;

    r = McReadPage(port, slot, page_base, mcman_0_pagebuf);
    if (r == -2)
        return 0;
    if (r != 0)
        return -3;
    for (j = 0; j < words; j++) {
        if (((u_int *)mcman_0_pagebuf)[j] != fill) {
            s_check_result = 0;
            return 0;
        }
    }

    r = McEraseBlock(port, slot, block, NULL, NULL);
    if (r == -8)
        return 0;
    if (r != 0)
        return -4;

    for (i = 0; i < mcdi->pages_per_block; i++) {
        if (McReadPage(port, slot, i + page_base, mcman_0_pagebuf) != 0)
            return -5;
        for (j = 0; j < words; j++) {
            if (((u_int *)mcman_0_pagebuf)[j] != ~fill) {
                s_check_result = 0;
                return 0;
            }
        }
    }

    s_check_result = 1;
    return 1;
}

int McEraseBlock2(int port, int slot, int block, void **pagebuf, void *eccbuf)
{
    int cluster = block;
    int fsindex = (int)pagebuf;
    int flag = (int)eccbuf;
    MCDevInfoS *mcdi = (MCDevInfoS *)&mcman_2_devinfos[port][slot];
    McFsEntry *fse;
    int fat_entry;
    int i;
    int r;

    r = McReadDirEntry(port, slot, cluster, fsindex, (void **)&fse);
    if (r != 0)
        return r;

    if (((u_char *)fse->name)[0] == '.') {
        if (((u_char *)fse->name)[1] == 0 || ((u_char *)fse->name)[1] == '.')
            return -4;
    }

    for (i = 0; i < 3; i++) {
        if (mcman_1_fdhandles[i].status != 0 &&
            mcman_1_fdhandles[i].port == port &&
            mcman_1_fdhandles[i].slot == slot &&
            mcman_1_fdhandles[i].cluster == cluster &&
            mcman_1_fdhandles[i].fsindex == fsindex)
            return -5;
    }

    if (flag == 0)
        fse->mode &= ~0x8000;
    else
        fse->mode |= 0x8000;

    Mc1stCacheEntSetWrFlagOff();
    r = McFlushCache(port, slot);
    if (r != 0)
        return r;

    cluster = fse->cluster;
    if (cluster < 0)
        return 0;

    if (cluster < mcdi->unknown2)
        mcdi->unknown2 = cluster;
    mcdi->unknown5 = -1;

    do {
        r = McGetFATentry(port, slot, cluster, &fat_entry);
        if (r != 0)
            return r;
        if (flag == 0) {
            if ((fat_entry & 0x80000000) == 0)
                break;
            fat_entry &= 0x7fffffff;
            mcdi->free_clusters++;
            if (cluster < mcdi->unknown2)
                mcdi->unknown2 = fat_entry;
        } else {
            if (fat_entry & 0x80000000)
                break;
            fat_entry |= 0x80000000;
            mcdi->free_clusters--;
        }
        r = McSetFATentry(port, slot, cluster, fat_entry);
        if (r != 0)
            return r;
        cluster = fat_entry & 0x7fffffff;
    } while (cluster != 0x7fffffff);

    return 0;
}

int mcman_getdir2(int port, int slot, const char *dirname, int flags, int maxent, sceMcTblGetDir *info)
{
    static int s_getdir_ent;
    static int s_getdir_maxent;
    static char s_getdir_path[1024];
    static const char *s_getdir_pattern;
    McFsEntry *fse;
    int nument;
    int pos;
    int r;

    nument = 0;

    if ((flags & 0xffff) == 0) {
        strncpy(s_getdir_path, dirname, 1023);
        s_getdir_path[1023] = 0;

        pos = -1;
        while (1) {
            r = mcman_chrpos(&s_getdir_path[pos + 1], '/');
            if (r < 0)
                break;
            pos += r + 1;
        }

        if (pos > 0) {
            s_getdir_path[pos] = 0;
        } else if (pos == 0) {
            s_getdir_path[1] = 0;
        } else {
            s_getdir_path[0] = 0;
        }

        s_getdir_pattern = dirname + pos + 1;
        r = mcman_cachedirentry(port, slot, s_getdir_path, NULL, &fse, 1);
        if (r > 0)
            return -4;
        if (r < 0)
            return r;

        if ((fse->mode & 0x20) == 0) {
            s_getdir_cluster = -1;
            return -4;
        }

        s_getdir_cluster = fse->cluster;
        s_getdir_maxent = fse->length;
        if (fse->cluster == mcman_2_devinfos[port][slot].rootdir_cluster && fse->dir_entry == 0)
            s_getdir_ent = 2;
        else
            s_getdir_ent = 0;
    } else {
        if (s_getdir_cluster < 0)
            return -4;
    }

    while (maxent != 0) {
        if (s_getdir_ent >= s_getdir_maxent)
            break;

        r = McReadDirEntry(port, slot, s_getdir_cluster, s_getdir_ent, (void **)&fse);
        if (r != 0)
            return r;

        s_getdir_ent++;
        if ((fse->mode & 0x8000) == 0)
            continue;
        if ((fse->mode & 0x2000) && mcman_dreadResv == 0)
            continue;
        if (mcman_checkdirpath(fse->name, s_getdir_pattern) == 0)
            continue;

        if (maxent < 0) {
            nument++;
            continue;
        }

        mcman_wmemset(&info[nument], sizeof(sceMcTblGetDir), 0);

        if (s_getdir_ent == 2) {
            r = McReadDirEntry(port, slot, s_getdir_cluster, 0, (void **)&fse);
            if (r != 0)
                return r;
            r = McReadDirEntry(port, slot, fse->cluster, 0, (void **)&fse);
            if (r != 0)
                return r;
            r = McReadDirEntry(port, slot, fse->cluster, fse->dir_entry, (void **)&fse);
            if (r != 0)
                return r;
            strcpy((char *)info[nument].EntryName, "..");
        } else if (s_getdir_ent == 1) {
            r = McReadDirEntry(port, slot, s_getdir_cluster, 0, (void **)&fse);
            if (r != 0)
                return r;
            r = McReadDirEntry(port, slot, fse->cluster, fse->dir_entry, (void **)&fse);
            if (r != 0)
                return r;
            strcpy((char *)info[nument].EntryName, ".");
        } else {
            strncpy((char *)info[nument].EntryName, fse->name, 32);
        }

        info[nument].AttrFile = fse->mode;
        info[nument].Reserve1 = fse->unused;
        info[nument].Reserve2 = fse->attr;
        memcpy(&info[nument]._Create, &fse->created, sizeof(sceMcStDateTime));
        memcpy(&info[nument]._Modify, &fse->modified, sizeof(sceMcStDateTime));
        if ((fse->mode & 0x20) == 0)
            info[nument].FileSizeByte = fse->length;

        nument++;
        maxent--;
    }

    return nument;
}

int mcman_delete2(int port, int slot, const char *filename, int flags)
{
    McCacheDir cacheDir;
    McFsEntry *fse;
    int i;
    int r;

    if (mcman_checkpath(filename) == 0)
        return -4;

    r = mcman_cachedirentry(port, slot, filename, &cacheDir, &fse, (flags == 0) ? 1 : 0);
    if (r == 3)
        return -5;
    if (r > 0)
        return -4;
    if (r < 0)
        return r;

    if ((flags == 0 && (fse->mode & 0x8000) == 0) ||
        (flags != 0 && (fse->mode & 0x8000) != 0))
        return -4;

    if (mcman_dreadResv == 0 && flags == 0 && (fse->mode & 0x2) == 0)
        return -5;

    if (fse->cluster == 0 && fse->dir_entry == 0)
        return -4;

    if (flags == 0 && (fse->mode & 0x20)) {
        int cluster = fse->cluster;
        int len = fse->length;
        for (i = 2; i < len; i++) {
            r = McReadDirEntry(port, slot, cluster, i, (void **)&fse);
            if (r != 0)
                return r;
            if (fse->mode & 0x8000)
                return -6;
        }
    }

    r = McEraseBlock2(port, slot, cacheDir.cluster, (void **)cacheDir.fsindex, (void *)flags);
    if (r != 0)
        return r;

    r = McFlushCache(port, slot);
    if (r != 0)
        return r;

    return 0;
}

static int mcman_checkBackupBlocks(int port, int slot)
{
    MCDevInfoS *mcdi = (MCDevInfoS *)&mcman_2_devinfos[port][slot];
    McCacheEntry *mce;
    int i, j;
    int val1, val2;
    int r1, r2;

    r1 = McReadPage(port, slot, mcdi->backup_block2 * mcdi->pages_per_block, mcman_0_pagebuf);
    val1 = *(int *)mcman_0_pagebuf;
    if ((mcdi->cardflags & 0x10) && val1 == 0)
        val1 = -1;
    if (val1 != -1)
        val1 &= 0x7fffffff;

    r2 = McReadPage(port, slot, mcdi->backup_block2 * mcdi->pages_per_block + 1, mcman_0_pagebuf);
    val2 = *(int *)mcman_0_pagebuf;
    if ((mcdi->cardflags & 0x10) && val2 == 0)
        val2 = -1;
    if (val2 != -1)
        val2 &= 0x7fffffff;

    if ((val1 != -1 && val2 == -1) || r1 < 0 || r2 < 0)
        goto erase_backup2;

    if (val1 == -1 && val2 == val1)
        return 0;

    for (i = 0; i < mcdi->clusters_per_block; i++) {
        r1 = McReadCluster(port, slot, mcdi->backup_block1 * mcdi->clusters_per_block + i, (void **)&mce);
        if (r1 != 0)
            return r1;
        mce->rd_flag = 1;
        for (j = 0; j < mcdi->blocksize; j++) {
            mcman_5_sparebuf[i * mcdi->blocksize + j] = mce->cl_data + j * mcdi->pagesize;
        }
    }

    r1 = McEraseBlock(port, slot, val1, mcman_5_sparebuf, mcman_4_eccdata);
    if (r1 != 0)
        return r1;

    for (j = 0; j < mcdi->pages_per_block; j++) {
        r1 = McWritePage(port, slot, val1 * mcdi->pages_per_block + j,
                         mcman_5_sparebuf[j], mcman_4_eccdata + (mcdi->pagesize / 32) * j);
        if (r1 != 0)
            return r1;
    }

    for (i = 0; i < mcdi->clusters_per_block; i++) {
        mcman_freecluster(port, slot, mcdi->backup_block1 * mcdi->clusters_per_block + i);
    }

erase_backup2:
    r1 = McEraseBlock(port, slot, mcdi->backup_block2, NULL, NULL);
    return r1;
}

int mcman_unformat2(int port, int slot)
{
    MCDevInfoS *mcdi = (MCDevInfoS *)&mcman_2_devinfos[port][slot];
    int max_blocks;
    int words;
    u_int fill;
    int block;
    int page_base;
    int page;
    int j, k;
    int r;

    max_blocks = mcdi->clusters_per_card / mcdi->clusters_per_block;
    words = mcdi->pagesize / sizeof(u_int);
    fill = 0xffffffff;
    if ((mcdi->cardflags & 0x10) == 0)
        fill = 0;

    for (k = 0; k < words; k++)
        ((u_int *)mcman_0_pagebuf)[k] = fill;
    for (k = 0; (size_t)k < sizeof(mcman_4_eccdata) / sizeof(u_int); k++)
        ((u_int *)mcman_4_eccdata)[k] = fill;

    {
        int limit = mcdi->clusters_per_block * 64;
        for (block = 1; block < max_blocks; block++) {
            page_base = block * mcdi->pages_per_block;
            if (mcdi->cardform > 0) {
                for (j = 0; j < 16; j++) {
                    if (mcdi->bad_block_list[j] <= 0) {
                        j = 16;
                        break;
                    }
                    if (mcdi->bad_block_list[j] == block)
                        break;
                }
            } else {
                int diff_cnt = 0;
                j = -1;
                for (page = 0; page < mcdi->pages_per_block; page++) {
                    r = McReadPage(port, slot, page_base + page, mcman_0_pagebuf);
                    if (r == -2) {
                        j = -2;
                        break;
                    }
                    if (r != 0)
                        return -42;

                    if ((mcdi->cardflags & 0x1) == 0) {
                        for (k = 0; k < mcdi->pagesize; k++) {
                            if (mcman_0_pagebuf[k] != (fill & 0xff))
                                diff_cnt++;
                            if (diff_cnt >= limit) {
                                j = 16;
                                break;
                            }
                        }
                        if (j != -1)
                            break;
                    }
                }
                if ((mcdi->cardflags & 0x1) && j == -1)
                    j = 16;
            }

            if (j == 16) {
                if (McEraseBlock(port, slot, block, NULL, NULL) != 0)
                    return -43;
            } else {
                for (k = 0; k < words; k++)
                    ((u_int *)mcman_0_pagebuf)[k] = fill;
                for (page = 0; page < mcdi->pages_per_block; page++) {
                    r = McWritePage(port, slot, page + page_base, mcman_0_pagebuf, mcman_4_eccdata);
                    if (r != 0 && r != -8)
                        return -44;
                }
            }
        }
    }

    if (McEraseBlock(port, slot, 0, NULL, NULL) != 0)
        return -45;

    return 0;
}

int McCheckBlock(int port, int slot, int block)
{
    MCDevInfoS *mcdi = (MCDevInfoS *)&mcman_2_devinfos[port][slot];
    int words;
    int ecc_chunks;
    int page_base;
    int flag;
    int page;
    int i;
    u_int fill;

    words = mcdi->pagesize / sizeof(u_int);
    page_base = block * mcdi->pages_per_block;
    ecc_chunks = mcdi->pagesize / 128;

    if (mcdi->cardform > 0) {
        for (flag = 0; flag < 16; flag++) {
            if (mcdi->bad_block_list[flag] <= 0)
                break;
            if (mcdi->bad_block_list[flag] == block)
                goto finish;
        }
    }
    flag = 16;

    for (page = 0; page < mcdi->pages_per_block; page++) {
        if (mcman_readpage_ecc(port, slot, page + page_base, mcman_0_pagebuf, mcman_4_eccdata) != 0)
            return -45;
        if (mcman_2_devinfos[port][slot].cardflags & 1) {
            if (mcman_4_eccdata[mcman_calc_eccsize(port, slot) - 1] != 0xff) {
                for (i = 0; i < ecc_chunks; i++) {
                    if (mcman_correctdata(&mcman_0_pagebuf[i * 128], &mcman_4_eccdata[i * 3]) != 0) {
                        flag = -1;
                        goto finish;
                    }
                }
            }
        }
    }

    for (i = 0; i < words; i++)
        ((u_int *)mcman_0_pagebuf)[i] = 0x5a5aa5a5;
    for (i = 0; (size_t)i < sizeof(mcman_4_eccdata) / sizeof(u_int); i++)
        ((u_int *)mcman_4_eccdata)[i] = 0x5a5aa5a5;

    if (McEraseBlock(port, slot, block, NULL, NULL) != 0) {
        if (mcman_probePS2Card(port, slot) != 0)
            return -41;
        flag = -1;
        goto finish;
    }

    for (page = 0; page < mcdi->pages_per_block; page++) {
        if (McWritePage(port, slot, page + page_base, mcman_0_pagebuf, mcman_4_eccdata) != 0) {
            if (mcman_probePS2Card(port, slot) != 0)
                return -44;
            flag = -1;
            goto finish;
        }
    }

    for (page = 0; page < mcdi->pages_per_block; page++) {
        if (mcman_readpage_ecc(port, slot, page + page_base, mcman_0_pagebuf, mcman_4_eccdata) != 0)
            return -45;
        for (i = 0; i < words; i++) {
            if (((u_int *)mcman_0_pagebuf)[i] != 0x5a5aa5a5) {
                flag = -1;
                goto finish;
            }
        }
        for (i = 0; (size_t)i < sizeof(mcman_4_eccdata) / sizeof(u_int); i++) {
            if (((u_int *)mcman_4_eccdata)[i] != 0x5a5aa5a5) {
                flag = -1;
                goto finish;
            }
        }
    }

    for (i = 0; i < words; i++)
        ((u_int *)mcman_0_pagebuf)[i] = 0xa5a55a5a;
    for (i = 0; (size_t)i < sizeof(mcman_4_eccdata) / sizeof(u_int); i++)
        ((u_int *)mcman_4_eccdata)[i] = 0xa5a55a5a;

    if (McEraseBlock(port, slot, block, NULL, NULL) != 0) {
        if (mcman_probePS2Card(port, slot) != 0)
            return -42;
        flag = -1;
        goto finish;
    }

    for (page = 0; page < mcdi->pages_per_block; page++) {
        if (McWritePage(port, slot, page + page_base, mcman_0_pagebuf, mcman_4_eccdata) != 0) {
            if (mcman_probePS2Card(port, slot) != 0)
                return -46;
            flag = -1;
            goto finish;
        }
    }

    for (page = 0; page < mcdi->pages_per_block; page++) {
        if (mcman_readpage_ecc(port, slot, page + page_base, mcman_0_pagebuf, mcman_4_eccdata) != 0)
            return -47;
        for (i = 0; i < words; i++) {
            if (((u_int *)mcman_0_pagebuf)[i] != 0xa5a55a5a) {
                flag = -1;
                goto finish;
            }
        }
        for (i = 0; (size_t)i < sizeof(mcman_4_eccdata) / sizeof(u_int); i++) {
            if (((u_int *)mcman_4_eccdata)[i] != 0xa5a55a5a) {
                flag = -1;
                goto finish;
            }
        }
    }

finish:
    if (flag == 16) {
        McEraseBlock(port, slot, block, NULL, NULL);
        return 0;
    }

    fill = 0xffffffff;
    if ((mcdi->cardflags & 0x10) == 0)
        fill = 0;

    for (i = 0; i < words; i++)
        ((u_int *)mcman_0_pagebuf)[i] = fill;
    for (i = 0; (size_t)i < sizeof(mcman_4_eccdata) / sizeof(u_int); i++)
        ((u_int *)mcman_4_eccdata)[i] = fill;

    for (page = 0; page < mcdi->pages_per_block; page++) {
        if (McWritePage(port, slot, page + page_base, mcman_0_pagebuf, mcman_4_eccdata) != 0) {
            if (mcman_probePS2Card(port, slot) != 0)
                return -48;
        }
    }

    return 1;
}

int mcman_clear_direntries(int port, int slot, int cluster, int fsindex, int count)
{
    McFsEntry *fse;
    int fat_entry;
    int len;
    int i;
    int r;

    if (count == 0) {
        r = McReadDirEntry(port, slot, cluster, fsindex, (void **)&fse);
        if (r != 0)
            return r;
        if ((fse->mode & 0x20) == 0)
            return McEraseBlock2(port, slot, cluster, (void **)fsindex, (void *)0);
        fat_entry = fse->cluster;
        len = fse->length;
    } else {
        fat_entry = cluster;
        len = count;
    }

    r = McGetFATentry(port, slot, fat_entry, &fat_entry);
    if (r != 0)
        return r;

    i = 2;
    while (fat_entry < 0 && i < len) {
        r = McReadDirEntry(port, slot, fat_entry, 0, (void **)&fse);
        if (r != 0)
            return r;
        if (fse->mode & 0x8000)
            mcman_clear_direntries(port, slot, fat_entry, 0, 0);
        i++;
        if (i >= len)
            break;
        r = McReadDirEntry(port, slot, fat_entry, 1, (void **)&fse);
        if (r != 0)
            return r;
        if (fse->mode & 0x8000)
            mcman_clear_direntries(port, slot, fat_entry, 1, 0);
        r = McGetFATentry(port, slot, fat_entry, &fat_entry);
        if (r != 0)
            return r;
    }

    if (count == 0)
        return McEraseBlock2(port, slot, cluster, (void **)fsindex, (void *)0);

    return 0;
}

int mcman_rename2(int port, int slot, const char *oldname, const char *newname)
{
    static McFsEntry *s_ren_fse;
    static McFsEntry s_ren_old;
    static McFsEntry s_ren_new;
    McCacheDir oldDir;
    McCacheDir newDir;
    sceMcTblGetDir info;
    int fat_entry;
    MCDevInfoS *mcdi;
    int r1, r2, r;
    int i;
    int cluster;

    if (*(const u_char *)oldname == 0 || *(const u_char *)newname == 0)
        return -4;

    oldDir.maxent = -1;
    newDir.maxent = -1;
    mcdi = (MCDevInfoS *)&mcman_2_devinfos[port][slot];
    s_ren_fse = NULL;
    r1 = mcman_cachedirentry(port, slot, oldname, &oldDir, &s_ren_fse, 1);
    if (r1 < 0)
        return r1;
    if (s_ren_fse != NULL)
        s_ren_old = *s_ren_fse;

    s_ren_fse = NULL;
    r2 = mcman_cachedirentry(port, slot, newname, &newDir, &s_ren_fse, 1);
    if (r2 < 0)
        return r2;
    if (s_ren_fse != NULL)
        s_ren_new = *s_ren_fse;

    if (r1 == 1 || r1 == 2 || r2 == 2)
        return -4;
    if (r1 == 3 || r2 == 3)
        return -5;

    if (r2 == 0) {
        if (oldDir.cluster != newDir.cluster)
            return -4;
    } else {
        r = McReadDirEntry(port, slot, newDir.cluster, newDir.fsindex, (void **)&s_ren_fse);
        if (r != 0)
            return r;
        if (oldDir.cluster != (int)s_ren_fse->cluster)
            return -4;
    }

    if (r2 == 1) {
        i = -1;
        while (1) {
            r = mcman_chrpos(newname + i + 1, '/');
            if (r < 0)
                break;
            i += r + 1;
        }
        strcpy((char *)info.EntryName, newname + i + 1);
        r = mcman_setinfo2(port, slot, oldname, &info, 0x10);
        if (r != 0)
            return r;
        return McFlushCache(port, slot);
    }

    if (oldDir.fsindex == newDir.fsindex)
        return -4;

    if ((s_ren_old.mode & 0x20) != (s_ren_new.mode & 0x20))
        return -6;

    if (s_ren_old.mode & 0x20) {
        for (i = 2; i < (int)s_ren_new.length; i++) {
            r = McReadDirEntry(port, slot, s_ren_new.cluster, i, (void **)&s_ren_fse);
            if (r != 0)
                return r;
            if (s_ren_fse->mode & 0x8000)
                return -6;
        }
    }

    for (i = 0; i < 3; i++) {
        if (mcman_1_fdhandles[i].status != 0 &&
            mcman_1_fdhandles[i].port == port &&
            mcman_1_fdhandles[i].slot == slot &&
            mcman_1_fdhandles[i].cluster == newDir.cluster &&
            mcman_1_fdhandles[i].fsindex == newDir.fsindex)
            return -5;
    }

    if (mcman_dreadResv == 0 && (s_ren_new.mode & 0x2) == 0)
        return -5;

    McReadDirEntry(port, slot, oldDir.cluster, oldDir.fsindex, (void **)&s_ren_fse);
    if (r1 < 0)
        return r1;
    if (r1 > 0)
        return -4;

    s_ren_fse->mode &= ~0x8000;
    Mc1stCacheEntSetWrFlagOff();

    r2 = McReadDirEntry(port, slot, newDir.cluster, newDir.fsindex, (void **)&s_ren_fse);
    if (r2 < 0)
        return r2;
    if (r2 > 0)
        return -4;

    *s_ren_fse = s_ren_old;
    memcpy(s_ren_fse->name, s_ren_new.name, 32);
    Mc1stCacheEntSetWrFlagOff();

    if (s_ren_old.mode & 0x20) {
        r1 = McReadDirEntry(port, slot, s_ren_old.cluster, 0, (void **)&s_ren_fse);
        if (r1 < 0)
            return r1;
        s_ren_fse->dir_entry = newDir.fsindex;
        Mc1stCacheEntSetWrFlagOff();
    }

    r = McFlushCache(port, slot);
    if (r != 0)
        return r;

    cluster = s_ren_new.cluster;
    if (cluster < 0)
        return 0;

    if (cluster < mcdi->unknown2)
        mcdi->unknown2 = cluster;
    mcdi->unknown5 = -1;

    do {
        r = McGetFATentry(port, slot, cluster, &fat_entry);
        if (r != 0)
            return r;
        if ((fat_entry & 0x80000000) == 0)
            break;
        fat_entry &= 0x7fffffff;
        if (cluster < mcdi->unknown2)
            mcdi->unknown2 = fat_entry;
        r = McSetFATentry(port, slot, cluster, fat_entry);
        if (r != 0)
            return r;
        cluster = fat_entry & 0x7fffffff;
        mcdi->free_clusters++;
    } while (cluster != 0x7fffffff);

    r = McFlushCache(port, slot);
    if (r != 0)
        return r;

    return 0;
}
