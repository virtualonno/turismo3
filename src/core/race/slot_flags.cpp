#include "core/race/slot_flags.h"

void SlotFlags::reset() {
    enabled[0] = 0;
    enabled[1] = 0;
    enabled[2] = 0;
    enabled[3] = 0;
    slot0 = -1;
    slot1 = -1;
    slot2 = -1;
    slot3 = -1;
}

void SlotFlags::clearFlags() {
    enabled[0] = 0;
    enabled[1] = 0;
    enabled[2] = 0;
    enabled[3] = 0;
}

void SlotFlags::setSlot0(int a, int b) {
    enabled[0] = 1;
    slot0 = a;
    slot1 = b;
}

void SlotFlags::setSlot1(int v) {
    enabled[1] = 1;
    slot1 = v;
}

void SlotFlags::setSlot2(int v) {
    enabled[2] = 1;
    slot2 = v;
}

void SlotFlags::setSlot3(int v) {
    enabled[3] = 1;
    slot3 = v;
}
