#include "iop/pdi1394.h"

MODULE_ID("PDI1394", 0x0101);

extern struct export_table _exp_pdi1394;

static Pdi1394 s_ctx;
static u_char s_master_buf[8];
static u_char s_slave_buf[128];
static u_char s_reply_buf[PDI1394_MAX_NODES][PDI1394_FRAME_SIZE];

static const struct SemaParam s_mutex_param = { 0, 0, 1, 1 };

void pdi1394_event_thread(void *arg);
void pdi1394_rx_thread(void *arg);
void pdi1394_master_rpc_thread(void *arg);
void pdi1394_slave_rpc_thread(void *arg);
void *pdi1394_slave_rpc_handler(u_int fno, void *data, int size);
void *pdi1394_master_rpc_handler(u_int fno, void *data, int size);
void pdi1394_ee_thread(void *arg);
void pdi1394_main_thread(void *arg);
void pdi1394_loop(Pdi1394 *ctx);
int pdi1394_broadcast(Pdi1394 *ctx, void *data, int size, u_int header);
int pdi1394_read_ind(u_int addrHi, u_int addrLo, void *data, void *pb);
int pdi1394_write_ind(u_int addrHi, u_int addrLo, void *data, void *pb);
int pdi1394_create_thread(void (*entry)(void *), void *arg, int priority);
void pdi1394_ring_push(Pdi1394Node *node, void *data, int size);
void pdi1394_ring_push_with_hdr(Pdi1394Node *node, void *data, int size,
                                u_int hdr);
int pdi1394_ring_pop(Pdi1394Node *node, void *data, int size, u_int *hdr_out);
void pdi1394_reset_all_rings(Pdi1394 *ctx);

int start(int argc, char *argv[]) {
    Pdi1394 *ctx = &s_ctx;

    if (RegisterLibraryEntries(&_exp_pdi1394) != 0) {
        return NO_RESIDENT_END;
    }

    ctx->magic = PDI1394_MAGIC;
    ctx->bus_sema = CreateSema((struct SemaParam *)&s_mutex_param);
    ctx->tx_sema = CreateSema((struct SemaParam *)&s_mutex_param);
    ctx->queue_sema = CreateSema((struct SemaParam *)&s_mutex_param);
    ctx->unused_sema = CreateSema((struct SemaParam *)&s_mutex_param);

    pdi1394_ring_init();

    ctx->main_tid = pdi1394_create_thread(pdi1394_main_thread, ctx, 29);
    pdi1394_create_thread(pdi1394_master_rpc_thread, ctx, 29);
    pdi1394_create_thread(pdi1394_slave_rpc_thread, ctx, 29);
    ctx->rx_tid = pdi1394_create_thread(pdi1394_rx_thread, ctx, 28);

    return RESIDENT_END;
}

void pdi1394_event_thread(void *arg) {
    Pdi1394 *ctx = &s_ctx;
    int tid = GetThreadId();
    int ev;

    ev = ctx->ev = sce1394EvAlloc();

    for (;;) {
        if (sce1394EvPoll(ev, SCE1394_EV_BUS_RESET) == SCE1394_EV_BUS_RESET) {
            ChangeThreadPriority(GetThreadId(), 9);
            pdi1394_reset_all_rings(ctx);
            pdi1394_ee_event_post(ctx, PDI1394_EE_CMD_SNAPSHOT);
            ChangeThreadPriority(tid, 28);
        }
        WaitVblank();
    }
}

void pdi1394_rx_thread(void *arg) {
    Pdi1394 *ctx = (Pdi1394 *)arg;
    Pdi1394Event *ev;
    Pdi1394Node *node;
    Pdi1394Packet *pkt;

    for (;;) {
        SleepThread();
        WaitSema(ctx->queue_sema);
        while ((ev = STAILQ_FIRST(&ctx->rx_queue)) != NULL) {
            SignalSema(ctx->queue_sema);
            node = pdi1394_node_find_id(ctx, ev->node);
            if (!node) {
                sce1394SbReset(0);
            } else {
                pkt = &ev->pkt;
                switch (pkt->header >> 30) {
                case 0:
                    pdi1394_ee_event_post_packet(ctx, pkt, node->id);
                    break;
                case 1:
                    pdi1394_ee_event_post(ctx, PDI1394_EE_CMD_EVENT);
                    break;
                case 2:
                    pdi1394_ring_push(node, pkt, PDI1394_PACKET_SIZE);
                    break;
                }
            }
            WaitSema(ctx->queue_sema);
            STAILQ_REMOVE_HEAD(&ctx->rx_queue, ev, link);
            pdi1394_rx_event_free(ctx, ev);
        }
        SignalSema(ctx->queue_sema);
    }
}

