#include "sdk/mcman/mcman_internal.h"

#ifdef VERSION_JP
char mcman_version_tag[16] = "PsIImcman   2232";
#else
char mcman_version_tag[16] = "PsIImcman   2240";
#endif

int mcman_dreadResv = 0;

ModuleInfo Module = { "mcman_tool", 0x0217 };

extern struct export_table _exp_mcman;

u_char mcman_0_pagebuf[1056] __attribute__((aligned(16)));
MC_FHANDLE mcman_1_fdhandles[3] __attribute__((aligned(16)));
MCDevInfo mcman_2_devinfos[2][4] __attribute__((aligned(16)));
sio2_mc_td_t mcman_3_sio2td __attribute__((aligned(16)));
u_char mcman_4_eccdata[512] __attribute__((aligned(16)));
void *mcman_5_sparebuf[32] __attribute__((aligned(16)));
McBadBlockInfo mcman_6_badblock __attribute__((aligned(16)));

int mcman_chrpos(const char *str, int ch)
{
    const u_char *p = (const u_char *)str;

    while (*p) {
        if (*p == (u_char)ch)
            break;
        p++;
    }

    if (*p == (u_char)ch)
        return p - (const u_char *)str;

    return -1;
}

int start(int argc, char *argv[])
{
    (void)argc;
    (void)argv;

    if (RegisterLibraryEntries(&_exp_mcman) != 0)
        return NO_RESIDENT_END;

    CpuEnableIntr();
    mcman_init_sio2();
    mcman_init_ps1();
    mcman_init_cache();
    mcman_init_dev();
    return RESIDENT_END;
}

int McGetSlotMax(int port)
{
    return sio2_mtap_get_slot_max2((port & 1) | 2);
}

int McGetFormat(int port, int slot)
{
    return mcman_2_devinfos[port][slot].cardform;
}

int McGetMcType(int port, int slot)
{
    return mcman_2_devinfos[port][slot].cardtype;
}

ModuleInfo *McGetModuleInfo(void)
{
    return &Module;
}

void McSetPS1CardFlag(int flag)
{
    (void)flag;
}

int McGetFreeClusters(int port, int slot)
{
    int r;

    if (mcman_2_devinfos[port][slot].cardform == 0)
        return 0;

    if (mcman_2_devinfos[port][slot].free_clusters >= 0)
        return mcman_2_devinfos[port][slot].free_clusters;

    switch (mcman_2_devinfos[port][slot].cardtype) {
    case 1:
    case 3:
        r = mcman_getfreeclusters1(port, slot, 0);
        break;
    case 2:
        r = mcman_getfreeclusters2(port, slot, 0);
        break;
    default:
        r = 0;
        break;
    }

    if (r == -3)
        r = 0;

    return r;
}

void mcman_wmemset(void *buf, int size, int value)
{
    int *p = (int *)buf;
    u_int n = (u_int)size >> 2;

    while (n--)
        *p++ = value;
}

int mcman_calcedc(void *buf, int size)
{
    u_char *p = (u_char *)buf;
    int checksum = 0;

    while (size--)
        checksum ^= *p++;

    return checksum & 0xff;
}

int mcman_checkpath(const char *str)
{
    const u_char *p = (const u_char *)str;

    while (*p) {
        u_char c = *p;
        if (c == '?' || c == '*' || c < 0x20)
            return 0;
        p++;
    }

    return 1;
}

static int mcman_checkdot(const char *str)
{
    int pos = -1;
    int r;

    while (1) {
        int n = mcman_chrpos(str + pos + 1, '/');
        if (n < 0)
            break;
        pos += n + 1;
    }

    str += pos + 1;

    r = 0;
    if (strcmp(str, ".") == 0 || strcmp(str, "..") == 0)
        r = 1;

    return r;
}

int mcman_checkdirpath(const char *str1, const char *str2)
{
    int pos1, pos2, pos;

    pos1 = mcman_chrpos(str2, '?');
    pos2 = mcman_chrpos(str2, '*');

    if (pos1 >= 0 || pos2 >= 0) {
        if (pos1 < 0) {
            pos = pos2;
        } else if (pos2 < 0) {
            pos = pos1;
        } else {
            pos = pos2;
            if (pos1 < pos)
                pos = pos1;
        }

        if (strncmp(str2, str1, pos) != 0)
            return 0;

        str2 += pos;
        str1 += pos;

        while (*(const u_char *)str2 == '?') {
            if (*(const u_char *)str1 == 0)
                return 1;
            str2++;
            str1++;
        }

        if (*(const u_char *)str2 != '*')
            return mcman_checkdirpath(str1, str2);

        do {
            str2++;
        } while (*(const u_char *)str2 == '*' || *(const u_char *)str2 == '?');

        if (*(const u_char *)str2 != 0) {
            while (1) {
                pos = mcman_chrpos(str1, *(const u_char *)str2);
                if (pos < 0)
                    return 0;
                str1 += pos;
                if (mcman_checkdirpath(str1, str2) != 0)
                    break;
                str1++;
            }
        }

        return 1;
    }

    return strcmp(str2, str1) == 0;
}

