#ifndef CORE_SYSTEM_PORT_FLAGS_H
#define CORE_SYSTEM_PORT_FLAGS_H

struct PortFlags {
    unsigned char active, index, mode, state, pending;

    void clear();
};

#endif
