#include "ee_hw.h"
#include "core/graphics/vram.h"
#include "core/hud/hud_texture.h"
#include "core/hud/race_messages.h"
#include "core/graphics/float_limits.h"
#include "core/system/pdistd_print_format.h"
#include "display_text_format.h"
#include "gt3/edition.h"
#include <float.h>
#include <string.h>

extern int raceStartupFlags[];

float alignedDisplayPosition(float pos, float size, int alignment);
void useStripTexture(PglTexture *texture);

static inline void setHudQuad(float *v, float x, float y, float right, float bottom) {
    v[0] = x;
    v[1] = y;
    v[4] = y;
    v[6] = x;
    v[2] = 0.0f;
    v[3] = right;
    v[5] = 0.0f;
    v[7] = bottom;
    v[8] = 0.0f;
    v[9] = right;
    v[10] = bottom;
    v[11] = 0.0f;
}

static inline void submitHudTexture(HudTexEnv *texture, float *vertices, int width, int height) {
    float u = (float)width / hudTextureSize(width);
    float v = (float)height / hudTextureSize(height);
    vertices[12] = 0.0f;
    vertices[13] = 0.0f;
    vertices[14] = u;
    vertices[15] = 0.0f;
    vertices[16] = 0.0f;
    vertices[17] = v;
    vertices[18] = u;
    vertices[19] = v;
    gVramPool.uploadTexTable((TexTable *)texture);
    useStripTexture(texture->tex);
    submitHudStrip(vertices, 0, 0, vertices + 12, 4);
}

void drawHudTexture(HudTexEnv *texture, float x, float y, int alignX, int alignY) {
    if (!texture) return;
    float *vertices = allocateHudVertices(5);
    int width = ((texture->tex->clamp >> 14) & 1023) + 1;
    int height = ((texture->tex->clamp >> 34) & 1023) + 1;
    float left = alignedDisplayPosition(x, (float)width, alignX);
    float top = alignedDisplayPosition(y, (float)height, alignY);
    setHudQuad(vertices, left, top, left + width, top + height);
    submitHudTexture(texture, vertices, width, height);
}

void drawSizedHudTexture(HudTexEnv *texture, float x, float y, float w, float h, int alignX, int alignY) {
    if (!texture) return;
    float left = alignedDisplayPosition(x, w, alignX);
    float top = alignedDisplayPosition(y, h, alignY);
    float right = left + w, bottom = top + h;
    float *vertices = allocateHudVertices(5);
    int width = ((texture->tex->clamp >> 14) & 1023) + 1;
    int height = ((texture->tex->clamp >> 34) & 1023) + 1;
    setHudQuad(vertices, left, top, right, bottom);
    submitHudTexture(texture, vertices, width, height);
}

void drawHudRectangle(int x, int y, int width, int height) {
    submitHudRectangle(x, y, width, height);
}

void drawHudFrame(int x, int y, int width, int height, int border) {
    float *v = allocateHudVertices(6);
    v[0] = x + border;
    v[1] = y;
    v[2] = 0.0f;
    v[3] = x + width - border;
    v[4] = y;
    v[5] = 0.0f;
    v[6] = x;
    v[7] = y + border;
    v[8] = 0.0f;
    v[9] = x + width;
    v[10] = y + border;
    v[11] = 0.0f;
    v[12] = x;
    v[13] = y + height - border;
    v[14] = 0.0f;
    v[15] = x + width;
    v[16] = y + height - border;
    v[17] = 0.0f;
    v[18] = x + border;
    v[19] = y + height;
    v[20] = 0.0f;
    v[21] = x + width - border;
    v[22] = y + height;
    v[23] = 0.0f;
    submitHudStrip(v, 0, 0, 0, 8);
}

float alignedDisplayPosition(float pos, float size, int alignment) {
    float offset = 0.0f;
    if ((alignment & 4) && raceStartupFlags[0]) offset = 106.66667f;
    float half = size * 0.5f;
    alignment &= 3;
    if (!alignment) return pos - offset;
    if (alignment == 1) return pos + offset - size;
    return pos - half;
}

