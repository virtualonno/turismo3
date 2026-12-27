#ifndef GT3_CORE_MENU_RESULT_TEXT_H
#define GT3_CORE_MENU_RESULT_TEXT_H

void formatResultTime(char *out, int time);
void formatResultSpeed(char *out, float speed);
void formatCreditsString(char *out, long long credits);

// Copies a menu entry's name without the suffix after its last underscore.
void readMenuArgString(char *dst, const char *src);

#endif
