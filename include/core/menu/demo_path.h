#ifndef CORE_MENU_DEMO_PATH_H
#define CORE_MENU_DEMO_PATH_H

#include "gt3/edition.h"

#include "core/system/pdistd_print_format.h"

#if GT3_PAL_VIDEO
char *formatPalDemoPath(char *out, const char *name);
#endif

// Europe keeps its own PAL recordings of the demos under separate names.
static inline void formatDemoPath(char *out, const char *name) {
#if GT3_PAL_VIDEO
    formatPalDemoPath(out, name);
#else
    pdistd::sprintf(out, "demo/%s", name);
#endif
}

#endif
