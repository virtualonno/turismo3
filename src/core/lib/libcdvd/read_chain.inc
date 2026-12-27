#include "gt3/edition.h"

#if !GT3_SDK_224
#include "core/lib/cdvd_chain.h"
#define CD_CHAIN_BUFFER(name) extern CdChainPacket name
#include "core/lib/libcdvd/read.inc"

CdChainPacket chain_packet __attribute__((section(".bss"), aligned(64))) = {0};
#endif
