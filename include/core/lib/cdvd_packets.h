#ifndef GT3_CORE_LIB_CDVD_PACKETS_H
#define GT3_CORE_LIB_CDVD_PACKETS_H

#include <eetypes.h>
#include <libcdvd.h>

/* Search returns the 32-byte directory entry and four more bytes. */
typedef struct {
    sceCdlFILE file;
    unsigned char pad20[4];
} CdFile36;

typedef struct {
    CdFile36 file;
    char path[256];
    void *self;
} CdSearchPacket;

typedef struct {
    int len1;
    int len2;
    u_char *dst1;
    u_char *dst2;
    u_char buf1[64];
    u_char buf2[64];
} CdReadIntrData;

typedef struct {
    u_int lbn;
    u_int sectors;
    void *buffer;
    sceCdRMode mode;
    CdReadIntrData *intr;
    u_int *position;
} CdReadPacket;

typedef struct {
    u_int tag[195];
    sceCdRMode mode;
    u_int *position;
} CdChainPacket;

typedef struct {
    u_short command;
    u_short size;
    u_char data[128];
} CdNcmdPacket;

#endif
