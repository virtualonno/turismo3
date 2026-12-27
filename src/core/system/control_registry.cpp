#include "core/system/control_registry.h"
#include "core/system/steering_port.h"
#include "core/system/pdi_client_rpc.h"

extern "C" int localPortIndex();

ControlRegistry controlRegistry;
Control defaultControl;

void ControlRegistry::lock() {
    WaitSema(semaphore);
}

void ControlRegistry::unlock() {
    pdistdSignalSema(semaphore);
}

void ControlRegistry::initialize() {
    semaphore = pdistdCreateSema(1);
    openPads();
    int i;
    for (i = 0; i < 8; ++i) padPorts[i].initialize(i);
    for (i = 0; i < 2; ++i) initializeWheel(&wheelPorts[i], i);
    steeringPorts[0].initialize(&padPorts[0], &wheelPorts[0]);
    steeringPorts[1].initialize(&padPorts[4], &wheelPorts[1]);
    for (i = 0; i < 8; ++i) initializeLinkedPort(&linkPorts[i], i, &steeringPorts[0]);
    head = 0;
    defaultControl.resetInput();
}

void ControlRegistry::shutdown() {
    closePads();
    DeleteSema(semaphore);
}

int ControlRegistry::poll() {
    readPads();
    int i;
    for (i = 0; i < 8; ++i) pollPad(&padPorts[i]);
    signalPortWorker();
    for (i = 0; i < 2; ++i) wheelPorts[i].update();
    for (i = 0; i < 2; ++i) steeringPorts[i].update();
    lock();
    for (Control *c = head; c; c = c->next) c->poll();
    unlock();
    return 1;
}

extern "C" int exchangeLinkedInputs(ControlRegistry *registry) {
    int sent = 0;
    if (localPortIndex() >= 0)
        sent = sendLinkedPort(&registry->linkPorts[localPortIndex()]);
    if (!sent) return 0;
    for (int i = 0; i < 8; ++i) receiveLinkedPort(&registry->linkPorts[i]);
    for (Control *control = registry->head; control; control = control->next)
        control->sample();
    return 1;
}

void ControlRegistry::add(Control *control, int index) {
    if (index >= 0 && index < 8)
        control->setPort(&padPorts[index]);
    else if (index >= 10 && index < 12)
        control->setPort(&wheelPorts[index - 10]);
    else if (index >= 12 && index < 20)
        control->setPort(&linkPorts[index - 12]);
    else if (index >= 20 && index < 22)
        control->setPort(&steeringPorts[index - 20]);
    lock();
    if (control->port) control->port->poll(control);
    control->attach(&head);
    unlock();
}

void ControlRegistry::remove(Control *control) {
    lock();
    control->detach(&head);
    unlock();
}

void clearControlRegistryHead(unsigned int registry) {
    ((ControlRegistry *)registry)->head = 0;
}

int ControlRegistry::active(int index) const {
    if (index >= 0 && index < 8)
        return static_cast<const PortBase *>(&padPorts[index])->index;
    if (index >= 10 && index < 12)
        return static_cast<const PortBase *>(&wheelPorts[index - 10])->index;
    if (index >= 12 && index < 20)
        return static_cast<const PortBase *>(&linkPorts[index - 12])->index;
    return 0;
}
