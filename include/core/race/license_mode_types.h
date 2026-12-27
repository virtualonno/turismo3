#ifndef GT3_CORE_RACE_LICENSE_MODE_TYPES_H
#define GT3_CORE_RACE_LICENSE_MODE_TYPES_H

#include "core/race/retry_pause.h"
#include "game/RaceBGMBase.h"

struct LicensePause : RacePauseWithRetry {
    virtual ~LicensePause() {}
};

struct RaceBGMPS2 : RaceBGMBase {
    unsigned char body[2488 - sizeof(RaceBGMBase)];
    virtual ~RaceBGMPS2();
};

struct RaceLicenseBGM : RaceBGMPS2 {
    virtual ~RaceLicenseBGM() {}
};

#endif
