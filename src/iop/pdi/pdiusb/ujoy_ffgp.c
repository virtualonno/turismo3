#include "pdi/pdiusb/pdiusb_internal.h"

static void ffgp_init(struct ujoy_device *dev, void *desc, int len);
static void ffgp_parse_input(struct ujoy_device *dev, u_char *buf);
static void lgff_out_cb(int result, int count, void *arg);

struct ujoy_ops ujoy_ffgp_ops = {
    ffgp_init,
    ffgp_parse_input,
    lgff_send_force,
    16
};

static void ffgp_init(struct ujoy_device *dev, void *desc, int len) {
    (void)dev;
    (void)desc;
    (void)len;
}

static void ffgp_parse_input(struct ujoy_device *dev, u_char *buf) {
    int i;

    dev->report->axes[0] = buf[0] | ((buf[1] & 0x03) << 8);
    dev->report->axes[1] = buf[3];
    dev->report->pedals[0] = buf[4];
    dev->report->pedals[1] = buf[5];
    for (i = 0; i < 6; i++) {
        dev->report->buttons[i] = (buf[1] & (4 << i)) ? 0x80 : 0;
    }
    dev->report->status = buf[2] | (buf[6] << 8);
}

static void lgff_out_cb(int result, int count, void *arg) {
    struct ujoy_device *dev = (struct ujoy_device *)arg;

    (void)count;

    if (result != 0)
        pdiusb_notify_ee(PDIUSB_EVENT_ERROR, &dev->base);
    WakeupThread(dev->ff_thid);
}

void lgff_send_force(struct ujoy_device *dev, void *buf) {
    dev->ff_thid = GetThreadId();
    if (sceUsbdTransferPipe(dev->out_pipe->pipe_id, buf, 7, NULL,
                            lgff_out_cb, dev) != 0) {
        pdiusb_notify_ee(PDIUSB_EVENT_ERROR, &dev->base);
    } else {
        SleepThread();
    }
}
