#include "core/gzip/inflate_loader.h"

namespace GZIP {

InflateLoader::InflateLoader(int pipeFd, unsigned char *outBuf, void *readBuf, int readSize)
    : InflateBase(), fd(pipeFd), inBuf(static_cast<unsigned char *>(readBuf)), inSize(readSize) {
    refill();
    setInput(inBuf, inSize);
    setOutput(outBuf);
    inflate(0);
}

InflateLoader::~InflateLoader() {
}

void InflateLoader::refill() {
    pdipipe::read(fd, inBuf, inSize);
    in = (unsigned int *)inBuf;
}

} /* namespace GZIP */
