#include "core/lib/cdvd_internal.h"

#if !GT3_SDK_224
u_int _sceCd_Read_cur_pos __attribute__((section(".bss"), aligned(64))) = 0;
void *cdvd_toc_packet[3] __attribute__((section(".bss"), aligned(16))) = {0};
u_char cdvd_toc[2064] __attribute__((section(".bss"), aligned(64))) = {0};
u_int cdvd_seek_lbn[1] __attribute__((section(".bss"))) = {0};
#endif
u_int cdvd_scmd_rbuf[264] __attribute__((section(CD_RPC_SECTION), aligned(64))) = {0};
#if GT3_SDK_224
u_int cdvd_scmd_sbuf[258] __attribute__((aligned(64))) = {0};
#endif
sceSifClientData cdvd_scmd_cd __attribute__((section(CD_RPC_SECTION))) = {0};
sceSifClientData cdvd_init_cd __attribute__((section(".bss"))) = {0};
sceSifClientData cdvd_ready_cd __attribute__((section(".bss"))) = {0};
u_int cdvd_init_sbuf[1] __attribute__((section(".bss"), aligned(16))) = {0};
int cdvd_ready_mode[1] __attribute__((section(".bss"), aligned(16))) = {0};
#if !GT3_SDK_224
u_int cdvd_scmd_sbuf[4] __attribute__((section(".bss"), aligned(64))) = {0};
u_int cdvd_priority[1] __attribute__((section(".bss"))) = {0};
CdNcmdPacket cdvd_ncmd_packet __attribute__((section(".bss"), aligned(16))) = {0};
int cdvd_tray_param[1] __attribute__((section(".bss"), aligned(16))) = {0};

int sceCdRead(u_int lbn, u_int sectors, void *buf, sceCdRMode *mode)
{
    int size;
    if (sceCdNcmdDiskReady() == SCECdNotReady || !_sceCdCheckNcmd(4))
        return 0;
    setReadPacket(lbn, sectors, buf, mode);
    switch (mode->datapattern) {
    case SCECdSecS2328:
        size = sectors * 2328;
        break;
    case SCECdSecS2340:
        size = sectors * 2340;
        break;
    case SCECdSecS2048:
    default:
        size = sectors * 2048;
        break;
    }
    _sceCd_Read_cur_pos = 0;
    sceSifWriteBackDCache(buf, size);
    sceSifWriteBackDCache(&cdvd_read_intr, sizeof(cdvd_read_intr));
    sceSifWriteBackDCache(&cdvd_read_packet, sizeof(cdvd_read_packet));
    sceSifWriteBackDCache(&_sceCd_Read_cur_pos, 4);
    if (cdvd_debug > 0)
        CD_PRINTF("call cdread cmd\n");
    sceCdCbfunc_num = SCECdFuncRead;
    cdvd_cb_state = 1;
    if (sceSifCallRpc(&cdvd_ncmd_cd, 1, SIF_RPCM_NOWAIT, &cdvd_read_packet,
                      sizeof(cdvd_read_packet), 0, 0, _sceCd_cd_read_intr, &cdvd_read_intr) < 0) {
        sceCdCbfunc_num = 0;
        cdvd_cb_state = 0;
        SignalSema(cdvd_sema_a);
        return 0;
    }
    if (cdvd_debug > 0)
        CD_PRINTF("cdread end\n");
    return 1;
}

int sceCdReadIOPm(u_int lbn, u_int sectors, void *buf, sceCdRMode *mode)
{
    if (sceCdNcmdDiskReady() == SCECdNotReady || !_sceCdCheckNcmd(5))
        return 0;
    setReadPacket(lbn, sectors, buf, mode);
    sceSifWriteBackDCache(&cdvd_read_packet, sizeof(cdvd_read_packet));
    sceCdCbfunc_num = SCECdFuncRead;
    cdvd_cb_state = 1;
    if (sceSifCallRpc(&cdvd_ncmd_cd, 13, SIF_RPCM_NOWAIT, &cdvd_read_packet,
                      sizeof(cdvd_read_packet), 0, 0, _sceCd_callback_end, (void *)&sceCdCbfunc_num) < 0) {
        sceCdCbfunc_num = 0;
        cdvd_cb_state = 0;
        SignalSema(cdvd_sema_a);
        return 0;
    }
    if (cdvd_debug > 0)
        CD_PRINTF("cdread end\n");
    return 1;
}

