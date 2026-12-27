#include "loader/inflate.h"

namespace GZIP {

// Reflected CRC-32: eight right shifts per entry, XOR 0xedb88320 on carry.
static unsigned int crcTable[256] = {
    0x00000000, 0x77073096, 0xee0e612c, 0x990951ba, 0x076dc419, 0x706af48f,
    0xe963a535, 0x9e6495a3, 0x0edb8832, 0x79dcb8a4, 0xe0d5e91e, 0x97d2d988,
    0x09b64c2b, 0x7eb17cbd, 0xe7b82d07, 0x90bf1d91, 0x1db71064, 0x6ab020f2,
    0xf3b97148, 0x84be41de, 0x1adad47d, 0x6ddde4eb, 0xf4d4b551, 0x83d385c7,
    0x136c9856, 0x646ba8c0, 0xfd62f97a, 0x8a65c9ec, 0x14015c4f, 0x63066cd9,
    0xfa0f3d63, 0x8d080df5, 0x3b6e20c8, 0x4c69105e, 0xd56041e4, 0xa2677172,
    0x3c03e4d1, 0x4b04d447, 0xd20d85fd, 0xa50ab56b, 0x35b5a8fa, 0x42b2986c,
    0xdbbbc9d6, 0xacbcf940, 0x32d86ce3, 0x45df5c75, 0xdcd60dcf, 0xabd13d59,
    0x26d930ac, 0x51de003a, 0xc8d75180, 0xbfd06116, 0x21b4f4b5, 0x56b3c423,
    0xcfba9599, 0xb8bda50f, 0x2802b89e, 0x5f058808, 0xc60cd9b2, 0xb10be924,
    0x2f6f7c87, 0x58684c11, 0xc1611dab, 0xb6662d3d, 0x76dc4190, 0x01db7106,
    0x98d220bc, 0xefd5102a, 0x71b18589, 0x06b6b51f, 0x9fbfe4a5, 0xe8b8d433,
    0x7807c9a2, 0x0f00f934, 0x9609a88e, 0xe10e9818, 0x7f6a0dbb, 0x086d3d2d,
    0x91646c97, 0xe6635c01, 0x6b6b51f4, 0x1c6c6162, 0x856530d8, 0xf262004e,
    0x6c0695ed, 0x1b01a57b, 0x8208f4c1, 0xf50fc457, 0x65b0d9c6, 0x12b7e950,
    0x8bbeb8ea, 0xfcb9887c, 0x62dd1ddf, 0x15da2d49, 0x8cd37cf3, 0xfbd44c65,
    0x4db26158, 0x3ab551ce, 0xa3bc0074, 0xd4bb30e2, 0x4adfa541, 0x3dd895d7,
    0xa4d1c46d, 0xd3d6f4fb, 0x4369e96a, 0x346ed9fc, 0xad678846, 0xda60b8d0,
    0x44042d73, 0x33031de5, 0xaa0a4c5f, 0xdd0d7cc9, 0x5005713c, 0x270241aa,
    0xbe0b1010, 0xc90c2086, 0x5768b525, 0x206f85b3, 0xb966d409, 0xce61e49f,
    0x5edef90e, 0x29d9c998, 0xb0d09822, 0xc7d7a8b4, 0x59b33d17, 0x2eb40d81,
    0xb7bd5c3b, 0xc0ba6cad, 0xedb88320, 0x9abfb3b6, 0x03b6e20c, 0x74b1d29a,
    0xead54739, 0x9dd277af, 0x04db2615, 0x73dc1683, 0xe3630b12, 0x94643b84,
    0x0d6d6a3e, 0x7a6a5aa8, 0xe40ecf0b, 0x9309ff9d, 0x0a00ae27, 0x7d079eb1,
    0xf00f9344, 0x8708a3d2, 0x1e01f268, 0x6906c2fe, 0xf762575d, 0x806567cb,
    0x196c3671, 0x6e6b06e7, 0xfed41b76, 0x89d32be0, 0x10da7a5a, 0x67dd4acc,
    0xf9b9df6f, 0x8ebeeff9, 0x17b7be43, 0x60b08ed5, 0xd6d6a3e8, 0xa1d1937e,
    0x38d8c2c4, 0x4fdff252, 0xd1bb67f1, 0xa6bc5767, 0x3fb506dd, 0x48b2364b,
    0xd80d2bda, 0xaf0a1b4c, 0x36034af6, 0x41047a60, 0xdf60efc3, 0xa867df55,
    0x316e8eef, 0x4669be79, 0xcb61b38c, 0xbc66831a, 0x256fd2a0, 0x5268e236,
    0xcc0c7795, 0xbb0b4703, 0x220216b9, 0x5505262f, 0xc5ba3bbe, 0xb2bd0b28,
    0x2bb45a92, 0x5cb36a04, 0xc2d7ffa7, 0xb5d0cf31, 0x2cd99e8b, 0x5bdeae1d,
    0x9b64c2b0, 0xec63f226, 0x756aa39c, 0x026d930a, 0x9c0906a9, 0xeb0e363f,
    0x72076785, 0x05005713, 0x95bf4a82, 0xe2b87a14, 0x7bb12bae, 0x0cb61b38,
    0x92d28e9b, 0xe5d5be0d, 0x7cdcefb7, 0x0bdbdf21, 0x86d3d2d4, 0xf1d4e242,
    0x68ddb3f8, 0x1fda836e, 0x81be16cd, 0xf6b9265b, 0x6fb077e1, 0x18b74777,
    0x88085ae6, 0xff0f6a70, 0x66063bca, 0x11010b5c, 0x8f659eff, 0xf862ae69,
    0x616bffd3, 0x166ccf45, 0xa00ae278, 0xd70dd2ee, 0x4e048354, 0x3903b3c2,
    0xa7672661, 0xd06016f7, 0x4969474d, 0x3e6e77db, 0xaed16a4a, 0xd9d65adc,
    0x40df0b66, 0x37d83bf0, 0xa9bcae53, 0xdebb9ec5, 0x47b2cf7f, 0x30b5ffe9,
    0xbdbdf21c, 0xcabac28a, 0x53b39330, 0x24b4a3a6, 0xbad03605, 0xcdd70693,
    0x54de5729, 0x23d967bf, 0xb3667a2e, 0xc4614ab8, 0x5d681b02, 0x2a6f2b94,
    0xb40bbe37, 0xc30c8ea1, 0x5a05df1b, 0x2d02ef8d,
};

unsigned int crc32(const unsigned char *data, unsigned int length) {
    const unsigned char *cursor = data;
    const unsigned int *table = crcTable;
    const unsigned char *end = cursor + length;
    unsigned int crc = 0xffffffffU;
    if (length != 0) {
        do {
            unsigned int byte = *cursor++;
            crc = table[(crc ^ byte) & 255U] ^ (crc >> 8);
        } while (cursor != end);
    }
    return ~crc;
}

InflateBase::InflateBase() {}

InflateBase::InflateBase(unsigned char *dest, const unsigned char *source) {
    setInput(source, -1);
    outStart = out = dest;
    inflate(0);
}

InflateBase::~InflateBase() {}

void InflateBase::setInput(const unsigned char *input, int size) {
    unsigned int offset = (unsigned int)input & 3;
    unsigned int *aligned = (unsigned int *)(input - offset);
    inEnd = (unsigned int *)(input + size);
    unsigned long bits = *aligned >> (offset * 8);
    bk = -(int)(offset * 8);
    in = aligned + 1;
    bb = bits;
}

int InflateBase::buildTable(unsigned int *lengths, unsigned int count, unsigned int simple,
                            unsigned short *base, unsigned short *extra, Huft **root,
                            int *bits, int requested) {
    unsigned int counts[17];
    unsigned int offsets[17];
    unsigned int symbols[288];
    void *tables[16];
    Huft entry;
    unsigned int i, j, level, width;
    unsigned int left;
    int length;
    unsigned int min, max;
    Huft *current;
    unsigned int size;
    Huft **table = root;
    unsigned int freeCodes;
    *bits = requested;
    unsigned int *p = counts - 1;
    unsigned int *end = counts + 16;
    do {
        *++p = 0;
    } while (p != end);
    p = lengths;
    end = lengths + count;
    do {
        ++counts[*p++];
    } while (p != end);
    if (counts[0] == count) {
        *root = 0;
        *bits = 0;
        return 0;
    }

    width = *bits;
    for (length = 1; length <= 16 && !counts[length]; ++length) {}
    min = length;
    if (width < min) width = min;
    for (length = 16; length && !counts[length]; --length) {}
    max = length;
    if (width > max) width = max;
    *bits = width;

    // Complete the longest length with unused codes.
    unsigned int *last = counts + max;
    unsigned int *freq = counts + min;
    freeCodes = 1 << min;
    while (freq != last) {
        freeCodes -= *freq++;
        freeCodes <<= 1;
    }
    freeCodes -= *freq;
    *freq += freeCodes;

    // Sort symbol indices by length, preserving order within each length.
    unsigned int index;
    offsets[0] = 0;
    offsets[1] = index = 0;
    unsigned int *next = offsets + 2;
    unsigned int *src = counts + 1;
    unsigned int *stop = counts + length;
    while (src != stop)
        *next++ = index += *src++;
    index = 0;
    unsigned int *limit = lengths + count;
    while (lengths != limit) {
        unsigned int len = *lengths++;
        if (len)
            symbols[offsets[len]++] = index;
        ++index;
    }

    offsets[0] = 0;
    unsigned int *symbol = symbols;
    level = -1;
    unsigned int consumed = -width;
    tables[0] = 0;
    i = 0;
    current = 0;
    size = 0;
    for (unsigned int k = min; k <= max; ++k) {
        left = counts[k];
        while (left--) {
            unsigned int slots;
            while (k > consumed + width) {
                ++level;
                consumed += width;
                size = max - consumed;
                if (size > width) size = width;
                j = k - consumed;
                slots = 1 << j;
                if (slots > left + 1) {
                    slots -= left + 1;
                    unsigned int *deeper = counts + k;
                    while (++j < size) {
                        slots <<= 1;
                        unsigned int amount = *++deeper;
                        if (slots <= amount) break;
                        slots -= amount;
                    }
                }
                size = 1 << j;
                // The first Huft links allocations; the lookup entries follow it.
                current = poolPtr;
                *table = current + 1;
                poolPtr = current + size + 1;
                table = &current->t;
                *table = 0;
                tables[level] = ++current;
                if (level) {
                    offsets[level] = i;
                    entry.b = width;
                    entry.e = 16 + j;
                    j = i >> (consumed - width);
                    Huft *parent = (Huft *)tables[level - 1];
                    entry.n = 0;
                    entry.t = current;
                    parent[j] = entry;
                }
            }
            entry.b = k - consumed;
            if (symbol >= symbols + count) {
                entry.e = 99;
            } else if (*symbol < simple) {
                entry.e = *symbol < 256 ? 16 : 15;
                entry.n = *symbol++;
            } else {
                entry.e = extra[*symbol - simple];
                entry.n = base[*symbol++ - simple];
            }
            slots = 1 << (k - consumed);
            for (j = i >> consumed; j < size; j += slots)
                current[j] = entry;
            // Increment the bit-reversed code and back out of completed subtables.
            for (j = 1 << (k - 1); i & j; j >>= 1)
                i ^= j;
            i ^= j;
            while ((i & ((1 << consumed) - 1)) != offsets[level]) {
                --level;
                consumed -= width;
            }
        }
    }
    return freeCodes != 0 && max != 1;
}

void InflateBase::decodeCodes() {
    Huft *lit = tl;
    Huft *dist = td;
    int dm, lm;
    lm = bl;
    dm = bd;
    bl = lm = (1 << lm) - 1;
    bd = dm = (1 << dm) - 1;
    unsigned long bits = bb;
    int left = bk;
    unsigned int *src = in;
    unsigned int *end = inEnd;
    unsigned char *dest = out;

    // A negative bit count means that the low word has crossed a word
    // boundary. Publish the live state only when the input needs a refill.
#define DROP(count) { \
    bits >>= (count); \
    if ((left -= (count)) < 0) { \
        left += 32; \
        if (src == end) { \
            bb = bits; bk = left; out = dest; \
            refill(); \
            bits = bb; left = bk; src = in; end = inEnd; dest = out; \
        } \
        bits |= (unsigned long)*src++ << left; \
    } \
}

