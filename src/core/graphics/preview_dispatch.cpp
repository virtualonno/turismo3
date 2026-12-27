#include "core/graphics/vram.h"
#include "core/graphics/pgl_display.h"
#include "core/graphics/pgl.h"
#include "core/menu/page_manager.h"
#include "core/system/video_mode.h"
#include "gt3/compiler.h"

__asm__(".section .data\n"
        ".balign 16\n"
        ".globl gGraphicsMemory\n"
        ".globl raceStartupFlags\n"
        ".globl gVramPool\n"
        "gGraphicsMemory:\n"
        ".space 0x1c\n"
        "raceStartupFlags:\n"
        ".space 0x04\n"
        "gVramPool:\n"
        ".space 2904\n"
        ".previous\n");

extern "C" void pglChangeCrt(int interlace, int mode, int frame);

void startDisplay(GraphicsMemory *display, int interlace, int mode, int frame) {
    display->origin.interlace = interlace;
    display->origin.mode = mode;
    display->origin.frame = frame;
    setPageMode(1);
    pglChangeCrt(interlace, mode, frame);
    pglDisplayEnable(0);
    Surface &front = display->color.front(), &back = display->color.back();
    front.displayEnabled = 0;
    back.displayEnabled = 0;
}

extern "C" {

void setDisplayOrigin(DisplayOrigin *origin, int x, int y) {
    origin->x = x;
    origin->y = y;
    pglDisplayOffset(x, y);
}

}

void GraphicsMemory::setupBuffers() {
    const int height = VideoHeight;
    const int width = 640;
    const int fieldSize = width * (height / 2);
    pool.initialize();
    enabled = 1;
    field = 0;
    fieldOffset = 0.5f;
    setDisplayOrigin(&origin, width, height);
    color.reset();
    int base = allocate(3 * fieldSize);
    bufferBase = base;

    color.front().setBase(base);
    color.front().setFormat(1);
    color.front().setSize(width, height / 2);
    color.front().setFieldMode(1);
    color.front().setState(0);

    color.back().setBase(base + 2 * fieldSize);
    color.back().setFormat(1);
    color.back().setSize(width, height / 2);
    color.back().setFieldMode(1);
    color.back().setState(0);

    // Full-height depth surfaces overlap the color fields in GS memory.
    depth.front().setBase(base);
    depth.front().setFormat(49);
    depth.front().setSize(width, height);
    depth.front().setFieldMode(9);
    depth.front().setState(0);

    depth.back().setBase(base + fieldSize);
    depth.back().setFormat(49);
    depth.back().setSize(width, height);
    depth.back().setFieldMode(9);
    depth.back().setState(0);

    fieldDepth.setBase(base + fieldSize);
    fieldDepth.setFormat(49);
    fieldDepth.setSize(width, height / 2);
    fieldDepth.setFieldMode(1);
    fieldDepth.setState(0);
    pageBase = allocate(2048);
}

void lockDisplayPool(DisplayPool *display) {
    setPageMode(1);
    pglDisplayEnable(0);
    static_cast<GraphicsMemory *>(display)->pool.shutdown();
}

extern "C" void releaseGraphicsMemory() {
    gGraphicsMemory.~GraphicsMemory();
}

GraphicsMemory::GraphicsMemory() {}

extern "C" void setupGraphicsMemory() {
    new (gGraphicsMemory) GraphicsMemory;
}

void resetSurfacePairIndex(unsigned int param_0) {
    *(unsigned int *)(unsigned char *)(param_0 + 112) = 0;
    return;
}
