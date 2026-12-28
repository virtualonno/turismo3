#ifndef PDI1394_INTERNAL_H
#define PDI1394_INTERNAL_H

#include "iop/types.h"
#include "iop/loadcore.h"
#include "iop/sif.h"
#include "iop/stdio.h"
#include "iop/sysclib.h"
#include "iop/thbase.h"
#include "iop/thsemap.h"
#include "iop/vblank.h"
#include "iop/ilink.h"
#include "iop/queue.h"

#define PDI1394_RPC_EE          0x45574650 /* "PFWE" */
#define PDI1394_RPC_MASTER      0x4d494650 /* "PFIM" */
#define PDI1394_RPC_SLAVE       0x53494650 /* "PFIS" */

#define PDI1394_MAGIC           0xac1dcafe
#define PDI1394_ERR_MAGIC       0xdeadbeaf

#define PDI1394_UNIT_SPEC_ID    0x00494450 /* "PDI" */
#define PDI1394_UNIT_SW_VER     1

#define PDI1394_MAX_NODES       8
#define PDI1394_FRAME_SIZE      124
#define PDI1394_PACKET_SIZE     128
#define PDI1394_SEQ_MASK        0x07ffffff

#define PDI1394_EE_CMD_SNAPSHOT (-1)
#define PDI1394_EE_CMD_EVENT    (-2)
#define PDI1394_EE_CMD_ERROR    (-3)
#define PDI1394_EE_CMD_PACKET   (-4)

static inline int pdi1394_ilink_err(int r) {
    if (r > 0) {
        r = 0;
    }
    return r;
}

typedef struct Pdi1394Eui64 {
    u_char bytes[8];
} Pdi1394Eui64;

struct Pdi1394Packet {
    u_int header __attribute__((packed));
    u_char body[PDI1394_FRAME_SIZE];
} __attribute__((packed));
typedef struct Pdi1394Packet Pdi1394Packet;

typedef struct Pdi1394Event {
    int used;
    int cmd;
    int node;
    Pdi1394Packet pkt;
    STAILQ_ENTRY(Pdi1394Event) link;
} Pdi1394Event;

typedef struct Pdi1394RingBuf {
    void *buf;
    int buf_size;
    int item_size;
    int capacity;
    int id;
    int write_idx;
    int count;
    int write_sema;
    int read_sema;
    int mutex_sema;
} Pdi1394RingBuf;

typedef struct Pdi1394Node {
    int id;
    Pdi1394Eui64 eui64;
    int member;
    int gen;
    int node_id;
    int tr;
    int sema;
    Pdi1394RingBuf *ring;
    TAILQ_ENTRY(Pdi1394Node) link;
} Pdi1394Node;

typedef struct Pdi1394 {
    u_int magic;
    sceSifQueueData master_qd;
    sceSifServeData master_sd;
    sceSifQueueData slave_qd;
    sceSifServeData slave_sd;
    sceSifClientData ee_cd;
    int ev;
    Pdi1394Packet tx_pkt;
    int tx_size;
    int reserved;
    u_int seq;
    int last_tx_result;
    int active;
    int main_tid;
    int ee_tid;
    int tx_sema;
    int bus_sema;
    STAILQ_HEAD(Pdi1394RxQueue, Pdi1394Event) rx_queue;
    int rx_tid;
    int unused_sema;
    STAILQ_HEAD(Pdi1394EeQueue, Pdi1394Event) ee_queue;
    int queue_sema;
    int bus_node_count;
    int pdi_node_count;
    u_int node_mask;
    TAILQ_HEAD(Pdi1394NodeList, Pdi1394Node) nodes;
    Pdi1394Node *local_node;
    int session_node_count;
} Pdi1394;

typedef struct Pdi1394Snapshot {
    Pdi1394Eui64 eui64[PDI1394_MAX_NODES];
    int node_count;
    u_int node_mask;
    int ready;
} Pdi1394Snapshot;

/* ee_event.c */
Pdi1394Event *pdi1394_ee_event_alloc(Pdi1394 *ctx);
void pdi1394_ee_event_free(Pdi1394 *ctx, Pdi1394Event *ev);
int pdi1394_ee_event_post(Pdi1394 *ctx, int cmd);
int pdi1394_ee_event_post_cmd(Pdi1394 *ctx, Pdi1394Packet *pkt, int node);
int pdi1394_ee_event_post_packet(Pdi1394 *ctx, Pdi1394Packet *pkt, int node);

/* ringbuf.c */
void pdi1394_ring_init(void);
Pdi1394RingBuf *pdi1394_ring_alloc(int idx);
void pdi1394_ring_free(Pdi1394RingBuf *ring);
void pdi1394_ring_reset(Pdi1394RingBuf *ring, int unused);
int pdi1394_ring_status(Pdi1394RingBuf *ring, int *status);
int pdi1394_ring_begin_write(Pdi1394RingBuf *ring, void **out);
int pdi1394_ring_end_write(Pdi1394RingBuf *ring);
int pdi1394_ring_begin_read(Pdi1394RingBuf *ring, void **out);
int pdi1394_ring_end_read(Pdi1394RingBuf *ring);
void pdi1394_ring_create_semas(Pdi1394RingBuf *ring);
void pdi1394_ring_delete_semas(Pdi1394RingBuf *ring);

/* node.c */
int pdi1394_unit_add(void);
void pdi1394_node_init(Pdi1394 *ctx, Pdi1394Eui64 *local_eui);
int pdi1394_node_scan(Pdi1394 *ctx, int gen);
Pdi1394Node *pdi1394_node_find_eui64(Pdi1394 *ctx, Pdi1394Eui64 *eui);
void pdi1394_node_set_member(Pdi1394 *ctx, int id);
int pdi1394_eui64_valid(const Pdi1394Eui64 *eui);
int pdi1394_eui64_equal(const Pdi1394Eui64 *a, const Pdi1394Eui64 *b);
int pdi1394_history_all_members_present(void);
void pdi1394_history_register(const Pdi1394Eui64 *eui, int id);
int pdi1394_history_lookup_free_id(const Pdi1394Eui64 *eui);
void pdi1394_history_clear_members(void);
void pdi1394_history_set_member(const Pdi1394Eui64 *eui);
int pdi1394_history_is_member(const Pdi1394Eui64 *eui);
void pdi1394_history_mark_absent(const Pdi1394Eui64 *eui);
Pdi1394Node *pdi1394_node_find_id(Pdi1394 *ctx, int node_id);
Pdi1394Node *pdi1394_node_add(Pdi1394 *ctx, Pdi1394Eui64 *eui);
void pdi1394_node_remove(Pdi1394 *ctx, Pdi1394Node *node);
int pdi1394_node_update(Pdi1394 *ctx, Pdi1394Node *node, int node_id, int gen);
int pdi1394_node_write(Pdi1394Node *node, void *buf, int size, u_int addr_lo);

/* rx_queue.c */
Pdi1394Event *pdi1394_rx_event_alloc(Pdi1394 *ctx);
void pdi1394_rx_event_free(Pdi1394 *ctx, Pdi1394Event *ev);
int pdi1394_rx_event_post(Pdi1394 *ctx, Pdi1394Packet *pkt, int node_id);

#endif /* PDI1394_INTERNAL_H */
