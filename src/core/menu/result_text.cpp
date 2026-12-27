#include "core/system/pdistd_print_format.h"
#include "core/race/race_units.h"
#include "gt3/edition.h"
#include <string.h>
#include "core/graphics/ee_math.h"

extern int languageInfo;
extern "C" float *allocateHudVertices(int count);
extern "C" void submitHudStrip(float *vertices, void *normals, void *colors, void *texCoords, int count);

int garageNamesMatch(const char *a, const char *b) {
    if (!a || !b) return 0;
    if (a == b) return 1;
    char c;
    do {
        c = *a++;
        if (c != *b++) return 0;
    } while (c);
    return 1;
}

int textLess(const char *left, const char *right) {
    int n = strlen(left), m = strlen(right);
    for (int i = 0; ; ++i) {
        if (i >= n || i >= m) return n < m;
        if (left[i] < right[i]) return 1;
        if (left[i] > right[i]) return 0;
    }
}

void formatCreditsString(char *out, long long credits) {
    char tmp[64];
    char pad[64];
    pdistd::sprintf(out, "%ld", credits);
    int len = strlen(out);
    tmp[63] = '\0';
    int src = len - 1;
    int dst = 62;
    int count = 0;
    while (count < len) {
        ++count;
        char c = out[src--];
        tmp[dst--] = c;
        if (count % 3 == 0 && count < len) {
            tmp[dst--] = ',';
        }
    }
    strcpy(out, &tmp[dst + 1]);
}

void formatResultTime(char *out, int time) {
    if (time == 0x157529ff) {
        strcpy(out, "\x7f\x7f'\x7f\x7f.\x7f\x7f\x7f");
        return;
    }
    unsigned value = time;
    unsigned ms = value % 1000;
    value /= 1000;
    unsigned seconds = value % 60;
    value /= 60;
    unsigned minutes = value % 60;
    unsigned hours = value / 60;
    if (hours) pdistd::sprintf(out, "%d:%02d'%02d.%03d", hours, minutes, seconds, ms);
    else pdistd::sprintf(out, "%d'%02d.%03d", minutes, seconds, ms);
}

// Japanese results always use km/h; the other releases use the selected speed unit.
void formatResultSpeed(char *out, float speed) {
#if GT3_CONVERTED_UNITS
    const char *unit = raceUnits.speedLabel();
#endif
    if (speed <= 0.0f) {
#if !GT3_CONVERTED_UNITS
        strcpy(out, "\x7f\x7f\x7f.\x7fkm/h");
#else
        strcpy(out, "\x7f\x7f\x7f.\x7f");
        strcat(out, unit);
#endif
    } else {
#if !GT3_CONVERTED_UNITS
        float value = speed * 3.6f;
        pdistd::sprintf(out, "%d.%1dkm/h", int(value), int(value * 10.0f) % 10);
#else
        float value = raceUnits.speed(speed);
        pdistd::sprintf(out, "%d.%1d%s", int(value), int(value * 10.0f) % 10, unit);
#endif
    }
}

#if GT3_LOCALIZED_TEXT
void formatMcDateComponents(char *out, unsigned day, unsigned month, unsigned year, int full) {
    int language = languageInfo;
    if ((!full && int(year) >= 0) || (full && int(year) >= 2000)) {
        if (!language)
            pdistd::sprintf(out, "%02d/%02d/%02d", year, month, day);
        else
            pdistd::sprintf(out, "%02d/%02d/%02d", day, month, year);
    } else if (full) {
        if (!language)
            strcpy(out, "\x7f\x7f\x7f\x7f/\x7f\x7f/\x7f\x7f");
        else
            strcpy(out, "\x7f\x7f/\x7f\x7f/\x7f\x7f\x7f\x7f");
    } else {
        strcpy(out, "\x7f\x7f/\x7f\x7f/\x7f\x7f");
    }
}
#endif

// The first character of each string is read ahead of the comparison loop.
int stringHasPrefix(const char *prefix, const char *text) {
    char expected = *prefix, actual = *text;
    if (expected) {
        ++text;
        ++prefix;
        do {
            if (expected != actual) return 0;
            expected = *prefix++;
            actual = *text++;
        } while (expected);
    }
    return 1;
}

int endsWithText(const char *suffix, const char *text) {
    int n = strlen(suffix);
    int m = strlen(text);
    int i = 0;
    do {
        if (suffix[n-i] != text[m-i]) return 0;
    } while (++i <= n);
    return 1;
}

void clearTextBuffer(void *buffer, int size) {
    if (!(size & 3)) {
        for (int i = size / 4 - 1; i >= 0; --i) ((int *)buffer)[i] = 0;
    } else {
        for (int i = size - 1; i >= 0; --i) ((char *)buffer)[i] = 0;
    }
}

void narrowText(const unsigned short *source, char *out) {
    int i = 0;
    while (source[i]) {
        out[i] = source[i] & 0x7f;
        ++i;
    }
    out[i] = 0;
}

void readMenuArgString(char *dst, const char *src) {
    strcpy(dst, src);
    int i = strlen(dst);
    while (i >= 0 && dst[i] != '_') {
        --i;
    }
    if (i >= 0) {
        dst[i] = '\0';
    }
}

void insertPathPrefix(char *out, const char *path, const char *prefix) {
    char dir[128];
    char name[128];
    int len = strlen(path);
    strcpy(dir, path);
    int i = len - 1;
    while (i >= 0 && dir[i] != '/') {
        --i;
    }
    if (i >= 0) {
        strcpy(name, &path[i]);
        dir[i + 1] = '\0';
        pdistd::sprintf(out, "%s%s%s", dir, prefix, &name[1]);
    } else {
        pdistd::sprintf(out, "%s%s", prefix, path);
    }
}

void drawSlantedStrip(float x0, float y0, float z0, float x1, float y1, float z1, float width) {
    float dx = x1 - x0, dy = y1 - y0;
    float length = EeMath::sqrt(dx * dx + dy * dy);
    float offset = width * 0.5f / length * dy;
    float *v = allocateHudVertices(3);
    v[0] = x0 + offset;
    v[6] = x1 + offset;
    v[1] = y0 - 0.5f;
    v[2] = z0;
    v[3] = x0 - offset;
    v[4] = y0 + 0.5f;
    v[5] = z0;
    v[7] = y1 - 0.5f;
    v[8] = z1;
    v[9] = x1 - offset;
    v[10] = y1 + 0.5f;
    v[11] = z1;
    submitHudStrip(v, 0, 0, 0, 4);
}

void drawLinkBackdrop(float x, float y, float width, float height) {
    float *v = allocateHudVertices(3);
    width *= 0.5f;
    height *= 0.5f;
    v[0] = x - width;
    v[1] = y - height;
    v[2] = 0.0f;
    v[3] = x + width;
    v[4] = y - height;
    v[5] = 0.0f;
    v[6] = x - width;
    v[7] = y + height;
    v[8] = 0.0f;
    v[9] = x + width;
    v[10] = y + height;
    v[11] = 0.0f;
    submitHudStrip(v, 0, 0, 0, 4);
}
