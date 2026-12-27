/* One EE CD/DVD object. The 2.2.2 build also links the position,
   read and stream modules, in this order. */
#include "gt3/edition.h"
#include "loader/cdvd.h"
#include "core/lib/libcdvd/callbacks.inc"
#if !GT3_SDK_224
#include "lib/libcdvd/cdvd001.c"
#endif
#include "core/lib/libcdvd/search.inc"
#if !GT3_SDK_224
#include "lib/libcdvd/cdvd003.c"
#endif
#include "loader/lib/libcdvd/read_chain.inc"
#include "core/lib/libcdvd/commands.inc"
#if !GT3_SDK_224
#include "lib/libcdvd/cdvd047.c"
#include "lib/libcdvd/stream_rpc.inc"
#endif
