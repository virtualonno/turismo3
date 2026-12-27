#include "ee_hw.h"
#include "gt3/compiler.h"
#include "core/system/control_registry.h"
#include "core/system/pad_worker.h"
#include "core/system/pdi_client_rpc.h"
#include <eekernel.h>
#include <libpad.h>
#include <string.h>

extern "C" int disableInterrupts();
extern "C" int scePadSetWarningLevel(int);
extern "C" int scePadEnd();
extern unsigned char steeringCurve[];

namespace pdistd {
int startThread(void (*entry)(void *), void *arg, int priority, void *stack, int size);
}

u_long128 padDmaBuffers[8][16] __attribute__((section(".bss"), aligned(64))) = { { 0 } };
unsigned char padWorkerStack[4096] __attribute__((section(".bss"), aligned(64))) = { 0 };
PadWorker portSignal __attribute__((section(".bss")));

static const PadType padTypes[] __attribute__((aligned(8))) = {
    { 0x41, { 0 }, padDigital }, { 0x73, { 0 }, padAnalog }, { 0x79, { 0 }, padPressure },
    { 0, { 0 }, padNone },
};

struct PadMotors {
    signed char values[3];
};

// Switch a DualShock pad from its digital mode to mode 7 and lock it there.
inline int PadWorkerSlot::requestMode(int index) {
    int count = scePadInfoMode(index >> 2, index & 3, 4, -1);
    int current = scePadInfoMode(index >> 2, index & 3, 1, 0);
    int extended = scePadInfoMode(index >> 2, index & 3, 2, 0);
    int mode = extended ? extended : current;
    for (int i = 0; i < count; ++i) {
        if (scePadInfoMode(index >> 2, index & 3, 4, i) == 7 && mode != 7) {
            if (scePadSetMainMode(index >> 2, index & 3, i, 3) == 1) {
                modeStep = padStepWaiting;
                pressureStep = padStepQuery;
            }
            return 0;
        }
    }
    modeStep = padStepDone;
    return 1;
}

inline int PadWorkerSlot::awaitRequest(int index, unsigned char &step) {
    int request = scePadGetReqState(index >> 2, index & 3);
    if (request == 0) {
        step = padStepDone;
        return 1;
    }
    if (request == 1) {
        step = padStepRequest;
        return 1;
    }
    return 0;
}

inline int PadWorkerSlot::queryPressure(int index) {
    if (!pressureActive() && scePadInfoPressMode(index >> 2, index & 3) == 1) {
        pressureStep = padStepRequest;
        return 0;
    }
    pressureStep = padStepDone;
    return 1;
}

inline void PadWorkerSlot::updateActuators() {
    int enabled = disableInterrupts();
    memset(&actuators, 0, sizeof(actuators));
    switch (workerReport.data[1]) {
    case 0x41:
    case 0x53:
    case 0x73:
    case 0x79: {
        int small = motors[0];
        int large = motors[1];
        if (motorCount == 1) {
            // A single motor also stands in for a strong large motor.
            if (!small) small = large > 96;
            large = 0x40;
        }
        actuators.values[0] = small;
        actuators.values[1] = large;
        break;
    }
    }
    if (enabled) ee_ei();
}

inline void PadWorkerSlot::stepMotors(int index) {
    switch (motorStep) {
    case padStepRequest:
        motorCount = scePadInfoAct(index >> 2, index & 3, -1, 0);
        if (motorCount == 0) {
            motorStep = padStepDone;
        } else {
            for (int i = 0; i < 6; ++i)
                alignment[i] = i < motorCount ? i : 0xff;
            if (scePadSetActAlign(index >> 2, index & 3, alignment) == 1) motorStep = padStepWaiting;
        }
        break;
    case padStepWaiting:
        updateActuators();
        if (memcmp(&sentActuators, &actuators, sizeof(actuators))) {
            scePadSetActDirect(index >> 2, index & 3, (unsigned char *)&actuators);
            sentActuators = actuators;
        }
        break;
    }
}

