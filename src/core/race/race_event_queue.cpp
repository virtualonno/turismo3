#include "ee_hw.h"
#include <string.h>
#include "core/race/race_event_queue.h"
#include "race_organization.h"
#include "core/menu/interrupt_lock.h"
#include "core/race/race_course.h"

extern "C" int disableInterrupts();

// Values can be pointers, such as the course event, so posting writes the slot as one.
struct PostedEvents {
    struct Event {
        short type;
        unsigned short lifetime;
        const void *data;
    } events[256];
};

RaceEventQueue::RaceEventQueue() {
    clear();
}

RaceEventQueue::~RaceEventQueue() {}

void RaceEventQueue::clear() {
    size = 0;
    memset(counts, 0, sizeof(counts));
}

void RaceEventQueue::remove(int index) {
    int enabled = disableInterrupts();
    --counts[events[index].type];
    --size;
    for (; index < size; ++index) {
        events[index] = events[index + 1];
    }
    if (enabled) ee_ei();
}

// Ages the events by a frame. One posted with lifetime 0 stays until it is taken.
void RaceEventQueue::tick() {
    int enabled = disableInterrupts();
    for (int i = 0; i < size; ++i) {
        if (events[i].lifetime) {
            --events[i].lifetime;
            if (!events[i].lifetime) {
                remove(i--);
            }
        }
    }
    if (enabled) EI();
}

// Finds the oldest event of a type and, when asked, takes it off the queue.
int RaceEventQueue::find(int type, int *value, int consume) {
    if (counts[type]) {
        for (int i = 0; i < size; ++i) {
            if (events[i].type == type) {
                if (value)
                    *value = events[i].value;
                if (consume)
                    remove(i);
                return 1;
            }
        }
    }
    return 0;
}

// A full queue first drops its least urgent event; higher event numbers are less urgent.
void RaceEventQueue::post(int type, int value, int lifetime) {
    if (size == 256) {
        int index = 0;
        int lowest = -1;
        for (int i = 0; i < size; ++i) {
            if (lowest < events[i].type) {
                lowest = events[i].type;
                index = i;
            }
        }
        if (lowest < type)
            return;
        remove(index);
    }
    ++counts[type];
    int i = size;
    PostedEvents *posted = reinterpret_cast<PostedEvents *>(this);
    posted->events[i].type = type;
    posted->events[i].lifetime = lifetime;
    posted->events[i].data = reinterpret_cast<const void *>(value);
    size = i + 1;
}

int RaceEventQueue::peek(int type, int *value, int occurrence) const {
    if (occurrence < counts[type]) {
        for (int i = 0; i < size; ++i) {
            if (events[i].type != type)
                continue;
            if (occurrence == 0) {
                if (value)
                    *value = events[i].value;
                return 1;
            }
            --occurrence;
        }
    }
    return 0;
}

int RaceEventQueue::count(int type) const {
    return counts[type];
}

void RaceEventQueue::reset() {
    clear();
}
