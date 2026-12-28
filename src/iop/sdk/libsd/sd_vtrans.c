#include "iop/intrman.h"
#include "iop/thevent.h"
#include "sdk/libsd/sd_internal.h"

int sceSdVoiceTrans(short channel, u_short mode, u_char *m_addr,
                    u_int s_addr, u_int size)
{
    int ch = channel & 1;
    int ret = -1;

    if (g_sd_trans_status[ch] != 1)
        return ret;

    if (QueryIntrContext() != 0)
        iClearEventFlag(g_sd_evf[ch], ~1U);
    else
        ClearEventFlag(g_sd_evf[ch], ~1U);

    sceSdSetAddr((u_short)(SD_A_TSA | ch), s_addr);
    g_sd_trans_addr[ch] = ((int)s_addr >> 1) & ~7;

    if ((mode & SD_TRANS_BY_IO) == 0)
        g_sd_trans_mode[ch] = 0;
    else
        g_sd_trans_mode[ch] = 1;

    g_sd_trans_status[ch] = 0;

    if ((mode & 3) == SD_TRANS_MODE_WRITE) {
        g_sd_trans_intr_data[ch].mode = ch;
        ret = _sd_voice_write(ch, m_addr, size);
    } else if ((mode & 3) == SD_TRANS_MODE_READ) {
        g_sd_trans_intr_data[ch].mode = ch | 0x200;
        ret = _sd_voice_read(ch, m_addr, size);
    }

    if (ret < 0)
        g_sd_trans_status[ch] = 1;

    return ret;
}

u_int sceSdVoiceTransStatus(short channel, short flag)
{
    u_long res;

    if (g_sd_trans_mode[channel] == 1)
        return 1;
    if (g_sd_trans_status[channel] == 1)
        return 1;

    if (flag == SD_TRANS_STATUS_WAIT) {
        if (QueryIntrContext() != 0)
            return (u_int)-1;
        WaitEventFlag(g_sd_evf[channel], 1, EW_AND, &res);
        ClearEventFlag(g_sd_evf[channel], ~1U);
        g_sd_trans_status[channel] = 1;
    } else if (g_sd_dma_finish[channel] != 0) {
        g_sd_dma_finish[channel] = 0;
        g_sd_trans_status[channel] = 1;
    }

    return g_sd_trans_status[channel];
}