// Settle the main mode, then pressure mode, then drive the motors. A step
// that still awaits the pad returns and resumes on the next poll.
inline void PadWorkerSlot::negotiate(int index) {
    for (;;) {
        switch (modeStep) {
        case padStepRequest:
            if (!requestMode(index)) return;
            continue;
        case padStepWaiting:
            if (!awaitRequest(index, modeStep)) return;
            continue;
        }
        for (;;) {
            switch (pressureStep) {
            case padStepQuery:
                if (!queryPressure(index)) return;
                continue;
            case padStepRequest:
                if (scePadEnterPressMode(index >> 2, index & 3) == 1) pressureStep = padStepWaiting;
                return;
            case padStepWaiting:
                if (!awaitRequest(index, pressureStep)) return;
                continue;
            }
            stepMotors(index);
            switch (scePadGetState(index >> 2, index & 3)) {
            case 2:
            case 6:
                connected = 1;
                break;
            }
            return;
        }
    }
}

inline void PadWorker::poll() {
    for (int i = 0; i < 8; i += 4) {
        PadWorkerSlot *pad = &pads[i];
        if (!scePadRead(i >> 2, i & 3, pad->workerReport.data)) {
            pad->workerReport.data[0] = 0xff;
            pad->workerReport.data[1] = 0;
        }
        switch (scePadGetState(i >> 2, i & 3)) {
        case 0:
        case 7:
            resetPadBuffer(pad);
            break;
        case 2:
        case 6:
            pad->negotiate(i);
            break;
        }
    }
    pending = 0;
}

inline int PadWorker::wait() {
    // closePads stores its semaphore here from another thread to stop the worker.
    volatile int &stop = state;
    WaitSema(semaphore);
    return stop < 0;
}

extern "C" void resetPadBuffer(PadWorkerSlot *slot) {
    int enabled = disableInterrupts();
    slot->modeStep = padStepRequest;
    slot->pressureStep = padStepQuery;
    slot->motorStep = padStepRequest;
    slot->workerReport.data[0] = 0xff;
    slot->connected = 0;
    slot->workerReport.data[1] = 0;
    memset(&slot->sentActuators, -1, sizeof(slot->sentActuators));
    memset(&slot->actuators, 0, sizeof(slot->actuators));
    if (enabled) ee_ei();
}

extern "C" void runPadWorker(void *argument) {
    PadWorker *worker = (PadWorker *)argument;
    while (worker->wait()) worker->poll();
    pdistdSignalSema(worker->state);
    ExitDeleteThread();
}

inline void PadWorker::open() {
    state = -1;
    semaphore = pdistdCreateSema(0);
    pending = 0;
    int i;
    for (i = 0; i < 8; ++i)
        resetPadBuffer(&pads[i]);
    scePadInit(0);
    scePadSetWarningLevel(0);
    for (i = 0; i < 8; i += 4)
        scePadPortOpen(i >> 2, i & 3, padDmaBuffers[i]);
    pdistd::startThread(runPadWorker, this, 4, padWorkerStack, sizeof(padWorkerStack));
}

inline void PadWorker::read() {
    // Only slot zero on each physical port is polled.
    for (int i = 0; i < 8; i += 4) {
        unsigned char *data = pads[i].report.data;
        if (!scePadRead(i >> 2, i & 3, data)) {
            data[0] = 0xff;
            data[1] = 0;
            data[2] = 0xff;
            data[3] = 0xff;
        }
    }
}

void ControlRegistry::openPads() {
    portSignal.open();
}

void ControlRegistry::closePads() {
    portSignal.state = pdistdCreateSema(0);
    pdistdSignalSema(portSignal.semaphore);
    WaitSema(portSignal.state);
    DeleteSema(portSignal.state);
    DeleteSema(portSignal.semaphore);
    scePadEnd();
}

void ControlRegistry::readPads() {
    portSignal.read();
}

extern "C" void signalPortWorker() {
    if (!portSignal.pending) {
        portSignal.pending = 1;
        pdistdSignalSema(portSignal.semaphore);
    }
}

int readPadReport(int port, PadReport *report) {
    PadWorkerSlot *slot = &portSignal.pads[port];
    *report = slot->report;
    int type = 0;
    if (slot->connected) type = slot->report.data[1];
    return type;
}

