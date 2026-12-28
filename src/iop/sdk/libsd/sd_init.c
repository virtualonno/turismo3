#include "iop/intrman.h"
#include "iop/thevent.h"
#include "sdk/libsd/sd_internal.h"

sceSdEffectAttr g_sd_effect_attr[2] = { { 0 }, { 0 } };
int g_sd_init_flag = 0;
sceSdIRQCallback g_sd_irq_cb = NULL;
volatile sceSdSpu2IntrHandler g_sd_spu2_intr = NULL;
void *g_sd_spu2_intr_arg = NULL;
volatile sceSdTransIntrHandler g_sd_trans_intr[2] = { NULL, NULL };
SdIntrData g_sd_trans_intr_data[2] = {
    { 0, NULL },
    { 1, NULL }
};

int g_sd_core;
int g_sd_dma_finish[2];
volatile int g_sd_evf[2];
u_int g_sd_rev_addr[2];
volatile sceSdTransCallback g_sd_trans_cb[2];

static int _sd_spu2_intr_handler(void *arg)
{
    (void)arg;
    if (g_sd_spu2_intr != NULL) {
        int core_bit = (*(volatile u_short *)0xbf9007c2 & 0x000c) >> 2;
        g_sd_spu2_intr(core_bit, g_sd_spu2_intr_arg);
    } else if (g_sd_irq_cb != NULL) {
        g_sd_irq_cb(0);
    }
    return 1;
}

int _sd_init_soft(int flag)
{
    struct EventFlagParam efp;
    int res;
    int i;

    if ((flag & 0xf) == 0)
        _sd_reset(0);

    g_sd_trans_status[0] = 1;
    g_sd_trans_status[1] = 1;
    g_sd_dma_finish[0] = 0;
    g_sd_dma_finish[1] = 0;

    efp.attr = EA_MULTI;
    efp.initPattern = 0;
    efp.option = 0;

    g_sd_evf[0] = CreateEventFlag(&efp);
    if (g_sd_evf[0] <= 0)
        return -1;
    g_sd_evf[1] = CreateEventFlag(&efp);
    if (g_sd_evf[1] <= 0)
        return -1;

    g_sd_trans_cb[0] = NULL;
    g_sd_trans_cb[1] = NULL;
    g_sd_spu2_intr = NULL;
    g_sd_trans_intr[0] = NULL;
    g_sd_trans_intr[1] = NULL;
    g_sd_irq_cb = NULL;
    g_sd_spu2_intr_arg = NULL;

    g_sd_trans_intr_data[0].mode = 0;
    g_sd_trans_intr_data[1].mode = 1;
    g_sd_trans_intr_data[0].arg = NULL;
    g_sd_trans_intr_data[1].arg = NULL;

    for (i = 0; i < 2; i++) {
        g_sd_effect_attr[i].mode = 0;
        g_sd_effect_attr[i].depth_L = 0;
        g_sd_effect_attr[i].depth_R = 0;
        g_sd_effect_attr[i].delay = 0;
        g_sd_effect_attr[i].feedback = 0;
    }

    if ((flag & 0xf) == 0) {
        for (i = 0; i < 2; i++) {
            u_int eea = _sd_get_eea(i);
            u_int span = (g_sd_rev_workareasize[0] << 3) - 2;
            g_sd_rev_addr[i] = eea - span;
            g_sd_core = i;
            _sd_set_addr(0x170, g_sd_rev_addr[i], 1);
        }
    }

    g_sd_trans_mode[0] = 0;
    g_sd_trans_mode[1] = 0;

    DisableIntr(INUM_DMA_4, &res);
    DisableIntr(INUM_DMA_7, &res);
    DisableIntr(INUM_SPU, &res);
    ReleaseIntrHandler(INUM_DMA_4);
    ReleaseIntrHandler(INUM_DMA_7);
    ReleaseIntrHandler(INUM_SPU);

    return 0;
}

int sceSdInit(int flag)
{
    _sd_init_hw();
    if (_sd_init_soft(flag) < 0)
        return -1;

    _sd_init_voices();
    _sd_init_core(flag & 0xf);

    EnableIntr(INUM_DMA_4);
    EnableIntr(INUM_DMA_7);
    EnableIntr(INUM_SPU);

    RegisterIntrHandler(INUM_DMA_4, HTYPE_C, _sd_dma_intr_handler,
                        &g_sd_trans_intr_data[0]);
    RegisterIntrHandler(INUM_DMA_7, HTYPE_C, _sd_dma_intr_handler,
                        &g_sd_trans_intr_data[1]);
    RegisterIntrHandler(INUM_SPU, HTYPE_C, _sd_spu2_intr_handler,
                        g_sd_spu2_intr_arg);

    g_sd_init_flag = 1;
    return 0;
}

int sceSdQuit(void)
{
    int res;

    _sd_block_stop(0);
    _sd_block_stop(1);

    if (g_sd_evf[0] > 0)
        DeleteEventFlag(g_sd_evf[0]);
    if (g_sd_evf[1] > 0)
        DeleteEventFlag(g_sd_evf[1]);

    DisableIntr(INUM_DMA_7, &res);
    DisableIntr(INUM_DMA_4, &res);
    DisableIntr(INUM_SPU, &res);
    ReleaseIntrHandler(INUM_DMA_7);
    ReleaseIntrHandler(INUM_DMA_4);
    ReleaseIntrHandler(INUM_SPU);

    return 0;
}
