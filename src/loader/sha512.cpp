#include "loader/sha512.h"
#include <string.h>

namespace SHA512 {

int compareDigest(const Word *left, const Word *right) {
    for (unsigned int i = 0; i < 8; ++i) {
        if (left[i] < right[i])
            return -1;
        if (left[i] > right[i])
            return 1;
    }
    return 0;
}

void writeDigest(unsigned char *output, const Word *input) {
    for (unsigned int i = 0; i < 8; ++i) {
        Word word = *input++;
        output[7] = (unsigned char)word;
        output[6] = (unsigned char)(word >> 8);
        output[5] = (unsigned char)(word >> 16);
        output[4] = (unsigned char)(word >> 24);
        output[3] = (unsigned char)(word >> 32);
        output[2] = (unsigned char)(word >> 40);
        output[1] = (unsigned char)(word >> 48);
        output[0] = (unsigned char)(word >> 56);
        output += 8;
    }
}

void initState(Word *state) {
    state[0] = 0x6a09e667f3bcc908UL;
    state[1] = 0xbb67ae8584caa73bUL;
    state[2] = 0x3c6ef372fe94f82bUL;
    state[3] = 0xa54ff53a5f1d36f1UL;
    state[4] = 0x510e527fade682d1UL;
    state[5] = 0x9b05688c2b3e6c1fUL;
    state[6] = 0x1f83d9abfb41bd6bUL;
    state[7] = 0x5be0cd19137e2179UL;
}

Word readWord(const unsigned char *p) {
    unsigned int hi = ((unsigned int)p[0] << 24) | ((unsigned int)p[1] << 16) | ((unsigned int)p[2] << 8) | p[3];
    unsigned int lo = ((unsigned int)p[4] << 24) | ((unsigned int)p[5] << 16) | ((unsigned int)p[6] << 8) | p[7];
    return ((Word)hi << 32) | (Word)lo;
}

// Fractional cube roots of the first 80 primes, in round order.
static const Word roundConstants[80] = {
    0x428a2f98d728ae22UL, 0x7137449123ef65cdUL, 0xb5c0fbcfec4d3b2fUL, 0xe9b5dba58189dbbcUL,
    0x3956c25bf348b538UL, 0x59f111f1b605d019UL, 0x923f82a4af194f9bUL, 0xab1c5ed5da6d8118UL,
    0xd807aa98a3030242UL, 0x12835b0145706fbeUL, 0x243185be4ee4b28cUL, 0x550c7dc3d5ffb4e2UL,
    0x72be5d74f27b896fUL, 0x80deb1fe3b1696b1UL, 0x9bdc06a725c71235UL, 0xc19bf174cf692694UL,
    0xe49b69c19ef14ad2UL, 0xefbe4786384f25e3UL, 0x0fc19dc68b8cd5b5UL, 0x240ca1cc77ac9c65UL,
    0x2de92c6f592b0275UL, 0x4a7484aa6ea6e483UL, 0x5cb0a9dcbd41fbd4UL, 0x76f988da831153b5UL,
    0x983e5152ee66dfabUL, 0xa831c66d2db43210UL, 0xb00327c898fb213fUL, 0xbf597fc7beef0ee4UL,
    0xc6e00bf33da88fc2UL, 0xd5a79147930aa725UL, 0x06ca6351e003826fUL, 0x142929670a0e6e70UL,
    0x27b70a8546d22ffcUL, 0x2e1b21385c26c926UL, 0x4d2c6dfc5ac42aedUL, 0x53380d139d95b3dfUL,
    0x650a73548baf63deUL, 0x766a0abb3c77b2a8UL, 0x81c2c92e47edaee6UL, 0x92722c851482353bUL,
    0xa2bfe8a14cf10364UL, 0xa81a664bbc423001UL, 0xc24b8b70d0f89791UL, 0xc76c51a30654be30UL,
    0xd192e819d6ef5218UL, 0xd69906245565a910UL, 0xf40e35855771202aUL, 0x106aa07032bbd1b8UL,
    0x19a4c116b8d2d0c8UL, 0x1e376c085141ab53UL, 0x2748774cdf8eeb99UL, 0x34b0bcb5e19b48a8UL,
    0x391c0cb3c5c95a63UL, 0x4ed8aa4ae3418acbUL, 0x5b9cca4f7763e373UL, 0x682e6ff3d6b2b8a3UL,
    0x748f82ee5defb2fcUL, 0x78a5636f43172f60UL, 0x84c87814a1f0ab72UL, 0x8cc702081a6439ecUL,
    0x90befffa23631e28UL, 0xa4506cebde82bde9UL, 0xbef9a3f7b2c67915UL, 0xc67178f2e372532bUL,
    0xca273eceea26619cUL, 0xd186b8c721c0c207UL, 0xeada7dd6cde0eb1eUL, 0xf57d4f7fee6ed178UL,
    0x06f067aa72176fbaUL, 0x0a637dc5a2c898a6UL, 0x113f9804bef90daeUL, 0x1b710b35131c471bUL,
    0x28db77f523047d84UL, 0x32caab7b40c72493UL, 0x3c9ebe0a15c9bebcUL, 0x431d67c49c100d4cUL,
    0x4cc5d4becb3e42b6UL, 0x597f299cfc657e2aUL, 0x5fcb6fab3ad6faecUL, 0x6c44198c4a475817UL,
};

inline Word rotateRight(Word x, unsigned int n) {
    return (x >> n) | (x << (64 - n));
}

#define SUM0(x) (rotateRight(x, 28) ^ rotateRight(x, 34) ^ rotateRight(x, 39))
#define SUM1(x) (rotateRight(x, 14) ^ rotateRight(x, 18) ^ rotateRight(x, 41))
#define SIG0(x) (rotateRight(x, 1) ^ rotateRight(x, 8) ^ ((x) >> 7))
#define SIG1(x) (rotateRight(x, 19) ^ rotateRight(x, 61) ^ ((x) >> 6))
#define CH(x, y, z) ((z) ^ ((x) & ((y) ^ (z))))
#define MAJ(x, y, z) (((x) & (y)) | ((z) & ((x) | (y))))

void transform(Word *state, const unsigned char *data) {
    Word w[16];
    Word v[8];
    unsigned int i;
    memcpy(v, state, sizeof(v));

    // Rotate the eight working words by index. The old H holds T1 until
    // it has been added to D, then becomes the next round's A.
#define V(j, n) v[((n) - (j)) & 7]
#define ROUND(j, k, word) \
    V(j, 7) += SUM1(V(j, 4)) + CH(V(j, 4), V(j, 5), V(j, 6)) + roundConstants[k] + (word); \
    V(j, 3) += V(j, 7); \
    V(j, 7) += SUM0(V(j, 0)) + MAJ(V(j, 0), V(j, 1), V(j, 2))

    const unsigned char *input = data;
#define INPUT(j) do { \
    ROUND(j, j, w[j] = readWord(input)); \
    input += 8; \
} while (0)
#define EXPAND(j) do { \
    ROUND(j, i + (j), w[j] += SIG1(w[((j) + 14) & 15]) + w[((j) + 9) & 15] \
                               + SIG0(w[((j) + 1) & 15])); \
} while (0)

    INPUT(0);  INPUT(1);  INPUT(2);  INPUT(3);
    INPUT(4);  INPUT(5);  INPUT(6);  INPUT(7);
    INPUT(8);  INPUT(9);  INPUT(10); INPUT(11);
    INPUT(12); INPUT(13); INPUT(14); INPUT(15);

    // The remaining rounds reuse the schedule as a sixteen-word ring.
    for (i = 16; i < 80; i += 16) {
        EXPAND(0);  EXPAND(1);  EXPAND(2);  EXPAND(3);
        EXPAND(4);  EXPAND(5);  EXPAND(6);  EXPAND(7);
        EXPAND(8);  EXPAND(9);  EXPAND(10); EXPAND(11);
        EXPAND(12); EXPAND(13); EXPAND(14); EXPAND(15);
    }
