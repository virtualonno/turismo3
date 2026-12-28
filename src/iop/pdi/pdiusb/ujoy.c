#include "pdi/pdiusb/pdiusb_internal.h"

struct ujoy_device_entry {
    u_short vendor;
    u_short product;
    struct ujoy_ops *ops;
};

struct ujoy_quirk_entry {
    u_short vendor;
    u_short product;
    u_int flags;
};

static int ujoy_probe(int dev_id);
static int ujoy_connect(int dev_id);
static void ujoy_attach_cb(int result, int count, void *arg);
static int ujoy_disconnect(int dev_id);
static void ujoy_ready_cb(void *arg);
static void ujoy_in_callback(int result, int count, void *arg);
static int ujoy_alloc_buffers(struct ujoy_device *dev);
static void ujoy_free_buffers(struct ujoy_device *dev);
static int ujoy_check_flags(struct ujoy_device *dev, u_int flags,
                            const char *name);
static void ujoy_init_rpc(void *rpc_buf, struct usb_control *ctrl);
static void *ujoy_rpc_handler(u_int fno, void *data, int size);
static void ujoy_worker_thread(void *arg);
static void ujoy_init_semas(void);

static sceUsbdLddOps ujoy_ldd = {
    NULL,
    NULL,
    "ujoy",
    ujoy_probe,
    ujoy_connect,
    ujoy_disconnect,
    { 0, 0, 0, 0, 0 },
    NULL
};

struct usb_driver_desc ujoy_driver = {
    "ujoy",
    PDIUSB_TYPE_UJOY,
    sizeof(struct ujoy_device),
    sizeof(struct ujoy_rpc_buf),
    ujoy_init_rpc,
    ujoy_rpc_handler,
    ujoy_worker_thread
};

static const struct ujoy_device_entry ujoy_device_table[] = {
    { 0x046d, 0xc293, &ujoy_ffgp_ops },
    { 0x046d, 0xc294, &ujoy_gtforce_ops },
    { 0x046d, 0xc295, &ujoy_ffgp_ops },
    { 0x06f8, 0x0004, &ujoy_guillemot_ops },
    { 0x0000, 0x0000, NULL }
};

static int ujoy_count;
static int ujoy_sema_inited;
static int ujoy_ff_busy;
static struct ujoy_force_report ujoy_ff_report __attribute__((aligned(16)));
static int ujoy_input_sema;
static int ujoy_ff_sema;

int ujoy_is_supported(u_short vendor, u_short product) {
    const struct ujoy_device_entry *p;

    for (p = ujoy_device_table; p->ops != NULL; p++) {
        if (p->vendor == vendor && p->product == product)
            return 1;
    }
    return 0;
}

u_int ujoy_get_quirks(u_short vendor, u_short product) {
    struct ujoy_quirk_entry table[] = {
        { 0x06f8, 0x0004, 1 },
        { 0x0000, 0x0000, 0 }
    };
    struct ujoy_quirk_entry *p;

    for (p = table; p->vendor != 0; p++) {
        if (p->vendor == vendor && p->product == product)
            return p->flags;
    }
    return 0;
}

struct ujoy_ops *ujoy_find_ops(struct ujoy_device *dev) {
    const struct ujoy_device_entry *p;
    u_short vendor = dev->vendor;
    u_short product = dev->product;

    for (p = ujoy_device_table; p->ops != NULL; p++) {
        if (p->vendor == vendor && p->product == product)
            return p->ops;
    }
    return &ujoy_generic_ops;
}

static int ujoy_probe(int dev_id) {
    struct usbdi_device *usb_dev;
    UsbDeviceDescriptor *dd;
    int res;

    usb_dev = usbdi_open_device(dev_id);
    usb_dev->config_desc = usbdi_get_config_desc(usb_dev, 0);
    usb_dev->iface = usbdi_open_iface(usb_dev, 0, 0);
    dd = usb_dev->dev_desc;
    res = ujoy_is_supported(
        dd->idVendor[0] | (dd->idVendor[1] << 8),
        dd->idProduct[0] | (dd->idProduct[1] << 8));
    usbdi_free_iface(usb_dev->iface);
    usbdi_free_device(usb_dev, "../../ujoy.c", 206);
    return res;
}