void mcman_invhandles(int port, int slot)
{
    int i;

    for (i = 0; i < 3; i++) {
        if (mcman_1_fdhandles[i].port == port && mcman_1_fdhandles[i].slot == slot) {
            mcman_1_fdhandles[i].status = 0;
        }
    }
}

int McCloseAll(void)
{
    int ret = 0;
    int fd;
    int r;

    for (fd = 0; fd < 3; fd++) {
        if (mcman_1_fdhandles[fd].status != 0) {
            r = McClose(fd);
            if (r < ret)
                ret = r;
        }
    }

    return ret;
}

int McDetectCard(int port, int slot)
{
    int r;

    switch (mcman_2_devinfos[port][slot].cardtype) {
    case 0:
    case 2:
        r = mcman_probePS2Card(port, slot);
        if (r >= -9) {
            mcman_2_devinfos[port][slot].cardtype = 2;
            return r;
        }

        r = mcman_probePS1Card(port, slot);
        if (r >= -9) {
            if (mcman_probePS1Card_sub(port, slot) == 0) {
                mcman_2_devinfos[port][slot].cardtype = 3;
            } else {
                mcman_2_devinfos[port][slot].cardtype = 1;
                if (mcman_dreadResv == 0)
                    return -19;
            }
            return r;
        }
        break;

    default:
        r = mcman_probePS1Card(port, slot);
        if (r == 0) {
            if (mcman_dreadResv == 0 && mcman_2_devinfos[port][slot].cardtype == 1)
                return -19;
            return 0;
        }

        if (r >= -9) {
            if (r < 0) {
                if (mcman_probePS1Card_sub(port, slot) == 0) {
                    mcman_2_devinfos[port][slot].cardtype = 3;
                } else {
                    mcman_2_devinfos[port][slot].cardtype = 1;
                    if (mcman_dreadResv == 0)
                        return -19;
                }
                return r;
            }
        }

        r = mcman_probePS2Card(port, slot);
        if (r >= -9) {
            mcman_2_devinfos[port][slot].cardtype = 2;
            return r;
        }
        break;
    }

    if (mcman_2_devinfos[port][slot].cardtype != 0) {
        mcman_2_devinfos[port][slot].cardtype = 0;
        mcman_2_devinfos[port][slot].cardform = 0;
        mcman_invhandles(port, slot);
        mcman_clearcache(port, slot);
    }

    return r;
}

int McDetectCard2(int port, int slot)
{
    int r;

    switch (mcman_2_devinfos[port][slot].cardtype) {
    case 0:
    case 2:
        r = mcman_probePS2Card2(port, slot);
        if (r >= -9) {
            mcman_2_devinfos[port][slot].cardtype = 2;
            return r;
        }

        r = mcman_probePS1Card2(port, slot);
        if (r >= -9) {
            if (mcman_probePS1Card_sub(port, slot) == 0) {
                mcman_2_devinfos[port][slot].cardtype = 3;
            } else {
                mcman_2_devinfos[port][slot].cardtype = 1;
                if (mcman_dreadResv == 0)
                    return -19;
            }
            return r;
        }
        break;

    default:
        r = mcman_probePS1Card2(port, slot);
        if (r == 0) {
            if (mcman_dreadResv == 0 && mcman_2_devinfos[port][slot].cardtype == 1)
                return -19;
            return 0;
        }

        if (r >= -9) {
            if (r < 0) {
                if (mcman_probePS1Card_sub(port, slot) == 0) {
                    mcman_2_devinfos[port][slot].cardtype = 3;
                } else {
                    mcman_2_devinfos[port][slot].cardtype = 1;
                    if (mcman_dreadResv == 0)
                        return -19;
                }
                return r;
            }
        }

        r = mcman_probePS2Card2(port, slot);
        if (r >= -9) {
            mcman_2_devinfos[port][slot].cardtype = 2;
            return r;
        }
        break;
    }

    if (mcman_2_devinfos[port][slot].cardtype != 0) {
        mcman_2_devinfos[port][slot].cardtype = 0;
        mcman_2_devinfos[port][slot].cardform = 0;
        mcman_invhandles(port, slot);
        mcman_clearcache(port, slot);
    }

    return r;
}

