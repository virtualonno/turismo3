#ifndef CORE_SYSTEM_UNALIGNED_WORD_H
#define CORE_SYSTEM_UNALIGNED_WORD_H

/* Loads a word from any byte address. */
static inline unsigned loadUnalignedWord(const void *source) {
    const char *bytes = (const char *)source;
    unsigned value;
    __asm__ __volatile__("lwl %0, %1" : "=r"(value) : "m"(bytes[3]));
    __asm__ __volatile__("lwr %0, %1" : "=r"(value) : "m"(bytes[0]), "0"(value));
    return value;
}

#endif
