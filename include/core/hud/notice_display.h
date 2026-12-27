#ifndef GT3_CORE_HUD_NOTICE_DISPLAY_H
#define GT3_CORE_HUD_NOTICE_DISPLAY_H

struct NoticeDisplay {
    char state[956];
    NoticeLabel label;
    NoticeLabel *notice() { return &label; }
};

#endif