int McOpen(int port, int slot, const char *name, int flags)
{
    int r;

    r = McDetectCard(port, slot);
    if (r != 0)
        return r;

    if (name == NULL || *(const u_char *)name == 0)
        return -4;

    if (mcman_dreadResv == 0)
        flags &= ~0x2000;

    if (mcman_2_devinfos[port][slot].cardtype != 2)
        r = mcman_open1(port, slot, name, flags);
    else
        r = mcman_open2(port, slot, name, flags);

    if (r < -9) {
        mcman_invhandles(port, slot);
        mcman_clearcache(port, slot);
    }

    return r;
}

int McClose(int fd)
{
    MC_FHANDLE *fh;
    int r;

    fh = &mcman_1_fdhandles[fd];
    if ((u_int)fd >= 3 || fh->status == 0)
        return -5;

    fh->status = 0;

    r = McDetectCard(fh->port, fh->slot);
    if (r != 0)
        return r;

    r = McFlushCache(fh->port, fh->slot);
    if (r < -9) {
        mcman_invhandles(fh->port, fh->slot);
        mcman_clearcache(fh->port, fh->slot);
    }
    if (r != 0)
        return r;

    if (fh->unknown2 != 0) {
        fh->unknown2 = 0;
        if (mcman_2_devinfos[fh->port][fh->slot].cardtype != 2)
            r = mcman_close1(fd);
        else
            r = mcman_close2(fd);
        if (r < -9) {
            mcman_invhandles(fh->port, fh->slot);
            mcman_clearcache(fh->port, fh->slot);
        }
        if (r != 0)
            return r;
    }

    r = McFlushCache(fh->port, fh->slot);
    if (r < -9) {
        mcman_invhandles(fh->port, fh->slot);
        mcman_clearcache(fh->port, fh->slot);
    }

    return r;
}

int McFlush(int fd)
{
    MC_FHANDLE *fh;
    int r;

    fh = &mcman_1_fdhandles[fd];
    if ((u_int)fd >= 3 || fh->status == 0)
        return -5;

    r = McDetectCard(fh->port, fh->slot);
    if (r != 0)
        return r;

    r = McFlushCache(fh->port, fh->slot);
    if (r < -9) {
        mcman_invhandles(fh->port, fh->slot);
        mcman_clearcache(fh->port, fh->slot);
    }
    if (r != 0) {
        fh->status = 0;
        return r;
    }

    if (fh->unknown2 != 0) {
        fh->unknown2 = 0;
        if (mcman_2_devinfos[fh->port][fh->slot].cardtype != 2)
            r = mcman_close1(fd);
        else
            r = mcman_close2(fd);
        if (r < -9) {
            mcman_invhandles(fh->port, fh->slot);
            mcman_clearcache(fh->port, fh->slot);
        }
        if (r != 0) {
            fh->status = 0;
            return r;
        }
    }

    r = McFlushCache(fh->port, fh->slot);
    if (r < 0)
        fh->status = 0;
    if (r < -9) {
        mcman_invhandles(fh->port, fh->slot);
        mcman_clearcache(fh->port, fh->slot);
    }

    return r;
}

int McSeek(int fd, int offset, int origin)
{
    MC_FHANDLE *fh;
    int r;

    if ((u_int)fd >= 3)
        return -5;

    fh = &mcman_1_fdhandles[fd];
    if (!fh->status)
        return -5;

    r = McDetectCard(fh->port, fh->slot);
    if (r != 0)
        return r;

    switch ((u_int)origin) {
    case 0:
        r = offset;
        break;
    case 2:
        r = fh->filesize + offset;
        break;
    case 1:
    default:
        r = fh->position + offset;
        break;
    }

    if (r < 0)
        r = 0;
    fh->position = r;
    return r;
}

int McRead(int fd, void *buf, int length)
{
    int r;

    if ((u_int)fd >= 3)
        return -5;

    if (mcman_1_fdhandles[fd].status == 0)
        return -5;

    if (mcman_1_fdhandles[fd].rdflag == 0)
        return -5;

    r = McDetectCard(mcman_1_fdhandles[fd].port, mcman_1_fdhandles[fd].slot);
    if (r != 0)
        return r;

    if (mcman_2_devinfos[mcman_1_fdhandles[fd].port][mcman_1_fdhandles[fd].slot].cardtype != 2)
        r = mcman_read1(fd, buf, length);
    else
        r = mcman_read2(fd, buf, length);

    if (r < 0)
        mcman_1_fdhandles[fd].status = 0;

    if (r < -9) {
        mcman_invhandles(mcman_1_fdhandles[fd].port, mcman_1_fdhandles[fd].slot);
        mcman_clearcache(mcman_1_fdhandles[fd].port, mcman_1_fdhandles[fd].slot);
    }

    return r;
}

