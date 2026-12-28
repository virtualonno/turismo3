#ifndef IOP_PDICDVD_H
#define IOP_PDICDVD_H

#include "iop/libpdi.h"

/*
 * Polyphony Digital IOP CD/DVD streaming library (`pdicdvd`, module
 * `PDI_CDVD_Manager` v0x0105).
 */

typedef struct PdiCdvdRequest {
    struct PdiCdvdRequest *prev;
    struct PdiCdvdRequest *next;
    int doneSema;
    u_char active;
    u_char queued;
    u_char retry;
    u_char priority;
    u_int lsn;
    u_int sectors;
    void *buf;
    int error;
} PdiCdvdRequest;

typedef struct PdiCdvdStream {
    PdiJoinThread thread;
    PdiRingBuf *ringBuf;
    int priority;
    u_int lsn;
    int sectors;
    u_char loop;
    u_char retry;
    u_char error;
} PdiCdvdStream;

extern void pdiCdvdInitRequest(PdiCdvdRequest *req);         /* ord  4 */
extern void pdiCdvdEnqueueRequest(PdiCdvdRequest *req);      /* ord  5 */
extern void pdiCdvdDequeueRequest(PdiCdvdRequest *req);      /* ord  6 */
extern void pdiCdvdWaitRequest(PdiCdvdRequest *req);         /* ord  7 */
extern void pdiCdvdReadSync(PdiCdvdRequest *req);            /* ord  8 */
extern void pdiCdvdCancelRequest(PdiCdvdRequest *req);       /* ord  9 */
extern PdiCdvdRequest *pdiCdvdAcquire(int priority);         /* ord 11 */
extern void pdiCdvdRelease(PdiCdvdRequest *req);             /* ord 12 */
extern void pdiCdvdInitStream(PdiCdvdStream *stream);        /* ord 13 */
extern void pdiCdvdReadStream(PdiCdvdStream *stream);        /* ord 14 */
extern void pdiCdvdReadStreamThread(void *arg);              /* ord 17 */
extern void pdiCdvdStub20(void);                             /* ord 20 */

#endif /* IOP_PDICDVD_H */
