#include "core/lib/cdvd_internal.h"

CdReadIntrData cdvd_read_intr __attribute__((section(".bss"), aligned(64))) = {0};
CdReadPacket cdvd_read_packet __attribute__((section(".bss"), aligned(64))) = {0};

static __inline__ int sendAsyncNcmd(int function, int rpc, void *data, int size)
{
    sceCdCbfunc_num = function;
    cdvd_cb_state = 1;
    if (sceSifCallRpc(&cdvd_ncmd_cd, rpc, SIF_RPCM_NOWAIT, data, size,
                      0, 0, _sceCd_callback_end, (void *)&sceCdCbfunc_num) < 0) {
        sceCdCbfunc_num = 0;
        cdvd_cb_state = 0;
        SignalSema(cdvd_sema_a);
        return 0;
    }
    return 1;
}

static __inline__ void setReadPacket(u_int lbn, u_int sectors, void *buf, sceCdRMode *mode)
{
    cdvd_read_packet.lbn = lbn;
    cdvd_read_packet.sectors = sectors;
    cdvd_read_packet.buffer = buf;
    cdvd_read_packet.mode.trycount = mode->trycount;
    cdvd_read_packet.mode.spindlctrl = mode->spindlctrl;
    cdvd_read_packet.mode.datapattern = mode->datapattern;
    cdvd_read_packet.intr = &cdvd_read_intr;
    cdvd_read_packet.position = &_sceCd_Read_cur_pos;
}

/* Only the SDK 2.2.2 library in the Japanese build links chained reads. */
int sceCdReadChain(sceCdRChain *read_tag, sceCdRMode *mode)
{
    CD_CHAIN_BUFFER(chain_packet);
    int i;
    int n;
    int sec_size;

    if (sceCdNcmdDiskReady() == SCECdNotReady || !_sceCdCheckNcmd(3))
        return 0;
    if (cdvd_debug > 0)
        CD_PRINTF("call CdReadChain cmd 0\n");

    for (i = 0; i < 192 && *(u_int *)read_tag != 0xffffffff; i++) {
        chain_packet.tag[i] = *(u_int *)read_tag;
        read_tag = (sceCdRChain *)((u_int *)read_tag + 1);
    }

    n = (i / 3) * 3;
    chain_packet.tag[n] = 0xffffffff;
    chain_packet.tag[n + 1] = 0xffffffff;
    chain_packet.tag[n + 2] = 0xffffffff;

    chain_packet.mode.trycount = mode->trycount;
    chain_packet.mode.spindlctrl = mode->spindlctrl;
    chain_packet.mode.datapattern = mode->datapattern;
    chain_packet.position = &_sceCd_Read_cur_pos;

    switch (mode->datapattern) {
    case SCECdSecS2048:
        sec_size = 2048;
        break;
    case SCECdSecS2328:
        sec_size = 2328;
        break;
    case SCECdSecS2340:
        sec_size = 2340;
        break;
    default:
        sec_size = 2048;
        break;
    }

    _sceCd_Read_cur_pos = 0;
    if (cdvd_debug > 0)
        CD_PRINTF("call CdReadChain cmd 1\n");

    for (i = 1; i < n; i += 3) {
        if (!(chain_packet.tag[i + 1] & 1)) {
            if (cdvd_debug > 0)
                CD_PRINTF("sceSifWriteBackDCache addr= 0x%08x size= %d\n",
                          chain_packet.tag[i + 1], chain_packet.tag[i] * sec_size);
            sceSifWriteBackDCache((void *)chain_packet.tag[i + 1], chain_packet.tag[i] * sec_size);
        }
    }

    /* Only the size of a single-read packet is written back here, although
       the call below sends the whole chain packet. */
    sceSifWriteBackDCache(&chain_packet, sizeof(cdvd_read_packet));
    sceSifWriteBackDCache(&_sceCd_Read_cur_pos, 4);
    if (cdvd_debug > 0)
        CD_PRINTF("call CdReadChain cmd 2\n");

    sceCdCbfunc_num = SCECdFuncRead;
    cdvd_cb_state = 1;
    if (sceSifCallRpc(&cdvd_ncmd_cd, 15, SIF_RPCM_NOWAIT, &chain_packet,
                      sizeof(chain_packet), 0, 0, _sceCd_callback_end, (void *)&sceCdCbfunc_num) < 0) {
        sceCdCbfunc_num = 0;
        cdvd_cb_state = 0;
        SignalSema(cdvd_sema_a);
        return 0;
    }
    if (cdvd_debug > 0)
        CD_PRINTF("cdread end\n");
    return 1;
}
