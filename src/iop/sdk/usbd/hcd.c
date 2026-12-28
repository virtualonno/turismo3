#include "iop/sysclib.h"
#include "sdk/usbd/usbd_internal.h"

static MemoryPool *memPool = NULL;

static void addToHcEdList(int type, HcEd *ed);
static void removeHcEdFromList(int type, HcEd *ed);
static int checkDelayedResets(Device *tree);

Device *fetchDeviceById(int devId) {
    Device *dev;

    if (devId > 0 && devId < usbConfig.maxDevices) {
        dev = memPool->deviceTreeBuf + devId;
        if (dev->parent == NULL) {
            return NULL;
        }
        return dev;
    }
    return NULL;
}

Endpoint *fetchEndpointById(int id) {
    Endpoint *ep;

    if (id >= 0 && id < usbConfig.maxEndpoints) {
        ep = memPool->endpointBuf + id;
        if (ep->correspDevice == NULL) {
            return NULL;
        }
        return ep;
    }
    return NULL;
}

Device *getDeviceTreeRoot(void) {
    return memPool->deviceTreeRoot;
}

Device *attachChildDevice(Device *parent, u_int portNum) {
    Device *dev = memPool->freeDeviceListStart;

    if (dev != NULL) {
        (dev->next ? dev->next->prev : memPool->freeDeviceListEnd) = dev->prev;
        (dev->prev ? dev->prev->next : memPool->freeDeviceListStart) = dev->next;

        dev->endpointListEnd = NULL;
        dev->endpointListStart = NULL;
        dev->devDriver = NULL;
        dev->deviceStatus = DEVICE_CONNECTED;
        dev->resetFlag = 0;
        dev->childListEnd = NULL;
        dev->childListStart = NULL;
        dev->parent = parent;
        dev->attachedToPortNo = portNum;
        dev->privDataField = NULL;

        if (parent != NULL) {
            LIST_APPEND(parent->childListStart, parent->childListEnd, dev, next, prev);
        }
    }

    return dev;
}

int freeDevice(Device *dev) {
    int idx = dev - memPool->deviceTreeBuf;

    if (dev != NULL && idx > 0 && idx < usbConfig.maxDevices) {
        LIST_APPEND(memPool->freeDeviceListStart, memPool->freeDeviceListEnd, dev, next, prev);
        dev->parent = NULL;
    }

    return 0;
}

IoRequest *allocIoRequest(void) {
    IoRequest *req = memPool->freeIoReqList;

    if (req != NULL) {
        (req->next ? req->next->prev : memPool->freeIoReqListEnd) = req->prev;
        (req->prev ? req->prev->next : memPool->freeIoReqList) = req->next;
    }

    return req;
}

int freeIoRequest(IoRequest *req) {
    int idx = req - memPool->ioReqBufPtr;
    IoRequest *pos;

    if (req == NULL) {
        return 0;
    }

    if (idx >= 0 && idx < usbConfig.maxIoReqs) {
        for (pos = memPool->freeIoReqList; pos != NULL; pos = pos->next) {
            if (pos == req) {
                break;
            }
        }
        if (pos == NULL) {
            req->busyFlag = 0;
            if ((req->prev = memPool->freeIoReqListEnd) != NULL) {
                req->prev->next = req;
            } else {
                memPool->freeIoReqList = req;
            }
            req->next = NULL;
            memPool->freeIoReqListEnd = req;
        }
    } else {
        req->busyFlag = 0;
    }

    return 0;
}

static Endpoint *allocEndpointForDevice(Device *dev, int alignFlag) {
    Endpoint *ep = memPool->freeEpListStart;

    if (ep != NULL) {
        (ep->next ? ep->next->prev : memPool->freeEpListEnd) = ep->prev;
        (ep->prev ? ep->prev->next : memPool->freeEpListStart) = ep->next;

        ep->correspDevice = dev;
        ep->ioReqListEnd = NULL;
        ep->ioReqListStart = NULL;
        ep->busyPrev = NULL;
        ep->busyNext = NULL;
        ep->inTdQueue = 0;
        ep->alignFlag = alignFlag;

        LIST_APPEND(dev->endpointListStart, dev->endpointListEnd, ep, next, prev);
    }

    return ep;
}

static Endpoint *freeEndpoint(Device *dev, Endpoint *ep) {
    int idx = ep - memPool->endpointBuf;

    if (ep != NULL && idx >= 0 && idx < usbConfig.maxEndpoints) {
        if (ep->inTdQueue != 0) {
            (ep->busyNext ? ep->busyNext->busyPrev : memPool->tdQueueEnd) = ep->busyPrev;
            (ep->busyPrev ? ep->busyPrev->busyNext : memPool->tdQueueStart) = ep->busyNext;
            ep->inTdQueue = 0;
        }

        (ep->next ? ep->next->prev : dev->endpointListEnd) = ep->prev;
        (ep->prev ? ep->prev->next : dev->endpointListStart) = ep->next;
        LIST_APPEND(memPool->freeEpListStart, memPool->freeEpListEnd, ep, next, prev);
        ep->correspDevice = NULL;
    }

    return NULL;
}

static HcTd *allocTd(void) {
    HcTd *td = memPool->freeHcTdList;

    if (td != NULL) {
        memPool->freeHcTdList = td->next;
        td->next = NULL;
    }
    return td;
}

static void freeTd(HcTd *td) {
    HcTd *pos;

    if (td != NULL) {
        for (pos = memPool->freeHcTdList; pos != NULL; pos = pos->next) {
            if (td == pos) {
                return;
            }
        }
        td->next = memPool->freeHcTdList;
        memPool->freeHcTdList = td;
    }
}

static HcIsoTd *allocIsoTd(void) {
    HcIsoTd *td = memPool->freeHcIsoTdList;

    if (td != NULL) {
        memPool->freeHcIsoTdList = td->next;
        td->next = NULL;
    }
    return td;
}

