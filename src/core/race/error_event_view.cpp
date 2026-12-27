#ifdef __GNUG__
#pragma implementation "ErrorEventView.h"
#endif

#include <new>
#include "core/system/unit_arena_64.h"
#include "game/ErrorEventView.h"
#include "core/graphics/pgl.h"
#include "core/graphics/surface.h"
#include "core/hud/hud_texture.h"
#include "core/race/race_event_queue.h"
#include "gt3/edition_manifest.h"

struct RaceErrorSource {
    unsigned char state[132];
    RaceEventQueue queue;
};

enum { ErrorEvent = GT3_RACE_ERROR_EVENT };

extern "C" void placeDisplayTextInt(FontDisplay *display, int x, int y);
extern "C" void displayFormatted(FontDisplay *display, const char *format, ...);
void selectDisplayFont(FontDisplay *, const char *);
extern "C" void displayColor(FontDisplay *, float r, float g, float b, float a);

ErrorEventView::ErrorEventView() {
    setPosition(100, 100);
}

ErrorEventView::~ErrorEventView() {}

void ErrorEventView::clear() {
    short none = -1;
    errors[0].next = none;
    active = none;
    available = 0;
}

void ErrorEventView::setPosition(int left, int top) {
    x = left;
    y = top;
}

void ErrorEventView::flush(RaceErrorSource *source) {
    discard(source);
}

void ErrorEventView::tick() {
    int previous = -1;
    for (int i = active; i >= 0; i = errors[i].next) {
        RaceError &error = errors[i];
        if (--error.frames == 0) {
            if (previous >= 0)
                errors[previous].next = error.next;
            else
                active = error.next;
            error.next = available;
            available = i;
        } else {
            previous = i;
        }
    }
}

void ErrorEventView::collect(RaceErrorSource *source) {
    int code;
    while (source->queue.find(ErrorEvent, &code, 1)) {
        int value = code;
        RaceError *error = find(value);
        if (!error)
            error = acquire();
        if (!error) {
            discard(source);
            return;
        }
        error->code = value;
        error->frames = 120;
    }
}

void ErrorEventView::discard(RaceErrorSource *source) {
    int code;
    while (source->queue.find(ErrorEvent, &code, 1)) {}
}

RaceError *ErrorEventView::find(int code) {
    for (int i = active; i >= 0; i = errors[i].next)
        if (code == errors[i].code)
            return &errors[i];
    return 0;
}

RaceError *ErrorEventView::acquire() {
    int i = available;
    if (i < 0)
        return 0;
    RaceError *error = &errors[i];
    available = error->next;
    error->next = active;
    active = i;
    return error;
}

extern "C" void processCourse(ErrorEventView *view, Surface *target) {
    target->bindDraw();
    pglDisable(5);
    pglDisable(8);
    selectDisplayFont(&hudFontDisplay, "sw_12");
    displayColor(&hudFontDisplay, 0.8f, 0.8f, 0.8f, 0.8f);
    int x = view->x;
    int y = view->y;
    int i = view->active;
    while (i >= 0) {
        RaceError *error = &view->errors[i];
        placeDisplayTextInt(&hudFontDisplay, x, y);
        y += 18;
        displayFormatted(&hudFontDisplay, (const char *)error->code);
        i = error->next;
    }
}
