/* Clean-room PlayStation 2 libkernl interrupt-context thread workaround patch. */
#include <eekernel.h>
#include <eeregs.h>
#include "gt3/edition.h"
#include "gt3/edition_manifest.h"
#include "loader/thread.h"
#include "core/system/wake_queue.h"
#include "core/lib/kernel.h"

#if !GT3_SDK_224
unsigned char threadPatchImage[1856] = {
#include "content/kernel_patch_80076000_jp.inc"
};
#else
unsigned char threadPatchImage[1856] = {
#include "content/kernel_patch_80076000.inc"
};
#endif

unsigned char threadPatchVector[32] = {
#include "content/kernel_patch_00082000.inc"
};

int k_syscall_patch_table[] = {
    0x5a, (int)_kCopyBytes,
    0x5b, (int)0x80076000,
    GT3_KPATCH_SET_ALARM_SC, 0,
    GT3_KPATCH_ISET_ALARM_SC, 0,
    GT3_KPATCH_RELEASE_ALARM_SC, 0,
    GT3_KPATCH_IRELEASE_ALARM_SC, 0,
    0x12c, 0,
    0x08, 0,
};

static int k_wake_tid = 0;
static char k_wake_stack[1024];
static int k_wake_sema;
static struct kWakeQueue k_wake_queue;

enum {
    KernelPatchImageAddr = 0x80076000,
    KernelPatchVectorAddr = 0x00082000,
};

enum kWakeCmd {
    kWakeCmdWakeup = 0,
    kWakeCmdRotate = 1,
    kWakeCmdSuspend = 2,
};

void kInitPatch(void)
{
    u_int i;
    int *tbl;

    if (*T3_MODE & 0x100)
        return;

    tbl = k_syscall_patch_table;
    _kSetSyscall(tbl[0], (void *)tbl[1]);
    _kCopy((void *)KernelPatchImageAddr, threadPatchImage, sizeof(threadPatchImage));
    _kCopy((void *)KernelPatchVectorAddr, threadPatchVector, sizeof(threadPatchVector));
    FlushCache(0);
    FlushCache(2);
    _kSetSyscall(tbl[2], (void *)tbl[3]);
    for (i = 2; i < 8; ++i) {
        _kSetSyscall(tbl[i * 2], _kGetSyscall(tbl[i * 2]));
    }
}

static void kWakeThreadWorker(void *arg)
{
    struct kWakeQueue *q = (struct kWakeQueue *)arg;
    for (;;) {
        u_int idx;
        u_char cmd;
        WaitSema(k_wake_sema);
        idx = q->head & 0x1ff;
        q->head = idx + 1;
        cmd = q->entries[idx].cmd;
        switch (cmd) {
        case kWakeCmdWakeup:
            WakeupThread(q->entries[idx].arg);
            break;
        case kWakeCmdRotate:
            RotateThreadReadyQueue(q->entries[idx].arg);
            break;
        case kWakeCmdSuspend:
            SuspendThread(q->entries[idx].arg);
            break;
        default:
            kprintf("## internel error in libkernl.a!\n");
            break;
        }
    }
}

int kStartThreadPatch(void)
{
    struct ThreadParam tp;
    struct SemaParam sp;
    int tid;

    if (k_wake_tid > 0)
        return -1;

    sp.maxCount = 255;
    sp.initCount = 0;
    k_wake_sema = CreateSema(&sp);
    if (k_wake_sema < 0)
        return -1;

    tp.entry = kWakeThreadWorker;
    tp.stack = k_wake_stack;
    tp.stackSize = sizeof(k_wake_stack);
    tp.gpReg = &_gp;
    tp.initPriority = 0;
    tid = CreateThread(&tp);
    k_wake_tid = tid;
    if (tid < 0) {
        DeleteSema(k_wake_sema);
        return -1;
    }

    k_wake_queue.head = 0;
    k_wake_queue.tail = 0;
    StartThread(k_wake_tid, &k_wake_queue);
    ChangeThreadPriority(GetThreadId(), 1);
    return k_wake_tid;
}

int iWakeupThread(int thread_id)
{
    int self = iGetThreadId();
    u_int idx;

    if (self != thread_id)
        return _iWakeupThread(thread_id);
    if ((u_int)self >= 256 || !k_wake_tid)
        return -1;
    idx = k_wake_queue.tail & 0x1ff;
    k_wake_queue.tail = idx + 1;
    k_wake_queue.entries[idx].cmd = kWakeCmdWakeup;
    k_wake_queue.entries[idx].arg = (u_char)self;
    iSignalSema(k_wake_sema);
    return self;
}

int iRotateThreadReadyQueue(int priority)
{
    u_int idx;

    if ((u_int)priority >= 128 || !k_wake_tid)
        return -1;
    idx = k_wake_queue.tail & 0x1ff;
    k_wake_queue.tail = idx + 1;
    k_wake_queue.entries[idx].cmd = kWakeCmdRotate;
    k_wake_queue.entries[idx].arg = (u_char)priority;
    iSignalSema(k_wake_sema);
    return priority;
}

int iSuspendThread(int thread_id)
{
    int self = iGetThreadId();
    u_int idx;

    if (self != thread_id)
        return _iSuspendThread(thread_id);
    if ((u_int)self >= 256 || !k_wake_tid)
        return -1;
    idx = k_wake_queue.tail & 0x1ff;
    k_wake_queue.tail = idx + 1;
    k_wake_queue.entries[idx].cmd = kWakeCmdSuspend;
    k_wake_queue.entries[idx].arg = (u_char)self;
    iSignalSema(k_wake_sema);
    return self;
}
