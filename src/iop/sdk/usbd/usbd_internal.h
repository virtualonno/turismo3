#ifndef USBD_INTERNAL_H
#define USBD_INTERNAL_H

#include "iop/types.h"
#include "iop/usbd.h"

/* Forward declarations */
struct _device;
struct _endpoint;
struct _ioRequest;
struct _timerCb;
struct _hcEd;
struct _hcTd;
struct _hcIsoTd;
struct _memoryPool;

/* Device states */
#define DEVICE_NOTCONNECTED   0
#define DEVICE_CONNECTED      1
#define DEVICE_RESETDELAYED   2
#define DEVICE_RESETPENDING   3
#define DEVICE_RESETWAITING   4
#define DEVICE_RESETTING      5
#define DEVICE_ALLOCATING     6
#define DEVICE_CONFIGURED     7
#define DEVICE_READY          8

/* Endpoint types */
#define TYPE_CONTROL          63
#define TYPE_BULK             64
#define TYPE_ISOCHRON         65

/* OHCI HC registers (0xbf801600) */
typedef struct {
    u_int HcRevision;
    u_int HcControl;
    u_int HcCommandStatus;
    u_int HcInterruptStatus;
    u_int HcInterruptEnable;
    u_int HcInterruptDisable;
    u_int HcHCCA;
    u_int HcPeriodCurrentEd;
    u_int HcControlHeadEd;
    u_int HcControlCurrentEd;
    u_int HcBulkHeadEd;
    u_int HcBulkCurrentEd;
    u_int HcDoneHead;
    u_int HcFmInterval;
    u_int HcFmRemaining;
    u_int HcFmNumber;
    u_int HcPeriodicStart;
    u_int HcLsThreshold;
    u_int HcRhDescriptorA;
    u_int HcRhDescriptorB;
    u_int HcRhStatus;
    u_int HcRhPortStatus[2];
} OhciRegs;

#define OHCI_INT_SO           0x00000001
#define OHCI_INT_WDH          0x00000002
#define OHCI_INT_SF           0x00000004
#define OHCI_INT_RD           0x00000008
#define OHCI_INT_UE           0x00000010
#define OHCI_INT_FNO          0x00000020
#define OHCI_INT_RHSC         0x00000040
#define OHCI_INT_OC           0x40000000
#define OHCI_INT_MIE          0x80000000

#define OHCI_COM_HCR          0x00000001
#define OHCI_COM_CLF          0x00000002
#define OHCI_COM_BLF          0x00000004

#define OHCI_ED_SKIP          0x00004000
#define OHCI_ED_ISO           0x00008000
#define OHCI_ED_LOWSPEED      0x00002000
#define OHCI_ED_DIR_OUT       0x00000800
#define OHCI_ED_DIR_IN        0x00001000
#define OHCI_ED_DIR_MASK      0x00001800

/* OHCI Hardware Endpoint Descriptor (16 bytes) */
typedef struct _hcEd {
    u_int hcArea;
    void *tdTail;
    void *tdHead;
    struct _hcEd *next;
} HcEd;

/* OHCI General Transfer Descriptor (16 bytes) */
typedef struct _hcTd {
    u_int hcArea;
    void *curBufPtr;
    struct _hcTd *next;
    void *bufferEnd;
} HcTd;

/* OHCI Isochronous Transfer Descriptor (32 bytes) */
typedef struct _hcIsoTd {
    u_int hcArea;
    void *bufferPage0;
    struct _hcIsoTd *next;
    void *bufferEnd;
    u_short psw[8];
} HcIsoTd;

/* OHCI Host Controller Communications Area (252 bytes; last 4 bytes hold config ptr) */
typedef struct {
    HcEd *InterruptTable[32];
    u_short FrameNumber;
    u_short Pad1;
    void *DoneHead;
    u_char reserved[116];
} HcHcca;

/* Timer callback (24 bytes) */
typedef struct _timerCb {
    u_int isActive;
    struct _timerCb *next;
    struct _timerCb *prev;
    void (*callbackProc)(void *);
    void *callbackArg;
    int delayCount;
} TimerCb;

