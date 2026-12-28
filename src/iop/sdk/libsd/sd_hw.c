#include "sdk/libsd/sd_internal.h"

void _sd_init_dma_regs(void)
{
    *(volatile u_int *)0xbf801404 = 0xbf900000;
    *(volatile u_int *)0xbf80140c = 0xbf900800;
    *(volatile u_int *)0xbf8010f0 |= 0x00080000;
    *(volatile u_int *)0xbf801570 |= 0x00000008;
    *(volatile u_int *)0xbf801014 = 0x200b31e1;
    *(volatile u_int *)0xbf801414 = 0x200b31e1;
}

void _sd_init_spdif(int ps1_mode)
{
    *(volatile u_short *)0xbf9007c6 = 0x0900;
    *(volatile u_short *)0xbf9007c8 = 0x0200;
    if (ps1_mode != 0)
        *(volatile u_short *)0xbf9007c8 = 0x0000;
    *(volatile u_short *)0xbf9007ca = 0x0008;
}

void _sd_init_hw(void)
{
    _sd_init_dma_regs();
    _sd_init_spdif(0);
}

void _sd_init_core(int flag)
{
    *(volatile u_short *)0xbf9007c0 = 0xc032;
    if (flag == 0) {
        *(volatile u_short *)0xbf90019a = 0xc000;
        *(volatile u_short *)0xbf90059a = 0xc001;
    } else {
        *(volatile u_short *)0xbf90019a = 0xc080;
        *(volatile u_short *)0xbf90059a = 0xc081;
    }

    *(volatile u_short *)0xbf900188 = 0xffff;
    *(volatile u_short *)0xbf90018a = 0x00ff;
    *(volatile u_short *)0xbf900190 = 0xffff;
    *(volatile u_short *)0xbf900192 = 0x00ff;
    *(volatile u_short *)0xbf90018c = 0xffff;
    *(volatile u_short *)0xbf90018e = 0x00ff;
    *(volatile u_short *)0xbf900194 = 0xffff;
    *(volatile u_short *)0xbf900196 = 0x00ff;

    *(volatile u_short *)0xbf900588 = 0xffff;
    *(volatile u_short *)0xbf90058a = 0x00ff;
    *(volatile u_short *)0xbf900590 = 0xffff;
    *(volatile u_short *)0xbf900592 = 0x00ff;
    *(volatile u_short *)0xbf90058c = 0xffff;
    *(volatile u_short *)0xbf90058e = 0x00ff;
    *(volatile u_short *)0xbf900594 = 0xffff;
    *(volatile u_short *)0xbf900596 = 0x00ff;

    *(volatile u_short *)0xbf900198 = 0x0ff0;
    *(volatile u_short *)0xbf900598 = 0x0ffc;

    if (flag == 0) {
        *(volatile u_short *)0xbf900760 = 0;
        *(volatile u_short *)0xbf900762 = 0;
        *(volatile u_short *)0xbf900788 = 0;
        *(volatile u_short *)0xbf90078a = 0;
        *(volatile u_short *)0xbf900764 = 0;
        *(volatile u_short *)0xbf900766 = 0;
        *(volatile u_short *)0xbf90078c = 0;
        *(volatile u_short *)0xbf90078e = 0;
        *(volatile u_short *)0xbf90033c = 0x000e;
        *(volatile u_short *)0xbf90073c = 0x000f;
    }

    *(volatile u_short *)0xbf900768 = 0;
    *(volatile u_short *)0xbf90076a = 0;
    *(volatile u_short *)0xbf900790 = 0x7fff;
    *(volatile u_short *)0xbf900792 = 0x7fff;
    *(volatile u_short *)0xbf90076c = 0;
    *(volatile u_short *)0xbf90076e = 0;
    *(volatile u_short *)0xbf900794 = 0;
    *(volatile u_short *)0xbf900796 = 0;
}

void _sd_init_ps1(void)
{
    *(volatile u_short *)0xbf9007c0 = 0xc032;

    *(volatile u_short *)0xbf900188 = 0xffff;
    *(volatile u_short *)0xbf90018a = 0x00ff;
    *(volatile u_short *)0xbf900190 = 0xffff;
    *(volatile u_short *)0xbf900192 = 0x00ff;
    *(volatile u_short *)0xbf90018c = 0xffff;
    *(volatile u_short *)0xbf90018e = 0x00ff;
    *(volatile u_short *)0xbf900194 = 0xffff;
    *(volatile u_short *)0xbf900196 = 0x00ff;

    *(volatile u_short *)0xbf900198 = 0x0fff;
    *(volatile u_short *)0xbf90033c = 0x0003;
    _sd_init_spdif(1);
}
