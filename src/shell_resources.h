#ifndef SHELL_RESOURCES_H
#define SHELL_RESOURCES_H

#include "xport.h"
#include "vector_math.h"
#include "sprite.h"

enum
{
    SHELL_IMAGE_TABLE_CAPACITY = 20
};

enum
{
    SHELL_SINGLE_OPPONENT_COUNT = 4,
    SHELL_COOPERATIVE_OPPONENT_COUNT = 3
};

extern const PSX_RECT shell_single_opponent_rects[SHELL_SINGLE_OPPONENT_COUNT];
extern const PSX_RECT shell_cooperative_opponent_rects[SHELL_COOPERATIVE_OPPONENT_COUNT];

sint32 shell_find_cheat(const uint8 *password);

extern const PSX_RECT shell_scr_rect;
extern const PSX_RECT shell_prompt_rect;
extern const PSX_RECT shell_selection_heading_rect;

typedef struct SHELL_SCENE_CONSTANTS
{
    VECTOR main_camera;
    VECTOR map_camera;
    VECTOR selection_camera;
    VECTOR vehicle_origin;
    VECTOR marker_origin;
    VECTOR preview_camera;
    VECTOR audio_origin;
    VECTOR scr_origin;
    VECTOR map_globe_origin;
    VECTOR3_SHORT key_light;
    VECTOR3_SHORT campaign_light;
    VECTOR3_SHORT options_fill_light;
} SHELL_SCENE_CONSTANTS;

extern const SHELL_SCENE_CONSTANTS shell_scene;

typedef struct SHELL_OPTIONS_LAYOUT
{
    PSX_RECT title;
    PSX_RECT difficulty_capture;
    PSX_RECT pad_capture;
    PSX_RECT audio_capture;
    PSX_RECT scr_offset_capture;
    PSX_RECT password_entry;
    PSX_RECT difficulty_val;
    PSX_RECT pad_label;
    PSX_RECT pad_val;
    PSX_RECT audio_label;
    PSX_RECT audio_val;
    PSX_RECT scr_offset_notice;
    PSX_RECT cursor_strip;
    PSX_RECT audio_clear;
} SHELL_OPTIONS_LAYOUT;

extern const SHELL_OPTIONS_LAYOUT shell_options_layout;

typedef struct SHELL_SETTINGS_TEXT
{
    const uint8 *difficulty_title;
    const uint8 *difficulty[3];
    const uint8 *audio_title;
    const uint8 *audio_label[3];
    const char *mono;
    const char *stereo;
    const uint8 *scr_title;
} SHELL_SETTINGS_TEXT;

extern const SHELL_SETTINGS_TEXT shell_settings_text;

typedef enum SHELL_MENU_ACTION
{
    SHELL_MENU_QUEST = 0,
    SHELL_MENU_ARCADE = 1,
    SHELL_MENU_VERSUS = 2,
    SHELL_MENU_COOPERATIVE = 3,
    SHELL_MENU_OPTIONS = 4,
    SHELL_MENU_SINGLE_PAGE = 5,
    SHELL_MENU_MULTI_PAGE = 6
} SHELL_MENU_ACTION;

typedef struct SHELL_MAIN_ITEM
{
    const uint8 *label;
    SHELL_MENU_ACTION action;
} SHELL_MAIN_ITEM;

typedef struct SHELL_MENU_TEXT
{
    SHELL_MAIN_ITEM main[7];
    const uint8 *opponent[4];
    const uint8 *location_title;
    const uint8 *quest_title;
    const uint8 *player_title;
    const uint8 *enemy_title;
    const uint8 *dual_title[2];
    const uint8 *cooperative_title;
    const uint8 *player[2];
    const uint8 *waiting;
    const uint8 *credits_title;
    const uint8 *scr_notice;
    const uint8 *profile_title;
    const uint8 *quest_status[4];
} SHELL_MENU_TEXT;

extern const SHELL_MENU_TEXT shell_menu_text;

enum
{
    SHELL_LOCATION_COUNT = 10
};

typedef struct SHELL_LOCATION
{
    uint16 model;
    const uint8 *name;
    const uint8 *region;
    uint16 map_x;
    uint16 map_y;
    const char *path;
} SHELL_LOCATION;

const SHELL_LOCATION *shell_location(uint32 idx);
extern const uint8 *const shell_profile_status[4];

extern const uint8 *const shell_footer_main[4];
extern const uint8 *const shell_footer_main_root[3];
extern const uint8 *const shell_footer_map[3];
extern const uint8 *const shell_footer_menu[4];
extern const uint8 *const shell_footer_opponents[4];
extern const uint8 *const shell_footer_characters[4];
extern const uint8 *const shell_footer_profile[4];
extern const uint8 *const shell_footer_passcode[3];
extern const uint8 *const shell_legacy_options_text[8];

typedef enum SHELL_OPTION_ACTION
{
    SHELL_OPTION_PROFILE = 0,
    SHELL_OPTION_SAVE = 1,
    SHELL_OPTION_DIFFICULTY = 2,
    SHELL_OPTION_CONTROLLER_1 = 3,
    SHELL_OPTION_CONTROLLER_2 = 4,
    SHELL_OPTION_AUDIO = 5,
    SHELL_OPTION_SCREEN = 6,
    SHELL_OPTION_CREDITS = 7,
    SHELL_OPTION_LOAD = 8
} SHELL_OPTION_ACTION;

