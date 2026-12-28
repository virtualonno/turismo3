#include "loader/display_state.h"

namespace Display {

unsigned char microcode[15784] __attribute__((aligned(16))) = {
#include "vu1_microcode.inc"
};

unsigned char vu0Microcode[920] __attribute__((section(".rdata"), aligned(16))) = {
#include "vu0_microcode.inc"
};

} // namespace Display