static void freeIsoTd(HcIsoTd *td) {
    HcIsoTd *pos;

    if (td != NULL) {
        for (pos = memPool->freeHcIsoTdList; pos != NULL; pos = pos->next) {
            if (td == pos) {
                return;
            }
        }
        td->next = memPool->freeHcIsoTdList;
        memPool->freeHcIsoTdList = td;
    }
}

int addTimerCallback(TimerCb *cb, void (*proc)(void *), void *arg, int delay) {
    TimerCb *pos;

    if (cb->isActive) {
        return -1;
    }

    cb->isActive = 1;
    if (delay > 0) {
        delay--;
    }

    cb->callbackProc = proc;
    cb->callbackArg = arg;

    for (pos = memPool->timerListStart; pos != NULL; pos = pos->next) {
        if (delay < pos->delayCount) {
            break;
        }
        delay -= pos->delayCount;
    }

    if (pos != NULL) {
        if ((cb->prev = pos->prev) != NULL) {
            cb->prev->next = cb;
        } else {
            memPool->timerListStart = cb;
        }
        cb->next = pos;
        pos->prev = cb;
        pos->delayCount -= delay;
    } else {
        if ((cb->prev = memPool->timerListEnd) != NULL) {
            cb->prev->next = cb;
        } else {
            memPool->timerListStart = cb;
        }
        memPool->timerListEnd = cb;
        cb->next = NULL;
    }

    cb->delayCount = delay;
    memPool->ohciRegs->HcInterruptEnable = OHCI_INT_SF;
    return 0;
}

int cancelTimerCallback(TimerCb *cb) {
    if (!cb->isActive) {
        return -1;
    }

    (cb->next ? cb->next->prev : memPool->timerListEnd) = cb->prev;
    (cb->prev ? cb->prev->next : memPool->timerListStart) = cb->next;

    cb->isActive = 0;
    cb->prev = NULL;
    cb->next = NULL;
    return 0;
}

static void handleTimerList(void) {
    TimerCb *timer = memPool->timerListStart;

    if (timer != NULL) {
        if (timer->delayCount > 0) {
            timer->delayCount--;
        }

        while ((timer = memPool->timerListStart) != NULL && timer->delayCount <= 0) {
            if ((memPool->timerListStart = timer->next) != NULL) {
                timer->next->prev = NULL;
            } else {
                memPool->timerListEnd = NULL;
            }
            timer->prev = NULL;
            timer->next = NULL;
            timer->isActive = 0;
            timer->callbackProc(timer->callbackArg);
        }
    }

    if (memPool->timerListStart == NULL) {
        memPool->ohciRegs->HcInterruptDisable = OHCI_INT_SF;
    }
}

static void addToHcEdList(int type, HcEd *ed) {
    ed->next = memPool->hcEdBuf[type].next;
    memPool->hcEdBuf[type].next = ed;
}

static void removeHcEdFromList(int type, HcEd *ed) {
    HcEd *cur;

    for (cur = &memPool->hcEdBuf[type]; cur->next != NULL; cur = cur->next) {
        if (cur->next == ed) {
            cur->next = cur->next->next;
            return;
        }
    }
}

Endpoint *openDeviceEndpoint(Device *dev, UsbEndpointDescriptor *desc, int alignFlag) {
    Endpoint *ep;
    HcEd *hcEd;
    void *td = NULL;
    int epType = 0;
    int maxPkt;

    ep = allocEndpointForDevice(dev, alignFlag);
    if (ep == NULL) {
        return NULL;
    }

    hcEd = ep->hcEd;
    if (desc == NULL) {
        hcEd->hcArea = dev->isLowSpeedDevice ? 0x00082000 : 0x00080000;
        epType = TYPE_CONTROL;
    } else {
        maxPkt = desc->wMaxPacketSize[0] + (desc->wMaxPacketSize[1] << 8);
        switch (desc->bmAttributes & USB_ENDPOINT_TYPE_MASK) {
        case USB_ENDPOINT_TYPE_CONTROL:
            epType = TYPE_CONTROL;
            if (!alignFlag && maxPkt >= 63) {
                maxPkt = 62;
            }
            break;
        case USB_ENDPOINT_TYPE_ISOCHRONOUS:
            epType = TYPE_ISOCHRON;
            td = allocIsoTd();
            if (td == NULL) {
                return freeEndpoint(dev, ep);
            }
            break;
        case USB_ENDPOINT_TYPE_BULK:
            epType = TYPE_BULK;
            if (!(desc->bEndpointAddress & USB_ENDPOINT_DIR_IN) && !alignFlag && maxPkt >= 63) {
                maxPkt = 62;
            }
            break;
        case USB_ENDPOINT_TYPE_INTERRUPT:
            if (desc->bInterval >= 32) {
                epType = 31;
            } else if (desc->bInterval >= 16) {
                epType = 15;
            } else if (desc->bInterval >= 8) {
                epType = 7;
            } else if (desc->bInterval >= 4) {
                epType = 3;
            } else if (desc->bInterval >= 2) {
                epType = 1;
            } else {
                epType = 0;
            }
            if (!(desc->bEndpointAddress & USB_ENDPOINT_DIR_IN) && !alignFlag && maxPkt >= 63) {
                maxPkt = 62;
            }
            break;
        }

        {
            u_int flags = (maxPkt << 16) & 0x07ff0000;
            u_int hcArea;
            if (epType == TYPE_ISOCHRON) {
                flags |= OHCI_ED_ISO;
            }
            hcArea = flags;
            if (dev->isLowSpeedDevice) {
                hcArea |= OHCI_ED_LOWSPEED;
            }
            hcEd->hcArea = hcArea |
                           ((desc->bEndpointAddress & USB_ENDPOINT_DIR_IN) ? OHCI_ED_DIR_IN : OHCI_ED_DIR_OUT) |
                           ((desc->bEndpointAddress & 0x1f) << 7) |
                           (dev->functionAddress & 0x7f);
        }
    }

    ep->endpointType = epType;
    if (td == NULL) {
        td = allocTd();
        if (td == NULL) {
            return freeEndpoint(dev, ep);
        }
    }

    hcEd->tdHead = td;
    hcEd->tdTail = td;
    addToHcEdList(epType, hcEd);
    return ep;
}

