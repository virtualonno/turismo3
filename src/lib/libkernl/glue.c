/* PlayStation 2 EE kernel library (libkernl:glue). */
#include <eekernel.h>
#include <eeregs.h>

extern int *__errno(void);
extern int sceTtyInit(void);
extern int sceTtyWrite(const char *buf, int len);
extern int sceTtyRead(char *buf, int len);
extern void print(const char *s);
extern char _end[];

static int ttyinit = 0;

#define VBLANK_START (1u << INTC_VBLANK_S)

void sceResetttyinit(void)
{
    ttyinit = 0;
    sceTtyInit();
}

void VSync(void)
{
    volatile u_int *stat = INTC_STAT;
    *stat = VBLANK_START;
    while (!(*stat & VBLANK_START))
        ;
    *stat = VBLANK_START;
}

long VSync2(void)
{
    struct {
        volatile int flag;
        volatile long result;
    } sync;
    sync.flag = 0;
    SetVSyncFlag((int *)&sync.flag, (long *)&sync.result);
    {
        volatile u_int *stat = INTC_STAT;
        *stat = VBLANK_START;
        while (!(*stat & VBLANK_START) && !sync.flag)
            ;
        *stat = VBLANK_START;
    }
    return sync.result;
}

int write(int fd, const char *buf, int len)
{
    if (fd == 1 || fd == 2) {
        if (!ttyinit) {
            if (!sceTtyInit())
                return -1;
            ttyinit = 1;
        }
        return sceTtyWrite(buf, len);
    }
    return -1;
}

int read(int fd, char *buf, int len)
{
    if (fd == 0) {
        if (!ttyinit) {
            if (!sceTtyInit())
                return -1;
            ttyinit = 1;
        }
        return sceTtyRead(buf, len);
    }
    return -1;
}

int open(const char *name, int flags)
{
    *__errno() = 5; /* EIO */
    return -1;
}

int close(int fd)
{
    return -1;
}

int ioctl(int fd, int req, void *arg)
{
    return -1;
}

int lseek(int fd, int offset, int whence)
{
    return -1;
}

void *sbrk(u_int increment)
{
    static char *heap_ptr = _end;
    u_int enabled;
    char *next, *old;

    __asm__ __volatile__("mfc0 %0, $12" : "=r"(enabled));
    enabled &= 0x10000;
    if (enabled) {
        u_int _eb;
        do {
            __asm__ __volatile__("di");
            EE_SYNC_P();
            __asm__ __volatile__("mfc0 %0, $12" : "=r"(_eb));
        } while (_eb & 0x10000);
    }
    next = heap_ptr + increment;

    if (next > (char *)EndOfHeap()) {
        *__errno() = 12; /* ENOMEM */
        if (enabled)
            __asm__ __volatile__("ei");
        return (void *)-1;
    }
    old = heap_ptr;
    heap_ptr = next;
    if (enabled)
        __asm__ __volatile__("ei");
    return old;
}

int isatty(int fd)
{
    return 1;
}

int fstat(int fd, void *buffer)
{
    struct FileStatus {
        u_short device, inode;
        u_int mode;
        u_char reserved[64];
        long blockSize;
    } *st = (struct FileStatus *)buffer;

    st->mode = 0x2000;
    st->blockSize = 0;
    return 0;
}

int getpid(void)
{
    return 1;
}

int kill(int pid, int sig)
{
    if (pid == 1)
        Exit(sig);
    return 0;
}

int stat(const char *path, void *buf)
{
    *__errno() = 5; /* EIO */
    return -1;
}

int unlink(const char *path)
{
    *__errno() = 5; /* EIO */
    return -1;
}

