#include "gt3/compiler.h"
#include "gt3/edition.h"
#include "core/movie/picture.h"
#include "core/movie/input_dma.h"
#include "core/movie/ipu_dma.h"
#include "core/movie/video_packet.h"
#include "core/movie/linker_symbols.h"
#include "core/system/pdistd_heap.h"
#include <eekernel.h>
#include <string.h>

namespace mpeg {
// EE scratchpad layout shared by the MPEG decoder and its input ring.
enum {
    ScratchpadBase = 0x70000000,
    DecoderStackOffset = 0x0b00,
    InputBufferOffset = 0x2300,
    DecoderStateOffset = 0x2344,
};

extern const SemaParam inputMutexParam = { 0, 1, 1 };
extern const SemaParam frameMutexParam = { 0, 1, 1 };

int inputReady __attribute__((section(".sdata"))) = 0;
int queueFilled __attribute__((section(".sdata"))) = 0;
int waitingThread __attribute__((section(".sdata"))) = 0;
int stopRequested __attribute__((section(".sdata"))) = 0;
int audioBusy __attribute__((section(".sdata"))) = 0;
int unusedSequenceState __attribute__((section(".sdata"))) = 0;
void *forwardPicture __attribute__((section(".sdata"))) = 0;
void *backwardPicture __attribute__((section(".sdata"))) = 0;
void *bPicture __attribute__((section(".sdata"))) = 0;
void *outputPicture = 0;
int macroblockWidth = 0;
int macroblockHeight = 0;
int streamState = 0;
int streamMutex = 0;

int decoding __attribute__((section(".sbss")));
#if GT3_DUAL_MPEG_RPC
int blockBits __attribute__((section(".sbss")));
int blockCount __attribute__((section(".sbss")));
int blockMask __attribute__((section(".sbss")));
int byteBits __attribute__((section(".sbss")));
int blockSize __attribute__((section(".sbss")));
int byteMask __attribute__((section(".sbss")));
int bufferSize __attribute__((section(".sbss")));
int bufferMask __attribute__((section(".sbss")));
#endif

#if GT3_SHARED_MPEG_BUFFERS
struct DecoderBuffer {
    unsigned int bytes;
    void *data;
};
static DecoderBuffer decoderBuffers[7];
void *getDecoderBuffer(int index);
#endif

static PictureBuffers pictureBuffers;
} // namespace mpeg
__asm__(".globl _4mpeg$pictureBuffers");
namespace mpeg {

void *allocDmaBuffer(unsigned int size);
void freeDmaBuffer(void *data);
int startSequence(Decoder *decoder, const int *size);
int addFrame(Decoder *decoder, void *source);
void runDecoder(Decoder *decoder);
InputBuffer *createInput(int priority);
FrameQueue *createFrames(int size, int capacity, int priority, int mode);
int startInput(InputBuffer *input);
int refillInput(InputBuffer *input);
int suspendInput(InputBuffer *input);
int restartInput(InputBuffer *input);
void inputSpans(InputBuffer *input, char **first, int *n1, char **second, int *n2);
int decodeStream();
int nextPicture();
void decodePicture(int enabled);
void endPictures();
void allocatePictureBuffers(int size);
void releasePictureBuffers();
void resetPictures();

/* The decoder, its input ring and the thread's stack all live in scratchpad. */
Decoder *createDecoder(int width, int height, int readerPriority, int priority) {
    Decoder *decoder = (Decoder *)(ScratchpadBase + DecoderStateOffset);
    memset(decoder, 0, sizeof(*decoder));
    decoder->width = width;
    decoder->height = height;
    initDecoder(priority);
    setCallback(4, (IpuCallback)startSequence, decoder);
    decoder->input = createInput(priority);
    decoder->input->state = 3;
    setCallback(0, (IpuCallback)refillInput, decoder->input);
    setCallback(1, (IpuCallback)suspendInput, decoder->input);
    setCallback(2, (IpuCallback)restartInput, decoder->input);
    decoder->queue = createFrames(width * height * 4, FrameCapacity, readerPriority, priority);
    setCallback(3, (IpuCallback)addFrame, decoder);
    ThreadParam param;
    char *stack = decoder->stack = (char *)(ScratchpadBase + DecoderStackOffset);
    param.entry = (void (*)(void *))runDecoder;
    param.stack = stack;
    param.stackSize = 0xc00;
    param.gpReg = &_gp;
    param.initPriority = priority;
    param.option = 0;
    int thread = CreateThread(&param);
    StartThread(thread, decoder);
    setDecoderThread(thread);
    decoder->thread = thread;
    return decoder;
}

void Decoder::shutdown() {
    queue->destroy();
    input->destroy();
    shutdownDecoder();
    int id = thread;
    TerminateThread(id);
    DeleteThread(id);
    decoding = 0;
}

/* Cleared for each new sequence; the shipped decoder never reads it. */
int startSequence(Decoder *decoder, const int *size) {
    int width = size[0], height = size[1];
    decoder->pictureWidth = width;
    decoder->pictureHeight = height;
    decoder->macroblocks = (width >> 4) * (height >> 4);
    unusedSequenceState = 0;
    return 0;
}

} // namespace mpeg

