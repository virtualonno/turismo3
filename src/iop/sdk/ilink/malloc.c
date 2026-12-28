#include "iop/intrman.h"
#include "iop/sysclib.h"
#include "iop/sysmem.h"
#include "iop/types.h"

#define MAGIC       0xef
#define NBUCKETS    30
#define MAX_SMALL   256

union overhead {
    union overhead *ov_next;
    struct {
        u_char ovu_magic;
        u_char ovu_index;
    } ovu;
};

#define ov_magic    ovu.ovu_magic
#define ov_index    ovu.ovu_index

static char *heap_base = NULL;
static char *heap_cur = NULL;
static int heap_size = 0;
static int heap_unit = 0x8000;
static int malloc_lock = 0;
static int realloc_srchlen = 4;

static union overhead *nextf[NBUCKETS];
static int pagesz;
static int pagebucket;

static void morecore(int bucket);
static int findbucket(union overhead *freep, int srchlen);

static int getpagesize(void) {
    return 256;
}

static int lock(int *oldstat) {
    return CpuSuspendIntr(oldstat);
}

static int unlock(int *oldstat) {
    return CpuResumeIntr(*oldstat);
}

static void *sbrk(int incr) {
    char *old;

    if (incr == 0) {
        if (heap_size == 0) {
            heap_cur = heap_base = (char *)AllocSysMemory(ALLOC_FIRST, heap_unit, NULL);
            heap_size = heap_unit;
        }
        return heap_cur;
    }

    for (;;) {
        if ((u_int)(heap_cur + incr) < (u_int)(heap_base + heap_size)) {
            old = heap_cur;
            heap_cur += incr;
            return old;
        }
        if (AllocSysMemory(ALLOC_LATER, heap_unit, heap_base + heap_size) == NULL) {
            return (void *)-1;
        }
        heap_size += heap_unit;
    }
}

void ilink_heap_free(void) {
    int oldstat;
    char *p;

    CpuSuspendIntr(&oldstat);
    p = heap_base;
    while (heap_size > 0) {
        FreeSysMemory(p);
        p += heap_unit;
        heap_size -= heap_unit;
    }
    heap_base = NULL;
    heap_cur = NULL;
    heap_size = 0;
    CpuResumeIntr(oldstat);
}

void *sys_malloc(size_t size) {
    return AllocSysMemory(ALLOC_FIRST, size, NULL);
}

int sys_free(void *ptr) {
    return FreeSysMemory(ptr);
}

void *ilink_malloc(size_t nbytes) {
    register union overhead *op;
    register int bucket;
    register int n;
    register unsigned amt;

    if (nbytes >= MAX_SMALL) {
        return AllocSysMemory(ALLOC_FIRST, nbytes, NULL);
    }

    lock(&malloc_lock);

    if (pagesz == 0) {
        pagesz = n = getpagesize();
        op = (union overhead *)sbrk(0);
        n = n - sizeof(*op) - ((int)op & (n - 1));
        if (n < 0) {
            n += pagesz;
        }
        if (n) {
            if (sbrk(n) == (void *)-1) {
                unlock(&malloc_lock);
                return NULL;
            }
        }
        bucket = 0;
        amt = 8;
        while ((unsigned)pagesz > amt) {
            amt <<= 1;
            bucket++;
        }
        pagebucket = bucket;
    }

    if (nbytes <= (unsigned)(n = pagesz - sizeof(*op))) {
        amt = 8;
        bucket = 0;
        n = -(int)sizeof(*op);
    } else {
        amt = pagesz;
        bucket = pagebucket;
    }

    while (nbytes > amt + n) {
        amt <<= 1;
        if (amt == 0) {
            return NULL;
        }
        bucket++;
    }

    if ((op = nextf[bucket]) == NULL) {
        morecore(bucket);
        if ((op = nextf[bucket]) == NULL) {
            unlock(&malloc_lock);
            return NULL;
        }
    }

    nextf[bucket] = op->ov_next;
    op->ov_magic = MAGIC;
    op->ov_index = bucket;
    unlock(&malloc_lock);
    return (void *)(op + 1);
}

static void morecore(int bucket) {
    register union overhead *op;
    register int sz;
    int amt;
    int nblks;

    sz = 1 << (bucket + 3);
    if (sz <= 0) {
        return;
    }
    if (sz < pagesz) {
        amt = pagesz;
        nblks = amt / sz;
    } else {
        amt = sz + pagesz;
        nblks = 1;
    }

    op = (union overhead *)sbrk(amt);
    if (op == (union overhead *)-1) {
        return;
    }

    nextf[bucket] = op;
    while (--nblks > 0) {
        op->ov_next = (union overhead *)((char *)op + sz);
        op = (union overhead *)((char *)op + sz);
    }
    op->ov_next = NULL;
}

void ilink_free(void *cp) {
    register int size;
    register union overhead *op;

    if (cp == NULL) {
        return;
    }
    op = (union overhead *)((char *)cp - sizeof(union overhead));
    if (op->ov_magic != MAGIC) {
        FreeSysMemory(cp);
        return;
    }
    size = op->ov_index;
    lock(&malloc_lock);
    op->ov_next = nextf[size];
    nextf[size] = op;
    unlock(&malloc_lock);
}

void *ilink_realloc(void *cp, size_t nbytes) {
    register u_int onb;
    register int i;
    union overhead *op;
    char *res;
    int was_alloced = 0;

    if (cp == NULL) {
        return ilink_malloc(nbytes);
    }
    if (nbytes == 0) {
        ilink_free(cp);
        return NULL;
    }

    lock(&malloc_lock);
    op = (union overhead *)((char *)cp - sizeof(union overhead));
    if (op->ov_magic == MAGIC) {
        was_alloced++;
        i = op->ov_index;
    } else {
        if ((i = findbucket(op, 1)) < 0 &&
            (i = findbucket(op, realloc_srchlen)) < 0) {
            i = NBUCKETS;
        }
    }

    onb = 1 << (i + 3);
    if (onb < (u_int)pagesz) {
        onb -= sizeof(*op);
    } else {
        onb += pagesz - sizeof(*op);
    }

    if (was_alloced) {
        if (i) {
            i = 1 << (i + 2);
            if (i < pagesz) {
                i -= sizeof(*op);
            } else {
                i += pagesz - sizeof(*op);
            }
        }
        if (nbytes <= onb && nbytes > (u_int)i) {
            unlock(&malloc_lock);
            return cp;
        }
    }

    unlock(&malloc_lock);
    if ((res = (char *)ilink_malloc(nbytes)) == NULL) {
        ilink_free(cp);
        return NULL;
    }
    memmove(res, cp, nbytes < onb ? nbytes : onb);
    ilink_free(cp);
    return res;
}

static int findbucket(union overhead *freep, int srchlen) {
    register union overhead *p;
    register int i, j;

    for (i = 0; i < NBUCKETS; i++) {
        j = 0;
        for (p = nextf[i]; p && j != srchlen; p = p->ov_next) {
            if (p == freep) {
                return i;
            }
            j++;
        }
    }
    return -1;
}
