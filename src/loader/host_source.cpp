#include "loader/image.h"

namespace ImageLoader {

HostSource::HostSource() {}

void HostSource::clear() {
    delete file;
    file = 0;
}

bool HostSource::load(const char *name) {
    HostFileName fileName(name);
    buffer.resize(hostFileSize(fileName.path()));
    if (!readHostFile(fileName.path(), buffer.begin(), 0, 0))
        return false;
    delete file;
    file = new HostFileName(fileName);
    return true;
}

unsigned int HostSource::version(const char *name) {
    HostFileName fileName(name);
    if (!hostFileExists(fileName.path()))
        return 0;
    unsigned char header[2];
    readHostFile(fileName.path(), header, 0, 2);
    return header[0] | (header[1] << 8);
}

}
