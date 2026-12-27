#include "core/movie/ipu_dma.h"
#include <eekernel.h>

namespace mpeg {

void armDecoder() {
    DIntr();
    volatile DecoderState *state = &decoderState;
    state->flags = DmaPending | IpuPending;
    EIntr();
    EnableIntc(INTC_IPU);
    enableOutputInterrupt();
}

} // namespace mpeg
