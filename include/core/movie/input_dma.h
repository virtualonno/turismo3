#ifndef CORE_MOVIE_INPUT_DMA_H
#define CORE_MOVIE_INPUT_DMA_H

#include "core/movie/frame_queue.h"
#include "gt3/edition.h"

namespace mpeg {

#if GT3_DUAL_MPEG_RPC
extern int blockBits, blockCount, blockMask, byteBits, blockSize, byteMask, bufferSize, bufferMask;
#else
enum {
    blockCount = 64, blockMask = blockCount - 1,
    byteBits = 14, blockSize = 1 << byteBits, byteMask = blockSize - 1,
    bufferSize = blockSize * blockCount, bufferMask = bufferSize - 1
};
#endif
extern int waitingThread;

struct InputTag {
    unsigned long command, payload;
};

void inputSpans(InputBuffer *input, char **first, int *n1, char **second, int *n2);
int startInput(InputBuffer *);
void updateInputDma(InputBuffer *);
void restoreInputDma(InputBuffer *);

} // namespace mpeg

#endif
