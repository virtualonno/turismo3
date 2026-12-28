#ifndef IOP_SYSCLIB_H
#define IOP_SYSCLIB_H

#include "iop/types.h"

typedef int jmp_buf[12];

#define _CTYPE_D     0x04
#define _CTYPE_PRINT 0x97

extern int setjmp(jmp_buf env);
extern void longjmp(jmp_buf env, int val);
extern unsigned char look_ctype_table(int c);
extern void *memcpy(void *dst, const void *src, size_t n);
extern void *memmove(void *dst, const void *src, size_t n);
extern void *memset(void *s, int c, size_t n);
extern void bcopy(const void *src, void *dst, size_t n);
extern void bzero(void *dst, size_t n);
extern int sprintf(char *buf, const char *fmt, ...);
extern char *strcat(char *dst, const char *src);
extern int strcmp(const char *s1, const char *s2);
extern char *strcpy(char *dst, const char *src);
extern size_t strlen(const char *s);
extern int strncmp(const char *s1, const char *s2, size_t n);
extern char *strncpy(char *dst, const char *src, size_t n);
extern long strtol(const char *nptr, char **endptr, int base);

#define isdigit(c) (look_ctype_table(c) & _CTYPE_D)
#define isprint(c) ((look_ctype_table(c) & _CTYPE_PRINT) != 0)

#endif /* IOP_SYSCLIB_H */
