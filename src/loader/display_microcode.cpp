#include "loader/display_state.h"

namespace Display {

unsigned char microcode[15784] __attribute__((aligned(16))) = {
#include "content/display_vu1.inc"
};

unsigned char vu0Microcode[920] __attribute__((section(".rdata"), aligned(16))) = {
#include "content/display_vu0.inc"
};

} // namespace Display
