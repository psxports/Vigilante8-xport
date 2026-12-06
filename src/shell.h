#ifndef SHELL_H
#define SHELL_H

#include "shell_resources.h"

#include "xport.h"
#include "audio_device.h"
#include "resource.h"
#include "font.h"

typedef enum SHELL_FONT_ID
{
    SHELL_FONT_TITLE,
    SHELL_FONT_MENU,
    SHELL_FONT_DETAIL,
    SHELL_FONT_COUNT
} SHELL_FONT_ID;

typedef struct SHELL_FONT_SOURCE
{
    const uint8 *data;
    uint32 bytes;
    uint8 glyph_height;
} SHELL_FONT_SOURCE;

enum
{
    SHELL_OPTIONS_TEXTURE_COUNT = 19
};

typedef struct SHELL_OPTIONS_RESOURCES
{
    uint8 *data;
    uint32 bytes;
    TIM_IMAGE texs[SHELL_OPTIONS_TEXTURE_COUNT];
    const uint8 *background;
    uint32 background_bytes;
} SHELL_OPTIONS_RESOURCES;

typedef struct SHELL_SESSION
{
    uint8 *resource_data;
    uint32 resource_bytes;
    SHELL_FONT_SOURCE fonts[SHELL_FONT_COUNT];
    const uint8 *background;
    uint32 background_bytes;
    /* model and sound handles remain guest codecs until payload ownership migrates */
    SOUND_BANK *sound_bank;
    RESOURCE *cursor_model;
    RESOURCE *options_model;
    SHELL_OPTIONS_RESOURCES options_resources;
    uint32 locked_characters;
} SHELL_SESSION;

extern SHELL_SESSION shell_session;
const char *game_shell_run(void);
uint32 game_shell_locked_characters(void);
FONT *shell_font_create(SHELL_FONT_ID id, uint32 mode);

uint32 shell_show_credits(void);
uint32 shell_select_location(uint32 excluded);
void shell_draw_image_rect(const SHELL_IMAGE_SOURCE *asset, uint32 x, uint32 y, const PSX_RECT *dst, uint32 flags);
uint32 shell_select_dual_cars(uint32 excluded);
uint32 shell_select_cooperative_cars(uint32 excluded);
void shell_show_options(void);
uint32 shell_lzc(uint32 flags);

uint32 shell_draw_footer(uint32 count, const uint8 *const *text);

uint32 shell_clear_scr(void);
uint32 shell_select_quest(uint32 character);
void shell_show_logo(void);
uint32 shell_show_start_prompt(void);
uint32 shell_select_mode(void);
uint32 shell_select_car(uint32 excluded, uint32 confirm);

#endif
