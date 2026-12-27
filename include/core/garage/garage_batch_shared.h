#ifndef GT3_CORE_GARAGE_BATCH_SHARED_H
#define GT3_CORE_GARAGE_BATCH_SHARED_H

struct CameraSlotInfo {
    unsigned char pad[2];
    signed char mode;
};

struct PalGarageStatus {
    int options[25];
    int displayX;
    int displayY;
    void reset() __asm__("reset__16GarageStatusCopy");
};

struct StatusCodes {
    short first, second, third;
};

#if GT3_SCREEN_POSITION_ADJUST
void applyPalDisplayPosition(void *) __asm__("applyPalDisplayPosition__Fv");
#endif

#endif