#undef EXPAND
#undef INPUT
#undef ROUND
#undef V

    state[0] += v[0];
    state[1] += v[1];
    state[2] += v[2];
    state[3] += v[3];
    state[4] += v[4];
    state[5] += v[5];
    state[6] += v[6];
    state[7] += v[7];
    memset(v, 0, sizeof(v));
    memset(w, 0, sizeof(w));
}

#undef MAJ
#undef CH
#undef SIG1
#undef SIG0
#undef SUM1
#undef SUM0

void Context::init() {
    bitCount = 0;
    initState(state);
    cursor = buffer;
}

void Context::update(const unsigned char *data, unsigned int len) {
    bitCount += (Word)len << 3;
    if (cursor > buffer) {
        unsigned int space = 128 - (unsigned int)(cursor - buffer);
        if (len < space) {
            memcpy(cursor, data, len);
            cursor += len;
            return;
        }
        memcpy(cursor, data, space);
        len -= space;
        data += space;
        transform(state, buffer);
        cursor = buffer;
    }
    while (len >= 128) {
        transform(state, data);
        len -= 128;
        data += 128;
    }
    if (len != 0) {
        memcpy(buffer, data, len);
        cursor = buffer + len;
    }
}

void Context::pad() {
    *(signed char *)cursor++ = -128;  // Append the single high bit.
    unsigned int rem = 128 - (unsigned int)(cursor - buffer);
    memset(cursor, 0, rem);
    if (rem >= 16) {
        writeLength();
    } else {
        transform(state, buffer);
        cursor = buffer;
        memset(buffer, 0, sizeof(buffer));
        writeLength();
    }
}

void Context::writeLength() {
    unsigned char *end = buffer + sizeof(buffer);
    end[-1] = (unsigned char)bitCount;
    end[-2] = (unsigned char)(bitCount >> 8);
    end[-3] = (unsigned char)(bitCount >> 16);
    end[-4] = (unsigned char)(bitCount >> 24);
    end[-5] = (unsigned char)(bitCount >> 32);
    end[-6] = (unsigned char)(bitCount >> 40);
    end[-7] = (unsigned char)(bitCount >> 48);
    end[-8] = (unsigned char)(bitCount >> 56);
}

void Context::finish(Word *output) {
    Word *digest = state;
    pad();
    transform(digest, buffer);
    output[0] = digest[0];
    output[1] = digest[1];
    output[2] = digest[2];
    output[3] = digest[3];
    output[4] = digest[4];
    output[5] = digest[5];
    output[6] = digest[6];
    output[7] = digest[7];
    init();
}

} // namespace SHA512
