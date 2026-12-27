#include "core/race/best_time.h"
#include "gt3/edition_bindings.h"

BestTime::BestTime() : time(NoRaceTime) {}

int BestTime::update(unsigned int candidate) {
    if (time == NoRaceTime || candidate < time) {
        if (candidate > NoRaceTime)
            candidate = NoRaceTime;
        time = candidate;
        return 1;
    }
    return 0;
}

extern "C" {

extern float unsetValueRef[] __asm__("unsetValue");

unsigned *clearRaceTimingValue(unsigned *font) {
    font[0] = 0;
    return font;
}

int updateMaxRecordFloat(float *value, float candidate)
{
    bool present = *value != unsetValueRef[0];
    if (!present || *value < candidate) {
        if (candidate > 999.9f)
            candidate = 999.9f;
        *value = candidate;
        return true;
    }
    return false;
}

}

float unsetValue = 3.40282347e+38f;
