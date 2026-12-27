#ifndef INCLUDE_GAME_RACEARCADEDEMOINFORMATION_H
#define INCLUDE_GAME_RACEARCADEDEMOINFORMATION_H

#include "common/types.h"
#include "game/fwd.h"

#ifdef __cplusplus
#include "game/RaceInformation.h"

class RaceArcadeDemoInformation : public RaceInformation {
public:
    virtual ~RaceArcadeDemoInformation();
    int demoOverride() const;
};
#else
struct RaceArcadeDemoInformation {
    /* base RaceArcadeInformation layout unresolved */
    struct RaceArcadeDemoInformation_vtbl *vt;
};
#endif

#endif /* INCLUDE_GAME_RACEARCADEDEMOINFORMATION_H */
