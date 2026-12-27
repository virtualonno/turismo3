#include "loader/image.h"
#include "loader/descriptor.h"
#include <sifdev.h>

namespace pdistd {
int waitVBlank(int count);
}

namespace ImageLoader {

DiskSource::DiskSource() {}

void DiskSource::clear() {
    delete file;
    file = 0;
}

bool DiskSource::load(const char *name) {
    DiskFileName path(name);
    pdistd::waitVBlank(0);
    Descriptor<sceClose> input(sceOpen(path.path(), SCE_RDONLY));
    if (!input.valid())
        return false;
    pdistd::waitVBlank(0);
    int size = sceLseek(input.get(), 0, SCE_SEEK_END);
    if (size < 0)
        return false;
    sceLseek(input.get(), 0, SCE_SEEK_SET);
    buffer.resize(size);
    pdistd::waitVBlank(0);
    int count = sceRead(input.get(), buffer.begin(), size);
    if (count < 0 || count != size)
        return false;
    delete file;
    file = new DiskFileName(path);
    return true;
}

unsigned int DiskSource::version(const char *name) {
    DiskFileName path(name);
    Descriptor<sceClose> file(sceOpen(path.path(), SCE_RDONLY));
    if (!file.valid())
        return 0;
    unsigned char header[2];
    unsigned int result = 0;
    if (sceRead(file.get(), header, 2) == 2)
        result = header[0] | (header[1] << 8);
    return result;
}

}
