#ifndef CORE_GRAPHICS_VRAM_H
#define CORE_GRAPHICS_VRAM_H

#include "core/graphics/surface.h"

struct VramBlock;

struct VramList {
    VramBlock *first, *last;

    void reset(VramBlock *block) { first = block; last = block; }
    void prepend(VramBlock *block);
    void append(VramBlock *block);
};

/* The pool manages 4 MiB of GS memory in 32-bit words. Its descriptors
   are linked both by usage and by position in local memory. */
struct VramBlock {
    VramList *list;
    VramBlock *prev, *next;
    VramBlock *lower, *upper;
    int base, size;
    unsigned int *fence;
    const void *key;
    int uploaded;

    void unlink();
};

class VramPool {
public:
    VramBlock blocks[64];
    VramBlock *unused;
    VramList freeBlocks;
    VramList active;
    VramList pending;
    VramBlock *current;
    int semaphore;
    int largestFree;
    int locked;
    int deferred;

    VramPool();
    ~VramPool();
    void initialize();
    void shutdown();
    void lock();
    void unlock();
    int allocate(int size, const void *key);
    void release(int base);
    int reclaim(const void *key);
    void flush();
    VramBlock *takeFree(int size);
    VramBlock *takeBlock(int size);
    void retire(VramBlock *block);
    void freeOldest();
    VramBlock *takePending(const void *key);
    VramBlock *selectUpload(int size, const void *key);
    int uploadTexTable(TexTable *table);
    int uploadImage(int format, int width, int height, const void *pixels);
};

struct DisplayOrigin {
    int interlace, mode, frame, x, y;
};

extern "C" void setDisplayOrigin(DisplayOrigin *origin, int x, int y);

struct DisplayPool {
    DisplayOrigin origin;
    float fieldOffset;
    bool enabled;
    int field;
};

void lockDisplayPool(DisplayPool *display);

// Out-of-line reset of the active surface index, shared by both constructors.
void resetSurfacePairIndex(unsigned int);

struct SurfacePair {
    Surface buffers[2];
    int index;

    SurfacePair() { resetSurfacePairIndex(reinterpret_cast<unsigned int>(this)); }
    void reset() { index = 0; }
    Surface &front() { return buffers[index]; }
    Surface &back() { return buffers[1 - index]; }
};

struct GraphicsMemory : DisplayPool {
    VramPool pool;
    SurfacePair color, depth;
    Surface fieldDepth;
    int pageBase, bufferBase;

    GraphicsMemory();
    // Startup always constructs in the reserved, non-null graphics storage.
    static void *operator new(unsigned int, GraphicsMemory &storage) { return &storage; }
    void setupBuffers();

    int allocate(int size) { return pool.allocate(size, 0); }
    void release(int base) { pool.release(base); }
};

extern GraphicsMemory gGraphicsMemory;
extern VramPool gVramPool;  /* gGraphicsMemory.pool */
/* gGraphicsMemory from its pool on, for code that reaches it through gVramPool. */
struct VramPoolOwner {
    VramPool pool;
    SurfacePair color, depth;
    Surface fieldDepth;
    int pageBase, bufferBase;
};

#endif
