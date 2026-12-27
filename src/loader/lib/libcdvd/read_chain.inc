#include "gt3/edition.h"

#if !GT3_SDK_224
/* The loader keeps the chain packet private to sceCdReadChain. */
#define CD_CHAIN_BUFFER(name) \
    static CdChainPacket name __attribute__((section(".bss"), aligned(64))) = {0}
#include "core/lib/libcdvd/read.inc"
#endif
