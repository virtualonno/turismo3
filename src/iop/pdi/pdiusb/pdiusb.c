#include "pdi/pdiusb/pdiusb_internal.h"

MODULE_ID("PDIUSB", 0x0101);

struct usb_driver_entry {
    struct usb_driver_desc *desc;
    struct usb_control *ctrl;
};

struct pdiusb_notify_packet {
    int type;
    int port;
    u_char location[8];
    char name[16];
    u_char reserved[32];
};

struct pdiusb_ee_client {
    struct pdiusb_notify_packet pkt;
    sceSifClientData cd;
    int bound;
    u_char pad[20];
};

static struct usb_driver_entry pdiusb_drivers[] = {
    { &ujoy_driver, NULL },
    { NULL, NULL },
};

struct pdiusb_ee_client pdiusb_ee_client __attribute__((aligned(16)));

static void pdiusb_rpc_thread(void *arg);

int start(int argc, char *argv[]) {
    struct usb_driver_entry *p;

    (void)argc;
    (void)argv;

    CpuEnableIntr();
    if (!sceSifCheckInit()) {
        sceSifInit();
        sceSifInitRpc(0);
    }
    for (p = pdiusb_drivers; p->desc != NULL; p++) {
        pdiusb_init_driver(p->desc, &p->ctrl);
    }
    return RESIDENT_END;
}

void pdiusb_notify_ee(int event, struct usb_device_base *dev) {
    struct pdiusb_ee_client *ee = &pdiusb_ee_client;
    struct usb_device_base *d = dev;

    if (ee->cd.serve == NULL) {
        struct ThreadInfo info;
        ReferThreadStatus(TH_SELF, &info);
        do {
            sceSifBindRpc(&ee->cd, PDIUSB_NOTIFY_SID, 0);
            DelayThread(1000);
        } while (ee->cd.serve == NULL);
        ee->bound = 1;
    }

    if (ee->bound) {
        ee->pkt.type = dev->type;
        ee->pkt.port = dev->port;
        sceUsbdGetDeviceLocation(d->usb_dev->dev_id, ee->pkt.location);
        pdiMemcpy(ee->pkt.name, dev->name, 16);
        sceSifCallRpc(&ee->cd, event, 0, &ee->pkt, sizeof(ee->pkt),
                      NULL, 0, NULL, NULL);
    }
}

int pdiusb_init_driver(struct usb_driver_desc *desc,
                       struct usb_control **out_ctrl) {
    struct usb_control *ctrl;
    int thid;

    if ((ctrl = (struct usb_control *)pdiusb_malloc(sizeof(*ctrl), "USB control")) != NULL) {
        memset(ctrl, 0, sizeof(*ctrl));
        if ((ctrl->rpc_buf = pdiusb_malloc(desc->rpc_buf_size, "USB control")) != NULL) {
            memset(ctrl->rpc_buf, 0, desc->rpc_buf_size);
            desc->init_rpc(ctrl->rpc_buf, ctrl);
            ctrl->name = desc->name;
            ctrl->type = desc->type;
            ctrl->dev_size = desc->dev_size;
            if ((ctrl->init_sema = pdiusb_create_sema()) >= 0) {
                ctrl->rpc_func = desc->rpc_handler;
                if ((thid = pdiusb_create_thread(pdiusb_rpc_thread, ctrl, 32)) != 0) {
                    if (pdiusb_create_thread(desc->worker_thread, ctrl, 32) != 0) {
                        *out_ctrl = ctrl;
                        return 0;
                    }
                    DeleteThread(thid);
                }
            }
            pdiusb_free(ctrl->rpc_buf, "USB control");
        }
        pdiusb_free(ctrl, "USB control");
    }
    return 1;
}

int pdiusb_create_thread(void (*entry)(void *), void *arg, int priority) {
    struct ThreadParam param;
    int thid;

    param.attr = TH_C;
    param.entry = entry;
    param.initPriority = priority;
    param.stackSize = 0x800;
    param.option = 0;
    thid = CreateThread(&param);
    if (thid > 0) {
        StartThread(thid, arg);
        return thid;
    }
    return 0;
}

