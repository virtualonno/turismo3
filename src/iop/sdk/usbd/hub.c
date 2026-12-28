#include "iop/stdio.h"
#include "iop/sysclib.h"
#include "sdk/usbd/usbd_internal.h"

/* Hub class requests & features */
#define HUB_PORT_FEATURE_RESET        4
#define HUB_PORT_FEATURE_POWER        8
#define HUB_PORT_FEATURE_C_CONNECTION 16
#define HUB_PORT_FEATURE_C_ENABLE     17
#define HUB_PORT_FEATURE_C_SUSPEND    18
#define HUB_PORT_FEATURE_C_OVERCURR   19
#define HUB_PORT_FEATURE_C_RESET      20

typedef struct _usbHub {
    struct _usbHub *next;
    int pad04;
    int hubId;
    Endpoint *controlEp;
    Endpoint *statusChangeEp;
    IoRequest controlIoReq;
    IoRequest statusIoReq;
    int maxPower;
    int isSelfPowered;
    UsbHubDescriptor desc;
    int numPorts;
    int portCounter;
    int hubStatusCounter;
    u_short hubStatus;
    u_short hubStatusChange;
    u_int portStatusChange;
    u_char statusChangeInfo[32];
} UsbHub;

static int hubProbe(int devId);
static int hubAttach(int devId);
static int hubDetach(int devId);
static void hubStatusChangeCallback(IoRequest *req);

static UsbHub *hubBufferList = NULL;
static int hubIdCounter = 0;

static UsbHub *allocHubBuffer(void) {
    UsbHub *hub = hubBufferList;
    if (hub != NULL) {
        hubBufferList = hub->next;
        hub->desc.bDescriptorType = 0;
        hub->statusIoReq.busyFlag = 0;
        hub->controlIoReq.busyFlag = 0;
        hub->hubId = hubIdCounter++;
    }
    return hub;
}

static void freeHubBuffer(UsbHub *hub) {
    hub->next = hubBufferList;
    hubBufferList = hub;
}

static Device *fetchPortByNumber(Device *hubDev, int portNum) {
    Device *dev = hubDev->childListStart;
    if (dev != NULL) {
        while (--portNum > 0) {
            dev = dev->next;
            if (dev == NULL) {
                break;
            }
        }
    }
    return dev;
}

static void hubStartStatusChange(UsbHub *hub) {
    Endpoint *ep = hub->statusChangeEp;
    if (hub->statusIoReq.busyFlag != 0) {
        return;
    }
    attachIoReqToEndpoint(
        ep,
        &hub->statusIoReq,
        hub->statusChangeInfo,
        (hub->numPorts + 7) >> 3,
        hubStatusChangeCallback);
}

static void hubControlTransfer(UsbHub *hub, u_char requestType, u_char request,
                               u_short value, u_short index, u_short length,
                               void *destdata, void (*callback)(IoRequest *),
                               const char *caller) {
    if (hub->controlIoReq.busyFlag) {
        printf("hub_control_transfer: busy - %s\n", caller);
    } else {
        doControlTransfer(
            hub->controlEp,
            &hub->controlIoReq,
            requestType,
            request,
            value,
            index,
            length,
            destdata,
            callback);
    }
}

static void hubTimedResetCallback(void *arg) {
    hubResetDevicePrepare((Device *)arg);
}