int sceCdGetToc(u_char *toc)
{
    int ret;
    if (!_sceCdCheckNcmd(8))
        return 0;
    cdvd_toc_packet[0] = cdvd_toc;
    sceSifWriteBackDCache(cdvd_toc, sizeof(cdvd_toc));
    sceSifWriteBackDCache(cdvd_toc_packet, sizeof(cdvd_toc_packet));
    sceCdCbfunc_num = 3;
    if (sceSifCallRpc(&cdvd_ncmd_cd, 4, 0, cdvd_toc_packet, 12, cdvd_ncmd_rbuf, 8, 0, 0) < 0) {
        sceCdCbfunc_num = 0;
        SignalSema(cdvd_sema_a);
        return 0;
    }
    sceCdCbfunc_num = 0;
    ret = cdvd_ncmd_rbuf[0];
    if (!cdvd_ncmd_rbuf[1])
        memcpy(toc, CD_UNCACHED(cdvd_toc), 1024);
    else
        memcpy(toc, CD_UNCACHED(cdvd_toc), 2064);
    SignalSema(cdvd_sema_a);
    return ret;
}

int sceCdSeek(u_int lbn)
{
    if (sceCdNcmdDiskReady() == SCECdNotReady || !_sceCdCheckNcmd(9))
        return 0;
    cdvd_seek_lbn[0] = lbn;
    sceSifWriteBackDCache(cdvd_seek_lbn, 4);
    return sendAsyncNcmd(SCECdFuncSeek, 5, cdvd_seek_lbn, 4);
}

int sceCdStandby(void)
{
    if (sceCdNcmdDiskReady() == SCECdNotReady || !_sceCdCheckNcmd(10))
        return 0;
    return sendAsyncNcmd(SCECdFuncStandby, 6, 0, 0);
}

int sceCdStop(void)
{
    if (sceCdNcmdDiskReady() == SCECdNotReady || !_sceCdCheckNcmd(11))
        return 0;
    return sendAsyncNcmd(SCECdFuncStop, 7, 0, 0);
}

int sceCdPause(void)
{
    if (sceCdNcmdDiskReady() == SCECdNotReady || !_sceCdCheckNcmd(12))
        return 0;
    return sendAsyncNcmd(SCECdFuncPause, 8, 0, 0);
}

#endif

int sceCdSync(int mode)
{
    if (mode == 0) {
        if (cdvd_debug > 0) {
            CD_PRINTF("N cmd wait\n");
        }
        while (cdvd_cb_state != 0 || sceSifCheckStatRpc(&cdvd_ncmd_cd.rpcd) != 0) {
            _sceCdDelayThread(60);
        }
        return 0;
    }
    if (cdvd_cb_state != 0 || sceSifCheckStatRpc(&cdvd_ncmd_cd.rpcd) != 0)
        return 1;
    return 0;
}

int sceCdSyncS(int mode)
{
    if (mode == 0) {
        if (cdvd_debug > 0) {
            CD_PRINTF("S cmd wait\n");
        }
        while (sceSifCheckStatRpc(&cdvd_scmd_cd.rpcd) != 0) {
            _sceCdDelayThread(60);
        }
        return 0;
    }
    return sceSifCheckStatRpc(&cdvd_scmd_cd.rpcd);
}

int _sceCdCheckScmd(int cmd)
{
    int i;

    _sceCdSemaInit();
    if (cdvd_sema_b != PollSema(cdvd_sema_b)) {
        if (cdvd_debug > 0) {
            CD_PRINTF("Scmd fail sema cur_cmd:%d keep_cmd:%d\n", cmd, cdvd_cur_scmd);
        }
        return 0;
    }
    cdvd_cur_scmd = cmd;
    ReferThreadStatus(cdvd_cur_thread, &cdvd_cur_status);
    if (sceCdSyncS(1)) {
        SignalSema(cdvd_sema_b);
        return 0;
    }
    sceSifInitRpc(0);
    if (cdvd_sbind >= 0)
        return 1;
    for (;;) {
        if (sceSifBindRpc(&cdvd_scmd_cd, 0x80000593, 0) < 0) {
            if (cdvd_debug > 0) {
                CD_PRINTF("Libcdvd bind err S cmd\n");
            }
            i = 0x100000;
            while (i--)
                ;
            continue;
        }
        if (cdvd_scmd_cd.serve != 0)
            break;
        i = 0x100000;
        while (i--)
            ;
    }
    cdvd_sbind = 0;
    return 1;
}

