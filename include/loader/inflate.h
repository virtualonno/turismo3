#ifndef LOADER_INFLATE_H
#define LOADER_INFLATE_H

namespace GZIP {

struct Huft {
    Huft *t;
    unsigned short n;
    unsigned char b;
    unsigned char e;
};

class InflateBase {
    Huft pool[1536];
    unsigned long bb;
    int bk;
    unsigned int *in, *inEnd;
    unsigned char *out;
    Huft *poolPtr, *tl, *td;
    int bl, bd;
    unsigned char *outStart;

    friend void loadState(const InflateBase *state, unsigned long &bits, int &left,
                          unsigned int *&src, unsigned int *&end, unsigned char *&dest);
    int buildTable(unsigned int *lengths, unsigned int count, unsigned int simple,
                   unsigned short *base, unsigned short *extra, Huft **table,
                   int *bits, int requested);

public:
    InflateBase();
    InflateBase(unsigned char *dest, const unsigned char *source);
    virtual ~InflateBase();
    virtual void refill();
    void setInput(const unsigned char *input, int size);
    void resetTables();
    void setOutput(unsigned char *output);
    void decodeCodes();
    void inflate(int mode);
    void inflate(unsigned char *dest, const unsigned char *source, int size, int mode);
};

unsigned int crc32(const unsigned char *data, unsigned int length);

}

#endif
