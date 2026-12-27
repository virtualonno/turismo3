#include "core/save/memory_card.h"
#include "core/system/pdi_client_rpc.h"
#include <eekernel.h>

extern "C" void exitWorkerThread(McWorker *worker) {
    ChangeThreadPriority(GetThreadId(), 1);
    pdistdSignalSema(worker->completionSema);
    ExitDeleteThread();
}
