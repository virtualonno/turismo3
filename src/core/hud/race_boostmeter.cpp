#pragma implementation "race_boostmeter.h"
#include <new>
#define CORE_HUD_RACE_ONBOARD_SPEEDMETER_H
#include "core/hud/race_meter.h"
#undef CORE_HUD_RACE_ONBOARD_SPEEDMETER_H
#include "core/hud/race_message_clear.h"
#include "gt3/edition.h"
#include "core/hud/race_display_types.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include "core/hud/race_hud_types.h"

RaceBoostmeter::RaceBoostmeter() {
    this->maxValue = 2.0f;
    this->setCenter(0.0f, 0.0f);
    this->setNeedleSize(32.0f, 1.0f);
    this->setAngleRange(-45.0f, 200.32f);
    this->needleTail = -0.1f;
    this->needleTip = 0.95f;
    this->needleColor = 0x80a0a088U;
    this->enabled = 0;
}

RaceBoostmeter::~RaceBoostmeter() {
}

void RaceBoostmeter::draw(void *ctx, int carIndex) {
    if (this->enabled != 0) {
        RaceRoundMeterBase::draw(ctx, carIndex);
    }
}

void RaceBoostmeter::drawMeter() {
    if (this->enabled != 0) {
        RaceRoundMeterBase::drawMeter();
    }
}

#if GT3_REVISED_HUD_EVENTS
void setBoostmeterEnabled(unsigned int address, unsigned int value) {
    reinterpret_cast<RaceBoostmeter *>(address)->enabled = value;
}
#else
void setBoostmeterEnabledJp(unsigned int address, unsigned int value) {
    reinterpret_cast<RaceBoostmeter *>(address)->enabled = value;
}
#endif
