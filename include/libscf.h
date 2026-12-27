/* Clean-room PlayStation 2 System Configuration Library (libscf) ABI header. */
#ifndef _PS2SDK_LIBSCF_H
#define _PS2SDK_LIBSCF_H

#include <eetypes.h>
#include <libcdvd.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SCE_JAPANESE_LANGUAGE   0
#define SCE_ENGLISH_LANGUAGE    1
#define SCE_FRENCH_LANGUAGE     2
#define SCE_SPANISH_LANGUAGE    3
#define SCE_GERMAN_LANGUAGE     4
#define SCE_ITALIAN_LANGUAGE    5
#define SCE_DUTCH_LANGUAGE      6
#define SCE_PORTUGUESE_LANGUAGE 7

#define SCE_ASPECT_43   0
#define SCE_ASPECT_FULL 1
#define SCE_ASPECT_169  2

#define SCE_SPDIF_ON  0
#define SCE_SPDIF_OFF 1

typedef struct {
    short TimeZone;
    u_char Aspect;
    u_char DateNotation;
    u_char Language;
    u_char Spdif;
    u_char SummerTime;
    u_char TimeNotation;
} sceScfT10kConfig;


#define SCF_INTERNAL static
#define SCF_DBG_PRINTF(fmt, val) ((void)0)
#define SCF_ASSERT_COND(cond, line, expr) ((void)0)
#define SCF_ASSERT_NONNULL(ptr, line) ((void)0)

void sceScfSetT10kConfig(sceScfT10kConfig *config);
int sceScfGetLanguage(void);
int sceScfGetAspect(void);
int sceScfGetSpdif(void);
int sceScfGetTimeZone(void);
int sceScfGetDateNotation(void);
int sceScfGetSummerTime(void);
int sceScfGetTimeNotation(void);
void sceScfGetGMTfromRTC(sceCdCLOCK *rtc);
void sceScfGetLocalTimefromRTC(sceCdCLOCK *rtc);

#ifdef __cplusplus
}
#endif

#endif /* _PS2SDK_LIBSCF_H */