static void hubPortStatusCallback(IoRequest *req) {
    UsbHub *hub = (UsbHub *)req->userCallbackArg;
    Device *hubDev = hub->controlEp->correspDevice;
    u_int status = hub->portStatusChange;
    int feature = -1;
    Device *portDev;

    if (req->resultCode != USB_RC_OK) {
        return;
    }

    if (status & 0x00010000) {
        feature = HUB_PORT_FEATURE_C_CONNECTION;
    } else if (status & 0x00020000) {
        feature = HUB_PORT_FEATURE_C_ENABLE;
    } else if (status & 0x00040000) {
        feature = HUB_PORT_FEATURE_C_SUSPEND;
    } else if (status & 0x00080000) {
        feature = HUB_PORT_FEATURE_C_OVERCURR;
    } else if (status & 0x00100000) {
        feature = HUB_PORT_FEATURE_C_RESET;
    }

    if (feature >= 0) {
        hub->portStatusChange &= ~(1 << feature);
        hubControlTransfer(
            hub,
            USB_DIR_OUT | USB_TYPE_CLASS | USB_RECIP_OTHER,
            USB_REQUEST_CLEAR_FEATURE,
            (u_short)feature,
            (u_short)hub->portCounter,
            0,
            NULL,
            hubPortStatusCallback,
            "clear_port_feature");
        return;
    }

    portDev = fetchPortByNumber(hubDev, hub->portCounter);
    if (portDev != NULL) {
        if (!(status & 0x0001)) {
            flushPort(portDev);
        } else {
            switch (portDev->deviceStatus) {
            case DEVICE_CONNECTED:
                portDev->deviceStatus = DEVICE_RESETPENDING;
                addTimerCallback(&portDev->timer, hubTimedResetCallback, portDev, 501);
                return;
            case DEVICE_RESETTING:
                if (status & 0x0002) {
                    portDev->deviceStatus = DEVICE_ALLOCATING;
                    portDev->isLowSpeedDevice = (status >> 9) & 1;
                    if (openDeviceEndpoint(portDev, NULL, 0) != NULL) {
                        hubResetDeviceComplete(portDev);
                    }
                    hub->hubStatusCounter = 0;
                }
                break;
            }
        }
    }

    hubStatusChangeCallback(&hub->statusIoReq);
}

static void hubPortResetCallback(IoRequest *req) {
    UsbHub *hub = (UsbHub *)req->userCallbackArg;
    if (req->resultCode == USB_RC_OK) {
        hubStartStatusChange(hub);
    }
}

void hubResetDevice(Device *dev) {
    UsbHub *hub = (UsbHub *)dev->parent->privDataField;
    hub->hubStatusCounter = dev->attachedToPortNo;
    hubControlTransfer(
        hub,
        USB_DIR_OUT | USB_TYPE_CLASS | USB_RECIP_OTHER,
        USB_REQUEST_SET_FEATURE,
        HUB_PORT_FEATURE_RESET,
        (u_short)dev->attachedToPortNo,
        0,
        NULL,
        hubPortResetCallback,
        "hub_port_reset");
}

static void hubStatusCallback(IoRequest *req) {
    UsbHub *hub = (UsbHub *)req->userCallbackArg;
    u_short change;

    if (req->resultCode != USB_RC_OK) {
        return;
    }

    change = hub->hubStatusChange;
    if (change & 1) {
        hub->hubStatusChange = change & ~1;
        hubControlTransfer(
            hub,
            USB_DIR_OUT | USB_TYPE_CLASS | USB_RECIP_DEVICE,
            USB_REQUEST_CLEAR_FEATURE,
            0,
            0,
            0,
            NULL,
            hubStatusCallback,
            "clear_hub_feature");
    } else if (change & 2) {
        hub->hubStatusChange = change & ~2;
        hubControlTransfer(
            hub,
            USB_DIR_OUT | USB_TYPE_CLASS | USB_RECIP_DEVICE,
            USB_REQUEST_CLEAR_FEATURE,
            1,
            0,
            0,
            NULL,
            hubStatusCallback,
            "clear_hub_feature");
    } else {
        hubStatusChangeCallback(&hub->statusIoReq);
    }
}

static void hubStatusChangeCallback(IoRequest *req) {
    UsbHub *hub = (UsbHub *)req->userCallbackArg;
    int port;

    if (req->resultCode != USB_RC_OK) {
        return;
    }

    if (hub->statusChangeInfo[0] & 1) {
        hub->statusChangeInfo[0] &= ~1;
        hubControlTransfer(
            hub,
            USB_DIR_IN | USB_TYPE_CLASS | USB_RECIP_DEVICE,
            USB_REQUEST_GET_STATUS,
            0,
            0,
            4,
            &hub->hubStatus,
            hubStatusCallback,
            "scan_change_bitmap");
        return;
    }

    if ((port = hub->hubStatusCounter) > 0) {
        if ((hub->statusChangeInfo[port >> 3] >> (port & 7)) & 1) {
            goto check_port;
        }
    } else {
        for (port = 1; port <= hub->numPorts; port++) {
            if ((hub->statusChangeInfo[port >> 3] >> (port & 7)) & 1) {
            check_port:
                hub->statusChangeInfo[port >> 3] &= ~(1 << (port & 7));
                hub->portCounter = port;
                hubControlTransfer(
                    hub,
                    USB_DIR_IN | USB_TYPE_CLASS | USB_RECIP_OTHER,
                    USB_REQUEST_GET_STATUS,
                    0,
                    (u_short)hub->portCounter,
                    4,
                    &hub->portStatusChange,
                    hubPortStatusCallback,
                    "scan_change_bitmap");
                return;
            }
        }
    }

    hubStartStatusChange(hub);
}

