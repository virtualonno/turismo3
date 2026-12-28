#include "sdk/libsd/sd_internal.h"

static u_char s_silent_adpcm[16] = {
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7
};

void _sd_init_voices(void)
{
    volatile int i;
    u_short *src = (u_short *)s_silent_adpcm;
    volatile u_short *p0 = (volatile u_short *)0xbf900000;
    volatile u_short *p1 = (volatile u_short *)0xbf900400;
    volatile u_short *addr0 = (volatile u_short *)0xbf9001c0;
    volatile u_short *addr1 = (volatile u_short *)0xbf9005c0;
    u_short tmp;

    *(volatile u_short *)0xbf9001a8 = 0;
    *(volatile u_short *)0xbf9001aa = 0x2800;

    for (i = 0; i < 16; i++) {
        *(volatile u_short *)0xbf9001ac = *src++;
    }

    tmp = *(volatile u_short *)0xbf90019a;
    *(volatile u_short *)0xbf90019a = (tmp & 0xffcf) | 0x0010;
    while ((*(volatile u_short *)0xbf900344 & 0x0400) != 0)
        ;
    tmp = *(volatile u_short *)0xbf90019a;
    *(volatile u_short *)0xbf90019a = tmp & 0xffcf;

    for (i = 0; i < 24; i++) {
        *p0++ = *p1++ = 0;
        *p0++ = *p1++ = 0;
        *p0++ = *p1++ = 0x3fff;
        *p0++ = *p1++ = 0;
        *p0 = *p1 = 0;
        p0 += 4;
        p1 += 4;

        *addr0++ = *addr1++ = 0;
        *addr0 = *addr1 = 0x2800;
        addr0 += 5;
        addr1 += 5;
    }

    *(volatile u_short *)0xbf9001a0 = *(volatile u_short *)0xbf9005a0 = 0xffff;
    *(volatile u_short *)0xbf9001a2 = *(volatile u_short *)0xbf9005a2 = 0x00ff;
    for (i = 0; i < 0xc34; i++)
        ;

    *(volatile u_short *)0xbf9001a4 = *(volatile u_short *)0xbf9005a4 = 0xffff;
    *(volatile u_short *)0xbf9001a6 = *(volatile u_short *)0xbf9005a6 = 0x00ff;
    for (i = 0; i < 0xc34; i++)
        ;

    *(volatile u_short *)0xbf900340 = *(volatile u_short *)0xbf900342 = 0;
}
