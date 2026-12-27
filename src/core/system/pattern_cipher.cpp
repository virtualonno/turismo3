#include "core/system/pattern_cipher.h"
#include <string.h>

static inline unsigned char rol8(int x, int n) {
    return (unsigned char)((x << n) | (x >> (8 - n)));
}

static inline unsigned char patternBias(const PatternTables *tables, unsigned int index) {
    return tables->expTable[tables->expTable[index & 0xff]];
}

// The count occupies byte zero of the packed schedule.
static inline unsigned patternByte(const PackedPattern *pattern, unsigned pos) {
    return ((const unsigned char *)pattern)[pos];
}

static inline unsigned patternExp(const PatternTables *tables, unsigned x) {
    return tables->expTable[x & 0xff];
}

static inline unsigned patternLog(const PatternTables *tables, unsigned x) {
    return tables->logTable[x & 0xff];
}

#define PHT(x, y) do { y += x; x += y; } while (0)
#define IPHT(x, y) do { x -= y; y -= x; } while (0)

void packPattern(PackedPattern *out, const void *tablesPtr, const unsigned char *key0, const unsigned char *key1, unsigned rounds);

PatternTables *initPatternTables(PatternTables *tables) {
    memset(tables->expTable, 0, 256);
    unsigned int val = 1;
    memset(tables->logTable, 0, 256);
    for (unsigned int i = 0; i < 256; ++i) {
        unsigned char b = (unsigned char)val;
        tables->expTable[i] = b;
        tables->logTable[b] = (unsigned char)i;
        val = (val * 45) % 257;
    }
    return tables;
}

PackedPattern *initializePackedPattern(PackedPattern *pattern, const void *source, unsigned count) {
    unsigned char blank[8];
    memset(blank, 0, sizeof(blank));
    packPattern(pattern, source, blank, blank, count);
    return pattern;
}

PackedPattern *initializePackedPattern(PackedPattern *pattern, const void *source,
                                       const unsigned char *first, unsigned count) {
    unsigned char blank[8];
    memset(blank, 0, sizeof(blank));
    packPattern(pattern, source, first, blank, count);
    return pattern;
}

extern "C" {
PackedPattern *initializePackedPattern(PackedPattern *pattern, const void *source,
                                       const unsigned char *first, const unsigned char *second, unsigned count) {
    packPattern(pattern, source, first, second, count);
    return pattern;
}

PackedPattern *copyPackedPattern(PackedPattern *dest, const PackedPattern *source) {
    *dest = *source;
    return dest;
}

PackedPattern *assignPackedPattern(PackedPattern *dest, const PackedPattern *source) {
    *dest = *source;
    return dest;
}
}

void packPattern(PackedPattern *out, const void *tablesPtr,
                 const unsigned char *key0, const unsigned char *key1, unsigned rounds) {
    const PatternTables *tables = (const PatternTables *)tablesPtr;
    unsigned char k0[9];
    unsigned char k1[9];
    unsigned char *dst = (unsigned char *)out;
    memset(out, 0, sizeof(*out));
    memset(k0, 0, sizeof(k0));
    memset(k1, 0, sizeof(k1));

    if (rounds > 13)
        rounds = 13;
    out->count = (unsigned char)rounds;
    unsigned int pos = 1;

    for (unsigned int i = 0; i < 8; ++i) {
        unsigned char b0 = rol8(key0[i], 5);
        unsigned char b1 = key1[i];
        k0[i] = b0;
        dst[pos++] = b1;
        k0[8] ^= b0;
        k1[i] = b1;
        k1[8] ^= b1;
    }

    for (unsigned int r = 1; r <= rounds; ++r) {
        for (unsigned int i = 0; i < 9; ++i) {
            k0[i] = rol8(k0[i], 6);
            k1[i] = rol8(k1[i], 6);
        }
        for (unsigned int i = 0; i < 8; ++i) {
            dst[pos++] = (unsigned char)(k0[(i + 2 * r - 1) % 9] + patternBias(tables, 18 * r + i + 1));
        }
        for (unsigned int i = 0; i < 8; ++i) {
            dst[pos++] = (unsigned char)(k1[(i + 2 * r) % 9] + patternBias(tables, 18 * r + i + 10));
        }
    }

    memset(k0, 0, sizeof(k0));
    memset(k1, 0, sizeof(k1));
}