    int base = 1;
    for (;;) {
        Huft *t = lit;
        int index = lm & (int)bits;
        unsigned int e;
        for (;;) {
            t += index;
            unsigned int n = t->b;
            e = t->e;
            DROP(n);
            index = e - 16;
            if (e <= 16)
                break;
            index = base << index;
            --index;
            index &= (int)bits;
            t = t->t;
        }
        unsigned int length = t->n;
        int extraMask = base << e;
        if (e == 16) {
            *dest++ = length;
            continue;
        }
        --extraMask;
        if (e == 15)
            break;
        length += extraMask & (int)bits;
        DROP(e);
        t = dist;
        index = dm & (int)bits;
        for (;;) {
            t += index;
            unsigned int n = t->b;
            e = t->e;
            DROP(n);
            index = e - 16;
            if (e <= 16)
                break;
            index = base << index;
            --index;
            index &= (int)bits;
            t = t->t;
        }
        unsigned int distance = t->n;
        unsigned int extra = (int)bits & ((base << e) - 1);
        DROP(e);
        // Backreferences may overlap the bytes being produced.
        unsigned char *copy = dest - (distance + extra);
        unsigned char *limit = copy + length;
        do {
            *dest++ = *copy++;
        } while (copy != limit);
    }
#undef DROP
    bb = bits;
    bk = left;
    in = src;
    inEnd = end;
    out = dest;
}

