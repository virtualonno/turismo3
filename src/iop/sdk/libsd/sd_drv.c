#include <stdarg.h>
#include "iop/intrman.h"
#include "iop/loadcore.h"
#include "iop/stdio.h"
#include "iop/thbase.h"
#include "iop/thevent.h"
#include "sdk/libsd/sd_internal.h"

#define SPU2_REG16(base, core) ((volatile u_short *)((base)) + ((core) << 9))
#define DMAC_REG32(base, ch)   ((volatile u_int *)((volatile u_short *)((base)) + ((ch) * 0x220)))
#define DMAC_REG16(base, ch)   ((volatile u_short *)((base)) + ((ch) * 0x220))

char g_sd_version[16] = "PsIIlibsd   2230";
volatile u_short *g_sd_spu2_base = (volatile u_short *)0xbf900000;
volatile u_int *g_sd_dpcr = (volatile u_int *)0xbf8010f0;
volatile u_int *g_sd_spu_delay = (volatile u_int *)0xbf801014;
u_int g_sd_trans_addr[2] = { 0, 0 };
int g_sd_trans_mode[2] = { 0, 0 };
volatile int g_sd_trans_status[2] = { 1, 1 };

static int s_dma_dir = 0;
static volatile u_int s_dma_addr = 0;
static u_int s_dma_blocks = 0;

static volatile int s_block_side[2];
static volatile u_int s_block_addr[2];
static volatile int s_block_size[2];

int _sd_reset(int flag)
{
    u_int count;
    int i;
    (void)flag;

    *(volatile u_short *)0xbf9007c0 = 0x0000;
    _sd_wait(2);
    *(volatile u_short *)0xbf9007c0 = 0x8000;
    _sd_wait(1);

    *g_sd_dpcr |= 0x000b0000;

    g_sd_spu2_base[g_sd_core * 20 + 0x3b0] = 0;
    g_sd_spu2_base[g_sd_core * 20 + 0x3b1] = 0;
    g_sd_spu2_base[g_sd_core * 20 + 0x5b0] = 0;
    g_sd_spu2_base[g_sd_core * 20 + 0x5b1] = 0;

    for (g_sd_core = 0; (u_int)g_sd_core < 2; g_sd_core++) {
        g_sd_trans_mode[g_sd_core] = 0;
        g_sd_trans_addr[g_sd_core] = 0;
        *((volatile u_short *)0xbf9001b0 + g_sd_core * 0x200) = 0;
        g_sd_spu2_base[g_sd_core * 0x200 + 0xcd] = 0;
        _sd_wait(1);
        g_sd_spu2_base[g_sd_core * 0x200 + 0xcd] = 0x8000;
        g_sd_spu2_base[g_sd_core * 20 + 0x3b0] = 0;
        g_sd_spu2_base[g_sd_core * 20 + 0x3b1] = 0;

        count = 0;
        while ((g_sd_spu2_base[g_sd_core * 0x200 + 0x1a2] & 0x07ff) != 0) {
            if (++count > 0xf00) {
                printf("SPU:T/O [%s]\n", "wait (reset)");
                break;
            }
            _sd_wait(1);
        }

        g_sd_spu2_base[g_sd_core * 0x200 + 0xd2] = 0xffff;
        g_sd_spu2_base[g_sd_core * 0x200 + 0xd3] = 0xffff;
    }

    for (i = 0; i < 2; i++) {
        g_sd_core = 1;
        g_sd_spu2_base[(g_sd_core << 9) + 0xc0] = 0;
        g_sd_spu2_base[(g_sd_core << 9) + 0xc1] = 0;
        g_sd_spu2_base[(g_sd_core << 9) + 0xc2] = 0;
        g_sd_spu2_base[(g_sd_core << 9) + 0xc3] = 0;
    }

    g_sd_core = 0;
    return 0;
}

void _sd_set_rev_reg_addr(int reg, u_int val)
{
    u_int v = val << 2;
    volatile u_short *p = (volatile u_short *)((((g_sd_core << 9) + reg) << 1) + (u_int)g_sd_spu2_base);

    p[0] = v >> 16;
    p[1] = v;
}

void _sd_set_addr(int reg, u_int addr, int is_byte_addr)
{
    if (is_byte_addr == 0) {
        volatile u_short *p = (volatile u_short *)((((g_sd_core << 9) + reg) << 1) + (u_int)g_sd_spu2_base);
        u_int v = addr << 2;
        p[0] = v >> 16;
        p[1] = v;
    } else {
        volatile u_short *p = (volatile u_short *)((((g_sd_core << 9) + reg) << 1) + (u_int)g_sd_spu2_base);
        p[0] = addr >> 17;
        p[1] = addr >> 1;
    }
}

