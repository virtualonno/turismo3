#include "sdk/libsd/sd_internal.h"

static u_int s_spdif_mode = 0;
static short s_core_bit[4] = { 7, 6, 14, 8 };

static int _sd_set_spdif(int mode)
{
    u_short spdif_out = *(volatile u_short *)0xbf9007c0;
    u_short spdif_mode = *(volatile u_short *)0xbf9007c6;

    switch (mode & 0x000f) {
    case SD_SPDIF_OUT_PCM:
        spdif_mode &= 0xfffd;
        spdif_out = (spdif_out & 0xfef7) | 0x0020;
        break;
    case SD_SPDIF_OUT_BITSTREAM:
        spdif_mode |= 0x0002;
        spdif_out = (spdif_out & 0xffd7) | 0x0100;
        break;
    case SD_SPDIF_OUT_OFF:
        spdif_out &= 0xfed7;
        break;
    default:
        return -1;
    }

    if (mode & SD_SPDIF_MEDIA_DVD)
        spdif_mode |= 0x8000;
    else
        spdif_mode &= 0x7fff;

    if ((mode & 0x0f00) == SD_SPDIF_COPY_PROHIBIT) {
        *(volatile u_short *)0xbf9007c8 = 0x0200;
        spdif_mode |= 0x1800;
    } else if ((mode & 0x0f00) == SD_SPDIF_COPY_FREE) {
        *(volatile u_short *)0xbf9007c8 = 0x0000;
        spdif_mode &= 0xe7ff;
    } else {
        *(volatile u_short *)0xbf9007c8 = 0x0200;
        spdif_mode = (spdif_mode & 0xe7ff) | 0x0800;
    }

    *(volatile u_short *)0xbf9007c0 = spdif_out;
    *(volatile u_short *)0xbf9007c6 = spdif_mode;
    s_spdif_mode = mode;
    return 0;
}

static void _sd_set_core_bit(u_short entry, u_short value, u_short attr)
{
    short shift = s_core_bit[((entry & 0x000e) >> 1) - 1];
    sceSdSetParam(0x2300 | (entry & 1), (attr & ~(1 << shift)) | ((value & 1) << shift));
}

void sceSdSetCoreAttr(u_short entry, u_short value)
{
    u_short reg = 0x2300 | (entry & 1);
    short attr = sceSdGetParam(reg);
    u_short kind = entry & 0xfffe;

    if (kind == SD_C_SPDIF_MODE) {
        _sd_set_spdif(value);
    } else if (kind == SD_C_NOISE_CLK) {
        sceSdSetParam(reg, (attr & ~(0x3f << 8)) | ((value & 0x3f) << 8));
    } else {
        _sd_set_core_bit(entry, value, attr);
    }
}

u_short sceSdGetCoreAttr(u_short entry)
{
    u_short attr = *((volatile u_short *)0xbf90019a + ((entry & 1) << 9));

    switch (entry & 0x000e) {
    case SD_C_EFFECT_ENABLE:
        return (attr >> 7) & 1;
    case SD_C_IRQ_ENABLE:
        return (attr >> 6) & 1;
    case SD_C_MUTE_ENABLE:
        return (attr >> 14) & 1;
    case SD_C_NOISE_CLK:
        return (attr >> 8) & 0x3f;
    case SD_C_SPDIF_MODE:
        return (u_short)s_spdif_mode;
    default:
        return 0;
    }
}
