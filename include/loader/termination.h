#ifndef GT3_LOADER_TERMINATION_H
#define GT3_LOADER_TERMINATION_H

/* The loader supplies its own signal and process termination hooks. */
extern int raise(int) __asm__("loaderBreakpoint2");
extern void _exit(int) __asm__("exitProcess");

#endif
