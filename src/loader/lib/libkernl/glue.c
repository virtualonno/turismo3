/* The loader uses the private spelling of the EE exit syscall. */
#define Exit _Exit
#include "lib/libkernl/glue.c"
