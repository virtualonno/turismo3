#include "core/movie/ipu_dma.h"
#include "core/movie/ipu_tables.h"
#include <eetypes.h>

namespace mpeg {

unsigned threshold0 __attribute__((section(".sbss"))), threshold1 __attribute__((section(".sbss")));

inline void pushFifo(u_long128 value) {
    volatile u_long128 *fifo = IPU_IN_FIFO;
    *fifo = value;
    (void)*fifo;
    EE_SYNC_L();
}

void loadDefaultIntra();
void loadDefaultNonIntra();

void resetBitstream() {
    writeRegister(IPU_CTRL, 0x40000000);
    waitForIdle();
    ipuCommand(0);
    waitForIdle();
    loadDefaultIntra();
    loadDefaultNonIntra();
    pushFifo(vectorTable[0]);
    pushFifo(vectorTable[1]);
    ipuCommand(0x60000000);
    waitForIdle();
    unsigned command = 0x90000000;
    command |= threshold0 & 511;
    command |= (threshold1 << 16) & 0x1ff0000;
    ipuCommand(command);
    waitForIdle();
    writeRegister(IPU_CTRL, 0x40000000);
    waitForIdle();
    ipuCommand(0);
    waitForIdle();
}

inline void readMatrix(unsigned command) {
    waitForIdle();
    ipuCommand(command);
    while ((int)*IPU_CTRL < 0) {
        command = *IPU_BP;
        if (((command >> 8) & 15) == 0) refillIpu();
    }
}

void loadIntraMatrix() {
    refillIpu();
    readMatrix(0x50000000);
}

void loadNonIntraMatrix() {
    refillIpu();
    readMatrix(0x58000000);
}

void loadDefaultIntra() {
    waitForIdle();
    pushFifo(quantMatrices[0]);
    pushFifo(quantMatrices[1]);
    pushFifo(quantMatrices[2]);
    pushFifo(quantMatrices[3]);
    waitForIdle();
    ipuCommand(0x50000000);
    waitForIdle();
}

void loadDefaultNonIntra() {
    waitForIdle();
    u_long128 fill = quantMatrices[4];
    pushFifo(fill);
    pushFifo(fill);
    pushFifo(fill);
    pushFifo(fill);
    waitForIdle();
    ipuCommand(0x58000000);
    waitForIdle();
}


} // namespace mpeg

// Default MPEG-2 intra (4 rows) and non-intra (1 row) 8x8 quantization matrices.
static unsigned char quantMatricesData[5][16] __attribute__((aligned(16))) = {
    { 0x08, 0x10, 0x10, 0x13, 0x10, 0x13, 0x16, 0x16, 0x16, 0x16, 0x16, 0x16, 0x1a, 0x18, 0x1a, 0x1b },
    { 0x1b, 0x1b, 0x1a, 0x1a, 0x1a, 0x1a, 0x1b, 0x1b, 0x1b, 0x1d, 0x1d, 0x1d, 0x22, 0x22, 0x22, 0x1d },
    { 0x1d, 0x1d, 0x1b, 0x1b, 0x1d, 0x1d, 0x20, 0x20, 0x22, 0x22, 0x25, 0x26, 0x25, 0x23, 0x23, 0x22 },
    { 0x23, 0x26, 0x26, 0x28, 0x28, 0x28, 0x30, 0x30, 0x2e, 0x2e, 0x38, 0x38, 0x3a, 0x45, 0x45, 0x53 },
    { 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10 },
};
// Default 16-entry RGB555 palette for IPU vector quantization.
static unsigned short vectorTableData[2][8] __attribute__((aligned(16))) = {
    { 0x0000, 0x0421, 0x0842, 0x03e0, 0x1084, 0x14a5, 0x18c6, 0x1ce7 },
    { 0x001f, 0x2529, 0x294a, 0x7c00, 0x318c, 0x35ad, 0x7fff, 0x39ce },
};
__asm__(".globl _4mpeg$quantMatrices\n_4mpeg$quantMatrices = quantMatricesData\n"
        ".globl _4mpeg$vectorTable\n_4mpeg$vectorTable = vectorTableData\n");
