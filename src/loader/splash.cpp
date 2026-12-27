#include "core/system/video_mode.h"
#include "loader/heap.h"
#include "loader/inflate.h"
#include "loader/display.h"
#include "loader/texture_set.h"
#include "loader/linker_symbols.h"
#include "loader/startup_image.h"
#include <eekernel.h>
#include <libgraph.h>

namespace pdistd {
int waitVBlank(int count);
}

namespace Boot {

enum {
    mode = VideoMode,
    height = VideoHeight,
    fade = StartupFadeFrames,
    hold = LoaderSplashHoldFrames,
    imageSize = LoaderSplashImageSize
};
enum { width = 640, backBuffer = 0x50000, duration = 2 * fade + hold };

int displaySemaphore __attribute__((section(".sbss"))) = 0;
int stopDisplay __attribute__((section(".sbss"))) = 0;
int slides[2] = {0, -1};
void drawSlide(int base, int texture, float brightness);
void displayThread(void *);

pdistd::TextureSet *slideSet __attribute__((section(".sbss"))) = 0;

}

namespace Boot {
static unsigned char displayStack[16384] __attribute__((aligned(64), section(".bss"))) = {0};
u_long128 packetBuffer[512] __attribute__((aligned(64), section(".bss"))) = {0};

void startDisplay() {
    slideSet = (pdistd::TextureSet *)pdistd::allocateAligned(64, imageSize);
    GZIP::InflateBase((unsigned char *)slideSet, startupImage);
    slideSet->relocatePointers();
    slideSet->relocateVram(0xa0000);
    slideSet->uploadTransfers();

    SemaParam sema;
    sema.initCount = 1;
    sema.maxCount = 1;
    displaySemaphore = CreateSema(&sema);
    WaitSema(displaySemaphore);

    ThreadParam thread;
    thread.entry = displayThread;
    thread.stack = displayStack;
    thread.stackSize = sizeof(displayStack);
    thread.initPriority = 2;
    thread.option = 0;
    thread.gpReg = &_gp;
    int id = CreateThread(&thread);
    stopDisplay = 0;
    ChangeThreadPriority(GetThreadId(), 3);
    StartThread(id, 0);
}
}

void Boot::drawSlide(int base, int texture, float brightness) {
    Display::setPacketBuffer(packetBuffer, sizeof(packetBuffer));
    Display::beginPacket();
    Display::setFrameBuffer(base, 1, width, height);
    Display::setClearColor(0);
    Display::clear(1);
    Display::disable(5);
    Display::disable(4);
    Display::disable(6);
    if (texture >= 0) {
        pdistd::TextureEntry &entry = slideSet->textures[texture];
        // CLAMP.MAXU and MAXV are inclusive.
        int w = ((entry.clamp >> 14) & 0x3ff) + 1;
        int h = ((entry.clamp >> 34) & 0x3ff) + 1;
        int x = (width - w) >> 1;
        int y = (height - h) >> 1;
        entry.bind();
        Display::setColor(brightness, brightness, brightness);
        Display::drawSprite(x, y, x + w, y + h, 0, 0, w, h);
    }
    Display::endPacket();
    Display::submitPacket(0);
    Display::waitPacket();
}

void Boot::displayThread(void *) {
    int page = 0;
    int index = 0;
    int frame = 0;
    pdistd::waitVBlank(1);
    Display::changeMode(SCE_GS_INTERLACE, mode, SCE_GS_FIELD);
    Display::setScreenSize(width, height);
    Display::setWindow(0, 0, width, height);
    if (Display::field() == 4)
        pdistd::waitVBlank(1);
    while (!stopDisplay && slides[index] >= 0) {
        float brightness;
        if (frame < fade)
            brightness = (float)frame / fade;
        else if (frame < fade + hold)
            brightness = 1.0f;
        else
            brightness = (float)(duration - frame) / fade;
        int base = page ? backBuffer : 0;
        drawSlide(base, slides[index], brightness);
        pdistd::waitVBlank(2);
        Display::setDisplayBuffer(base, 1, width, height);
        page = 1 - page;
        if (++frame > duration) {
            ++index;
            frame = 0;
        }
    }
    drawSlide(0, -1, 0.0f);
    pdistd::waitVBlank(1);
    Display::setDisplayBuffer(0, 1, width, height);
    drawSlide(backBuffer, 2, 1.0f);
    SignalSema(displaySemaphore);
    ExitDeleteThread();
}

namespace Boot {

void requestDisplayStop() {
    stopDisplay = 1;
}

void waitForDisplay() {
    WaitSema(displaySemaphore);
    SignalSema(displaySemaphore);
}

void endDisplay() {
    requestDisplayStop();
    waitForDisplay();
    DeleteSema(displaySemaphore);
}

}
