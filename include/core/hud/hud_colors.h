#ifndef CORE_HUD_HUD_COLORS_H
#define CORE_HUD_HUD_COLORS_H

// The packed colors the readouts share: red in the low byte, then green, blue and alpha,
// with an alpha of 0x80 for opaque.
#define HUD_WHITE 0x80ffffff
#define HUD_LIGHT_GRAY 0x80d0d0d0
// The part of a gauge that is not filled.
#define HUD_DARK_GRAY 0x80202020
#define HUD_ORANGE 0x801880d0
#define HUD_AMBER 0x8014b8ff
#define HUD_GREEN 0x802bcc49
// Red shows what is behind or wrong, and light blue what is ahead.
#define HUD_RED 0x800000f0
#define HUD_LIGHT_BLUE 0x80ff8080
// An unlit lamp, and the shade a panel lays over the race.
#define HUD_SHADE 0x40000000

// The needle and the mark of a dial, and its ticks.
#define DIAL_NEEDLE_COLOR 0x80a0a088
#define DIAL_TICK_COLOR 0x80808068

#endif