static void killEndpoint(void *arg) {
    Endpoint *ep = (Endpoint *)arg;
    HcEd *hcEd = ep->hcEd;
    IoRequest *req;
    int i;

    if (ep->endpointType == TYPE_ISOCHRON) {
        for (i = 0; i < usbConfig.maxIsoTransfDesc; i++) {
            req = memPool->hcIsoTdToIoReqLUT[i];
            if (req != NULL && req->correspEndpoint == ep) {
                freeIoRequest(req);
                memPool->hcIsoTdToIoReqLUT[i] = NULL;
                freeIsoTd(memPool->hcIsoTdBuf + i);
            }
        }
        freeIsoTd((HcIsoTd *)hcEd->tdTail);
        hcEd->tdTail = NULL;
    } else {
        for (i = 0; i < usbConfig.maxTransfDesc; i++) {
            req = memPool->hcTdToIoReqLUT[i];
            if (req != NULL && req->correspEndpoint == ep) {
                freeIoRequest(req);
                memPool->hcTdToIoReqLUT[i] = NULL;
                freeTd(memPool->hcTdBuf + i);
            }
        }
        freeTd((HcTd *)hcEd->tdTail);
        hcEd->tdTail = NULL;
    }

    hcEd->tdHead = NULL;

    while ((req = ep->ioReqListStart) != NULL) {
        (req->next ? req->next->prev : ep->ioReqListEnd) = req->prev;
        (req->prev ? req->prev->next : ep->ioReqListStart) = req->next;
        freeIoRequest(req);
    }

    if (ep->inTdQueue != 0) {
        (ep->busyNext ? ep->busyNext->busyPrev : memPool->tdQueueEnd) = ep->busyPrev;
        (ep->busyPrev ? ep->busyPrev->busyNext : memPool->tdQueueStart) = ep->busyNext;
        ep->inTdQueue = 0;
    }

    if ((ep->prev = memPool->freeEpListEnd) != NULL) {
        ep->prev->next = ep;
    } else {
        memPool->freeEpListStart = ep;
    }
    ep->next = NULL;
    memPool->freeEpListEnd = ep;
}

int removeEndpointFromDevice(Device *dev, Endpoint *ep) {
    ep->hcEd->hcArea |= OHCI_ED_SKIP;
    removeHcEdFromList(ep->endpointType, ep->hcEd);

    (ep->next ? ep->next->prev : dev->endpointListEnd) = ep->prev;
    (ep->prev ? ep->prev->next : dev->endpointListStart) = ep->next;

    ep->correspDevice = NULL;
    addTimerCallback(&ep->timer, killEndpoint, ep, 200);
    return 0;
}

static int enqueueControlTd(Endpoint *ep) {
    HcEd *hcEd = ep->hcEd;
    HcTd *setupTd;
    HcTd *dataTd;
    HcTd *statusTd;
    HcTd *nextTd;
    IoRequest *req;

    if (hcEd->tdTail == NULL || ((u_int)hcEd->tdHead & 1) || (hcEd->hcArea & OHCI_ED_SKIP)) {
        if (ep->inTdQueue != 0) {
            (ep->busyNext ? ep->busyNext->busyPrev : memPool->tdQueueEnd) = ep->busyPrev;
            (ep->busyPrev ? ep->busyPrev->busyNext : memPool->tdQueueStart) = ep->busyNext;
            ep->inTdQueue = 0;
        }
        return 0;
    }

    req = ep->ioReqListStart;
    dataTd = NULL;
    if (req == NULL) {
        if (ep->inTdQueue != 0) {
            (ep->busyNext ? ep->busyNext->busyPrev : memPool->tdQueueEnd) = ep->busyPrev;
            (ep->busyPrev ? ep->busyPrev->busyNext : memPool->tdQueueStart) = ep->busyNext;
            ep->inTdQueue = 0;
        }
        return 0;
    }

    setupTd = (HcTd *)hcEd->tdTail;
    if (req->destPtr != NULL && (int)req->length > 0) {
        dataTd = allocTd();
        if (dataTd == NULL) {
            if (ep->inTdQueue == 0) {
                if ((ep->busyPrev = memPool->tdQueueEnd) != NULL) {
                    ep->busyPrev->busyNext = ep;
                } else {
                    memPool->tdQueueStart = ep;
                }
                ep->busyNext = NULL;
                memPool->tdQueueEnd = ep;
                ep->inTdQueue = 1;
            }
            return 0;
        }
    }

    statusTd = allocTd();
    nextTd = allocTd();
    if (statusTd == NULL || nextTd == NULL) {
        freeTd(dataTd);
        freeTd(statusTd);
        freeTd(nextTd);
        if (ep->inTdQueue == 0) {
            if ((ep->busyPrev = memPool->tdQueueEnd) != NULL) {
                ep->busyPrev->busyNext = ep;
            } else {
                memPool->tdQueueStart = ep;
            }
            ep->busyNext = NULL;
            memPool->tdQueueEnd = ep;
            ep->inTdQueue = 1;
        }
        return 0;
    }

    (req->next ? req->next->prev : ep->ioReqListEnd) = req->prev;
    (req->prev ? req->prev->next : ep->ioReqListStart) = req->next;

    {
        UsbDeviceRequest *devReq = &req->devReq;
        setupTd->hcArea = 0xe2e00000;
        setupTd->curBufPtr = devReq;
        setupTd->next = (dataTd != NULL) ? dataTd : statusTd;
        setupTd->bufferEnd = (u_char *)devReq + sizeof(UsbDeviceRequest) - 1;
        memPool->hcTdToIoReqLUT[setupTd - memPool->hcTdBuf] = req;

        if (dataTd != NULL) {
            dataTd->hcArea = ((devReq->bmRequestType & USB_DIR_IN) == 0) ? 0xe3ec0000 : 0xe3f40000;
            dataTd->curBufPtr = req->destPtr;
            dataTd->next = statusTd;
            dataTd->bufferEnd = (u_char *)req->destPtr + req->length - 1;
            memPool->hcTdToIoReqLUT[dataTd - memPool->hcTdBuf] = req;
        }

        statusTd->hcArea = ((devReq->bmRequestType & USB_DIR_IN) == 0) ? 0xe3100000 : 0xe3080000;
        statusTd->curBufPtr = NULL;
        statusTd->next = nextTd;
        statusTd->bufferEnd = NULL;
        memPool->hcTdToIoReqLUT[statusTd - memPool->hcTdBuf] = req;
    }

    hcEd->tdTail = nextTd;
    memPool->ohciRegs->HcCommandStatus |= OHCI_COM_CLF;

    if (ep->ioReqListStart == NULL && ep->inTdQueue != 0) {
        (ep->busyNext ? ep->busyNext->busyPrev : memPool->tdQueueEnd) = ep->busyPrev;
        (ep->busyPrev ? ep->busyPrev->busyNext : memPool->tdQueueStart) = ep->busyNext;
        ep->inTdQueue = 0;
    }

    return 1;
}

