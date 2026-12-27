#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/menu/smart_index_double_range.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/graphics/prize_matrix.h"
#include "core/hud/prize_model_context_types.h"
#include "core/menu/paged_control_base.h"
#include "core/rewards/prize_control_base.h"
#include "core/menu/menu_se.h"
#include "core/menu/object.h"
#include "core/rewards/prize_items.h"
#include "core/system/video_mode.h"
#include "prize_counter_items.h"
#include "core/rewards/trophy_get_control.h"
#include "core/rewards/consolation_control.h"

void playMenuSe(int soundId);

namespace gt2k_menu {

int PrizeBlinkTimer::step(float dt) {
    phase += dt;
    count++;
    if (phase >= 1.0f && count >= 3) {
        phase = 0.0f;
        count = 0;
        return 1;
    }
    if (phase >= 1.0f) {
        phase = 1.0f;
    }
    if (count >= 3) {
        count = 3;
    }
    return 0;
}

PrizeCounter::PrizeCounter(long long initial, long long target) {
    m_target = target;
    m_current = initial;
    m_scale = 1.0f;
    m_frames = 0;
    m_fraction = 0.0f;
    m_speed = 0.0f;
    m_acceleration = 0.0f;
    m_sound.phase = 0.0f;
    m_sound.count = 0;
    m_state = Stopped;
}

float PrizeCounter::digitWheelAngle(int digit) {
    int pow10 = 1;
    long long q = m_current;
    for (; digit > 0; --digit) {
        pow10 *= 10;
    }
    q /= pow10;
    if (q == 0) {
        return 0.0f;
    }
    float angle = static_cast<float>(q % 10);
    if (m_current % 10 == 9) {
        return angle + m_fraction;
    }
    return angle;
}

// A slow start of a second and a half, then an acceleration that grows as long and is held up to the top speed.
static const float START_SPEED = 1 / (0.07 * VideoFrameRate);
static const float START_FRAMES = 1.5f * VideoFrameRate;
static const float TOP_SPEED = 142345.13f;
static const float TOP_ACCELERATION = TOP_SPEED / (5 * VideoFrameRate);
static const float ACCELERATION_STEP = TOP_ACCELERATION / (1.5f * VideoFrameRate);

void PrizeCounter::update() {
    float step = 0.0f;
    m_frames++;
    switch (m_state) {
    case Stopped:
        m_speed = 0.0f;
        m_acceleration = 0.0f;
        m_frames = 0;
        break;
    case Starting:
        m_speed = START_SPEED;
        if (static_cast<float>(m_frames) > START_FRAMES) {
            m_state++;
        }
        break;
    case Running:
        step = ACCELERATION_STEP;
        if (m_acceleration >= TOP_ACCELERATION) {
            m_acceleration = TOP_ACCELERATION;
            step = 0.0f;
        }
        if (m_speed >= TOP_SPEED) {
            m_speed = TOP_SPEED;
            step = 0.0f;
            m_acceleration = 0.0f;
        }
        break;
    case Finished:
        m_speed = 0.0f;
        m_current = m_target;
        m_acceleration = 0.0f;
        break;
    }
    m_acceleration += step;
    m_speed += m_acceleration;
    m_speed *= m_scale;
    m_fraction += m_speed;
    int credits = static_cast<int>(m_fraction);
    m_current += credits;
    m_fraction -= static_cast<float>(credits);
    if (m_current >= m_target) {
        m_current = m_target;
        m_state = Finished;
    } else if (m_sound.step(m_speed)) {
        ::playMenuSe(3);
    }
}

void PrizeCounter::setScale(float scale) {
    if (scale < 1.0f) {
        m_scale = 1.0f;
    } else if (scale > 3.0f) {
        m_scale = 3.0f;
    } else {
        m_scale = scale;
    }
}

void PrizeCounter::start() {
    m_state = Starting;
}

void PrizeCounter::skip() {
    m_current = m_target;
}

bool PrizeCounter::isFinished() const {
    return m_state == Finished;
}

Item *createGtmodeCounterItem(GTmodeTrophyControl *control, const PageResources *resources, int, const ItemDef *def) {
    PrizeCounter *counter = control->counter();
    int texture = itemTexture(resources, def);
    PrizeCounterControlItem *item = new PrizeCounterControlItem(counter, control, 2 * VideoFrameRate, def, texture);
    return item;
}

Item *createConsolationCounterItem(ConsolationControl *control, const PageResources *resources, int, const ItemDef *def) {
    PrizeCounter *counter = control->counter();
    int texture = itemTexture(resources, def);
    PrizeCounterControlItem *item = new PrizeCounterControlItem(counter, control, 2 * VideoFrameRate, def, texture);
    return item;
}

Item *createTrophyCounterItem(TrophyGetControl *control, const PageResources *resources, int, const ItemDef *def) {
    PrizeCounter *counter = control->counter();
    int texture = itemTexture(resources, def);
    PrizeCounterControlItem *item = new PrizeCounterControlItem(counter, control, 6 * VideoFrameRate, def, texture);
    return item;
}

Item *createGtmodeShadowItem(GTmodeTrophyControl *control, const PageResources *resources, int, const ItemDef *def) {
    int texture = itemTexture(resources, def);
    PrizeCounter *counter = control->counter();
    PrizeCounterShadowItem *item = new PrizeCounterShadowItem(counter, def, texture);
    return item;
}

Item *createConsolationShadowItem(ConsolationControl *control, const PageResources *resources, int, const ItemDef *def) {
    int texture = itemTexture(resources, def);
    PrizeCounter *counter = control->counter();
    PrizeCounterShadowItem *item = new PrizeCounterShadowItem(counter, def, texture);
    return item;
}

Item *createTrophyShadowItem(TrophyGetControl *control, const PageResources *resources, int, const ItemDef *def) {
    int texture = itemTexture(resources, def);
    PrizeCounter *counter = control->counter();
    PrizeCounterShadowItem *item = new PrizeCounterShadowItem(counter, def, texture);
    return item;
}

Item *createTrophyRemainItem(TrophyGetControl *control, const PageResources *resources, int, const ItemDef *def) {
    PrizeCounter *counter = control->counter();
    int texture = itemTexture(resources, def);
    PrizeCounterRemainItem *item = new PrizeCounterRemainItem(counter, control, def, texture);
    return item;
}

Item *createGtmodeRemainItem(GTmodeTrophyControl *control, const PageResources *resources, int, const ItemDef *def) {
    PrizeCounter *counter = control->counter();
    int texture = itemTexture(resources, def);
    PrizeCounterRemainItem *item = new PrizeCounterRemainItem(counter, control, def, texture);
    return item;
}

Item *createConsolationRemainItem(ConsolationControl *control, const PageResources *resources, int, const ItemDef *def) {
    PrizeCounter *counter = control->counter();
    int texture = itemTexture(resources, def);
    PrizeCounterRemainItem *item = new PrizeCounterRemainItem(counter, control, def, texture);
    return item;
}

} // namespace gt2k_menu
