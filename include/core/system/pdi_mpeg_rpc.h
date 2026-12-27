#ifndef GT3_CORE_SYSTEM_PDI_MPEG_RPC_H
#define GT3_CORE_SYSTEM_PDI_MPEG_RPC_H

#include "gt3/edition.h"

namespace pdimpeg {

void init();
void open(int p0, int p1, int p2, const char *path);
void read(void *buf, int size);
#if GT3_DUAL_MPEG_RPC
void sendAudio(long long a, long long b);
#else
void sendAudio(long long a);
#endif
void close();

} // namespace pdimpeg

#endif
