#ifndef GT3_SCENE_GRID_H
#define GT3_SCENE_GRID_H

class RaceEntryCar;

struct SceneCarState {
    unsigned char physics[4974];
    unsigned char hidden;
};

struct SceneEntry {
    float distance;
    SceneEntry *previous;
    SceneEntry *next;
    SceneEntry *previousRank;
    SceneEntry *nextRank;
    int index;
    SceneCarState *car;
    unsigned char reserved[0x11f8 - 28];
    unsigned char activity[0x18bc - 0x11f8];
    int activityEnabled;
};

struct SceneGrid {
    unsigned int count, capacity;
    RaceEntryCar **entries;
    SceneEntry *first, *last;
    void sortByDistance(float x, float y, float z);
};

#endif
