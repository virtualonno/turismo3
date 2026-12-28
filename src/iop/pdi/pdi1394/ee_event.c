#include "iop/pdi1394.h"

static Pdi1394Event s_ee_events[4];

Pdi1394Event *pdi1394_ee_event_alloc(Pdi1394 *ctx) {
    int i;

    WaitSema(ctx->queue_sema);
    for (i = 0; i < 4; i++) {
        if (s_ee_events[i].used == 0) {
            s_ee_events[i].used = 1;
            SignalSema(ctx->queue_sema);
            return &s_ee_events[i];
        }
    }
    SignalSema(ctx->queue_sema);
    return NULL;
}

void pdi1394_ee_event_free(Pdi1394 *ctx, Pdi1394Event *ev) {
    ev->used = 0;
}

int pdi1394_ee_event_post(Pdi1394 *ctx, int cmd) {
    Pdi1394Event *ev;

    ev = pdi1394_ee_event_alloc(ctx);
    if (ev == NULL) {
        return 1;
    }
    ev->cmd = cmd;
    WaitSema(ctx->queue_sema);
    STAILQ_INSERT_TAIL(&ctx->ee_queue, ev, link);
    SignalSema(ctx->queue_sema);
    WakeupThread(ctx->ee_tid);
    return 0;
}

int pdi1394_ee_event_post_cmd(Pdi1394 *ctx, Pdi1394Packet *pkt, int node) {
    Pdi1394Event *ev;

    ev = pdi1394_ee_event_alloc(ctx);
    if (ev == NULL) {
        return 1;
    }
    ev->cmd = PDI1394_EE_CMD_PACKET;
    ev->node = node;
    ev->pkt = *pkt;
    WaitSema(ctx->queue_sema);
    STAILQ_INSERT_TAIL(&ctx->ee_queue, ev, link);
    SignalSema(ctx->queue_sema);
    WakeupThread(ctx->ee_tid);
    return 0;
}

int pdi1394_ee_event_post_packet(Pdi1394 *ctx, Pdi1394Packet *pkt, int node) {
    Pdi1394Event *ev;

    ev = pdi1394_ee_event_alloc(ctx);
    if (ev == NULL) {
        return 1;
    }
    ev->cmd = PDI1394_EE_CMD_PACKET;
    ev->node = node;
    ev->pkt = *pkt;
    WaitSema(ctx->queue_sema);
    STAILQ_INSERT_TAIL(&ctx->ee_queue, ev, link);
    SignalSema(ctx->queue_sema);
    WakeupThread(ctx->ee_tid);
    return 0;
}
