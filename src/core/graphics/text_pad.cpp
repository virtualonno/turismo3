#include <string.h>

/* Emits a string in its field. Bytes above 127 start a two-byte character. */
int putPaddedString(int (*put)(int), int flags, int width, int precision, const char *str) {
    const unsigned char *s = (const unsigned char *)str;
    int count = 0;
    int right = 0, left = 0;
    int length = strlen(str);
    int i, c;
    if (precision >= 0) length = precision < length ? precision : length;
    width -= length;
    if (width < 0) width = 0;
    int alignLeft = flags & 1;
    if (!alignLeft) left = width;
    else right = width;
    c = flags & 4 ? '0' : ' ';
    for (i = 0; i < left; ++i) {
        if (put(c) < 0) return -1;
        ++count;
    }
    for (i = 0; i < length; ++i) {
        c = *s++;
        if (c & 0x80) {
            c = (c << 8) + *s++;
            ++count;
            ++i;
        }
        if (put(c) < 0) return -1;
        ++count;
    }
    for (i = 0; i < right; ++i) {
        if (put(' ') < 0) return -1;
        ++count;
    }
    return count;
}
