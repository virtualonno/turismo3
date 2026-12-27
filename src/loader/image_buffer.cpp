#include "loader/image.h"
#include "loader/heap.h"
#include <string.h>

namespace ImageLoader {

Buffer::~Buffer() {
    pdistd::free(data);
}

Buffer::Buffer(unsigned int size) : data(0), length(size) {
    data = (unsigned char *)pdistd::allocate(size);
}

Buffer::Buffer(const Buffer &other) : data(0), length(other.length) {
    if (other.data) {
        data = (unsigned char *)pdistd::allocate(other.length);
        memcpy(data, other.data, length);
    }
}

Buffer &Buffer::operator=(const Buffer &other) {
    unsigned char *copy = (unsigned char *)pdistd::reallocate(data, other.length);
    memcpy(copy, other.data, other.length);
    data = copy;
    length = other.length;
    return *this;
}

Buffer &Buffer::attach(unsigned char *bytes, unsigned int size) {
    pdistd::free(data);
    data = bytes;
    length = size;
    return *this;
}

void Buffer::resize(unsigned int size) {
    unsigned char *copy = (unsigned char *)pdistd::allocate(size);
    memcpy(copy, data, length);
    pdistd::free(data);
    if (size > length)
        memset(copy + length, 0, size - length);
    data = copy;
    length = size;
}

}
