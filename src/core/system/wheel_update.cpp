#include "core/system/control_ports.h"
#include "core/system/wheel_rpc.h"
#include "core/hud/race_message_clear.h"
#include "core/menu/records_menu_arg.h"
#include "core/race/car_physics.h"
#include "gt3/edition.h"
#include "gt3/edition_manifest.h"
#include <stdlib.h>
#include <string.h>
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"

void clearPair0c(int *p);

static inline int clampAxis(int value, int limit) {
    return value < 0 ? 0 : (value > limit ? limit : value);
}

void applyWheelSettings(WheelSettings *settings, int player, int mode, wheel::InputReport *report) {
    unsigned base = (unsigned)settings;
    if (!getWheelCalibrationEnabled(base, player, mode)) return;
    int low = getWheelSteerMin(base, player, mode);
    int range = getWheelSteerMax(base, player, mode) - low;
    int value = report->axes[0];
    int delta = getWheelSteerCenter(base, player, mode) - 512;
    value = (value - delta - low) * 1024 / range;
    report->axes[0] = clampAxis(value, 1023);
    low = getWheelThrottleMin(base, player, mode);
    range = getWheelThrottleMax(base, player, mode) - low;
    value = report->pedals[0];
    value = (value - low) * 256 / range;
    report->pedals[0] = clampAxis(value, 255);
    low = getWheelBrakeMin(base, player, mode);
    range = getWheelBrakeMax(base, player, mode) - low;
    value = report->pedals[1];
    value = (value - low) * 256 / range;
    report->pedals[1] = clampAxis(value, 255);
}

extern "C" int packWheelButtons(const unsigned char *buttons) {
    int bits = 0;
    if (buttons[0]) bits |= 1;
    if (buttons[2]) bits |= 2;
    if (buttons[4]) bits |= 4;
    if (buttons[1]) bits |= 8;
    if (buttons[3]) bits |= 16;
    if (buttons[5]) bits |= 32;
    return bits;
}

enum { wheelButtonCount = GT3_WHEEL_BUTTON_COUNT, hatShift = GT3_WHEEL_HAT_SHIFT };
extern __attribute__((aligned(8))) const unsigned wheelButtonMasks[wheelButtonCount] = {
    0x800 << hatShift, 0x1000 << hatShift, 0x2000 << hatShift, 0x400 << hatShift,
    8, 1, 0x10, 2, 0x8000 << hatShift, 0x4000 << hatShift,
#if GT3_REVISED_CONTROLLER_AXES
    0x20, 4,
#endif
};

unsigned mapWheelButtons(const unsigned char *buttons, const int *hat) {
    unsigned mask = 0;
    for (int i = 0; i < wheelButtonCount; ++i)
        if (buttons[i]) mask |= wheelButtonMasks[i];
    switch (*hat) {
    case 0: mask |= 0x40 << hatShift; break;
    case 1: mask |= 0x240 << hatShift; break;
    case 2: mask |= 0x200 << hatShift; break;
    case 3: mask |= 0x280 << hatShift; break;
    case 4: mask |= 0x80 << hatShift; break;
    case 5: mask |= 0x180 << hatShift; break;
    case 6: mask |= 0x100 << hatShift; break;
    case 7: mask |= 0x140 << hatShift; break;
    }
    return mask;
}

int wheelDirection(const int *, int current, int last) {
    int result = 0;
    int speed = (current - last) * raceFramesPerSecond;
    if (last >= 465 && current < 465 && speed <= -421) result |= 4;
    if (current < 320) result |= 4;
    if (last < 560 && current >= 560 && speed > 420) result |= 8;
    if (current >= 705) result |= 8;
    return result;
}

unsigned mapDrivingForceButtons(const unsigned char *buttons, const int *hat) {
    unsigned mask = 0;
    if (buttons[1]) mask |= 1;
#if GT3_REVISED_CONTROLLER_AXES
    if (buttons[3]) mask |= 0x8000;
    if (buttons[0]) mask |= 8;
    if (buttons[2]) mask |= 0x4000;
    if (buttons[4]) mask |= 4;
    if (buttons[5]) mask |= 0x20;
    if (buttons[6]) mask |= 0x400;
    if (buttons[7]) mask |= 0x2000;
    if (buttons[8]) mask |= 0x800;
    if (buttons[9]) mask |= 0x1000;
#else
    if (buttons[3]) mask |= 2;
    if (buttons[0]) mask |= 8;
    if (buttons[2]) mask |= 0x10;
    if (buttons[4]) mask |= 0x200;
    if (buttons[5]) mask |= 0x100;
    if (buttons[6]) mask |= 0x4000;
    if (buttons[7]) mask |= 0x20000;
    if (buttons[8]) mask |= 0x8000;
    if (buttons[9]) mask |= 0x10000;
#endif
    switch (*hat) {
    case 0: mask |= 0x40 << hatShift; break;
    case 1: mask |= 0x240 << hatShift; break;
    case 2: mask |= 0x200 << hatShift; break;
    case 3: mask |= 0x280 << hatShift; break;
    case 4: mask |= 0x80 << hatShift; break;
    case 5: mask |= 0x180 << hatShift; break;
    case 6: mask |= 0x100 << hatShift; break;
    case 7: mask |= 0x140 << hatShift; break;
    }
    return mask;
}

