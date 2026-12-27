#ifndef GT3_CORE_REWARDS_PRIZE_SPINNER_H
#define GT3_CORE_REWARDS_PRIZE_SPINNER_H

namespace gt2k_menu {

// The slot a whole position falls in: its argument, unchanged.
int prizeSlotAt(int position);

// Picks the prize: runs through the slots at a constant rate, then slows to rest on the target.
// Positions, distances and speeds are in slots and slots per frame.
struct PrizeSpinner {
    enum State { Stopped, Spinning, Stopping };

    float remaining;
    float position;
    float speed;
    float acceleration;
    int slotCount;
    int targetSlot;
    signed char state;

    PrizeSpinner(char count, char target);
    void startSpin();
    void startStop();
    void step();

    bool stopped() const { return state == Stopped; }
    int slot() const { return prizeSlotAt((int)position); }
};

} // namespace gt2k_menu

#endif
