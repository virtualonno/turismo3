#ifndef LOADER_CORE_H
#define LOADER_CORE_H

#include "gt3/edition_manifest.h"
#include "loader/image.h"

namespace Boot {

extern int startHeld;
extern char bootOption[];

class CoreImage {
    ImageLoader::Source *source;
    ImageLoader::Buffer unpacked;
    const unsigned char *modulus;
    unsigned int modulusSize;
    const unsigned char *signature;
    unsigned int signatureSize;
    const unsigned char *payload;
    unsigned int payloadSize;

    enum { publicExponent = GT3_CORE_PUBLIC_EXPONENT };

    void unpack();
    bool verify();

public:
    explicit CoreImage(ImageLoader::Source *image) : source(image) {}
    ~CoreImage() { delete source; }
    void *load();
};

}

#endif
