#ifndef GT3_CORE_MENU_SCROLL_LOOP_H
#define GT3_CORE_MENU_SCROLL_LOOP_H

#include "gt3/edition.h"

#ifdef __GNUG__
#pragma interface
#endif

/* Slides the page header in before a page runs and back out after it. */
struct ScrollLoopBase {
    unsigned char controlHeader[0x288];
    virtual void v0();
    virtual void tick();
};

struct ScrollLoopControl : public ScrollLoopBase {
#if !GT3_DUAL_MPEG_RPC
    unsigned char pageStorage[14868 - 0x28c];
#else
    unsigned char pageStorage[14900 - 0x28c];
#endif
    void *scrollTarget;

    void animateScrollTarget();
    void runScrollLoop();
};

#endif
