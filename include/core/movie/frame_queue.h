#ifndef CORE_MOVIE_FRAME_QUEUE_H
#define CORE_MOVIE_FRAME_QUEUE_H

#include "gt3/edition_manifest.h"

namespace mpeg {

/* Europe decodes into its shared buffers, which leave room for two frames. */
enum { FrameCapacity = GT3_MPEG_FRAME_CAPACITY };

struct FrameQueue {
    unsigned char *frames;
    int bytes;
    int frameSize;
    int capacity;
    int index;
    int count;
    volatile int spaceAvailable;
    int mutex;
    int priority, outputMode;

    int full();
    int empty();
    void *writeFrame();
    void *readFrame();
    void clear();
    void cancelWait();
    void releaseFrame();
    void commit();
    void destroy();
};

struct InputBuffer {
    unsigned inputAddress, tagAddress, inputQwc, inputControl;
    unsigned outputAddress, outputQwc, outputControl;
    unsigned bitPointer, ipuControl;
    void *data, *tags;
    int firstBlock, blocks, bytes;
    int mutex, priority, state;

    void addBytes(int size);
    void destroy();
};

struct Decoder {
    int thread;
    char *stack;
    InputBuffer *input;
    FrameQueue *queue;
    int width, height;
    int pictureWidth, pictureHeight;
    int macroblocks;

    void releaseFrame();
    void cancelWait();
    void shutdown();
    int submitPacket(const unsigned char *packet);
    int full();
    void *readFrame();
    int bufferedBytes();
};

/* Callbacks the decoder registers: input DMA, then picture output. */
int refillInput(InputBuffer *input);
int suspendInput(InputBuffer *input);
int restartInput(InputBuffer *input);
int addFrame(Decoder *decoder, void *source);
int startSequence(Decoder *decoder, const int *size);

} // namespace mpeg

#endif
