#ifndef ONLINE_UI_H
#define ONLINE_UI_H

#include "font.h"

#if USE_NET
sint32 online_ui_run(void);
sint32 online_ui_pending(void);
void online_ui_game_exit(uint32 match, sint32 finished);
void online_ui_poll(void);
sint32 online_ui_location(void);
void online_ui_location_draw(FONT *font, const char *location);
uint32 online_ui_location_input(uint32 input);
sint32 online_ui_car_abort(void);
#endif
#endif
