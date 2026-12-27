#include "core/save/memory_card.h"
#include "core/system/pdi_client_rpc.h"
#include <eekernel.h>

namespace pdistd {

typedef void (*ThreadEntry)(void *);

int createThread(ThreadEntry entry, int priority, void *stack, int size);

int startThread(ThreadEntry entry, void *arg, int priority, void *stack, int size) {
    int id = createThread(entry, priority, stack, size);
    while (StartThread(id, arg) != id) pdistdYieldThread();
    return id;
}

} // namespace pdistd

extern "C" int startWorkerThread(McWorker *worker, void (*entry)(McContext *), void *arg,
                                 int priority, void *stack, int size) {
    worker->completionSema = pdistdCreateSema(0);
    worker->threadId = pdistd::startThread((pdistd::ThreadEntry)entry, arg, priority, stack, size);
    return worker->threadId;
}

// A worker publishes its completion semaphore immediately after its id.
extern "C" int joinWorkerThread(McWorker *thread) {
    WaitSema(thread->completionSema);
    return DeleteSema(thread->completionSema);
}
