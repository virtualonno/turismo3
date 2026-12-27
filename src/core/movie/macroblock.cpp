#include "core/movie/macroblock.h"
#include "core/movie/ipu.h"
#include <string.h>

extern void skipToMpegStartCode();

namespace mpeg {

CodingFlags codingFlags = { 0 };
int motionCodes[2][2] = { 0 };

int horizontalSize = 0;
int verticalSize = 0;
int mpeg2 = 0;
int progressiveSequence = 0;
int pictureType = 0;
int pictureStructure = 0;
int topFieldFirst = 0;
int framePredFrameDct = 0;

// Prediction and block output share the EE scratchpad.
enum {
    ScratchpadBase = 0x70000000,
    BlockOffset = 0x0600,
    MacroblockOffset = 0x0780,
};
unsigned char *predictionBuffer = (unsigned char *)ScratchpadBase;
unsigned char *blockBuffer = (unsigned char *)(ScratchpadBase + BlockOffset);

void outputFrame(int enabled);
void loadIntraMatrix();
void loadNonIntraMatrix();
int readMotionCode();
int readDifferential();
void updateMotionVector(int *predictor, int rSize, int code, int residual);
void rotatePictures();
void readSliceHeader();
void predictBlock(void *picture, int x, int y, int dx, int dy, int average);

void decodePicture(int enabled) {
    rotatePictures();
    int count = macroblockWidth * macroblockHeight;
    if (pictureStructure != 3) count >>= 1;
    while (decodeMacroblocks(count) >= 0) {}
    outputFrame(enabled);
}

inline void resetPredictors(MotionState &motion, int dir) {
    motion.vectors[0][dir][0] = motion.vectors[0][dir][1] =
        motion.vectors[1][dir][0] = motion.vectors[1][dir][1] = 0;
}

int decodeMacroblocks(int count) {
    MotionState motion;
    int address = 0, increment = 0;
    int flags, dctType;
    // The IPU writes 384 signed halfword samples to scratchpad.
    void *block = (void *)(ScratchpadBase + MacroblockOffset);
    int result = nextSlice(&address, &increment);
    if (result != 1) return result;
    codingFlags.resetDc = 1;
    resetPredictors(motion, 1);
    resetPredictors(motion, 0);
    while (address < count) {
        if (!increment) {
            if (!peekBits(23)) return 0;
            increment = readAddressIncrement();
        }
        if (increment == 1) {
            readMacroblockModes(&flags, &dctType, &motion);
            motion.skippedType = 0;
            if (flags & Quant) codingFlags.quantiserScale = readBits(5);
            if (flags & Forward) {
                result = readVectors(&motion, 0, motionCodes[0][0] - 1, motionCodes[0][1] - 1);
                if (result) return result;
            }
            if (flags & Backward) {
                result = readVectors(&motion, 1, motionCodes[1][0] - 1, motionCodes[1][1] - 1);
                if (result) return result;
            }
            memset(block, 0, 768);
            CodingFlags *params = &codingFlags;
            params->block = block;
            params->pictureType = pictureType;
            params->flags = flags;
            params->dctType = dctType;
            if (decodeBlock(params) == 3) return 0;
            params->resetDc = 0;
            if (pictureType == 4) skipBits(1);
            if ((flags & Intra) == 0) {
                codingFlags.resetDc = 1;
            } else {
                resetPredictors(motion, 1);
                resetPredictors(motion, 0);
            }
            // P pictures without a forward vector use zero displacement.
            if (pictureType == 2 && !(flags & (Intra | Forward))) {
                resetPredictors(motion, 0);
                if (pictureStructure == 3) motion.type = 2;
                else {
                    motion.type = 1;
                    motion.field[0][0] = pictureStructure == 2;
                }
            }
        } else {
            memset(block, 0, 768);
            codingFlags.resetDc = 1;
            if (pictureType == 2) resetPredictors(motion, 0);
            if (pictureStructure == 3) motion.type = 2;
            else {
                motion.type = 1;
                motion.field[0][0] = motion.field[0][1] = pictureStructure == 2;
            }
            if (pictureType == 1) motion.skippedType = Forward;
            flags &= ~Intra;
        }
        int column = address % macroblockWidth;
        int row = address / macroblockWidth;
        int add = !(flags & Intra);
        if (add) compensateMotion(&motion, flags, column, row);
        writeBlock((unsigned char *)outputPicture + (column * macroblockHeight + row) * 384, block, add);
        ++address;
        --increment;
    }
    return -1;
}

int readMacroblockModes(int *flags, int *dctType, MotionState *motion) {
    int *type = &motion->type;
    DualPrime *dual = &motion->dual;
    int mode = -39; // Unspecified until a motion direction is coded.
    int bits = readMacroblockType(pictureType);
    if (bits & (Forward | Backward)) {
        if (pictureStructure == 3)
            mode = framePredFrameDct ? 2 : readBits(2);
        else
            mode = readBits(2);
    }
    int count, frame;
    if (pictureStructure == 3) {
        count = mode == 1 ? 2 : 1;
        frame = mode == 2;
    } else {
        count = mode == 2 ? 2 : 1;
        frame = 0;
    }
    int dmv = mode == 3;
    int scale = !frame && pictureStructure == 3;
    int dct = 0;
    if (pictureStructure == 3 && !framePredFrameDct && (bits & (Intra | Pattern)))
        dct = readBits(1);
    *flags = bits;
    *dctType = dct;
    *type = mode;
    motion->count = count;
    motion->frameFormat = frame;
    motion->scale = scale;
    dual->enabled = dmv;
    return 0;
}

void rotatePictures() {
    if (pictureType == 3) outputPicture = bPicture;
    else {
        void *old = backwardPicture;
        void *next = forwardPicture;
        forwardPicture = old;
        backwardPicture = next;
        outputPicture = old;
    }
}

int nextSlice(int *address, int *increment) {
    skipToMpegStartCode();
    unsigned code = peekBits(32);
    if (code < 0x101 || code > 0x1af) {
        skipBits(32);
        return -1;
    }
    skipBits(32);
    readSliceHeader();
    *increment = readAddressIncrement();
    *address = ((code & 255) - 1) * macroblockWidth + *increment - 1;
    *increment = 1;
    return 1;
}

int nextPicture() {
    for (;;) {
        skipToMpegStartCode();
        switch (readBits(32)) {
        case 0x1b3: readSequenceHeader(); break;
        case 0x1b8: readGroupHeader(); break;
        case 0x100: readPictureHeader(); return 1;
        case 0x1b7: return 0;
        }
    }
}

void alignInputByte();
unsigned peekStartCode();
void skipByte();

} // namespace mpeg

