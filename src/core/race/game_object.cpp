#include "core/race/game_object.h"
#include "core/race/game_object_buffers.h"
#include "core/graphics/pgl_buffer.h"
#include "core/graphics/surface.h"
#include <eekernel.h>
#include "core/graphics/pgl_state.h"
#include "core/graphics/vram.h"
#include "core/system/control_registry.h"
#include "core/system/pdi_client_rpc.h"
#include "core/system/video_mode.h"
#include "core/menu/page_manager.h"

extern "C" int setPageMode(int);
extern "C" void flushTexturePath();
extern "C" void pglWaitForPaths();
extern "C" void pglColor3f(float r, float g, float b);
extern "C" void pglTexRectf(float x0, float y0, float x1, float y1, float srcU0, float srcV0, float srcU1, float srcV1);
void mcIdlePoll();
void startDisplay(GraphicsMemory *display, int interlace, int mode, int frame);

void showStartupFrame();

static inline void swapSurfaces(SurfacePair &pair) {
    pair.index = 1 - pair.index;
}

GameObject *currentGameObject __attribute__((section(".sdata"))) = 0;
GameObject *pendingGameObject __attribute__((section(".sdata"))) = 0;
int gameObjectThreadId __attribute__((section(".sdata"))) = -1;
int waitingGameThread __attribute__((section(".sdata"))) = -1;
int objectSemaphore __attribute__((section(".sdata"))) = -1;
int startupSemaphore __attribute__((section(".sdata"))) = -1;

extern "C" char _gp;
static unsigned char gameObjectStack[32768] __attribute__((aligned(64)));

void gameObjectThread(void *) {
    const int height = VideoHeight, videoMode = VideoMode;
    if (startupSemaphore >= 0) showStartupFrame();
    WaitSema(objectSemaphore);
    setPageMode(1);
    startDisplay(&gGraphicsMemory, 1, videoMode, 1);
    setDisplayOrigin(&gGraphicsMemory.origin, 640, height);
    gGraphicsMemory.color.front().bindDisplay();
    while (1) {
        mcIdlePoll();
        currentGameObject = pendingGameObject;
        int polled = controlRegistry.poll();
        gameObjectBuffers.active = 1 - gameObjectBuffers.active;
        pglSetPacketBuffer(gameObjectBuffers.buffers[gameObjectBuffers.active], gameObjectBuffers.capacity);
        if (currentGameObject) {
            if (polled) currentGameObject->update();
            pglBeginFrame();
            gGraphicsMemory.pool.lock();
            currentGameObject->draw(reinterpret_cast<RenderContext *>(&gGraphicsMemory.color.front()));
            pglWaitForPaths();
            currentGameObject->v04();
            gGraphicsMemory.pool.flush();
            gGraphicsMemory.pool.unlock();
            pglEndFrame();
            gGraphicsMemory.color.front().displayEnabled = 1;
        }
        ChangeThreadPriority(gameObjectThreadId, 1);
        flushTexturePath();
        setPageMode(-1);
        swapSurfaces(gGraphicsMemory.color);
        gGraphicsMemory.color.front().bindDisplay();
        swapSurfaces(gGraphicsMemory.depth);
        if (waitingGameThread != -1) break;
        if (currentGameObject) pglSubmitFrame(0);
        ChangeThreadPriority(gameObjectThreadId, 7);
    }
    WakeupThread(waitingGameThread);
    waitingGameThread = -1;
    gameObjectThreadId = -1;
    ExitDeleteThread();
}

void showStartupFrame() {
    const int height = VideoHeight, fade = StartupFadeFrames, frames = StartupHoldFrames;
    Surface display;
    display.setBase(0);
    display.setSize(640, height);
    display.setFormat(1);
    display.displayEnabled = 1;
    Surface logo;
    logo.setBase(0x50000);
    logo.setSize(640, height);
    logo.setFormat(1);
    setPageMode(1);
    if (pglGetField() == 4) setPageMode(1);
    for (int i = 0; i < frames; ++i) {
        float value;
        if (i < fade) value = float(i) / fade;
        else if (i < frames - fade) value = 1.0f;
        else value = float(frames - i) / fade;
        pglSetPacketBuffer(gameObjectBuffers.buffers[gameObjectBuffers.active], gameObjectBuffers.capacity);
        pglBeginFrame();
        display.bindDraw();
        logo.bindTexture();
        pglTexParameter(3, 0);
        pglTexParameter(2, 0);
        pglColor3f(value, value, value);
        pglDisable(5);
        pglTexRectf(0.0f, 0.0f, display.width, display.getDisplayHeight(), 0.0f, 0.0f, logo.width, logo.height);
        pglEndFrame();
        setPageMode(2);
        display.bindDisplay();
        pglSubmitFrame(0);
        flushTexturePath();
    }
    pglSetPacketBuffer(gameObjectBuffers.buffers[gameObjectBuffers.active], gameObjectBuffers.capacity);
    pglBeginFrame();
    pglClearColor(0);
    gGraphicsMemory.color.front().bindDraw();
    setHudDrawMode(1);
    gGraphicsMemory.color.back().bindDraw();
    setHudDrawMode(1);
    pglEndFrame();
    setPageMode(2);
    pglSubmitFrame(0);
    gGraphicsMemory.color.front().bindDisplay();
    pdistdSignalSema(startupSemaphore);
}

void startGameObjectThread(int waitForStart) {
    ThreadParam param;
    waitingGameThread = -1;
    objectSemaphore = pdistdCreateSema(0);
    if (waitForStart) startupSemaphore = pdistdCreateSema(0);
    param.entry = gameObjectThread;
    param.stack = gameObjectStack;
    param.stackSize = sizeof(gameObjectStack);
    param.initPriority = 7;
    param.gpReg = &_gp;
    param.option = 0;
    gameObjectThreadId = CreateThread(&param);
    StartThread(gameObjectThreadId, 0);
    ChangeThreadPriority(GetThreadId(), 9);
}

void resumeGameObjects() {
    if (gameObjectThreadId == -1)
        startGameObjectThread(0);
    if (startupSemaphore >= 0) {
        WaitSema(startupSemaphore);
        DeleteSema(startupSemaphore);
        startupSemaphore = -1;
    }
    pdistdSignalSema(objectSemaphore);
}

void waitForGameObjects() {
    if (gameObjectThreadId != -1) {
        waitingGameThread = GetThreadId();
        SleepThread();
    }
}

namespace gt2k_menu {

void waitObjectSemaphoreAndSetPage() {
    WaitSema(objectSemaphore);
    setPageMode(2);
}

} // namespace gt2k_menu

void setGameObject(GameObject *object) {
    pendingGameObject = object;
    if (!object)
        pdistdSignalSema(objectSemaphore);
    else
        PollSema(objectSemaphore);
}

GameObject *getGameObject() {
    return currentGameObject;
}

GameObject::GameObject() {}

GameObject::~GameObject() {}

void GameObject::update() {}

void GameObject::draw(RenderContext *context) {
    reinterpret_cast<Surface *>(context)->bindDraw();
    pglClearColor(0);
    setHudDrawMode(1);
}

void GameObject::v04() {}
