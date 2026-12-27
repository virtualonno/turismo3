#ifndef GT3_LOADER_CDVD_H
#define GT3_LOADER_CDVD_H

#include <eetypes.h>

/* The loader names the power callback and the read position separately
   from CORE. The callback and N-command code use the same storage types. */
extern void (*cdvd_user_cb)(void *) __asm__("cdvd_power_callback");
extern void *cdvd_user_cb_arg __asm__("cdvd_power_arg");
extern u_int _sceCd_Read_cur_pos __asm__("cdvd_read_pos");

#endif
