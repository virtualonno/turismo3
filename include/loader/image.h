#ifndef LOADER_IMAGE_H
#define LOADER_IMAGE_H

#include "loader/filename.h"

namespace ImageLoader {

class Buffer {
    unsigned char *data;
    unsigned int length;

public:
    Buffer() : data(0), length(0) {}
    explicit Buffer(unsigned int size);
    Buffer(unsigned char *bytes, unsigned int size) : length(size) { data = bytes; }
    Buffer(const Buffer &other);
    ~Buffer();
    Buffer &operator=(const Buffer &other);
    Buffer &attach(unsigned char *bytes, unsigned int size);
    // The loader grows the buffer: the entire previous length is preserved.
    void resize(unsigned int size);
    unsigned int size() const { return length; }
    unsigned char *begin() { return data; }
    unsigned char *end() { return data + length; }
    const unsigned char *begin() const { return data; }
    const unsigned char *end() const { return data + length; }
};

// The object holding the destructor also carries every inline member below.
class Source {
protected:
    Buffer buffer;
    FileName_Base *file;

public:
    Source() : file(0) {}
    virtual ~Source();
    virtual void clear() = 0;
    virtual bool load(const char *name) = 0;
    unsigned int size() const { return buffer.size(); }
    const unsigned char *data() const { return buffer.begin(); }
    const unsigned char *begin() const { return buffer.begin(); }
    unsigned char *begin() { return buffer.begin(); }
    const unsigned char *dataEnd() const { return buffer.end(); }
    const unsigned char *end() const { return buffer.end(); }
    unsigned char *end() { return buffer.end(); }
    const char *fileName() const { return file->fileName(); }
    const char *path() const { return file->path(); }
};

unsigned int hostFileSize(const char *path);
bool hostFileExists(const char *path);
unsigned char *readHostFile(const char *path, unsigned char *data, unsigned int offset, unsigned int count);
bool writeHostFile(const char *path, const unsigned char *data, unsigned int count);

class HostSource : public Source {
public:
    HostSource();
    virtual void clear();
    virtual bool load(const char *name);
    static unsigned int version(const char *name);
};

class DiskSource : public Source {
public:
    DiskSource();
    virtual void clear();
    virtual bool load(const char *name);
    static unsigned int version(const char *name);
};

class MCardSource : public Source {
    unsigned int port;
    unsigned int slot;

public:
    MCardSource(unsigned int port, unsigned int slot);
    virtual void clear();
    virtual bool load(const char *name);
    static unsigned int version(const char *name, unsigned int port, unsigned int slot);
    static bool formatted(unsigned int port, unsigned int slot);
};

template <unsigned int Port, unsigned int Slot>
class MCardSource_ : public MCardSource {
public:
    MCardSource_() : MCardSource(Port, Slot) {}
};

}
#endif
