#ifndef IOP_USBD_H
#define IOP_USBD_H

#include "iop/types.h"

/* Standard USB descriptor types */
#define USB_DESCRIPTOR_TYPE_DEVICE    0x01
#define USB_DESCRIPTOR_TYPE_CONFIG    0x02
#define USB_DESCRIPTOR_TYPE_STRING    0x03
#define USB_DESCRIPTOR_TYPE_INTERFACE 0x04
#define USB_DESCRIPTOR_TYPE_ENDPOINT  0x05
#define USB_DESCRIPTOR_TYPE_HID       0x21
#define USB_DESCRIPTOR_TYPE_REPORT    0x22
#define USB_DESCRIPTOR_TYPE_HUB       0x29

/* Standard USB device classes */
#define USB_CLASS_HUB                 0x09

/* Standard USB requests */
#define USB_REQUEST_GET_STATUS        0x00
#define USB_REQUEST_CLEAR_FEATURE     0x01
#define USB_REQUEST_SET_FEATURE       0x03
#define USB_REQUEST_SET_ADDRESS       0x05
#define USB_REQUEST_GET_DESCRIPTOR    0x06
#define USB_REQUEST_SET_DESCRIPTOR    0x07
#define USB_REQUEST_GET_CONFIGURATION 0x08
#define USB_REQUEST_SET_CONFIGURATION 0x09
#define USB_REQUEST_GET_INTERFACE     0x0a
#define USB_REQUEST_SET_INTERFACE     0x0b
#define USB_REQUEST_SYNCH_FRAME       0x0c

/* USB request type bits */
#define USB_DIR_OUT                   0x00
#define USB_DIR_IN                    0x80
#define USB_TYPE_STANDARD             0x00
#define USB_TYPE_CLASS                0x20
#define USB_TYPE_VENDOR               0x40
#define USB_RECIP_DEVICE              0x00
#define USB_RECIP_INTERFACE           0x01
#define USB_RECIP_ENDPOINT            0x02
#define USB_RECIP_OTHER               0x03

/* Endpoint direction / transfer type masks */
#define USB_ENDPOINT_DIR_IN           0x80
#define USB_ENDPOINT_TYPE_MASK        0x03
#define USB_ENDPOINT_TYPE_CONTROL     0x00
#define USB_ENDPOINT_TYPE_ISOCHRONOUS 0x01
#define USB_ENDPOINT_TYPE_BULK        0x02
#define USB_ENDPOINT_TYPE_INTERRUPT   0x03

/* USBD completion / result codes */
#define USB_RC_OK                     0x000
#define USB_RC_CRC                    0x001
#define USB_RC_BITSTUFF               0x002
#define USB_RC_TOGGLE                 0x003
#define USB_RC_STALL                  0x004
#define USB_RC_NORESPONSE             0x005
#define USB_RC_BADPID                 0x006
#define USB_RC_WRONGPID               0x007
#define USB_RC_DATAOVER               0x008
#define USB_RC_DATAUNDER              0x009
#define USB_RC_BUFFOVER               0x00c
#define USB_RC_BUFFUNDER              0x00d
#define USB_RC_NOTACCESSED            0x00e
#define USB_RC_NOTACCESSED2           0x00f

#define USB_RC_BADDEV                 0x101
#define USB_RC_BADPIPE                0x102
#define USB_RC_BADLENGTH              0x103
#define USB_RC_BADDRIVER              0x104
#define USB_RC_BADCONTEXT             0x105
#define USB_RC_BADALIGN               0x106
#define USB_RC_BADHUBDEPTH            0x107
#define USB_RC_ED                     0x111
#define USB_RC_IOREQ                  0x112
#define USB_RC_BADOPTION              0x113
#define USB_RC_BUSY                   0x121
#define USB_RC_ABORTED                0x122
#define USB_RC_NOSUPPORT              0x131
#define USB_RC_UNKNOWN                0x132

