#ifndef CORE_MOVIE_IPU_H
#define CORE_MOVIE_IPU_H

#include <eekernel.h>
#include <eeregs.h>

namespace mpeg {

// Read back each register before synchronizing the EE load/store pipe.
inline void writeRegister(volatile unsigned *reg, unsigned value) {
    *reg = value;
    (void)*reg;
    EE_SYNC_L();
}

inline void ipuCommand(unsigned command) {
    writeRegister((volatile unsigned *)IPU_CMD, command);
}

void waitForIpu();
void refillIpu();
unsigned peekStartCode();
void skipByte();
int readMotionCode();
int readDifferential();

} // namespace mpeg

#endif
