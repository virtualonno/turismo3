#include "iop/libpdi.h"

static void fileRetryDelay(PdiFile *file) {
    DelayThread(1000);
}

PdiFile *pdiFileOpen(const char *path, const char *mode, unsigned char retry) {
    PdiFile *file;
    int flags;

    file = (PdiFile *)pdiAllocMemoryLast(sizeof(PdiFile));
    file->path = (char *)pdiAllocMemoryLast(strlen(path) + 1);
    file->retry = retry;
    strcpy(file->path, path);
    flags = 0;
    while (*mode != '\0') {
        switch (*mode) {
        case 'a':
            flags |= SCE_WRONLY | SCE_CREAT | SCE_APPEND;
            flags &= ~SCE_TRUNC;
            break;
        case 'r':
            flags |= SCE_RDONLY;
            break;
        case 'w':
            flags |= SCE_WRONLY | SCE_CREAT | SCE_TRUNC;
            break;
        case '+':
            flags |= SCE_RDWR;
            flags &= ~SCE_TRUNC;
            break;
        case 'b':
            break;
        }
        mode++;
    }
    for (;;) {
        file->fd = open(path, flags);
        if (file->fd >= 0) {
            break;
        }
        if (!file->retry) {
            pdiFreeMemory(file->path);
            pdiFreeMemory(file);
            file = NULL;
            break;
        }
        DelayThread(1000);
    }
    return file;
}

void pdiFileClose(PdiFile *file) {
    close(file->fd);
    pdiFreeMemory(file->path);
    pdiFreeMemory(file);
}

int pdiFileRead(PdiFile *file, void *buf, int size) {
    int ret;

    for (;;) {
        ret = read(file->fd, buf, size);
        if (ret >= 0 || !file->retry) {
            break;
        }
        fileRetryDelay(file);
    }
    return ret;
}

int pdiFileWrite(PdiFile *file, const void *buf, int size) {
    int ret;

    for (;;) {
        ret = write(file->fd, buf, size);
        if (ret >= 0 || !file->retry) {
            break;
        }
        fileRetryDelay(file);
    }
    return ret;
}

int pdiFileSeek(PdiFile *file, int offset, int whence) {
    int ret;

    for (;;) {
        ret = lseek(file->fd, offset, whence);
        if (ret >= 0 || !file->retry) {
            break;
        }
        fileRetryDelay(file);
    }
    return ret;
}

int pdiFileTell(PdiFile *file) {
    int ret;

    for (;;) {
        ret = lseek(file->fd, 0, SCE_SEEK_CUR);
        if (ret >= 0 || !file->retry) {
            break;
        }
        fileRetryDelay(file);
    }
    return ret;
}

int pdiFileReadToRingBuf(PdiFileStream *stream) {
    PdiFile *file = stream->file;
    PdiRingBuf *rb = stream->ringBuf;
    unsigned int remain;

    rb->hasWriteJmp = 1;
    if (setjmp(rb->writeJmp) != 0) {
        return -1;
    }
    remain = stream->size;
    while (remain != 0) {
        unsigned int block = remain;
        unsigned int left;

        if (block >= stream->chunkSize) {
            block = stream->chunkSize;
        }
        pdiRingBufWaitWrite(rb, block);
        left = block;
        while (left != 0) {
            int linear = pdiRingBufGetWritableLinear(rb);
            if ((int)left < linear) {
                linear = left;
            }
            if (linear == 0) {
                return 0;
            }
            left -= linear;
            pdiFileRead(file, pdiRingBufGetWritePtr(rb), linear);
            pdiRingBufCommitWrite(rb, linear);
        }
        remain -= block;
    }
    return 0;
}

int pdiFileWriteFromRingBuf(PdiFileStream *stream) {
    PdiFile *file = stream->file;
    PdiRingBuf *rb = stream->ringBuf;
    unsigned int remain;

    rb->hasReadJmp = 1;
    if (setjmp(rb->readJmp) != 0) {
        return -1;
    }
    remain = stream->size;
    while (remain != 0) {
        unsigned int block = remain;
        unsigned int left;

        if (block >= stream->chunkSize) {
            block = stream->chunkSize;
        }
        pdiRingBufWaitRead(rb, block);
        left = block;
        while (left != 0) {
            int linear = pdiRingBufGetReadableLinear(rb);
            if ((int)left < linear) {
                linear = left;
            }
            if (linear == 0) {
                return 0;
            }
            left -= linear;
            pdiFileWrite(file, pdiRingBufGetReadPtr(rb), linear);
            pdiRingBufCommitRead(rb, linear);
        }
        remain -= block;
    }
    return 0;
}

void pdiFileReadThread(void *arg) {
    PdiFileStream *stream = (PdiFileStream *)arg;

    do {
        pdiFileSeek(stream->file, stream->offset, SCE_SEEK_SET);
        if (pdiFileReadToRingBuf(stream) != 0) {
            goto done;
        }
    } while (stream->loop);
    pdiRingBufSetEof(stream->ringBuf);
done:
    pdiExitJoinThread(&stream->thread);
}

void pdiFileWriteThread(void *arg) {
    PdiFileStream *stream = (PdiFileStream *)arg;

    do {
        pdiFileSeek(stream->file, stream->offset, SCE_SEEK_SET);
        if (pdiFileWriteFromRingBuf(stream) != 0) {
            break;
        }
    } while (stream->loop);
    pdiExitJoinThread(&stream->thread);
}
