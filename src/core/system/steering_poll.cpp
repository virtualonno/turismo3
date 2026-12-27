#include "core/system/control_ports.h"

extern "C" {
unsigned char *writePadPacket(PSPort *pad, unsigned char *dst);
const unsigned char *readPadPacket(PSPort *pad, const unsigned char *src);
unsigned char *writeWheelPacket(USBSteeringPort *wheel, unsigned char *dst);
const unsigned char *readWheelPacket(USBSteeringPort *wheel, const unsigned char *src);
}

/* Reads a player's pad and steering wheel as one control. With both connected, the
   buttons combine, the pad fills the first bank and 16 pressures, and the wheel fills
   the second bank and the next three pressures. */
void SteeringPSPort::poll(Control *out) {
    Control padInput, wheelInput;
    padInput.setEnabled(out->isEnabled());
    wheelInput.setEnabled(out->isEnabled());
    pad->poll(&padInput);
    wheel->poll(&wheelInput);
    if (!padInput.portIndex) {
        out->copyInput(&wheelInput);
    } else if (!wheelInput.portIndex) {
        out->copyInput(&padInput);
    } else {
        out->portIndex = 1;
        out->mode = padInput.mode | wheelInput.mode;
        out->current.banks[0] = padInput.current.banks[0];
        out->current.banks[1] = wheelInput.current.banks[0];
        out->current.buttons = padInput.buttons() | wheelInput.buttons();
        for (int i = 0; i < 16; ++i)
            out->pressure[i] = padInput.pressure[i];
        for (int i = 0; i < 3; ++i)
            out->pressure[i + 16] = wheelInput.pressure[i];
    }
}

void SteeringPSPort::sample(Control *) {
}

void SteeringPSPort::setMotor(int channel, int strength) {
    if (wheel->index == 1) wheel->setMotor(channel, strength);
    else pad->setMotor(channel, strength);
}

void SteeringPSPort::stopMotors() {
    pad->stopMotors();
    wheel->stopMotors();
}

int SteeringPSPort::status() {
    return 1;
}

extern "C" {

unsigned char *writeSteeringPair(SteeringPSPort *port, unsigned char *dst) {
    dst = writeWheelPacket(port->wheel, dst);
    return writePadPacket(port->pad, dst);
}

const unsigned char *readSteeringPair(SteeringPSPort *port, const unsigned char *src) {
    src = readWheelPacket(port->wheel, src);
    return readPadPacket(port->pad, src);
}

}

void setPair08(int *p, int x, int y) {
    p[2] = x;
    p[3] = y;
}

SteeringPSPort::SteeringPSPort() : pad(0), wheel(0) {}
