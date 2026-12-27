#include "core/system/control_ports.h"
#include "core/system/port_packets.h"

int isPortConnected(int port);
int isPortPollingEnabled();

extern "C" {
int localPortIndex();

void initializeLinkedPort(IEEE1394Port *port, int index, SteeringPSPort *source) {
    port->number = index;
    PSPort *pad = &port->pad;
    USBSteeringPort *wheel = &port->wheel;
    pad->initialize(0);
    initializeWheel(wheel, 0);
    SteeringPSPort *local = &port->local;
    port->source = source;
    local->pad = pad;
    local->wheel = wheel;
}

int sendLinkedPort(IEEE1394Port *port) {
    if (!isPortPollingEnabled() || !isPortConnected(port->number))
        return 0;
    writeSteeringPair(port->source, outputPacket()->data);
    return transmitPortOutput();
}

void receiveLinkedPort(IEEE1394Port *port) {
    if (isPortPollingEnabled() && isPortConnected(port->number)) {
        PortPacket *packet = mappedPacket(port->number);
        if (packet)
            readSteeringPair(&port->local, packet->data);
    }
}
}

void IEEE1394Port::poll(Control *) {
}

void IEEE1394Port::sample(Control *control) {
    if (isPortConnected(number))
        local.SteeringPSPort::poll(control);
}

void IEEE1394Port::setMotor(int motor, int strength) {
    if (number == localPortIndex())
        source->setMotor(motor, strength);
}

void IEEE1394Port::stopMotors() {
    if (number == localPortIndex())
        source->stopMotors();
}

int IEEE1394Port::status() {
    return isPortConnected(number) != 0;
}
