#ifndef GT3_CORE_SYSTEM_PORT_SIGNAL_H
#define GT3_CORE_SYSTEM_PORT_SIGNAL_H

struct PortSignal {
    int state, semaphore, pending;
};

#endif
