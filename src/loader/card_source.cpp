#include "loader/image.h"
#include "loader/descriptor.h"
#include "loader/heap.h"
#include "loader/io.h"
#include <sifdev.h>

namespace pdistd {
int waitVBlank(int count);
}

namespace ImageLoader {

bool MCardSource::formatted(unsigned int port, unsigned int slot) {
    int type = 0;
    int format = 0;
    int result = pdistd::cardInfo(port, slot, &type, 0, &format);
    if (result > 0)
        return false;
    if (result < -1)
        return false;
    return type == 2 && format;
}

MCardSource::MCardSource(unsigned int port, unsigned int slot) : port(port), slot(slot) {}

void MCardSource::clear() {}

bool MCardSource::load(const char *name) {
    if (!formatted(port, slot))
        return false;
    MCardFileName path(name);
    unsigned int size;
    {
        const unsigned int bytes = sizeof(sceMcTblGetDir);
        Buffer directory((unsigned char *)pdistd::allocateAligned(64, bytes), bytes);
        sceMcTblGetDir *entry = (sceMcTblGetDir *)directory.begin();
        if (pdistd::cardDirectory(port, slot, path.path(), 0, 1, entry) < 0)
            return false;
        size = entry->FileSizeByte;
    }
    pdistd::waitVBlank(0);
    Descriptor<pdistd::cardClose> input(pdistd::cardOpen(port, slot, path.path(), SCE_RDONLY));
    if (!input.valid())
        return false;
    buffer.resize(size);
    pdistd::waitVBlank(0);
    int count = pdistd::cardRead(input.get(), buffer.begin(), buffer.size());
    if (count < 0 || count != buffer.size())
        return false;
    delete file;
    file = new MCardFileName(path);
    return true;
}

unsigned int MCardSource::version(const char *name, unsigned int port, unsigned int slot) {
    if (!formatted(port, slot))
        return 0;
    MCardFileName path(name);
    unsigned int result;
    {
        Descriptor<pdistd::cardClose> file(pdistd::cardOpen(port, slot, path.path(), SCE_RDONLY));
        if (!file.valid())
            return 0;
        unsigned char header[2];
        if (pdistd::cardRead(file.get(), header, 2) != 2)
            return 0;
        result = header[0] | (header[1] << 8);
    }
    return result;
}

}
