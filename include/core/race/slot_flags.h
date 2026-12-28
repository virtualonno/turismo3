#ifndef CORE_RACE_SLOT_FLAGS_H
#define CORE_RACE_SLOT_FLAGS_H

struct SlotFlags {
    unsigned char enabled[4];
    int primarySlot;
    int secondarySlot;
    int tertiarySlot;
    int quaternarySlot;

    void reset();
    void clearFlags();
    void setSlot0(int a, int b);
    void setSlot1(int v);
    void setSlot2(int v);
    void setSlot3(int v);
};

#endif
