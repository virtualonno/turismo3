#ifndef GT3_CORE_SYSTEM_BIT_STREAM_BUFFER_H
#define GT3_CORE_SYSTEM_BIT_STREAM_BUFFER_H

class BitStreamBuffer {
protected:
    unsigned char *m_base;
    unsigned char *m_ptr;
    unsigned char m_curByte;
    int m_bits;

public:
    BitStreamBuffer();
    explicit BitStreamBuffer(unsigned char *buf);
    virtual ~BitStreamBuffer();

    void reset();
    unsigned long long readBits(int bitCount);
    void writeBits(unsigned long long value, int bitCount);
    int getBytePos() const;
    void setBase(unsigned char *buf);
};

#endif