ee_u64 mpegPlayerPosition(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 24);
}

ee_u64 mpegPlayerFrameCount(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 28);
}

namespace mpeg {

int addFrame(Decoder *decoder, void *source) {
    convertFrame(decoder->queue->writeFrame(), source, decoder->macroblocks);
    decoder->queue->commit();
    return 0;
}

void runDecoder(Decoder *decoder) {
    InputBuffer *input = decoder->input;
    decoding = 1;
    resetIpu();
    resetBitstream();
    decoder->queue->clear();
    startInput(input);
    SignalSema(inputReady);
    decodeStream();
    decoder->queue->clear();
    resetIpu();
    resetBitstream();
    WaitSema(input->mutex);
    input->state = 0;
    SignalSema(input->mutex);
    if (waitingThread != -1) WakeupThread(waitingThread);
    for (;;) SleepThread();
}

#if GT3_DUAL_MPEG_RPC
void configureInput(int blocks, int bytes) {
    blockBits = blocks;
    byteBits = bytes;
    blockCount = 1 << blocks;
    blockMask = blockCount - 1;
    blockSize = 1 << bytes;
    byteMask = blockSize - 1;
    bufferSize = 1 << (bytes + blocks);
    bufferMask = bufferSize - 1;
}
#endif

inline char *uncached(char *ptr) {
    return (char *)(((unsigned)ptr & 0x0fffffff) | 0x20000000);
}

int Decoder::submitPacket(const unsigned char *packet) {
    InputBuffer *buffer = input;
    WaitSema(buffer->mutex);
    int state = buffer->state;
    SignalSema(buffer->mutex);

    const unsigned char *data;
    int size;
    unsigned long pts, dts;
    if (state) {
        if (state == 3) goto full;
        parseVideoPacket(packet, &data, &size, &pts, &dts);
        if (!size) return 2;
    } else return 1;

    char *first, *second;
    int n1, n2;
    inputSpans(buffer, &first, &n1, &second, &n2);
    if (n1 + n2 < size) {
full:
        return 3;
    }
    if (n1 >= size) {
        memcpy(uncached(first), data, size);
    } else {
        memcpy(uncached(first), data, n1);
        memcpy(uncached(second), data + n1, size - n1);
    }
    buffer->addBytes(size);
    return 0;
}

int Decoder::full() {
    return queue->full();
}

void *Decoder::readFrame() {
    if (!decoding) return 0;
    return queue->readFrame();
}

void Decoder::releaseFrame() {
    if (decoding) queue->releaseFrame();
}

void Decoder::cancelWait() {
    queue->cancelWait();
}

InputBuffer *createInput(int priority) {
    InputBuffer *input = (InputBuffer *)(ScratchpadBase + InputBufferOffset);
    memset(input, 0, sizeof(*input));
    input->priority = priority;
#if GT3_SHARED_MPEG_BUFFERS
    void *tags = getDecoderBuffer(1);
#else
    void *tags = allocDmaBuffer((blockCount + 1) * 16);
#endif
    input->tags = (void *)(((unsigned)tags & 0x0fffffff) | 0x20000000);
#if GT3_SHARED_MPEG_BUFFERS
    input->data = getDecoderBuffer(2);
#else
    input->data = allocDmaBuffer(bufferSize);
#endif
    FlushCache(0);
    input->mutex = CreateSema(const_cast<SemaParam *>(&inputMutexParam));
    return input;
}

#if GT3_SHARED_MPEG_BUFFERS
int inputTagBytes() {
    return (blockCount + 1) * 16;
}

int inputBufferBytes() {
    return bufferSize;
}
#endif

void InputBuffer::destroy() {
    DeleteSema(mutex);
#if !GT3_SHARED_MPEG_BUFFERS
    freeDmaBuffer((void *)((unsigned int)tags & 0x0fffffff));
    freeDmaBuffer(data);
#endif
}

int inputCapacity() {
    return bufferSize;
}

int Decoder::bufferedBytes() {
    return input->bytes + (input->blocks << byteBits);
}

inline unsigned bufferedQwc(unsigned bp) {
    return ((bp >> 8) & 15) + ((bp >> 16) & 3);
}

inline void setTag(InputBuffer *input, int index, unsigned tag) {
    InputTag *tags = (InputTag *)input->tags;
    tags[index].command = tag |
        ((unsigned long)(((unsigned)input->data + (index << byteBits)) & 0x0fffffff) << 32);
}

int startInput(InputBuffer *input) {
    unsigned tag = ((blockSize >> 4) & 0xffff) | 0x30000000;
    input->firstBlock = input->blocks = input->bytes = 0;
    int i;
    for (i = 0; i < blockCount; ++i) setTag(input, i, tag);
    // The final NEXT tag links back to the head of the ring.
    unsigned tags = (unsigned)input->tags & 0x0fffffff;
    ((InputTag *)input->tags)[i].command = ((unsigned long)tags << 32) | 0x20000000;
    writeRegister(D4_QWC, 0);
    writeRegister(D4_MADR, (unsigned)input->data & 0x0fffffff);
    writeRegister(D4_TADR, tags);
    unsigned enable = suspendDma();
    writeRegister(D4_CHCR, 4);
    writeRegister(D_ENABLEW, enable);
    EIntr();
    input->state = 1;
    return 0;
}

void inputSpans(InputBuffer *input, char **first, int *n1, char **second, int *n2) {
    WaitSema(input->mutex);
    int used = input->blocks + 2;
    int freeBytes = ((blockCount - used) << byteBits) - input->bytes;
    int offset = (((input->firstBlock + input->blocks) << byteBits) + input->bytes) & bufferMask;
    if (freeBytes <= bufferSize - offset) {
        *n1 = freeBytes;
        *first = (char *)input->data + offset;
        *n2 = 0;
        *second = 0;
    } else {
        *n1 = bufferSize - offset;
        *first = (char *)input->data + offset;
        *second = (char *)input->data;
        *n2 = freeBytes - (bufferSize - offset);
    }
    SignalSema(input->mutex);
}

void InputBuffer::addBytes(int size) {
    WaitSema(mutex);
    bytes += size;
    SignalSema(mutex);
}

int refillInput(InputBuffer *input) {
    int added;
    if (waitingThread != -1) WakeupThread(waitingThread);
    WaitSema(input->mutex);
    unsigned tag = 4;
    unsigned enable = suspendDma();
    writeRegister(D4_CHCR, tag);
    writeRegister(D_ENABLEW, enable);
    EIntr();
    unsigned control = *D4_CHCR;
    int end = (blockCount << 4) + 16;
    int index = *D4_MADR == (((unsigned)input->tags + end) & 0x0fffffff)
        ? 0 : (*D4_MADR - (unsigned)input->data) >> byteBits;
    int consumed = (index - input->firstBlock + blockCount) & blockMask;
    input->firstBlock = (input->firstBlock + consumed) & blockMask;
    input->blocks -= consumed;
    added = input->bytes >> byteBits;
    input->bytes &= byteMask;
    if (added > 0) {
        // Extend the chain through the old REFE tag, ending on the last
        // complete block. Partial bytes stay in the producer buffer.
        tag = (blockSize >> 4) & 0xffff;
        tag |= 0x30000000;
        int last = blockCount - 1;
        index = (input->firstBlock + input->blocks + last) & blockMask;
        setTag(input, index, tag);
        index = (input->firstBlock + input->blocks) & blockMask;
        for (int i = 0; i < added - 1; ++i) {
            setTag(input, index, tag);
            index = (index + 1) & blockMask;
        }
        tag &= ~0x70000000;
        setTag(input, index, tag);
        input->blocks += added;
    }
    if (input->blocks) {
        if (added > 0) control = (control & ~0x70000000) | 0x30000000;
        unsigned enable = suspendDma();
        writeRegister(D4_CHCR, control | D_CHCR_STR_M);
        writeRegister(D_ENABLEW, enable);
        EIntr();
    }
    SignalSema(input->mutex);
    return 0;
}

int suspendInput(InputBuffer *input) {
    WaitSema(input->mutex);
    updateInputDma(input);
    SignalSema(input->mutex);
    return 0;
}

inline unsigned blockIndex(InputBuffer *input, unsigned address) {
    int end = (blockCount << 4) + 16;
    return address == (((unsigned)input->tags + end) & 0x0fffffff)
        ? 0 : (address - (unsigned)input->data) >> byteBits;
}

int restartInput(InputBuffer *input) {
    WaitSema(input->mutex);
    unsigned bp = input->bitPointer;
    unsigned buffered = bufferedQwc(bp);
    unsigned address = input->inputAddress - buffered * 16;
    unsigned tag = input->tagAddress;
    unsigned qwc = input->inputQwc + buffered;
    unsigned control = input->inputControl;
    unsigned base = (unsigned)input->data;
    unsigned id;
    // Rewind the input channel by the quadwords still inside the IPU.
    if (address < (base & 0x0fffffff)) {
        qwc = (base - address) >> 4;
        address += bufferSize;
        tag = (unsigned)input->tags & 0x0fffffff;
        int shift = byteBits;
        if (input->inputAddress == base || input->inputAddress == base + (blockCount << shift)) id = 0;
        else id = 3;
        control = (control & ~0x70000000) | (id << 28);
        int outside = ((blockCount - input->firstBlock) & blockMask) >= (unsigned)input->blocks;
        if (outside) {
            input->firstBlock = blockCount - 1;
            ++input->blocks;
        }
    } else {
        unsigned before = blockIndex(input, input->inputAddress);
        unsigned after = blockIndex(input, address);
        if (before != after) {
            // Resume the preceding block with a short transfer, then
            // continue at the saved block unless it was the ring tail.
            unsigned next = base + (((input->firstBlock + input->blocks) & blockMask) << byteBits);
            unsigned current = base + ((input->inputAddress - base) & bufferMask);
            if (current == next) id = 0;
            else id = 3;
            tag = ((unsigned)input->tags + before * 16) & 0x0fffffff;
            unsigned offset = before << byteBits;
            unsigned distance = (after + blockCount - input->firstBlock) & blockMask;
            unsigned boundary = base + offset;
            qwc = (boundary - address) >> 4;
            control = (control & ~0x70000000) | (id << 28);
            int outside = distance >= (unsigned)input->blocks;
            if (outside) {
                input->firstBlock = after;
                ++input->blocks;
            }
        }
    }
    if (input->outputAddress && input->outputQwc) {
        writeRegister(D3_MADR, input->outputAddress);
        writeRegister(D3_QWC, input->outputQwc);
        unsigned enable = suspendDma();
        writeRegister(D3_CHCR, input->outputControl | D_CHCR_STR_M);
        writeRegister(D_ENABLEW, enable);
        EIntr();
    }
    if (input->blocks) clearBitstream(bp & 127);
    writeRegister(D4_MADR, address);
    writeRegister(D4_TADR, tag);
    writeRegister(D4_QWC, qwc);
    if (input->blocks) {
        unsigned enable = suspendDma();
        writeRegister(D4_CHCR, control | D_CHCR_STR_M);
        writeRegister(D_ENABLEW, enable);
        EIntr();
    }
    writeRegister(IPU_CTRL, input->ipuControl);
    SignalSema(input->mutex);
    return 0;
}

FrameQueue *createFrames(int size, int capacity, int priority, int mode) {
    FrameQueue *queue = (FrameQueue *)pdistd::malloc(sizeof(FrameQueue));
    memset(queue, 0, sizeof(*queue));
    queue->mutex = CreateSema(const_cast<SemaParam *>(&frameMutexParam));
    queue->bytes = size * capacity;
#if GT3_SHARED_MPEG_BUFFERS
    queue->frames = (unsigned char *)getDecoderBuffer(6);
#else
    queue->frames = (unsigned char *)allocDmaBuffer(queue->bytes);
#endif
    memset(queue->frames, 0, queue->bytes);
    queue->frameSize = size;
    queue->priority = priority;
    queue->outputMode = mode;
    SemaParam param;
    param.maxCount = capacity;
    queue->capacity = capacity;
    queue->index = queue->count = 0;
    param.initCount = capacity;
    queue->spaceAvailable = CreateSema(&param);
    return queue;
}

void FrameQueue::destroy() {
    int sema = spaceAvailable;
    if (sema != -1) {
        DeleteSema(sema);
        spaceAvailable = -1;
    }
    DeleteSema(mutex);
#if !GT3_SHARED_MPEG_BUFFERS
    freeDmaBuffer(frames);
#endif
    pdistd::free(this);
}

void FrameQueue::clear() {
    WaitSema(mutex);
    index = count = 0;
    memset(frames, 0, bytes);
    SignalSema(mutex);
}

void FrameQueue::cancelWait() {
    int id = GetThreadId();
    int old = ChangeThreadPriority(id, priority);
    int sema = spaceAvailable;
    if (sema != -1) {
        DeleteSema(sema);
        spaceAvailable = -1;
    }
    ChangeThreadPriority(id, old);
}

int FrameQueue::full() {
    WaitSema(mutex);
    int result = count == capacity;
    SignalSema(mutex);
    return result;
}

int FrameQueue::empty() {
    WaitSema(mutex);
    int result = count == 0;
    SignalSema(mutex);
    return result;
}

void *FrameQueue::writeFrame() {
    do {
        if (spaceAvailable != -1) WaitSema(*(int *)&spaceAvailable);
    } while (spaceAvailable != -1 && full());
    WaitSema(mutex);
    void *out = frames + index * frameSize;
    SignalSema(mutex);
    return out;
}

void FrameQueue::commit() {
    WaitSema(mutex);
    ++count;
    if (!queueFilled && count == capacity) queueFilled = 1;
    index = (index + 1) % capacity;
    SignalSema(mutex);
}

void *FrameQueue::readFrame() {
    if (spaceAvailable == -1 || empty()) return 0;
    WaitSema(mutex);
    void *frame = frames + ((index - count + capacity) % capacity) * frameSize;
    SignalSema(mutex);
    return frame;
}

void FrameQueue::releaseFrame() {
    WaitSema(mutex);
    if (count > 0) --count;
    SignalSema(mutex);
    int sema = spaceAvailable;
    if (sema != -1) SignalSema(sema);
}

// The start of an MPEG-2 packetized elementary stream packet.
struct PacketHeader {
    unsigned char startCode[4];
    unsigned char length[2];
    unsigned char markers;
    unsigned char timestamps;
    unsigned char headerLength;
};

int parseVideoPacket(const unsigned char *packet, const unsigned char **data, int *size,
                     unsigned long *pts, unsigned long *dts) {
    const PacketHeader *start = reinterpret_cast<const PacketHeader *>(packet);
    *size = 0;
    unsigned code = ((unsigned)start->startCode[0] << 24) | (start->startCode[1] << 16) |
                    (start->startCode[2] << 8) | start->startCode[3];
    if ((code >> 8) != 1 || (code & 0xf0) != 0xe0) return 1;
    int length = start->length[1] | (start->length[0] << 8);
    code = start->markers;
    if ((code & 0xc0) != 0x80) {
invalidHeader:
        return 1;
    }
    int flags = start->timestamps >> 6;
    int header = start->headerLength;
    *size = length - header - 3;
    *data = packet + (header + 9);
    *pts = *dts = ~0UL;
    switch (flags) {
    case 0: break;
    case 2: // PTS
        if (readTimestamps(packet, 9, pts, dts)) return 1;
        break;
    case 3: // PTS and DTS
        if (readTimestamps(packet, 9, pts, dts)) return 1;
        break;
    default: goto invalidHeader;
    }
    return 0;
}

inline unsigned long readPair(const unsigned char *p) {
    return (p[0] << 8) | p[1];
}

int readTimestamps(const unsigned char *packet, int offset, unsigned long *pts, unsigned long *dts) {
    unsigned first = packet[offset++];
    int prefix = first >> 4;
    unsigned long part;
    // The marker bits separate a 33-bit time into 3, 15 and 15 bits.
    if (prefix == 2 || prefix == 3) {
        part = (first >> 1) & 7;
        *pts = part << 30;
        part = readPair(packet + offset) >> 1;
        *pts |= part << 15;
        offset += 2;
        part = readPair(packet + offset) >> 1;
        *pts |= part;
        offset += 2;
        int hasDts = prefix == 3;
        if (!hasDts) return 0;
    } else return 1;

    first = packet[offset++];
    if ((first >> 4) != 1) return 1;
    part = (first >> 1) & 7;
    *dts = part << 30;
    part = readPair(packet + offset) >> 1;
    *dts |= part << 15;
    offset += 2;
    part = readPair(packet + offset) >> 1;
    *dts |= part;
    return 0;
}

#if GT3_SHARED_MPEG_BUFFERS
extern "C" void mpegInitEu(int width, int height) {
    configureInput(6, 14);
    int pictureSize = ((width + 15) / 16) * ((height + 15) / 16) * 384;
    decoderBuffers[0].bytes = 0x8000;
    decoderBuffers[1].bytes = inputTagBytes();
    decoderBuffers[2].bytes = inputBufferBytes();
    decoderBuffers[5].bytes = decoderBuffers[4].bytes = decoderBuffers[3].bytes = pictureSize;
    decoderBuffers[6].bytes = width * height * 8;
    for (int i = 0; i < 7; ++i)
        decoderBuffers[i].data = allocDmaBuffer(decoderBuffers[i].bytes);
}

void releaseDmaBuffers() {
    for (int i = 0; i < 7; ++i)
        freeDmaBuffer(decoderBuffers[i].data);
    memset(decoderBuffers, 0, sizeof(decoderBuffers));
}

void *getDecoderBuffer(int index) {
    return decoderBuffers[index].data;
}
#endif

inline void deliverPicture(void *picture) {
    CallbackSlot *slots = ipuCallbacks;
    slots[3].callback(slots[3].context, picture);
}

int preparePictures();

static inline void decodeSequences() {
    int total = 0;
    while (nextPicture()) {
        preparePictures();
        int frame = 0;
        do {
            ++total;
            decodePicture(frame++);
            if (total == 1) {
                WaitSema(streamMutex);
                streamState = 4;
                SignalSema(streamMutex);
            }
            WaitSema(streamMutex);
            if (streamState == 1) {
                streamState = 2;
                SignalSema(streamMutex);
                return;
            }
            SignalSema(streamMutex);
        } while (nextPicture());
        if (frame) deliverPicture(forwardPicture);
    }
}

int decodeStream() {
    decodeSequences();
    endPictures();
    WaitSema(streamMutex);
    streamState = 3;
    SignalSema(streamMutex);
    return 0;
}

int preparePictures() {
    if (!mpeg2) return 1;
    macroblockWidth = (horizontalSize + 15) / 16;
    macroblockHeight = progressiveSequence ? (verticalSize + 15) / 16 : (verticalSize + 31) / 32;
    int dimensions[2];
    dimensions[0] = macroblockWidth << 4;
    dimensions[1] = macroblockHeight << 4;
    CallbackSlot *slots = ipuCallbacks;
    slots[4].callback(slots[4].context, dimensions);
    int size = macroblockWidth * macroblockHeight * 384;
    if (!pictureBuffers.allocated) allocatePictureBuffers(size);
    else if (pictureBuffers.size != size) {
        releasePictureBuffers();
        allocatePictureBuffers(size);
    }
    resetPictures();
    return 0;
}

void endPictures() { releasePictureBuffers(); }

void outputFrame(int enabled) {
    if (!enabled) return;
    if (pictureType == 3) deliverPicture(bPicture);
    else deliverPicture(backwardPicture);
}

void allocatePictureBuffers(int size) {
#if GT3_SHARED_MPEG_BUFFERS
    pictureBuffers.pictures[0] = getDecoderBuffer(3);
    pictureBuffers.pictures[1] = getDecoderBuffer(4);
    pictureBuffers.pictures[2] = getDecoderBuffer(5);
#else
    for (int i = 0; i < 3; ++i) pictureBuffers.pictures[i] = pdistd::memalign(128, size);
#endif
    pictureBuffers.size = size;
    pictureBuffers.allocated = 1;
}

void releasePictureBuffers() {
#if !GT3_SHARED_MPEG_BUFFERS
    for (int i = 0; i < 3; ++i) {
        if (pictureBuffers.pictures[i]) pdistd::free(pictureBuffers.pictures[i]);
    }
#endif
    pictureBuffers.allocated = 0;
    pictureBuffers.size = 0;
    bPicture = 0;
    backwardPicture = 0;
    forwardPicture = 0;
}

void resetPictures() {
    void **pictures = pictureBuffers.pictures;
    bPicture = pictures[0];
    backwardPicture = pictures[1];
    forwardPicture = pictures[2];
}

} // namespace mpeg
