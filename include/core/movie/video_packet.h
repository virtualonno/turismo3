#ifndef CORE_MOVIE_VIDEO_PACKET_H
#define CORE_MOVIE_VIDEO_PACKET_H

namespace mpeg {

int readTimestamps(const unsigned char *packet, int offset, unsigned long *pts, unsigned long *dts);
int parseVideoPacket(const unsigned char *packet, const unsigned char **data, int *size,
                     unsigned long *pts, unsigned long *dts);

} // namespace mpeg

#endif
