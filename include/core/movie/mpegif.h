#ifndef INCLUDE_CORE_MOVIE_MPEGIF_H
#define INCLUDE_CORE_MOVIE_MPEGIF_H
#pragma interface

namespace mpeg { struct Decoder; }

class mpegif {
public:
    char requestedFile[0x40];
    char path[0x40];
    unsigned int fileSize;
    int fileSectorStart;
    int width;
    int height;
    char currentFile[0x40];
    char fileInfo[0x40];
    int startSector;
    int curSector;
    int isMemory;
    int useAudioWait;
    int playMode;
    int threadId;
    void *stack;
    mpeg::Decoder *player;
    int decoderPriority;
    int streamPriority;
    int preloadPriority;
    int highPriority;
    int waitThreadId;
    int waitThreadSema;
    int streamReserved;
    int status;

    mpegif(int *prio, int w, int h);
    void preload(const char *name, int size);
    void freePreload(void);
    int sendCmd(int cmd, const char *name);
    void startThread(const char *name, int useAudioWait, int playMode);
    int getPos(int *outPos, int *outCount);
    int control(const char *name, int useAudioWait, int playMode, int cmd);
    int checkStatus(void);
    void cmd2(void);
    void abort(void);
    float getProgress(void);
    void sleepWait(void);
    void wakeupCheck(void);
    static void threadEntry(void *arg);
    void runLoop(void);
    void streamLoop(void);
    int isPlaying(void);
    int isWaiting(void);
    void stop(void);
    int play2(const char *name, int useAudioWait, int playMode);
    int play(const char *name, int useAudioWait, int playMode);

    virtual ~mpegif();
};

#endif /* INCLUDE_CORE_MOVIE_MPEGIF_H */
