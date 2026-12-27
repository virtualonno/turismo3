#ifndef LOADER_DESCRIPTOR_H
#define LOADER_DESCRIPTOR_H

namespace ImageLoader {

// Closes a file handle at the end of its scope.
template <int (*Close)(int)>
class Descriptor {
    int fd;
    // Same stack slot as the directory Buffer; only the first word is accessed.
    int reserved;

    void close() {
        if (fd >= 0)
            Close(fd);
    }

public:
    explicit Descriptor(int value) : fd(value) {}
    bool valid() const { return fd >= 0; }
    int get() const { return fd; }
    ~Descriptor() {
        if (valid())
            close();
        fd = -1;
    }
};

}

#endif
