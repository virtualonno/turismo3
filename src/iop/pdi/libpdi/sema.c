#include "iop/libpdi.h"

int pdiCreateSema(int initCount) {
    return pdiCreateSemaEx(0, initCount, 1, 0);
}

int pdiCreateSemaEx(unsigned int attr, int initCount, int maxCount,
                    unsigned int option) {
    struct SemaParam param;
    int semid;

    param.attr = attr;
    param.initCount = initCount;
    param.maxCount = maxCount;
    param.option = option;
    for (;;) {
        semid = CreateSema(&param);
        if (semid >= 0) {
            return semid;
        }
        DelayThread(1000);
    }
}

int pdiDeleteSema(int semid) {
    return DeleteSema(semid);
}

int pdiWaitSema(int semid) {
    return WaitSema(semid);
}

int pdiPollSema(int semid) {
    return PollSema(semid);
}

int pdiSignalSema(int semid) {
    return (GetThreadId() < 0 ? iSignalSema : SignalSema)(semid);
}
