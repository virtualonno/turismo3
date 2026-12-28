#ifdef VERSION_JP

#include "pdi/pdistr/pdistr_internal.h"

void pdiMpegAudioThread(void *arg) {
    MpegAudioCtx *ctx = (MpegAudioCtx *)arg;

    pdiAudioStreamInit(&ctx->stream, ctx->srcRingBuf, ctx->workBuf, 0);
    pdiAudioStreamRun(&ctx->stream);
    pdiAudioStreamFinish(&ctx->stream);
    pdiExitJoinThread(&ctx->thread);
}

#endif
