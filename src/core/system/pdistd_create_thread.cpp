#include "core/system/pdi_client_rpc.h"
#include <eekernel.h>

extern int _gp;

namespace pdistd {

int createThread(void (*entry)(void *), int priority, void *stack, int size) {
    ThreadParam thread;
    thread.entry = entry;
    thread.stack = stack;
    thread.stackSize = size;
    thread.initPriority = priority;
    thread.gpReg = &_gp;
    thread.option = 0;
    int id;
    while ((id = CreateThread(&thread)) == -1) pdistdYieldThread();
    return id;
}

} // namespace pdistd