/* 2.2.2 resets the extra RPC binding; 2.2.4 resets the semaphore state instead. */
int sceCdInit(int mode)
{
    int i, error, result, status, cdvdman, cdvdfsv;

    if (sceCdSyncS(1))
        return 0;
    sceSifInitRpc(0);
    cdvd_cur_thread = GetThreadId();
    cdvd_init_busy = 1;
    cdvd_fbind = -1;
    cdvd_nbind = -1;
#if !GT3_SDK_224
    cdvd_ibind = -1;
#endif
    cdvd_sbind = -1;
    cdvd_ready_bind = -1;
    cdvd_init_bind = -1;
    cdvd_power_bind = -1;
#if GT3_SDK_224
    cdvd_sema_state = 0;
#endif
    cdvd_init_count++;
    for (;;) {
        error = sceSifBindRpc(&cdvd_init_cd, 0x80000592, 0);
        if (error < 0) {
            if (cdvd_debug > 0)
                CD_PRINTF("Libcdvd bind err %d CD_Init %d\n", error, cdvd_init_count);
            i = 0x100000;
            while (i--)
                ;
            continue;
        }
        if (cdvd_init_cd.serve) {
            cdvd_init_bind = 0;
            goto bound;
        }
        i = 0x100000;
        while (i--)
            ;
    }

bound:
    cdvd_init_sbuf[0] = mode;
    sceSifWriteBackDCache(cdvd_init_sbuf, 4);
    if (sceSifCallRpc(&cdvd_init_cd, 0, 0, cdvd_init_sbuf, 4, cdvd_scmd_rbuf, 16, 0, 0) < 0) {
        cdvd_init_busy = 0;
        return 0;
    }
    cdvdman = *(int *)CD_UNCACHED(cdvd_scmd_rbuf + 1);
    cdvdfsv = *(int *)CD_UNCACHED(cdvd_scmd_rbuf + 2);
    status = *(int *)CD_UNCACHED(cdvd_scmd_rbuf + 3);
    result = 1;
    if (status != 0xff) {
        if (status == 0xfe)
            cdvd_debug = 1;
        else if (cdvdman / 256 < 2 || cdvdfsv / 256 < 2)
            result = 2;
    }
    cdvd_init_busy = 0;
    switch (mode) {
    case SCECdEXIT:
        if (cdvd_debug > 0)
            CD_PRINTF("Libcdvd Exit\n");
        _sceCdSemaExit();
        cdvd_sema_a = -1;
        cdvd_sema_b = -1;
        cdvd_cb_sema = -1;
        break;
    case SCECdINIT:
    case SCECdINoD:
    default:
        _sceCdSemaInit();
        _sceCdInitCB();
        break;
    }
    return result;
}

/* 2.2.2 releases the S-command semaphore before reading the reply; 2.2.4 holds it. */
int sceCdDiskReady(int mode)
{
    int i, ret;
    if (cdvd_debug > 0)
        CD_PRINTF("DiskReady 0\n");
    _sceCdSemaInit();
    if (cdvd_sema_b != PollSema(cdvd_sema_b))
        return SCECdNotReady;
    if (sceCdSyncS(1)) {
        SignalSema(cdvd_sema_b);
        if (mode == 8)
            return -1;
        return SCECdNotReady;
    }
    sceSifInitRpc(0);
    if (cdvd_ready_bind < 0) {
        for (;;) {
            if (sceSifBindRpc(&cdvd_ready_cd, 0x8000059a, 0) < 0) {
                if (cdvd_debug > 0)
                    CD_PRINTF("Libcdvd bind err CdDiskReady\n");
                i = 0x100000;
                while (i--)
                    ;
                continue;
            }
            if (cdvd_ready_cd.serve) {
                cdvd_ready_bind = 0;
                break;
            }
            i = 0x100000;
            while (i--)
                ;
        }
    }
    cdvd_ready_mode[0] = mode;
    sceSifWriteBackDCache(cdvd_ready_mode, 4);
    if (sceSifCallRpc(&cdvd_ready_cd, 0, 0, cdvd_ready_mode, 4, cdvd_scmd_rbuf, 4, 0, 0) < 0) {
        SignalSema(cdvd_sema_b);
        if (mode == 8)
            return -1;
        return SCECdNotReady;
    }
    if (cdvd_debug > 0)
        CD_PRINTF("DiskReady ended\n");
#if !GT3_SDK_224
    SignalSema(cdvd_sema_b);
#endif
    ret = *(int *)CD_UNCACHED(cdvd_scmd_rbuf);
#if GT3_SDK_224
    SignalSema(cdvd_sema_b);
#endif
    return ret;
}

