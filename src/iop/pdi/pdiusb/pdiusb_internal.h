#ifndef PDIUSB_INTERNAL_H
#define PDIUSB_INTERNAL_H

#include "iop/kernel.h"
#include "iop/libpdi.h"
#include "iop/usbd.h"

/* EE-side notification and wheel RPC service IDs */
#define PDIUSB_NOTIFY_SID 0x42535550U /* 'PUSB' */
#define UJOY_RPC_SID      0x594f4a50U /* 'PJOY' */

/* Slot change notification events */
#define PDIUSB_EVENT_ATTACH 1
#define PDIUSB_EVENT_DETACH 2
#define PDIUSB_EVENT_ERROR  3

/* UJOY RPC command numbers */
#define UJOY_CMD_GET_CONNECTED 1
#define UJOY_CMD_GET_INFO      2
#define UJOY_CMD_GET_INPUT     3
#define UJOY_CMD_SEND_FORCE    4

/* UJOY RPC status codes */
#define UJOY_STATUS_OK        0
#define UJOY_STATUS_NO_DEVICE 3
#define UJOY_STATUS_BAD_CMD   6
#define UJOY_STATUS_BUSY      7

/* Driver types */
#define PDIUSB_TYPE_UJOY 2

/* HID constants */
#define HIO_CONST    0x001
#define HIO_VARIABLE 0x002
#define HIO_RELATIVE 0x004

#define HUP_GENERIC_DESKTOP 0x0001
#define HUP_BUTTON          0x0009

#define HUG_JOYSTICK 0x0004
#define HUG_GAME_PAD 0x0005
#define HUG_X        0x0030
#define HUG_Y        0x0031
#define HUG_Z        0x0032
#define HUG_RX       0x0033
#define HUG_RY       0x0034
#define HUG_RZ       0x0035
#define HUG_SLIDER   0x0036
#define HUG_HAT_SWITCH 0x0039

#define HID_USAGE2(p, u) (((p) << 16) | (u))

enum hid_kind {
    hid_input,
    hid_output,
    hid_feature,
    hid_collection,
    hid_endcollection
};

struct hid_location {
    u_int size;
    u_int count;
    u_int pos;
};

struct hid_item {
    /* Global */
    u_int _usage_page;
    int logical_minimum;
    int logical_maximum;
    int physical_minimum;
    int physical_maximum;
    int unit_exponent;
    int unit;
    int report_ID;
    /* Local */
    u_int usage;
    int usage_minimum;
    int usage_maximum;
    u_int designator_index;
    u_int designator_minimum;
    u_int designator_maximum;
    u_int string_index;
    u_int string_minimum;
    u_int string_maximum;
    u_int set_delimiter;
    /* Misc */
    int collection;
    int collevel;
    enum hid_kind kind;
    u_int flags;
    /* Location */
    struct hid_location loc;
    /* Push/pop stack */
    struct hid_item *next;
};

struct hid_data;

/* USBDI layer structs */
struct usbdi_device;
struct usbdi_iface;
struct usbdi_pipe;

struct usbdi_ctrl_req {
    u_char bmRequestType;
    u_char bRequest;
    u_char wValueL;
    u_char wValueH;
    u_char wIndexL;
    u_char wIndexH;
    u_char wLengthL;
    u_char wLengthH;
    sceUsbdDoneCallback callback;
    void *cbarg;
    u_int len;
    void *buf;
};

struct usbdi_pipe {
    u_int reserved[4];
    int ep_addr;
    int pipe_id;
    u_int pad;
};

struct usbdi_iface {
    int iface_num;
    int alt_setting;
    UsbInterfaceDescriptor *iface_desc;
    UsbEndpointDescriptor *ep_desc;
    void (*ready_cb)(void *arg);
    void *ready_arg;
    struct usbdi_device *dev;
};

struct usbdi_device {
    int dev_id;
    UsbDeviceDescriptor *dev_desc;
    UsbConfigDescriptor *config_desc;
    struct usbdi_iface *iface;
    struct usbdi_pipe *ctrl_pipe;
};

/* Core PDIUSB control & device base structs */
struct usb_control;

struct usb_driver_desc {
    char *name;
    int type;
    int dev_size;
    int rpc_buf_size;
    void (*init_rpc)(void *rpc_buf, struct usb_control *ctrl);
    sceSifRpcFunc rpc_handler;
    void (*worker_thread)(void *arg);
};

struct usb_control {
    u_int rpc_sid;
    sceSifRpcFunc rpc_func;
    void *rpc_buf;
    int dev_size;
    char *name;
    int type;
    int rpc_sema;
    int init_sema;
    int rpc_thid;
    int worker_thid;
    sceSifQueueData qd;
    sceSifServeData sd;
    void *devices[4];
    void *pending_dev;
};

struct usb_device_base {
    struct usb_control *ctrl;
    int port;
    int type;
    char name[16];
    struct usbdi_device *usb_dev;
};

/* Packed EE<->IOP wheel RPC packets */
struct ujoy_force_report {
    u_char data[8];
} __attribute__((packed));

struct ujoy_rpc_request {
    int port;
    u_int function;
    u_int reserved[2];
    struct ujoy_force_report report;
    u_int padding[2];
} __attribute__((packed));

struct ujoy_rpc_reply {
    int status;
    int reserved;
    u_char data[120];
};

struct ujoy_rpc_buf {
    struct ujoy_rpc_request req;
    struct usb_control *ctrl;
    struct ujoy_rpc_reply *reply;
    int reserved[2];
};