void _sd_dma_write_mode(int ch)
{
    volatile u_int *reg = (volatile u_int *)((ch << 10) + (u_int)g_sd_spu_delay);
    *reg = (*reg & 0xf0ffffff) | 0x20000000;
}

void _sd_dma_read_mode(int ch)
{
    volatile u_int *reg = (volatile u_int *)((ch << 10) + (u_int)g_sd_spu_delay);
    *reg = (*reg & 0xf0ffffff) | 0x22000000;
}

void _sd_wait_loop(int count)
{
    volatile int i;
    volatile int v;
    (void)count;

    v = 13;
    for (i = 0; i < 120; i++) {
        v *= 13;
    }
}

void _sd_wait(int count)
{
    if (QueryIntrContext() != 0) {
        int i;
        for (i = 0; i < count; i++)
            _sd_wait_loop(1);
    } else {
        DelayThread(count * 21);
    }
}

int _sd_dma_ctrl(int cmd, ...)
{
    va_list ap;
    int ch = cmd >> 4;
    int dma_off = ch * 0x110;
    volatile u_int *chcr = (volatile u_int *)0xbf8010c8 + dma_off;
    int ret = 0;
    u_short attr;
    u_int arg;

    va_start(ap, cmd);

    switch (cmd & 0xf) {
    case 4:
        attr = g_sd_spu2_base[(ch << 9) + 0xcd];
        if ((attr & 0x0030) != 0 || (*chcr & 0x01000000) != 0) {
            ret = -1;
        }
        break;

    case 2:
        arg = va_arg(ap, u_int);
        g_sd_trans_addr[ch] = arg;
        g_sd_spu2_base[(ch << 9) + 0xd5] = (u_short)g_sd_trans_addr[ch];
        g_sd_spu2_base[(ch << 9) + 0xd4] = (short)((int)g_sd_trans_addr[ch] >> 16);
        break;

    case 1:
        attr = g_sd_spu2_base[(ch << 9) + 0xcd];

        s_dma_dir = 0;
        ret = -1;
        if ((attr & 0x0030) == 0 && (*chcr & 0x01000000) == 0) {
            ret = 0;
            g_sd_spu2_base[(ch << 9) + 0xcd] = (attr & 0xffcf) | 0x0020;
        }
        break;

    case 0:
        attr = g_sd_spu2_base[(ch << 9) + 0xcd];

        s_dma_dir = 1;
        ret = -1;
        if ((attr & 0x0030) == 0 && (*chcr & 0x01000000) == 0) {
            ret = 0;
            g_sd_spu2_base[(ch << 9) + 0xcd] = attr | 0x0030;
        }
        break;

    case 3:
        if (s_dma_dir == 1)
            _sd_dma_read_mode(ch);
        else
            _sd_dma_write_mode(ch);

        arg = va_arg(ap, u_int);
        s_dma_addr = arg;
        arg = va_arg(ap, u_int);
        s_dma_blocks = (arg >> 6) + ((arg & 0x3f) != 0);

        *((volatile u_int *)0xbf8010c0 + dma_off) = s_dma_addr;
        *((volatile u_short *)((volatile u_int *)0xbf8010c4 + dma_off)) = 0x0010;
        *((volatile u_short *)((volatile u_int *)0xbf8010c6 + dma_off)) = s_dma_blocks;
        if (s_dma_dir == 1)
            *chcr = 0x01000200;
        else
            *chcr = 0x01000201;

        ret = s_dma_blocks << 6;
        break;

    default:
        break;
    }

    va_end(ap);
    return ret;
}

int _sd_io_write(u_char *addr, u_int size, int ch)
{
    u_short *src = (u_short *)addr;
    int core_off;
    u_short attr;

    if (_sd_dma_ctrl((ch << 4) | 4) != 0)
        return -1;

    g_sd_spu2_base[(ch << 9) + 0xd5] = (u_short)g_sd_trans_addr[ch];
    g_sd_spu2_base[(ch << 9) + 0xd4] = (short)((int)g_sd_trans_addr[ch] >> 16);

    core_off = ch << 9;
    while (size != 0) {
        int chunk = (size <= 0x40) ? (int)size : 0x40;
        int i;
        u_int count;

        for (i = 0; i < chunk; i += 2) {
            *((volatile u_short *)0xbf9001ac + core_off) = *src++;
        }

        attr = *((volatile u_short *)0xbf90019a + core_off);
        *((volatile u_short *)0xbf90019a + core_off) = (attr & 0xffcf) | 0x0010;

        count = 0;
        while ((*((volatile u_short *)0xbf900344 + core_off) & 0x0400) != 0) {
            if (++count > 0xf00) {
                printf("SPU:T/O [%s]\n", "wait (wrdy H -> L)");
                break;
            }
            _sd_wait(1);
        }

        size -= chunk;
    }

    attr = *((volatile u_short *)0xbf90019a + core_off);
    *((volatile u_short *)0xbf90019a + core_off) = attr & 0xffcf;
    return 0;
}

