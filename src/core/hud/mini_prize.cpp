#ifdef __GNUG__
#pragma implementation "mini_prize_deferred.h"
#endif
#include "gt3/edition.h"
#include "core/camera/zoom_projection.h"
#include "core/graphics/pgl_buffer.h"
#include "core/graphics/pgl_matrix.h"
#include "core/graphics/prize_model.h"
#include "core/hud/prize_model_context_types.h"
#include "core/graphics/vram.h"
#include "core/hud/display_message_ref.h"
#include "core/hud/mini_prize.h"
#define MINI_PRIZE_OWNER
#include "mini_prize_deferred.h"
#include "core/hud/race_messages.h"
#include "core/system/pdistd_print_format.h"
#include "core/system/video_mode.h"
#include "core/system/virtual_slot.h"

struct PrizeDisplayState {
    unsigned char data[144];
    const VirtualSlot *vtable;
    void display(Surface *surface, float opacity) {
        const VirtualSlot &slot = vtable[5];
        reinterpret_cast<void (*)(void *, Surface *, float)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, surface, opacity);
    }
};

struct PrizeFileName : DisplayMessageRef {
    PrizeFileName(const char *file, int message) {
        original = file;
        index = message;
    }
};

struct LabelledPrize {
    const char *file;
    const char *label;
};

extern "C" {
void drawFilteredPrizeBase(void *, void *, void *) __asm__("drawFiltered__9PrizeBaseP7Surfacef");
}

const char *prizeCategories[] = {
    "", "a_easy_", "a_normal_", "a_hard_", "a_special_", "g_easy_", "g_normal_", "g_hard_", "g_special_"
};

// US/EU store translated message indices initialized at startup; JP keeps constant string labels directly.
#if GT3_LOCALIZED_TEXT
PrizeFileName prizeFileNames[3] = {
    PrizeFileName("gold.prm", RaceMessage::PrizeGold),
    PrizeFileName("silver.prm", RaceMessage::PrizeSilver),
    PrizeFileName("bronze.prm", RaceMessage::PrizeBronze),
};
#else
LabelledPrize prizeFileNames[3] = {
    { "gold.prm", "GOLD" },
    { "silver.prm", "SILVER" },
    { "bronze.prm", "BRONZE" },
};
#endif

float prizeSampleOffsets[2][2] = { {0.25f, 0.75f}, {0.75f, 0.25f} };

const char *missingPrizeLabel = "NO PRIZE";

// US/EU look up localized display messages; JP reads constant labels directly.
#if GT3_LOCALIZED_TEXT
const char *displayMessageText(const DisplayMessageRef *message, int translated) {
    if (!translated)
        return message->original;
    return RaceDisplayTranslations[message->index];
}
#endif

const char *licensePrizeName(unsigned int grade) {
    if (grade >= 3)
        return missingPrizeLabel;
#if GT3_LOCALIZED_TEXT
    return displayMessageText(&prizeFileNames[grade], 1);
#else
    return prizeFileNames[grade].label;
#endif
}

void buildPrizeData(char *buffer, const PrizeKey *key) {
    int category = key->category;
    if (category < 0 || key->index < 0) {
        pdistd::sprintf(buffer, "race/consolation.prm");
    } else {
        // JP reads the untranslated file name directly from LabelledPrize.
#if GT3_LOCALIZED_TEXT
        pdistd::sprintf(buffer, "race/%s%s", prizeCategories[category], displayMessageText(&prizeFileNames[key->index], 0));
#else
        pdistd::sprintf(buffer, "race/%s%s", prizeCategories[category], prizeFileNames[key->index].file);
#endif
    }
}

MiniPrize::MiniPrize() {}

MiniPrize::~MiniPrize() {}

void MiniPrize::release() {
    PrizeBase::release();
    current = PrizeKey();
}

void MiniPrize::load(const PrizeKey *key, int a, int b, int c) {
    if (key->category < 0 || current == *key)
        return;
    char buffer[128];
    buildPrizeData(buffer, key);
    loadPrizeData(this, buffer, a, b, c);
    current = *key;
}

void MiniPrize::presentActive() {
    if (model && visible == 1)
        model->present(&context);
}

void displayLicensePrize(PrizeDisplayState *prize, Surface *surface, float opacity) {
    prize->display(surface, opacity);
}

void MiniPrize::drawMiniPrize(void *arg) {
    drawFilteredPrizeBase(this, arg, reinterpret_cast<int *>(this) + 1);
}

void PrizeBase::drawFiltered(Surface *target, float weight) {
    if (!model || active != 1) return;
    pglPushAttrib(PGL_TARGET_BITS);
    pglEnable(PGL_COLOR_CLAMP);
    pglDisable(14);
    pglDepthMask(1);
    pglBlendFunc(1, 1, 1, 1);
    pglDisable(PGL_FOG);
    Surface sample(*target, 0);
    Surface result(*target, 1);
    Surface &depth = gGraphicsMemory.fieldDepth;
    pglMatrixMode(PGL_PROJECTION);
    pglPushMatrix();
    pglLoadIdentity();
    setProjection(0.0f, 0.0f);
    for (int i = 0; i < 2; ++i) {
        sample.copyFrom(target, PGL_NEAREST, PGL_NEAREST);
        sample.bindDraw();
        depth.bindDepth();
        setGraphOffset(prizeSampleOffsets[i][0], prizeSampleOffsets[i][1]);
        pglMatrixMode(PGL_MODELVIEW);
        pglPushMatrix();
        pglLoadIdentity();
        setHudDrawMode(PGL_CLEAR_DEPTH);
        drawModel(0);
        pglPopMatrix();
        result.bindRead();
        pglBlendBuffers(PGL_ACCUM_BLEND, 1.0f / (i + 1));
    }
    pglMatrixMode(PGL_PROJECTION);
    pglPopMatrix();
    target->bindRead();
    result.bindDraw();
    pglBlendBuffers(PGL_ACCUM_BLEND, weight);
    pglDisable(PGL_CULL_FACE);
    pglDisable(PGL_ALPHA_TEST);
    pglPopAttrib();
}
