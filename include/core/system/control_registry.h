#ifndef CORE_SYSTEM_CONTROL_REGISTRY_H
#define CORE_SYSTEM_CONTROL_REGISTRY_H

#include "core/system/control_ports.h"

struct ControlRegistry {
    Control *head;
    PSPort padPorts[8];
    USBSteeringPort wheelPorts[2];
    SteeringPSPort steeringPorts[2];
    IEEE1394Port linkPorts[8];
    unsigned char reserved[4];
    int semaphore;

    void lock();
    void unlock();
    static void openPads();
    static void readPads();
    void initialize();
    int poll();
    static void closePads();
    void shutdown();
    void remove(Control *control);
    int active(int index) const;
    void add(Control *control, int index);
};

extern ControlRegistry controlRegistry;
extern Control defaultControl;

#endif
