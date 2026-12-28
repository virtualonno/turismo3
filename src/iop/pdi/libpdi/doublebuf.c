#include "iop/libpdi.h"

void pdiDoubleBufInit(PdiDoubleBuf *db) {
    db->readWaitThid = 0;
    db->writeWaitThid = 0;
    db->count = 0;
    db->emptyFlag = 1;
    db->fullFlag = 0;
}

void pdiDoubleBufWakeAll(PdiDoubleBuf *db) {
    int oldstat;
    int rthid;
    int wthid;

    CpuSuspendIntr(&oldstat);
    rthid = db->readWaitThid;
    wthid = db->writeWaitThid;
    db->readWaitThid = 0;
    db->writeWaitThid = 0;
    CpuResumeIntr(oldstat);
    if (rthid) {
        pdiWakeupThread(rthid);
    }
    if (wthid) {
        pdiWakeupThread(wthid);
    }
}

int pdiDoubleBufConsume(PdiDoubleBuf *db, int wait) {
    int oldstat;
    int count;
    int empty;
    int sleepThid;
    int wakeThid;

    CpuSuspendIntr(&oldstat);
    count = db->count - 1;
    if (count < 0) {
        count = 0;
    }
    if (count == 0) {
        empty = 1;
    } else {
        empty = 0;
        wait = 0;
    }
    sleepThid = 0;
    db->count = count;
    db->emptyFlag = empty;
    if (wait) {
        sleepThid = GetThreadId();
    }
    wakeThid = db->writeWaitThid;
    db->readWaitThid = sleepThid;
    db->writeWaitThid = 0;
    CpuResumeIntr(oldstat);
    if (wakeThid) {
        pdiWakeupThread(wakeThid);
    }
    if (sleepThid) {
        pdiSleepThread();
        empty = db->emptyFlag;
    }
    return empty;
}

int pdiDoubleBufProduce(PdiDoubleBuf *db, int wait) {
    int oldstat;
    int count;
    int full;
    int wakeThid;
    int sleepThid;

    CpuSuspendIntr(&oldstat);
    count = db->count + 1;
    if (count >= 3) {
        count = 2;
    }
    if (count == 2) {
        full = 1;
    } else {
        full = 0;
        wait = 0;
    }
    wakeThid = db->readWaitThid;
    sleepThid = 0;
    db->count = count;
    db->fullFlag = full;
    db->readWaitThid = 0;
    if (wait) {
        sleepThid = GetThreadId();
    }
    db->writeWaitThid = sleepThid;
    CpuResumeIntr(oldstat);
    if (wakeThid) {
        pdiWakeupThread(wakeThid);
    }
    if (sleepThid) {
        pdiSleepThread();
        full = db->fullFlag;
    }
    return full;
}

void pdiDoubleBufFlush(PdiDoubleBuf *db) {
    int oldstat;
    int wakeThid;
    int sleepThid;

    for (;;) {
        CpuSuspendIntr(&oldstat);
        wakeThid = db->readWaitThid;
        sleepThid = 0;
        db->readWaitThid = 0;
        if (db->count != 0) {
            sleepThid = GetThreadId();
        }
        db->writeWaitThid = sleepThid;
        CpuResumeIntr(oldstat);
        if (wakeThid) {
            pdiWakeupThread(wakeThid);
        }
        if (!sleepThid) {
            break;
        }
        pdiSleepThread();
    }
}

int pdiDoubleBufTakeEmptyFlag(PdiDoubleBuf *db) {
    int oldstat;
    int val;

    CpuSuspendIntr(&oldstat);
    val = db->emptyFlag;
    db->emptyFlag = 0;
    CpuResumeIntr(oldstat);
    return val;
}

int pdiDoubleBufTakeFullFlag(PdiDoubleBuf *db) {
    int oldstat;
    int val;

    CpuSuspendIntr(&oldstat);
    val = db->fullFlag;
    db->fullFlag = 0;
    CpuResumeIntr(oldstat);
    return val;
}
