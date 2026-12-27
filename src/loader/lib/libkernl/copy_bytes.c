#include <eetypes.h>

/* Installed as system call 0x5a, so that kInitPatch can write kernel memory. */
int _kCopyBytes(u_int *dst, const u_int *src, u_int size)
{
    u_int words = size >> 2;
    u_int i;
    for (i = 0; i < words; ++i)
        *dst++ = *src++;
    return 0;
}
