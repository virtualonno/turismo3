#ifndef CORE_MOVIE_MACROBLOCK_H
#define CORE_MOVIE_MACROBLOCK_H

#include "core/movie/block_prediction.h"
#include "core/movie/picture.h"

void skipToMpegStartCode();

namespace mpeg {

enum MacroblockType {
    Intra = 1, Pattern = 2, Backward = 4, Forward = 8, Quant = 16
};

struct DualPrime { int enabled, x, y; };
struct MotionState {
    int scale, frameFormat, count, type, skippedType;
    DualPrime dual;
    int reserved[4];
    int vectors[2][2][2];
    int field[2][2];
};

struct CodingFlags {
    void *block;
    int flags, pictureType, dctType;
    unsigned quantiserScale, alternateScan, intraDcPrecision, intraVlcFormat, qScaleType;
    int resetDc;
};
extern CodingFlags codingFlags;
extern int motionCodes[2][2];
extern int pictureStructure, framePredFrameDct;
extern int macroblockWidth, macroblockHeight;
extern unsigned char *predictionBuffer, *blockBuffer;

int readAddressIncrement();
int nextSlice(int *address, int *increment);
int readMacroblockType(int type);
int readMacroblockModes(int *flags, int *dctType, MotionState *motion);
int readVectors(MotionState *motion, int direction, int xBits, int yBits);
int decodeBlock(CodingFlags *params);
void compensateMotion(MotionState *motion, int flags, int column, int row);
void writeBlock(unsigned char *dest, void *block, int add);
int decodeMacroblocks(int count);

void loadReference(unsigned char *, void *, int, int, int, int);
void loadBlock(unsigned char *, void *, int, int);
void storeBlock(unsigned char *, void *, int, int);

} // namespace mpeg

#endif
