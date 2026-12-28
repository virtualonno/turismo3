#include "pdi/pdiusb/pdiusb_internal.h"

static void gtforce_init(struct ujoy_device *dev, void *desc, int len);
static void gtforce_parse_input(struct ujoy_device *dev, u_char *buf);

struct ujoy_ops ujoy_gtforce_ops = {
    gtforce_init,
    gtforce_parse_input,
    lgff_send_force,
    16
};

static void gtforce_init(struct ujoy_device *dev, void *desc, int len) {
    (void)dev;
    (void)desc;
    (void)len;
}

static void gtforce_parse_input(struct ujoy_device *dev, u_char *buf) {
    struct ujoy_input_report *rep = dev->report;
    u_char *btn;
    int i = 0;

    rep->axes[0] = buf[0] | ((buf[1] & 0x03) << 8);
    rep->axes[1] = buf[3];
    rep->pedals[0] = buf[5];
    rep->pedals[1] = buf[6];
    btn = rep->buttons;
    for (; i < 6; i++) {
        btn[i] = (buf[1] & (4 << i)) ? 0x80 : 0;
        btn[i + 6] = ((buf[2] >> i) & 1) ? 0x80 : 0;
    }
    rep->hat[0] = buf[4] & 0x0f;
}