void encryptBlock(unsigned char *out, const unsigned char *in, const PatternTables *tables,
                  const PackedPattern *pattern) {
    unsigned rounds = pattern->count;
    if (rounds > 13)
        rounds = 13;
    unsigned char a = in[0], b = in[1], c = in[2], d = in[3];
    unsigned char e = in[4], f = in[5], g = in[6], h = in[7];
    unsigned pos = 1;
    for (unsigned i = 0; i < rounds; ++i) {
        a ^= patternByte(pattern, pos);
        b += patternByte(pattern, pos + 1);
        c += patternByte(pattern, pos + 2);
        d ^= patternByte(pattern, pos + 3);
        e ^= patternByte(pattern, pos + 4);
        f += patternByte(pattern, pos + 5);
        g += patternByte(pattern, pos + 6);
        h ^= patternByte(pattern, pos + 7);
        a = patternExp(tables, a) + patternByte(pattern, pos + 8);
        b = patternLog(tables, b) ^ patternByte(pattern, pos + 9);
        c = patternLog(tables, c) ^ patternByte(pattern, pos + 10);
        d = patternExp(tables, d) + patternByte(pattern, pos + 11);
        e = patternExp(tables, e) + patternByte(pattern, pos + 12);
        f = patternLog(tables, f) ^ patternByte(pattern, pos + 13);
        g = patternLog(tables, g) ^ patternByte(pattern, pos + 14);
        h = patternExp(tables, h) + patternByte(pattern, pos + 15);
        PHT(a, b); PHT(c, d); PHT(e, f); PHT(g, h);
        PHT(a, c); PHT(e, g); PHT(b, d); PHT(f, h);
        PHT(a, e); PHT(b, f); PHT(c, g); PHT(d, h);
        unsigned char t = b;
        b = e; e = c; c = t;
        t = d;
        d = f; f = g; g = t;
        pos += 16;
    }
    a ^= patternByte(pattern, pos);
    b += patternByte(pattern, pos + 1);
    c += patternByte(pattern, pos + 2);
    d ^= patternByte(pattern, pos + 3);
    e ^= patternByte(pattern, pos + 4);
    f += patternByte(pattern, pos + 5);
    g += patternByte(pattern, pos + 6);
    h ^= patternByte(pattern, pos + 7);
    out[0] = a; out[1] = b; out[2] = c; out[3] = d;
    out[4] = e; out[5] = f; out[6] = g; out[7] = h;
}

void decryptBlock(unsigned char *out, const unsigned char *in, const PatternTables *tables,
                  const PackedPattern *pattern) {
    unsigned rounds = pattern->count;
    if (rounds > 13)
        rounds = 13;
    unsigned char a = in[0], b = in[1], c = in[2], d = in[3];
    unsigned char e = in[4], f = in[5], g = in[6], h = in[7];
    unsigned pos = (rounds * 16) | 8;
    h ^= patternByte(pattern, pos);
    g -= patternByte(pattern, pos - 1);
    f -= patternByte(pattern, pos - 2);
    e ^= patternByte(pattern, pos - 3);
    d ^= patternByte(pattern, pos - 4);
    c -= patternByte(pattern, pos - 5);
    b -= patternByte(pattern, pos - 6);
    a ^= patternByte(pattern, pos - 7);
    pos -= 8;
    for (unsigned i = 0; i < rounds; ++i) {
        unsigned char t = e;
        e = b; b = c; c = t;
        t = f;
        f = d; d = g; g = t;
        IPHT(a, e); IPHT(b, f); IPHT(c, g); IPHT(d, h);
        IPHT(a, c); IPHT(e, g); IPHT(b, d); IPHT(f, h);
        IPHT(a, b); IPHT(c, d); IPHT(e, f); IPHT(g, h);
        h -= patternByte(pattern, pos);
        g ^= patternByte(pattern, pos - 1);
        f ^= patternByte(pattern, pos - 2);
        e -= patternByte(pattern, pos - 3);
        d -= patternByte(pattern, pos - 4);
        c ^= patternByte(pattern, pos - 5);
        b ^= patternByte(pattern, pos - 6);
        a -= patternByte(pattern, pos - 7);
        h = patternLog(tables, h) ^ patternByte(pattern, pos - 8);
        g = patternExp(tables, g) - patternByte(pattern, pos - 9);
        f = patternExp(tables, f) - patternByte(pattern, pos - 10);
        e = patternLog(tables, e) ^ patternByte(pattern, pos - 11);
        d = patternLog(tables, d) ^ patternByte(pattern, pos - 12);
        c = patternExp(tables, c) - patternByte(pattern, pos - 13);
        b = patternExp(tables, b) - patternByte(pattern, pos - 14);
        a = patternLog(tables, a) ^ patternByte(pattern, pos - 15);
        pos -= 16;
    }
    out[0] = a; out[1] = b; out[2] = c; out[3] = d;
    out[4] = e; out[5] = f; out[6] = g; out[7] = h;
}

// Buffers need not be a multiple of eight bytes: the blocks overlap, one byte apart.
void PatternCipher::encrypt(unsigned char *data, unsigned size) const {
    unsigned char *p = data, *last = p + size - 8;
    for (; p <= last; ++p) encryptBlock(p, p, tables, pattern);
}

// Undoes encrypt, so it walks back from the last block.
void PatternCipher::decrypt(unsigned char *data, unsigned size) const {
    for (unsigned char *p = data + size - 8; p >= data; --p) decryptBlock(p, p, tables, pattern);
}
