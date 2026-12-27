#ifndef CORE_SYSTEM_ASYNC_LOAD_H
#define CORE_SYSTEM_ASYNC_LOAD_H

extern int loadProgress;
extern int loadError, loadStatus;
extern char loadPath[];
int isAsyncLoadIdle(void);
void startAsyncLoader(void);
int startAsyncLoad(const char *path, void *target);
void requestLoadCancellation(void);
void addLoadCallback(void (*invoke)(void *, void *), void *arg, void *data);
void dispatchLoadCallbacks(void);
void asyncLoadThread(void *arg);

#endif
