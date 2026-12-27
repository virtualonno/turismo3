#ifndef GT3_CORE_LIB_PDISTD_HEAP_H
#define GT3_CORE_LIB_PDISTD_HEAP_H

#include <stddef.h>

/* Bind the C runtime's allocator calls directly to the pdistd heap. */
#ifdef __cplusplus
extern "C" {
#endif

extern void *malloc(size_t size) __asm__("malloc__6pdistdUi");
extern void free(void *ptr) __asm__("free__6pdistdPv");

#ifdef __cplusplus
}
#endif

#endif
