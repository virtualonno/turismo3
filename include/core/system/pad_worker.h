#ifndef CORE_SYSTEM_PAD_WORKER_H
#define CORE_SYSTEM_PAD_WORKER_H

#include "core/system/control_ports.h"

struct PadActuators {
    signed char values[7];
};

// Progress of one pad negotiation: the request is sent, awaited and settled.
enum PadStep {
    padStepDone,
    padStepWaiting,
    padStepRequest,
    padStepQuery
};

struct PadWorkerSlot {
    PadReport report;
    PadReport workerReport;
    unsigned char motors[3];
    unsigned char alignment[6];
    PadActuators actuators, sentActuators;
    unsigned char connected;
    unsigned char modeStep, pressureStep, motorStep;
    unsigned char motorCount, tail;

    int pressureActive() {
        return workerReport.data[0] == 0 && workerReport.data[1] == 0x79;
    }
    int requestMode(int index);
    int awaitRequest(int index, unsigned char &step);
    int queryPressure(int index);
    void updateActuators();
    void stepMotors(int index);
    void negotiate(int index);
};

struct PadWorker {
    int state, semaphore, pending;
    PadWorkerSlot pads[8];

    void open();
    void read();
    void poll();
    int wait();
};

extern PadWorker portSignal;
extern "C" void resetPadBuffer(PadWorkerSlot *slot);

#endif
