/* Internal shared declarations for libcdvd split modules (SDK 2.4.2). */
#ifndef _PS2SDK_CDVD_INTERNAL_H
#define _PS2SDK_CDVD_INTERNAL_H

#include <eekernel.h>
#include <sif.h>
#include <sifrpc.h>
#include <libcdvd.h>

extern int SCE_CD_debug;
extern volatile int _sceCd_ncmd_semid;
extern volatile int _sceCd_scmd_semid;
extern volatile int _sceCd_c_cb_sem;
extern volatile u_int _sceCd_ee_read_mode;
extern volatile int sceCdCbfunc_num;
extern u_int _sceCd_Read_cur_pos;

extern sceSifClientData _sceCd_cd_ncmd;
extern sceSifClientData _sceCd_cd_scmd;
extern u_int _sceCd_ncmdsdata[];
extern u_int _sceCd_ncmdrdata[];
extern u_int _sceCd_scmdsdata[];
extern u_int _sceCd_scmdrdata[];
extern u_int _sceCd_rd_intr_data[];

extern int sceCdNcmdDiskReady(void);
extern int _sceCd_ncmd_prechk(int cmd);
extern int _sceCd_scmd_prechk(int cmd);
extern void _sceCd_cd_callback(void *arg);
extern void _sceCd_cd_read_intr(void *arg);

#define CDVD_UNCACHED(p) ((void *)((u_int)(p) | 0x20000000))

#endif /* _PS2SDK_CDVD_INTERNAL_H */
