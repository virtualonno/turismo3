#ifndef CORE_MOVIE_PICTURE_H
#define CORE_MOVIE_PICTURE_H

namespace mpeg {

typedef int (*IpuCallback)(void *, void *);
struct CallbackSlot {
    IpuCallback callback;
    void *context;
};
extern CallbackSlot ipuCallbacks[5];

struct DecoderState {
    int flags, reserved, mode, thread;
    int semaphore, ipuHandler, dmaHandler, reservedEnd;
};
extern DecoderState decoderState;

struct PictureBuffers {
    int allocated, size;
    void *pictures[3];
};
extern void *bPicture, *forwardPicture, *backwardPicture, *outputPicture;
extern int horizontalSize, verticalSize, isMpeg2Stream, progressiveSequence, topFieldFirst;
extern int pictureType;

IpuCallback setCallback(int index, IpuCallback callback, void *context);
void setDecoderThread(int thread);
unsigned int readBits(int count);
unsigned peekBits(int);
void skipBits(int);
void allocatePictureBuffers(int size);
void releasePictureBuffers();
void readExtensions();
void readSequenceHeader();
void readGroupHeader();
void readPictureHeader();
void readSequenceExtension();
void readSequenceDisplayExtension();
void readPictureCodingExtension();

} // namespace mpeg

#endif