int _sd_dma_intr_handler(void *arg)
{
    SdIntrData *data = (SdIntrData *)arg;
    int mode = data->mode;
    int is_write = 1;
    int ch = mode & 0xff;
    int dma_off;

    if (mode & 0x0200)
        is_write = 0;

    if ((mode & 0x0100) == 0) {
        int count = 0;
        volatile u_short *statx = SPU2_REG16(0xbf900344, ch);

        while ((*statx & 0x0080) == 0) {
            if (++count > 0x01000000) {
                printf("SPU:T/O [%s]\n", "wait (SPU2_STATX_DREQ)");
                break;
            }
        }

        g_sd_spu2_base[(ch << 9) + 0xcd] &= 0xffcf;
        {
            u_int w = 0;
            while ((g_sd_spu2_base[(ch << 9) + 0xcd] & 0x0030) != 0) {
                if (++w > 0xf00)
                    break;
            }
        }

        iSetEventFlag(g_sd_evf[ch], 1);

        if (g_sd_trans_intr[ch] != NULL) {
            g_sd_trans_status[ch] = 1;
            g_sd_trans_intr[ch](ch, data->arg);
        } else if (g_sd_trans_cb[ch] != NULL) {
            g_sd_trans_status[ch] = 1;
            g_sd_trans_cb[ch]();
        } else {
            g_sd_dma_finish[ch] = 1;
        }
    } else {
        dma_off = ch * 0x220;

        if ((mode & 0x1000) == 0) {
            *SPU2_REG16(0xbf90019a, ch) &= 0xffcf;
            *SPU2_REG16(0xbf9001b0, ch) = 0;
        } else {
            s_block_side[ch] = 1 - s_block_side[ch];
            *((volatile u_int *)0xbf8010c0 + dma_off / 2) =
                s_block_addr[ch] + s_block_side[ch] * s_block_size[ch];
            *DMAC_REG16(0xbf8010c6, ch) =
                (s_block_size[ch] / 64) + ((s_block_size[ch] % 64) > 0);
            *((volatile u_int *)0xbf8010c8 + dma_off / 2) =
                0x01000200 | is_write;
        }

        if (g_sd_trans_intr[ch] != NULL) {
            g_sd_trans_intr[ch](ch, data->arg);
        } else if (g_sd_trans_cb[ch] != NULL) {
            g_sd_trans_cb[ch]();
        }
    }

    if (!is_write)
        FlushDcache();

    return 1;
}

int _sd_block_stop(int ch)
{
    int c = ch & 1;
    int dma_off = c * 0x220;
    volatile u_short *adma = SPU2_REG16(0xbf9001b0, c);

    if (((*adma >> c) & 1) == 0)
        return -1;

    {
        u_int madr = *DMAC_REG32(0xbf8010c0, c);

        *((volatile u_int *)0xbf8010c8 + dma_off / 2) &= 0xfeffffff;
        *SPU2_REG16(0xbf90019a, c) &= 0xffcf;
        *adma = 0;
        return (s_block_side[c] << 24) | (madr & 0x00ffffff);
    }
}

u_int _sd_block_stat(int ch)
{
    u_int madr = 0;

    if ((*SPU2_REG16(0xbf9001b0, ch) >> ch) & 1) {
        madr = *DMAC_REG32(0xbf8010c0, ch);
    }

    return (s_block_side[ch] << 24) | (madr & 0x00ffffff);
}

int _sd_block_write_from(u_char *addr, u_int size, short ch, u_short mode,
                         u_char *start_addr)
{
    int c = ch & 1;
    u_short attr = *SPU2_REG16(0xbf90019a, c);
    int spu_off = c << 9;
    int dma_off = c * 0x220;
    u_int offset;
    int rem;

    if ((attr & 0x0030) != 0)
        return -1;
    if ((*((volatile u_int *)0xbf8010c8 + dma_off / 2) & 0x01000000) != 0)
        return -1;

    if (start_addr == NULL)
        start_addr = addr;

    offset = (u_int)(start_addr - addr);
    s_block_addr[c] = (u_int)addr;
    s_block_side[c] = 0;
    s_block_size[c] = size;

    if (offset >= size) {
        if ((mode & SD_BLOCK_LOOP) == 0)
            return -1;
        s_block_side[c]++;
        offset -= size;
    }

    rem = size - offset;
    if ((rem % 1024) > 0) {
        rem = ((rem / 1024) + 1) << 10;
        start_addr = addr + (s_block_side[c] * size + (size - rem));
    }

    attr = *((volatile u_short *)0xbf90019a + spu_off);
    *((volatile u_short *)0xbf90019a + spu_off) = attr & 0xffcf;
    *((volatile u_short *)0xbf9001a8 + spu_off) = 0;
    *((volatile u_short *)0xbf9001aa + spu_off) = 0;
    *((volatile u_short *)0xbf9001b0 + spu_off) = 1 << c;
    _sd_dma_write_mode(c);

    *((volatile u_int *)0xbf8010c0 + dma_off / 2) = (u_int)start_addr;
    *((volatile u_short *)0xbf8010c4 + dma_off) = 0x0010;
    *((volatile u_short *)0xbf8010c6 + dma_off) = (rem / 64) + ((rem % 64) > 0);
    *((volatile u_int *)0xbf8010c8 + dma_off / 2) = 0x01000201;

    return size;
}

