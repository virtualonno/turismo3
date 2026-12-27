typedef struct {
    u_int lbn;
    u_int sectors;
    void *buffer;
    int command;
    sceCdRMode mode;
} CdStreamRequest;

CdStreamRequest cdvd_stream __attribute__((section(".bss"))) = {0};

int sceCdStream(u_int lbn, u_int sectors, void *buffer, int cmd, sceCdRMode *mode)
{
    int ret;
    if (!_sceCdCheckNcmd(15))
        return 0;
    if (cdvd_debug > 0)
        CD_PRINTF("call cdreadstm call\n");
    cdvd_stream.lbn = lbn;
    cdvd_stream.sectors = sectors;
    cdvd_stream.buffer = buffer;
    cdvd_stream.command = cmd;
    if (mode) {
        cdvd_stream.mode.trycount = mode->trycount;
        cdvd_stream.mode.spindlctrl = mode->spindlctrl;
        cdvd_stream.mode.datapattern = mode->datapattern;
    }
    if (cdvd_debug > 0)
        CD_PRINTF("call cdreadstm cmd\n");
    sceSifWriteBackDCache(&cdvd_stream, sizeof(cdvd_stream));
    if (sceSifCallRpc(&cdvd_ncmd_cd, 9, 0, &cdvd_stream, sizeof(cdvd_stream),
                      cdvd_ncmd_rbuf, 4, 0, 0) < 0) {
        SignalSema(cdvd_sema_a);
        return 0;
    }
    if (cdvd_debug > 0)
        CD_PRINTF("cdread end\n");
    ret = *(int *)CD_UNCACHED(cdvd_ncmd_rbuf);
    SignalSema(cdvd_sema_a);
    return ret;
}