struct ujoy_input_report {
    int axes[6];
    int pedals[2];
    int hat[1];
    u_char buttons[16];
    int status;
};

struct ujoy_field {
    struct hid_location loc;
    int present;
};

struct ujoy_hid_fields {
    struct ujoy_field axes[6];
    struct ujoy_field sliders[2];
    struct ujoy_field pov[1];
    struct ujoy_field buttons[16];
};

struct ujoy_device;

struct ujoy_ops {
    void (*init)(struct ujoy_device *dev, void *desc, int len);
    void (*parse_input)(struct ujoy_device *dev, u_char *buf);
    void (*send_force)(struct ujoy_device *dev, void *buf);
    u_int out_interval;
};

struct ujoy_device {
    struct usb_device_base base;
    struct usbdi_ctrl_req hid_req;
    struct usbdi_pipe *in_pipe;
    struct usbdi_pipe *out_pipe;
    u_char *in_buf;
    int in_buf_len;
    u_char report_id;
    u_char pad_49[3];
    int ff_ready;
    u_short vendor;
    u_short product;
    u_char info_reserved[108];
    struct ujoy_ops *ops;
    u_int reserved_c4[2];
    struct ujoy_input_report *report;
    struct ujoy_hid_fields *fields;
    int button_count;
    int update_count;
    int ff_thid;
    int rpc_status;
    void *rpc_reply_data;
};

/* hid.c */
extern struct hid_data *hid_start_parse(void *d, int len, int kindset);
extern void hid_end_parse(struct hid_data *s);
extern int hid_get_item(struct hid_data *s, struct hid_item *h);
extern int hid_report_size(void *buf, int len, enum hid_kind k, u_char *idp);
extern int hid_locate(void *desc, int size, u_int u, enum hid_kind k,
                      struct hid_location *loc, u_int *flags);
extern u_long hid_get_data(u_char *buf, struct hid_location *loc);
extern int hid_is_collection(void *desc, int size, u_int usage);

/* pdiusb.c */
extern void pdiusb_notify_ee(int event, struct usb_device_base *dev);
extern int pdiusb_init_driver(struct usb_driver_desc *desc,
                              struct usb_control **out_ctrl);
extern int pdiusb_create_thread(void (*entry)(void *), void *arg, int priority);
extern int pdiusb_create_sema(void);
extern int pdiusb_create_mutex(void);
extern void *pdiusb_alloc_device(const char *name, int dev_id);
extern void pdiusb_free_device(struct usb_device_base *dev);
extern void pdiusb_disconnect_device(struct usb_device_base *dev);
extern void pdiusb_get_connected(struct usb_control *ctrl, int *out);
extern void *pdiusb_find_device(struct usb_control *ctrl,
                                struct ujoy_rpc_request *req);
extern void *pdiusb_malloc(int size, const char *tag);
extern void pdiusb_free(void *ptr, const char *tag);

/* ujoy.c & sub-drivers */
extern struct usb_driver_desc ujoy_driver;
extern struct ujoy_ops ujoy_ffgp_ops;
extern struct ujoy_ops ujoy_gtforce_ops;
extern struct ujoy_ops ujoy_generic_ops;
extern struct ujoy_ops ujoy_guillemot_ops;

extern void ujoy_locate_item(struct ujoy_device *dev, void *desc, int len,
                             u_int usage, struct ujoy_field *field,
                             const char *name);
extern void lgff_send_force(struct ujoy_device *dev, void *buf);

/* usbdi.c */
extern int usbdi_control_transfer(struct usbdi_device *dev,
                                  struct usbdi_ctrl_req *req);
extern struct usbdi_device *usbdi_open_device(int dev_id);
extern void usbdi_free_device(struct usbdi_device *dev, const char *file,
                              int line);
extern struct usbdi_iface *usbdi_open_iface(struct usbdi_device *dev,
                                            int iface_num, int alt);
extern void usbdi_free_iface(struct usbdi_iface *iface);
extern struct usbdi_pipe *usbdi_open_pipe(struct usbdi_device *dev,
                                          struct usbdi_iface *iface,
                                          int ep_addr);
extern void usbdi_close_pipe(struct usbdi_pipe *pipe, const char *file,
                             int line);
extern void usbdi_set_configuration(struct usbdi_device *dev);
extern UsbConfigDescriptor *usbdi_get_config_desc(struct usbdi_device *dev,
                                                  int index);
extern UsbInterfaceDescriptor *usbdi_get_iface_desc(struct usbdi_device *dev,
                                                    UsbConfigDescriptor *cfg,
                                                    int iface_num, int alt);
extern UsbEndpointDescriptor *usbdi_get_endpoint_desc(
    struct usbdi_device *dev, UsbInterfaceDescriptor *iface, int index);
extern void usbdi_clear_endpoint_stall(struct usbdi_device *dev,
                                       struct usbdi_ctrl_req *req,
                                       struct usbdi_pipe *pipe);

/* usbhid.c */
extern u_char *usbhid_get_hid_descriptor(struct usbdi_iface *iface);
extern int usbhid_get_report_descriptor_req(struct usbdi_device *dev,
                                            int iface_num, int index,
                                            struct usbdi_ctrl_req *req);
extern int usbhid_read_report_desc(struct usbdi_iface *iface,
                                   struct usbdi_ctrl_req *req);
extern void usbhid_free_report_desc(void *buf);
extern int usbhid_attach(struct ujoy_device **out_dev, const char *driver_name,
                         int dev_id, sceUsbdDoneCallback cb);

#endif /* PDIUSB_INTERNAL_H */
