#ifndef CORE_MOVIE_IPU_IMAGE_H
#define CORE_MOVIE_IPU_IMAGE_H

#include "gt3/edition.h"

#if GT3_DUAL_MPEG_RPC
namespace mpeg {

struct IpuImage {
    unsigned magic, bytes;
    short width, height;
    unsigned frames;
    unsigned char flags;
} __attribute__((packed));

void decodeImage(unsigned char *dest, IpuImage *image);
int receiveImage(unsigned char *dest, unsigned bytes);
int imageIpuInterrupt(int, void *, void *);
int imageDmaInterrupt(int, void *, void *);

} // namespace mpeg
#endif

#endif
