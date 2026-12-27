/* Clean-room PlayStation 2 SIF Command ABI header. */
#ifndef _PS2SDK_SIFCMD_H
#define _PS2SDK_SIFCMD_H

#include <eetypes.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SIF_CMDI_SYSTEM       0x80000000U
#define SIF_CMDC_CHANGE_SADDR (SIF_CMDI_SYSTEM | 0x00)
#define SIF_CMDC_SET_SREG     (SIF_CMDI_SYSTEM | 0x01)
#define SIF_CMDC_INIT_CMD     (SIF_CMDI_SYSTEM | 0x02)
#define SIF_CMDC_RESET_CMD    (SIF_CMDI_SYSTEM | 0x03)

#define SIF_CMD_FLG 0x20000

typedef struct {
    u_int psize : 8;
    u_int dsize : 24;
    u_int daddr;
    u_int fcode;
    u_int opt;
} sceSifCmdHdr;

typedef void (*sceSifCmdHandler)(void *packet, void *data);

typedef struct {
    sceSifCmdHandler func;
    void *data;
} sceSifCmdData;

typedef struct {
    sceSifCmdHdr chdr;
    void *newaddr;
} sceSifCmdCSData;

typedef struct {
    sceSifCmdHdr chdr;
    int index;
    u_int value;
} sceSifCmdSRData;

void sceSifInitCmd(void);
void sceSifExitCmd(void);
u_int sceSifGetSreg(int index);
u_int sceSifSetSreg(int index, u_int value);
sceSifCmdData *sceSifSetCmdBuffer(sceSifCmdData *db, int size);
sceSifCmdData *sceSifSetSysCmdBuffer(sceSifCmdData *db, int size);
void sceSifAddCmdHandler(u_int fid, sceSifCmdHandler func, void *data);
void sceSifRemoveCmdHandler(u_int fid);
u_int sceSifSendCmd(u_int fid, void *pp, int ps, void *src, void *dest, int size);
u_int isceSifSendCmd(u_int fid, void *pp, int ps, void *src, void *dest, int size);

#ifdef __cplusplus
}
#endif

#endif /* _PS2SDK_SIFCMD_H */