void pdi1394_master_rpc_thread(void *arg) {
    Pdi1394 *ctx = (Pdi1394 *)arg;

    sceSifSetRpcQueue(&ctx->master_qd, GetThreadId());
    sceSifRegisterRpc(&ctx->master_sd, PDI1394_RPC_MASTER,
                      pdi1394_master_rpc_handler, s_master_buf, NULL, NULL,
                      &ctx->master_qd);
    sceSifRpcLoop(&ctx->master_qd);
}

void pdi1394_slave_rpc_thread(void *arg) {
    Pdi1394 *ctx = (Pdi1394 *)arg;

    sceSifSetRpcQueue(&ctx->slave_qd, GetThreadId());
    sceSifRegisterRpc(&ctx->slave_sd, PDI1394_RPC_SLAVE,
                      pdi1394_slave_rpc_handler, s_slave_buf, NULL, NULL,
                      &ctx->slave_qd);
    sceSifRpcLoop(&ctx->slave_qd);
}

void *pdi1394_slave_rpc_handler(u_int fno, void *data, int size) {
    Pdi1394 *ctx = &s_ctx;
    u_int op = fno >> 30;
    u_int mode = (fno >> 27) & 7;
    u_int seq = fno & PDI1394_SEQ_MASK;
    Pdi1394Node *node;
    int resync;
    u_int got_seq;

    memset(s_reply_buf, 0, sizeof(s_reply_buf));

    if (op == 2) {
        Pdi1394Packet *pkt = &ctx->tx_pkt;
        switch (mode) {
        case 0:
            ctx->session_node_count = ctx->bus_node_count;
            ctx->active = 1;
            break;
        case 3:
            ctx->seq = seq;
            break;
        default:
            resync = 0;
            {
                u_int prev_seq = seq - 1;
                for (node = TAILQ_FIRST(&ctx->nodes); node != NULL;
                     node = TAILQ_NEXT(node, link)) {
                    u_char *dst = s_reply_buf[node->id];
                    if (node->member) {
                        u_int got;
                        do {
                            int err = pdi1394_ring_pop(node, dst,
                                                       PDI1394_FRAME_SIZE,
                                                       &got_seq);
                            got = got_seq & PDI1394_SEQ_MASK;
                            if (err) {
                                *(u_int *)s_reply_buf = PDI1394_ERR_MAGIC;
                                return s_reply_buf;
                            }
                            if ((int)prev_seq < (int)got) {
                                pdi1394_ring_push_with_hdr(node, dst,
                                                           PDI1394_FRAME_SIZE,
                                                           got_seq);
                                resync = 1;
                                break;
                            }
                        } while (got != prev_seq);
                    }
                }
            }
            if (resync) {
                *(u_int *)s_reply_buf = PDI1394_MAGIC;
                return s_reply_buf;
            }
            break;
        }

        WaitSema(ctx->tx_sema);
        ctx->tx_size = size;
        pkt->header = fno;
        memcpy(pkt->body, data, size);
        SignalSema(ctx->tx_sema);
        WakeupThread(ctx->main_tid);
    }

    ctx->seq = seq;
    return s_reply_buf;
}

void *pdi1394_master_rpc_handler(u_int fno, void *data, int size) {
    Pdi1394 *ctx = &s_ctx;
    int op = fno >> 30;
    u_int node_slot = (fno >> 27) & 7;
    Pdi1394Node *node;

    switch (op) {
    case 0:
        pdi1394_broadcast(ctx, s_master_buf, 8, 0);
        break;
    case 1:
        pdi1394_broadcast(ctx, s_master_buf, 8, 0x40000000);
        sce1394SbReset(0);
        break;
    case 3:
        if (ctx->active) {
            ctx->active = 0;
            pdi1394_history_clear_members();
            pdi1394_reset_all_rings(ctx);
            for (node = TAILQ_FIRST(&ctx->nodes); node != NULL;
                 node = TAILQ_NEXT(node, link)) {
                node->member = 0;
            }
        }
        pdi1394_node_set_member(ctx, node_slot);
        break;
    }

    return NULL;
}

