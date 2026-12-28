#ifndef IOP_PDISTR_H
#define IOP_PDISTR_H

#include "iop/libpdi.h"

/*
 * Polyphony Digital IOP streaming service (`pdistr`, module
 * `PDI_Streaming_service` v0x0106).
 *
 * Export table layout (9 ordinals, 0..8):
 *   0..3 : reserved / _retonly
 *   4    : pdiBgmPlay
 *   5    : pdiBgmStop
 *   6    : pdiBgmSetVolume
 *   7    : pdiMpegOpenRingBuf (JP) / _retonly (US/EU)
 *   8    : pdiMpegClose
 */

extern void pdiBgmPlay(int lsn, int sectors, int loop, int bufSize,
                       const char *path);                                     /* ord 4 */
extern void pdiBgmStop(void);                                                 /* ord 5 */
extern void pdiBgmSetVolume(int volume);                                      /* ord 6 */
#ifdef VERSION_JP
extern void pdiMpegOpenRingBuf(int noAudio, PdiRingBuf *srcRingBuf);          /* ord 7 (JP) */
#endif
extern void pdiMpegClose(void);                                               /* ord 8 */

#endif /* IOP_PDISTR_H */