#if !GT3_SDK_224
int sceCdBreak(void)
{
    if (!_sceCdCheckScmd(30))
        return 0;
    sceCdCbfunc_num = SCECdFuncBreak;
    if (sceSifCallRpc(&cdvd_scmd_cd, 22, 0, 0, 0, cdvd_scmd_rbuf, 4, 0, 0) < 0) {
        SignalSema(cdvd_sema_b);
        sceCdCbfunc_num = 0;
        return 0;
    }
    sceCdCbfunc_num = 0;
    SignalSema(cdvd_sema_b);
    return *(int *)CD_UNCACHED(cdvd_scmd_rbuf);
}

int sceCdGetDiskType(void)
{
    if (!_sceCdCheckScmd(1))
        return 0;
    if (sceSifCallRpc(&cdvd_scmd_cd, 3, 0, 0, 0, cdvd_scmd_rbuf, 4, 0, 0) < 0) {
        SignalSema(cdvd_sema_b);
        return 0;
    }
    SignalSema(cdvd_sema_b);
    return *(int *)CD_UNCACHED(cdvd_scmd_rbuf);
}

int sceCdStatus(void)
{
    int ret;
    if (!_sceCdCheckScmd(2))
        return -1;
    if (sceSifCallRpc(&cdvd_scmd_cd, 12, 0, 0, 0, cdvd_scmd_rbuf, 4, 0, 0) < 0) {
        SignalSema(cdvd_sema_b);
        return -1;
    }
    ret = *(int *)CD_UNCACHED(cdvd_scmd_rbuf);
    SignalSema(cdvd_sema_b);
    if (cdvd_debug > 1)
        CD_PRINTF("status called\n");
    return ret;
}

int sceCdGetError(void)
{
    if (!_sceCdCheckScmd(3))
        return -1;
    if (sceSifCallRpc(&cdvd_scmd_cd, 4, 0, 0, 0, cdvd_scmd_rbuf, 4, 0, 0) < 0) {
        SignalSema(cdvd_sema_b);
        return -1;
    }
    SignalSema(cdvd_sema_b);
    return *(int *)CD_UNCACHED(cdvd_scmd_rbuf);
}

int sceCdScmd06(void *data, int *status)
{
    int ret;
    if (!_sceCdCheckScmd(4))
        return 0;
    if (sceSifCallRpc(&cdvd_scmd_cd, 6, 0, 0, 0, cdvd_scmd_rbuf, 16, 0, 0) < 0) {
        SignalSema(cdvd_sema_b);
        return 0;
    }
    __builtin_memcpy(data, CD_UNCACHED(cdvd_scmd_rbuf + 2), 8);
    *status = *(int *)CD_UNCACHED(cdvd_scmd_rbuf + 1);
    ret = *(int *)CD_UNCACHED(cdvd_scmd_rbuf);
    SignalSema(cdvd_sema_b);
    return ret;
}

int sceCdScmd26(void *data, int *status)
{
    int ret;
    if (!_sceCdCheckScmd(5))
        return 0;
    if (sceSifCallRpc(&cdvd_scmd_cd, 26, 0, 0, 0, cdvd_scmd_rbuf, 24, 0, 0) < 0) {
        SignalSema(cdvd_sema_b);
        return 0;
    }
    __builtin_memcpy(data, CD_UNCACHED(cdvd_scmd_rbuf + 2), 16);
    *status = *(int *)CD_UNCACHED(cdvd_scmd_rbuf + 1);
    ret = *(int *)CD_UNCACHED(cdvd_scmd_rbuf);
    SignalSema(cdvd_sema_b);
    return ret;
}

int sceCdScmd33(int *value)
{
    int ret;
    if (!_sceCdCheckScmd(33))
        return 0;
    if (sceSifCallRpc(&cdvd_scmd_cd, 33, 0, 0, 0, cdvd_scmd_rbuf, 8, 0, 0) < 0) {
        SignalSema(cdvd_sema_b);
        return 0;
    }
    *value = *(int *)CD_UNCACHED(cdvd_scmd_rbuf + 1);
    ret = *(int *)CD_UNCACHED(cdvd_scmd_rbuf);
    SignalSema(cdvd_sema_b);
    return ret;
}

#endif

