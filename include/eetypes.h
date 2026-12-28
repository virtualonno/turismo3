/* Clean-room PlayStation 2 Emotion Engine base types. */
#ifndef _PS2SDK_EETYPES_H
#define _PS2SDK_EETYPES_H

#ifndef _SYS_TYPES_H
typedef unsigned char u_char;
typedef unsigned short u_short;
typedef unsigned int u_int;
#if defined(__SIZEOF_LONG__) && __SIZEOF_LONG__ == 4
typedef unsigned long long u_long;
#else
typedef unsigned long u_long;
#endif
#endif

typedef unsigned int u_long128 __attribute__((mode(TI)));
typedef int long128 __attribute__((mode(TI)));
typedef unsigned int uint128_t __attribute__((mode(TI)));

#ifndef NULL
#define NULL ((void *)0)
#endif

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#endif /* _PS2SDK_EETYPES_H */