int wideWheelDirection(int current, int last) {
    int result = 0;
    int speed = (current - last) * raceFramesPerSecond;
    if (last >= 417 && current < 417 && speed <= -901) result |= 4;
    if (current < 288) result |= 4;
    if (last < 608 && current >= 608 && speed > 900) result |= 8;
    if (current >= 737) result |= 8;
    return result;
}

extern "C" {

void initializeWheel(USBSteeringPort *wheel, int number) {
    wheel->index = 0;
    wheel->number = number;
    resetWheelState(wheel);
    clearPair0c(&wheel->index);
    wheel->count = 4;
}

void connectWheel(USBSteeringPort *wheel, int vendor, unsigned short product) {
    wheel->packet.connected = 1;
    wheel->packet.vendor = vendor;
    if (product == 0xc295) product = 0xc293;
    wheel->packet.product = product;
}

void disconnectWheel(USBSteeringPort *wheel) {
    wheel->packet.connected = 0;
    clearPair0c(&wheel->index);
}

void resetWheelState(USBSteeringPort *wheel) {
    wheel->packet.axes[0] = wheel->packet.axes[1] = wheel->packet.axes[2] = 0;
    wheel->packet.axes[3] = wheel->packet.axes[4] = wheel->packet.axes[5] = 0;
    wheel->previousSteering = 0;
    int i;
    for (i = 0; i < 2; i++)
        wheel->packet.pedals[i] = 0;
    for (i = 0; i < 1; i++)
        wheel->packet.hat[i] = 0;
    for (i = 0; i < 16; i++)
        wheel->packet.buttons[i] = 0;
    wheel->packet.vendor = 0;
    wheel->packet.product = 0;
    wheel->reportStatus = 0;
}

}

void clearPair0c(int *p) {
    p[3] = 0;
    p[4] = 0;
}

void USBSteeringPort::calibrate(const wheel::InputReport *report) {
    wheel::ForcePacket force;
    wheel::ForcePacket *command = &force;
    int strength = 0;
    int position = report->axes[0] >> 2;
    switch (calibrationStep) {
    case 0:
        strength = position;
        if (abs(position - 127) < 32) {
            calibrationFrames = 0;
            calibrationStep = 1;
        }
        break;
    case 1:
        strength = 0;
        if (calibrationFrames++ > 10) {
            calibrationFrames = 0;
            calibrationStep = 2;
        }
        limits[0] = report->axes[0];
        break;
    case 2:
        strength = position;
        if (abs(position - 127) < 32) calibrationStep = 3;
        break;
    case 3: // no slot
        strength = 255;
        if (calibrationFrames++ > 10) {
            calibrationFrames = 0;
            calibrationStep = 4;
        }
        limits[1] = report->axes[0];
        break;
    case 4:
        strength = position;
        if (abs(position - 127) < 32) {
            calibrationStep = 0;
            calibrated = 1;
        }
        break;
    }
    wheel::downloadAndPlay(number, command->constant(strength, strength, strength, strength));
}

void USBSteeringPort::update() {
    wheel::InputReport report;
    wheel::DeviceInfo device;
    switch (wheel::readInput(number, &report)) {
    case 5: break; // RPC busy
    case 3: // no slot
        if (index == 1) {
            index = 0;
            disconnectWheel(this);
        }
        break;
    case 0:
    {
        if (!index) {
            wheel::readDeviceInfo(number, &device);
            if (device.vendor == 0x06f8) calibrated = 1;
            else if (device.vendor == 0x046d && !calibrated) {
                calibrate(&report);
                return;
            }
            connectWheel(this, device.vendor, device.product);
        }
        index = 1;
        // Its constructor and destructor run even when no remapping is needed.
        Control input;
        if (Control::enabled && packet.product == 0xc293) {
            unsigned char *status = (unsigned char *)gt2k_game::getGameStatus();
            applyWheelSettings((WheelSettings *)(status + 0x30570), number != 0, 2, &report);
        }
        previousSteering = packet.axes[0];
        packet.axes[0] = report.axes[0];
        packet.axes[1] = report.axes[1];
        packet.axes[2] = report.axes[2];
        packet.axes[3] = report.axes[3];
        packet.axes[4] = report.axes[4];
        packet.axes[5] = report.axes[5];
        int i;
        for (i = 0; i < 2; ++i) packet.pedals[i] = report.pedals[i];
        for (i = 0; i < 1; ++i) packet.hat[i] = report.hat[i];
        for (i = 0; i < 16; ++i) packet.buttons[i] = report.buttons[i];
        reportStatus = report.status;
        if (count > 0) {
            wheel::ForcePacket force;
            wheel::downloadAndPlay(number, force.constant(values[0], values[1], values[2], values[3]));
            stopMotors();
        }
    }
        break;
    }
}

