#ifndef UI_DIALOG_H
#define UI_DIALOG_H

#include <stdbool.h>

void scr_message(const char *title, const char *body, const char *hint);
bool scr_message_action_hit(int x, int y);

#endif
