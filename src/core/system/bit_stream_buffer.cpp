#include "core/system/bit_stream_buffer.h"

BitStreamBuffer::BitStreamBuffer() {}

BitStreamBuffer::BitStreamBuffer(unsigned char *buf) {
    m_base = buf;
}

BitStreamBuffer::~BitStreamBuffer() {}

void BitStreamBuffer::reset() {
    m_ptr = m_base;
    m_curByte = 0;
    m_bits = 0;
}

unsigned long long BitStreamBuffer::readBits(int bitCount) {
    unsigned char *ptr = m_ptr;
    unsigned long long result = 0;
    unsigned long long cur = m_curByte;
    int bits = m_bits;
    while (bitCount != 0) {
        if (bits == 0) {
            cur = *ptr++;
            bits = 8;
        }
        int take = (bits < bitCount) ? bits : bitCount;
        result = (result << take) | (cur >> (8 - take));
        cur = (cur << take) & 0xff;
        bitCount -= take;
        bits -= take;
    }
    m_ptr = ptr;
    m_curByte = (unsigned char)cur;
    m_bits = bits;
    return result;
}

void BitStreamBuffer::writeBits(unsigned long long value, int bitCount) {
    value <<= (64 - bitCount);
    unsigned char *ptr = m_ptr;
    unsigned long long cur = m_curByte;
    int bits = m_bits;
    while (bitCount != 0) {
        int space = 8 - bits;
        int take = (space < bitCount) ? space : bitCount;
        cur |= (value >> (bits + 56));
        bits += take;
        if (bits == 8) {
            *ptr++ = (unsigned char)cur;
            bits = 0;
            cur = 0;
        }
        bitCount -= take;
        value <<= take;
    }
    if (bits != 0) {
        *ptr = (unsigned char)cur;
    }
    m_ptr = ptr;
    m_curByte = (unsigned char)cur;
    m_bits = bits;
}

int BitStreamBuffer::getBytePos() const {
    return (int)(m_ptr - m_base);
}

void BitStreamBuffer::setBase(unsigned char *buf) {
    m_base = buf;
}