static int enqueueIsoTd(Endpoint *ep) {
    HcEd *hcEd = ep->hcEd;
    HcIsoTd *curTd;
    HcIsoTd *nextTd;
    IoRequest *req;
    u_int frameNum;

    if (hcEd->tdTail == NULL || ((u_int)hcEd->tdHead & 1) || (hcEd->hcArea & OHCI_ED_SKIP)) {
        if (ep->inTdQueue != 0) {
            (ep->busyNext ? ep->busyNext->busyPrev : memPool->tdQueueEnd) = ep->busyPrev;
            (ep->busyPrev ? ep->busyPrev->busyNext : memPool->tdQueueStart) = ep->busyNext;
            ep->inTdQueue = 0;
        }
        return 0;
    }

    req = ep->ioReqListStart;
    if (req == NULL) {
        if (ep->inTdQueue != 0) {
            (ep->busyNext ? ep->busyNext->busyPrev : memPool->tdQueueEnd) = ep->busyPrev;
            (ep->busyPrev ? ep->busyPrev->busyNext : memPool->tdQueueStart) = ep->busyNext;
            ep->inTdQueue = 0;
        }
        return 0;
    }

    curTd = (HcIsoTd *)hcEd->tdTail;
    nextTd = allocIsoTd();
    if (nextTd == NULL) {
        if (ep->inTdQueue == 0) {
            LIST_APPEND(memPool->tdQueueStart, memPool->tdQueueEnd, ep, busyNext, busyPrev);
            ep->inTdQueue = 2;
        }
        return 0;
    }

    (req->next ? req->next->prev : ep->ioReqListEnd) = req->prev;
    (req->prev ? req->prev->next : ep->ioReqListStart) = req->next;

    if (((u_int)hcEd->tdHead & ~0xf) == (u_int)hcEd->tdTail) {
        frameNum = memPool->hcHCCA->FrameNumber + 2;
    } else {
        frameNum = (u_short)ep->isochronLastFrameNum;
    }
    frameNum += (u_short)req->waitFrames;
    ep->isochronLastFrameNum = (frameNum & 0xffff) + 1;

    curTd->hcArea = (frameNum & 0xffff) | 0xe0000000;
    curTd->bufferPage0 = (void *)((u_int)req->destPtr & ~0xfff);
    curTd->next = nextTd;
    curTd->bufferEnd = (req->destPtr != NULL && (int)req->length > 0)
        ? ((u_char *)req->destPtr + req->length - 1) : NULL;
    curTd->psw[0] = 0xe000 | ((u_int)req->destPtr & 0xfff);
    memPool->hcIsoTdToIoReqLUT[curTd - memPool->hcIsoTdBuf] = req;

    hcEd->tdTail = nextTd;

    if (ep->ioReqListStart == NULL && ep->inTdQueue != 0) {
        (ep->busyNext ? ep->busyNext->busyPrev : memPool->tdQueueEnd) = ep->busyPrev;
        (ep->busyPrev ? ep->busyPrev->busyNext : memPool->tdQueueStart) = ep->busyNext;
        ep->inTdQueue = 0;
    }

    return 1;
}

