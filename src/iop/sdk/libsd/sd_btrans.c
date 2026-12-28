#include <stdarg.h>
#include "sdk/libsd/sd_internal.h"

int sceSdBlockTrans(short channel, u_short mode, u_char *m_addr,
                    u_int size, ...)
{
    int ch = channel & 1;
    int ret = -1;
    int dir = mode & 3;
    va_list ap;

    switch (dir) {
    case SD_TRANS_MODE_WRITE:
        g_sd_trans_intr_data[ch].mode = ch | 0x100;
        if (mode & SD_BLOCK_LOOP) {
            g_sd_trans_intr_data[ch].mode = ch | 0x1100;
            size >>= 1;
        }
        ret = size;
        if (_sd_block_write(m_addr, size, channel, mode) < 0)
            ret = -1;
        break;

    case SD_TRANS_MODE_READ:
        g_sd_trans_intr_data[ch].mode = ch | 0x300;
        if (mode & SD_BLOCK_LOOP) {
            g_sd_trans_intr_data[ch].mode = ch | 0x1300;
            size >>= 1;
        }
        ret = size;
        if (_sd_block_read(m_addr, size, ch, mode) < 0)
            ret = -1;
        break;

    case SD_TRANS_MODE_WRITE_FROM: {
        u_char *start_addr;

        va_start(ap, size);
        start_addr = va_arg(ap, u_char *);
        va_end(ap);

        g_sd_trans_intr_data[ch].mode = ch | 0x100;
        if (mode & SD_BLOCK_LOOP) {
            g_sd_trans_intr_data[ch].mode = ch | 0x1100;
            size >>= 1;
        }
        ret = _sd_block_write_from(m_addr, size, channel, mode, start_addr);
        break;
    }

    case SD_TRANS_MODE_STOP:
        ret = _sd_block_stop(ch);
        break;

    default:
        break;
    }

    return ret;
}

u_int sceSdBlockTransStatus(short channel, short flag)
{
    (void)flag;
    return _sd_block_stat(channel);
}