void pdi1394_ee_thread(void *arg) {
    Pdi1394 *ctx = (Pdi1394 *)arg;
    sceSifClientData *cd = &ctx->ee_cd;
    Pdi1394Event *ev;
    Pdi1394Node *node;
    Pdi1394Snapshot snap;

    pdi1394_create_thread(pdi1394_event_thread, ctx, 28);

    for (;;) {
        SleepThread();
        WaitSema(ctx->queue_sema);
        while ((ev = STAILQ_FIRST(&ctx->ee_queue)) != NULL) {
            SignalSema(ctx->queue_sema);
            switch (ev->cmd) {
            case PDI1394_EE_CMD_EVENT:
                sceSifCallRpc(cd, ev->cmd, 0, NULL, 0, NULL, 0, NULL, NULL);
                break;
            case PDI1394_EE_CMD_ERROR:
                sceSifCallRpc(cd, ev->cmd, 0, NULL, 0, NULL, 0, NULL, NULL);
                break;
            case PDI1394_EE_CMD_SNAPSHOT:
                while (pdi1394_node_scan(ctx, sce1394SbGenNumber())) {
                }
                pdi1394_reset_all_rings(ctx);
                memset(&snap, 0, sizeof(snap));
                snap.node_count = ctx->pdi_node_count;
                snap.node_mask = ctx->node_mask;
                snap.ready = pdi1394_history_all_members_present();
                for (node = TAILQ_FIRST(&ctx->nodes); node != NULL;
                     node = TAILQ_NEXT(node, link)) {
                    memcpy(&snap.eui64[node->id], &node->eui64,
                           sizeof(Pdi1394Eui64));
                }
                sceSifCallRpc(cd, ev->cmd, 0, &snap, sizeof(snap), NULL, 0,
                              NULL, NULL);
                break;
            case PDI1394_EE_CMD_PACKET:
                *(int *)&ev->pkt = ev->node;
                sceSifCallRpc(cd, ev->cmd, 0, &ev->pkt, 12, NULL, 0, NULL,
                              NULL);
                break;
            }
            WaitSema(ctx->queue_sema);
            STAILQ_REMOVE_HEAD(&ctx->ee_queue, ev, link);
            pdi1394_ee_event_free(ctx, ev);
        }
        SignalSema(ctx->queue_sema);
    }
}

void pdi1394_main_thread(void *arg) {
    Pdi1394 *ctx = (Pdi1394 *)arg;

    do {
        sceSifBindRpc(&ctx->ee_cd, PDI1394_RPC_EE, 0);
        DelayThread(1000);
    } while (ctx->ee_cd.serve == NULL);

    TAILQ_INIT(&ctx->nodes);
    STAILQ_INIT(&ctx->ee_queue);
    STAILQ_INIT(&ctx->rx_queue);

    if (pdi1394_ilink_err(sce1394Initialize(0))) {
        return;
    }

    sce1394ConfGet(2);
    sce1394ConfGet(1);

    if (pdi1394_ilink_err(sce1394ConfSet(SCE1394_CONF_MAX_SEND_SIZE, 512))) {
        return;
    }
    if (pdi1394_ilink_err(sce1394ConfSet(SCE1394_CONF_MAX_RECV_SIZE, 512))) {
        return;
    }
    if (pdi1394_ilink_err(sce1394SbEnable())) {
        return;
    }
    if (pdi1394_unit_add()) {
        return;
    }

    ctx->ee_tid = pdi1394_create_thread(pdi1394_ee_thread, ctx, 28);
    pdi1394_loop(ctx);
}

void pdi1394_loop(Pdi1394 *ctx) {
    Pdi1394Eui64 eui;
    Pdi1394Packet *pkt = &ctx->tx_pkt;
    int sema = ctx->tx_sema;
    int gen;
    int my_id;

    do {
        sce1394SbEui64(&eui);
    } while (!pdi1394_eui64_valid(&eui));

    pdi1394_node_init(ctx, &eui);

    do {
        gen = sce1394SbGenNumber();
        my_id = sce1394SbNodeId();
        pdi1394_node_update(ctx, ctx->local_node, my_id, gen);
    } while (pdi1394_node_scan(ctx, gen));

    sce1394TrDataInd(0, 0x00010000, 0x4000, NULL, pdi1394_write_ind, NULL,
                     NULL, NULL, NULL);

    for (;;) {
        SleepThread();
        WaitSema(sema);
        pdi1394_broadcast(ctx, pkt->body, ctx->tx_size, pkt->header);
        SignalSema(sema);
    }
}

