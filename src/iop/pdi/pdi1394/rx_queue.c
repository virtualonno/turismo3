#include "iop/pdi1394.h"

static Pdi1394Event s_rx_events[24];

Pdi1394Event *pdi1394_rx_event_alloc(Pdi1394 *ctx) {
    int i;

    WaitSema(ctx->queue_sema);
    for (i = 0; i < 24; i++) {
        if (s_rx_events[i].used == 0) {
            s_rx_events[i].used = 1;
            SignalSema(ctx->queue_sema);
            return &s_rx_events[i];
        }
    }
    SignalSema(ctx->queue_sema);
    return NULL;
}

void pdi1394_rx_event_free(Pdi1394 *ctx, Pdi1394Event *ev) {
    ev->used = 0;
}

int pdi1394_rx_event_post(Pdi1394 *ctx, Pdi1394Packet *pkt, int node_id) {
    Pdi1394Event *ev;

    ev = pdi1394_rx_event_alloc(ctx);
    if (ev == NULL) {
        return 1;
    }
    ev->node = node_id;
    ev->pkt = *pkt;
    WaitSema(ctx->queue_sema);
    STAILQ_INSERT_TAIL(&ctx->rx_queue, ev, link);
    SignalSema(ctx->queue_sema);
    WakeupThread(ctx->rx_tid);
    return 0;
}
