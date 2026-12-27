#include "core/system/async_load.h"
#include "core/menu/page_manager.h"
#include "core/system/pdistd_heap.h"
#include <string.h>

int cancelAsyncLoad();

struct AsyncLoadBuffer {
    int size;
    void *data;
    int flags;
    int state;
    int busy;
    int timer;
    char name[64];

    AsyncLoadBuffer(int bufSize);
    ~AsyncLoadBuffer();
    typedef void (*Callback)(void *, void *);
    void *load(const char *path, Callback callback, void *arg);
    void *loadInto(const char *path, void *buffer, Callback callback, void *arg);
    void reset();
};

AsyncLoadBuffer *asyncLoadBuffer;

void createAsyncLoadBuffer(int size) {
    asyncLoadBuffer = new AsyncLoadBuffer(size);
}

void releaseAsyncLoadBuffer() {
    setPageMode(2);
    while (!isAsyncLoadIdle()) setPageMode(1);
    delete asyncLoadBuffer;
    asyncLoadBuffer = 0;
}

AsyncLoadBuffer *getAsyncLoadBuffer() {
    return asyncLoadBuffer;
}

AsyncLoadBuffer::AsyncLoadBuffer(int bufSize) {
    size = bufSize;
    data = 0;
    flags = 0;
    state = 0;
    busy = 0;
    timer = 0;
    if (bufSize != 0) {
        data = pdistd::memalign(64, bufSize);
    }
    for (int i = 0; i < 64; i++) {
        name[i] = 0;
    }
}

AsyncLoadBuffer::~AsyncLoadBuffer() {
    if (data != 0) {
        pdistd::free(data);
    }
}

void *AsyncLoadBuffer::load(const char *path, Callback callback, void *arg) {
    return loadInto(path, data, callback, arg);
}

void *AsyncLoadBuffer::loadInto(const char *path, void *buffer, Callback callback, void *arg) {
    if (flags == 1 && !strcmp(name, path)) return buffer;
    switch (state) {
    case 0:
        if (busy) return 0;
        if (flags == 1) {
            name[0] = 0;
            flags = 0;
        }
        if (isAsyncLoadIdle()) {
            state = 1;
            timer = 3;
        }
        break;
    case 1:
        if (--timer < 0 && startAsyncLoad(path, buffer) == 1) {
            state = 2;
            strcpy(name, path);
        }
        break;
    case 2:
        if (!strcmp(name, path)) {
            if (isAsyncLoadIdle()) {
                flags = 1;
                state = 0;
                if (callback) callback(arg, buffer);
                return buffer;
            }
        } else {
            cancelAsyncLoad();
            name[0] = 0;
            state = 3;
        }
        break;
    case 3:
        if (isAsyncLoadIdle()) {
            timer = 3;
            state = 0;
        }
        break;
    }
    return 0;
}

void clearAsyncLoadFlag(unsigned int param_0) {
    *(unsigned char *)(unsigned char *)(param_0 + 24) = 0;
    return;
}

void AsyncLoadBuffer::reset() {
    if (state == 2) cancelAsyncLoad();
    flags = 0;
    state = 0;
    timer = 0;
    name[0] = 0;
}

void setAsyncLoadBufferLimit(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 16) = param_1;
    return;
}
