#ifndef IOP_MCMAN_H
#define IOP_MCMAN_H

#include "iop/loadcore.h"
#include "iop/types.h"

/*
 * Sony PlayStation 2 IOP Memory Card Manager (`mcman` v2.06, module `mcman_tool` v2.17).
 *
 * Complete export table (56 ordinals, 0..55):
 *   ord  0..4 : _retonly
 *   ord  5    : McDetectCard
 *   ord  6    : McOpen
 *   ord  7    : McClose
 *   ord  8    : McRead
 *   ord  9    : McWrite
 *   ord 10    : McSeek
 *   ord 11    : McFormat
 *   ord 12    : McGetDir
 *   ord 13    : McDelete
 *   ord 14    : McFlush
 *   ord 15    : McChDir
 *   ord 16    : McSetFileInfo
 *   ord 17    : McEraseBlock
 *   ord 18    : McReadPage
 *   ord 19    : McWritePage
 *   ord 20    : McDataChecksum
 *   ord 21    : McDetectCard2
 *   ord 22    : McGetFormat
 *   ord 23    : McGetEntSpace
 *   ord 24    : McReplaceBadBlock
 *   ord 25    : McCloseAll
 *   ord 26    : McGetSlotMax
 *   ord 27..28: _retonly
 *   ord 29    : McReadPS1PDACard
 *   ord 30    : McWritePS1PDACard
 *   ord 31..35: _retonly
 *   ord 36    : McUnformat
 *   ord 37    : McRetOnly
 *   ord 38    : McGetFreeClusters
 *   ord 39    : McGetMcType
 *   ord 40    : McSetPS1CardFlag
 *   ord 41    : _retonly
 *   ord 42    : McGetModuleInfo
 *   ord 43    : McGetCardSpec
 *   ord 44    : McGetFATentry
 *   ord 45    : McCheckBlock
 *   ord 46    : McSetFATentry
 *   ord 47    : McReadDirEntry
 *   ord 48    : Mc1stCacheEntSetWrFlagOff
 *   ord 49    : McCacheDirEntry (McInitDirCluster: initializes a new PS2 directory cluster)
 *   ord 50    : McReadCluster
 *   ord 51    : McFlushCache
 *   ord 52    : McEraseBlock2 (McSetDirEntryState: updates a PS2 directory entry active/deleted state)
 *   ord 53    : McGetSema
 *   ord 54    : McTestCard
 *   ord 55    : _retonly
 */

typedef struct {
    u_char Resv2;
    u_char Sec;
    u_char Min;
    u_char Hour;
    u_char Day;
    u_char Month;
    u_short Year;
} sceMcStDateTime;

typedef struct {
    sceMcStDateTime _Create;
    sceMcStDateTime _Modify;
    u_int FileSizeByte;
    u_short AttrFile;
    u_short Reserve1;
    u_int Reserve2;
    u_int PdaAplNo;
    u_char EntryName[32];
} sceMcTblGetDir;

/* ord  5 */ extern int McDetectCard(int port, int slot);
/* ord  6 */ extern int McOpen(int port, int slot, const char *name, int flags);
/* ord  7 */ extern int McClose(int fd);
/* ord  8 */ extern int McRead(int fd, void *buf, int length);
/* ord  9 */ extern int McWrite(int fd, void *buf, int length);
/* ord 10 */ extern int McSeek(int fd, int offset, int origin);
/* ord 11 */ extern int McFormat(int port, int slot);
/* ord 12 */ extern int McGetDir(int port, int slot, const char *name, u_short flags,
                                 int maxent, sceMcTblGetDir *table);
/* ord 13 */ extern int McDelete(int port, int slot, const char *name, int flags);
/* ord 14 */ extern int McFlush(int fd);
/* ord 15 */ extern int McChDir(int port, int slot, const char *newdir, char *currentdir);
/* ord 16 */ extern int McSetFileInfo(int port, int slot, const char *name,
                                      sceMcTblGetDir *info, u_int flags);
/* ord 17 */ extern int McEraseBlock(int port, int slot, int block, void **pagebuf, void *eccbuf);
/* ord 18 */ extern int McReadPage(int port, int slot, int page, void *buf);
/* ord 19 */ extern int McWritePage(int port, int slot, int page, void *pagebuf, void *eccbuf);
/* ord 20 */ extern void McDataChecksum(void *buf, void *ecc);
/* ord 21 */ extern int McDetectCard2(int port, int slot);
/* ord 22 */ extern int McGetFormat(int port, int slot);
/* ord 23 */ extern int McGetEntSpace(int port, int slot, const char *dirname);
/* ord 24 */ extern int McReplaceBadBlock(void);
/* ord 25 */ extern int McCloseAll(void);
/* ord 26 */ extern int McGetSlotMax(int port);
/* ord 29 */ extern int McReadPS1PDACard(int port, int slot, int page, void *buf);
/* ord 30 */ extern int McWritePS1PDACard(int port, int slot, int page, void *buf);
/* ord 36 */ extern int McUnformat(int port, int slot);
/* ord 37 */ extern int McRetOnly(int port);
/* ord 38 */ extern int McGetFreeClusters(int port, int slot);
/* ord 39 */ extern int McGetMcType(int port, int slot);
/* ord 40 */ extern void McSetPS1CardFlag(int flag);
/* ord 42 */ extern ModuleInfo *McGetModuleInfo(void);
/* ord 43 */ extern int McGetCardSpec(int port, int slot, short *pagesize, u_short *blocksize,
                                      int *cardsize, u_char *flags);
/* ord 44 */ extern int McGetFATentry(int port, int slot, int fat_index, int *fat_entry);
/* ord 45 */ extern int McCheckBlock(int port, int slot, int block);
/* ord 46 */ extern int McSetFATentry(int port, int slot, int fat_index, int fat_entry);
/* ord 47 */ extern int McReadDirEntry(int port, int slot, int cluster, int fsindex, void **pfs);
/* ord 48 */ extern void Mc1stCacheEntSetWrFlagOff(void);
/* ord 49 */ extern int McCacheDirEntry(int port, int slot, const char *filename,
                                        void *cachedir, void *fse, int unknown_flag);
/* ord 50 */ extern int McReadCluster(int port, int slot, int cluster, void **pmce);
/* ord 51 */ extern int McFlushCache(int port, int slot);
/* ord 52 */ extern int McEraseBlock2(int port, int slot, int block, void **pagebuf, void *eccbuf);
/* ord 53 */ extern int McGetSema(void);
/* ord 54 */ extern int McTestCard(int port, int slot, int page, void *buf);

#endif /* IOP_MCMAN_H */
