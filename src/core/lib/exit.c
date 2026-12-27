#include "core/lib/kernel.h"

/* crt0's exit stub: the status is dropped and the kernel is told 0. */
void _exit(int status) {
    _Exit(0);
}
