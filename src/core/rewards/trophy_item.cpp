#include <new>
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/records_menu_arg_type.h"
#include "core/garage/reguration_result.h"
#include "core/system/unit_arena_64.h"
#include "core/menu/operator_list.h"
#include "core/graphics/prize_matrix.h"
#include "core/hud/prize_model_context_types.h"
#pragma implementation "trophy_item.h"
#include "trophy_item.h"
#include "core/menu/smart_index_double_range.h"
#include "core/garage/garage_random.h"
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_buffer.h"
#include "core/graphics/pgl_matrix.h"
#include "core/graphics/vram.h"
#include "core/menu/item_def.h"
#include "core/rewards/prize_control_base.h"
#include "core/rewards/license_get_control.h"
#include "core/rewards/prize_items.h"
#include "core/rewards/saved_game.h"
#include "core/rewards/trophy_selection.h"
#include "core/rewards/trophy_weight.h"
#include "core/system/pdistd_print_format.h"
#include "core/system/pdistd_random.h"
#include "core/system/video_mode.h"
#include "prize_counter_items.h"
#include "core/rewards/trophy_get_control_type.h"
#include "core/rewards/prize_control.h"
#include "core/rewards/consolation_control.h"

struct TuningGarage;
float getGarageCompletionRatio(TuningGarage *garage);
extern void sinCosDeg(float *sine, float *cosine, float angle);
extern "C" void centerPreview(float x, float y);

TrophyName fixedTrophyNames[6] = {
    TrophyName("lic_b"), TrophyName("lic_a"), TrophyName("lic_ib"),
    TrophyName("lic_ia"), TrophyName("lic_s"), TrophyName("lic_d"),
};

TrophyWeight trophyWeightTable[10] = {
    TrophyWeight("champ_00", 400.0f),
    TrophyWeight("champ_01", 350.0f),
    TrophyWeight("champ_02", 250.0f),
    TrophyWeight("champ_03", 450.0f),
    TrophyWeight("champ_04", 2.0f),
    TrophyWeight("champ_05", 160.0f),
    TrophyWeight("champ_06", 1.0f),
    TrophyWeight("champ_07", 500.0f),
    TrophyWeight("champ_08", 25.0f),
    TrophyWeight("champ_09", 120.0f),
};

float TrophyWeight::weightAt(float rating) const {
    return weight + (rating > 0.0f ? rating : 0.0f);
}

static float sumTrophyWeights(float rating) {
    float sum = 0.0f;
    for (int i = 0; i < 10; ++i) {
        sum += trophyWeightTable[i].weightAt(rating);
    }
    return sum;
}

void TrophySelection::selectFixed(int trophy) {
    kind = 0;
    switch (trophy) {
    case 0: index = 0; break;
    case 1: index = 1; break;
    case 2: index = 2; break;
    case 3: index = 3; break;
    case 4: index = 4; break;
    case 5: index = 5; break;
    default: index = 0; break;
    }
}

void TrophySelection::selectRandom(int trophy) {
    kind = 1;
    if (static_cast<unsigned int>(trophy) < 10) {
        index = trophy;
        return;
    }

    float ratio = getGarageCompletionRatio(reinterpret_cast<TuningGarage *>(gt2k_game::getGameStatus()));
    float rating = ratio * 165.333f * ratio * ratio;
    float total = sumTrophyWeights(rating);
    // The Japanese release has no garage random stream to draw from.
    float pick = total * awardRandomFloat();
    float acc = 0.0f;

    for (int i = 0; i < 10; ++i) {
        acc += trophyWeightTable[i].weightAt(rating);
        if (acc >= pick) {
            index = i;
            return;
        }
    }
    index = 0;
}

void TrophySelection::formatPath(char *path) const {
    const char *name = 0;
    if (kind == 0) {
        name = fixedTrophyNames[index].name;
    } else if (isKind(1)) {
        name = trophyWeightTable[index].name;
    }
    pdistd::sprintf(path, "menu/%s.prm", name);
}