void skipToMpegStartCode(void) {
    mpeg::alignInputByte();
    while (mpeg::peekStartCode() != 1) {
        mpeg::skipByte();
    }
}

namespace mpeg {

void readSequenceHeader() {
    horizontalSize = readBits(12);
    verticalSize = readBits(12);
    readBits(4); // aspect ratio
    readBits(4); // frame rate
    readBits(18); // bit rate
    skipBits(1);
    readBits(10);
    readBits(1);
    if (readBits(1)) loadIntraMatrix();
    if (readBits(1)) loadNonIntraMatrix();
    readExtensions();
}

void readGroupHeader() {
    readBits(1); // drop frame
    readBits(5); // hours
    readBits(6); // minutes
    skipBits(1);
    readBits(6); // seconds
    readBits(6); // pictures
    readBits(1); // closed GOP
    readBits(1); // broken link
    readExtensions();
}

void readPictureHeader() {
    readBits(10);
    pictureType = readBits(3);
    readBits(16);
    if (pictureType == 2 || pictureType == 3) {
        readBits(1);
        readBits(3);
    }
    if (pictureType == 3) {
        readBits(1);
        readBits(3);
    }
    while (readBits(1)) skipBits(8);
    readExtensions();
}

void readSliceHeader() {
    codingFlags.quantiserScale = readBits(5);
    readBits(1);
}

void readExtensions() {
    skipToMpegStartCode();
    unsigned code;
    while ((code = peekBits(32)) == 0x1b5 || code == 0x1b2) {
        skipBits(32);
        if (code != 0x1b5) {
            skipToMpegStartCode();
            continue;
        } else {
            switch (readBits(4)) {
            case 1: readSequenceExtension(); break;
            case 2: readSequenceDisplayExtension(); break;
            case 8: readPictureCodingExtension(); break;
            }
        }
        skipToMpegStartCode();
    }
}

void readSequenceExtension() {
    mpeg2 = 1;
    readBits(8); // profile and level
    progressiveSequence = readBits(1);
    readBits(2); // chroma format
    int width = readBits(2);
    int height = readBits(2);
    readBits(12);
    skipBits(1);
    readBits(8);
    readBits(1);
    readBits(2);
    readBits(5);
    horizontalSize = (width << 12) | (horizontalSize & 0xfff);
    verticalSize = (height << 12) | (verticalSize & 0xfff);
}

void readSequenceDisplayExtension() {
    readBits(3);
    if (readBits(1)) {
        readBits(8); // primaries
        readBits(8); // transfer characteristics
        readBits(8); // matrix coefficients
    }
    readBits(14);
    skipBits(1);
    readBits(14);
}

void readPictureCodingExtension() {
    motionCodes[0][0] = readBits(4);
    motionCodes[0][1] = readBits(4);
    motionCodes[1][0] = readBits(4);
    motionCodes[1][1] = readBits(4);
    int scale, vlc, scan;
    int precision = readBits(2);
    pictureStructure = readBits(2);
    topFieldFirst = readBits(1);
    framePredFrameDct = readBits(1);
    readBits(1); // concealment motion vectors
    scale = readBits(1);
    vlc = readBits(1);
    scan = readBits(1);
    readBits(1);
    readBits(1);
    readBits(1);
    if (readBits(1)) {
        readBits(1);
        readBits(3);
        readBits(1);
        readBits(7);
        readBits(8);
    }
    codingFlags.intraDcPrecision = precision;
    codingFlags.intraVlcFormat = vlc;
    codingFlags.qScaleType = scale;
    codingFlags.alternateScan = scan;
}

void readVector(MotionState *state, int *vector, int xBits, int yBits);

int readVectors(MotionState *state, int dir, int xBits, int yBits) {
    if (state->count == 1) {
        readVector(state, state->vectors[0][dir], xBits, yBits);
        state->vectors[1][dir][0] = state->vectors[0][dir][0];
        state->vectors[1][dir][1] = state->vectors[0][dir][1];
    } else {
        state->field[0][dir] = readBits(1);
        readVector(state, state->vectors[0][dir], xBits, yBits);
        state->field[1][dir] = readBits(1);
        readVector(state, state->vectors[1][dir], xBits, yBits);
    }
    return 0;
}

void readVector(MotionState *state, int *vector, int xBits, int yBits) {
    int scale = state->scale;
    DualPrime *dual = &state->dual;
    int code = readMotionCode();
    int residual = xBits && code ? readBits(xBits) : 0;
    updateMotionVector(vector, xBits, code, residual);
    if (dual->enabled) dual->x = readDifferential();
    code = readMotionCode();
    residual = yBits && code ? readBits(yBits) : 0;
    if (scale) vector[1] >>= 1;
    updateMotionVector(vector + 1, yBits, code, residual);
    if (scale) vector[1] <<= 1;
    if (dual->enabled) dual->y = readDifferential();
}

void updateMotionVector(int *predictor, int rSize, int code, int residual) {
    int limit = 16 << rSize;
    int value = *predictor;
    if (code > 0) {
        value += ((code - 1) << rSize) + residual + 1;
        if (value >= limit)
            value -= 2 * limit;
    } else if (code < 0) {
        value -= ((-code - 1) << rSize) + residual + 1;
        if (value < -limit)
            value += 2 * limit;
    }
    *predictor = value;
}

void compensateMotion(MotionState *motion, int flags, int column, int row) {
    int x = column << 4, y = row << 4;
    int average = 0;
    loadBlock(blockBuffer, outputPicture, x, y);
    if ((flags & Forward) || pictureType == 2) {
        predictBlock(backwardPicture, x, y, motion->vectors[0][0][0], motion->vectors[0][0][1], 0);
        average = 1;
    }
    if (flags & Backward)
        predictBlock(forwardPicture, x, y, motion->vectors[0][1][0], motion->vectors[0][1][1], average);
    storeBlock(blockBuffer, outputPicture, x, y);
}

void predictBlock(void *picture, int x, int y, int dx, int dy, int average) {
    loadReference(predictionBuffer, picture, x, y, dx, dy);
    predictLuma(blockBuffer, predictionBuffer, x, y, dx, dy, average);
    dx >>= 1;
    dy >>= 1;
    x >>= 1;
    y >>= 1;
    predictChroma(blockBuffer + 256, predictionBuffer + 1024, x, y, dx, dy, average);
    predictChroma(blockBuffer + 320, predictionBuffer + 1280, x, y, dx, dy, average);
}

} // namespace mpeg
