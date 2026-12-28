#include "iop/stdio.h"
#include "sdk/usbd/usbd_internal.h"

UsbdConfig usbConfig = {
    32,    /* maxDevices */
    64,    /* maxEndpoints */
    128,   /* maxTransfDesc */
    128,   /* maxIsoTransfDesc */
    256,   /* maxIoReqs */
    512,   /* maxStaticDescSize */
    8,     /* maxHubDevices */
    8,     /* maxPortsPerHub */
    0,     /* curMemSize */
    30,    /* hcdThreadPrio */
    36,    /* cbThreadPrio */
    NULL,  /* memPool */
};

typedef struct {
    sceUsbdLddOps *start;
    sceUsbdLddOps *end;
    sceUsbdLddOps *autoLoader;
} DrvList;

static DrvList drvList = { NULL, NULL, NULL };

static int callUsbDriverFunc(int (*func)(int), int devId, void *gp) {
    int res;

    if (func == NULL) {
        return 0;
    }
    usbdUnlock();
    ChangeGp(gp);
    res = func(devId);
    LoadOwnGp();
    usbdLock();
    return res;
}

static void probeDeviceTree(Device *tree, sceUsbdLddOps *drv) {
    Device *dev;

    for (dev = tree->childListStart; dev != NULL; dev = dev->next) {
#ifdef VERSION_JP
        if (dev->deviceStatus == DEVICE_CONFIGURED) {
#else
        if (dev->deviceStatus == DEVICE_CONFIGURED || dev->deviceStatus == DEVICE_READY) {
#endif
            if (dev->devDriver != NULL) {
                if (dev->childListStart != NULL) {
                    probeDeviceTree(dev, drv);
                }
            } else if (callUsbDriverFunc(drv->probe, dev->id, drv->gp) != 0) {
                dev->devDriver = drv;
                callUsbDriverFunc(drv->attach, dev->id, drv->gp);
            }
        }
    }
}

int doRegisterDriver(sceUsbdLddOps *drv, void *drvGp) {
    if (drv->next != NULL) {
        return USB_RC_BADDRIVER;
    }
    if (drv->prev != NULL) {
        return USB_RC_BADDRIVER;
    }
    if (drv->name == NULL) {
        return USB_RC_BADDRIVER;
    }
    if (drv->reserved[0] != 0) {
        return USB_RC_BADDRIVER;
    }
    if (drv->reserved[1] != 0) {
        return USB_RC_BADDRIVER;
    }
    if (drvList.start == drv) {
        return USB_RC_BUSY;
    }

    drv->gp = drvGp;
    LIST_APPEND(drvList.start, drvList.end, drv, next, prev);

    if (drv->probe != NULL) {
        probeDeviceTree(getDeviceTreeRoot(), drv);
    }
    return USB_RC_OK;
}

int doRegisterAutoLoader(sceUsbdLddOps *drv, void *drvGp) {
    if (drv->next != NULL) {
        return USB_RC_BADDRIVER;
    }
    if (drv->prev != NULL) {
        return USB_RC_BADDRIVER;
    }
    if (drv->name == NULL) {
        return USB_RC_BADDRIVER;
    }
    if (drv->reserved[0] != 0) {
        return USB_RC_BADDRIVER;
    }
    if (drv->reserved[1] != 0) {
        return USB_RC_BADDRIVER;
    }
    if (drvList.autoLoader != NULL) {
        return USB_RC_BUSY;
    }

    drv->gp = drvGp;
    drvList.autoLoader = drv;
    if (drv->probe != NULL) {
        probeDeviceTree(getDeviceTreeRoot(), drv);
    }
    return USB_RC_OK;
}

static void disconnectDriver(Device *tree, sceUsbdLddOps *drv) {
    Endpoint *ep;
    Endpoint *nextEp;
    Device *dev;

    if (drv == tree->devDriver) {
        if (tree->endpointListStart != NULL) {
            ep = tree->endpointListStart->next;
            while (ep != NULL) {
                nextEp = ep->next;
                removeEndpointFromDevice(tree, ep);
                ep = nextEp;
            }
        }
        tree->devDriver = NULL;
        tree->privDataField = NULL;
    }

    for (dev = tree->childListStart; dev != NULL; dev = dev->next) {
        disconnectDriver(dev, drv);
    }
}

int doUnregisterDriver(sceUsbdLddOps *drv) {
    sceUsbdLddOps *pos;

    for (pos = drvList.start; pos != NULL; pos = pos->next) {
        if (pos == drv) {
            break;
        }
    }
    if (pos == NULL) {
        return USB_RC_BADDRIVER;
    }

    (drv->next ? drv->next->prev : drvList.end) = drv->prev;
    (drv->prev ? drv->prev->next : drvList.start) = drv->next;

    disconnectDriver(getDeviceTreeRoot(), drv);
    return USB_RC_OK;
}

int doUnregisterAutoLoader(void) {
    drvList.autoLoader = NULL;
    return USB_RC_OK;
}

void *doGetStaticDescriptor(int devId, void *curDesc, u_char type) {
    Device *dev = fetchDeviceById(devId);
    u_char *ptr;
    u_char *end;

    if (dev == NULL) {
        return NULL;
    }

    if (curDesc != NULL) {
        ptr = (u_char *)curDesc + *(u_char *)curDesc;
    } else {
        ptr = (u_char *)dev->staticDeviceDescPtr;
    }

    end = (u_char *)dev->staticDeviceDescEndPtr;
    while (ptr[0] >= 2 && ptr < end) {
        if (type == 0 || ptr[1] == type) {
            return ptr;
        }
        ptr += ptr[0];
    }

    return NULL;
}

int doGetDeviceLocation(Device *dev, u_char *path) {
    u_char temp[16];
    Device *root = getDeviceTreeRoot();
    int count;
    int i;

    for (count = 0; dev != root && count < 6; count++) {
        temp[count] = (u_char)dev->attachedToPortNo;
        dev = dev->parent;
    }

    if (count >= 6) {
        return USB_RC_BADHUBDEPTH;
    }

    for (i = 0; i < 7; i++) {
        int cond = (i < count);
        path[i] = cond ? temp[count - i - 1] : 0;
    }

    return USB_RC_OK;
}

Endpoint *doOpenEndpoint(Device *dev, UsbEndpointDescriptor *desc, int alignFlag) {
    if (dev->parent == NULL) {
        return NULL;
    }
    if (desc != NULL) {
        return openDeviceEndpoint(dev, desc, alignFlag);
    }
    return dev->endpointListStart;
}

int doCloseEndpoint(Endpoint *ep) {
    Device *dev = ep->correspDevice;
    if (dev->endpointListStart == ep) {
        return 0;
    }
    return removeEndpointFromDevice(dev, ep);
}

int attachIoReqToEndpoint(Endpoint *ep, IoRequest *req, void *destdata, u_int length,
                          void (*callback)(IoRequest *)) {
    if (ep->correspDevice == NULL) {
        return USB_RC_BUSY;
    }
    if (req->busyFlag != 0) {
        return USB_RC_BUSY;
    }

    req->busyFlag = 1;
    req->correspEndpoint = ep;
    req->destPtr = destdata;
    req->length = length;
    req->callbackProc = callback;
    req->resultCode = USB_RC_OK;

    LIST_APPEND(ep->ioReqListStart, ep->ioReqListEnd, req, next, prev);

    handleIoReqList(ep);
    return USB_RC_OK;
}

int doControlTransfer(Endpoint *ep, IoRequest *req, u_char requestType, u_char request,
                      u_short value, u_short index, u_short length, void *destdata,
                      void (*callback)(IoRequest *)) {
    UsbDeviceRequest *dr = &req->devReq;

    if (req->busyFlag != 0) {
        return USB_RC_BUSY;
    }

    dr->bmRequestType = requestType;
    dr->bRequest = request;
    dr->wValue = value;
    dr->wIndex = index;
    dr->wLength = length;

    return attachIoReqToEndpoint(ep, req, destdata, length, callback);
}

static void connectNewDevice(Device *dev) {
    sceUsbdLddOps *drv;

#ifndef VERSION_JP
    dev->deviceStatus = DEVICE_READY;
#endif
    for (drv = drvList.start; drv != NULL; drv = drv->next) {
        if (callUsbDriverFunc(drv->probe, dev->id, drv->gp) != 0) {
            dev->devDriver = drv;
            callUsbDriverFunc(drv->attach, dev->id, drv->gp);
            return;
        }
    }

    drv = drvList.autoLoader;
    if (drv != NULL && callUsbDriverFunc(drv->probe, dev->id, drv->gp) != 0) {
        dev->devDriver = drv;
        callUsbDriverFunc(drv->attach, dev->id, drv->gp);
    }
}

static void hubResetDeviceRetry(Device *dev, Endpoint *ep) {
    removeEndpointFromDevice(dev, ep);
    hubTimedSetFuncAddress(dev);
    hubResetDevicePrepare(dev);
}

static void fetchConfigDescriptors(IoRequest *req) {
    Endpoint *ep = req->correspEndpoint;
    Device *dev = ep->correspDevice;
    UsbDeviceDescriptor *ddesc = (UsbDeviceDescriptor *)dev->staticDeviceDescPtr;
    int idx;
    int phase;
    u_char *curPos;
    u_int readLen;

    if (dev->fetchDescriptorCounter > 0 && req->resultCode != USB_RC_OK) {
        hubResetDeviceRetry(dev, ep);
        return;
    }

    idx = dev->fetchDescriptorCounter;
    dev->fetchDescriptorCounter = idx + 1;
    phase = idx & 1;
    idx >>= 1;

    if (idx > 0 && phase == 0) {
        curPos = (u_char *)dev->staticDeviceDescEndPtr;
        readLen = curPos[2] + (curPos[3] << 8);
        dev->staticDeviceDescEndPtr = curPos + readLen;
    }

    curPos = (u_char *)dev->staticDeviceDescEndPtr;
    if (phase != 0) {
        readLen = curPos[2] + (curPos[3] << 8);
    } else {
        readLen = 4;
    }

    if ((u_char *)dev->staticDeviceDescPtr + usbConfig.maxStaticDescSize < curPos + readLen) {
        return;
    }

    if (idx < ddesc->bNumConfigurations) {
        doControlTransfer(
            ep,
            &dev->ioRequest,
            USB_DIR_IN | USB_TYPE_STANDARD | USB_RECIP_DEVICE,
            USB_REQUEST_GET_DESCRIPTOR,
            (u_short)((USB_DESCRIPTOR_TYPE_CONFIG << 8) | idx),
            0,
            (u_short)readLen,
            curPos,
            fetchConfigDescriptors);
    } else {
        connectNewDevice(dev);
    }
}

static void requestDeviceDescriptor(IoRequest *req);

static void killEndpointOrFetchConfig(IoRequest *req) {
    Endpoint *ep = req->correspEndpoint;
    Device *dev = ep->correspDevice;
    HcEd *hcEd = ep->hcEd;
    UsbDeviceDescriptor *ddesc = (UsbDeviceDescriptor *)dev->staticDeviceDescPtr;

    if (req->resultCode != USB_RC_OK) {
        hubResetDeviceRetry(dev, ep);
        return;
    }

    if (req->transferedBytes < sizeof(UsbDeviceDescriptor)) {
        hcEd->hcArea = (hcEd->hcArea & 0xf800ffff) | (ddesc->bMaxPacketSize0 << 16);
        req->length = sizeof(UsbDeviceDescriptor);
        requestDeviceDescriptor(req);
    } else {
        dev->fetchDescriptorCounter = 0;
        dev->staticDeviceDescEndPtr = (u_char *)dev->staticDeviceDescEndPtr + sizeof(UsbDeviceDescriptor);
        fetchConfigDescriptors(req);
    }
}

static void requestDeviceDescriptor(IoRequest *req) {
    Endpoint *ep = req->correspEndpoint;
    Device *dev = ep->correspDevice;
    void *descBuf = dev->staticDeviceDescPtr;

    dev->staticDeviceDescEndPtr = descBuf;
    doControlTransfer(
        ep,
        &dev->ioRequest,
        USB_DIR_IN | USB_TYPE_STANDARD | USB_RECIP_DEVICE,
        USB_REQUEST_GET_DESCRIPTOR,
        USB_DESCRIPTOR_TYPE_DEVICE << 8,
        0,
        (u_short)req->length,
        descBuf,
        killEndpointOrFetchConfig);
}

static void hubSetFuncAddressTimedCallback(void *arg) {
    IoRequest *req = (IoRequest *)arg;

    req->length = 8;
    requestDeviceDescriptor(req);
    hubTimedSetFuncAddress(req->correspEndpoint->correspDevice);
}

static void hubSetFuncAddress(void *arg);

static void hubSetFuncAddressCallback(IoRequest *req) {
    Endpoint *ep = req->correspEndpoint;
    Device *dev = ep->correspDevice;

    if (req->resultCode == USB_RC_NORESPONSE) {
        dev->functionDelay <<= 1;
        if (dev->functionDelay <= 1280) {
            addTimerCallback(&dev->timer, hubSetFuncAddress, ep, dev->functionDelay | 1);
        } else {
            hubResetDeviceRetry(dev, ep);
        }
    } else {
        ep->hcEd->hcArea |= dev->functionAddress & 0x7f;
        dev->deviceStatus = DEVICE_CONFIGURED;
        addTimerCallback(&dev->timer, hubSetFuncAddressTimedCallback, req, 5);
    }
}

static void hubSetFuncAddress(void *arg) {
    Endpoint *ep = (Endpoint *)arg;
    Device *dev = ep->correspDevice;

    doControlTransfer(
        ep,
        &dev->ioRequest,
        USB_DIR_OUT | USB_TYPE_STANDARD | USB_RECIP_DEVICE,
        USB_REQUEST_SET_ADDRESS,
        dev->functionAddress,
        0,
        0,
        NULL,
        hubSetFuncAddressCallback);
}

int hubResetDeviceComplete(Device *dev) {
    Endpoint *ep = dev->endpointListStart;
    dev->functionDelay = 20;
    addTimerCallback(&dev->timer, hubSetFuncAddress, ep, 21);
    return 0;
}

int flushPort(Device *dev) {
    Endpoint *ep;
    Device *child;

    if (dev->deviceStatus != DEVICE_CONNECTED) {
        dev->deviceStatus = DEVICE_CONNECTED;
        if (dev->devDriver != NULL) {
            callUsbDriverFunc(dev->devDriver->detach, dev->id, dev->devDriver->gp);
        }
        dev->devDriver = NULL;
        if (dev->timer.isActive) {
            cancelTimerCallback(&dev->timer);
        }
        while ((ep = dev->endpointListStart) != NULL) {
            removeEndpointFromDevice(dev, ep);
        }
        while ((child = dev->childListStart) != NULL) {
            (child->next ? child->next->prev : dev->childListEnd) = child->prev;
            (child->prev ? child->prev->next : dev->childListStart) = child->next;
            flushPort(child);
            freeDevice(child);
        }
        dev->ioRequest.busyFlag = 0;
    }

    if (dev->resetFlag) {
        hubTimedSetFuncAddress(dev);
    }
    return 0;
}

int usbdInit(void) {
    printf("USB Driver (%s)", usbdVersion);
    printf("\n");
    if (initHcdStructs() < 0) {
        return -1;
    }
    if (initHubDriver() < 0) {
        return -1;
    }
    return 0;
}