static void hubSetPortPowerCallback(IoRequest *req) {
    UsbHub *hub = (UsbHub *)req->userCallbackArg;

    if (hub->portCounter > 0 && req->resultCode != USB_RC_OK) {
        return;
    }

    if (++hub->portCounter <= hub->numPorts) {
        hubControlTransfer(
            hub,
            USB_DIR_OUT | USB_TYPE_CLASS | USB_RECIP_OTHER,
            USB_REQUEST_SET_FEATURE,
            HUB_PORT_FEATURE_POWER,
            (u_short)hub->portCounter,
            0,
            NULL,
            hubSetPortPowerCallback,
            "set_port_power");
    } else {
        hubStartStatusChange(hub);
    }
}

static void hubGetStatusCallback(IoRequest *req) {
    UsbHub *hub = (UsbHub *)req->userCallbackArg;
    Device *hubDev = hub->controlEp->correspDevice;
    int i;

    if (req->resultCode != USB_RC_OK) {
        return;
    }

    hub->numPorts = hub->desc.bNbrPorts;
    hub->hubStatusCounter = 0;
    hub->portCounter = 0;

    for (i = 0; i < hub->numPorts && i < usbConfig.maxPortsPerHub; i++) {
        if (attachChildDevice(hubDev, i + 1) == NULL) {
            hub->numPorts = i;
            break;
        }
    }

    if (hub->numPorts > 0) {
        hubSetPortPowerCallback(req);
    }
}

static void hubGetHubStatus(IoRequest *req) {
    UsbHub *hub = (UsbHub *)req->userCallbackArg;
    hubControlTransfer(
        hub,
        USB_DIR_IN | USB_TYPE_CLASS | USB_RECIP_DEVICE,
        USB_REQUEST_GET_STATUS,
        0,
        0,
        4,
        &hub->hubStatus,
        hubGetStatusCallback,
        "get_hub_status");
}

static void hubGetDescriptorCallback(IoRequest *req) {
    UsbHub *hub = (UsbHub *)req->userCallbackArg;
    UsbHubDescriptor *desc = &hub->desc;
    if (req->resultCode != USB_RC_OK) {
        return;
    }
    if (desc->bNbrPorts <= usbConfig.maxPortsPerHub) {
        hubGetHubStatus(req);
    }
}

static void hubSetConfigCallback(IoRequest *req) {
    UsbHub *hub = (UsbHub *)req->userCallbackArg;
    UsbHubDescriptor *desc = &hub->desc;

    if (req->resultCode != USB_RC_OK) {
        return;
    }

    if (desc->bDescriptorType != USB_DESCRIPTOR_TYPE_HUB) {
        hubControlTransfer(
            hub,
            USB_DIR_IN | USB_TYPE_CLASS | USB_RECIP_DEVICE,
            USB_REQUEST_GET_DESCRIPTOR,
            USB_DESCRIPTOR_TYPE_HUB << 8,
            0,
            sizeof(UsbHubDescriptor),
            desc,
            hubGetDescriptorCallback,
            "set_configuration_done");
    } else if (desc->bNbrPorts <= usbConfig.maxPortsPerHub) {
        hubGetHubStatus(req);
    }
}

