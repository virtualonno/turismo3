#ifndef GT3_HUD_NOTICE_LABEL_H
#define GT3_HUD_NOTICE_LABEL_H

#include "core/hud/message_font.h"
#include "display_object_lifetime.h"

struct NoticeDisplay;
struct DifferenceDisplay;

// The head of a RaceEventDisplay: how and where the next notice appears. The eight
// messages that show the notices follow it.
struct NoticeLabel : DisplayObjectHeader {
    // Moves the next notice away from the place of the group.
    int offsetX, offsetY;
    unsigned color;
    // The seconds until the latest notice starts and until the last one ends.
    float delay, duration;
    char font[16];
};

// Without a delay the text waits for the notices before it to end.
void showNoticeLabel(NoticeLabel *label, const char *text, float seconds, float delay);
void showNoticeLaps(NoticeDisplay *display, int laps);
void showNoticeSpeed(NoticeDisplay *display, float speed);
void showNoticeTime(NoticeDisplay *display, int time);
void showTimeDifference(DifferenceDisplay *display, int difference, int index);
void prepareFreeRunNotice(void *display);

// Writes minutes, seconds and thousandths, or blank digits when no time is set.
void formatNoticeTime(char *text, int time);

#endif
