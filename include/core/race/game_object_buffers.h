#ifndef GT3_CORE_RACE_GAME_OBJECT_BUFFERS_H
#define GT3_CORE_RACE_GAME_OBJECT_BUFFERS_H

// The two packet buffers the display thread fills in turn.
struct GameObjectBuffers {
    unsigned char *buffers[2];
    int capacity;
    int active;

    GameObjectBuffers();
};

extern GameObjectBuffers gameObjectBuffers;

#endif
