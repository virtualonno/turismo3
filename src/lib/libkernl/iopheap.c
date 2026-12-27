/* PlayStation 2 EE kernel library (libkernl:iopheap). */
#include <sifrpc.h>
#include <sifdev.h>

static int _bind = -1;
static sceSifClientData cd __attribute__((aligned(64)));
static int rdata[16] __attribute__((aligned(64)));
static u_int _aih_data[16] __attribute__((aligned(64)));
static void *_fih_data[16] __attribute__((aligned(64)));

struct HeapLoadRequest {
    void *addr;
    char path[252];
};

static struct HeapLoadRequest _lih_data __attribute__((aligned(64)));

int sceSifInitIopHeap(void)
{
    int delay;

    for (;;) {
        if (sceSifBindRpc(&cd, 0x80000003, 0) < 0)
            return -1;
        if (cd.serve) {
            _bind = 0;
            break;
        }
        for (delay = 0x100000; delay--; )
            ;
    }
    return 0;
}

void *sceSifAllocIopHeap(u_int size)
{
    if (_bind < 0)
        return 0;
    _aih_data[0] = size;
    if (sceSifCallRpc(&cd, 1, 0, _aih_data, sizeof(_aih_data[0]),
                      rdata, sizeof(rdata[0]), 0, 0) < 0)
        return 0;
    return (void *)rdata[0];
}

int sceSifFreeIopHeap(void *addr)
{
    if (_bind < 0)
        return 0;
    _fih_data[0] = addr;
    if (sceSifCallRpc(&cd, 2, 0, _fih_data, sizeof(_fih_data[0]),
                      rdata, sizeof(rdata[0]), 0, 0) < 0)
        return -1;
    return rdata[0];
}

int sceSifLoadIopHeap(const char *path, void *addr)
{
    int i;

    if (_bind < 0)
        return 0;
    for (i = 0; i < 252 && (_lih_data.path[i] = path[i]); ++i)
        ;
    if (i == 252) {
        _lih_data.path[251] = 0;
        i = 251;
    }
    _lih_data.addr = addr;
    _lih_data.path[251] = 0;
    if (sceSifCallRpc(&cd, 3, 0, &_lih_data, i + 5,
                      rdata, sizeof(rdata[0]), 0, 0) < 0)
        return -1;
    return rdata[0];
}
