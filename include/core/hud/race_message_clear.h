#ifndef GT3_CORE_HUD_RACE_MESSAGE_CLEAR_H
#define GT3_CORE_HUD_RACE_MESSAGE_CLEAR_H

#ifndef CORE_HUD_RACE_INSTRUMENTS_H
// Mirrors value_displays.h's inline RaceMessageDisplay::clear() empty string
// literal emission into .sdata (8-byte aligned) with zero .text/.rodata/.data/.sbss
// overhead in translation units that included the display headers in retail.
struct RaceMessageClearStub {
    void show(const char *, float, float);
    void clear() { show("", -1.0f, 0.0f); }
};
#endif

#endif