/* I/O Request (64 bytes) */
typedef struct _ioRequest {
    int id;
    int busyFlag;
    struct _ioRequest *next;
    struct _ioRequest *prev;
    struct _endpoint *correspEndpoint;
    UsbDeviceRequest devReq;
    void *destPtr;
    u_int length;
    void (*callbackProc)(struct _ioRequest *);
    u_int resultCode;
    u_int transferedBytes;
    u_int waitFrames;
    void *userCallbackArg;
    sceUsbdDoneCallback userCallbackProc;
    void *gpSeg;
} IoRequest;

/* Logical Endpoint (76 bytes) */
typedef struct _endpoint {
    int id;
    int inTdQueue;
    struct _endpoint *next;
    struct _endpoint *prev;
    struct _endpoint *busyNext;
    struct _endpoint *busyPrev;
    struct _device *correspDevice;
    IoRequest *ioReqListStart;
    IoRequest *ioReqListEnd;
    HcEd *hcEd;
    int endpointType;
    u_int isochronLastFrameNum;
    TimerCb timer;
    int alignFlag;
} Endpoint;

/* USB Device node (152 bytes) */
typedef struct _device {
    int id;
    struct _device *next;
    struct _device *prev;
    Endpoint *endpointListStart;
    Endpoint *endpointListEnd;
    sceUsbdLddOps *devDriver;
    u_char deviceStatus;
    u_char functionAddress;
    u_char isLowSpeedDevice;
    u_char resetFlag;
    struct _device *childListStart;
    struct _device *childListEnd;
    struct _device *parent;
    u_int attachedToPortNo;
    void *privDataField;
    TimerCb timer;
    IoRequest ioRequest;
    int functionDelay;
    void *staticDeviceDescPtr;
    void *staticDeviceDescEndPtr;
    int fetchDescriptorCounter;
} Device;

/* Memory pool & HCD state (140 bytes) */
typedef struct _memoryPool {
    volatile OhciRegs *ohciRegs;
    volatile HcHcca *hcHCCA;
    HcEd *hcEdBuf;
    HcTd *freeHcTdList;
    HcTd *hcTdBuf;
    HcTd *hcTdBufEnd;
    HcIsoTd *freeHcIsoTdList;
    HcIsoTd *hcIsoTdBuf;
    HcIsoTd *hcIsoTdBufEnd;
    IoRequest **hcTdToIoReqLUT;
    IoRequest **hcIsoTdToIoReqLUT;
    IoRequest *ioReqBufPtr;
    IoRequest *freeIoReqList;
    IoRequest *freeIoReqListEnd;
    Device *deviceTreeBuf;
    Device *freeDeviceListStart;
    Device *freeDeviceListEnd;
    Endpoint *endpointBuf;
    Endpoint *freeEpListStart;
    Endpoint *freeEpListEnd;
    Endpoint *tdQueueStart;
    Endpoint *tdQueueEnd;
    int delayResets;
    u_int intrCount;
    u_int intrSO;
    u_int intrWDH;
    u_int intrSF;
    u_int intrRD;
    u_int intrUE;
    u_int intrFNO;
    u_int intrRHSC;
    u_int intrOC;
    TimerCb *timerListStart;
    TimerCb *timerListEnd;
    Device *deviceTreeRoot;
} MemoryPool;

/* Configuration structure (48 bytes) */
typedef struct {
    int maxDevices;
    int maxEndpoints;
    int maxTransfDesc;
    int maxIsoTransfDesc;
    int maxIoReqs;
    int maxStaticDescSize;
    int maxHubDevices;
    int maxPortsPerHub;
    int curMemSize;
    int hcdThreadPrio;
    int cbThreadPrio;
    MemoryPool *memPool;
} UsbdConfig;

/* Version string in .sdata (version.c); &usbdVersion + 0x7ff0 == _gp */
extern const char *usbdVersion;

