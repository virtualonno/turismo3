#include "core/lib/cdvd_internal.h"
#if !GT3_SDK_224
#include "lib/libcdvd/cdvd002.c"
#endif

void *sceCdPOffCallback(void *callback, void *argument)
{
    void *previous;
    if (cdvd_power_bind < 0) {
        _sceCdInitCB();
    }
    DIntr();
    previous = cdvd_user_cb;
    cdvd_user_cb_arg = argument;
    cdvd_user_cb = callback;
    EIntr();
    return previous;
}

void _sceCd_cd_callback(void *packet)
{
    void (*callback)(void *) = cdvd_user_cb;
    if (callback != 0) {
        if (cdvd_init_busy == 0) {
            callback(cdvd_user_cb_arg);
        }
    }
}

int _sceCdInitCB(void)
{
    int i;

    sceSifInitRpc(0);
    cdvd_init_busy = 1;
    DIntr();
    sceSifAddCmdHandler(SIF_CMDI_SYSTEM | 0x12, (sceSifCmdHandler)_sceCd_cd_callback, 0);
    EIntr();
    if (cdvd_power_bind < 0) {
        int tries = 0;
        for (;;) {
            if (sceSifBindRpc(&cdvd_power_cd, 0x80000596, 0) < 0) {
                if (cdvd_debug > 0)
                    CD_PRINTF("Libcdvd bind err PowerOffCB\n");
                i = 0x100000;
                while (i--)
                    ;
                continue;
            }
            if (cdvd_power_cd.serve) {
                cdvd_power_bind = 0;
                break;
            }
            i = 0x100000;
            while (i--)
                ;
            if (tries++ > 16) {
                cdvd_init_busy = 0;
                return 0;
            }
        }
    }
    cdvd_power_cmd = 11;
    if (sceSifCallRpc(&cdvd_power_cd, 1, 1, 0, 0, 0, 0, 0, 0) < 0) {
        cdvd_init_busy = 0;
        return 0;
    }
    cdvd_init_busy = 0;
    return 1;
}

int sceCdSearchFile(sceCdlFILE *fp, const char *name)
{
    int i, delay;
    int ret;

    _sceCdSemaInit();
    if (cdvd_sema_a != PollSema(cdvd_sema_a)) {
        return 0;
    }
    cdvd_cur_cmd = 1;
    ReferThreadStatus(cdvd_cur_thread, &cdvd_cur_status);
    if (sceCdSync(1)) {
        SignalSema(cdvd_sema_a);
        return 0;
    }
    sceSifInitRpc(0);
    if (cdvd_fbind < 0) {
        for (;;) {
            if (sceSifBindRpc(&cdvd_search_cd, 0x80000597, 0) < 0) {
                if (cdvd_debug > 0) {
                    CD_PRINTF("Libcdvd bind err CdSearchFile\n");
                }
                delay = 0x100000;
                while (delay--)
                    ;
                continue;
            }
            if (cdvd_search_cd.serve != 0) {
                cdvd_fbind = 0;
                break;
            }
            delay = 0x100000;
            while (delay--)
                ;
        }
    }
    for (i = 0; i < 256; i++) {
        cdvd_search_pkt.path[i] = name[i];
        if (cdvd_search_pkt.path[i] == '\0')
            break;
    }
    if (i == 256)
        cdvd_search_pkt.path[255] = '\0';
    cdvd_search_pkt.self = &cdvd_search_pkt;
    if (cdvd_debug > 0) {
        CD_PRINTF("ee call cmd search %s\n", cdvd_search_pkt.path);
    }
    sceSifWriteBackDCache(&cdvd_search_pkt, sizeof(cdvd_search_pkt));
    if (sceSifCallRpc(&cdvd_search_cd, 0, 0, &cdvd_search_pkt, sizeof(cdvd_search_pkt), cdvd_search_rbuf, 4, 0, 0) < 0) {
        SignalSema(cdvd_sema_a);
        return 0;
    }
    /* The loader ABI copies the trailing word as well as the public file record. */
    memcpy(fp, CD_UNCACHED(&cdvd_search_pkt), sizeof(CdFile36));
    if (cdvd_debug > 0) {
        CD_PRINTF("search name %s\n", fp->name);
    }
    if (cdvd_debug > 0) {
        CD_PRINTF("search size %d\n", fp->size);
    }
    if (cdvd_debug > 0) {
        CD_PRINTF("search loc lbn %d\n", fp->lsn);
    }
    ret = *(int *)CD_UNCACHED(cdvd_search_rbuf);
    SignalSema(cdvd_sema_a);
    return ret;
}

int _sceCdCheckNcmd(int cmd)
{
    int i;

    _sceCdSemaInit();
    if (cdvd_sema_a != PollSema(cdvd_sema_a)) {
        if (cdvd_debug > 0) {
            CD_PRINTF("Ncmd fail sema cur_cmd:%d keep_cmd:%d\n", cmd, cdvd_cur_cmd);
        }
        return 0;
    }
    cdvd_cur_cmd = cmd;
    ReferThreadStatus(cdvd_cur_thread, &cdvd_cur_status);
    if (sceCdSync(1)) {
        SignalSema(cdvd_sema_a);
        return 0;
    }
    sceSifInitRpc(0);
    if (cdvd_nbind >= 0)
        return 1;
    for (;;) {
        if (sceSifBindRpc(&cdvd_ncmd_cd, 0x80000595, 0) < 0) {
            if (cdvd_debug > 0) {
                CD_PRINTF("Libcdvd bind err N CMD\n");
            }
            i = 0x100000;
            while (i--)
                ;
            continue;
        }
        if (cdvd_ncmd_cd.serve != 0)
            break;
        i = 0x100000;
        while (i--)
            ;
    }
    cdvd_nbind = 0;
    return 1;
}

/* 2.2.4 reads the N-command reply before releasing the semaphore, unlike 2.2.2. */
int sceCdNcmdDiskReady(void)
{
    int ret;

    if (_sceCdCheckNcmd(2) == 0)
        return 0;
    if (sceSifCallRpc(&cdvd_ncmd_cd, 14, 0, 0, 0, cdvd_ncmd_rbuf, 4, 0, 0) < 0) {
        SignalSema(cdvd_sema_a);
        return 0;
    }
#if !GT3_SDK_224
    SignalSema(cdvd_sema_a);
#endif
    ret = *(int *)CD_UNCACHED(cdvd_ncmd_rbuf);
#if GT3_SDK_224
    SignalSema(cdvd_sema_a);
#endif
    return ret;
}
