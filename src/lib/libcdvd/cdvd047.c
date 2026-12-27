/* EE stream controls in the Japanese libcdvd revision. */
#include <eekernel.h>
#include <sif.h>
#include <sifrpc.h>
#include <libcdvd.h>

extern int cdvd_debug;
extern int printf__6pdistdPCce(const char *, ...);
#define CD_PRINTF printf__6pdistdPCce

int cdvd_stream_status = 0;
sceCdRMode cdvd_stream_mode __attribute__((section(".bss"))) = {0};

int sceCdStream(u_int lbn, u_int nsectors, void *buf, int cmd, sceCdRMode *mode);

int sceCdStInit(u_int bufmax, u_int bankmax, void *iop_bufaddr)
{
    cdvd_stream_status = 0;
    return sceCdStream(bufmax, bankmax, iop_bufaddr, 5, &cdvd_stream_mode);
}

int sceCdStStart(u_int lbn, sceCdRMode *mode)
{
    cdvd_stream_status = 1;
    return sceCdStream(lbn, 0, 0, 1, mode);
}

int sceCdStSeekF(u_int lbn)
{
    return sceCdStream(lbn, 0, 0, 9, &cdvd_stream_mode);
}

int sceCdStSeek(u_int lbn)
{
    return sceCdStream(lbn, 0, 0, 4, &cdvd_stream_mode);
}

int sceCdStStop(void)
{
    cdvd_stream_status = 0;
    return sceCdStream(0, 0, 0, 3, &cdvd_stream_mode);
}

int sceCdStRead(u_int sectors, u_int *buf, u_int mode, u_int *err)
{
    u_int cur_size;
    u_int read_size;
    u_int st_err;
    u_int ret;

    if (cdvd_debug > 0)
        CD_PRINTF("sceCdStRead call read size= %d mode= %d\n", sectors, mode);

    if (cdvd_stream_status == 0)
        return 0;

    {
        u_int err_tmp = 0;
        cur_size = 0;
        sceSifWriteBackDCache(buf, sectors * 2048);

        if (mode != 0) {
            do {
                ret = sceCdStream(0, sectors - cur_size, (u_char *)buf + cur_size * 2048, 2, &cdvd_stream_mode);
                read_size = ret & 0xffff;
                st_err = ret >> 16;
                cur_size += read_size;
                if (st_err) {
                    err_tmp = st_err;
                    if (cdvd_debug > 0)
                        CD_PRINTF("sceCdStRead BLK Read cur_size= %d read_size= %d req_size= %d err 0x%x\n",
                                  cur_size, read_size, sectors, st_err);
                } else {
                    if (read_size == 0)
                        CD_DELAY(8);
                }
            } while (cur_size != sectors && (st_err == 0 || read_size != 0));
            if (cdvd_debug > 0)
                CD_PRINTF("sceCdStRead BLK Read Ended\n");
            *err = err_tmp;
        } else {
            ret = sceCdStream(0, sectors, buf, 2, &cdvd_stream_mode);
            st_err = ret >> 16;
            cur_size = ret & 0xffff;
            *err = st_err;
        }
    }
    return cur_size;
}

int sceCdStPause(void)
{
    cdvd_stream_status = 0;
    if (cdvd_debug > 0)
        CD_PRINTF("sceCdStPause call\n");
    return sceCdStream(0, 0, 0, 7, &cdvd_stream_mode);
}

int sceCdStResume(void)
{
    cdvd_stream_status = 1;
    if (cdvd_debug > 0)
        CD_PRINTF("sceCdStResume call\n");
    return sceCdStream(0, 0, 0, 8, &cdvd_stream_mode);
}

int sceCdStStat(void)
{
    if (cdvd_debug > 0)
        CD_PRINTF("sceCdStStat call\n");
    return sceCdStream(0, 0, 0, 6, &cdvd_stream_mode);
}
