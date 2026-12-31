#ifndef HUD_H
#define HUD_H

#include "font.h"
#include "model.h"

typedef struct VEHICLE VEHICLE;

typedef struct HUD_MESSAGE
{
    sint16 lifetime;
    uint16 elapsed;
    sint16 x, y;
    uint8 text[256];
} HUD_MESSAGE;

extern TEXTURE hud_texs[2];
extern HUD_MESSAGE hud_messages[3];

uint32 hud_message_show_at(const char *text, uint32 player, uint32 x, uint32 y);
uint32 hud_message_center(uint32 player, const char *text);
uint32 hud_message_player(sint32 identifier, const char *text);
// null ordering advances the message without drawing
uint32 hud_message_draw(HUD_MESSAGE *message, FONT *font, uint32 *ordering, uint32 ticks);

uint32 hud_load_assets(void);
uint32 hud_release_assets(void);
void hud_reset(void);
sint32 hud_packet_anchor(const void *source, uint32 command_word, sint32 narrow);

uint32 hud_draw(const VEHICLE *player, uint32 view, uint32 *ordering);

void hud_draw_indicator(const VEHICLE *player);
void hud_draw_target_markers(const VEHICLE *player, const MATRIX *matrix, uint32 *ordering);

#endif