int pdi1394_broadcast(Pdi1394 *ctx, void *data, int size, u_int header) {
    Pdi1394Node *local = ctx->local_node;
    Pdi1394Node *node;
    u_int pkt[32];
    int gen;
    int err;
    int is_frame;
    int my_id;

    WaitSema(ctx->bus_sema);

    do {
        gen = sce1394SbGenNumber();
        err = pdi1394_ilink_err(gen);
    } while (err != 0);

    if (local->gen != gen) {
        pdi1394_ee_event_post(ctx, PDI1394_EE_CMD_SNAPSHOT);
        err = 1;
    } else {
        pkt[0] = header;
        memcpy(&pkt[1], data, size);
        is_frame = ((header >> 30) == 2);
        if (is_frame) {
            pdi1394_ring_push(local, pkt, PDI1394_PACKET_SIZE);
        }

        my_id = local->node_id;
        for (node = TAILQ_FIRST(&ctx->nodes); node != NULL;
             node = TAILQ_NEXT(node, link)) {
            if (node->node_id == my_id) {
                continue;
            }
            if (is_frame && !node->member) {
                continue;
            }
            switch (pdi1394_node_write(
                node, pkt, PDI1394_PACKET_SIZE,
                (((my_id & 0x3f) << 10) + ((node->node_id & 0x3f) << 7)) +
                    0x00010000)) {
            case SCE1394_ERR_TIMEOUT:
                pdi1394_ee_event_post(ctx, PDI1394_EE_CMD_ERROR);
                err = 1;
                break;
            case SCE1394_ERR_BUS_RESET:
                pdi1394_ee_event_post(ctx, PDI1394_EE_CMD_SNAPSHOT);
                err = 1;
                break;
            case 0:
                err = 0;
                break;
            }
        }
    }

    SignalSema(ctx->bus_sema);
    ctx->last_tx_result = err;
    return err;
}

int pdi1394_read_ind(u_int addrHi, u_int addrLo, void *data, void *pb) {
    return 0;
}

int pdi1394_write_ind(u_int addrHi, u_int addrLo, void *data, void *pb) {
    pdi1394_rx_event_post(&s_ctx, (Pdi1394Packet *)data,
                          sce1394PbGet(pb, SCE1394_PB_SOURCE_ID));
    return 0;
}

int pdi1394_create_thread(void (*entry)(void *), void *arg, int priority) {
    struct ThreadParam param;
    int tid;

    param.attr = TH_C;
    param.entry = entry;
    param.initPriority = priority;
    param.stackSize = 2048;
    param.option = 0;
    tid = CreateThread(&param);
    StartThread(tid, arg);
    return tid;
}

void pdi1394_ring_push(Pdi1394Node *node, void *data, int size) {
    Pdi1394RingBuf *ring = node->ring;
    void *slot;

    if ((*(u_int *)data & PDI1394_SEQ_MASK) < s_ctx.seq) {
        return;
    }
    if (pdi1394_ring_begin_write(ring, &slot) == 0) {
        memcpy(slot, data, size);
        pdi1394_ring_end_write(ring);
    }
}

void pdi1394_ring_push_with_hdr(Pdi1394Node *node, void *data, int size,
                                u_int hdr) {
    Pdi1394RingBuf *ring = node->ring;
    u_int *slot;

    if (pdi1394_ring_begin_write(ring, (void **)&slot) == 0) {
        *slot++ = hdr;
        memcpy(slot, data, size);
        pdi1394_ring_end_write(ring);
    }
}

int pdi1394_ring_pop(Pdi1394Node *node, void *data, int size, u_int *hdr_out) {
    Pdi1394RingBuf *ring = node->ring;
    void *slot;

    if (pdi1394_ring_begin_read(ring, &slot) != 0) {
        return 1;
    }
    memcpy(data, (u_char *)slot + 4, size);
    *hdr_out = *(u_int *)slot & PDI1394_SEQ_MASK;
    pdi1394_ring_end_read(ring);
    return 0;
}

void pdi1394_reset_all_rings(Pdi1394 *ctx) {
    Pdi1394Node *node;

    ctx->seq = 0;
    for (node = TAILQ_FIRST(&ctx->nodes); node != NULL;
         node = TAILQ_NEXT(node, link)) {
        pdi1394_ring_reset(node->ring, pdi1394_history_all_members_present());
    }
}
