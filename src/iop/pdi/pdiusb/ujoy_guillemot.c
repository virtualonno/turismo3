#include "pdi/pdiusb/pdiusb_internal.h"

static void guillemot_init(struct ujoy_device *dev, void *desc, int len);
static void guillemot_parse_input(struct ujoy_device *dev, u_char *buf);
static void guillemot_out_cb(int result, int count, void *arg);
static void guillemot_send_force(struct ujoy_device *dev, void *buf);

struct ujoy_ops ujoy_guillemot_ops = {
    guillemot_init,
    guillemot_parse_input,
    guillemot_send_force,
    0
};

static char guillemot_ff_pkt[16] __attribute__((aligned(16)));

static void guillemot_init(struct ujoy_device *dev, void *desc, int len) {
    (void)dev;
    (void)desc;
    (void)len;
}

static void guillemot_parse_input(struct ujoy_device *dev, u_char *buf) {
    struct ujoy_input_report *rep = dev->report;
    int i;

    switch (buf[0]) {
    case 3:
        rep->axes[0] = (short)(buf[1] | (buf[2] << 8)) / 4 + 512;
        rep->pedals[0] = buf[3];
        rep->pedals[1] = buf[4];
        for (i = 0; i < 8; i++) {
            rep->buttons[i] = ((buf[6] >> i) & 1) ? 0x80 : 0;
        }
        for (i = 0; i < 2; i++) {
            rep->buttons[8 + i] = ((buf[7] >> i) & 1) ? 0x80 : 0;
        }
        rep->hat[0] = buf[7] >> 4;
        break;
    case 2:
        rep->status = buf[1];
        dev->ff_ready = buf[1] & 4;
        break;
    }
}

static void guillemot_out_cb(int result, int count, void *arg) {
    struct ujoy_device *dev = (struct ujoy_device *)arg;

    (void)count;

    if (result != 0)
        pdiusb_notify_ee(PDIUSB_EVENT_ERROR, &dev->base);
    WakeupThread(dev->ff_thid);
}

static void guillemot_send_force(struct ujoy_device *dev, void *buf) {
    int len;

    dev->ff_thid = GetThreadId();
    if (!dev->ff_ready) {
        guillemot_ff_pkt[0] = 0x42;
        guillemot_ff_pkt[1] = 0x05;
        len = 2;
    } else {
        char base = (char)0x80;
        guillemot_ff_pkt[0] = (char)0x81;
        len = 3;
        guillemot_ff_pkt[1] = base - ((u_char *)buf)[4];
        guillemot_ff_pkt[2] = 0;
    }

    if (sceUsbdTransferPipe(dev->out_pipe->pipe_id, guillemot_ff_pkt, len, NULL,
                            guillemot_out_cb, dev) != 0) {
        pdiusb_notify_ee(PDIUSB_EVENT_ERROR, &dev->base);
    } else {
        SleepThread();
    }
}
