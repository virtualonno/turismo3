#include "ps2_hw.h"
#include "gt3/edition.h"
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_display.h"
#include <eeregs.h>
#include <libgraph.h>

extern "C" {
void updateDisplayRegisters(DisplayState *state);
void setDisplayCrt(short reset, short interlace, short mode, short frame);
void pglSetCrt(int interlace, int mode, int frame);
void pglApplyCrt();

void pglChangeCrt(int interlace, int mode, int frame) {
    DisplayState &display = pglDisplay;
    if (display.interlace != interlace || display.mode != mode || display.frame != frame) {
        pglSetCrt(interlace, mode, frame);
        updateDisplayRegisters(&display);
        pglApplyCrt();
    }
}

void pglSetCrt(int interlace, int mode, int frame) {
    pglDisplay.interlace = interlace;
    pglDisplay.mode = mode;
    pglDisplay.frame = frame;
    if (interlace == SCE_GS_INTERLACE) {
        if (frame == SCE_GS_FRAME)
            pglDisplay.syncMode = 3;
        else
            pglDisplay.syncMode = 1;
    } else
        pglDisplay.syncMode = 2;
}

void pglApplyCrt() {
    setDisplayCrt(5, pglDisplay.interlace, pglDisplay.mode, pglDisplay.frame);
}

void pglDisplayEnable(int enable) {
    switch ((unsigned char)enable) {
    case 1:
        *(volatile unsigned long *)GS_PMODE = pglDisplay.pmode | 2;
        break;
    case 0:
        *(volatile unsigned long *)GS_PMODE = pglDisplay.pmode & ~2;
        break;
    }
}

void updateDisplayRegisters(DisplayState *state) {
    int maxHeight = state->mode == SCE_GS_NTSC ? 448 : 512;
    int dy = state->mode == SCE_GS_NTSC ? 25 : 36;
    int x = state->offsetX, y = state->offsetY;
    int w = state->width, dh = state->height;
    int magh = (state->screenWidth + 2559) / state->screenWidth;
    int magv = maxHeight / state->screenHeight;
    if (state->interlace == SCE_GS_INTERLACE) {
        dy <<= 1;
        dh <<= 1;
    }
    if (!state->frame)
        dh >>= 1;
    int dx = 652 + x * magh;
    int dw = magh * w;
    int totalH = magv * dh;
    pglDisplay.display = ((unsigned long)(dx & 0xffff) |
                          ((unsigned long)((dy + y) & 0xfff) << 12) |
                          ((unsigned long)(magh - 1) << 23) |
                          ((unsigned long)(magv - 1) << 27) |
                          ((unsigned long)(dw - 1) << 32) |
                          ((unsigned long)(totalH - 1) << 44));
    pglDisplay.pmode = 0x66;
    pglDisplay.background = 0;
}

void pglDisplayRect(int x, int y, int width, int height) {
    pglDisplay.x = x;
    pglDisplay.y = y;
    pglDisplay.width = width;
    pglDisplay.height = height;
    updateDisplayRegisters(&pglDisplay);
}

void pglDisplayOffset(int x, int y) {
    pglDisplay.screenWidth = x;
    pglDisplay.screenHeight = y;
    updateDisplayRegisters(&pglDisplay);
}

#if GT3_SCREEN_POSITION_ADJUST
void pglDisplayPosition(int x, int y) {
    pglDisplay.offsetX = x;
    pglDisplay.offsetY = y;
    updateDisplayRegisters(&pglDisplay);
}
#endif

void pglDisplayBuffer(int base, int format, int width, int height) {
    unsigned long frameBuffer = ((unsigned long)((unsigned int)base >> 11) |
                                 ((unsigned long)((width >> 6) & 0x3f) << 9) |
                                 ((unsigned long)(format & 0xf) << 15) |
                                 ((unsigned long)(pglDisplay.x & 0x7ff) << 32) |
                                 ((unsigned long)(pglDisplay.y & 0x7ff) << 43));
    pglDisplay.frameBuffer = frameBuffer;
    *(volatile unsigned long *)GS_PMODE = pglDisplay.pmode;
    *(volatile unsigned long *)GS_SMODE2 = pglDisplay.syncMode;
    *(volatile unsigned long *)GS_DISPFB2 = pglDisplay.frameBuffer;
    *(volatile unsigned long *)GS_DISPLAY2 = pglDisplay.display;
    *(volatile unsigned long *)GS_BGCOLOR = pglDisplay.background;
    EE_SYNC_L();
}
}
