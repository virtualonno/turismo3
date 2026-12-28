#ifndef MCMAN_INTERNAL_H
#define MCMAN_INTERNAL_H

#include "iop/types.h"
#include "iop/loadcore.h"
#include "iop/intrman.h"
#include "iop/sio2man.h"
#include "iop/sysclib.h"
#include "iop/stdio.h"
#include "iop/thbase.h"
#include "iop/thsemap.h"
#include "iop/modload.h"
#include "iop/ioman.h"
#include "iop/secrman.h"
#include "iop/cdvdman.h"
#include "iop/mcman.h"

/* MCDevInfo: per-(port, slot) card descriptor (388 bytes). */
typedef struct {
    u_char magic[28];
    u_char version[12];
    short pagesize;
    u_short blocksize;
    short pages_per_block;
    u_short flag;
    u_int clusters_per_card;
    u_int alloc_offset;
    u_int alloc_end;
    u_int rootdir_cluster;
    u_int backup_block1;
    u_int backup_block2;
    u_char unused[8];
    u_int ifc_list[32];
    int bad_block_list[32];
    u_char cardtype;
    u_char cardflags;
    u_short unused2;
    u_int cluster_size;
    u_int FATentries_per_cluster;
    u_int clusters_per_block;
    int cardform;
    u_int rootdir_cluster2;
    u_int unknown1;
    u_int unknown2;
    u_int max_allocatable_clusters;
    u_int unknown3;
    u_int unknown4;
    int unknown5;
    int free_clusters;
} MCDevInfo;

/* MC_FHANDLE: open file/dir descriptor (48 bytes). */
typedef struct {
    char status;
    char wrflag;
    char rdflag;
    char unknown1;
    char drdflag;
    char unknown2;
    short port;
    short slot;
    short unknown3;
    int position;
    int filesize;
    int freeclink;
    int clink;
    int clust_offset;
    int cluster;
    int fsindex;
    int parent_cluster;
    int field_2c;
} MC_FHANDLE;

/*
 * McCacheEntry: cluster cache slot metadata (size 0x10 = 16 bytes).
 */
typedef struct {
    int cluster;
    u_char *cl_data;
    short mc_slot;
    char wr_flag;
    char mc_port;
    char rd_flag;
    char unused[3];
} McCacheEntry;

/*
 * McFsEntry: PS2 on-card directory entry (size 0x200 = 512 bytes).
 */
typedef struct {
    u_short mode;
    u_short unused;
    u_int length;
    sceMcStDateTime created;
    u_int cluster;
    u_int dir_entry;
    sceMcStDateTime modified;
    u_int attr;
    u_int unused2[7];
    char name[32];
    u_char unused3[416];
} McFsEntry;

/*
 * McCacheDir: directory traversal state (size 0x10 = 16 bytes).
 */
typedef struct {
    int cluster;
    int fsindex;
    int maxent;
    u_int unused;
} McCacheDir;

/* McBadBlockInfo: active bad-block replacement tracker (76 bytes). */
typedef struct {
    int port;
    int slot;
    int wr_flag;
    int blocks[16];
} McBadBlockInfo;

/*
 * IOP iox_stat_t / io_stat_t and io_dirent_t used by mcdev.c & mcman_dread/getstat.
 */
typedef struct {
    u_int mode;
    u_int attr;
    u_int size;
    u_char ctime[8];
    u_char atime[8];
    u_char mtime[8];
    u_int hisize;
} mc_io_stat_t;

typedef struct {
    mc_io_stat_t stat;
    char name[256];
    u_int unknown;
} mc_io_dirent_t;

typedef struct {
    u_char b0;
    u_char b1;
    u_char b2;
    u_char b3;
} sio2_port_ctrl1_t;

typedef struct {
    u_int h0 : 16;
    u_int b2 : 8;
    u_int bits24_25 : 2;
    u_int pad : 6;
} sio2_port_ctrl2_t;

typedef union {
    u_int word;
    struct {
        u_int port : 2;
        u_int pad0 : 2;
        u_int type : 4;
        u_int in_len : 9;
        u_int pad1 : 1;
        u_int out_len : 9;
        u_int pad2 : 5;
    } bits;
} sio2_regdata_t;

typedef struct {
    u_int stat6c;
    sio2_port_ctrl1_t port_ctrl1[4];
    sio2_port_ctrl2_t port_ctrl2[4];
    u_int stat70;
    sio2_regdata_t regdata[16];
    u_int stat74;
    int in_size;
    int out_size;
    u_char *in;
    u_char *out;
    sio2_dma_arg_t in_dma;
    sio2_dma_arg_t out_dma;
} sio2_mc_td_t;

