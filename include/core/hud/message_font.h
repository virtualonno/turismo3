#ifndef CORE_HUD_MESSAGE_FONT_H
#define CORE_HUD_MESSAGE_FONT_H

/* These copy the name of a font into a message and into a group of notices. */
extern "C" {
void setMessageFont(void *message, const char *font);
void setNoticeFont(void *label, const char *font);
}

#endif