namespace gt2k_menu {

extern Surface *g_loggerSurface;

// Subpixel positions for each number of accumulated samples.
float trophyQuadSampleOffsets[4][2] = {
    {0.375f, 0.25f}, {0.125f, 0.75f}, {0.875f, 0.25f}, {0.625f, 0.75f},
};
float trophyFiveSampleOffsets[5][2] = {
    {0.5f, 0.5f}, {0.3f, 0.1f}, {0.7f, 0.9f}, {0.9f, 0.3f}, {0.1f, 0.7f},
};
float trophySixSampleOffsets[6][2] = {
    {0.464646f, 0.464646f}, {0.131313f, 0.797979f}, {0.535353f, 0.868686f},
    {0.868686f, 0.535353f}, {0.797979f, 0.131313f}, {0.20202f, 0.20202f},
};
float trophySevenSampleOffsets[7][2] = {
    {0.5f, 0.5f}, {0.326795f, 0.6f}, {0.5f, 0.3f}, {0.673205f, 0.6f},
    {0.1f, 0.5f}, {0.7f, 0.15359f}, {0.7f, 0.84641f},
};

TrophyItem::TrophyItem(PrizeBase *prize, int samples, float delay, float duration)
    : m_prize(prize), m_alpha(0.0f), m_samples(samples), m_frame(0), m_state(Waiting) {
    if (m_prize) m_prize->show();
    if (delay < 0.0f) delay = 0.0f;
    if (duration < 0.0f) duration = 0.0f;
    const float fps = VideoFrameRate;
    duration += delay;
    m_startFrame = static_cast<int>(delay * fps);
    m_endFrame = static_cast<int>(duration * fps);
}

void TrophyItem::onUpdate() {
    switch (m_state) {
    case Waiting:
        if (m_frame >= m_startFrame) m_state = FadingIn;
        break;
    case FadingIn:
        setAlpha(m_alpha + 1.0f / static_cast<float>(static_cast<int>(m_endFrame - m_startFrame + 1)));
        if (m_frame >= m_endFrame) m_state = Shown;
        break;
    case Shown:
        setAlpha(1.0f);
        break;
    }
    if (m_state != Waiting && m_prize != 0) m_prize->draw();
    ++m_frame;
    Item::onUpdate();
}

void drawTrophy(PrizeBase *prize, float weight, float distance, float radius, float x,
                float y, int samples, PrizeDrawCallback *callback) {
    const float (*offsets)[2] = 0;
    if (samples < 4)
        samples = 4;
    else if (samples > 7)
        samples = 7;
    switch (samples) {
    case 4: offsets = trophyQuadSampleOffsets; break;
    case 5: offsets = trophyFiveSampleOffsets; break;
    case 6: offsets = trophySixSampleOffsets; break;
    case 7: offsets = trophySevenSampleOffsets; break;
    }
    // Moving the eye around a circle blurs what lies off the focal distance.
    int orbiting = distance > 1.0f;
    float step = 360.0f / samples;
    pglPushAttrib(0x887);
    pglEnable(12);
    pglDisable(14);
    pglDepthMask(1);
    pglBlendFunc(1, 1, 1, 1);
    pglDisable(8);
    Surface *screen = g_loggerSurface;
    Surface sample(*screen, 0);
    Surface result(*screen, 1);
    Surface &depth = gGraphicsMemory.fieldDepth;
    for (int i = 0; i < samples; ++i) {
        pglMatrixMode(1);
        pglPushMatrix();
        float s, c;
        sinCosDeg(&s, &c, step * i);
        float eyeX = c * radius, eyeY = s * radius;
        pglLoadIdentity();
        if (orbiting)
            PrizeBase::project(eyeX, eyeY, distance);
        else
            PrizeBase::setProjection(0.0f, 0.0f);
        sample.copyFrom(screen, 0, 0);
        sample.bindDraw();
        depth.bindDepth();
        setGraphOffset(offsets[i][0] + x, offsets[i][1] + y);
        pglMatrixMode(0);
        pglPushMatrix();
        pglLoadIdentity();
        if (orbiting)
            centerPreview(eyeX, eyeY);
        if (prize) {
            setHudDrawMode(2);
            prize->drawModel(callback);
        }
        pglPopMatrix();
        result.bindRead();
        pglBlendBuffers(5, 1.0f / (i + 1));
        pglMatrixMode(1);
        pglPopMatrix();
    }
    screen->bindRead();
    result.bindDraw();
    pglBlendBuffers(5, weight);
    pglDisable(15);
    pglDisable(4);
    pglPopAttrib();
}

Item *createLicenseTrophyItem(PrizeControlBase *control, const PageResources *, int, const ItemDef *def) {
    PrizeBase *prize = control->prize();
    TrophyItem *item = new TrophyItem(prize, 6, 2.0f, 1.0f);
    item->setPriority(def->order);
    return item;
}

Item *createPlainTrophyItem(PrizeControlBase *control, const PageResources *, int, const ItemDef *def) {
    PrizeBase *prize = control->prize();
    TrophyItem *item = new TrophyItem(prize, 4, 3.0f, 1.5f);
    item->setPriority(def->order);
    return item;
}

Item *createArcadeTrophyItem(MiniPrizeControlBase *control, const PageResources *, int, const ItemDef *def) {
    PrizeBase *prize = control->prize();
    TrophyItem *item = new TrophyItem(prize, 6, 1.0f, 2.0f);
    item->setPriority(def->order);
    return item;
}

Item *createGtmodeTrophyItem(MiniPrizeControlBase *control, const PageResources *, int, const ItemDef *def) {
    PrizeBase *prize = control->prize();
    TrophyItem *item = new TrophyItem(prize, 6, 1.0f, 2.0f);
    item->setPriority(def->order);
    return item;
}

Item *createConsolationTrophyItem(MiniPrizeControlBase *control, const PageResources *, int, const ItemDef *def) {
    PrizeBase *prize = control->prize();
    TrophyItem *item = new TrophyItem(prize, 7, 1.0f, 2.0f);
    item->setPriority(def->order);
    return item;
}

ChampionShipTrophyItem::ChampionShipTrophyItem(PrizeBase *prize, int samples, float delay, float duration)
    : TrophyItem(prize, samples, delay, duration) {}

void ChampionShipTrophyItem::onDraw() {
    const volatile PrizeBase *prize = const_cast<PrizeBase *volatile &>(m_prize);
    if (prize) {
        float width = trophyWidth(prize);
        float height = trophyHeight(prize);
        drawTrophy(m_prize, m_alpha, width, height, 160.0f, 0.0f, m_samples, 0);
    }
}

Item *createChampionShipTrophyItem(PrizeControlBase *control, const PageResources *, int, const ItemDef *def) {
    PrizeBase *prize = control->prize();
    ChampionShipTrophyItem *item = new ChampionShipTrophyItem(prize, 4, 3.0f, 1.5f);
    item->setPriority(def->order);
    return item;
}

} // namespace gt2k_menu
