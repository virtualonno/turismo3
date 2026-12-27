#include "core/race/game_object_buffers.h"

static unsigned char firstObjectBuffer[0xa0000] __attribute__((aligned(64)));
static unsigned char secondObjectBuffer[0xa0000] __attribute__((aligned(64)));

GameObjectBuffers::GameObjectBuffers() {
    buffers[0] = firstObjectBuffer;
    buffers[1] = secondObjectBuffer;
    capacity = sizeof(firstObjectBuffer);
    active = 0;
}

GameObjectBuffers gameObjectBuffers;
