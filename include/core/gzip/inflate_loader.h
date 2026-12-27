#ifndef CORE_GZIP_INFLATE_LOADER_H
#define CORE_GZIP_INFLATE_LOADER_H

namespace pdipipe {
    void read(int fd, void *buf, int size);
}

namespace GZIP {

struct Huft {
    Huft *t;
    unsigned short n;
    unsigned char b;
    unsigned char e;
};

class InflateBase {
public:
    Huft pool[1536];
    unsigned long bb;
    int bk;
    unsigned int *in;
    unsigned int *inEnd;
    unsigned char *out;
    Huft *poolPtr;
    Huft *tl;
    Huft *td;
    int bl;
    int bd;
    unsigned char *outStart;

    InflateBase();
    virtual ~InflateBase();
    virtual void refill();

    void setInput(const unsigned char *addr, int length);
    void setOutput(unsigned char *addr) {
        out = addr;
        outStart = addr;
    }
    void inflate(int raw);
};

class InflateLoader : public InflateBase {
public:
    int fd;
    unsigned char *inBuf;
    int inSize;

    InflateLoader(int pipeFd, unsigned char *outBuf, void *readBuf, int readSize);
    virtual ~InflateLoader();
    virtual void refill();
};

} /* namespace GZIP */

#endif /* CORE_GZIP_INFLATE_LOADER_H */
