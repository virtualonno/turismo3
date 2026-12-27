#include "gt3/edition.h"
#include "core/hud/race_meter.h"
#include "display_object_lifetime.h"
#include "gt3/edition_manifest.h"
#include <new>
#include "core/hud/race_display_types.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include "core/hud/race_hud_types.h"

struct SpeedRangeEntry {
    float maxSpeed;
    const char *texName;
};

RaceOnboardSpeedmeter::RaceOnboardSpeedmeter() {
    this->needleColor = 0x80a0a088U;
    this->tickColor = 0x80808068U;
    this->redlineColor = 0x800000f0U;
    this->needleTail = -0.1f;
    this->ringRadius = 0.95f;
    this->needleTip = 0.95f;
    this->setCenter(0.0f, 23.0f);
    this->setNeedleSize(75.0f, 1.0f);
    this->setAngleRange(72.5f, 287.5f);
}

// The Japanese dial uses one tick style for both units; later releases restyle
// the ticks and narrow them on the mph dial.
void RaceOnboardSpeedmeter::setMaxSpeed(float maxSpeed, int isMph) {
    static const SpeedRangeEntry s_mphTable[4] __asm__("s_mphTable") = {
        { GT3_SPEED_MPH_LOW_MAX, GT3_SPEED_MPH_LOW_TEX },
        { GT3_SPEED_MPH_MID_MAX, GT3_SPEED_MPH_MID_TEX },
        { 200.0f, "speed_200mp" },
        { 3.4028234663852886e+38f, "speed_200mp" },
    };
    static const SpeedRangeEntry s_kmhTable[4] __asm__("s_kmhTable") = {
        { 180.0f, "speed_180km" },
        { 240.0f, "speed_240km" },
        { 320.0f, "speed_320km" },
        { 3.4028234663852886e+38f, "speed_320km" },
    };
#if !GT3_LARGE_DIAL_BUFFERS
    this->setTickStyle(0.01f, 0.6f, 10.0f);
#endif
    if (isMph != 0) {
        for (int i = 0; i < 4; i++) {
            if (maxSpeed <= s_mphTable[i].maxSpeed) {
                this->setTexture(s_mphTable[i].texName);
                break;
            }
        }
#if GT3_LARGE_DIAL_BUFFERS
        this->setTickStyle(0.03f, 0.85f, 5.0f);
#endif
    } else {
        for (int i = 0; i < 4; i++) {
            if (maxSpeed <= s_kmhTable[i].maxSpeed) {
                this->setTexture(s_kmhTable[i].texName);
                break;
            }
        }
#if GT3_LARGE_DIAL_BUFFERS
        this->setTickStyle(0.03f, 0.85f, 10.0f);
#endif
    }
    this->maxValue = maxSpeed;
}