/* Sony IOP GP register switching helpers (using linker-synthesized _gp). */
static inline void *GetGp(void) {
    void *gp;
    __asm__ volatile ("move %0, $gp" : "=r"(gp));
    return gp;
}

static inline void *SetGp(void) {
    void *oldgp;
    __asm__ volatile (
        "move %0, $gp\n\t"
        "la $gp, _gp"
        : "=r"(oldgp)
    );
    return oldgp;
}

static inline void LoadOwnGp(void) {
    __asm__ volatile ("la $gp, _gp");
}

static inline void ChangeGp(void *gp) {
    __asm__ volatile ("move $gp, %0" : : "r"(gp));
}

/* Doubly-linked list helpers matching Sony USBD codegen */
#define LIST_REMOVE(head, tail, item, nextf, prevf) \
    do { \
        ((item)->nextf ? (item)->nextf->prevf : (tail)) = (item)->prevf; \
        ((item)->prevf ? (item)->prevf->nextf : (head)) = (item)->nextf; \
    } while (0)

#define LIST_APPEND(head, tail, item, nextf, prevf) \
    do { \
        if (((item)->prevf = (tail)) != NULL) { \
            (item)->prevf->nextf = (item); \
        } else { \
            (head) = (item); \
        } \
        (item)->nextf = NULL; \
        (tail) = (item); \
    } while (0)

/* Global configuration (usbd_sys.c) */
extern UsbdConfig usbConfig;

/* usbd.c exports / internal helpers */
extern void *usbdAlloc(u_long size);
extern int usbdFree(void *ptr);
extern int usbdLock(void);
extern int usbdUnlock(void);

/* hub.c */
extern void hubResetDevice(Device *dev);
extern int initHubDriver(void);

/* hcd.c */
extern Device *fetchDeviceById(int devId);
extern Endpoint *fetchEndpointById(int id);
extern Device *getDeviceTreeRoot(void);
extern Device *attachChildDevice(Device *parent, u_int portNum);
extern int freeDevice(Device *dev);
extern IoRequest *allocIoRequest(void);
extern int freeIoRequest(IoRequest *req);
extern int addTimerCallback(TimerCb *cb, void (*proc)(void *), void *arg, int delay);
extern int cancelTimerCallback(TimerCb *cb);
extern Endpoint *openDeviceEndpoint(Device *dev, UsbEndpointDescriptor *desc, int alignFlag);
extern int removeEndpointFromDevice(Device *dev, Endpoint *ep);
extern int handleIoReqList(Endpoint *ep);
extern int hubResetDevicePrepare(Device *dev);
extern int hubTimedSetFuncAddress(Device *dev);
extern int hcdProcessIntr(void);
extern void hcdEnableIntr(void);
extern int initHcdStructs(void);

/* usbd_sys.c */
extern int doRegisterDriver(sceUsbdLddOps *drv, void *drvGp);
extern int doRegisterAutoLoader(sceUsbdLddOps *drv, void *drvGp);
extern int doUnregisterDriver(sceUsbdLddOps *drv);
extern int doUnregisterAutoLoader(void);
extern void *doGetStaticDescriptor(int devId, void *curDesc, u_char type);
extern int doGetDeviceLocation(Device *dev, u_char *path);
extern Endpoint *doOpenEndpoint(Device *dev, UsbEndpointDescriptor *desc, int alignFlag);
extern int doCloseEndpoint(Endpoint *ep);
extern int attachIoReqToEndpoint(Endpoint *ep, IoRequest *req, void *destdata, u_int length,
                                 void (*callback)(IoRequest *));
extern int doControlTransfer(Endpoint *ep, IoRequest *req, u_char requestType, u_char request,
                             u_short value, u_short index, u_short length, void *destdata,
                             void (*callback)(IoRequest *));
extern int hubResetDeviceComplete(Device *dev);
extern int flushPort(Device *dev);
extern int usbdInit(void);

#endif /* USBD_INTERNAL_H */
