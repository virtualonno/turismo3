#ifndef IOP_MCSERV_H
#define IOP_MCSERV_H

#define MCSERV_RPC_SID          0x80000400

#define MC_RPCCMD_GET_INFO      0x01
#define MC_RPCCMD_OPEN          0x02
#define MC_RPCCMD_CLOSE         0x03
#define MC_RPCCMD_SEEK          0x04
#define MC_RPCCMD_READ          0x05
#define MC_RPCCMD_WRITE         0x06
#define MC_RPCCMD_FLUSH         0x0a
#define MC_RPCCMD_CH_DIR        0x0c
#define MC_RPCCMD_GET_DIR       0x0d
#define MC_RPCCMD_SET_INFO      0x0e
#define MC_RPCCMD_DELETE        0x0f
#define MC_RPCCMD_FORMAT        0x10
#define MC_RPCCMD_UNFORMAT      0x11
#define MC_RPCCMD_GET_ENT       0x12
#define MC_RPCCMD_CHG_PRIO      0x14
#define MC_RPCCMD_GET_SLOT_MAX  0x15
#define MC_RPCCMD_CHECK_BLOCK   0x33
#define MC_RPCCMD_INIT          0xfe

/* Exported by mcserv (ord 5) */
extern int sceMcChangeThreadPriority(int priority);

#endif /* IOP_MCSERV_H */