static int enqueueGeneralTd(Endpoint *ep) {
    HcEd *hcEd = ep->hcEd;
    HcTd *curTd;
    HcTd *nextTd;
    IoRequest *req;

    if (hcEd->tdTail == NULL || ((u_int)hcEd->tdHead & 1) || (hcEd->hcArea & OHCI_ED_SKIP)) {
        if (ep->inTdQueue != 0) {
            (ep->busyNext ? ep->busyNext->busyPrev : memPool->tdQueueEnd) = ep->busyPrev;
            (ep->busyPrev ? ep->busyPrev->busyNext : memPool->tdQueueStart) = ep->busyNext;
            ep->inTdQueue = 0;
        }
        return 0;
    }

    req = ep->ioReqListStart;
    if (req == NULL) {
        if (ep->inTdQueue != 0) {
            (ep->busyNext ? ep->busyNext->busyPrev : memPool->tdQueueEnd) = ep->busyPrev;
            (ep->busyPrev ? ep->busyPrev->busyNext : memPool->tdQueueStart) = ep->busyNext;
            ep->inTdQueue = 0;
        }
        return 0;
    }

    curTd = (HcTd *)hcEd->tdTail;
    nextTd = allocTd();
    if (nextTd == NULL) {
        if (ep->inTdQueue == 0) {
            LIST_APPEND(memPool->tdQueueStart, memPool->tdQueueEnd, ep, busyNext, busyPrev);
            ep->inTdQueue = 1;
        }
        return 0;
    }

    (req->next ? req->next->prev : ep->ioReqListEnd) = req->prev;
    (req->prev ? req->prev->next : ep->ioReqListStart) = req->next;

    curTd->hcArea = 0xe01c0000;
    curTd->curBufPtr = req->destPtr;
    curTd->next = nextTd;
    curTd->bufferEnd = (req->destPtr != NULL && (int)req->length > 0)
        ? ((u_char *)req->destPtr + req->length - 1) : NULL;
    memPool->hcTdToIoReqLUT[curTd - memPool->hcTdBuf] = req;

    hcEd->tdTail = nextTd;
    if (ep->endpointType == TYPE_BULK) {
        memPool->ohciRegs->HcCommandStatus |= OHCI_COM_BLF;
    }

    if (ep->ioReqListStart == NULL && ep->inTdQueue != 0) {
        (ep->busyNext ? ep->busyNext->busyPrev : memPool->tdQueueEnd) = ep->busyPrev;
        (ep->busyPrev ? ep->busyPrev->busyNext : memPool->tdQueueStart) = ep->busyNext;
        ep->inTdQueue = 0;
    }

    return 1;
}

int handleIoReqList(Endpoint *ep) {
    if (ep->endpointType == TYPE_CONTROL) {
        return enqueueControlTd(ep);
    } else if (ep->endpointType == TYPE_ISOCHRON) {
        return enqueueIsoTd(ep);
    } else {
        return enqueueGeneralTd(ep);
    }
}

int hubResetDevicePrepare(Device *dev) {
    if (memPool->delayResets) {
        dev->deviceStatus = DEVICE_RESETWAITING;
        return 0;
    }

    memPool->delayResets = 1;
    dev->deviceStatus = DEVICE_RESETTING;
    dev->resetFlag = 1;

    if (dev->parent == memPool->deviceTreeRoot) {
        memPool->ohciRegs->HcRhPortStatus[dev->attachedToPortNo - 1] = 0x10;
    } else {
        hubResetDevice(dev);
    }
    return 1;
}