int alignedDisplayPosition(int pos, int size, int alignment) {
    int offset = 0;
    if ((alignment & 4) && raceStartupFlags[0]) offset = 106;
    switch (alignment & 3) {
    case 0: return pos - offset;
    case 1: return pos + offset - size;
    case 2:
    default: return pos - (size >> 1);
    }
}

struct NoticeDigits { unsigned long glyphs; } __attribute__((packed));

void formatNoticeTime(char *text, int time) {
    if (time < 0 || time == 359999999) {
        // 0x7f is the empty digit in the race font.
        unsigned long blanks = 0x7f7f;
        EE_PCPYH_INPLACE(blanks);
        EE_PEXTLH_INPLACE(blanks, 0x7f2e277f);
        ((NoticeDigits *)text)->glyphs = blanks;
        text[8] = 0;
        return;
    }
    if (time > 59999999) time = 59999999;
    char *end = text + 8;
    if (time >= 6000000) end = text + 10;
    else if (time >= 600000) end = text + 9;
    *end-- = 0;
    int i;
    for (i = 0; i < 3; ++i) {
        *end-- = '0' + time % 10;
        time /= 10;
    }
    end -= 4;
    end[4] = '.';
    end[3] = '0' + time % 10;
    time /= 10;
    end[2] = '0' + time % 6;
    time /= 6;
    end[1] = '\'';
    for (i = 0; i < 3 && (i < 1 || time); ++i) {
        *end-- = '0' + time % 10;
        time /= 10;
    }
}

extern const char blankDisplaySpeed[6] = "\177\177\177.\177";

void formatDisplaySpeed(char *text, float speed) {
    if (speed <= 0.0f || speed == FLT_MAX) {
        memcpy(text, blankDisplaySpeed, sizeof(blankDisplaySpeed));
        return;
    }
    speed = clamp(speed, 0.0f, 999.9f);
    pdistd::sprintf(text, "%.1f", speed);
}

#if GT3_LOCALIZED_TEXT
#if !GT3_MULTI_LANGUAGE_BOOT
static const char *rankOrdinals[] = {
    RaceDisplayTranslations[37], RaceDisplayTranslations[38], RaceDisplayTranslations[39],
    RaceDisplayTranslations[40], RaceDisplayTranslations[41], RaceDisplayTranslations[42],
    RaceDisplayTranslations[43], RaceDisplayTranslations[44], RaceDisplayTranslations[45],
    RaceDisplayTranslations[46], RaceDisplayTranslations[47], RaceDisplayTranslations[48]
};
#endif

// Japan has no formatter: its rank display owns nine fixed labels. The European
// release picks each ordinal straight from the translations. The American one
// indexes a copy made at startup.
const char *formatRankOrdinal(int rank) {
#if GT3_MULTI_LANGUAGE_BOOT
    switch (rank) {
    case 1: return RaceDisplayTranslations[37];
    case 2: return RaceDisplayTranslations[38];
    case 3: return RaceDisplayTranslations[39];
    case 4: return RaceDisplayTranslations[40];
    case 5: return RaceDisplayTranslations[41];
    case 6: return RaceDisplayTranslations[42];
    case 7: return RaceDisplayTranslations[43];
    case 8: return RaceDisplayTranslations[44];
    case 9: return RaceDisplayTranslations[45];
    case 10: return RaceDisplayTranslations[46];
    case 11: return RaceDisplayTranslations[47];
    case 12: return RaceDisplayTranslations[48];
    }
#else
    if ((unsigned)(rank - 1) < 12) return rankOrdinals[rank - 1];
#endif
    return "";
}
#endif

void copyDisplayText(char *dest, const char *text, int capacity) {
    if (!text)
        text = "";
    if (capacity < 0) {
        strcpy(dest, text);
    } else {
        strncpy(dest, text, capacity - 1);
        dest[capacity - 1] = '\0';
    }
}
