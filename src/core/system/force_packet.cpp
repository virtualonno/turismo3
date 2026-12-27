#include "core/system/wheel_rpc.h"

namespace wheel {

enum ForceCommand {
    forceCommandDownloadAndPlay = 1,
    forceCommandUpdateForce = 12,
    forceCommandPlay = 2,
    forceCommandPlayDisabled = 3,
    forceCommandCenterSpring = 4,
    forceCommandCenterSpringDisabled = 5,
    forceCommandSetCenterSpring = 14,
    forceCommandSend10 = 10,
    forceCommandSend13 = 13,
    forceCommandSend15 = 15,
    forceCommandConstant = 0xf0
};

enum ForceEffect {
    forceEffectConstant,
    forceEffectSpring,
    forceEffectDamper,
    forceEffectAutoCenter,
    forceEffectSawUp,
    forceEffectSawDown,
    forceEffectTrapezoid,
    forceEffectRectangle,
    forceEffectVariable,
    forceEffectRamp
};

// The high nibble selects the force slots. Each command consumes only
// its own parameters, even though the queue transports a whole report.
int queueForce(int port, const ForcePacket *packet);

int download(int port, ForcePacket *packet) {
    return queueForce(port, packet);
}

int downloadAndPlay(int port, ForcePacket *packet) {
    packet->commandByte |= forceCommandDownloadAndPlay;
    return queueForce(port, packet);
}

int updateForce(int port, ForcePacket *packet) {
    packet->commandByte |= forceCommandUpdateForce;
    return queueForce(port, packet);
}

int setCenterSpring(int port, int slots, int left, int right, int clip) {
    ForcePacket packet;
    packet.commandByte = slots | forceCommandSetCenterSpring;
    packet.data[0] = left;
    packet.data[1] = right;
    packet.data[2] = clip;
    return queueForce(port, &packet);
}

int play(int port, int slots, int enable) {
    ForcePacket packet;
    if (enable == 1) packet.commandByte = slots | forceCommandPlay;
    else packet.commandByte = slots | forceCommandPlayDisabled;
    return queueForce(port, &packet);
}

int centerSpring(int port, int slots, int enable) {
    ForcePacket packet;
    if (enable == 1) packet.commandByte = slots | forceCommandCenterSpring;
    else packet.commandByte = slots | forceCommandCenterSpringDisabled;
    return queueForce(port, &packet);
}

int sendCommand15(int port, int value) {
    ForcePacket packet;
    packet.commandByte = forceCommandSend15;
    packet.effect = value;
    return queueForce(port, &packet);
}

int sendCommand13(int port, int value) {
    ForcePacket packet;
    packet.commandByte = forceCommandSend13;
    packet.effect = value;
    return queueForce(port, &packet);
}

int sendCommand10(int port, int value) {
    ForcePacket packet;
    packet.commandByte = forceCommandSend10;
    packet.effect = value;
    return queueForce(port, &packet);
}

ForcePacket *ForcePacket::constant(int a, int b, int c, int d) {
    data[0] = a;
    data[1] = b;
    data[2] = c;
    data[3] = d;
    commandByte = forceCommandConstant;
    effect = 0;
    return this;
}

ForcePacket *ForcePacket::spring(int command, int left, int right, int k1, int k2, int slope1, int slope2, int clip) {
    effect = forceEffectSpring;
    commandByte = command;
    data[0] = left;
    data[1] = right;
    data[2] = (k2 << 4) | k1;
    data[3] = (slope2 << 4) | slope1;
    data[4] = clip;
    return this;
}

ForcePacket *ForcePacket::damper(int command, int k1, int k2, int slope1, int slope2) {
    commandByte = command;
    effect = forceEffectDamper;
    data[0] = k1;
    data[1] = slope1;
    data[2] = k2;
    data[3] = slope2;
    return this;
}

ForcePacket *ForcePacket::autoCenter(int command, int left, int right, int clip) {
    commandByte = command;
    effect = forceEffectAutoCenter;
    data[0] = left;
    data[1] = right;
    data[2] = clip;
    return this;
}

ForcePacket *ForcePacket::sawUp(int command, int period, int high, int low, int rise, int fall) {
    commandByte = command;
    effect = forceEffectSawUp;
    data[0] = high;
    data[1] = low;
    data[2] = period;
    data[3] = 0;
    data[4] = (rise << 4) | fall;
    return this;
}

ForcePacket *ForcePacket::sawDown(int command, int period, int high, int low, int rise, int fall) {
    commandByte = command;
    effect = forceEffectSawDown;
    data[0] = high;
    data[1] = low;
    data[2] = period;
    data[3] = 0;
    data[4] = (rise << 4) | fall;
    return this;
}

ForcePacket *ForcePacket::trapezoid(int command, int high, int low, int holdHigh, int holdLow, int rise, int fall) {
    commandByte = command;
    effect = forceEffectTrapezoid;
    data[0] = high;
    data[1] = low;
    data[2] = holdHigh;
    data[3] = holdLow;
    data[4] = (rise << 4) | fall;
    return this;
}

ForcePacket *ForcePacket::rectangle(int command, int high, int low, int holdHigh, int holdLow, int phase) {
    commandByte = command;
    effect = forceEffectRectangle;
    data[0] = high;
    data[1] = low;
    data[2] = holdHigh;
    data[3] = holdLow;
    data[4] = phase;
    return this;
}

ForcePacket *ForcePacket::variable(int command, int level1, int level2, int slope1, int slope2, int time1, int time2, int dir1, int dir2) {
    commandByte = command;
    effect = forceEffectVariable;
    data[0] = level1;
    data[1] = level2;
    data[2] = (slope1 << 4) | time1;
    data[3] = (slope2 << 4) | time2;
    data[4] = (dir2 << 4) | dir1;
    return this;
}

ForcePacket *ForcePacket::ramp(int command, int start, int end, int slope, int time, int direction) {
    commandByte = command;
    effect = forceEffectRamp;
    data[0] = start;
    data[1] = end;
    data[2] = direction;
    data[3] = (slope << 4) | time;
    return this;
}

} // namespace wheel
