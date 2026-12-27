/* The pad DMA record libpad shares with padman.irx. padman sends one 128-byte
 * frame per open port at a time, alternating between the two frames of the
 * buffer given to scePadPortOpen; libpad reads the one with the higher count. */
#ifndef _LIBPAD_DMA_H_
#define _LIBPAD_DMA_H_

typedef struct {
    unsigned char report[32];
    unsigned char actDirect[8];       /* six bytes from scePadSetActDirect */
    unsigned char actAlign[8];        /* likewise from scePadSetActAlign */
    unsigned char actuators[4][4];
    unsigned char combinations[4][4];
    unsigned short modeTbl[4];
    int count;
    int errorCount;                   /* failed controller polls */
    int reportSize;                   /* 32 when reportValid is set, else 0 */
    unsigned char modeOk;
    unsigned char modeCurId;
    unsigned char model;              /* DualShock 2 is >= 2; below 2, padman refuses button info */
    unsigned char reportValid;        /* the last poll returned a pad report */
    unsigned char nModeTbl;
    unsigned char modeCurOffs;
    unsigned char nActuators;
    unsigned char nCombinations;
    unsigned char pad3;
    unsigned char reqModeOffs;        /* from scePadSetMainMode */
    unsigned char reqModeLock;
    unsigned char actDirectSize;
    unsigned char state;              /* scePadState* */
    unsigned char reqState;           /* scePadReqState* */
    unsigned char ok;
    unsigned char pad4[2];
    unsigned char buttonInfo[4];      /* from scePadSetButtonInfo */
    unsigned char buttonMask[4];      /* 18 bits set: pressure mode available */
    unsigned char pad5[3];
} PadFrame;

#endif /* _LIBPAD_DMA_H_ */
