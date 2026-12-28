#ifndef IOP_ILINK_H
#define IOP_ILINK_H

#include "iop/types.h"

#define SCE1394_CONF_MAX_SEND_SIZE  3
#define SCE1394_CONF_MAX_RECV_SIZE  4

#define SCE1394_EV_BUS_RESET        0x00000008

#define SCE1394_PB_SOURCE_ID        35

#define SCE1394_TR_GENERATION       1
#define SCE1394_TR_NODE_ID          2
#define SCE1394_TR_SPEED            3
#define SCE1394_TR_RCODE            6

#define SCE1394_SPEED_S400          2

#define SCE1394_ERR_BUS_RESET       (-1021)
#define SCE1394_ERR_TIMEOUT         (-1020)

typedef int (*sce1394DataIndCallback)(u_int addrHi, u_int addrLo, void *data,
                                      void *pb);

extern int sce1394Initialize(int flags);
extern int sce1394ConfGet(int id);
extern int sce1394ConfSet(int id, int value);
extern int sce1394UnitAdd(int length, u_int *data);
extern int sce1394SbEnable(void);
extern int sce1394SbReset(int flag);
extern int sce1394SbEui64(void *eui64);
extern int sce1394SbNodeId(void);
extern int sce1394SbNodeCount(void);
extern int sce1394SbGenNumber(void);
extern int sce1394EvAlloc(void);
extern int sce1394EvPoll(int ev, u_int mask);
extern int sce1394PbGet(void *pb, int code);
extern int sce1394TrDataInd(u_int addrHi, u_int addrLo, int size,
                            sce1394DataIndCallback readCb,
                            sce1394DataIndCallback writeCb,
                            sce1394DataIndCallback lockCb,
                            void *arg4, void *arg5, void *arg6);
extern int sce1394TrAlloc(int nodeId, int mode);
extern int sce1394TrFree(int tr);
extern int sce1394TrGet(int tr, int code, void *out);
extern int sce1394TrSet(int tr, int code, int value);
extern int sce1394TrWrite(int tr, u_int addrHi, u_int addrLo, int size,
                          void *buf);
extern int sce1394CrEui64(int nodeId, void *eui64);
extern int sce1394CrGenNumber(void);
extern int sce1394CrFindUnit(int index, u_int unitSpecId, u_int unitSwVer,
                             int *unitId);

#endif /* IOP_ILINK_H */
