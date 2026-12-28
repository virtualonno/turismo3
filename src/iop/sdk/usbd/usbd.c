#include "iop/intrman.h"
#include "iop/loadcore.h"
#include "iop/sysclib.h"
#include "iop/sysmem.h"
#include "iop/thbase.h"
#include "iop/thevent.h"
#include "iop/thsemap.h"
#include "sdk/usbd/usbd_internal.h"

extern struct export_table _exp_usbd;

#ifdef VERSION_JP
char usbdIdent[16] = "PsIIusbd    2200";
#else
char usbdIdent[16] = "PsIIusbd    2240";
#endif

MODULE_ID("USB_driver", 0x0204);

typedef struct {
    int usbdSema;
    int hcdThreadId;
    int hcdEventFlag;
    int cbThreadId;
    int cbEventFlag;
} UsbdSys;

static UsbdSys usbdSys = { -1, -1, -1, -1, -1 };

typedef struct {
    IoRequest *head;
    IoRequest *tail;
} CbList;

static CbList cbList = { NULL, NULL };

typedef struct {
    const char *name;
    int *val1;
    int *val2;
} UsbdOption;

static UsbdOption optTable[] = {
    { "dev=",   &usbConfig.maxDevices,        NULL },
    { "ed=",    &usbConfig.maxEndpoints,      NULL },
    { "gtd=",   &usbConfig.maxTransfDesc,     NULL },
    { "itd=",   &usbConfig.maxIsoTransfDesc,  NULL },
    { "ioreq=", &usbConfig.maxIoReqs,         NULL },
    { "conf=",  &usbConfig.maxStaticDescSize, NULL },
    { "hub=",   &usbConfig.maxHubDevices,     NULL },
    { "port=",  &usbConfig.maxPortsPerHub,    NULL },
    { "thpri=", &usbConfig.hcdThreadPrio,     &usbConfig.cbThreadPrio },
    { NULL,     NULL,                         NULL },
};

void *usbdAlloc(u_long size) {
    int oldstat;
    void *res;

    CpuSuspendIntr(&oldstat);
    res = AllocSysMemory(ALLOC_FIRST, size, NULL);
    CpuResumeIntr(oldstat);
    return res;
}

int usbdFree(void *ptr) {
    int oldstat;
    int res;

    CpuSuspendIntr(&oldstat);
    res = FreeSysMemory(ptr);
    CpuResumeIntr(oldstat);
    return res;
}

int usbdLock(void) {
    return WaitSema(usbdSys.usbdSema);
}

int usbdUnlock(void) {
    return SignalSema(usbdSys.usbdSema);
}

int sceUsbdRegisterLdd(sceUsbdLddOps *driver) {
    int res;
    void *oldgp = SetGp();

    if (usbdLock() == 0) {
        res = doRegisterDriver(driver, oldgp);
        usbdUnlock();
    } else {
        res = USB_RC_BADCONTEXT;
    }
    ChangeGp(oldgp);
    return res;
}

int sceUsbdRegisterAutoloader(sceUsbdLddOps *driver) {
    int res;
    void *oldgp = SetGp();

    if (usbdLock() == 0) {
        res = doRegisterAutoLoader(driver, oldgp);
        usbdUnlock();
    } else {
        res = USB_RC_BADCONTEXT;
    }
    ChangeGp(oldgp);
    return res;
}

int sceUsbdUnregisterLdd(sceUsbdLddOps *driver) {
    int res;
    void *oldgp = SetGp();

    if (usbdLock() == 0) {
        res = doUnregisterDriver(driver);
        usbdUnlock();
    } else {
        res = USB_RC_BADCONTEXT;
    }
    ChangeGp(oldgp);
    return res;
}

int sceUsbdUnregisterAutoloader(void) {
    int res;
    void *oldgp = SetGp();

    if (usbdLock() == 0) {
        res = doUnregisterAutoLoader();
        usbdUnlock();
    } else {
        res = USB_RC_BADCONTEXT;
    }
    ChangeGp(oldgp);
    return res;
}

void *sceUsbdScanStaticDescriptor(int dev_id, void *data, u_char type) {
    void *res;
    void *oldgp = SetGp();

    if (usbdLock() == 0) {
#ifdef VERSION_JP
        res = doGetStaticDescriptor(dev_id, data, type);
#else
        Device *dev = fetchDeviceById(dev_id);
        if (dev == NULL || dev->deviceStatus != DEVICE_READY) {
            res = NULL;
        } else {
            res = doGetStaticDescriptor(dev_id, data, type);
        }
#endif
        usbdUnlock();
    } else {
        res = NULL;
    }
    ChangeGp(oldgp);
    return res;
}

