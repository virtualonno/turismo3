#include "pdi/pdispu2/pdispu2_internal.h"

void pdiSpuClockInit(PdiSpuClock *clk) {
    clk->sema = pdiCreateSema(0);
    clk->sampleRate = 48000;
    clk->loopSamples = 0x7fffffff;
    clk->curUsec = 0;
    clk->stepSamples = 0;
    clk->curSamples = 0;
    clk->loopCount = 0;
    clk->startUsec = -1;
    clk->endUsec = -1;
    clk->pauseThid = 0;
    clk->paused = 0;
}

void pdiSpuClockSetStep(PdiSpuClock *clk, int stepSamples, int sampleRate) {
    if (clk != NULL) {
        clk->sampleRate = sampleRate;
        clk->stepSamples = stepSamples;
    }
}

void pdiSpuClockSetLoop(PdiSpuClock *clk, int loopSamples) {
    if (clk != NULL) {
        clk->loopSamples = loopSamples;
    }
}

void pdiSpuClockSetRange(PdiSpuClock *clk, long long startUsec, long long endUsec) {
    int oldstat;

    if (clk != NULL) {
        CpuSuspendIntr(&oldstat);
        clk->startUsec = startUsec;
        clk->endUsec = endUsec;
        CpuResumeIntr(oldstat);
        pdiSignalSema(clk->sema);
    }
}

int pdiSpuClockTick(PdiSpuClock *clk) {
    int oldstat;
    int done = 0;

    if (clk != NULL) {
        int curSamples;
        int loopSamples;
        int sampleRate;
        long long endUsec;
        long long curUsec;

        CpuSuspendIntr(&oldstat);
        curSamples = clk->curSamples;
        curSamples += clk->stepSamples;
        loopSamples = clk->loopSamples;
        sampleRate = clk->sampleRate;
        endUsec = clk->endUsec;
        if (curSamples > loopSamples) {
            curSamples -= loopSamples;
            clk->loopCount++;
        }
        clk->curSamples = curSamples;
        curUsec = ((long long)curSamples * 1000000) / (long long)sampleRate;
        clk->curUsec = curUsec;
        if (curUsec > endUsec) {
            done = 1;
        }
        CpuResumeIntr(oldstat);
    }
    return done;
}

void pdiSpuClockWaitStart(PdiSpuClock *clk) {
    int oldstat;
    int delay;

    if (clk == NULL) {
        return;
    }
    for (;;) {
        long long curUsec;
        long long startUsec;
        long long endUsec;

        if (pdiWaitSema(clk->sema) != 0) {
            return;
        }
        CpuSuspendIntr(&oldstat);
        curUsec = clk->curUsec;
        startUsec = clk->startUsec;
        endUsec = clk->endUsec;
        CpuResumeIntr(oldstat);
        delay = -1;
        if (curUsec < endUsec) {
            delay = (int)(startUsec - curUsec);
            if (delay < 0) {
                delay = 0;
            }
        }
        if (delay >= 0) {
            break;
        }
    }
    if (delay != 0) {
        DelayThread(delay);
    }
}

void pdiSpuClockPause(PdiSpuClock *clk) {
    if (clk != NULL) {
        clk->paused = 1;
    }
}

void pdiSpuClockResume(PdiSpuClock *clk) {
    int oldstat;
    int thid;

    if (clk != NULL) {
        CpuSuspendIntr(&oldstat);
        thid = 0;
        if (clk->paused != 0) {
            thid = clk->pauseThid;
            clk->paused = 0;
            clk->pauseThid = 0;
        }
        CpuResumeIntr(oldstat);
        if (thid != 0) {
            pdiWakeupThread(thid);
        }
    }
}

void pdiSpuClockCheckPause(PdiSpuClock *clk) {
    int oldstat;
    int thid;

    if (clk != NULL) {
        thid = GetThreadId();
        CpuSuspendIntr(&oldstat);
        if (clk->paused == 0) {
            thid = 0;
        }
        clk->pauseThid = thid;
        CpuResumeIntr(oldstat);
        if (thid != 0) {
            pdiSleepThread();
        }
    }
}

void pdiSpuClockStop(PdiSpuClock *clk) {
    int oldstat;
    int sema;

    pdiSpuClockResume(clk);
    if (clk != NULL) {
        CpuSuspendIntr(&oldstat);
        sema = clk->sema;
        clk->startUsec = -1;
        clk->endUsec = -1;
        clk->sema = 0;
        CpuResumeIntr(oldstat);
        if (sema != 0) {
            pdiDeleteSema(clk->sema);
        }
    }
}

void pdiSpuClockDestroy(PdiSpuClock *clk) {
    pdiSpuClockStop(clk);
}
