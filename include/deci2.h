/* Clean-room PlayStation 2 DECI2 Debug Interface ABI header. */
#ifndef _PS2SDK_DECI2_H
#define _PS2SDK_DECI2_H

#include <eetypes.h>

#ifdef __cplusplus
extern "C" {
#endif

int sceDeci2Open(u_short protocol, void *opt, void (*handler)(int event, int param, void *opt));
int sceDeci2Close(int s);
int sceDeci2ReqSend(int s, char dest);
void sceDeci2Poll(int s);
int sceDeci2ExRecv(int s, void *buf, u_short len);
int sceDeci2ExSend(int s, void *buf, u_short len);
int sceDeci2ExReqSend(int s, char dest);
int sceDeci2ExLock(int s);
int sceDeci2ExUnLock(int s);

#ifdef __cplusplus
}
#endif

#endif /* _PS2SDK_DECI2_H */
