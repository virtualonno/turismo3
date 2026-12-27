#ifndef CORE_MENU_INTERRUPT_LOCK_H
#define CORE_MENU_INTERRUPT_LOCK_H

// Menu lists and wake-up timers use the early EE kernel EI intrinsic.
#include_next <eekernel.h>

extern "C" int disableInterrupts();

#endif
