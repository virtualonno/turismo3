#ifndef GT3_CORE_LIB_CDVD_CHAIN_H
#define GT3_CORE_LIB_CDVD_CHAIN_H

#include "core/lib/cdvd_packets.h"

/* In CORE the chained read buffer has external linkage. */
extern CdChainPacket chain_packet __asm__("cdvd_chain_packet");

#endif