int McWrite(int fd, void *buf, int length)
{
    int r;

    if ((u_int)fd >= 3 || mcman_1_fdhandles[fd].status == 0 || mcman_1_fdhandles[fd].wrflag == 0)
        return -5;

    r = McDetectCard(mcman_1_fdhandles[fd].port, mcman_1_fdhandles[fd].slot);
    if (r != 0)
        return r;

    if (mcman_2_devinfos[mcman_1_fdhandles[fd].port][mcman_1_fdhandles[fd].slot].cardtype != 2)
        r = mcman_write1(fd, buf, length);
    else
        r = mcman_write2(fd, buf, length);

    if (r < 0)
        mcman_1_fdhandles[fd].status = 0;

    if (r < -9) {
        mcman_invhandles(mcman_1_fdhandles[fd].port, mcman_1_fdhandles[fd].slot);
        mcman_clearcache(mcman_1_fdhandles[fd].port, mcman_1_fdhandles[fd].slot);
    }

    return r;
}

int McGetDir(int port, int slot, const char *name, u_short flags, int maxent, sceMcTblGetDir *table)
{
    int r;

    r = McDetectCard(port, slot);
    if (r != 0)
        return r;

    if (name == NULL || *(const u_char *)name == 0)
        return -4;

    if (mcman_2_devinfos[port][slot].cardtype != 2)
        r = mcman_getdir1(port, slot, name, flags, maxent, table);
    else
        r = mcman_getdir2(port, slot, name, flags, maxent, table);

    if (r < -9) {
        mcman_invhandles(port, slot);
        mcman_clearcache(port, slot);
    }

    return r;
}

int McGetEntSpace(int port, int slot, const char *dirname)
{
    int r;

    r = McDetectCard(port, slot);
    if (r != 0)
        return r;

    if (dirname == NULL || *(const u_char *)dirname == 0)
        return -4;

    if (mcman_2_devinfos[port][slot].cardtype == 2)
        r = mcman_getentspace2(port, slot, dirname);

    if (r < -9) {
        mcman_invhandles(port, slot);
        mcman_clearcache(port, slot);
    }

    return r;
}

int mcman_dread(int fd, mc_io_dirent_t *dirent)
{
    int r;

    if ((u_int)fd >= 3 || mcman_1_fdhandles[fd].status == 0 || mcman_1_fdhandles[fd].drdflag == 0)
        return -5;

    r = McDetectCard(mcman_1_fdhandles[fd].port, mcman_1_fdhandles[fd].slot);
    if (r != 0)
        return r;

    if (mcman_2_devinfos[mcman_1_fdhandles[fd].port][mcman_1_fdhandles[fd].slot].cardtype != 2)
        r = mcman_dread1(fd, dirent);
    else
        r = mcman_dread2(fd, dirent);

    if (r < 0)
        mcman_1_fdhandles[fd].status = 0;

    if (r < -9) {
        mcman_invhandles(mcman_1_fdhandles[fd].port, mcman_1_fdhandles[fd].slot);
        mcman_clearcache(mcman_1_fdhandles[fd].port, mcman_1_fdhandles[fd].slot);
    }

    return r;
}

int mcman_getstat(int port, int slot, const char *filename, mc_io_stat_t *stat)
{
    int r;

    r = McDetectCard(port, slot);
    if (r != 0)
        return r;

    if (filename == NULL || *(const u_char *)filename == 0)
        return -4;

    if (mcman_2_devinfos[port][slot].cardtype != 2)
        r = mcman_getstat1(port, slot, filename, stat);
    else
        r = mcman_getstat2(port, slot, filename, stat);

    if (r < -9) {
        mcman_invhandles(port, slot);
        mcman_clearcache(port, slot);
    }

    return r;
}

int McSetFileInfo(int port, int slot, const char *name, sceMcTblGetDir *info, u_int flags)
{
    int r;

    r = McDetectCard(port, slot);
    if (r != 0)
        return r;

    if (name == NULL || *(const u_char *)name == 0)
        return -4;

    if (mcman_checkdot(name) != 0)
        return -5;

    if (mcman_2_devinfos[port][slot].cardtype != 2)
        r = mcman_setinfo1(port, slot, name, info, flags);
    else
        r = mcman_setinfo2(port, slot, name, info, flags);

    if (r < -9) {
        mcman_invhandles(port, slot);
        mcman_clearcache(port, slot);
    }

    if (r != 0)
        return r;

    r = McFlushCache(port, slot);
    if (r < -9) {
        mcman_invhandles(port, slot);
        mcman_clearcache(port, slot);
    }

    return r;
}

