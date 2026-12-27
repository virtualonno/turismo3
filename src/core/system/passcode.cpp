#include "gt3/compiler.h"
#include "core/record_block.h"
#include "core/system/clock_words.h"
#include "core/system/passcode.h"
#include "core/system/pattern_cipher.h"
#include <string.h>

void storePackedField(unsigned char *data, unsigned offset, unsigned value, unsigned size);

struct PatternHash {
    const PatternTables *tables;
    RecordBlock digest;
    unsigned char buffer[8];
    unsigned count;

    PatternHash(const PatternTables *tables);
    void process(const unsigned char *block);
    void append(const void *data, unsigned size);
    void finish();
};

static inline void copyBytes(void *to, const void *from, unsigned size) { memcpy(to, from, size); }

struct RecordFields {
    unsigned char reserved;
    unsigned char data[10];
};

struct Passcode {
    unsigned char reserved;
    unsigned char data[12];
    PatternTables tables;

    Passcode(const RecordFields &fields, const char *text);
};

static const unsigned char passcodeKey[16] = { 196, 39, 135, 100, 6, 228, 167, 6, 134, 38, 38, 6, 100, 135, 39, 170 };
int formatDecimal(char *text, unsigned capacity, const unsigned char *data, unsigned size, int fill);

#define STORE_FIELD(packed, offset, value, size) \
    do { \
        storePackedField((packed).data, offset, value, size); \
    } while (0)

namespace GZIP {

unsigned crc32(const unsigned char *data, unsigned size);

} // namespace GZIP

RecordBlock::RecordBlock() {
    memset(low, 0, sizeof(*this));
}

RecordBlock::RecordBlock(const RecordBlock &source) {
    memcpy(low, source.low, sizeof(*this));
}

RecordBlock &RecordBlock::operator=(const RecordBlock &source) {
    memcpy(low, source.low, sizeof(*this));
    return *this;
}

PatternHash::PatternHash(const PatternTables *source) : tables(source) {
    count = 0;
    memset(buffer, 0, sizeof(buffer));
}

// Abreast Davies-Meyer: each half is keyed by the message block and the other half.
void PatternHash::process(const unsigned char *block) {
    unsigned char mixed[8];
    PackedPattern pattern;
    initializePackedPattern(&pattern, tables, digest.high, block, 10);
    encryptBlock(mixed, digest.low, tables, &pattern);
    PackedPattern next;
    initializePackedPattern(&next, tables, block, digest.low, 10);
    assignPackedPattern(&pattern, &next);
    for (unsigned i = 0; i < 8; ++i) {
        digest.low[i] ^= mixed[i];
        mixed[i] = ~digest.high[i];
    }
    encryptBlock(mixed, mixed, tables, &pattern);
    for (unsigned i = 0; i < 8; ++i) digest.high[i] ^= mixed[i];
}

void PatternHash::append(const void *source, unsigned size) {
    const unsigned char *data = (const unsigned char *)source;
    if (count) {
        unsigned room = 8 - count;
        if (size < room) {
            memcpy(buffer + count, data, size);
            count += size;
            return;
        }
        memcpy(buffer + count, data, room);
        data += room;
        process(buffer);
        size -= room;
        count = 0;
    }
    unsigned blocks = size >> 3;
    // Every pass hashes the same leading block; the pointer only moves on afterwards.
    for (unsigned i = 0; i < blocks; ++i) process(data);
    data += blocks * 8;
    size -= blocks * 8;
    if (size) {
        memcpy(buffer, data, size);
        count = size;
    }
}

void PatternHash::finish() {
    if (count) {
        memset(buffer + count, 0, 8 - count);
        process(buffer);
        count = 0;
    }
}

// Salted by the clock, so the same text hashes differently each time.
unsigned hashText(const PatternTables *tables, const char *text) {
    PatternHash hash(tables);
    unsigned time = gameClock::lowWord();
    hash.append(&time, sizeof(time));
    if (text) hash.append(text, strlen(text));
    hash.finish();
    return (hash.digest.low[0] ^ hash.digest.low[4] ^
            hash.digest.high[0] ^ hash.digest.high[4]) |
           (hash.digest.low[1] ^ hash.digest.low[5] ^
            hash.digest.high[1] ^ hash.digest.high[5]) << 8 |
           (hash.digest.low[2] ^ hash.digest.low[6] ^
            hash.digest.high[2] ^ hash.digest.high[6]) << 16 |
           (hash.digest.low[3] ^ hash.digest.low[7] ^
            hash.digest.high[3] ^ hash.digest.high[7]) << 24;
}

Passcode::Passcode(const RecordFields &fields, const char *text) {
    copyBytes(data, fields.data, 10);
    memset(data + 10, 0, 2);
    initPatternTables(&tables);
    memset(data, 0, 12);
    copyBytes(data + 2, fields.data, 10);
    unsigned salt = hashText(&tables, text);
    salt ^= salt >> 16;
    salt ^= salt >> 8;
    salt ^= salt >> 4;
    storePackedField(data, 0, salt & 15, 4);
    unsigned crc = GZIP::crc32(data, 12);
    storePackedField(data, 4, (crc ^ (crc >> 12) ^ (crc >> 24)) & 0xfff, 12);
    PatternCipher cipher;
    PackedPattern pattern;
    initializePackedPattern(&pattern, &tables, passcodeKey, passcodeKey + 8, 13);
    cipher.tables = &tables;
    cipher.pattern = &pattern;
    cipher.encrypt(data, 12);
}

extern "C" void coreEmptyHookSix(void) {
}

extern "C" void coreEmptyHookSeven(void) {
}

int PasscodeRecord::operator==(const PasscodeRecord &o) const {
    return fields[0] == o.fields[0] && fields[1] == o.fields[1] && fields[2] == o.fields[2] &&
           fields[3] == o.fields[3] && fields[4] == o.fields[4] && fields[5] == o.fields[5] &&
           fields[6] == o.fields[6] && fields[7] == o.fields[7] && fields[8] == o.fields[8] &&
           fields[9] == o.fields[9];
}

ee_u64 passcodeCheckEnabled(void) {
    return 1;
}

// Packs a record into a ten-byte passcode and prints it as a zero-padded decimal number.
// A full-width passcode replaces its first digit with a checksum of the others.
void formatPasscode(const PasscodeRecord &record, char *text, unsigned width) {
    RecordFields packed;
    memset(packed.data, 0, 10);
    STORE_FIELD(packed, 0, record.fields[0], 5);
    STORE_FIELD(packed, 5, record.fields[1], 9);
    STORE_FIELD(packed, 14, record.fields[2], 8);
    STORE_FIELD(packed, 22, record.fields[3], 1);
    STORE_FIELD(packed, 23, record.fields[4], 12);
    STORE_FIELD(packed, 35, record.fields[5], 12);
    STORE_FIELD(packed, 47, record.fields[6], 3);
    STORE_FIELD(packed, 50, record.fields[7], 22);
    STORE_FIELD(packed, 72, record.fields[8], 4);
    STORE_FIELD(packed, 76, record.fields[9], 4);
    Passcode passcode(packed, 0);
    unsigned length = formatDecimal(text, width, passcode.data, 12, '0');
    if (width >= 30) {
        unsigned checksum = 0xffffffff;
        for (unsigned i = 1; i < length; ++i) checksum = checksum * 3 + text[i];
        text[0] = checksum % 10 | '0';
    }
}
