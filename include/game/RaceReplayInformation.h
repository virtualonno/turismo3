#ifndef INCLUDE_GAME_RACEREPLAYINFORMATION_H
#define INCLUDE_GAME_RACEREPLAYINFORMATION_H

#include "common/types.h"
#include "game/fwd.h"

#ifdef __cplusplus
struct RaceInfoHeader;
struct ReplayHeader;
typedef ReplayHeader ReplayRaceHeader;
struct RaceSolitaire;
struct LoggedOrganization;
class RaceOrganization;
void destroyReplayInfo(RaceInfoHeader *info, int flags);

// Race information rebuilt from a saved replay.
struct RaceReplayInformation {
    unsigned char information[88];
    ReplayHeader *replay;
    int reserved;

    explicit RaceReplayInformation(ReplayHeader *header);
    ~RaceReplayInformation() { destroyReplayInfo(reinterpret_cast<RaceInfoHeader *>(this), 2); }
    LoggedOrganization *createOrganization() const __asm__("createOrganization__C15RaceInfoBuilder");
    unsigned long getEventId() const;
    unsigned long getCourseId() const;
    int getEntryLimit() const;
    void initializeGrid(RaceOrganization *organization) const;
    RaceSolitaire *createRace(void *memory, int size) const;
};

#else
struct RaceReplayInformation {
    /* base RaceInformation layout unresolved */
    struct RaceReplayInformation_vtbl *vt;
};
#endif

#endif /* INCLUDE_GAME_RACEREPLAYINFORMATION_H */