void updatePadMotors(int port, unsigned char *motors) {
    int enabled = disableInterrupts();
    PadWorkerSlot *slot = &portSignal.pads[port];
    *(PadMotors *)slot->motors = *(PadMotors *)motors;
    if (enabled) ee_ei();
}

PadType *findPadType(unsigned char type) {
    PadType *p = const_cast<PadType *>(padTypes);
    while (p->id && type != p->id) ++p;
    return p;
}

PSPort::PSPort() {}

PSPort::~PSPort() {}

void PSPort::initialize(int port) {
    number = port;
    active = 1;
    index = 0;
    packet.state = 0;
}

void pollPad(PSPort *pad) {
    setPadState(pad, readPadReport(pad->number, &pad->packet.report));
}

extern "C" void setPadState(PSPort *pad, int state) {
    if (!state) {
        pad->index = 0;
        pad->packet.state = 0;
        return;
    }
    pad->index = 1;
    if (pad->packet.state != state) {
        pad->packet.state = state;
        pad->packet.mask = findPadType(state)->mask;
    }
    if (pad->active) updatePadMotors(pad->number, pad->motors);
    pad->stopMotors();
}

void PSPort::poll(Control *control) {
    control->portIndex = index;
    if (index == 0 || findPadType(packet.state)->id != packet.state) {
        control->mode = 0;
        control->current.buttons = 0;
        control->current.mask = 0;
        for (int i = 31; i >= 0; --i) control->pressure[i] = 0;
    } else if (index == 1) {
        control->mode = packet.mask & padKindMask;
        int *pressure = control->pressure;
        const unsigned char *analog = packet.report.data + 4;
        for (int i = 31; i >= 0; --i) *pressure++ = *analog++;
        unsigned buttons = ((packet.report.data[2] << 8) | packet.report.data[3]) ^ 0xffff;
        unsigned keys = 0;
        switch (packet.mask) {
        case padNegcon:
            if ((unsigned)control->pressure[1] >= 128) keys = 0x80;
            if ((unsigned)control->pressure[2] >= 128) keys |= 0x40;
            break;
        case padJoystick:
        case padAnalog:
        case padPressure: {
            int x = steeringCurve[(unsigned char)control->pressure[2]] - 128;
            if (x > 64) keys = 8;
            else if (x < -64) keys = 4;
            int y = steeringCurve[(unsigned char)control->pressure[3]] - 128;
            if (y > 64) keys |= 2;
            else if (y < -64) keys |= 1;
            break;
        }
        }
        if (buttons & 0x1000) keys |= 1;
        if (buttons & 0x4000) keys |= 2;
        if (buttons & 0x8000) keys |= 4;
        if (buttons & 0x2000) keys |= 8;
        if (buttons & 0x800) keys |= 0x10;
        if (buttons & 0x100) keys |= 0x20;
        if (buttons & 0x60) keys |= 0x40;
        if (buttons & 0x90) keys |= 0x80;
        control->current.banks[0] = buttons;
        control->current.buttons = keys;
    }
}

void PSPort::sample(Control *) {
}

void PSPort::setMotor(int motor, int value) {
    motors[motor] = value;
}

void PSPort::stopMotors() {
    unsigned char *p = motors + 2;
    for (int i = 2; i >= 0; --i)
        *p-- = 0;
}

int PSPort::status() {
    return 1;
}

extern "C" {

unsigned char *writePadPacket(PSPort *pad, unsigned char *dst) {
    memcpy(dst, &pad->packet, sizeof(PadPacket));
    return dst + sizeof(PadPacket);
}

const unsigned char *readPadPacket(PSPort *pad, const unsigned char *src) {
    memcpy(&pad->packet, src, sizeof(PadPacket));
    setPadState(pad, pad->packet.state);
    return src + sizeof(PadPacket);
}

}

void setCoreWordField52(unsigned int port, unsigned int active) {
    ((PSPort *)port)->active = active;
}

PadReport *coreOffsetFloatPtr5(float *port) {
    return &((PSPort *)port)->packet.report;
}

PadKind psPortPacketMask(unsigned int port) {
    return ((PSPort *)port)->packet.mask;
}
