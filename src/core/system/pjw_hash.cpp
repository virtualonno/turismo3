#include "core/system/pjw_hash.h"

unsigned int pjwHashString(const unsigned char *str) {
    unsigned int hash = 0;
    unsigned char ch;
    while ((ch = *str++) != 0) {
        hash = (hash << 4) + ch;
        unsigned int high = hash & 0xf0000000u;
        if (high != 0) {
            hash ^= high >> 24;
        }
        hash &= ~high;
    }
    return hash;
}

unsigned int pjwHashBytes(const unsigned char *data, unsigned int len) {
    const unsigned char *end = data + len;
    unsigned int hash = 0;
    while (data < end) {
        hash = (hash << 4) + *data++;
        unsigned int high = hash & 0xf0000000u;
        if (high != 0) {
            hash ^= high >> 24;
        }
        hash &= ~high;
    }
    return hash;
}