static unsigned short lengthBase[] = {
    3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31,
    35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258, 0, 0
};
static unsigned short lengthExtra[] = {
    0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2,
    3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0, 99, 99
};
static unsigned short distanceBase[] = {
    1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193,
    257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577
};
static unsigned short distanceExtra[] = {
    0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6,
    7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13
};
static unsigned char codeOrder[] = {
    16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15
};

// Take the bit accumulator and stream pointers into locals.
inline void loadState(const InflateBase *state, unsigned long &bits, int &left,
                      unsigned int *&src, unsigned int *&end, unsigned char *&dest) {
    bits = state->bb;
    left = state->bk;
    src = state->in;
    end = state->inEnd;
    dest = state->out;
}

void InflateBase::inflate(int mode) {
    Huft *codes;
    int mask, nd, nl, last;
    unsigned int lengths[286 + 30];
    unsigned int distances[30];
    unsigned long bits;
    int left;
    unsigned int *src, *end;
    unsigned char *dest;
    loadState(this, bits, left, src, end, dest);

    // The local bit accumulator spans two input words. Only a refill or a
    // call into the code decoder needs to publish state to the object.
#define DROP(count) { \
    left -= (count); \
    bits >>= (count); \
    if (left < 0) { \
        left += 32; \
        if (src == end) { \
            bb = bits; bk = left; out = dest; \
            refill(); \
            loadState(this, bits, left, src, end, dest); \
        } \
        bits |= (unsigned long)*src++ << left; \
    } \
}
#define READ(count, var) { var = bits & ((1 << (count)) - 1); DROP(count); }
#define DECODE() { \
    bb = bits; bk = left; in = src; inEnd = end; out = dest; \
    decodeCodes(); \
    loadState(this, bits, left, src, end, dest); \
}

    // Mode zero includes the gzip header; raw DEFLATE starts at BFINAL.
    if (!mode) {
        DROP(16);
        DROP(8);
        int flags;
        READ(8, flags);
        for (int j = 6; j--; )
            DROP(8);
        if (flags & 8) {
            int nameByte;
            do { READ(8, nameByte); } while (nameByte);
        }
    }

    do {
        last = bits & 1;
        DROP(1);
        int type;
        int j;
        READ(2, type);
        if (type == 2) {
            // Decode the code-length alphabet before expanding repeats.
            int countBits;
            READ(5, countBits);
            nl = countBits + 257;
            READ(5, countBits);
            nd = countBits + 1;
            int orderBits;
            READ(4, orderBits);
            int nb = orderBits + 4;
            poolPtr = pool;
            for (j = 0; j < nb; j++) {
                unsigned int &length = lengths[codeOrder[j]];
                int width;
                READ(3, width);
                length = width;
            }
            for (; j < 19; j++)
                lengths[codeOrder[j]] = 0;
            buildTable(lengths, 19, 19, 0, 0, &tl, &bl, 7);
            codes = tl;
            mask = (1 << bl) - 1;
            int previous;
            j = previous = 0;
            int total = nl + nd;
            while (j < total) {
                Huft *entry = codes + ((int)bits & mask);
                DROP(entry->b);
                int code = entry->n;
                if (code < 16) {
                    lengths[j++] = previous = code;
                } else if (code == 16) {
                    int extra;
                    READ(2, extra);
                    int repeat = 3 + extra;
                    while (repeat--)
                        lengths[j++] = previous;
                } else if (code == 17) {
                    int extra;
                    READ(3, extra);
                    int repeat = 3 + extra;
                    while (repeat--)
                        lengths[j++] = 0;
                    previous = 0;
                } else {
                    int extra;
                    READ(7, extra);
                    int repeat = 11 + extra;
                    while (repeat--)
                        lengths[j++] = 0;
                    previous = 0;
                }
            }
            // Reuse the temporary code table storage for the two final trees.
            poolPtr = pool;
            buildTable(lengths, nl, 257, lengthBase, lengthExtra, &tl, &bl, 9);
            buildTable(lengths + nl, nd, 0, distanceBase, distanceExtra, &td, &bd, 6);
            DECODE();
        } else if (type == 0) {
            // Stored blocks start on a byte boundary. Skip the inverted length.
            int skip = left & 7;
            DROP(skip);
            int length;
            READ(16, length);
            DROP(16);
            int remaining = length;
            while (remaining--) {
                unsigned char *p = dest;
                int byte;
                READ(8, byte);
                *p = byte;
                ++dest;
            }
        } else if (type == 1) {
            // Fixed literal/length and distance alphabets.
            poolPtr = pool;
            for (j = 0; j < 144; j++) lengths[j] = 8;
            for (; j < 256; j++) lengths[j] = 9;
            for (; j < 280; j++) lengths[j] = 7;
            for (; j < 288; j++) lengths[j] = 8;
            for (j = 0; j < 30; j++) distances[j] = 5;
            buildTable(lengths, 288, 257, lengthBase, lengthExtra, &tl, &bl, 7);
            buildTable(distances, 30, 0, distanceBase, distanceExtra, &td, &bd, 5);
            DECODE();
        }
    } while (!last);
#undef DECODE
#undef READ
#undef DROP
}

void InflateBase::refill() {}

void InflateBase::resetTables() {
    poolPtr = pool;
}

void InflateBase::setOutput(unsigned char *output) {
    outStart = out = output;
}

void InflateBase::inflate(unsigned char *dest, const unsigned char *source, int size, int mode) {
    setInput(source, size);
    setOutput(dest);
    inflate(mode);
}

} // namespace GZIP