static int checkDelayedResets(Device *tree) {
    Device *dev;

    for (dev = tree->childListStart; dev != NULL; dev = dev->next) {
        if (dev->deviceStatus == DEVICE_RESETWAITING) {
            hubResetDevicePrepare(dev);
            return 1;
        }
#ifdef VERSION_JP
        if (dev->childListStart != NULL && dev->deviceStatus == DEVICE_CONFIGURED) {
#else
        if (dev->childListStart != NULL &&
            (dev->deviceStatus == DEVICE_CONFIGURED || dev->deviceStatus == DEVICE_READY)) {
#endif
            if (checkDelayedResets(dev) != 0) {
                return 1;
            }
        }
    }
    return 0;
}

int hubTimedSetFuncAddress(Device *dev) {
    memPool->delayResets = 0;
    dev->resetFlag = 0;
    checkDelayedResets(memPool->deviceTreeRoot);
    return 0;
}

static void rootHubTimedResetCallback(void *arg) {
    hubResetDevicePrepare((Device *)arg);
}

static int handleRhsc(void) {
    Device *port = memPool->deviceTreeRoot->childListStart;
    volatile u_int *portReg = &memPool->ohciRegs->HcRhPortStatus[0];
    Device *next;
    u_int status;

    while (port != NULL) {
        next = port->next;
        status = *portReg;
        *portReg = 0x001f0000;

        if (!(status & 1)) {
            flushPort(port);
        } else {
            if (port->deviceStatus >= DEVICE_RESETPENDING && (status & 0x00010000)) {
                flushPort(port);
            }
            switch (port->deviceStatus) {
            case DEVICE_CONNECTED:
                if (status & 1) {
                    port->deviceStatus = DEVICE_RESETPENDING;
                    addTimerCallback(&port->timer, rootHubTimedResetCallback, port, 501);
                }
                break;
            case DEVICE_RESETTING:
                if (!(status & 0x10)) {
                    port->deviceStatus = DEVICE_ALLOCATING;
                    port->isLowSpeedDevice = (status >> 9) & 1;
                    if (openDeviceEndpoint(port, NULL, 0) != NULL) {
                        hubResetDeviceComplete(port);
                    }
                }
                break;
            }
        }
        port = next;
        portReg++;
    }

    return 0;
}

static void checkTdQueue(void) {
    Endpoint *ep;

    if (memPool->freeHcTdList == NULL) {
        return;
    }
    for (ep = memPool->tdQueueStart; ep != NULL; ep = ep->busyNext) {
        if (ep->inTdQueue == 1) {
            handleIoReqList(ep);
            return;
        }
    }
}

typedef struct {
    IoRequest *start;
    IoRequest *end;
} IoReqList;

static inline IoRequest *getTdIoReq(HcTd *td) {
    IoRequest **slot = memPool->hcTdToIoReqLUT + (td - memPool->hcTdBuf);
    IoRequest *req = *slot;
    *slot = NULL;
    return req;
}

static inline IoRequest *getIsoTdIoReq(HcIsoTd *td) {
    IoRequest **slot = memPool->hcIsoTdToIoReqLUT + (td - memPool->hcIsoTdBuf);
    IoRequest *req = *slot;
    *slot = NULL;
    return req;
}

static void processDoneQueue_GenTd(HcTd *td) {
    IoReqList doneList;
    u_int hcArea;
    void *curBuf;
    void *bufEnd;
    u_int condCode;
    IoRequest *req;
    IoRequest *pos;
    HcEd *hcEd;
    HcTd *nextTd;

    doneList.end = NULL;
    doneList.start = NULL;

    hcArea = td->hcArea;
    curBuf = td->curBufPtr;
    bufEnd = td->bufferEnd;
    condCode = hcArea >> 28;

    req = getTdIoReq(td);
    if (req == NULL) {
        return;
    }

    freeTd(td);

    if (bufEnd != NULL && (hcArea & 0x00180000)) {
        if (curBuf != NULL) {
            req->transferedBytes = (u_char *)curBuf - (u_char *)req->destPtr;
        } else {
            req->transferedBytes = req->length;
        }
    }

    if (req->resultCode == USB_RC_OK) {
        req->resultCode = condCode;
    }

    if (condCode != USB_RC_OK || (td->hcArea & 0x00e00000) != 0x00e00000) {
        LIST_APPEND(doneList.start, doneList.end, req, next, prev);
    }

    if (condCode != USB_RC_OK) {
        hcEd = req->correspEndpoint->hcEd;
        if ((u_int)hcEd->tdHead & 1) {
            td = (HcTd *)((u_int)hcEd->tdHead & ~0xf);
            while (td != NULL && td != (HcTd *)hcEd->tdTail) {
                nextTd = td->next;
                freeTd(td);
                req = getTdIoReq(td);
                if (req != NULL) {
                    for (pos = doneList.start; pos != NULL; pos = pos->next) {
                        if (pos == req) {
                            break;
                        }
                    }
                    if (pos == NULL) {
                        req->resultCode = USB_RC_ABORTED;
                        LIST_APPEND(doneList.start, doneList.end, req, next, prev);
                    }
                }
                td = nextTd;
            }
            hcEd->tdHead = hcEd->tdTail;
        }
    }

    for (req = doneList.start; req != NULL; req = pos) {
        pos = req->next;
        req->busyFlag = 0;
        if (req->correspEndpoint->correspDevice == NULL) {
            freeIoRequest(req);
        } else if (req->callbackProc != NULL) {
            req->callbackProc(req);
        }
    }

    checkTdQueue();
}

static void checkIsoTdQueue(void) {
    Endpoint *ep;

    if (memPool->freeHcIsoTdList == NULL) {
        return;
    }
    for (ep = memPool->tdQueueStart; ep != NULL; ep = ep->busyNext) {
        if (ep->inTdQueue == 2) {
            handleIoReqList(ep);
            return;
        }
    }
}

static void processDoneQueue_IsoTd(HcIsoTd *td) {
    IoReqList doneList;
    u_int condCode;
    u_short psw;
    u_int pswCond;
    u_int pswSize;
    IoRequest *req;
    IoRequest *pos;
    HcEd *hcEd;
    HcIsoTd *nextTd;

    doneList.end = NULL;
    doneList.start = NULL;

    condCode = td->hcArea >> 28;
    psw = td->psw[0];
    pswCond = psw >> 12;
    pswSize = psw & 0x7ff;

    req = getIsoTdIoReq(td);
    if (req == NULL) {
        return;
    }

    freeIsoTd(td);

    req->transferedBytes = 0;
    req->resultCode = condCode | (pswCond << 4);
    if (condCode == USB_RC_OK && (pswCond == USB_RC_OK || pswCond == USB_RC_DATAUNDER)) {
        if ((req->correspEndpoint->hcEd->hcArea & OHCI_ED_DIR_MASK) == OHCI_ED_DIR_IN) {
            req->transferedBytes = pswSize;
        } else {
            req->transferedBytes = req->length;
        }
    }

    LIST_APPEND(doneList.start, doneList.end, req, next, prev);

    hcEd = req->correspEndpoint->hcEd;
    if ((u_int)hcEd->tdHead & 1) {
        td = (HcIsoTd *)((u_int)hcEd->tdHead & ~0xf);
        while (td != NULL && td != (HcIsoTd *)hcEd->tdTail) {
            nextTd = td->next;
            freeIsoTd(td);
            req = getIsoTdIoReq(td);
            if (req != NULL) {
                for (pos = doneList.start; pos != NULL; pos = pos->next) {
                    if (pos == req) {
                        break;
                    }
                }
                if (pos == NULL) {
                    req->resultCode = USB_RC_ABORTED;
                    LIST_APPEND(doneList.start, doneList.end, req, next, prev);
                }
            }
            td = nextTd;
        }
        hcEd->tdHead = hcEd->tdTail;
    }

    for (req = doneList.start; req != NULL; req = pos) {
        pos = req->next;
        req->busyFlag = 0;
        if (req->correspEndpoint->correspDevice == NULL) {
            freeIoRequest(req);
        } else if (req->callbackProc != NULL) {
            req->callbackProc(req);
        }
    }

    checkIsoTdQueue();
}

int hcdProcessIntr(void) {
    volatile OhciRegs *ohciRegs = memPool->ohciRegs;
    volatile HcHcca *hcHCCA = memPool->hcHCCA;
    u_int intr;
    HcTd *doneHead;
    HcTd *revList;
    HcTd *cur;

    memPool->intrCount++;
    intr = ohciRegs->HcInterruptStatus & ohciRegs->HcInterruptEnable;

    if (intr & OHCI_INT_SO) {
        ohciRegs->HcInterruptStatus |= OHCI_INT_SO;
        intr &= ~OHCI_INT_SO;
        memPool->intrSO++;
    }

    doneHead = (HcTd *)((u_int)hcHCCA->DoneHead & ~0xf);
    if (doneHead != NULL) {
        hcHCCA->DoneHead = NULL;
        ohciRegs->HcInterruptStatus |= OHCI_INT_WDH;

        revList = NULL;
        while (doneHead != NULL) {
            cur = doneHead;
            doneHead = cur->next;
            cur->next = revList;
            revList = cur;
        }

        while (revList != NULL) {
            cur = revList->next;
            if (revList >= memPool->hcTdBuf && revList < memPool->hcTdBufEnd) {
                processDoneQueue_GenTd(revList);
            } else if ((HcIsoTd *)revList >= memPool->hcIsoTdBuf &&
                       (HcIsoTd *)revList < memPool->hcIsoTdBufEnd) {
                processDoneQueue_IsoTd((HcIsoTd *)revList);
            }
            revList = cur;
        }

        intr &= ~OHCI_INT_WDH;
        memPool->intrWDH++;
    }

    if (intr & OHCI_INT_SF) {
        ohciRegs->HcInterruptStatus |= OHCI_INT_SF;
        handleTimerList();
        intr &= ~OHCI_INT_SF;
        memPool->intrSF++;
    }

    if (intr & OHCI_INT_RD) {
        ohciRegs->HcInterruptStatus |= OHCI_INT_RD;
        intr &= ~OHCI_INT_RD;
        memPool->intrRD++;
    }

    if (intr & OHCI_INT_UE) {
        ohciRegs->HcInterruptStatus |= OHCI_INT_UE;
        intr &= ~OHCI_INT_UE;
        memPool->intrUE++;
    }

    if (intr & OHCI_INT_FNO) {
        ohciRegs->HcInterruptStatus |= OHCI_INT_FNO;
        intr &= ~OHCI_INT_FNO;
        memPool->intrFNO++;
    }

    if (intr & OHCI_INT_RHSC) {
        ohciRegs->HcInterruptStatus |= OHCI_INT_RHSC;
        handleRhsc();
        intr &= ~OHCI_INT_RHSC;
        memPool->intrRHSC++;
    }

    if (intr & OHCI_INT_OC) {
        ohciRegs->HcInterruptStatus |= OHCI_INT_OC;
        intr &= ~OHCI_INT_OC;
        memPool->intrOC++;
    }

    if (intr & ~OHCI_INT_MIE) {
        ohciRegs->HcInterruptDisable = intr;
    }

    return 0;
}

static inline void busDelay(int count) {
    do {
        __asm__ volatile ("lw $0, 0xbfc00000");
    } while (count-- > 0);
}

void hcdEnableIntr(void) {
    volatile OhciRegs *ohciRegs = memPool->ohciRegs;

    ohciRegs->HcInterruptDisable = OHCI_INT_MIE;
    busDelay(0);
    ohciRegs->HcInterruptEnable = OHCI_INT_MIE;
}

static int ohciReset(volatile OhciRegs *ohciRegs) {
    int i;

    ohciRegs->HcInterruptDisable = ~0U;
    ohciRegs->HcCommandStatus = OHCI_COM_HCR;
    ohciRegs->HcControl = 0;

    i = 0;
    while (ohciRegs->HcCommandStatus & OHCI_COM_HCR) {
        if (++i >= 1000) {
            return -1;
        }
        busDelay(0);
    }
    return 0;
}

int initHcdStructs(void) {
    volatile OhciRegs *ohciRegs = (volatile OhciRegs *)0xbf801600;
    u_int memSize;
    u_char *memBuf;
    HcHcca *hcca;
    HcIsoTd *isoTdBuf;
    HcTd *tdBuf;
    HcEd *epHcEdBuf;
    HcEd *skelEdBuf;
    MemoryPool *pool;
    Endpoint *epBuf;
    Device *devBuf;
    IoRequest *ioReqBuf;
    IoRequest **isoTdLut;
    IoRequest **tdLut;
    u_char *descBuf;
    int i;

    if (ohciReset(ohciRegs) < 0) {
        return -1;
    }

    *(volatile u_int *)0xbf801570 |= 0x08000000;
    *(volatile u_int *)0xbf801680 = 1;

    memSize = sizeof(HcHcca) + 32 +
              usbConfig.maxIsoTransfDesc * sizeof(HcIsoTd) +
              usbConfig.maxTransfDesc * sizeof(HcTd) +
              usbConfig.maxEndpoints * sizeof(HcEd) +
              66 * sizeof(HcEd) +
              sizeof(MemoryPool) +
              usbConfig.maxEndpoints * sizeof(Endpoint) +
              usbConfig.maxDevices * sizeof(Device) +
              usbConfig.maxIoReqs * sizeof(IoRequest) +
              usbConfig.maxIsoTransfDesc * sizeof(IoRequest *) +
              usbConfig.maxTransfDesc * sizeof(IoRequest *) +
              usbConfig.maxStaticDescSize * usbConfig.maxDevices;

    memBuf = (u_char *)usbdAlloc(memSize);
    if (memBuf == NULL) {
        return -1;
    }
    if ((u_int)memBuf & 0xff) {
        usbdFree(memBuf);
        return -1;
    }

    bzero(memBuf, memSize);

    hcca = (HcHcca *)memBuf;
    memBuf = (u_char *)(((u_int)memBuf + sizeof(HcHcca) + 31) & ~31);
    isoTdBuf = (HcIsoTd *)memBuf;
    memBuf += usbConfig.maxIsoTransfDesc * sizeof(HcIsoTd);
    tdBuf = (HcTd *)memBuf;
    memBuf += usbConfig.maxTransfDesc * sizeof(HcTd);
    epHcEdBuf = (HcEd *)memBuf;
    memBuf += usbConfig.maxEndpoints * sizeof(HcEd);
    skelEdBuf = (HcEd *)memBuf;
    memBuf += 66 * sizeof(HcEd);
    pool = (MemoryPool *)memBuf;
    memBuf += sizeof(MemoryPool);
    epBuf = (Endpoint *)memBuf;
    memBuf += usbConfig.maxEndpoints * sizeof(Endpoint);
    devBuf = (Device *)memBuf;
    memBuf += usbConfig.maxDevices * sizeof(Device);
    ioReqBuf = (IoRequest *)memBuf;
    memBuf += usbConfig.maxIoReqs * sizeof(IoRequest);
    memPool = pool;
    usbConfig.memPool = pool;
    isoTdLut = (IoRequest **)memBuf;
    memBuf += usbConfig.maxIsoTransfDesc * sizeof(IoRequest *);
    tdLut = (IoRequest **)memBuf;
    memBuf += usbConfig.maxTransfDesc * sizeof(IoRequest *);
    descBuf = memBuf;

    usbConfig.curMemSize += memSize;
    ((UsbdConfig **)isoTdBuf)[-1] = &usbConfig;

    pool->ohciRegs = ohciRegs;
    pool->hcHCCA = (volatile HcHcca *)(((u_int)hcca & 0x1fffffff) | 0xa0000000);
    pool->hcEdBuf = skelEdBuf;
    pool->hcIsoTdToIoReqLUT = isoTdLut;
    pool->hcTdToIoReqLUT = tdLut;
    pool->endpointBuf = epBuf;

    for (i = 0; i < usbConfig.maxEndpoints; i++) {
        epBuf->id = i;
        epBuf->hcEd = epHcEdBuf++;
        if ((epBuf->prev = pool->freeEpListEnd) != NULL) {
            epBuf->prev->next = epBuf;
        } else {
            pool->freeEpListStart = epBuf;
        }
        epBuf->next = NULL;
        pool->freeEpListEnd = epBuf;
        epBuf++;
    }

    memPool->tdQueueEnd = NULL;
    memPool->tdQueueStart = NULL;
    memPool->deviceTreeBuf = devBuf;

    for (i = 0; i < usbConfig.maxDevices; i++) {
        devBuf->functionAddress = (u_char)i;
        devBuf->id = (u_char)i;
        devBuf->staticDeviceDescPtr = descBuf;
        descBuf += usbConfig.maxStaticDescSize;
        devBuf->prev = memPool->freeDeviceListEnd;
        do {
            if (devBuf->prev != NULL) {
                devBuf->prev->next = devBuf;
            } else {
                memPool->freeDeviceListStart = devBuf;
            }
        } while (0);
        devBuf->next = NULL;
        memPool->freeDeviceListEnd = devBuf;
        devBuf++;
    }

    memPool->deviceTreeRoot = attachChildDevice(NULL, 0);
    attachChildDevice(memPool->deviceTreeRoot, 1);
    attachChildDevice(memPool->deviceTreeRoot, 2);

    memPool->ioReqBufPtr = ioReqBuf;
    for (i = 0; i < usbConfig.maxIoReqs; i++) {
        ioReqBuf->id = i;
        if ((ioReqBuf->prev = memPool->freeIoReqListEnd) != NULL) {
            ioReqBuf->prev->next = ioReqBuf;
        } else {
            memPool->freeIoReqList = ioReqBuf;
        }
        ioReqBuf->next = NULL;
        memPool->freeIoReqListEnd = ioReqBuf;
        ioReqBuf++;
    }

    memPool->freeHcTdList = tdBuf;
    memPool->hcTdBuf = tdBuf;
    memPool->hcTdBufEnd = tdBuf + usbConfig.maxTransfDesc;
    for (i = 0; i < usbConfig.maxTransfDesc - 1; i++) {
        tdBuf->next = tdBuf + 1;
        tdBuf++;
    }

    memPool->freeHcIsoTdList = isoTdBuf;
    memPool->hcIsoTdBuf = isoTdBuf;
    memPool->hcIsoTdBufEnd = isoTdBuf + usbConfig.maxIsoTransfDesc;
    for (i = 0; i < usbConfig.maxIsoTransfDesc - 1; i++) {
        isoTdBuf->next = isoTdBuf + 1;
        isoTdBuf++;
    }

    epHcEdBuf = skelEdBuf;
    for (i = 0; i < 63; i++) {
        epHcEdBuf->hcArea = OHCI_ED_SKIP;
        if (i > 0) {
            epHcEdBuf->next = &skelEdBuf[(i - 1) >> 1];
        } else {
            epHcEdBuf->next = NULL;
        }
        {
            int idx = i - 31;
            if (idx >= 0) {
                int rev = ((idx & 1) << 4) + ((idx & 2) << 2) + (idx & 4) +
                          ((idx & 8) >> 2) + ((idx & 16) >> 4);
                hcca->InterruptTable[rev] = epHcEdBuf;
            }
        }
        epHcEdBuf++;
    }
    epHcEdBuf->hcArea = OHCI_ED_SKIP;
    ohciRegs->HcControlHeadEd = (u_int)epHcEdBuf;
    epHcEdBuf++;

    epHcEdBuf->hcArea = OHCI_ED_SKIP;
    ohciRegs->HcBulkHeadEd = (u_int)epHcEdBuf;
    epHcEdBuf++;

    epHcEdBuf->hcArea = OHCI_ED_SKIP;
    skelEdBuf[0].next = epHcEdBuf;
    epHcEdBuf++;

    ohciRegs->HcHCCA = (u_int)hcca;
    ohciRegs->HcFmInterval = 0x27782edf;
    ohciRegs->HcPeriodicStart = 0x2a2f;
    ohciRegs->HcInterruptEnable = OHCI_INT_MIE | OHCI_INT_RHSC | OHCI_INT_FNO |
                                  OHCI_INT_UE | OHCI_INT_WDH | OHCI_INT_SO;
    ohciRegs->HcControl |= 0xbf;
    return 0;
}
