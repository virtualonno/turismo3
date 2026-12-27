#ifndef GT3_CORE_LIB_PAD_PORT_H
#define GT3_CORE_LIB_PAD_PORT_H

#include "libpad_dma.h"

typedef struct {
    int command;
    int port;
    int slot;
    int result;
    int frame;
    void *iopAddress;
} PadOpenReply;

typedef struct {
    PadFrame *dma;
    void *work;
    void *iopAddress;
    int dmaId;
    int open;
    int resetWords[2];
} PadPortSlot;

#endif
