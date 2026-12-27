#ifndef CORE_SYSTEM_WHEEL_RPC_H
#define CORE_SYSTEM_WHEEL_RPC_H
#include "core/system/wheel_driver.h"

namespace wheel {

struct __attribute__((packed)) Report {
    unsigned long long bytes;
};

struct __attribute__((packed)) Request {
    int port;
    unsigned int function;
    unsigned int reserved[2];
    Report report;
    unsigned int padding[2];
};

struct Reply {
    int status;
    int reserved;
    unsigned char data[120];
};

struct ForcePacket {
    unsigned char commandByte;
    unsigned char effect;
    unsigned char data[5];
    unsigned char padding;

    ForcePacket *constant(int a, int b, int c, int d);
    ForcePacket *spring(int command, int left, int right, int k1, int k2, int s1, int s2, int clip);
    ForcePacket *damper(int command, int k1, int k2, int s1, int s2);
    ForcePacket *autoCenter(int command, int left, int right, int clip);
    ForcePacket *sawUp(int command, int period, int high, int low, int rise, int fall);
    ForcePacket *sawDown(int command, int period, int high, int low, int rise, int fall);
    ForcePacket *trapezoid(int command, int high, int low, int holdHigh, int holdLow, int rise, int fall);
    ForcePacket *rectangle(int command, int high, int low, int holdHigh, int holdLow, int phase);
    ForcePacket *variable(int command, int level1, int level2, int slope1, int slope2, int time1, int time2, int dir1, int dir2);
    ForcePacket *ramp(int command, int start, int end, int slope, int time, int direction);
};

struct InputReport {
    int axes[6];
    int pedals[2];
    int hat[1];
    unsigned char buttons[16];
    int status;
};

struct DeviceInfo {
    unsigned short vendor, product;
    unsigned char descriptor[108];
};

int readInput(int port, InputReport *out);
int readDeviceInfo(int port, DeviceInfo *out);
int downloadAndPlay(int port, ForcePacket *packet);

struct WheelRpc : DriverClient {
    pdistd::SlotPool *pool;
    Request *request;
    Reply *reply;

    unsigned char *query(int port, int *status, unsigned int function);
    void sendReport(int port, const Report *report, int *status);
};

struct PendingForce { int slot; Report report; };
struct Controller {
    WheelRpc rpc;
    PendingForce pending[4];
    int pendingCount, status[4];
    InputReport reports[4];
    DeviceInfo info[4];
    int connected[4];
    int mutex, initialized;
    int results[4];
};

} // namespace wheel
#endif