static int hubAttach(int devId) {
    Device *dev = fetchDeviceById(devId);
    UsbConfigDescriptor *cdesc;
    UsbInterfaceDescriptor *idesc;
    UsbEndpointDescriptor *edesc;
    UsbHubDescriptor *hdesc;
    UsbHub *hub;
    Endpoint *ep;

    if (dev == NULL) {
        return -1;
    }

    cdesc = (UsbConfigDescriptor *)doGetStaticDescriptor(devId, NULL, USB_DESCRIPTOR_TYPE_CONFIG);
    if (cdesc == NULL || cdesc->bNumInterfaces != 1) {
        return -1;
    }

    idesc = (UsbInterfaceDescriptor *)doGetStaticDescriptor(devId, cdesc, USB_DESCRIPTOR_TYPE_INTERFACE);
    if (idesc == NULL) {
        return -1;
    }
    if (idesc->bNumEndpoints != 1) {
        return -1;
    }

    edesc = (UsbEndpointDescriptor *)doGetStaticDescriptor(devId, idesc, USB_DESCRIPTOR_TYPE_ENDPOINT);
    if (edesc == NULL) {
        return -1;
    }

    if (!(edesc->bEndpointAddress & USB_ENDPOINT_DIR_IN)) {
        return -1;
    }

    if ((edesc->bmAttributes & USB_ENDPOINT_TYPE_MASK) != USB_ENDPOINT_TYPE_INTERRUPT) {
        return -1;
    }

    if ((usbConfig.maxPortsPerHub + 8) / 8 <
        (edesc->wMaxPacketSize[0] + (edesc->wMaxPacketSize[1] << 8))) {
        return -1;
    }

    hdesc = (UsbHubDescriptor *)doGetStaticDescriptor(devId, edesc, USB_DESCRIPTOR_TYPE_HUB);

    hub = allocHubBuffer();
    if (hub == NULL) {
        return -1;
    }

    dev->privDataField = hub;
    hub->controlEp = dev->endpointListStart;
    ep = doOpenEndpoint(dev, edesc, 0);
    if (ep == NULL) {
        freeHubBuffer(hub);
        return -1;
    }
    hub->statusChangeEp = ep;

    hub->statusIoReq.userCallbackArg = hub;
    hub->controlIoReq.userCallbackArg = hub;
    hub->maxPower = cdesc->MaxPower;
    hub->isSelfPowered = (cdesc->bmAttributes >> 6) & 1;

    if (hdesc != NULL) {
        int len = sizeof(UsbHubDescriptor);
        if (hdesc->bLength < len) {
            len = hdesc->bLength;
        }
        bcopy(hdesc, &hub->desc, len);
    }

    hubControlTransfer(
        hub,
        USB_DIR_OUT | USB_TYPE_STANDARD | USB_RECIP_DEVICE,
        USB_REQUEST_SET_CONFIGURATION,
        cdesc->bConfigurationValue,
        0,
        0,
        NULL,
        hubSetConfigCallback,
        "hub_attach");

    return 0;
}

static int hubDetach(int devId) {
    Device *dev = fetchDeviceById(devId);
    if (dev == NULL) {
        return -1;
    }
    freeHubBuffer((UsbHub *)dev->privDataField);
    return 0;
}

static int hubProbe(int devId) {
    UsbDeviceDescriptor *ddesc;

    ddesc = (UsbDeviceDescriptor *)doGetStaticDescriptor(devId, NULL, USB_DESCRIPTOR_TYPE_DEVICE);
    if (ddesc == NULL) {
        return 0;
    }
    if (ddesc->bDeviceClass != USB_CLASS_HUB) {
        return 0;
    }
    return ddesc->bNumConfigurations == 1;
}

static sceUsbdLddOps hubDriver = {
    NULL,
    NULL,
    "hub",
    hubProbe,
    hubAttach,
    hubDetach,
    { 0, 0, 0, 0, 0 },
    NULL,
};

int initHubDriver(void) {
    int size = usbConfig.maxHubDevices * sizeof(UsbHub);
    UsbHub *hub = (UsbHub *)usbdAlloc(size);
    int i;

    hubBufferList = hub;
    if (hub == NULL) {
        return -1;
    }

    bzero(hub, size);
    usbConfig.curMemSize += size;

    for (i = 0; i < usbConfig.maxHubDevices; i++, hub++) {
        hub->next = (i < usbConfig.maxHubDevices - 1) ? (hub + 1) : NULL;
    }

    doRegisterDriver(&hubDriver, GetGp());
    return 0;
}
