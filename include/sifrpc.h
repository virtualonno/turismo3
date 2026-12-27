/* Clean-room PlayStation 2 SIF RPC ABI header. */
#ifndef _PS2SDK_SIFRPC_H
#define _PS2SDK_SIFRPC_H

#include <eetypes.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SIF_RPCM_NOWAIT 0x01
#define SIF_RPCM_NOWBDC 0x02

#define SIF_RPCE_GETP   1
#define SIF_RPCE_SENDP  2
#define SIF_RPCE_CSEMA  3

typedef void *(*sceSifRpcFunc)(u_int fno, void *data, int size);
typedef void (*sceSifEndFunc)(void *param);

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

void sceSifInitRpc(u_int mode);
void sceSifExitRpc(void);
int sceSifGetOtherData(sceSifReceiveData *rd, void *src, void *dest, int size, u_int mode);
int sceSifBindRpc(sceSifClientData *bd, u_int request, u_int mode);
int sceSifCallRpc(sceSifClientData *bd, u_int fno, u_int mode, void *send, int ssize,
                  void *receive, int rsize, sceSifEndFunc func, void *para);
int sceSifCheckStatRpc(sceSifRpcData *cd);
void sceSifSetRpcQueue(sceSifQueueData *qd, int key);
void sceSifRegisterRpc(sceSifServeData *sd, u_int command, sceSifRpcFunc func, void *buff,
                       sceSifRpcFunc cfunc, void *cbuff, sceSifQueueData *qd);
sceSifServeData *sceSifRemoveRpc(sceSifServeData *sd, sceSifQueueData *qd);
sceSifQueueData *sceSifRemoveRpcQueue(sceSifQueueData *qd);
sceSifServeData *sceSifGetNextRequest(sceSifQueueData *qd);
void sceSifExecRequest(sceSifServeData *sd);
void sceSifRpcLoop(sceSifQueueData *qd);

#ifdef __cplusplus
}
#endif

#endif /* _PS2SDK_SIFRPC_H */