void USBSteeringPort::poll(Control *control) {
    control->portIndex = index;
    if (index == 0) {
        control->mode = 0;
        control->current.buttons = 0;
        for (int i = 31; i >= 0; --i) control->pressure[i] = 0;
    } else if (index == 1) {
        control->mode = 0xe0;
        unsigned buttons = 0;
        int keys = 0;
        if (packet.vendor == 0x046d && (packet.product == 0xc293 || packet.product == 0xc294)) {
            if (packet.product == 0xc293) {
                control->mode = 0x20;
                buttons = packWheelButtons(packet.buttons);
            } else {
                control->mode = 0x60;
                buttons = mapWheelButtons(packet.buttons, packet.hat);
            }
            keys = wheelDirection(packet.hat, packet.axes[0], previousSteering);
        } else if (packet.vendor == 0x06f8 && packet.product == 4) {
            control->mode = 0x40;
            buttons = mapDrivingForceButtons(packet.buttons, packet.hat);
            keys = wideWheelDirection(packet.axes[0], previousSteering);
        }
        if (Control::enabled) {
            if (packet.pedals[0] < 64) keys |= 0x40;
            if (packet.pedals[1] < 64) keys |= 0x80;
        }
#if GT3_REVISED_CONTROLLER_AXES
        if (buttons & 0x41) keys |= 1;
        if (buttons & 0x88) keys |= 2;
        if (buttons & 0x100) keys |= 4;
        if (buttons & 0x200) keys |= 8;
        if (buttons & 0x4000) keys |= 0x10;
        if (buttons & 0x8000) keys |= 0x20;
        if (buttons & 0x2800) keys |= 0x40;
        if (buttons & 0x1400) keys |= 0x80;
        if (packet.product == 0xc293) {
            if (buttons & 4) keys |= 0x10;
            if (buttons & 2) keys |= 0x20;
            if (buttons & 0x20) keys |= 0x40;
            if (buttons & 0x10) keys |= 0x80;
        }
#else
        if (buttons & 0x601) keys |= 1;
        if (buttons & 0x908) keys |= 2;
        if (buttons & 0x1000) keys |= 4;
        if (buttons & 0x2000) keys |= 8;
        if (buttons & 0x40004) keys |= 0x10;
        if (buttons & 0x80002) keys |= 0x20;
        if (buttons & 0x28020) keys |= 0x40;
        if (buttons & 0x14010) keys |= 0x80;
#endif
        control->current.banks[0] = buttons;
        control->current.buttons = keys;
        control->pressure[0] = packet.axes[0];
        control->pressure[1] = packet.pedals[0];
        control->pressure[2] = packet.pedals[1];
    }
}

void USBSteeringPort::sample(Control *) {
}

// Channel 2 sets one of the wheel's output values; the other channels do nothing here.
void USBSteeringPort::setMotor(int channel, int strength) {
    if (channel == 2)
        values[2] = strength;
}

void USBSteeringPort::stopMotors() {
    for (int i = 0; i < count; ++i)
        values[i] = 127;
}

int USBSteeringPort::status() {
    return 1;
}

extern "C" {

unsigned char *writeWheelPacket(USBSteeringPort *wheel, unsigned char *dst) {
    memcpy(dst, &wheel->packet, sizeof(WheelPacket));
    return dst + sizeof(WheelPacket);
}

const unsigned char *readWheelPacket(USBSteeringPort *wheel, const unsigned char *src) {
    memcpy(&wheel->packet, src, sizeof(WheelPacket));
    wheel->index = wheel->packet.connected != 0;
    return src + sizeof(WheelPacket);
}

}

int usbSteeringReportStatus(unsigned int port) {
    return ((USBSteeringPort *)port)->reportStatus;
}

extern "C" unsigned char *coreOffsetAddr72(void *port) {
    return ((USBSteeringPort *)port)->packet.buttons;
}

int *usbSteeringHatPtr(unsigned int port) {
    return ((USBSteeringPort *)port)->packet.hat;
}

int *usbSteeringPedalsPtr(unsigned int port) {
    return ((USBSteeringPort *)port)->packet.pedals;
}

int usbSteeringAxis5(unsigned int port) {
    return ((USBSteeringPort *)port)->packet.axes[5];
}

int usbSteeringAxis4(unsigned int port) {
    return ((USBSteeringPort *)port)->packet.axes[4];
}

int usbSteeringAxis3(unsigned int port) {
    return ((USBSteeringPort *)port)->packet.axes[3];
}

int usbSteeringAxis2(unsigned int port) {
    return ((USBSteeringPort *)port)->packet.axes[2];
}

int usbSteeringAxis1(unsigned int port) {
    return ((USBSteeringPort *)port)->packet.axes[1];
}

int usbSteeringAxis0(unsigned int port) {
    return ((USBSteeringPort *)port)->packet.axes[0];
}
