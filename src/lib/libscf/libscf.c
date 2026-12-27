/* Clean-room PlayStation 2 System Configuration Library (libscf:libscf). */
#include <stdio.h>
#include <eekernel.h>
#include <sifdev.h>
#include <libscf.h>

/* PS2 SDK 2.2.x libscf enables debug printf and __assert checks. */
#undef SCF_INTERNAL
#undef SCF_DBG_PRINTF
#undef SCF_ASSERT_COND
#undef SCF_ASSERT_NONNULL
#define SCF_INTERNAL
#define SCF_DBG_PRINTF(fmt, val) printf(fmt, val)
#define SCF_ASSERT_COND(cond, line, expr) \
    if (!(cond)) { __assert("libscf.c", (line), (expr)); }
#define SCF_ASSERT_NONNULL(ptr, line) \
    if ((ptr) == 0) { __assert("libscf.c", (line), #ptr " != NULL"); }

extern void __assert(const char *file, int line, const char *failedexpr);

typedef struct {
    u_int spdifMode : 1;
    u_int screenType : 2;
    u_int videoOutput : 1;
    u_int japLanguage : 1;
    u_int ps1drvConfig : 8;
    u_int version : 3;
    u_int language : 5;
    int timezoneOffset : 11;
} ScfConfigParam;

typedef struct {
    u_char reserved2 : 4;
    u_char daylightSaving : 1;
    u_char timeFormat : 1;
    u_char dateFormat : 2;
} ScfConfigParam2;

#if SDK_RELEASE >= 200
static char __ps2_libinfo__[16] __attribute__((aligned(8))) = {
    'P', 's', 'I', 'I', 'l', 'i', 'b', 's', 'c', 'f', ' ', ' ',
    '0' + (SDK_RELEASE / 100), '0' + ((SDK_RELEASE / 10) % 10), '0', '0',
};
#endif

SCF_INTERNAL sceScfT10kConfig gConfig = { 540, 0, 0, 0, 0, 0, 0 };
SCF_INTERNAL char gRomName[15] = "";

SCF_INTERNAL void convertfrombcd(sceCdCLOCK *prtc);
SCF_INTERNAL void converttobcd(sceCdCLOCK *prtc);
SCF_INTERNAL void addhour(sceCdCLOCK *prtc);
SCF_INTERNAL void subhour(sceCdCLOCK *prtc);
SCF_INTERNAL void AdjustTime(sceCdCLOCK *prtc, int diff);

SCF_INTERNAL char *GetRomName(void)
{
    int fd;

    if (gRomName[0] == 0) {
        fd = sceOpen("rom0:ROMVER", SCE_RDONLY);
        if (fd == -1) {
            printf("Can't open rom0:ROMVER\n");
        }
        if (sceRead(fd, gRomName, 14) == -1) {
            printf("Can't read rom error\n");
        }
        sceClose(fd);
    }
    return gRomName;
}

SCF_INTERNAL int IsT10K(void)
{
    if (gRomName[0] == 0) {
        GetRomName();
    }
    return gRomName[4] == 'T';
}

int sceScfGetLanguage(void)
{
    ScfConfigParam p;
    int r;

    GetOsdConfigParam(&p);
    if (IsT10K()) {
        r = gConfig.Language;
    } else {
        GetOsdConfigParam(&p);
        if (p.version == 0) {
            r = p.japLanguage;
        } else {
            r = p.language;
        }
    }
    return r;
}

void sceScfSetT10kConfig(sceScfT10kConfig *config)
{
    gConfig = *config;
}

int sceScfGetAspect(void)
{
    ScfConfigParam p;

    if (IsT10K()) {
        return gConfig.Aspect;
    }
    GetOsdConfigParam(&p);
    return p.screenType;
}

int sceScfGetSpdif(void)
{
    ScfConfigParam p;

    if (IsT10K()) {
        return gConfig.Spdif;
    }
    GetOsdConfigParam(&p);
    return p.spdifMode;
}

int sceScfGetTimeZone(void)
{
    ScfConfigParam p;
    int tz;

    if (IsT10K()) {
        tz = gConfig.TimeZone;
    } else {
        GetOsdConfigParam(&p);
        if (p.version == 0) {
            tz = 540;
        } else {
            tz = p.timezoneOffset;
            SCF_DBG_PRINTF("Timezone=%d\n", tz);
        }
    }
    return tz;
}

int sceScfGetDateNotation(void)
{
    ScfConfigParam p;
    ScfConfigParam2 p2;
    int r;

    if (IsT10K()) {
        r = gConfig.DateNotation;
    } else {
        GetOsdConfigParam(&p);
        if (p.version == 0) {
            r = 0;
        } else {
            GetOsdConfigParam2(&p2, 1, 1);
            r = p2.dateFormat;
            SCF_DBG_PRINTF("DateNotation=%d\n", r);
        }
    }
    return r;
}

int sceScfGetSummerTime(void)
{
    ScfConfigParam p;
    ScfConfigParam2 p2;
    int r;

    if (IsT10K()) {
        r = gConfig.SummerTime;
    } else {
        GetOsdConfigParam(&p);
        if (p.version == 0) {
            r = 0;
        } else {
            GetOsdConfigParam2(&p2, 1, 1);
            r = p2.daylightSaving;
            SCF_DBG_PRINTF("SummerTime=%d\n", r);
        }
    }
    return r;
}

int sceScfGetTimeNotation(void)
{
    ScfConfigParam p;
    ScfConfigParam2 p2;
    int r;

    if (IsT10K()) {
        r = gConfig.TimeNotation;
    } else {
        GetOsdConfigParam(&p);
        if (p.version == 0) {
            r = 0;
        } else {
            GetOsdConfigParam2(&p2, 1, 1);
            r = p2.timeFormat;
            SCF_DBG_PRINTF("TimeNotation=%d\n", r);
        }
    }
    return r;
}

SCF_INTERNAL u_char tobcd(u_char c)
{
    SCF_ASSERT_COND(c <= 99, 281, "c <=99");
    return (c / 10) * 6 + c;
}

SCF_INTERNAL u_char frombcd(u_char c)
{
    u_char t;
    SCF_ASSERT_COND(c <= 0x99, 294, "c <= 0x99");
    t = (c >> 4) * 6;
    return c - t;
}

SCF_INTERNAL void convertfrombcd(sceCdCLOCK *prtc)
{
    SCF_ASSERT_NONNULL(prtc, 306);
    prtc->year = frombcd(prtc->year);
    prtc->month = frombcd(prtc->month);
    prtc->day = frombcd(prtc->day);
    prtc->hour = frombcd(prtc->hour);
    prtc->minute = frombcd(prtc->minute);
    prtc->second = frombcd(prtc->second);
}

SCF_INTERNAL void converttobcd(sceCdCLOCK *prtc)
{
    SCF_ASSERT_NONNULL(prtc, 321);
    prtc->year = tobcd(prtc->year);
    prtc->month = tobcd(prtc->month);
    prtc->day = tobcd(prtc->day);
    prtc->hour = tobcd(prtc->hour);
    prtc->minute = tobcd(prtc->minute);
    prtc->second = tobcd(prtc->second);
}

SCF_INTERNAL void adddate(sceCdCLOCK *prtc)
{
    char days[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

    SCF_ASSERT_NONNULL(prtc, 336);
    prtc->day++;
    if (((prtc->year) % 4) == 0) {
        days[1] = 29;
    }
    if (days[prtc->month - 1] < prtc->day) {
        prtc->day = 1;
        prtc->month++;
        if (prtc->month == 13) {
            if (prtc->year == 99) {
                prtc->year = 0;
            } else {
                prtc->year++;
            }
            prtc->month = 1;
        }
    }
}

SCF_INTERNAL void subdate(sceCdCLOCK *prtc)
{
    char days[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

    SCF_ASSERT_NONNULL(prtc, 360);
    prtc->day--;
    if (((prtc->year) % 4) == 0) {
        days[1] = 29;
    }
    if (prtc->day == 0) {
        prtc->month--;
        if (prtc->month == 0) {
            if (prtc->year == 0) {
                prtc->year = 99;
            } else {
                prtc->year--;
            }
            prtc->month = 12;
        }
        prtc->day = days[prtc->month - 1];
    }
}

SCF_INTERNAL void addhour(sceCdCLOCK *prtc)
{
    SCF_ASSERT_NONNULL(prtc, 385);
    prtc->hour++;
    if (prtc->hour == 24) {
        prtc->hour = 0;
        adddate(prtc);
    }
}

SCF_INTERNAL void subhour(sceCdCLOCK *prtc)
{
    SCF_ASSERT_NONNULL(prtc, 398);
    if (prtc->hour == 0) {
        prtc->hour = 23;
        subdate(prtc);
    } else {
        prtc->hour--;
    }
}

SCF_INTERNAL void AdjustTime(sceCdCLOCK *prtc, int diff)
{
    int min;

    SCF_ASSERT_NONNULL(prtc, 416);
    SCF_ASSERT_COND(-60 * 24 <= diff && diff <= 60 * 24, 417, "-60*24<=diff && diff <= 60*24");
    convertfrombcd(prtc);
    min = prtc->minute + diff;
    if (min >= 0) {
        while (min > 60) {
            addhour(prtc);
            min -= 60;
        }
    } else {
        while (min < 0) {
            min += 60;
            subhour(prtc);
        }
    }
    prtc->minute = min;
    converttobcd(prtc);
}

void sceScfGetGMTfromRTC(sceCdCLOCK *prtc)
{
    SCF_ASSERT_NONNULL(prtc, 444);
    AdjustTime(prtc, -540);
}

void sceScfGetLocalTimefromRTC(sceCdCLOCK *prtc)
{
    int tz;
    int st;

    tz = sceScfGetTimeZone();
    st = sceScfGetSummerTime() * 60 - 540;
    tz += st;
    SCF_ASSERT_NONNULL(prtc, 455);
    AdjustTime(prtc, tz);
}
