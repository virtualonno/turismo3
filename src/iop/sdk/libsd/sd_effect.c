#include "sdk/libsd/sd_internal.h"

static void _sd_memcpy(u_char *dst, u_char *src, u_int size)
{
    while (size--) {
        *dst++ = *src++;
    }
}

void sceSdGetEffectAttr(int core, sceSdEffectAttr *attr)
{
    attr->core = core;
    attr->mode = g_sd_effect_attr[core].mode;
    attr->delay = g_sd_effect_attr[core].delay;
    attr->feedback = g_sd_effect_attr[core].feedback;
    attr->depth_L = g_sd_effect_attr[core].depth_L;
    attr->depth_R = g_sd_effect_attr[core].depth_R;
}

int sceSdSetEffectAttr(int core, sceSdEffectAttr *attr)
{
    SdRevParam rp;
    int old_mode = 0;
    int clear_wa = 0;
    int was_enabled = 0;
    int delay_set = 0;
    int mode_set;
    int mode;
    u_short attr_val;

    rp.flags = 0;
    mode = attr->mode;
    g_sd_core = core;

    if (mode & SD_REV_MODE_CLEAR_WA) {
        mode &= ~SD_REV_MODE_CLEAR_WA;
        clear_wa = 1;
        old_mode = g_sd_effect_attr[core].mode;
    }

    if ((u_int)mode >= SD_REV_MODE_MAX)
        return -1;

    g_sd_effect_attr[core].mode = mode;
    {
        u_int eea = _sd_get_eea(core);
        u_int span = (g_sd_rev_workareasize[mode] << 3) - 2;
        g_sd_rev_addr[core] = eea - span;
    }
    _sd_memcpy((u_char *)&rp, (u_char *)&g_sd_rev_param[g_sd_effect_attr[core].mode],
               sizeof(SdRevParam));

    mode_set = 1;
    switch (mode) {
    case SD_REV_MODE_ECHO:
        g_sd_effect_attr[core].feedback = 128;
        g_sd_effect_attr[core].delay = 128;
        break;
    case SD_REV_MODE_DELAY:
        g_sd_effect_attr[core].feedback = 0;
        g_sd_effect_attr[core].delay = 128;
        break;
    default:
        g_sd_effect_attr[core].feedback = 0;
        g_sd_effect_attr[core].delay = 0;
        break;
    }

    if (mode < SD_REV_MODE_PIPE) {
        if (mode >= SD_REV_MODE_ECHO) {
            int d;

            delay_set = 1;
            if (!mode_set) {
                _sd_memcpy((u_char *)&rp,
                           (u_char *)&g_sd_rev_param[g_sd_effect_attr[core].mode],
                           sizeof(SdRevParam));
                rp.flags = 0x0c011c00;
            }
            d = attr->delay;
            g_sd_effect_attr[core].delay = d;
            rp.mLSAME = ((d + 1) << 6) - rp.dAPF1;
            rp.mRSAME = ((d + 1) << 5) - rp.dAPF2;
            rp.mLCOMB1 = rp.mRCOMB1 + ((d + 1) << 5);
            rp.dLSAME = rp.dRSAME + ((d + 1) << 5);
            rp.mLAPF1 = rp.mLAPF2 + ((d + 1) << 5);
            rp.mRAPF1 = rp.mRAPF2 + ((d + 1) << 5);
        }
    }

    if (mode < SD_REV_MODE_PIPE) {
        if (mode >= SD_REV_MODE_ECHO) {
            int fb;

            if (!mode_set) {
                if (!delay_set) {
                    _sd_memcpy((u_char *)&rp,
                               (u_char *)&g_sd_rev_param[g_sd_effect_attr[core].mode],
                               sizeof(SdRevParam));
                    rp.flags = 0x00000080;
                } else {
                    rp.flags |= 0x00000080;
                }
            }
            fb = attr->feedback;
            g_sd_effect_attr[core].feedback = fb;
            rp.vWALL = fb * 258;
        }
    }

    if (mode_set) {
        was_enabled = (g_sd_spu2_base[(g_sd_core << 9) + 0xcd] >> 7) & 1;
        if (was_enabled) {
            attr_val = g_sd_spu2_base[(g_sd_core << 9) + 0xcd];
            g_sd_spu2_base[(g_sd_core << 9) + 0xcd] = attr_val & 0xff7f;
        }
    }

    if (was_enabled && clear_wa)
        sceSdClearEffectWorkArea(core, 0, old_mode);

    g_sd_spu2_base[g_sd_core * 20 + 0x3b2] = attr->depth_L;
    g_sd_effect_attr[core].depth_L = attr->depth_L;
    g_sd_spu2_base[g_sd_core * 20 + 0x3b3] = attr->depth_R;
    g_sd_effect_attr[core].depth_R = attr->depth_R;

    _sd_set_rev_attr(&rp);

    if (mode_set)
        _sd_set_addr(0x170, g_sd_rev_addr[core], 1);

    if (clear_wa)
        sceSdClearEffectWorkArea(core, 0, mode);

    if (mode_set && was_enabled) {
        attr_val = g_sd_spu2_base[(g_sd_core << 9) + 0xcd];
        g_sd_spu2_base[(g_sd_core << 9) + 0xcd] = attr_val | 0x0080;
    }

    return 0;
}

u_int _sd_get_eea(int core)
{
    u_int addr = ((u_int)g_sd_spu2_base[(core << 9) + 0x19e] << 17) | 0x1ffff;
    g_sd_core = core;
    return addr;
}
