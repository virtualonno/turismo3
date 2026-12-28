#include "pdi/pdiusb/pdiusb_internal.h"

u_char *usbhid_get_hid_descriptor(struct usbdi_iface *iface) {
    u_char *p = (u_char *)iface->iface_desc;
    u_char *cfg;
    u_char *end;

    if (p == NULL)
        return NULL;

    cfg = (u_char *)iface->dev->config_desc;
    p += p[0];
    end = cfg + (cfg[2] | (cfg[3] << 8));
    while (p < end) {
        u_char *next = p + p[0];
        if (next <= end && p[1] == USB_DESCRIPTOR_TYPE_HID)
            return p;
        if (p[1] == USB_DESCRIPTOR_TYPE_INTERFACE)
            break;
        p = next;
    }
    return NULL;
}

int usbhid_get_report_descriptor_req(struct usbdi_device *dev, int iface_num,
                                     int index, struct usbdi_ctrl_req *req) {
    req->bmRequestType = 0x81;
    req->bRequest = USB_REQUEST_GET_DESCRIPTOR;
    req->wValueL = index;
    req->wValueH = USB_DESCRIPTOR_TYPE_REPORT;
    req->wIndexL = iface_num;
    req->wIndexH = iface_num >> 8;
    req->wLengthL = req->len;
    req->wLengthH = req->len >> 8;
    return usbdi_control_transfer(dev, req);
}

int usbhid_read_report_desc(struct usbdi_iface *iface,
                            struct usbdi_ctrl_req *req) {
    struct usbdi_device *dev = iface->dev;
    UsbInterfaceDescriptor *id = iface->iface_desc;
    u_char *hid_desc;
    int len;
    int err;

    hid_desc = usbhid_get_hid_descriptor(dev->iface);
    if (hid_desc != NULL) {
        len = hid_desc[7] | (hid_desc[8] << 8);
        req->len = len;
        req->buf = pdiusb_malloc(len, "USB HID");
        if (req->buf == NULL)
            return 1;

        err = usbhid_get_report_descriptor_req(dev, id->bInterfaceNumber, 0, req);
        if (err != 0)
            pdiusb_free(req->buf, "USB HID");
    } else {
        err = 1;
    }
    return err;
}

void usbhid_free_report_desc(void *buf) {
#ifndef VERSION_JP
    if (buf != NULL)
#endif
        pdiusb_free(buf, "USB HID");
}

int usbhid_attach(struct ujoy_device **out_dev, const char *driver_name,
                  int dev_id, sceUsbdDoneCallback cb) {
    struct ujoy_device *dev;
    UsbEndpointDescriptor *ep;

    dev = (struct ujoy_device *)pdiusb_alloc_device(driver_name, dev_id);
    if (dev == NULL)
        return 1;

    dev->base.usb_dev = usbdi_open_device(dev_id);
    if (dev->base.usb_dev == NULL)
        return 1;

    dev->base.usb_dev->config_desc = usbdi_get_config_desc(dev->base.usb_dev, 0);
    if (dev->base.usb_dev->config_desc == NULL)
        return 1;

    if ((dev->base.usb_dev->iface = usbdi_open_iface(dev->base.usb_dev, 0, 0)) == NULL)
        return 1;

    ep = usbdi_get_endpoint_desc(dev->base.usb_dev,
                                 dev->base.usb_dev->iface->iface_desc, 0);
    dev->base.usb_dev->iface->ep_desc = ep;
    if (ep == NULL)
        return 1;
    if (!(ep->bEndpointAddress & USB_ENDPOINT_DIR_IN))
        return 1;
    if ((ep->bmAttributes & USB_ENDPOINT_TYPE_MASK) !=
        USB_ENDPOINT_TYPE_INTERRUPT) {
        return 1;
    }

    dev->base.usb_dev->ctrl_pipe = usbdi_open_pipe(dev->base.usb_dev, NULL, 0);
    if (dev->base.usb_dev->ctrl_pipe == NULL)
        return 1;

    dev->hid_req.callback = cb;
    dev->hid_req.cbarg = dev;
    if (usbhid_read_report_desc(dev->base.usb_dev->iface, &dev->hid_req) != 0)
        cb(0, 0, dev);

    *out_dev = dev;
    return 0;
}