/* Shared mcman module state (alphabetically ordered for linker layout) */
extern u_char mcman_0_pagebuf[1056];
extern MC_FHANDLE mcman_1_fdhandles[3];
extern MCDevInfo mcman_2_devinfos[2][4];
extern sio2_mc_td_t mcman_3_sio2td;
extern u_char mcman_4_eccdata[512];
extern void *mcman_5_sparebuf[32];
extern McBadBlockInfo mcman_6_badblock;

/* Initialized global in mcman.c */
extern int mcman_dreadResv;

/* mcman.c */
extern int mcman_chrpos(const char *str, int ch);
extern void mcman_wmemset(void *buf, int size, int value);
extern int mcman_calcedc(void *buf, int size);
extern int mcman_checkpath(const char *str);
extern int mcman_checkdirpath(const char *str1, const char *str2);
extern void mcman_invhandles(int port, int slot);
extern int mcman_dread(int fd, mc_io_dirent_t *dirent);
extern int mcman_getstat(int port, int slot, const char *filename,
                         mc_io_stat_t *stat);
extern int mcman_rename(int port, int slot, const char *oldname,
                        const char *newname);
extern int mcman_getmcrtime(sceMcStDateTime *tm);

/* mcsio2.c */
extern void mcman_sio2_init_transfer(int port, int slot);
extern void mcman_sio2_end_transfer(void);
extern void mcman_init_sio2(void);
extern int mcman_readpage_ecc(int port, int slot, int page,
                              void *buf, void *eccbuf);
extern int mcman_probePS2Card(int port, int slot);
extern int mcman_probePS2Card2(int port, int slot);
extern int mcman_correctdata(void *buf, void *ecc);
extern int mcman_calc_eccsize(int port, int slot);

/* mcps2.c */
extern int mcman_checkformat_ps2(int port, int slot);
extern int mcman_format2(int port, int slot);
extern int mcman_getfreeclusters2(int port, int slot, int flag);
extern int mcman_dread2(int fd, mc_io_dirent_t *dirent);
extern int mcman_getstat2(int port, int slot, const char *filename,
                          mc_io_stat_t *stat);
extern int mcman_setinfo2(int port, int slot, const char *filename,
                          sceMcTblGetDir *info, int flags);
extern int mcman_read2(int fd, void *buffer, int nbyte);
extern int mcman_write2(int fd, void *buffer, int nbyte);
extern int mcman_close2(int fd);
extern int mcman_getentspace2(int port, int slot, const char *dirname);
extern int mcman_open2(int port, int slot, const char *filename,
                       int flags);
extern int mcman_chdir(int port, int slot, const char *newdir,
                       char *currentdir);
extern int mcman_getdir2(int port, int slot, const char *dirname,
                         int flags, int maxent, sceMcTblGetDir *info);
extern int mcman_delete2(int port, int slot, const char *filename,
                         int flags);
extern int mcman_unformat2(int port, int slot);
extern int mcman_rename2(int port, int slot, const char *oldname,
                         const char *newname);

/* mcps1.c */
extern int mcman_init_ps1(void);
extern int mcman_probePS1Card(int port, int slot);
extern int mcman_probePS1Card2(int port, int slot);
extern int mcman_probePS1Card_sub(int port, int slot);
extern int mcman_format1(int port, int slot);
extern int mcman_open1(int port, int slot, const char *filename,
                       int flags);
extern int mcman_read1(int fd, void *buffer, int nbyte);
extern int mcman_write1(int fd, void *buffer, int nbyte);
extern int mcman_dread1(int fd, mc_io_dirent_t *dirent);
extern int mcman_getstat1(int port, int slot, const char *filename,
                          mc_io_stat_t *stat);
extern int mcman_setinfo1(int port, int slot, const char *filename,
                          sceMcTblGetDir *info, int flags);
extern int mcman_getdir1(int port, int slot, const char *dirname,
                         int flags, int maxent, sceMcTblGetDir *info);
extern int mcman_delete1(int port, int slot, const char *filename,
                         int flags);
extern int mcman_close1(int fd);
extern int mcman_getfreeclusters1(int port, int slot, int flag);
extern int mcman_unformat1(int port, int slot);
extern int mcman_writecluster_ps1(int port, int slot, int cluster);

/* mccache.c */
extern void mcman_init_cache(void);
extern int mcman_clearcache(int port, int slot);
extern void mcman_freecluster(int port, int slot, int cluster);
extern int mcman_getFATindex(int port, int slot, int num);
extern McCacheEntry *mcman_get1stcacheEntp(void);
extern void mcman_addcacheentry(McCacheEntry *mce);
extern int mcman_readclusterPS1(int port, int slot, int cluster,
                                McCacheEntry **pmce);
extern int mcman_readclusterPS1_b(int port, int slot, int cluster,
                                  McCacheEntry **pmce);

/* mcdev.c */
extern int mcman_init_dev(void);

#endif /* MCMAN_INTERNAL_H */
