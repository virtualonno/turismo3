#include "sdk/libsd/sd_internal.h"

sceSdIRQCallback sceSdSetIRQCallback(sceSdIRQCallback func)
{
    sceSdIRQCallback old = g_sd_irq_cb;
    g_sd_irq_cb = func;
    return old;
}

sceSdSpu2IntrHandler sceSdSetSpu2IntrHandler(sceSdSpu2IntrHandler func,
                                             void *arg)
{
    sceSdSpu2IntrHandler old = g_sd_spu2_intr;
    g_sd_spu2_intr = func;
    g_sd_spu2_intr_arg = arg;
    return old;
}
