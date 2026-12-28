#include "iop/stdio.h"
#include "iop/sysclib.h"
#include "iop/types.h"

struct srom_data {
    u_int magic;
    u_int checksum;
    u_int guid[2];
    u_int bid;
    u_int ee;
    u_int gs;
    u_int iop;
    u_int spu2;
    u_int pcic;
    u_int bb;
    u_int modelid;
    u_char reserved[0x50];
    u_char strings[252][32];
    u_char padding[0x10000 - 0x80 - 252 * 32];
};

static u_int srom_checksum(u_int *buf);

#ifdef VERSION_JP
extern int link_dprintf(const char *fmt, ...);

struct srom_data srom_buf __asm__("cmn_99_srom_buf");

int srom_get_entry(int type, void *buf, int size) {
    volatile u_char *src = (volatile u_char *)0xbfbf0000;
    u_char *dst = (u_char *)&srom_buf;
    u_int i;
    u_int sum;

    for (i = 0; i < 0x10000; i++) {
        *dst++ = *src++;
    }

    sum = srom_checksum((u_int *)&srom_buf);
    if (sum != 0) {
        link_dprintf("# checksum error %d\n", sum);
        return 1;
    }

    switch (type) {
    case 1:
        if (size != 4) {
            link_dprintf("# illegal buffer size : magic\n");
            return 1;
        }
        *(u_int *)buf = srom_buf.magic;
        break;
    case 2:
        if (size != 4) {
            link_dprintf("# illegal buffer size : checksum\n");
            return 1;
        }
        *(u_int *)buf = srom_buf.checksum;
        break;
    case 3:
        if (size != 8) {
            link_dprintf("# illegal buffer size : guid \n");
            return 1;
        }
        ((u_int *)buf)[0] = srom_buf.guid[0];
        ((u_int *)buf)[1] = srom_buf.guid[1];
        break;
    case 4:
        if (size != 4) {
            link_dprintf("# illegal buffer size : bid\n");
            return 1;
        }
        *(u_int *)buf = srom_buf.bid;
        break;
    case 5:
        if (size != 4) {
            link_dprintf("# illegal buffer size : ee\n");
            return 1;
        }
        *(u_int *)buf = srom_buf.ee;
        break;
    case 6:
        if (size != 4) {
            link_dprintf("# illegal buffer size : gs\n");
            return 1;
        }
        *(u_int *)buf = srom_buf.gs;
        break;
    case 7:
        if (size != 4) {
            link_dprintf("# illegal buffer size : iop\n");
            return 1;
        }
        *(u_int *)buf = srom_buf.iop;
        break;
    case 8:
        if (size != 4) {
            link_dprintf("# illegal buffer size : spu2\n");
            return 1;
        }
        *(u_int *)buf = srom_buf.spu2;
        break;
    case 9:
        if (size != 4) {
            link_dprintf("# illegal buffer size : pcic\n");
            return 1;
        }
        *(u_int *)buf = srom_buf.pcic;
        break;
    case 10:
        if (size != 4) {
            link_dprintf("# illegal buffer size : bb\n");
            return 1;
        }
        *(u_int *)buf = srom_buf.bb;
        break;
    case 11:
        if (size != 4) {
            link_dprintf("# illegal buffer size : modelid\n");
            return 1;
        }
        *(u_int *)buf = srom_buf.modelid;
        break;
    case 50:
        link_dprintf("string field...\n");
        return 0;
    default:
        link_dprintf("# unknown entry\n");
        return 1;
    }
    return 0;
}

int srom_get_string(const char *key, char *out) {
    volatile u_char *src = (volatile u_char *)0xbfbf0000;
    u_char *dst = (u_char *)&srom_buf;
    int i;
    int len;
    u_int sum;

    for (i = 0; (u_int)i < 0x10000; i++) {
        *dst++ = *src++;
    }

    sum = srom_checksum((u_int *)&srom_buf);
    if (sum != 0) {
        link_dprintf("# checksum error %d\n", sum);
        return 1;
    }

    len = strlen(key);
    for (i = 0; i < 252; i++) {
        if (srom_buf.strings[i][0] != '\0' &&
            strncmp((char *)srom_buf.strings[i], key, len) == 0 &&
            srom_buf.strings[i][len] == '=') {
            memcpy(out, &srom_buf.strings[i][len + 1], 32 - len);
            return 0;
        }
    }
    return 1;
}

#else /* !VERSION_JP */

static struct srom_data *srom_ptr = (struct srom_data *)0xbfbf0000;

int srom_get_entry(int type, void *buf, int size) {
    volatile u_char *src = (volatile u_char *)0xbfbf0000;
    u_char *dst = (u_char *)srom_ptr;
    u_int i;
    u_int sum;

    for (i = 0; i < 0x10000; i++) {
        *dst++ = *src++;
    }

    sum = srom_checksum((u_int *)srom_ptr);
    if (sum != 0) {
        printf("# checksum error %d\n", sum);
        return 1;
    }

    switch (type) {
    case 3:
        if (size != 8) {
            printf("# illegal buffer size : guid \n");
            return 1;
        }
        ((u_int *)buf)[0] = srom_ptr->guid[0];
        ((u_int *)buf)[1] = srom_ptr->guid[1];
        break;
    case 11:
        if (size != 4) {
            printf("# illegal buffer size : modelid\n");
            return 1;
        }
        *(u_int *)buf = srom_ptr->modelid;
        break;
    default:
        printf("# unknown entry\n");
        return 1;
    }
    return 0;
}

int srom_get_string(const char *key, char *out) {
    int i;
    int len;
    u_int sum;

    sum = srom_checksum((u_int *)srom_ptr);
    if (sum != 0) {
        printf("# checksum error %d\n", sum);
        return 1;
    }

    len = strlen(key);
    for (i = 0; i < 252; i++) {
        if (srom_ptr->strings[i][0] != '\0' &&
            strncmp((char *)srom_ptr->strings[i], key, len) == 0 &&
            srom_ptr->strings[i][len] == '=') {
            memcpy(out, &srom_ptr->strings[i][len + 1], 32 - len);
            return 0;
        }
    }
    return 1;
}

#endif /* VERSION_JP */

static u_int srom_checksum(u_int *buf) {
    u_int *p = buf;
    u_int sum = 0;
    int limit = 0x4000;

    while ((p - buf) < limit) {
        sum += *p++;
    }
    return sum;
}
