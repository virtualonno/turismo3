#include "ee_hw.h"

extern "C" void pdistdYieldThread(void);
extern "C" int CreateSema(unsigned int *request);

extern "C" int pdistdCreateSema(unsigned int argument) {
    unsigned int request[6];
    request[1] = 1;
    request[2] = argument;
    request[5] = 0;
    int status;
    while ((status = CreateSema(request)) == -1) {
        pdistdYieldThread();
    }
    if (status == 0) return pdistdCreateSema(argument);
    return status;
}

extern "C" int GetThreadId(void);
extern "C" void ReferThreadStatus(int thread, int *status);
extern "C" void ChangeThreadPriority(int thread, int priority);
extern "C" void RotateThreadReadyQueue(int priority);
extern "C" void spinDelay(long delay);

extern "C" void pdistdYieldThread(void) {
    int status[12];
    int thread = GetThreadId();
    ReferThreadStatus(thread, status);
    ChangeThreadPriority(thread, 126);
    for (int remaining = 99; remaining >= 0; --remaining) {
        spinDelay(10);
        RotateThreadReadyQueue(126);
    }
    ChangeThreadPriority(thread, status[6]);
}

extern "C" int iSignalSema(int semaphore);

extern "C" int pdistdSignalSema(int semaphore) {
    (void)ee_mfc0_status();
    return iSignalSema(semaphore);
}
