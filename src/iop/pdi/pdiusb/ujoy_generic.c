#include "pdi/pdiusb/pdiusb_internal.h"

static void generic_init(struct ujoy_device *dev, void *desc, int len);
static void generic_parse_input(struct ujoy_device *dev, u_char *buf);
static void generic_send_force(struct ujoy_device *dev, void *buf);

struct ujoy_ops ujoy_generic_ops = {
    generic_init,
    generic_parse_input,
    generic_send_force,
    0
};

static void generic_init(struct ujoy_device *dev, void *desc, int len) {
    char name[16];
    int i;

    ujoy_locate_item(dev, desc, len, HUG_X, &dev->fields->axes[0], "X");
    ujoy_locate_item(dev, desc, len, HUG_Y, &dev->fields->axes[1], "Y");
    ujoy_locate_item(dev, desc, len, HUG_Z, &dev->fields->axes[2], "Z");
    ujoy_locate_item(dev, desc, len, HUG_RX, &dev->fields->axes[3], "Rx");
    ujoy_locate_item(dev, desc, len, HUG_RY, &dev->fields->axes[4], "Ry");
    ujoy_locate_item(dev, desc, len, HUG_RZ, &dev->fields->axes[5], "Rz");
    ujoy_locate_item(dev, desc, len, HUG_SLIDER, &dev->fields->sliders[0], "Slider(0)");
    ujoy_locate_item(dev, desc, len, HUG_HAT_SWITCH, &dev->fields->pov[0], "POV(0)");

    for (i = 1; i <= 16; i++) {
        sprintf(name, "Button(%d)", i - 1);
        ujoy_locate_item(dev, desc, len, HID_USAGE2(HUP_BUTTON, i),
                         &dev->fields->buttons[i - 1], name);
    }

    dev->button_count = 0;
    for (i = 0; i < 16; i++) {
        if (dev->fields->buttons[i].present)
            dev->button_count++;
    }
}

static void generic_parse_input(struct ujoy_device *dev, u_char *buf) {
    int i;

    if (dev->fields->axes[0].present)
        dev->report->axes[0] = hid_get_data(buf, &dev->fields->axes[0].loc);
    if (dev->fields->axes[1].present)
        dev->report->axes[1] = hid_get_data(buf, &dev->fields->axes[1].loc);
    if (dev->fields->axes[2].present)
        dev->report->axes[2] = hid_get_data(buf, &dev->fields->axes[2].loc);
    if (dev->fields->axes[3].present)
        dev->report->axes[3] = hid_get_data(buf, &dev->fields->axes[3].loc);
    if (dev->fields->axes[4].present)
        dev->report->axes[4] = hid_get_data(buf, &dev->fields->axes[4].loc);
    if (dev->fields->axes[5].present)
        dev->report->axes[5] = hid_get_data(buf, &dev->fields->axes[5].loc);
    if (dev->fields->axes[3].present)
        dev->report->axes[3] = hid_get_data(buf, &dev->fields->axes[3].loc);
    if (dev->fields->axes[4].present)
        dev->report->axes[4] = hid_get_data(buf, &dev->fields->axes[4].loc);
    if (dev->fields->sliders[0].present)
        dev->report->pedals[0] = hid_get_data(buf, &dev->fields->sliders[0].loc);
    if (dev->fields->sliders[1].present)
        dev->report->pedals[1] = hid_get_data(buf, &dev->fields->sliders[1].loc);
    if (dev->fields->pov[0].present)
        dev->report->hat[0] = hid_get_data(buf, &dev->fields->pov[0].loc);
    if (dev->fields->pov[1].present)
        dev->report->hat[1] = hid_get_data(buf, &dev->fields->pov[1].loc);
    if (dev->fields->pov[2].present)
        dev->report->hat[2] = hid_get_data(buf, &dev->fields->pov[2].loc);
    if (dev->fields->pov[3].present)
        dev->report->hat[3] = hid_get_data(buf, &dev->fields->pov[3].loc);

    for (i = 0; i < 16; i++) {
        if (dev->fields->buttons[i].present) {
            dev->report->buttons[i] =
                hid_get_data(buf, &dev->fields->buttons[i].loc) ? 0x80 : 0;
        }
    }
}

static void generic_send_force(struct ujoy_device *dev, void *buf) {
    (void)dev;
    (void)buf;
}
