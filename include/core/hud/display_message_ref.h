#ifndef GT3_CORE_HUD_DISPLAY_MESSAGE_REF_H
#define GT3_CORE_HUD_DISPLAY_MESSAGE_REF_H

struct DisplayMessageRef {
    const char *original;
    int index;
};

/* Returns the text in the player's language, or the original one. */
const char *displayMessageText(const DisplayMessageRef *message, int translated);

#endif