static int ujoy_connect(int dev_id) {
    struct ujoy_device *dev = NULL;

    if (usbhid_attach(&dev, "ujoy", dev_id, ujoy_attach_cb) != 0) {
        pdiusb_disconnect_device(&dev->base);
        return 1;
    }
    ujoy_count++;
    return 0;
}

static void ujoy_attach_cb(int result, int count, void *arg) {
    struct ujoy_device *dev = (struct ujoy_device *)arg;
    UsbDeviceDescriptor *dd;
    UsbInterfaceDescriptor *id;
    UsbEndpointDescriptor *ep;
    void *desc_buf = NULL;
    int desc_len = 0;
    u_int quirks;
    int i;

    (void)result;
    (void)count;

    ujoy_init_semas();
    dd = dev->base.usb_dev->dev_desc;
    quirks = ujoy_get_quirks(
        dd->idVendor[0] | (dd->idVendor[1] << 8),
        dd->idProduct[0] | (dd->idProduct[1] << 8));

    if (!(quirks & 1)) {
        desc_buf = dev->hid_req.buf;
        desc_len = dev->hid_req.len;
        if (!hid_is_collection(desc_buf, desc_len,
                               HID_USAGE2(HUP_GENERIC_DESKTOP, HUG_JOYSTICK)) &&
            !hid_is_collection(desc_buf, desc_len,
                               HID_USAGE2(HUP_GENERIC_DESKTOP, HUG_GAME_PAD))) {
            usbhid_free_report_desc(desc_buf);
            return;
        }
    }

    if (ujoy_alloc_buffers(dev) != 0) {
        usbhid_free_report_desc(desc_buf);
        return;
    }

    dev->vendor = dd->idVendor[0] | (dd->idVendor[1] << 8);
    dev->product = dd->idProduct[0] | (dd->idProduct[1] << 8);
    dev->ops = ujoy_find_ops(dev);
    dev->ops->init(dev, desc_buf, desc_len);

    if (!(quirks & 1)) {
        dev->in_buf_len = hid_report_size(desc_buf, desc_len, hid_input,
                                          &dev->report_id);
    } else {
        dev->in_buf_len = 256;
    }

    dev->in_buf = (u_char *)pdiusb_malloc(dev->in_buf_len, "ujoy");
    if (dev->in_buf == NULL) {
        ujoy_free_buffers(dev);
        usbhid_free_report_desc(desc_buf);
        return;
    }

    id = dev->base.usb_dev->iface->iface_desc;
    for (i = 0; i < id->bNumEndpoints; i++) {
        ep = usbdi_get_endpoint_desc(dev->base.usb_dev,
                                     dev->base.usb_dev->iface->iface_desc, i);
        if (ep == NULL) {
            ujoy_free_buffers(dev);
            usbhid_free_report_desc(desc_buf);
            return;
        }
        if (ep->bEndpointAddress & USB_ENDPOINT_DIR_IN) {
            if ((ep->bmAttributes & USB_ENDPOINT_TYPE_MASK) ==
                USB_ENDPOINT_TYPE_INTERRUPT) {
                dev->base.usb_dev->iface->ep_desc = ep;
                dev->in_pipe = usbdi_open_pipe(dev->base.usb_dev,
                                               dev->base.usb_dev->iface,
                                               ep->bEndpointAddress);
            }
        } else {
            if ((ep->bmAttributes & USB_ENDPOINT_TYPE_MASK) ==
                USB_ENDPOINT_TYPE_INTERRUPT) {
                dev->base.usb_dev->iface->ep_desc = ep;
                if (dev->ops->out_interval != 0)
                    ep->bInterval = dev->ops->out_interval;
                dev->out_pipe = usbdi_open_pipe(dev->base.usb_dev,
                                                dev->base.usb_dev->iface,
                                                ep->bEndpointAddress);
            }
        }
    }

    if (dev->in_pipe != NULL) {
        dev->base.usb_dev->iface->ready_cb = ujoy_ready_cb;
        dev->base.usb_dev->iface->ready_arg = dev;
        usbdi_set_configuration(dev->base.usb_dev);
    } else {
        pdiusb_free(dev->in_buf, "ujoy");
        ujoy_free_buffers(dev);
    }

    usbhid_free_report_desc(desc_buf);
}

