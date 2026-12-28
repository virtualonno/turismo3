#ifndef CORE_SYSTEM_CONTROL_PORTS_H
#define CORE_SYSTEM_CONTROL_PORTS_H

#include "core/system/control.h"
#include "gt3/edition.h"

// The low five bits number the kind of pad; higher bits describe its extras.
enum PadKind {
    padNone = 0,
    padNegcon = 2,
    padDigital = 4,
    padJoystick = 5,
    padAnalog = 7,
    padPressure = 8,
    padKindMask = 31
};

struct PadType {
    unsigned char id;
    unsigned char reserved[3];
    PadKind mask;
};
PadType *findPadType(unsigned char type);

struct PadReport {
    unsigned char data[32];
};

struct PadPacket {
    unsigned char state;
    unsigned char reserved[3];
    PadKind mask;
    PadReport report;
};

struct PSPort : PortBase {
    signed char number;
    unsigned char reserved[3];
    PadPacket packet;
    int active;
    unsigned char motors[3];

    PSPort();
    virtual ~PSPort();
    virtual void poll(Control *);
    virtual void sample(Control *) __asm__("coreEmptyHookEleven");
    virtual void setMotor(int, int) __asm__("psPortSetMotor__FUiUiUi");
    virtual void stopMotors() __asm__("clearThreeFlags__FPUc");
    virtual int status() __asm__("psPortStatusReady__Fv");
    void initialize(int);
};

struct WheelPacket {
    int connected;
    int axes[6];
    int pedals[2];
    int hat[1];
    unsigned char buttons[16];
    unsigned short vendor, product;
};

namespace wheel { struct InputReport; }
struct WheelSettings;
int getWheelCalibrationEnabled(unsigned, unsigned, unsigned);
int getWheelSteerMin(unsigned, unsigned, unsigned);
int getWheelSteerMax(unsigned, unsigned, unsigned);
int getWheelSteerCenter(unsigned, unsigned, unsigned);
int getWheelThrottleMin(unsigned, unsigned, unsigned);
int getWheelThrottleMax(unsigned, unsigned, unsigned);
int getWheelBrakeMin(unsigned, unsigned, unsigned);
int getWheelBrakeMax(unsigned, unsigned, unsigned);
void applyWheelSettings(WheelSettings *, int player, int mode, wheel::InputReport *);

struct USBSteeringPort : PortBase {
    int number;
    int calibrated, calibrationStep, limits[2], calibrationFrames;
    WheelPacket packet;
    int reportStatus, previousSteering;
    signed char count;
    unsigned char values[4];
    unsigned char stateTail[11];

    void calibrate(const wheel::InputReport *report);
    void update();

    virtual void poll(Control *);
    virtual void sample(Control *) __asm__("usbSteeringSampleHook");
    virtual void setMotor(int, int);
    virtual void stopMotors();
    virtual int status() __asm__("usbSteeringStatusReady__Fv");
};

struct SteeringPSPort : PortBase {
    PSPort *pad;
    USBSteeringPort *wheel;

    SteeringPSPort();
    void initialize(PSPort *p, USBSteeringPort *w);
    void update();
    virtual void poll(Control *) __asm__("pollSteeringPort");
    virtual void sample(Control *) __asm__("steeringPsPortSampleHook");
    virtual void setMotor(int, int) __asm__("setSteeringMotor__FP14SteeringPSPortii");
    virtual void stopMotors() __asm__("stopSteeringMotors__FP14SteeringPSPort");
    virtual int status() __asm__("steeringPsPortReady__Fv");
};

struct IEEE1394Port : PortBase {
    int number;
    PSPort pad;
    USBSteeringPort wheel;
    SteeringPSPort local;
    SteeringPSPort *source;

    virtual void poll(Control *) __asm__("portWorkerHook");
    virtual void sample(Control *) __asm__("pollLinkedPort");
    virtual void setMotor(int, int) __asm__("setLinkedMotor");
    virtual void stopMotors() __asm__("stopLinkedMotors");
    virtual int status() __asm__("linkedPortActive");
};

void pollPad(PSPort *pad);
extern "C" void signalPortWorker();
int wheelDirection(const int *hat, int current, int last);
int wideWheelDirection(int current, int last);
unsigned mapWheelButtons(const unsigned char *buttons, const int *hat);
unsigned mapDrivingForceButtons(const unsigned char *buttons, const int *hat);

extern "C" {
void resetWheelState(USBSteeringPort *wheel);
void connectWheel(USBSteeringPort *wheel, int vendor, unsigned short product);
void disconnectWheel(USBSteeringPort *wheel);
int packWheelButtons(const unsigned char *buttons);
void initializeWheel(USBSteeringPort *wheel, int number);
void initializeLinkedPort(IEEE1394Port *port, int index, SteeringPSPort *source);
int sendLinkedPort(IEEE1394Port *port);
void receiveLinkedPort(IEEE1394Port *port);
void setPadState(PSPort *port, int state);
unsigned char *writeSteeringPair(SteeringPSPort *port, unsigned char *dst);
const unsigned char *readSteeringPair(SteeringPSPort *port, const unsigned char *src);
}

#endif