/* 2.2.4 takes the buffer address before the command check, 2.2.2 only on success. */
int sceCdMmode(int media)
{
    int ret;
    u_int *mode;
#if GT3_SDK_224
    mode = cdvd_scmd_sbuf;
#endif
    if (!_sceCdCheckScmd(34))
        return 0;
#if !GT3_SDK_224
    mode = cdvd_scmd_sbuf;
#endif
    *mode = media;
    sceSifWriteBackDCache(mode, 4);
    if (sceSifCallRpc(&cdvd_scmd_cd, 34, 0, mode, 4, cdvd_scmd_rbuf, 4, 0, 0) < 0) {
        SignalSema(cdvd_sema_b);
        return 0;
    }
    ret = *(int *)CD_UNCACHED(cdvd_scmd_rbuf);
    SignalSema(cdvd_sema_b);
    return ret;
}

#if !GT3_SDK_224
int sceCdChangeThreadPriority(int prio)
{
    int ret;
    if (!_sceCdCheckScmd(35))
        return -1;
    cdvd_priority[0] = prio;
    sceSifWriteBackDCache(cdvd_priority, 4);
    if (sceSifCallRpc(&cdvd_scmd_cd, 35, 0, cdvd_priority, 4, cdvd_scmd_rbuf, 4, 0, 0) < 0) {
        SignalSema(cdvd_sema_b);
        return -1;
    }
    ret = *(int *)CD_UNCACHED(cdvd_scmd_rbuf);
    SignalSema(cdvd_sema_b);
    return ret;
}

int sceCdReadClock(sceCdCLOCK *rtc)
{
    int ret;
    if (!_sceCdCheckScmd(15))
        return 0;
    if (cdvd_debug > 0)
        CD_PRINTF("Libcdvd call Clock read 1\n");
    if (sceSifCallRpc(&cdvd_scmd_cd, 1, 0, 0, 0, cdvd_scmd_rbuf, 16, 0, 0) < 0) {
        SignalSema(cdvd_sema_b);
        return 0;
    }
    __builtin_memcpy(rtc, CD_UNCACHED(cdvd_scmd_rbuf + 1), 8);
    if (cdvd_debug > 0)
        CD_PRINTF("Libcdvd call Clock read 2\n");
    ret = *(int *)CD_UNCACHED(cdvd_scmd_rbuf);
    SignalSema(cdvd_sema_b);
    return ret;
}

int sceCdApplyNCmd(u_char cmd, const void *data, u_int size)
{
    int i;

    WaitSema(cdvd_sema_a);
    CD_SHARED(cdvd_cur_cmd) = 14;
    sceCdSync(0);
    if (cdvd_debug > 0)
        CD_PRINTF("Apply_N_Cmd 0\n");
    sceSifInitRpc(0);
    if (cdvd_nbind < 0) {
        for (;;) {
            if (sceSifBindRpc(&cdvd_ncmd_cd, 0x80000595, 0) < 0) {
                if (cdvd_debug > 0)
                    CD_PRINTF("Libcdvd bind err N cmd\n");
                i = 0x100000;
                while (i--)
                    ;
                continue;
            }
            if (cdvd_ncmd_cd.serve != 0) {
                cdvd_nbind = 0;
                break;
            }
            i = 0x100000;
            while (i--)
                ;
        }
    }
    cdvd_ncmd_packet.command = cmd;
    cdvd_ncmd_packet.size = size;
    memcpy(cdvd_ncmd_packet.data, data, size);
    if (cdvd_debug > 0)
        CD_PRINTF("Apply_N_Cmd 1\n");
    sceSifWriteBackDCache(&cdvd_ncmd_packet, sizeof(cdvd_ncmd_packet));
    while (sceSifCallRpc(&cdvd_ncmd_cd, 12, 0, &cdvd_ncmd_packet, sizeof(cdvd_ncmd_packet),
                         cdvd_ncmd_rbuf, 4, 0, 0) < 0)
        ;
    if (cdvd_debug > 0)
        CD_PRINTF("Apply_N_Cmd 2\n");
    SignalSema(cdvd_sema_a);
    return 1;
}

int sceCdTrayReq(int param, u_int *traychk)
{
    int ret;
    if (!_sceCdCheckScmd(26))
        return -1;
    cdvd_tray_param[0] = param;
    sceSifWriteBackDCache(cdvd_tray_param, 4);
    if (sceSifCallRpc(&cdvd_scmd_cd, 5, 0, cdvd_tray_param, 4, cdvd_scmd_rbuf, 8, 0, 0) < 0) {
        SignalSema(cdvd_sema_b);
        return -1;
    }
    if (traychk)
        *traychk = *(u_int *)CD_UNCACHED(cdvd_scmd_rbuf + 1);
    ret = *(int *)CD_UNCACHED(cdvd_scmd_rbuf);
    SignalSema(cdvd_sema_b);
    return ret;
}
#endif
