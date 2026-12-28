#include "iop/pdi1394.h"

static u_char s_ring_mem[PDI1394_MAX_NODES][PDI1394_PACKET_SIZE * 3];
static Pdi1394RingBuf s_rings[PDI1394_MAX_NODES];

static const struct SemaParam s_write_sema_param = { 0, 0, 3, 3 };
static const struct SemaParam s_read_sema_param = { 0, 0, 0, 3 };
static const struct SemaParam s_mutex_sema_param = { 0, 0, 1, 1 };

void pdi1394_ring_init(void) {
    int i;

    for (i = 0; i < PDI1394_MAX_NODES; i++) {
        s_rings[i].id = -1;
    }
}

Pdi1394RingBuf *pdi1394_ring_alloc(int idx) {
    u_char *mem = s_ring_mem[idx];
    Pdi1394RingBuf *ring = &s_rings[idx];

    ring->buf_size = PDI1394_PACKET_SIZE * 3;
    ring->id = idx;
    ring->buf = mem;
    memset(mem, 0, ring->buf_size);
    ring->item_size = PDI1394_PACKET_SIZE;
    ring->capacity = 3;
    ring->count = 0;
    ring->write_idx = 0;
    pdi1394_ring_create_semas(ring);
    return ring;
}

void pdi1394_ring_free(Pdi1394RingBuf *ring) {
    ring->id = -1;
    pdi1394_ring_delete_semas(ring);
}

void pdi1394_ring_reset(Pdi1394RingBuf *ring, int unused) {
    pdi1394_ring_delete_semas(ring);
    DelayThread(100);
    pdi1394_ring_create_semas(ring);
    ring->count = 0;
    ring->write_idx = 0;
}

int pdi1394_ring_status(Pdi1394RingBuf *ring, int *status) {
    int st = 0;

    if (WaitSema(ring->mutex_sema) != 0) {
        return -1;
    }
    if (ring->count == ring->capacity) {
        st = 2;
    } else if (ring->count == 0) {
        st = 1;
    }
    SignalSema(ring->mutex_sema);
    *status = st;
    return 0;
}

int pdi1394_ring_begin_write(Pdi1394RingBuf *ring, void **out) {
    int status;

    do {
        if (WaitSema(ring->write_sema) != 0) {
            return -1;
        }
        if (pdi1394_ring_status(ring, &status) != 0) {
            return -1;
        }
    } while (status == 2);

    if (WaitSema(ring->mutex_sema) != 0) {
        return -1;
    }
    *out = (u_char *)ring->buf + ring->write_idx * ring->item_size;
    SignalSema(ring->mutex_sema);
    return 0;
}

int pdi1394_ring_end_write(Pdi1394RingBuf *ring) {
    if (WaitSema(ring->mutex_sema) != 0) {
        return -1;
    }
    ring->write_idx = (ring->write_idx + 1) % ring->capacity;
    ring->count++;
    SignalSema(ring->mutex_sema);
    SignalSema(ring->read_sema);
    return 0;
}

int pdi1394_ring_begin_read(Pdi1394RingBuf *ring, void **out) {
    int status;

    do {
        if (WaitSema(ring->read_sema) != 0) {
            return -1;
        }
        if (pdi1394_ring_status(ring, &status) != 0) {
            return -1;
        }
    } while (status == 1);

    if (WaitSema(ring->mutex_sema) != 0) {
        return -1;
    }
    *out = (u_char *)ring->buf +
           ((ring->write_idx - ring->count + ring->capacity) % ring->capacity) *
               ring->item_size;
    SignalSema(ring->mutex_sema);
    return 0;
}

int pdi1394_ring_end_read(Pdi1394RingBuf *ring) {
    if (WaitSema(ring->mutex_sema) != 0) {
        return -1;
    }
    if (ring->count > 0) {
        ring->count--;
    }
    SignalSema(ring->mutex_sema);
    SignalSema(ring->write_sema);
    return 0;
}

void pdi1394_ring_create_semas(Pdi1394RingBuf *ring) {
    ring->write_sema = CreateSema((struct SemaParam *)&s_write_sema_param);
    ring->read_sema = CreateSema((struct SemaParam *)&s_read_sema_param);
    ring->mutex_sema = CreateSema((struct SemaParam *)&s_mutex_sema_param);
}

void pdi1394_ring_delete_semas(Pdi1394RingBuf *ring) {
    DeleteSema(ring->write_sema);
    DeleteSema(ring->read_sema);
    DeleteSema(ring->mutex_sema);
}