int pdiusb_create_sema(void) {
    struct SemaParam param;

    param.initCount = 0;
    param.maxCount = 1;
    param.attr = 0;
    return CreateSema(&param);
}

int pdiusb_create_mutex(void) {
    struct SemaParam param;

    param.initCount = 1;
    param.maxCount = 1;
    param.attr = 0;
    return CreateSema(&param);
}

static void pdiusb_rpc_thread(void *arg) {
    struct usb_control *ctrl = (struct usb_control *)arg;

    ctrl->rpc_thid = GetThreadId();
    ctrl->rpc_sema = pdiusb_create_sema();
    if (ctrl->rpc_sema < 0)
        return;

    sceSifSetRpcQueue(&ctrl->qd, ctrl->rpc_thid);
    WaitSema(ctrl->init_sema);
    sceSifRegisterRpc(&ctrl->sd, ctrl->rpc_sid, ctrl->rpc_func, ctrl->rpc_buf,
                      NULL, NULL, &ctrl->qd);
    sceSifRpcLoop(&ctrl->qd);
}

void *pdiusb_alloc_device(const char *name, int dev_id) {
    struct usb_driver_entry *p;
    struct usb_control *ctrl;
    struct usb_device_base *dev;
    int i;

    for (p = pdiusb_drivers; p->desc != NULL; p++) {
        if (p->ctrl != NULL && strcmp(p->ctrl->name, name) == 0)
            goto found;
    }
    return NULL;

found:
    ctrl = p->ctrl;
    for (i = 0; i < 4; i++) {
        if (ctrl->devices[i] == NULL)
            goto found_slot;
    }
    return NULL;

found_slot:
    {
        int size = ctrl->dev_size;
        dev = (struct usb_device_base *)pdiusb_malloc(size, "USB control");
        if (dev == NULL)
            return NULL;
        memset(dev, 0, size);
        ctrl->devices[i] = dev;
        dev->ctrl = ctrl;
        dev->port = i;
        sprintf(dev->name, "%s%d", ctrl->name, i);
        dev->type = ctrl->type;
        sceUsbdSetPrivateData(dev_id, dev);
        return dev;
    }
}

void pdiusb_free_device(struct usb_device_base *dev) {
    dev->ctrl->devices[dev->port] = NULL;
    pdiusb_free(dev, "USB control");
}

void pdiusb_disconnect_device(struct usb_device_base *dev) {
    if (dev != NULL) {
        if (dev->usb_dev != NULL) {
            if (dev->usb_dev->iface != NULL)
                usbdi_free_iface(dev->usb_dev->iface);
            if (dev->usb_dev->ctrl_pipe != NULL) {
                usbdi_close_pipe(dev->usb_dev->ctrl_pipe, "../../pdiusb.c", 477);
                dev->usb_dev->ctrl_pipe = NULL;
            }
            usbdi_free_device(dev->usb_dev, "../../pdiusb.c", 480);
        }
        pdiusb_free_device(dev);
    }
}

void pdiusb_get_connected(struct usb_control *ctrl, int *out) {
    int i;

    for (i = 0; i < 4; i++) {
        out[i] = (ctrl->devices[i] != NULL);
    }
}

void *pdiusb_find_device(struct usb_control *ctrl,
                         struct ujoy_rpc_request *req) {
    void *dev;
    int port = req->port;
    if (port >= 0 && port < 4) {
        dev = ctrl->devices[port];
        if (dev != NULL)
            goto ok;
    }
    return NULL;
ok:
    return dev;
}

void *pdiusb_malloc(int size, const char *tag) {
    (void)tag;
    return pdiAllocMemory(size);
}

void pdiusb_free(void *ptr, const char *tag) {
    (void)tag;
    pdiFreeMemory(ptr);
}
