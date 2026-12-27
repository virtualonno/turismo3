#pragma implementation "control.h"
#include "core/system/control_registry.h"

int Control::enabled = 1;

template <class T>
static inline void clearValues(T *values, int count) {
    for (int i = count - 1; i >= 0; --i)
        values[i] = 0;
}

Control::Control() {
    linked = 0;
    previous = 0;
    next = 0;
    port = 0;
    portIndex = 0;
    mode = 0;
    current.mask = 0;
    current.buttons = 0;
    clearValues(current.banks, 2);
    last = current;
    repeating = 0;
    frames = 0;
    clearValues(pressure, 32);
}

Control::~Control() {
    if (linked)
        close();
}

void Control::resetInput() {
    portIndex = 1;
    mode = 0;
    current.buttons = 0;
    int i;
    for (i = 1; i >= 0; --i) current.banks[i] = 0;
    for (i = 31; i >= 0; --i) pressure[i] = 0;
}

void Control::copyInput(const Control *source) {
    int index = source->portIndex, kind = source->mode;
    portIndex = index;
    mode = kind;
    unsigned *dst = current.banks;
    int i = 1;
    const unsigned *src = source->current.banks;
    for (; i != -1; --i) *dst++ = *src++;
    current.buttons = source->current.buttons;
    int *out = pressure;
    const int *in = source->pressure;
    for (int i = 31; i != -1; --i) *out++ = *in++;
}

void Control::open(int index) {
    controlRegistry.add(this, index);
}

void Control::close() {
    controlRegistry.remove(this);
}

// Pads without pressure-sensitive buttons report half pressure for each button held.
void Control::finishFrame() {
    int type = mode & 31;
    if (type != 4 && type != 7) return;
    unsigned mask = current.banks[0];
    pressure[5] = mask & 0x8000 ? 128 : 0;
    pressure[4] = mask & 0x2000 ? 128 : 0;
    pressure[6] = mask & 0x1000 ? 128 : 0;
    pressure[7] = mask & 0x4000 ? 128 : 0;
    pressure[8] = mask & 0x10 ? 128 : 0;
    pressure[9] = mask & 0x20 ? 128 : 0;
    pressure[10] = mask & 0x40 ? 128 : 0;
    pressure[11] = mask & 0x80;
    pressure[12] = mask & 4 ? 128 : 0;
    pressure[13] = mask & 8 ? 128 : 0;
    pressure[14] = mask & 1 ? 128 : 0;
    pressure[15] = mask & 2 ? 128 : 0;
}

void Control::beginFrame() {
    last = current;
    current.mask = ~0u;
}

void Control::attach(Control **head) {
    beginFrame();
    previous = 0;
    next = *head;
    if (*head) (*head)->previous = this;
    *head = this;
    linked = 1;
}

void Control::detach(Control **head) {
    if (next) next->previous = previous;
    if (previous) previous->next = next;
    else *head = next;
    linked = 0;
}

void Control::poll() {
    beginFrame();
    if (port) port->poll(this);
    finishFrame();
}

void Control::sample() {
    beginFrame();
    if (port) port->sample(this);
    finishFrame();
}

unsigned Control::buttons() {
    return current.buttons;
}

unsigned Control::pressed() {
    unsigned now = (current.buttons & last.mask);
    unsigned before = (~last.buttons & current.mask);
    return now & before;
}

unsigned Control::released() {
    unsigned now = (~current.buttons & last.mask);
    unsigned before = (last.buttons & current.mask);
    return now & before;
}

int Control::analog(int axis) {
    return pressure[axis];
}

int Control::status() {
    return port->status();
}

void Control::setMotor(int motor, int value) {
    port->setMotor(motor, value);
}

void Control::stopMotors() {
    port->stopMotors();
}

int Control::repeat(unsigned mask, int delay, int interval) {
    if (!(buttons() & mask)) return 0;
    if (pressed() & mask) {
        repeating = 0;
        frames = 0;
        return 1;
    }
    ++frames;
    if (!repeating) {
        if (frames > delay) {
            frames = 0;
            repeating = 1;
            return 1;
        }
    } else if (frames > interval) {
        frames = 0;
        return 1;
    }
    return 0;
}