static int ujoy_disconnect(int dev_id) {
    struct ujoy_device *dev;

    ujoy_init_semas();
    dev = (struct ujoy_device *)sceUsbdGetPrivateData(dev_id);
    pdiusb_notify_ee(PDIUSB_EVENT_DETACH, &dev->base);
    if (dev->in_buf != NULL)
        pdiusb_free(dev->in_buf, "ujoy");
    usbdi_close_pipe(dev->in_pipe, "../../ujoy.c", 434);
    if (dev->out_pipe != NULL) {
        usbdi_close_pipe(dev->out_pipe, "../../ujoy.c", 437);
        dev->out_pipe = NULL;
    }
    ujoy_free_buffers(dev);
    pdiusb_disconnect_device(&dev->base);
    ujoy_count--;
    return 0;
}

static void ujoy_ready_cb(void *arg) {
    struct ujoy_device *dev = (struct ujoy_device *)arg;

    pdiusb_notify_ee(PDIUSB_EVENT_ATTACH, &dev->base);
    ujoy_in_callback(0, 0, dev);
}

static void ujoy_in_callback(int result, int count, void *arg) {
    struct ujoy_device *dev = (struct ujoy_device *)arg;
    u_char *buf;
    int retry;

    (void)count;

    if (result != 0) {
        pdiusb_notify_ee(PDIUSB_EVENT_ERROR, &dev->base);
        return;
    }

    buf = dev->in_buf;
    if (dev->report_id != 0) {
        if (*buf++ != dev->report_id) {
            pdiusb_notify_ee(PDIUSB_EVENT_ERROR, &dev->base);
            return;
        }
    }

    if (WaitSema(ujoy_input_sema) != 0)
        return;
    dev->ops->parse_input(dev, buf);
    SignalSema(ujoy_input_sema);

    dev->update_count++;
    retry = 8;
    do {
        if (sceUsbdTransferPipe(dev->in_pipe->pipe_id, dev->in_buf,
                                dev->in_buf_len, NULL,
                                ujoy_in_callback, dev) == 0) {
            return;
        }
    } while (retry-- > 0);

    pdiusb_notify_ee(PDIUSB_EVENT_ERROR, &dev->base);
}

static int ujoy_alloc_buffers(struct ujoy_device *dev) {
    struct ujoy_hid_fields *fields;
    struct ujoy_input_report *report;

    fields = (struct ujoy_hid_fields *)pdiusb_malloc(sizeof(*fields), "ujoy");
    if (fields == NULL)
        return 1;
    memset(fields, 0, sizeof(*fields));

    report = (struct ujoy_input_report *)pdiusb_malloc(sizeof(*report), "ujoy");
    if (report == NULL) {
        pdiusb_free(fields, "ujoy");
        return 1;
    }
    memset(report, 0, sizeof(*report));

    dev->fields = fields;
    dev->report = report;
    return 0;
}

static void ujoy_free_buffers(struct ujoy_device *dev) {
    if (dev->fields != NULL)
        pdiusb_free(dev->fields, "ujoy");
    if (dev->report != NULL)
        pdiusb_free(dev->report, "ujoy");
}

void ujoy_locate_item(struct ujoy_device *dev, void *desc, int len,
                      u_int usage, struct ujoy_field *field,
                      const char *name) {
    u_int flags;

    if (hid_locate(desc, len, HID_USAGE2(HUP_GENERIC_DESKTOP, usage),
                   hid_input, &field->loc, &flags) &&
        !ujoy_check_flags(dev, flags, name)) {
        field->present = 1;
    } else {
        field->present = 0;
    }
}

static int ujoy_check_flags(struct ujoy_device *dev, u_int flags,
                            const char *name) {
    (void)dev;
    (void)name;
    return (flags & (HIO_CONST | HIO_VARIABLE | HIO_RELATIVE)) != HIO_VARIABLE;
}

