#include "pdi/pdiusb/pdiusb_internal.h"

static void usbdi_set_config_cb(int result, int count, void *arg);
static void usbdi_set_iface_cb(int result, int count, void *arg);

int usbdi_control_transfer(struct usbdi_device *dev,
                           struct usbdi_ctrl_req *req) {
    sceUsbdTransferPipe(dev->ctrl_pipe->pipe_id, req->buf,
                        req->wLengthL | (req->wLengthH << 8),
                        req, req->callback, req->cbarg);
    return 0;
}

struct usbdi_device *usbdi_open_device(int dev_id) {
    UsbDeviceDescriptor *desc;
    struct usbdi_device *dev;

    desc = (UsbDeviceDescriptor *)sceUsbdScanStaticDescriptor(
        dev_id, NULL, USB_DESCRIPTOR_TYPE_DEVICE);
    if (desc == NULL)
        return NULL;

    dev = (struct usbdi_device *)pdiusb_malloc(sizeof(*dev), "USBDI");
    if (dev == NULL)
        return NULL;

    memset(dev, 0, sizeof(*dev));
    dev->dev_desc = desc;
    dev->dev_id = dev_id;
    return dev;
}

void usbdi_free_device(struct usbdi_device *dev, const char *file, int line) {
    (void)file;
    (void)line;

    if (dev->ctrl_pipe != NULL)
        usbdi_close_pipe(dev->ctrl_pipe, "../../usbdi.c", 115);
    pdiusb_free(dev, "USBDI");
}

struct usbdi_iface *usbdi_open_iface(struct usbdi_device *dev, int iface_num,
                                     int alt) {
    struct usbdi_iface *iface;

    iface = (struct usbdi_iface *)pdiusb_malloc(sizeof(*iface), "USBDI");
    iface->dev = dev;
    iface->iface_num = iface_num;
    iface->alt_setting = alt;
    iface->iface_desc = usbdi_get_iface_desc(dev, dev->config_desc,
                                             iface->iface_num,
                                             iface->alt_setting);
    return iface;
}

void usbdi_free_iface(struct usbdi_iface *iface) {
    pdiusb_free(iface, "USBDI");
}

struct usbdi_pipe *usbdi_open_pipe(struct usbdi_device *dev,
                                   struct usbdi_iface *iface, int ep_addr) {
    struct usbdi_pipe *pipe;
    UsbEndpointDescriptor *ep_desc;

    (void)ep_addr;

    pipe = (struct usbdi_pipe *)pdiusb_malloc(sizeof(*pipe), "USBDI");
    if (pipe == NULL)
        return NULL;
    memset(pipe, 0, sizeof(*pipe));

    ep_desc = (iface != NULL) ? iface->ep_desc : NULL;
    pipe->pipe_id = sceUsbdOpenPipe(dev->dev_id, ep_desc);
    pipe->ep_addr = ep_desc->bEndpointAddress;
    if (pipe->pipe_id < 0) {
        pdiusb_free(pipe, "USBDI");
        return NULL;
    }
    return pipe;
}

void usbdi_close_pipe(struct usbdi_pipe *pipe, const char *file, int line) {
    (void)file;
    (void)line;

    if (pipe != NULL)
        pdiusb_free(pipe, "USBDI");
}

void usbdi_set_configuration(struct usbdi_device *dev) {
    UsbDeviceRequest req;

    req.bmRequestType = 0;
    req.bRequest = USB_REQUEST_SET_CONFIGURATION;
    req.wValue = dev->config_desc->bConfigurationValue;
    req.wIndex = 0;
    req.wLength = 0;
    sceUsbdTransferPipe(dev->ctrl_pipe->pipe_id, NULL, 0, &req,
                        usbdi_set_config_cb, dev);
}

static void usbdi_set_config_cb(int result, int count, void *arg) {
    struct usbdi_device *dev = (struct usbdi_device *)arg;
    UsbDeviceRequest req;

    (void)result;
    (void)count;

    req.bmRequestType = 1;
    req.bRequest = USB_REQUEST_SET_INTERFACE;
    req.wValue = dev->iface->alt_setting;
    req.wIndex = dev->iface->iface_num;
    req.wLength = 0;
    sceUsbdTransferPipe(dev->ctrl_pipe->pipe_id, NULL, 0, &req,
                        usbdi_set_iface_cb, dev);
}

static void usbdi_set_iface_cb(int result, int count, void *arg) {
    struct usbdi_device *dev = (struct usbdi_device *)arg;

    (void)result;
    (void)count;

    dev->iface->ready_cb(dev->iface->ready_arg);
}

UsbConfigDescriptor *usbdi_get_config_desc(struct usbdi_device *dev,
                                           int index) {
    int i = 0;
    UsbConfigDescriptor *desc;

    do {
        desc = (UsbConfigDescriptor *)sceUsbdScanStaticDescriptor(
            dev->dev_id, dev->dev_desc, USB_DESCRIPTOR_TYPE_CONFIG);
    } while (i++ == index);

    if (desc == NULL)
        return NULL;
    return desc;
}

UsbInterfaceDescriptor *usbdi_get_iface_desc(struct usbdi_device *dev,
                                             UsbConfigDescriptor *cfg,
                                             int iface_num, int alt) {
    int n = cfg->bNumInterfaces;
    int i;
    void *p = cfg;

    for (i = 0; i < n; i++) {
        UsbInterfaceDescriptor *desc =
            (UsbInterfaceDescriptor *)sceUsbdScanStaticDescriptor(
                dev->dev_id, p, USB_DESCRIPTOR_TYPE_INTERFACE);
        p = desc;
        if (desc == NULL)
            break;
        if (desc->bInterfaceNumber == iface_num &&
            desc->bAlternateSetting == alt) {
            return desc;
        }
    }
    return NULL;
}

UsbEndpointDescriptor *usbdi_get_endpoint_desc(struct usbdi_device *dev,
                                               UsbInterfaceDescriptor *iface,
                                               int index) {
    int n = iface->bNumEndpoints;
    int i;
    void *p = iface;

    if (index >= n)
        return NULL;

    for (i = 0; i < n; i++) {
        UsbEndpointDescriptor *desc =
            (UsbEndpointDescriptor *)sceUsbdScanStaticDescriptor(
                dev->dev_id, p, USB_DESCRIPTOR_TYPE_ENDPOINT);
        p = desc;
        if (desc == NULL)
            return NULL;
        if (i == index)
            return desc;
    }
    return NULL;
}

void usbdi_clear_endpoint_stall(struct usbdi_device *dev,
                                struct usbdi_ctrl_req *req,
                                struct usbdi_pipe *pipe) {
    req->bmRequestType = 2;
    req->bRequest = USB_REQUEST_CLEAR_FEATURE;
    req->buf = NULL;
    req->wValueL = 0;
    req->wValueH = 0;
    req->wIndexL = pipe->ep_addr;
    req->wIndexH = pipe->ep_addr >> 8;
    req->wLengthL = 0;
    req->wLengthH = 0;
    usbdi_control_transfer(dev, req);
}