int McChDir(int port, int slot, const char *newdir, char *currentdir)
{
    int r;

    r = McDetectCard(port, slot);
    if (r != 0)
        return r;

    if (newdir == NULL || *(const u_char *)newdir == 0)
        return -4;

    if (mcman_2_devinfos[port][slot].cardtype != 2) {
        currentdir[0] = 0;
    } else {
        r = mcman_chdir(port, slot, newdir, currentdir);
    }

    if (r < -9) {
        mcman_invhandles(port, slot);
        mcman_clearcache(port, slot);
    }

    return r;
}

int McDelete(int port, int slot, const char *name, int flags)
{
    int r;

    r = McDetectCard(port, slot);
    if (r != 0)
        return r;

    if (name == NULL || *(const u_char *)name == 0)
        return -4;

    if (mcman_checkdot(name) != 0)
        return -5;

    if (mcman_2_devinfos[port][slot].cardtype != 2)
        r = mcman_delete1(port, slot, name, flags);
    else
        r = mcman_delete2(port, slot, name, flags);

    if (r < -9) {
        mcman_invhandles(port, slot);
        mcman_clearcache(port, slot);
    }

    return r;
}

int McFormat(int port, int slot)
{
    int r;

    mcman_invhandles(port, slot);

    r = McDetectCard(port, slot);
    if (r < -2)
        return r;

    mcman_clearcache(port, slot);

    if (mcman_2_devinfos[port][slot].cardtype != 2)
        r = mcman_format1(port, slot);
    else
        r = mcman_format2(port, slot);

    if (r < -9) {
        mcman_invhandles(port, slot);
        mcman_clearcache(port, slot);
    }

    return r;
}

int McUnformat(int port, int slot)
{
    int r;

    mcman_invhandles(port, slot);

    r = McDetectCard(port, slot);
    if (r < -2)
        return r;

    mcman_clearcache(port, slot);

    if (mcman_2_devinfos[port][slot].cardtype != 2)
        r = mcman_unformat1(port, slot);
    else
        r = mcman_unformat2(port, slot);

    mcman_2_devinfos[port][slot].cardform = 0;

    if (r < -9) {
        mcman_invhandles(port, slot);
        mcman_clearcache(port, slot);
    }

    return r;
}

int mcman_rename(int port, int slot, const char *oldname, const char *newname)
{
    sceMcTblGetDir tbl;
    int r;

    r = McDetectCard(port, slot);
    if (r != 0)
        return r;

    if (oldname == NULL || *(const u_char *)oldname == 0)
        return -4;

    if (newname == NULL || *(const u_char *)newname == 0)
        return -4;

    if (mcman_checkdot(oldname) != 0)
        return -5;

    if (mcman_2_devinfos[port][slot].cardtype != 2) {
        int pos = -1;
        while (1) {
            r = mcman_chrpos(newname + pos + 1, '/');
            if (r < 0)
                break;
            pos += r + 1;
        }
        strcpy((char *)tbl.EntryName, newname + pos + 1);
        r = mcman_setinfo1(port, slot, oldname, &tbl, 0x10);
    } else {
        r = mcman_rename2(port, slot, oldname, newname);
    }

    if (r < -9) {
        mcman_invhandles(port, slot);
        mcman_clearcache(port, slot);
    }

    return r;
}

int mcman_getmcrtime(sceMcStDateTime *tm)
{
    sceCdCLOCK clock;
    int retries = 64;

    do {
        if (sceCdRC(&clock) != 0)
            break;
    } while (--retries != 0);

    if (clock.stat & 0x80) {
        tm->Year = 2000;
        tm->Month = 3;
        tm->Day = 4;
        tm->Hour = 0;
        tm->Min = 0;
        tm->Sec = 0;
        tm->Resv2 = 0;
        return 0;
    }

    tm->Resv2 = 0;
    tm->Sec = ((clock.second >> 4) * 10) + (clock.second & 0xf);
    tm->Min = ((clock.minute >> 4) * 10) + (clock.minute & 0xf);
    tm->Hour = ((clock.hour >> 4) * 10) + (clock.hour & 0xf);
    tm->Day = ((clock.day >> 4) * 10) + (clock.day & 0xf);
    tm->Month = (clock.month & 0xf) + ((clock.month & 0x10) ? 10 : 0);
    tm->Year = ((clock.year >> 4) * 10) + ((clock.year & 0xf) | 2000);
    return 0;
}
