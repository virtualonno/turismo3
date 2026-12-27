#ifndef CORE_SYSTEM_LOAD_CALLBACK_QUEUE_H
#define CORE_SYSTEM_LOAD_CALLBACK_QUEUE_H

struct LoadCallback {
    void (*invoke)(void *, void *);
    void *arg;
    void *data;

    LoadCallback() {}
    LoadCallback(const LoadCallback &other) {
        invoke = other.invoke;
        arg = other.arg;
        data = other.data;
    }
    void clear() { invoke = 0; arg = 0; data = 0; }
};

/* Ring of completions handed from the loading code to its worker thread. */
struct LoadCallbackQueue {
    LoadCallback entries[16];
    int count, head, tail;

    void reset();
    LoadCallback pop();
};

extern LoadCallbackQueue loadCallbacks;
void queueLoadCallback(LoadCallbackQueue *queue, const LoadCallback *callback);

#endif
