#ifndef CORE_SYSTEM_PATTERN_CIPHER_H
#define CORE_SYSTEM_PATTERN_CIPHER_H

// SAFER SK-64 block cipher: byte logarithm/exponent tables and an expanded key.
struct PatternTables {
    unsigned char logTable[256];
    unsigned char expTable[256];
};

struct PackedPattern {
    unsigned char count;
    unsigned char data[216];
};

PatternTables *initPatternTables(PatternTables *tables);

extern "C" {
PackedPattern *initializePackedPattern(PackedPattern *pattern, const void *tables,
                                       const unsigned char *first, const unsigned char *second,
                                       unsigned rounds);
PackedPattern *assignPackedPattern(PackedPattern *dest, const PackedPattern *source);
}

void encryptBlock(unsigned char *out, const unsigned char *in, const PatternTables *tables,
                  const PackedPattern *pattern);
void decryptBlock(unsigned char *out, const unsigned char *in, const PatternTables *tables,
                  const PackedPattern *pattern);

struct PatternCipher {
    const PatternTables *tables;
    const PackedPattern *pattern;

    void encrypt(unsigned char *data, unsigned size) const;
    void decrypt(unsigned char *data, unsigned size) const;
};

#endif
