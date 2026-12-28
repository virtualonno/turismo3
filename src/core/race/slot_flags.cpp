#include "core/race/slot_flags.h"

void SlotFlags::reset() {
    enabled[0] = 0;
    enabled[1] = 0;
    enabled[2] = 0;
    enabled[3] = 0;
    primarySlot = -1;
    secondarySlot = -1;
    tertiarySlot = -1;
    quaternarySlot = -1;
}

void SlotFlags::clearFlags() {
    enabled[0] = 0;
    enabled[1] = 0;
    enabled[2] = 0;
    enabled[3] = 0;
}

void SlotFlags::setSlot0(int a, int b) {
    enabled[0] = 1;
    primarySlot = a;
    secondarySlot = b;
}

void SlotFlags::setSlot1(int v) {
    enabled[1] = 1;
    secondarySlot = v;
}

void SlotFlags::setSlot2(int v) {
    enabled[2] = 1;
    tertiarySlot = v;
}

void SlotFlags::setSlot3(int v) {
    enabled[3] = 1;
    quaternarySlot = v;
}
