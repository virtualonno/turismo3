#ifndef CORE_GRAPHICS_PGL_DISPLAY_H
#define CORE_GRAPHICS_PGL_DISPLAY_H

#include <eekernel.h>

/* The registers of a DMA channel, in words from its CHCR. */
enum {
    CHANNEL_CHCR = 0x00 / 4, CHANNEL_MADR = 0x10 / 4, CHANNEL_QWC = 0x20 / 4,
    CHANNEL_TADR = 0x30 / 4, CHANNEL_ASR0 = 0x40 / 4, CHANNEL_ASR1 = 0x50 / 4,
    CHANNEL_SADR = 0x80 / 4
};
/* CHCR bits that start a transfer from memory: of one block, or of a chain. */
#define CHANNEL_START_BLOCK 0x101U
#define CHANNEL_START_CHAIN 0x10000105U

/* A thread that sleeps until its event, linked from the thread's own stack. */
struct DisplayWaitNode {
    DisplayWaitNode *next;
    int threadId;
};

struct DisplayPath {
    volatile unsigned char busy, pending;
    unsigned short pad02;
    DisplayWaitNode *volatile waiters;
    int semaphore;
};

struct DisplayState {
    volatile unsigned long vblankCount;
    volatile unsigned long lastSwap;
    void (*vblankCallback)(int count);
    volatile unsigned char currentField;
    /* Signals between the VIF1 and GIF chains: a path that takes one before it
       is given goes negative and stays stalled until the other side signals. */
    volatile signed char vif1Count, gifCount, drawCount, drawPending;
    unsigned char pad25[3];
    DisplayPath paths[3];
    DisplayWaitNode *volatile vblankWaiters;
    void *volatile pathTag;
    volatile unsigned long cycles[2];
    unsigned long pmode, syncMode, frameBuffer, display, background, interruptMask;
    unsigned short y, x;
    short offsetX, offsetY;
    unsigned short width, height, screenWidth, screenHeight;
    volatile unsigned char revision;
    unsigned char interlace, mode, frame;
    int pad9c, vblankHandler, dmaHandlers[3], handlers[4];
};
extern DisplayState pglDisplay;
/* The VIF0, VIF1 and GIF channels, which are paths 0 to 2. */
extern volatile unsigned int *pglDmaChannels[3];

#define WAKE_WAITERS(list) do { \
        for (DisplayWaitNode *node = (list); node; node = node->next) \
            iWakeupThread(node->threadId); \
    } while (0)

extern "C" {
void pglStartVif1Path(DisplayState *display);
void pglFinishVif1Path(DisplayState *display);
void pglSendChain(int path, const void *tag);
void sendPathPacket(int path, const void *data, int qwc);
void pglAcquirePath(int path);
void pglReleasePath(int path);
void flushTexturePath(void);
void pglWaitVblank(void);
void pglWaitField(void);
/* The size of the screen area that the display shows. */
void pglDisplayOffset(int width, int height);
/* Interrupt handlers for the DMA channels, the vertical blank, VIF1 and the GS. */
int pglDmaHandler(int path);
int pglVblankHandler(int cause);
int pglVif1Handler(int cause);
int pglGsHandler(int cause);
/* Returns -1 after stopping a path that stays busy too long. */
int pglWaitForPath(int path);
}

#endif