int sceUsbdGetDeviceLocation(int dev_id, u_char *path) {
    Device *dev;
    int res;
    void *oldgp = SetGp();

    res = USB_RC_BADDEV;
    if (usbdLock() == 0) {
        dev = fetchDeviceById(dev_id);
#ifdef VERSION_JP
        if (dev != NULL) {
            res = doGetDeviceLocation(dev, path);
        }
#else
        if (dev != NULL && dev->deviceStatus == DEVICE_READY) {
            res = doGetDeviceLocation(dev, path);
        }
#endif
        usbdUnlock();
    } else {
        res = USB_RC_BADCONTEXT;
    }
    ChangeGp(oldgp);
    return res;
}

int sceUsbdSetPrivateData(int dev_id, void *data) {
    Device *dev;
    int res;
    void *oldgp = SetGp();

    res = USB_RC_BADDEV;
    if (usbdLock() == 0) {
        dev = fetchDeviceById(dev_id);
        if (dev != NULL) {
            dev->privDataField = data;
            res = USB_RC_OK;
        }
        usbdUnlock();
    } else {
        res = USB_RC_BADCONTEXT;
    }
    ChangeGp(oldgp);
    return res;
}

void *sceUsbdGetPrivateData(int dev_id) {
    Device *dev;
    void *res;
    void *oldgp = SetGp();

    res = NULL;
    if (usbdLock() == 0) {
        dev = fetchDeviceById(dev_id);
        if (dev != NULL) {
            res = dev->privDataField;
        }
        usbdUnlock();
    }
    ChangeGp(oldgp);
    return res;
}

int sceUsbdOpenPipe(int dev_id, UsbEndpointDescriptor *desc) {
    Device *dev;
    Endpoint *ep;
    int res;
    void *oldgp = SetGp();

    if (usbdLock() == 0) {
        dev = fetchDeviceById(dev_id);
        if (dev == NULL) {
            res = -1;
        } else {
            ep = doOpenEndpoint(dev, desc, 0);
            res = (ep != NULL) ? ep->id : -1;
        }
        usbdUnlock();
    } else {
        res = -1;
    }
    ChangeGp(oldgp);
    return res;
}

int sceUsbdOpenPipeAligned(int dev_id, UsbEndpointDescriptor *desc) {
    Device *dev;
    Endpoint *ep;
    int res;
    void *oldgp = SetGp();

    if (usbdLock() == 0) {
        dev = fetchDeviceById(dev_id);
        if (dev == NULL) {
            res = -1;
        } else {
            ep = doOpenEndpoint(dev, desc, 1);
            res = (ep != NULL) ? ep->id : -1;
        }
        usbdUnlock();
    } else {
        res = -1;
    }
    ChangeGp(oldgp);
    return res;
}

int sceUsbdClosePipe(int id) {
    Endpoint *ep;
    int res;
    void *oldgp = SetGp();

    if (usbdLock() == 0) {
        ep = fetchEndpointById(id);
        if (ep == NULL) {
            res = USB_RC_BADPIPE;
        } else {
            res = doCloseEndpoint(ep);
        }
        usbdUnlock();
    } else {
        res = USB_RC_BADCONTEXT;
    }
    ChangeGp(oldgp);
    return res;
}

static void signalCallbackThreadFunc(IoRequest *req) {
    int oldstat;

    CpuSuspendIntr(&oldstat);
    if ((req->prev = cbList.tail) != NULL) {
        req->prev->next = req;
    } else {
        cbList.head = req;
    }
    req->next = NULL;
    cbList.tail = req;
    CpuResumeIntr(oldstat);
    SetEventFlag(usbdSys.cbEventFlag, 1);
}