typedef struct SHELL_OPTION_ITEM
{
    const uint8 *label;
    SHELL_OPTION_ACTION action;
} SHELL_OPTION_ITEM;

extern const SHELL_OPTION_ITEM shell_option_items[9];
extern const uint8 shell_options_cursor[];
extern const PSX_RECT shell_footer_lines[2];

typedef struct SHELL_SELECTION_LAYOUT
{
    PSX_RECT character_preview;
    PSX_RECT character_confirm_preview;
    PSX_RECT character_status;
    PSX_RECT map_preview;
    PSX_RECT map_details;
    PSX_RECT map_globe;
    PSX_RECT map_title;
    PSX_RECT campaign_description;
    PSX_RECT campaign_status;
    PSX_RECT campaign_preview;
    PSX_RECT campaign_title;
    PSX_RECT opponent_label_default;
    PSX_RECT opponent_controls;
    PSX_RECT character_name;
    PSX_RECT character_title;
    PSX_RECT dual_title;
} SHELL_SELECTION_LAYOUT;

extern const SHELL_SELECTION_LAYOUT shell_selection_layout;

typedef struct SHELL_PLAYER_LAYOUT
{
    PSX_RECT vehicle_label[2];
    PSX_RECT character_name[2];
    PSX_RECT portrait[2];
    PSX_RECT vehicle_preview[2];
    uint32 vehicle_background[2];
    uint32 stats_color[2];
} SHELL_PLAYER_LAYOUT;

extern const SHELL_PLAYER_LAYOUT shell_dual_layout;
extern const SHELL_PLAYER_LAYOUT shell_cooperative_layout;
extern const PSX_RECT shell_cooperative_opponent_clear[2];

typedef struct SHELL_PROFILE_LAYOUT
{
    DVECTOR icon[15];
    sint8 navigation[4][15];
    PSX_RECT crossed[2];
    PSX_RECT accent[6];
    PSX_RECT password_clear;
} SHELL_PROFILE_LAYOUT;

extern const SHELL_PROFILE_LAYOUT shell_profile_layout;

typedef struct SHELL_CONTROLLER_INFO
{
    const uint8 *title;
    const uint8 *const *buttons;
    const uint8 *const *axes;
    uint32 button_count;
    uint32 axis_action_count;
    uint32 controls;
    uint8 model;
    uint8 axis_count;
} SHELL_CONTROLLER_INFO;

extern const SHELL_CONTROLLER_INFO shell_pads[6];
extern const uint8 *const shell_pad_labels[23];
extern const uint8 *const shell_pad_toggle[2];
extern const uint32 shell_pad_button_colors[4];
extern const PSX_RECT shell_pad_val_clear;
extern const PSX_RECT shell_pad_axis_border;
extern const PSX_RECT shell_pad_axis_clear;
extern const uint8 pad_text_dual_shock_notice[];
extern const uint8 pad_text_start_when_done[];
extern const uint8 pad_text_calibrate[];
extern const uint8 pad_text_glyph_87[];
extern const uint8 pad_text_glyph_88[];
extern const uint8 pad_text_glyph_89[];
extern const uint8 pad_text_glyph_8a[];
extern const uint8 pad_text_none[];

typedef struct SHELL_IMAGE_SOURCE
{
    const uint8 *data;
    uint32 bytes;
} SHELL_IMAGE_SOURCE;

typedef struct SHELL_IMAGE_TABLE
{
    uint8 *data;
    uint32 bytes;
    SHELL_IMAGE_SOURCE image[SHELL_IMAGE_TABLE_CAPACITY];
} SHELL_IMAGE_TABLE;

void shell_image_table_load(SHELL_IMAGE_TABLE *table, const char *path, uint32 count);
void shell_image_table_release(SHELL_IMAGE_TABLE *table);
uint32 shell_image_spr(SPRITE_PACKET *packet, const SHELL_IMAGE_SOURCE *image, TEXTURE *tex, uint32 x, uint32 y);

typedef enum SHELL_CHARACTER_ID
{
    SHELL_CHARACTER_CHASSEY,
    SHELL_CHARACTER_CLYDE,
    SHELL_CHARACTER_SHEILA,
    SHELL_CHARACTER_TORQUE,
    SHELL_CHARACTER_DAVE,
    SHELL_CHARACTER_CONVOY,
    SHELL_CHARACTER_LOKI,
    SHELL_CHARACTER_HOUSTON,
    SHELL_CHARACTER_BOOGIE,
    SHELL_CHARACTER_BEEZWAX,
    SHELL_CHARACTER_MOLO,
    SHELL_CHARACTER_SID,
    SHELL_CHARACTER_ALIEN,
    SHELL_CHARACTER_COUNT
} SHELL_CHARACTER_ID;

enum
{
    SHELL_QUOTE_COUNT = 11,
    SHELL_ENDING_COUNT = 12
};

typedef struct SHELL_CHARACTER_INFO
{
    const uint8 *name;
    const char *movie;
    const uint8 *vehicle_name;
    uint8 confirmation_sound;
    uint8 badge_idx;
    uint8 badge_x;
    uint8 badge_y;
} SHELL_CHARACTER_INFO;

extern const SHELL_CHARACTER_INFO shell_characters[SHELL_CHARACTER_COUNT];
extern const uint8 *const shell_quotes[SHELL_QUOTE_COUNT];
extern const uint8 shell_ending_order[SHELL_ENDING_COUNT];

#endif
