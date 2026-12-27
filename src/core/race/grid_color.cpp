#include <math.h>
#include "core/garage/car_color_database.h"
#include "core/race/preset_race.h"
#include "core/system/pdistd_random.h"

struct ColorCandidate {
    unsigned int colorId;
    float weight;
    float r;
    float g;
    float b;
    float len;
};

struct ColorPalette {
    int count;
    ColorCandidate items[32];
};

struct GridPalettes {
    int count;
    ColorPalette palettes[7];
};

static inline unsigned int readSwatchWord(const volatile int &word) {
    return (unsigned int)word;
}

float colorSimilarity(const ColorCandidate *a, const ColorCandidate *b) {
    float r1 = a->r, g1 = a->g, b1 = a->b, len1 = a->len;
    float r2 = b->r, g2 = b->g, b2 = b->b, len2 = b->len;
    if (r1 == r2 && g1 == g2 && b1 == b2 && len1 == len2)
        return 1.0f;
    float dot = r1 * r2 + g1 * g2 + b1 * b2;
    float red1 = r1 * len1, green1 = g1 * len1, blue1 = b1 * len1;
    float red2 = r2 * len2, green2 = g2 * len2, blue2 = b2 * len2;
    float dr = red1 - red2;
    float dg = green1 - green2;
    float db = blue1 - blue2;
    float distance = sqrt(dr * dr + dg * dg + db * db);
    const float diagonal = 1.7320508f;
    float score = (diagonal - distance) / diagonal * dot;
    if (score < 0.0f) return 0.0f;
    if (score > 1.0f) return 1.0f;
    return score;
}

// A colour's name entry carries its swatch as packed RGB in the last word.
void makeColorCandidate(ColorCandidate *candidate, unsigned int colorId) {
    const CarColorNameEntry *entry = g_carColorDatabase.findColorNameEntry(colorId);
    float r = (readSwatchWord(entry->pad) & 0xff) / 255.0f;
    float g = (((unsigned int)entry->pad >> 8) & 0xff) / 255.0f;
    float b = (((unsigned int)entry->pad >> 16) & 0xff) / 255.0f;
    float length = sqrt(r * r + g * g + b * b);
    if (length == 0.0f)
        length = 1.0f;
    r /= length;
    g /= length;
    b /= length;
    candidate->colorId = colorId;
    candidate->r = r;
    candidate->g = g;
    candidate->b = b;
    candidate->len = length;
}

void sortColorPalette(ColorPalette *palette) {
    for (int i = 0; i < palette->count; ++i) {
        ColorCandidate key;
        key = palette->items[i];
        for (int j = 0; j < i; ++j) {
            ColorCandidate *cur = &palette->items[j];
            if (key.weight < cur->weight) {
                ColorCandidate tmp;
                tmp = *cur;
                *cur = key;
                key = tmp;
            }
        }
        palette->items[i] = key;
    }
}

// Every car starts with its available colours, earlier ones slightly favoured;
// each weight is then divided by the colour's resemblance to every other one on
// the grid. A car whose colour is already settled counts only close matches,
// but heavily.
void buildGridPalettes(PresetRace *race, GridPalettes *colors) {
    const CarColorDatabase &database = g_carColorDatabase;
    int count = race->grid->count;
    colors->count = count;
    int i, j;
    for (i = 0; i < count; ++i) {
        EntryCarSpec *spec = &race->grid->cars[i]->spec;
        ColorPalette *palette = &colors->palettes[i];
        unsigned long car = spec->carId();
        unsigned int color = spec->color;
        if (color == 0xffffffffU) {
            int available = database.getColorCount(car);
            float decay = 0.984375f;
            float weight = 1.0f;
            palette->count = available;
            float total = 0.0f;
            for (j = 0; j < available; ++j) {
                ColorCandidate *candidate = &palette->items[j];
                makeColorCandidate(candidate, database.getColorId(car, j));
                candidate->weight = weight;
                total += weight;
                weight *= decay;
            }
            for (j = 0; j < available; ++j)
                palette->items[j].weight /= total;
        } else {
            palette->count = 1;
            makeColorCandidate(&palette->items[0], color);
            palette->items[0].weight = 1.0f;
        }
    }
    for (i = 0; i < count; ++i) {
        ColorPalette *palette = &colors->palettes[i];
        float total = 0.0f;
        for (j = 0; j < palette->count; ++j) {
            ColorCandidate *candidate = &palette->items[j];
            float resemblance = 1.0f;
            for (int k = 0; k < count; ++k) {
                ColorPalette *other = &colors->palettes[k];
                for (int l = 0; l < other->count; ++l) {
                    if (i == k && j == l)
                        continue;
                    float similarity = colorSimilarity(candidate, &other->items[l]);
                    if (other->count == 1) {
                        for (int power = 0; power < 6; ++power)
                            similarity *= similarity;
                        similarity *= 10000.0f;
                    }
                    resemblance += similarity;
                }
            }
            candidate->weight *= 1.0f / resemblance;
            total += candidate->weight;
        }
        sortColorPalette(palette);
        for (j = 0; j < palette->count; ++j)
            palette->items[j].weight /= total;
    }
}

void assignGridColors(PresetRace *race, unsigned int *seed) {
    int count = race->grid->count;
    for (int i = 0; i < count; ++i) {
        EntryCarSpec *spec = &race->grid->cars[i]->spec;
        if (spec->color == 0xffffffffU) {
            GridPalettes colors;
            buildGridPalettes(race, &colors);
            ColorPalette *palette = &colors.palettes[i];
            int last = palette->count - 1;
            int j;
            for (j = 0; j < last; ++j) {
                if (pdistd::randFloat01(seed) < palette->items[j].weight)
                    break;
            }
            spec->setColorId(palette->items[j].colorId);
        }
    }
}
