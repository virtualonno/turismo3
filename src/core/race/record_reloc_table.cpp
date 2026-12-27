#include "core/system/music.h"

void RelocRecord5::relocate(int delta, int hasCues) {
    group += delta;
    name += delta;
    title += delta;
    artist += delta;
    if (hasCues) {
        cues = (MusicCues *)((char *)cues + delta);
    }
}

void RelocRecordList::relocate(int delta, int hasCues) {
    items = (RelocRecord5 *)((char *)items + delta);
    for (unsigned int i = 0; i < count; i++) {
        items[i].relocate(delta, hasCues);
    }
}