int sceUsbdTransferPipe(int id, void *data, u_int len, void *option,
                        sceUsbdDoneCallback callback, void *cbarg) {
    Endpoint *ep;
    IoRequest *req;
    UsbDeviceRequest *devReq;
    int res;
    void *oldgp = SetGp();

    if (usbdLock() != 0) {
        ChangeGp(oldgp);
        return USB_RC_BADCONTEXT;
    }

    ep = fetchEndpointById(id);
    if (ep == NULL) {
        res = USB_RC_BADPIPE;
        goto done;
    }

    if (data != NULL && (int)len > 0) {
        u_int startPage = (u_int)data >> 12;
        if ((((u_int)data + len - 1) >> 12) - startPage >= 2) {
            res = USB_RC_BADLENGTH;
            goto done;
        }
        if (ep->alignFlag && ((u_int)data & 3)) {
            res = USB_RC_BADALIGN;
            goto done;
        }
        if (ep->endpointType == TYPE_CONTROL && ((u_int)data & 3)) {
            devReq = (UsbDeviceRequest *)option;
            if (!(devReq->bmRequestType & USB_DIR_IN)) {
                if (((*(u_short *)((u_char *)ep->hcEd + 2)) & 0x7ff) == 64 && (int)len >= 63) {
                    res = USB_RC_BADALIGN;
                    goto done;
                }
            }
        }
        if (ep->endpointType == TYPE_ISOCHRON) {
            if (len > ((*(u_short *)((u_char *)ep->hcEd + 2)) & 0x7ff)) {
                res = USB_RC_BADLENGTH;
                goto done;
            }
        }
    }

    req = allocIoRequest();
    if (req == NULL) {
        res = USB_RC_IOREQ;
        goto done;
    }

    req->userCallbackArg = cbarg;
    req->userCallbackProc = callback;
    req->gpSeg = oldgp;

    switch (ep->endpointType) {
    case TYPE_CONTROL:
        devReq = (UsbDeviceRequest *)option;
        if (devReq == NULL) {
            freeIoRequest(req);
            res = USB_RC_BADOPTION;
            goto done;
        }
        if (devReq->wLength != len) {
            freeIoRequest(req);
            res = USB_RC_BADLENGTH;
            goto done;
        }
        res = doControlTransfer(
            ep,
            req,
            devReq->bmRequestType,
            devReq->bRequest,
            devReq->wValue,
            devReq->wIndex,
            devReq->wLength,
            data,
            signalCallbackThreadFunc);
        break;
    case TYPE_ISOCHRON:
        req->waitFrames = (u_int)option;
        /* fall through */
    case TYPE_BULK:
    default:
        res = attachIoReqToEndpoint(ep, req, data, len, signalCallbackThreadFunc);
        break;
    }

done:
    usbdUnlock();
    ChangeGp(oldgp);
    return res;
}

int sceUsbdChangeThreadPriority(int prio1, int prio2) {
    int res;
    void *oldgp = SetGp();

    res = 0;
    if (usbConfig.hcdThreadPrio != prio1) {
        usbConfig.hcdThreadPrio = prio1;
        res = ChangeThreadPriority(usbdSys.hcdThreadId, prio1);
        if (res != 0) {
            goto done;
        }
    }

    if (usbConfig.cbThreadPrio != prio2) {
        usbConfig.cbThreadPrio = prio2;
        res = ChangeThreadPriority(usbdSys.cbThreadId, prio2);
    }

done:
    ChangeGp(oldgp);
    return res;
}

static int usbdIntrHandler(void *arg) {
    UsbdSys *sys = (UsbdSys *)arg;
    iSetEventFlag(sys->hcdEventFlag, 1);
    return 0;
}

static void hcdIrqThread(void *arg) {
    u_long efRes;

    (void)arg;
    while (1) {
        WaitEventFlag(usbdSys.hcdEventFlag, 1, WEF_OR | WEF_CLEAR, &efRes);
        usbdLock();
        hcdProcessIntr();
        EnableIntr(IOP_IRQ_USB);
        hcdEnableIntr();
        usbdUnlock();
    }
}

static void callbackThread(void *arg) {
    IoRequest reqCopy;
    u_long efRes;
    int oldstat;
    IoRequest *req;

    (void)arg;
    while (1) {
        WaitEventFlag(usbdSys.cbEventFlag, 1, WEF_OR | WEF_CLEAR, &efRes);
        while (1) {
            CpuSuspendIntr(&oldstat);
            req = cbList.head;
            if (req != NULL) {
                (req->next ? req->next->prev : cbList.tail) = req->prev;
                (req->prev ? req->prev->next : cbList.head) = req->next;
            }
            CpuResumeIntr(oldstat);

            if (req == NULL) {
                break;
            }

            bcopy(req, &reqCopy, sizeof(IoRequest));
            usbdLock();
            freeIoRequest(req);
            usbdUnlock();

            if (reqCopy.userCallbackProc != NULL) {
                ChangeGp(reqCopy.gpSeg);
                reqCopy.userCallbackProc(
                    reqCopy.resultCode,
                    reqCopy.transferedBytes,
                    reqCopy.userCallbackArg);
                LoadOwnGp();
            }
        }
    }
}

