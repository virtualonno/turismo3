#ifndef GT3_CORE_SYSTEM_WAKE_QUEUE_H
#define GT3_CORE_SYSTEM_WAKE_QUEUE_H

#include <eekernel.h>

struct kWakeEntry {
    u_char cmd;
    u_char arg;
};

struct kWakeQueue {
    u_int head;
    u_int tail;
    struct kWakeEntry entries[512];
};

#endif
