#include "iop/intrman.h"
#include "iop/sif.h"
#include "sdk/libsd/sd_internal.h"

u_int g_sd_write_ee_buf;

static int _sd_sif_dma(u_int ee_addr, void *iop_addr, u_int size)
{
    sceSifDmaData sdd;
    int oldstat;
    u_int id;

    sdd.data = (u_int)iop_addr;
    sdd.addr = ee_addr;
    sdd.size = size;
    sdd.mode = 0;

    CpuSuspendIntr(&oldstat);
    id = sceSifSetDma(&sdd, 1);
    CpuResumeIntr(oldstat);

    while (sceSifDmaStat(id) >= 0)
        ;

    if (id == 0)
        return -1;
    return 0;
}

int sceSdProcBatch(sceSdBatch *batch, u_int *returns, u_int num)
{
    u_int i;

    for (i = 0; i < num; i++) {
        u_int res = 0;

        switch (batch[i].func) {
        case SD_BSET_PARAM:
            sceSdSetParam(batch[i].entry, (u_short)batch[i].value);
            break;
        case SD_BGET_PARAM:
            res = sceSdGetParam(batch[i].entry);
            break;
        case SD_BSET_SWITCH:
            sceSdSetSwitch(batch[i].entry, batch[i].value);
            break;
        case SD_BGET_SWITCH:
            res = sceSdGetSwitch(batch[i].entry);
            break;
        case SD_BSET_ADDR:
            sceSdSetAddr(batch[i].entry, batch[i].value);
            break;
        case SD_BGET_ADDR:
            res = sceSdGetAddr(batch[i].entry);
            break;
        case SD_BSET_CORE:
            sceSdSetCoreAttr(batch[i].entry, (u_short)batch[i].value);
            break;
        case SD_BGET_CORE:
            res = sceSdGetCoreAttr(batch[i].entry);
            break;
        case SD_WRITE_IOP:
            *(u_int *)batch[i].value = batch[i].entry;
            break;
        case SD_WRITE_EE:
            g_sd_write_ee_buf = batch[i].entry;
            _sd_sif_dma(batch[i].value, &g_sd_write_ee_buf, 4);
            break;
        case SD_RETURN_EE:
            _sd_sif_dma(batch[i].value, returns, batch[i].entry);
            break;
        default:
            return -(int)(i + 1);
        }

        if (returns != NULL)
            returns[i] = res;
    }

    return i;
}

int sceSdProcBatchEx(sceSdBatch *batch, u_int *returns, u_int num, u_int voice)
{
    u_int i;
    int ret_idx = 0;

    for (i = 0; i < num; i++, ret_idx++) {
        u_int res = 0;

        switch (batch[i].func) {
        case SD_BSET_PARAM:
            if ((batch[i].entry & 0x3e) != 0x3e) {
                sceSdSetParam(batch[i].entry, (u_short)batch[i].value);
            } else {
                int v;
                for (v = 0; v < 24; v++) {
                    if ((1 << v) & voice) {
                        ret_idx++;
                        sceSdSetParam((batch[i].entry & 0xffc1) | (v << 1),
                                      (u_short)batch[i].value);
                    }
                }
                ret_idx--;
            }
            break;

        case SD_BGET_PARAM:
            if ((batch[i].entry & 0x3e) != 0x3e) {
                res = sceSdGetParam(batch[i].entry);
            } else {
                int v;
                for (v = 0; v < 24; v++) {
                    if ((1 << v) & voice) {
                        res = sceSdGetParam((batch[i].entry & 0xffc1) | (v << 1));
                    }
                    if (returns != NULL)
                        returns[ret_idx] = res;
                    ret_idx++;
                }
                ret_idx--;
            }
            break;

        case SD_BSET_SWITCH:
            sceSdSetSwitch(batch[i].entry, batch[i].value);
            break;

        case SD_BGET_SWITCH:
            res = sceSdGetSwitch(batch[i].entry);
            break;

        case SD_BSET_ADDR:
            if ((batch[i].entry & 0x40) == 0 || (batch[i].entry & 0x3e) != 0x3e) {
                sceSdSetAddr(batch[i].entry, batch[i].value);
            } else {
                int v;
                for (v = 0; v < 24; v++) {
                    if ((1 << v) & voice) {
                        ret_idx++;
                        sceSdSetAddr((batch[i].entry & 0xffc1) | (v << 1),
                                     batch[i].value);
                    }
                }
                ret_idx--;
            }
            break;

        case SD_BGET_ADDR:
            if ((batch[i].entry & 0x40) == 0 || (batch[i].entry & 0x3e) != 0x3e) {
                res = sceSdGetAddr(batch[i].entry);
            } else {
                int v;
                for (v = 0; v < 24; v++) {
                    if ((1 << v) & voice) {
                        res = sceSdGetAddr((batch[i].entry & 0xffc1) | (v << 1));
                        if (returns != NULL)
                            returns[ret_idx] = res;
                        ret_idx++;
                    }
                }
                ret_idx--;
            }
            break;

        case SD_BSET_CORE:
            sceSdSetCoreAttr(batch[i].entry, (u_short)batch[i].value);
            break;

        case SD_BGET_CORE:
            res = sceSdGetCoreAttr(batch[i].entry);
            break;

        case SD_WRITE_IOP:
            *(u_int *)batch[i].value = batch[i].entry;
            break;

        case SD_WRITE_EE:
            g_sd_write_ee_buf = batch[i].entry;
            _sd_sif_dma(batch[i].value, &g_sd_write_ee_buf, 4);
            break;

        case SD_RETURN_EE:
            _sd_sif_dma(batch[i].value, returns, batch[i].entry);
            break;

        default:
            return -(int)(i + 1);
        }

        if (returns != NULL)
            returns[ret_idx] = res;
    }

    return ret_idx;
}
