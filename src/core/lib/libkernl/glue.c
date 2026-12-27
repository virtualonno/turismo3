/* CORE uses the private spelling of the EE exit syscall, as the loader does. */
#define Exit _Exit
#include "lib/libkernl/glue.c"
