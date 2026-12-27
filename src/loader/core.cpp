#include "loader/inflate.h"
#include "loader/core.h"
#include "loader/bigint.h"
#include "loader/sha512.h"
#include <string.h>

namespace pdistd {
int waitVBlank(int count);
}

extern "C" void loaderCoreNoopFirst(void) {}

extern "C" void loaderCoreNoopSecond(void) {}

ImageLoader::Source::~Source() {
    delete file;
}

static inline unsigned int read32(const unsigned char *p) {
    return (p[0] | ((unsigned int)p[3] << 24)) | ((p[2] << 16) | (p[1] << 8));
}

static inline unsigned int read16(const unsigned char *p) {
    return p[0] | (p[1] << 8);
}

void Boot::CoreImage::unpack() {
    if (unpacked.size())
        return;
    unpacked.resize(read32(source->begin() + 2));
    GZIP::InflateBase stream;
    unsigned char *output = unpacked.begin();
    stream.setInput(source->begin() + 6, source->size() - 6);
    stream.setOutput(output);
    stream.inflate(1);
    const unsigned char *p = unpacked.begin();
    modulusSize = read16(p);
    modulus = p + 2;
    signatureSize = read16(p + (modulusSize + 2));
    signature = modulus + (modulusSize + 2);
    payloadSize = unpacked.size() - ((modulusSize + 2) + (signatureSize + 2));
    payload = p + (modulusSize + 4 + signatureSize);
}

BigInt payloadDigest(const unsigned char *data, unsigned int size) {
    SHA512::Word digest[8];
    SHA512::Context hash;
    hash.update(data, size);
    hash.finish(digest);
    unsigned char bytes[64];
    SHA512::writeDigest(bytes, digest);
    return BigInt(new BigIntBody(bytes, sizeof(bytes)));
}

static inline int compare(const BigInt &lhs, const BigInt &rhs) {
    if (lhs.isZero())
        return -rhs.sign();
    if (rhs.isZero())
        return lhs.sign();
    const BigIntBody &right = *rhs.ptr;
    return lhs.ptr->compare(right);
}

// Each disc region uses a different public exponent for the CORE.GT3 signature.
bool Boot::CoreImage::verify() {
    unpack();
    BigInt expected = modularPower(BigInt(signature, signatureSize),
                                  BigInt(publicExponent),
                                  BigInt(modulus, modulusSize));
    BigInt actual = payloadDigest(payload, payloadSize);
    return compare(expected, actual) == 0;
}

void *Boot::CoreImage::load() {
    pdistd::waitVBlank(0);
    if (!verify())
        return 0;
    unsigned int count = read32(payload);
    void *entry = (void *)read32(payload + 4);
    const unsigned char *p = payload + 8;
    for (unsigned int i = 0; i < count; ++i) {
        void *address = (void *)read32(p);
        unsigned int size = read32(p + 4);
        memcpy(address, p + 8, size);
        p += 8 + size;
    }
    return entry;
}
