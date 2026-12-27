/* PlayStation 2 EE kernel library (libkernl:tty). */
#include <eekernel.h>
#include <deci2.h>

extern void kprintf(const char *, ...);

struct TtyRing {
    int capacity;
    volatile int count;
    char *head, *tail;
    char data[256];
};

struct TtyState {
    volatile int socket;
    volatile int wlen;
    volatile int rlen;
    volatile int busy;
    char *write;
    char *read;
    struct TtyRing *ring;
};

static struct TtyRing q;
static struct TtyState tinfo;
static char wbuf[320] __attribute__((aligned(64)));
static char rbuf[320] __attribute__((aligned(64)));

static struct TtyRing *tty_ring_init(int capacity)
{
    struct TtyRing *ring = &q;

    ring->capacity = capacity;
    ring->count = 0;
    ring->head = ring->tail = ring->data;
    return ring;
}

static void tty_ring_put(struct TtyRing *ring)
{
    ring->count++;
    if (++ring->tail == ring->data + ring->capacity)
        ring->tail = ring->data;
}

static void tty_ring_get(struct TtyRing *ring)
{
    ring->count--;
    if (++ring->head == ring->data + ring->capacity)
        ring->head = ring->data;
}

static void tty_handler(int event, int count, void *opt)
{
    struct TtyState *ti = (struct TtyState *)opt;
    int sent;
    u_short *header;

    switch (event) {
    case 1:
    case 2:
        if (count) {
            if (ti->rlen + count > 320U)
                kprintf("TTY: packet size larger than expect\n");
            count = sceDeci2ExRecv(ti->socket, &ti->read[ti->rlen], count);
            if (count < 0)
                kprintf("TTY: receive error");
            ti->rlen += count;
        } else {
            header = (u_short *)ti->read;
            for (count = 12; count < *header; count++) {
                *ti->ring->tail = ti->read[count];
                tty_ring_put(ti->ring);
            }
            ti->rlen = 0;
        }
        break;
    case 3:
        sent = sceDeci2ExSend(ti->socket, ti->write, ti->wlen);
        if (sent < 0) {
            kprintf("TTY: send err %d\n", sent);
            ti->busy = 0;
        } else {
            ti->write += sent;
            ti->wlen -= sent;
        }
        break;
    case 4:
        if (ti->wlen)
            kprintf("TTY: err ti->wlen=%08x\n", ti->wlen);
        ti->busy = 0;
        break;
    }
}

int sceTtyWrite(const char *src, int len)
{
    char *packet, *dst;
    int consumed = 0;
    int size = 0;

    if (tinfo.busy)
        return -1;
    DI();
    tinfo.busy = 1;
    tinfo.write = (char *)((u_int)wbuf | 0x20000000);
    packet = tinfo.write;
    dst = packet + 12;
    while (len--) {
        if (*src == '\n') {
            *dst++ = '\r';
            if (++size >= 256)
                break;
        }
        *dst++ = *src++;
        consumed++;
        if (++size >= 256)
            break;
    }
    tinfo.wlen = size + 12;
    *(u_short *)packet = tinfo.wlen;
    if (sceDeci2ReqSend(tinfo.socket, packet[7]) < 0) {
        tinfo.busy = 0;
        EI();
        return -1;
    }
    while (tinfo.busy)
        sceDeci2Poll(tinfo.socket);
    EI();
    return consumed;
}

int sceTtyRead(char *dst, int length)
{
    int i;

    for (i = 0; i < length; ++i) {
        while (!tinfo.ring->count)
            ;
        dst[i] = *tinfo.ring->head;
        tty_ring_get(tinfo.ring);
        if (dst[i] == '\n' || dst[i] == '\r')
            return i + 1;
    }
    return i;
}

int sceTtyInit(void)
{
    struct TtyHeader {
        u_short length, reserved, protocol;
        char source, dest;
        u_int flags;
    } *header;

    FlushCache(0);
    tinfo.socket = sceDeci2Open(0x210, &tinfo, tty_handler);
    if (tinfo.socket < 0)
        return 0;
    tinfo.busy = 0;
    tinfo.wlen = 0;
    tinfo.rlen = 0;
    tinfo.read = (char *)((u_int)rbuf | 0x20000000);
    tinfo.write = (char *)((u_int)wbuf | 0x20000000);
    header = (struct TtyHeader *)tinfo.write;
    header->protocol = 0x210;
    header->source = 'E';
    header->dest = 'H';
    header->reserved = 0;
    header->flags = 0;
    tinfo.ring = tty_ring_init(256);
    return 1;
}