typedef struct {
    u_char bLength;
    u_char bDescriptorType;
    u_char bcdUSB[2];
    u_char bDeviceClass;
    u_char bDeviceSubClass;
    u_char bDeviceProtocol;
    u_char bMaxPacketSize0;
    u_char idVendor[2];
    u_char idProduct[2];
    u_char bcdDevice[2];
    u_char iManufacturer;
    u_char iProduct;
    u_char iSerialNumber;
    u_char bNumConfigurations;
} UsbDeviceDescriptor;

typedef struct {
    u_char bLength;
    u_char bDescriptorType;
    u_char wTotalLength[2];
    u_char bNumInterfaces;
    u_char bConfigurationValue;
    u_char iConfiguration;
    u_char bmAttributes;
    u_char MaxPower;
} UsbConfigDescriptor;

typedef struct {
    u_char bLength;
    u_char bDescriptorType;
    u_char bInterfaceNumber;
    u_char bAlternateSetting;
    u_char bNumEndpoints;
    u_char bInterfaceClass;
    u_char bInterfaceSubClass;
    u_char bInterfaceProtocol;
    u_char iInterface;
} UsbInterfaceDescriptor;

typedef struct {
    u_char bLength;
    u_char bDescriptorType;
    u_char bEndpointAddress;
    u_char bmAttributes;
    u_char wMaxPacketSize[2];
    u_char bInterval;
} UsbEndpointDescriptor;

typedef struct {
    u_char bLength;
    u_char bDescriptorType;
    u_char bNbrPorts;
    u_char wHubCharacteristics[2];
    u_char bPwrOn2PwrGood;
    u_char bHubContrCurrent;
    u_char DeviceRemovable[32];
} UsbHubDescriptor;

typedef struct {
    u_char bmRequestType;
    u_char bRequest;
    u_short wValue;
    u_short wIndex;
    u_short wLength;
} UsbDeviceRequest;

typedef struct _sceUsbdLddOps {
    struct _sceUsbdLddOps *next;
    struct _sceUsbdLddOps *prev;
    char *name;
    int (*probe)(int dev_id);
    int (*attach)(int dev_id);
    int (*detach)(int dev_id);
    int reserved[5];
    void *gp;
} sceUsbdLddOps;

typedef void (*sceUsbdDoneCallback)(int result, int count, void *arg);

/*
 * Exported "usbd" v0x0101 library entry points.
 *
 * Ordinals 0..3 are standard IOP module lifecycle stubs:
 *   ord 0 : start (module entry point)
 *   ord 1 : _retonly
 *   ord 2 : _retonly
 *   ord 3 : _retonly
 *
 * Ordinals 4..16 are the public USB driver API:
 *   - sceUsbdTransferPipe `option` is `UsbDeviceRequest *` for control pipes,
 *     wait-frame count (cast to `void *`) for isochronous pipes, or `NULL`
 *     for bulk/interrupt pipes.
 */
extern int sceUsbdRegisterLdd(sceUsbdLddOps *driver);                              /* ord 4  */
extern int sceUsbdUnregisterLdd(sceUsbdLddOps *driver);                            /* ord 5  */
extern void *sceUsbdScanStaticDescriptor(int dev_id, void *data, u_char type);     /* ord 6  */
extern int sceUsbdSetPrivateData(int dev_id, void *data);                          /* ord 7  */
extern void *sceUsbdGetPrivateData(int dev_id);                                    /* ord 8  */
extern int sceUsbdOpenPipe(int dev_id, UsbEndpointDescriptor *desc);               /* ord 9  */
extern int sceUsbdClosePipe(int id);                                               /* ord 10 */
extern int sceUsbdTransferPipe(int id, void *data, u_int len, void *option,
                               sceUsbdDoneCallback callback, void *cbarg);         /* ord 11 */
extern int sceUsbdOpenPipeAligned(int dev_id, UsbEndpointDescriptor *desc);        /* ord 12 */
extern int sceUsbdGetDeviceLocation(int dev_id, u_char *path);                     /* ord 13 */
extern int sceUsbdRegisterAutoloader(sceUsbdLddOps *driver);                       /* ord 14 */
extern int sceUsbdUnregisterAutoloader(void);                                      /* ord 15 */
extern int sceUsbdChangeThreadPriority(int prio1, int prio2);                      /* ord 16 */

#endif /* IOP_USBD_H */
