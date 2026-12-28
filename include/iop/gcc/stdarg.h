#ifndef STDARG_H
#define STDARG_H

typedef char *va_list;

#define __va_rounded_size(TYPE) \
    (((sizeof(TYPE) + sizeof(int) - 1) / sizeof(int)) * sizeof(int))

#define va_start(AP, LASTARG) \
    ((AP) = (char *)__builtin_next_arg(LASTARG))

#define va_arg(AP, TYPE) \
    ((TYPE *)(void *)((AP) = (char *)((((unsigned int)(AP) + \
                                        __va_rounded_size(TYPE) - 1) & \
                                       -(unsigned int)__va_rounded_size(TYPE)) + \
                                      __va_rounded_size(TYPE))))[-1]

#define va_end(AP) ((void)0)

#endif /* STDARG_H */