static void parseOption(UsbdOption *opt, const char *str) {
    int val = 0;
    const char *start = str;

    while (*str != '\0' && *str != ',') {
        if (*str < '0' || *str >= '9') {
            return;
        }
        val = val * 10 + *str - '0';
        str++;
    }

    if (opt->val2 != NULL) {
        if (*str != ',') {
            return;
        }
    } else {
        if (*str == ',') {
            return;
        }
    }

    if (str++ > start) {
        *opt->val1 = val;
    }

    if (opt->val2 != NULL) {
        const char *start2 = str;
        val = 0;
        while (*str != '\0') {
            if (*str < '0' || *str >= '9') {
                return;
            }
            val = val * 10 + *str - '0';
            str++;
        }
        if (str > start2) {
            *opt->val2 = val;
        }
    }
}

int start(int argc, char **argv) {
    struct EventFlagParam efParam;
    struct ThreadParam thParam;
    struct SemaParam semaParam;
    int oldIntr;
    UsbdOption *opt;
    const char *optName;
    const char *argStr;

    argc--;
    argv++;
    while (argc > 0) {
        for (opt = optTable; opt->name != NULL; opt++) {
            optName = opt->name;
            argStr = *argv;
            while (*optName != '\0') {
                if (*optName != *argStr) {
                    break;
                }
                optName++;
                argStr++;
            }
            if (*optName == '\0') {
                parseOption(opt, argStr);
                break;
            }
        }
        argc--;
        argv++;
    }

    DisableIntr(IOP_IRQ_USB, &oldIntr);
    if (RegisterIntrHandler(IOP_IRQ_USB, HTYPE_C, usbdIntrHandler, &usbdSys) != 0) {
        if (oldIntr == IOP_IRQ_USB) {
            EnableIntr(IOP_IRQ_USB);
        }
        return NO_RESIDENT_END;
    }

    if (RegisterLibraryEntries(&_exp_usbd) != 0) {
        goto fail;
    }

    semaParam.attr = SA_THPRI;
    semaParam.initCount = 1;
    semaParam.maxCount = 1;
    semaParam.option = 0;
    if ((usbdSys.usbdSema = CreateSema(&semaParam)) < 0) {
        goto fail;
    }

    efParam.attr = EA_SINGLE;
    efParam.initPattern = 0;
    efParam.option = 0;
    if ((usbdSys.hcdEventFlag = CreateEventFlag(&efParam)) < 0) {
        goto fail;
    }

    thParam.attr = TH_C;
    thParam.entry = hcdIrqThread;
    thParam.stackSize = 0x4000;
    thParam.initPriority = usbConfig.hcdThreadPrio;
    thParam.option = 0;
    if ((usbdSys.hcdThreadId = CreateThread(&thParam)) < 0) {
        goto fail;
    }
    if (StartThread(usbdSys.hcdThreadId, NULL) != 0) {
        goto fail;
    }

    efParam.attr = EA_SINGLE;
    efParam.initPattern = 0;
    efParam.option = 0;
    if ((usbdSys.cbEventFlag = CreateEventFlag(&efParam)) < 0) {
        goto fail;
    }

    thParam.attr = TH_C;
    thParam.entry = callbackThread;
    thParam.stackSize = 0x4000;
    thParam.initPriority = usbConfig.cbThreadPrio;
    thParam.option = 0;
    {
        int id = CreateThread(&thParam);
        usbdSys.cbThreadId = id;
        if (id < 0) {
            goto fail;
        }
    }
    if (StartThread(usbdSys.cbThreadId, NULL) != 0) {
        goto fail;
    }

    if (usbdInit() < 0) {
        goto fail;
    }

    EnableIntr(IOP_IRQ_USB);
    return RESIDENT_END;

fail:
    if (usbdSys.cbThreadId > 0) {
        DeleteThread(usbdSys.cbThreadId);
    }
    if (usbdSys.cbEventFlag > 0) {
        DeleteEventFlag(usbdSys.cbEventFlag);
    }
    if (usbdSys.hcdThreadId > 0) {
        DeleteThread(usbdSys.hcdThreadId);
    }
    if (usbdSys.hcdEventFlag > 0) {
        DeleteEventFlag(usbdSys.hcdEventFlag);
    }
    if (usbdSys.usbdSema > 0) {
        DeleteSema(usbdSys.usbdSema);
    }
    ReleaseIntrHandler(IOP_IRQ_USB);
    return NO_RESIDENT_END;
}
