#ifndef IOP_SIF_H
#define IOP_SIF_H

#include "iop/types.h"

typedef void *(*sceSifRpcFunc)(u_int fno, void *data, int size);
typedef void (*sceSifEndFunc)(void *end_para);

struct _sif_serve_data;
struct _sif_queue_data;

typedef struct _sif_rpc_data {
    void *paddr;
    u_int pid;
    int tid;
    u_int mode;
} sceSifRpcData;

typedef struct _sif_client_data {
    sceSifRpcData rpcd;
    u_int command;
    void *buff;
    void *cbuff;
    sceSifEndFunc func;
    void *para;
    struct _sif_serve_data *serve;
} sceSifClientData;

typedef struct _sif_receive_data {
    sceSifRpcData rpcd;
    void *src;
    void *dest;
    int size;
} sceSifReceiveData;

typedef struct _sif_serve_data {
    u_int command;
    sceSifRpcFunc func;
    void *buff;
    int size;
    sceSifRpcFunc cfunc;
    void *cbuff;
    int csize;
    sceSifClientData *client;
    void *paddr;
    u_int fno;
    void *receive;
    int rsize;
    int rmode;
    u_int rid;
    struct _sif_serve_data *link;
    struct _sif_serve_data *next;
    struct _sif_queue_data *base;
} sceSifServeData;

typedef struct _sif_queue_data {
    int key;
    int active;
    sceSifServeData *link;
    sceSifServeData *start;
    sceSifServeData *end;
    struct _sif_queue_data *next;
} sceSifQueueData;

typedef struct _sif_dma_data {
    u_int data;
    u_int addr;
    u_int size;
    u_int mode;
} sceSifDmaData;

/* sifman */
extern void sceSifInit(void);
extern u_int sceSifSetDma(sceSifDmaData *sdd, int len);
extern int sceSifDmaStat(u_int id);
extern int sceSifCheckInit(void);
extern u_int sceSifSetDmaIntr(sceSifDmaData *sdd, int len,
                              void (*func)(void *), void *para);

/* sifcmd */
extern void sceSifInitRpc(u_int mode);
extern int sceSifBindRpc(sceSifClientData *bd, u_int request, u_int mode);
extern int sceSifCallRpc(sceSifClientData *bd, u_int fno, u_int mode,
                         void *send, int ssize, void *receive, int rsize,
                         sceSifEndFunc end_func, void *end_para);
extern void sceSifRegisterRpc(sceSifServeData *sd, u_int sid,
                              sceSifRpcFunc func, void *buff,
                              sceSifRpcFunc cfunc, void *cbuff,
                              sceSifQueueData *qd);
extern int sceSifCheckStatRpc(sceSifRpcData *bd);
extern void sceSifSetRpcQueue(sceSifQueueData *qd, int key);
extern void sceSifRpcLoop(sceSifQueueData *qd);
extern int sceSifGetOtherData(sceSifReceiveData *rd, void *src, void *dest,
                              int size, u_int mode);

#endif /* IOP_SIF_H */