static void ujoy_init_rpc(void *rpc_buf, struct usb_control *ctrl) {
    struct ujoy_rpc_buf *rpc = (struct ujoy_rpc_buf *)rpc_buf;

    rpc->ctrl = ctrl;
    ctrl->rpc_sid = UJOY_RPC_SID;
    rpc->reply = (struct ujoy_rpc_reply *)pdiusb_malloc(sizeof(struct ujoy_rpc_reply), "ujoy");
}

static void *ujoy_rpc_handler(u_int fno, void *data, int size) {
    struct ujoy_rpc_buf *rpc = (struct ujoy_rpc_buf *)data;
    struct usb_control *ctrl = rpc->ctrl;
    struct ujoy_rpc_reply *reply = rpc->reply;
    struct ujoy_rpc_request *req = &rpc->req;
    struct ujoy_device *dev;

    (void)size;

    dev = (struct ujoy_device *)pdiusb_find_device(ctrl, req);
    if (dev == NULL) {
        reply->status = UJOY_STATUS_NO_DEVICE;
        if (fno != UJOY_CMD_GET_CONNECTED)
            return reply;
    }

    switch (fno) {
    default:
        reply->status = UJOY_STATUS_BAD_CMD;
        return reply;

    case UJOY_CMD_GET_CONNECTED:
        pdiusb_get_connected(ctrl, (int *)rpc->reply->data);
        reply->status = UJOY_STATUS_OK;
        return reply;

    case UJOY_CMD_GET_INFO:
        ((u_short *)reply->data)[0] = dev->vendor;
        ((u_short *)reply->data)[1] = dev->product;
        dev->rpc_status = UJOY_STATUS_OK;
        break;

    case UJOY_CMD_GET_INPUT:
        dev->rpc_reply_data = rpc->reply->data;
        if (WaitSema(ujoy_input_sema) != 0) {
            reply->status = UJOY_STATUS_NO_DEVICE;
            return reply;
        }
        __builtin_memcpy(dev->rpc_reply_data, dev->report,
                         sizeof(struct ujoy_input_report));
        SignalSema(ujoy_input_sema);
        if (dev->update_count != 0) {
            dev->rpc_status = UJOY_STATUS_OK;
            dev->update_count = 0;
        } else {
            dev->rpc_status = UJOY_STATUS_BUSY;
        }
        break;

    case UJOY_CMD_SEND_FORCE:
        if (WaitSema(ujoy_ff_sema) != 0) {
            reply->status = UJOY_STATUS_NO_DEVICE;
            return reply;
        }
        if (ujoy_ff_busy != 0) {
            dev->rpc_status = UJOY_STATUS_BUSY;
            SignalSema(ujoy_ff_sema);
            break;
        }
        ctrl->pending_dev = dev;
        ujoy_ff_busy = 1;
        ujoy_ff_report = req->report;
        SignalSema(ujoy_ff_sema);
        WakeupThread(ctrl->worker_thid);
        dev->rpc_status = UJOY_STATUS_OK;
        break;
    }

    reply->status = dev->rpc_status;
    return reply;
}

static void ujoy_worker_thread(void *arg) {
    struct usb_control *ctrl = (struct usb_control *)arg;

    ctrl->worker_thid = GetThreadId();
    sceUsbdRegisterLdd(&ujoy_ldd);
    SignalSema(ctrl->init_sema);

    for (;;) {
        struct ujoy_device *dev;
        struct ujoy_rpc_request *req;

        SleepThread();
        dev = (struct ujoy_device *)ctrl->pending_dev;
        if (dev == NULL)
            continue;
        req = (struct ujoy_rpc_request *)ctrl->rpc_buf;
        if (req->function != UJOY_CMD_SEND_FORCE)
            continue;
        dev->ops->send_force(dev, &ujoy_ff_report);
        WaitSema(ujoy_ff_sema);
        ujoy_ff_busy = 0;
        SignalSema(ujoy_ff_sema);
    }
}

static void ujoy_init_semas(void) {
    if (ujoy_sema_inited) {
        DeleteSema(ujoy_input_sema);
        DeleteSema(ujoy_ff_sema);
    }
    ujoy_ff_sema = pdiusb_create_mutex();
    ujoy_input_sema = pdiusb_create_mutex();
    ujoy_sema_inited = 1;
    ujoy_ff_busy = 0;
}
