#include "sdk/libsd/sd_internal.h"

sceSdTransCallback sceSdSetTransCallback(u_short channel,
                                         sceSdTransCallback func)
{
    sceSdTransCallback old = g_sd_trans_cb[channel];
    g_sd_trans_cb[channel] = func;
    return old;
}

sceSdTransIntrHandler sceSdSetTransIntrHandler(int channel,
                                               sceSdTransIntrHandler func,
                                               void *arg)
{
    sceSdTransIntrHandler old = g_sd_trans_intr[channel];
    g_sd_trans_intr[channel] = func;
    g_sd_trans_intr_data[channel].arg = arg;
    return old;
}