int _sd_block_write(u_char *addr, u_int size, short ch, u_short mode)
{
    int c = ch & 1;
    u_short attr = *SPU2_REG16(0xbf90019a, c);
    u_short dma_off = c * 0x220;
    (void)mode;

    if ((attr & 0x0030) != 0)
        return -1;
    if ((*(volatile u_int *)((volatile u_short *)0xbf8010c8 + dma_off) & 0x01000000) != 0)
        return -1;

    s_block_addr[c] = (u_int)addr;
    s_block_side[c] = 0;
    s_block_size[c] = size;

    attr = *SPU2_REG16(0xbf90019a, c);
    *SPU2_REG16(0xbf90019a, c) = attr & 0xffcf;
    *SPU2_REG16(0xbf9001a8, c) = 0;
    *SPU2_REG16(0xbf9001aa, c) = 0;
    *SPU2_REG16(0xbf9001b0, c) = 1 << c;
    _sd_dma_write_mode(c);

    *(volatile u_int *)((volatile u_short *)0xbf8010c0 + dma_off) = (u_int)addr;
    *DMAC_REG16(0xbf8010c4, c) = 0x0010;
    *DMAC_REG16(0xbf8010c6, c) =
        (s_block_size[c] / 64) + ((s_block_size[c] % 64) > 0);
    *(volatile u_int *)((volatile u_short *)0xbf8010c8 + dma_off) = 0x01000201;

    return size;
}

int _sd_block_read(u_char *addr, u_int size, short ch, u_short mode)
{
    int c = ch & 1;
    u_short attr = *SPU2_REG16(0xbf90019a, c);
    u_short dma_off = c * 0x220;

    if ((attr & 0x0030) != 0)
        return -1;
    if ((*(volatile u_int *)((volatile u_short *)0xbf8010c8 + dma_off) & 0x01000000) != 0)
        return -1;

    s_block_addr[c] = (u_int)addr;
    s_block_side[c] = 0;
    s_block_size[c] = size;

    attr = *SPU2_REG16(0xbf90019a, c);
    *SPU2_REG16(0xbf90019a, c) = attr & 0xffcf;
    *SPU2_REG16(0xbf9001a8, c) = 0;
    *SPU2_REG16(0xbf9001aa, c) = ((mode & 0x0f00) << 1) + 0x0400;
    *SPU2_REG16(0xbf9001ae, c) = (mode & 0xf000) >> 11;
    _sd_wait(3);

    *SPU2_REG16(0xbf9001b0, c) = 4;
    _sd_dma_read_mode(c);

    *(volatile u_int *)((volatile u_short *)0xbf8010c0 + dma_off) = (u_int)addr;
    *DMAC_REG16(0xbf8010c4, c) = 0x0010;
    *DMAC_REG16(0xbf8010c6, c) =
        (s_block_size[c] / 64) + ((s_block_size[c] % 64) > 0);
    *(volatile u_int *)((volatile u_short *)0xbf8010c8 + dma_off) = 0x01000200;

    return size;
}

int _sd_voice_write(int ch, u_char *addr, u_int size)
{
    if (g_sd_trans_mode[ch] == 0) {
        if (_sd_dma_ctrl((ch << 4) | 4) != 0)
            return -1;
        _sd_dma_ctrl((ch << 4) | 2, g_sd_trans_addr[ch]);
        _sd_dma_ctrl((ch << 4) | 1);
        size = _sd_dma_ctrl((ch << 4) | 3, addr, size);
    } else {
        if (_sd_io_write(addr, size, ch) != 0)
            return -1;
    }
    return size;
}

int _sd_voice_read(int ch, u_char *addr, u_int size)
{
    if (_sd_dma_ctrl((ch << 4) | 4) != 0)
        return -1;
    _sd_dma_ctrl((ch << 4) | 2, g_sd_trans_addr[ch]);
    _sd_dma_ctrl((ch << 4) | 0);
    _sd_dma_ctrl((ch << 4) | 3, addr, size);
    return size;
}
