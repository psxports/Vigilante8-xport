#include <stdlib.h>
#include <string.h>
#include "text.h"
#include "game.h"
#include "shell.h"
#include "asset_stream.h"
#include <stdio.h>
#include "movie.h"
#include "psx.h"
#include "xport.h"
#include "xport_trace.h"
#include "video.h"
#include "hd.h"
#include "object.h"
#include "psx_gpu.h"
#include "skiresrt.h"
#include "online_ui.h"

const PSX_RECT shell_single_opponent_rects[SHELL_SINGLE_OPPONENT_COUNT] = {
    {16, 20,  224, 75},
    {16, 119, 224, 75},
    {16, 218, 224, 75},
    {16, 317, 224, 75},
};

const PSX_RECT shell_cooperative_opponent_rects[SHELL_COOPERATIVE_OPPONENT_COUNT] = {
    {16, 47,  224, 75},
    {16, 183, 224, 75},
    {16, 319, 224, 75},
};

const PSX_RECT shell_scr_rect = {0, 0, 640, 480};
const PSX_RECT shell_prompt_rect = {192, 376, 256, 32};
const PSX_RECT shell_selection_heading_rect = {288, 204, 368, 32};

const SHELL_SCENE_CONSTANTS shell_scene = {
    {0, 0, -262144, 0},
    {0, 0, -131072, 0},
    {67108864, 3078144, 66879488, 0},
    {67108864, 3078144, 67108864, 0},
    {67108864, 3143680, 67108864, 0},
    {67108864, 3078144, 66846720, 0},
    {67108864, 3078144, 67043328, 0},
    {67108864, 3123200, 67108864, 0},
    {0, 0, -32768, 0},
    {.v = {0, 0, -4096}},
    {.v = {0, 0, -2048}},
    {.v = {0, -4096, 0}}
};

const SHELL_PLAYER_LAYOUT shell_dual_layout = {
    {{16, 392, 288, 25}, {336, 392, 288, 25} },
    {{32, 142, 256, 25}, {352, 142, 256, 25} },
    {{108, 40, 92, 92},  {440, 40, 92, 92}   },
    {{0, 256, 320, 132}, {320, 256, 320, 132}},
    {0x00000821,         0x00101008          },
    {0x00162F9C,         0x005E662E          }
};

const SHELL_PLAYER_LAYOUT shell_cooperative_layout = {
    {{322, 168, 300, 25}, {322, 378, 300, 25} },
    {{2, 168, 256, 25},   {2, 378, 256, 25}   },
    {{78, 63, 92, 92},    {78, 276, 92, 92}   },
    {{320, 34, 320, 132}, {320, 246, 320, 132}},
    {0x00000821,          0x00101008          },
    {0x00162F9C,          0x005E662E          }
};

const PSX_RECT shell_cooperative_opponent_clear[2] = {
    {0, 0,   320, 220},
    {0, 220, 320, 220},
};

const SHELL_PROFILE_LAYOUT shell_profile_layout = {
    {{256, 88}, {256, 158}, {256, 228}, {256, 298}, {320, 123}, {320, 263}, {560, 88}, {560, 158}, {560, 228}, {560, 298}, {496, 123}, {496, 263}, {408, 193}, {392, 127}, {392, 267}},
    {{-1, -1, -1, -1, 0, 2, 10, 10, 11, 11, 13, 14, -1, 4, 5}, {1, 2, 3, -1, 1, 3, 7, 8, 9, -1, 7, 9, 14, 12, -1}, {4, 4, 5, 5, 13, 14, -1, -1, -1, -1, 6, 8, -1, 10, 11}, {-1, 0, 1, 2, 0, 2, -1, 6, 7, 8, 6, 8, 13, -1, 12}},
    {{392, 127, 80, 40}, {392, 267, 80, 40}},
    {{372, 146, 16, 2}, {476, 146, 16, 2}, {372, 286, 16, 2}, {476, 286, 16, 2}, {431, 172, 2, 16}, {431, 246, 2, 16}},
    {224, 360, 416, 56}
};

const SHELL_SELECTION_LAYOUT shell_selection_layout = {
    {0,   0,   256, 480},
    {256, 200, 384, 180},
    {0,   380, 256, 32 },
    {376, 32,  240, 384},
    {0,   360, 384, 40 },
    {376, 64,  240, 320},
    {0,   64,  360, 0  },
    {60,  360, 240, 40 },
    {360, 360, 280, 40 },
    {376, 64,  240, 288},
    {0,   64,  360, 0  },
    {96,  0,   64,  25 },
    {0,   0,   224, 75 },
    {272, 380, 352, 32 },
    {256, 40,  368, 32 },
    {320, 48,  0,   64 }
};

const SHELL_OPTIONS_LAYOUT shell_options_layout = {
    {224, 48,  416, 0  },
    {256, 160, 384, 224},
    {256, 112, 384, 240},
    {256, 104, 384, 248},
    {256, 160, 384, 180},
    {224, 360, 416, 48 },
    {256, 384, 352, 36 },
    {256, 352, 144, 60 },
    {400, 352, 224, 60 },
    {256, 352, 224, 60 },
    {480, 352, 144, 60 },
    {224, 384, 416, 36 },
    {16,  128, 16,  256},
    {256, 352, 384, 60 }
};

const uint8 pad_text_glyph_89[] = "\211";
const uint8 pad_text_glyph_8a[] = "\212";
const uint8 pad_text_glyph_87[] = "\207";
const uint8 pad_text_glyph_88[] = "\210";
static const uint8 pad_text_analog_pad[] = "ANALOG CONTROLLER";
static const uint8 pad_text_analog_joystick[] = "ANALOG JOYSTICK";
static const uint8 pad_text_steering_wheel[] = "STEERING WHEEL";
static const uint8 pad_text_pad[] = "CONTROLLER";
static const uint8 pad_text_unsupported_pad[] = "UNSUPPORTED CONTROLLER";
static const uint8 pad_text_unplugged[] = "UNPLUGGED";
static const uint8 pad_text_on[] = "on";
static const uint8 pad_text_off[] = "off";
static const uint8 pad_text_left_pedal[] = "Left Pedal";
static const uint8 pad_text_right_pedal[] = "Right Pedal";
static const uint8 pad_text_wheel[] = "Wheel";
static const uint8 pad_text_l_stick_glyph_84[] = "L. stick \204";
static const uint8 pad_text_l_stick_glyph_85[] = "L. stick \205";
static const uint8 pad_text_r_stick_glyph_84[] = "R. stick \204";
static const uint8 pad_text_r_stick_glyph_85[] = "R. stick \205";
static const uint8 pad_text_left[] = "Left";
static const uint8 pad_text_down[] = "Down";
static const uint8 pad_text_right[] = "Right";
static const uint8 pad_text_up[] = "Up";
static const uint8 pad_text_dual_shock[] = "Dual shock";
static const uint8 pad_text_r3[] = "R3";
static const uint8 pad_text_l3[] = "L3";
static const uint8 pad_text_select[] = "Select";
static const uint8 pad_text_glyph_81[] = "\201";
static const uint8 pad_text_glyph_82[] = "\202";
static const uint8 pad_text_glyph_80[] = "\200";
static const uint8 pad_text_glyph_83[] = "\203";
static const uint8 pad_text_r1[] = "R1";
static const uint8 pad_text_l1[] = "L1";
static const uint8 pad_text_r2[] = "R2";
static const uint8 pad_text_l2[] = "L2";
const uint8 pad_text_dual_shock_notice[] = "(DUAL SHOCK)";
const uint8 pad_text_start_when_done[] = "START when done";
const uint8 pad_text_calibrate[] = "\200 calibrate";
const uint8 pad_text_none[] = "None";
static const uint8 pad_text_machine_gun[] = "Machine Gun";
static const uint8 pad_text_fire[] = "Fire";
static const uint8 pad_text_next_weapon[] = "Next Weapon";
static const uint8 pad_text_prev_weapon[] = "Prev Weapon";
static const uint8 pad_text_target_select[] = "Target Select";
static const uint8 pad_text_rear_view[] = "Rear View";
static const uint8 pad_text_view_select[] = "View Select";
static const uint8 pad_text_accelerate[] = "Accelerate";
static const uint8 pad_text_brake_reverse[] = "Brake/Reverse";
static const uint8 pad_text_hand_brake[] = "Hand Brake";
static const uint8 pad_text_steer_left[] = "Steer Left";
static const uint8 pad_text_steer_right[] = "Steer Right";
static const uint8 pad_text_brake[] = "Brake";
static const uint8 pad_text_reverse[] = "Reverse";
static const uint8 pad_text_steer[] = "Steer";
static const uint8 pad_text_accel_brake[] = "Accel/Brake";
static const uint8 pad_text_camera_orbit[] = "Camera Orbit";
static const uint8 pad_text_camera_dolly[] = "Camera Dolly";

static const uint8 *const pad_no_actions[] = {pad_text_none, NULL};

static const uint8 *const pad_digital_buttons[] = {pad_text_none, pad_text_machine_gun, pad_text_fire, pad_text_next_weapon, pad_text_prev_weapon, pad_text_target_select, pad_text_rear_view, pad_text_view_select, pad_text_accelerate, pad_text_brake_reverse, pad_text_hand_brake, pad_text_steer_left, pad_text_steer_right, NULL};

static const uint8 *const pad_wheel_buttons[] = {pad_text_none, pad_text_machine_gun, pad_text_fire, pad_text_next_weapon, pad_text_prev_weapon, pad_text_target_select, pad_text_rear_view, pad_text_view_select, pad_text_reverse, NULL};

static const uint8 *const pad_wheel_axes[] = {pad_text_none, pad_text_steer, pad_text_accelerate, pad_text_brake, NULL};

static const uint8 *const pad_analog_buttons[] = {pad_text_none, pad_text_machine_gun, pad_text_fire, pad_text_next_weapon, pad_text_prev_weapon, pad_text_target_select, pad_text_rear_view, pad_text_view_select, pad_text_accelerate, pad_text_brake_reverse, pad_text_hand_brake, NULL};

static const uint8 *const pad_analog_axes[] = {pad_text_none, pad_text_steer, pad_text_accel_brake, pad_text_camera_orbit, pad_text_camera_dolly, NULL};

const SHELL_CONTROLLER_INFO shell_pads[6] = {
    {pad_text_unplugged,       pad_no_actions,      NULL,            1,  0, 0x00000000, 36, 0},
    {pad_text_unsupported_pad, pad_no_actions,      NULL,            1,  0, 0x00000000, 36, 0},
    {pad_text_pad,             pad_digital_buttons, NULL,            13, 0, 0x0000F1FF, 22, 0},
    {pad_text_steering_wheel,  pad_wheel_buttons,   pad_wheel_axes,  9,  4, 0x0007F03C, 87, 3},
    {pad_text_analog_joystick, pad_analog_buttons,  pad_analog_axes, 11, 5, 0x000FF1FF, 64, 4},
    {pad_text_analog_pad,      pad_analog_buttons,  pad_analog_axes, 11, 5, 0x000FF7FF, 38, 4},
};

const uint8 *const shell_pad_labels[23] = {pad_text_l2, pad_text_r2, pad_text_l1, pad_text_r1, pad_text_glyph_83, pad_text_glyph_80, pad_text_glyph_82, pad_text_glyph_81, pad_text_select, pad_text_l3, pad_text_r3, pad_text_dual_shock, pad_text_up, pad_text_right, pad_text_down, pad_text_left, pad_text_r_stick_glyph_85, pad_text_r_stick_glyph_84, pad_text_l_stick_glyph_85, pad_text_l_stick_glyph_84, pad_text_wheel, pad_text_right_pedal, pad_text_left_pedal};

const uint8 *const shell_pad_toggle[2] = {pad_text_off, pad_text_on};
const uint32 shell_pad_button_colors[4] = {0x00408040, 0x00202080, 0x00804040, 0x00804080};
const PSX_RECT shell_pad_val_clear = {256, 352, 384, 60};
const PSX_RECT shell_pad_axis_border = {62, 220, 260, 20};
const PSX_RECT shell_pad_axis_clear = {64, 222, 256, 16};

static const uint8 settings_difficulty_title[] = "DIFFICULTY SETTING";
static const uint8 settings_unleaded[] = "Unleaded";
static const uint8 settings_super_unleaded[] = "Super Unleaded";
static const uint8 settings_premium_high_octane[] = "Premium High Octane";
static const uint8 settings_audio_title[] = "AUDIO SETTINGS";
static const uint8 settings_music[] = "Music";
static const uint8 settings_sound_effects[] = "Sound Effects";
static const uint8 settings_mode[] = "Mode";
static const char settings_mono[] = "mono";
static const char settings_stereo[] = "stereo";
static const uint8 settings_scr_title[] = "SCREEN ADJUSTMENT";

const SHELL_SETTINGS_TEXT shell_settings_text = {
    settings_difficulty_title,
    {settings_unleaded, settings_super_unleaded, settings_premium_high_octane},
    settings_audio_title,
    {settings_music,    settings_sound_effects,  settings_mode               },
    settings_mono,
    settings_stereo,
    settings_scr_title
};

static const uint8 footer_select_84[] = "\204select";
static const uint8 footer_accept[] = "\202accept";
static const uint8 footer_back[] = "\203back";
static const uint8 footer_replay[] = "\200replay";
static const uint8 footer_main_menu[] = "\201main menu";
static const uint8 footer_select_86[] = "\206select";
static const uint8 footer_select_85[] = "\205select";
static const uint8 footer_movie[] = "\202movie";
static const uint8 footer_passcode[] = "\200passcode";
static const uint8 footer_cancel[] = "\203cancel";
const uint8 *const shell_footer_main[4] = {footer_select_84, footer_accept, footer_back, footer_replay};
const uint8 *const shell_footer_main_root[3] = {footer_select_84, footer_accept, footer_replay};
const uint8 *const shell_footer_map[3] = {footer_select_84, footer_accept, footer_back};
const uint8 *const shell_footer_menu[4] = {footer_select_84, footer_accept, footer_back, footer_main_menu};
const uint8 *const shell_footer_opponents[4] = {footer_select_86, footer_accept, footer_back, footer_main_menu};
const uint8 *const shell_footer_characters[4] = {footer_select_85, footer_accept, footer_back, footer_main_menu};
const uint8 *const shell_footer_profile[4] = {footer_select_86, footer_movie, footer_passcode, footer_back};
const uint8 *const shell_footer_passcode[3] = {footer_select_86, footer_accept, footer_cancel};
static const uint8 option_text_game_status[] = "Game Status";
static const uint8 option_text_memory_card[] = "Memory Card";
static const uint8 option_text_difficulty[] = "Difficulty";
static const uint8 option_text_pad_1[] = "Controller 1";
static const uint8 option_text_pad_2[] = "Controller 2";
static const uint8 option_text_audio[] = "Audio";
static const uint8 option_text_scr[] = "Screen";
static const uint8 option_text_credits[] = "Credits";
static const uint8 option_text_save[] = "Save";
static const uint8 option_text_load[] = "Load";
const uint8 *const shell_legacy_options_text[8] = {option_text_game_status, option_text_memory_card, option_text_difficulty, option_text_pad_1, option_text_pad_2, option_text_audio, option_text_scr, option_text_credits};
const SHELL_OPTION_ITEM shell_option_items[SHELL_OPTION_COUNT] = {
    {option_text_game_status,   SHELL_OPTION_PROFILE     },
    {option_text_save,          SHELL_OPTION_SAVE        },
    {option_text_difficulty,    SHELL_OPTION_DIFFICULTY  },
    {option_text_pad_1,         SHELL_OPTION_CONTROLLER_1},
    {option_text_pad_2,         SHELL_OPTION_CONTROLLER_2},
    {option_text_audio,         SHELL_OPTION_AUDIO       },
    {option_text_scr,           SHELL_OPTION_SCREEN      },
    {option_text_credits,       SHELL_OPTION_CREDITS     },
    {option_text_load,          SHELL_OPTION_LOAD        },
#if USE_NET
    {(const uint8 *)"Nickname", SHELL_OPTION_NICKNAME    },
#endif
};
const uint8 shell_options_cursor[] = "\177";
const PSX_RECT shell_footer_lines[2] = {
    {0, 420, 640, 2},
    {0, 422, 640, 2},
};

static const uint8 menu_text_main_0[] = "1 PLAYER";
static const uint8 menu_text_main_1[] = "2 PLAYER";
static const uint8 menu_text_main_2[] = "OPTIONS";
static const uint8 menu_text_main_3[] = "QUEST";
static const uint8 menu_text_main_4[] = "ARCADE";
static const uint8 menu_text_main_5[] = "VERSUS";
static const uint8 menu_text_main_6[] = "COOPERATIVE";
static const uint8 menu_text_opponent_0[] = "-";
static const uint8 menu_text_opponent_1[] = "x1";
static const uint8 menu_text_opponent_2[] = "x2";
static const uint8 menu_text_opponent_3[] = "x3";
static const uint8 menu_text_location_title[] = "SELECT LOCATION";
static const uint8 menu_text_quest_title[] = "QUEST ROUTE";
static const uint8 menu_text_player_title[] = "CHOOSE PLAYER";
static const uint8 menu_text_enemy_title[] = "CHOOSE ENEMIES";
static const uint8 menu_text_dual_title_0[] = "CHOOSE";
static const uint8 menu_text_dual_title_1[] = "PLAYERS";
static const uint8 menu_text_cooperative_title[] = "CHOOSE PLAYERS";
static const uint8 menu_text_player_0[] = "Player 1";
static const uint8 menu_text_player_1[] = "Player 2";
static const uint8 menu_text_waiting[] = "Waiting for other player";
static const uint8 menu_text_credits_title[] = "CREDITS";
static const uint8 menu_text_scr_notice[] = "Use \206 to move screen";
static const uint8 menu_text_profile_title[] = "GAME STATUS";
static const uint8 menu_text_quest_status_0[] = "Classified";
static const uint8 menu_text_quest_status_1[] = "Not completed";
static const uint8 menu_text_quest_status_2[] = "Objective met: Yes";
static const uint8 menu_text_quest_status_3[] = "Objective met: No";

const SHELL_MENU_TEXT shell_menu_text = {
    {
     {menu_text_main_0, SHELL_MENU_SINGLE_PAGE},
     {menu_text_main_1, SHELL_MENU_MULTI_PAGE},
     {menu_text_main_2, SHELL_MENU_OPTIONS},
     {menu_text_main_3, SHELL_MENU_QUEST},
     {menu_text_main_4, SHELL_MENU_ARCADE},
     {menu_text_main_5, SHELL_MENU_VERSUS},
     {menu_text_main_6, SHELL_MENU_COOPERATIVE},
#if USE_NET
     {(const uint8 *)"MULTIPLAYER", SHELL_MENU_ONLINE},
#endif
     },
    {menu_text_opponent_0, menu_text_opponent_1, menu_text_opponent_2, menu_text_opponent_3},
    menu_text_location_title,
    menu_text_quest_title,
    menu_text_player_title,
    menu_text_enemy_title,
    {menu_text_dual_title_0, menu_text_dual_title_1},
    menu_text_cooperative_title,
    {menu_text_player_0, menu_text_player_1},
    menu_text_waiting,
    menu_text_credits_title,
    menu_text_scr_notice,
    menu_text_profile_title,
    {menu_text_quest_status_0, menu_text_quest_status_1, menu_text_quest_status_2, menu_text_quest_status_3}
};

static const uint8 location_name_0[] = "Secret Base";
static const uint8 location_region_0[] = "Nevada";
static const char location_path_0[] = "Terrain\\ScrtBase.exp";
static const uint8 location_name_1[] = "Sand Factory";
static const uint8 location_region_1[] = "Utah";
static const char location_path_1[] = "Terrain\\SandFact.exp";
static const uint8 location_name_2[] = "Oil Fields";
static const uint8 location_region_2[] = "New Mexico";
static const char location_path_2[] = "Terrain\\OilField.exp";
static const uint8 location_name_3[] = "Aircraft Graveyard";
static const uint8 location_region_3[] = "Arizona";
static const char location_path_3[] = "Terrain\\AirGrave.exp";
static const uint8 location_name_4[] = "Ghost Town";
static const char location_path_4[] = "Terrain\\WildWest.exp";
static const uint8 location_name_5[] = "Hoover Dam";
static const uint8 location_region_5[] = "Arizona/Nevada";
static const char location_path_5[] = "Terrain\\HoovrDam.exp";
static const uint8 location_name_6[] = "Valley Farms";
static const uint8 location_region_6[] = "California";
static const char location_path_6[] = "Terrain\\VallyFrm.exp";
static const uint8 location_name_7[] = "Casino City";
static const char location_path_7[] = "Terrain\\CasnoCty.exp";
static const uint8 location_name_8[] = "Canyonlands";
static const char location_path_8[] = "Terrain\\CanynLnd.exp";
static const uint8 location_name_9[] = "Ski Resort";
static const uint8 location_region_9[] = "Colorado";
static const char location_path_9[] = "Terrain\\SkiResrt.exp";
static const uint8 profile_status_0[] = "Unlocked";
static const uint8 profile_status_1[] = "Quest in progress";
static const uint8 profile_status_2[] = "Finished/Objectives missed";
static const uint8 profile_status_3[] = "Quest Completed";

static const SHELL_LOCATION shell_locations[SHELL_LOCATION_COUNT] = {
    {4, location_name_0, location_region_0, 138, 182, location_path_0},
    {1, location_name_1, location_region_1, 220, 166, location_path_1},
    {8, location_name_2, location_region_2, 308, 276, location_path_2},
    {5, location_name_3, location_region_3, 172, 296, location_path_3},
    {0, location_name_4, location_region_2, 252, 228, location_path_4},
    {3, location_name_5, location_region_5, 166, 224, location_path_5},
    {7, location_name_6, location_region_6, 84,  222, location_path_6},
    {6, location_name_7, location_region_0, 116, 144, location_path_7},
    {2, location_name_8, location_region_1, 192, 186, location_path_8},
    {9, location_name_9, location_region_9, 270, 182, location_path_9},
};

const uint8 *const shell_profile_status[4] = {profile_status_0, profile_status_1, profile_status_2, profile_status_3};

const SHELL_LOCATION *shell_location(uint32 idx)
{
    XASSERT(idx < SHELL_LOCATION_COUNT);
    return &shell_locations[idx];
}

void shell_image_table_load(SHELL_IMAGE_TABLE *table, const char *path, uint32 count)
{
    uint32 idx, offset;
    memset(table, 0, sizeof(*table));
    XASSERT(count <= SHELL_IMAGE_TABLE_CAPACITY);
    table->data = asset_read_file(path, &table->bytes);
    XASSERT((table->data != NULL) && (table->bytes >= 4 + count * 4));
    for (idx = 0; idx < count; ++idx)
    {
        memcpy(&offset, table->data + 4 + idx * 4, sizeof(offset));
        XASSERT(offset <= table->bytes);
        table->image[idx].data = table->data + offset;
        table->image[idx].bytes = table->bytes - offset;
    }
}

void shell_image_table_release(SHELL_IMAGE_TABLE *table)
{
    free(table->data);
    tex_forget_src();
    memset(table, 0, sizeof(*table));
}

uint32 shell_image_spr(SPRITE_PACKET *packet, const SHELL_IMAGE_SOURCE *image, TEXTURE *tex, uint32 x, uint32 y)
{
    TIM_IMAGE parsed;
    tex_parse_data(&parsed, image->data, image->bytes);
    return spr_load_image(packet, &parsed, tex, x, y);
}

static const uint8 chassey_name[] = "Chassey Blue";
static const uint8 chassey_vehicle[] = "'67 Rattler";
static const uint8 clyde_name[] = "Slick Clyde";
static const uint8 clyde_vehicle[] = "'70 Clydesdale";
static const uint8 sheila_name[] = "Sheila";
static const uint8 sheila_vehicle[] = "'74 Strider";
static const uint8 torque_name[] = "John Torque";
static const uint8 torque_vehicle[] = "'69 Jefferson";
static const uint8 dave_name[] = "Dave";
static const uint8 dave_vehicle[] = "'70 Van";
static const uint8 convoy_name[] = "Convoy";
static const uint8 convoy_vehicle[] = "'72 Moth Truck";
static const uint8 loki_name[] = "Loki";
static const uint8 loki_vehicle[] = "'73 Glenn 4x4";
static const uint8 houston_name[] = "Houston 3";
static const uint8 houston_vehicle[] = "'75 Palamino";
static const uint8 boogie_name[] = "Boogie";
static const uint8 boogie_vehicle[] = "'76 Leprechaun";
static const uint8 beezwax_name[] = "Beezwax";
static const uint8 beezwax_vehicle[] = "'70 Stag Pickup";
static const uint8 molo_name[] = "Molo";
static const uint8 molo_vehicle[] = "'66 School Bus";
static const uint8 sid_name[] = "Sid Burn";
static const uint8 sid_vehicle[] = "'69 Manta";
static const uint8 alien_name[] = "\"Y\" the Alien";
static const uint8 alien_vehicle[] = "'64 Luxo Saucer";

const SHELL_CHARACTER_INFO shell_characters[SHELL_CHARACTER_COUNT] = {
    {chassey_name, "Video\\Chassey.str",  chassey_vehicle, 29, 0,   12, 47},
    {clyde_name,   "Video\\Clyde.str",    clyde_vehicle,   25, 1,   20, 26},
    {sheila_name,  "Video\\Sheila.str",   sheila_vehicle,  27, 2,   32, 44},
    {torque_name,  "Video\\Torque.str",   torque_vehicle,  17, 3,   42, 24},
    {dave_name,    "Video\\Dave.str",     dave_vehicle,    21, 4,   36, 24},
    {convoy_name,  "Video\\Convoy.str",   convoy_vehicle,  20, 5,   38, 24},
    {loki_name,    "Video\\Loki.str",     loki_vehicle,    22, 6,   17, 31},
    {houston_name, "Video\\Houston3.str", houston_vehicle, 28, 7,   52, 32},
    {boogie_name,  "Video\\Boogie.str",   boogie_vehicle,  19, 8,   36, 23},
    {beezwax_name, "Video\\Beezwax.str",  beezwax_vehicle, 18, 9,   32, 35},
    {molo_name,    "Video\\Molo.str",     molo_vehicle,    23, 10,  22, 32},
    {sid_name,     "Video\\Sid.str",      sid_vehicle,     24, 11,  67, 17},
    {alien_name,   "Video\\Chassey.str",  alien_vehicle,   26, 255, 24, 31},
};

static const uint8 quote_0[] = "MADE";
static const uint8 quote_1[] = "Deluxe";
static const uint8 quote_2[] = "In LuxoColor";
static const uint8 quote_3[] = "\"Others may be new, but none so truly modern!\"";
static const uint8 quote_4[] = "\"Quality made entertainment\"";
static const uint8 quote_5[] = "\"Now, with new Terrain-o-rama!\"";
static const uint8 quote_6[] = "\"It's just what the Doctor ordered!\"";
static const uint8 quote_7[] = "\"NEW & IMPROVED\"";
static const uint8 quote_8[] = "\"For the modern family!\"";
static const uint8 quote_9[] = "\"Better products for happier living!\"";
static const uint8 quote_10[] = "\"You can taste the difference!\"";

const uint8 *const shell_quotes[SHELL_QUOTE_COUNT] = {quote_0, quote_1, quote_2, quote_3, quote_4, quote_5, quote_6, quote_7, quote_8, quote_9, quote_10};

const uint8 shell_ending_order[SHELL_ENDING_COUNT] = {10, 11, 3, 7, 5, 2, 1, 8, 0, 6, 4, 9};

static const char shell_cheat_codes[][15] = {
    "MONSTER WHEELS",
    "REDUCE GRAVITY",
    "GO SIGHTSEEING",
    "I WILL NOT DIE",
    "SEE ALL MOVIES",
    "SAME CHARACTER",
    "GANGS ALL HERE",
    "INVITE VISITOR",
    "SECRET LOCALES",
    "GIMME DA WORKS",
    "DEADLY MISSILE",
    "CHANGE HOUSTON",
    "HARDEST OF ALL",
};

sint32 shell_find_cheat(const uint8 *password)
{
    char text[14];
    uint32 idx;
    FUNCTION_MARKER(0x00001958, "SHELL.DLL");
    for (idx = 0; idx < sizeof(text); ++idx)
    {
        text[idx] = password[idx] < 26 ? 'A' + password[idx] : ' ';
    }
    for (idx = 0; idx < sizeof(shell_cheat_codes) / sizeof(*shell_cheat_codes); ++idx)
    {
        if (memcmp(shell_cheat_codes[idx], text, sizeof(text)) == 0)
            return idx;
    }
    return -1;
}

static const uint8 game_glenn_vehicle[] = "Glenn";
static const uint8 game_sand_factory_name[] = "Sand Factory";
static const uint8 game_secret_base_name[] = "Secret Base";

const GAME_CHARACTER_TEXT game_characters[GAME_CHARACTER_COUNT] = {
    {chassey_name,           chassey_vehicle + 4},
    {clyde_name,             clyde_vehicle + 4  },
    {sheila_name,            sheila_vehicle + 4 },
    {torque_name,            torque_vehicle + 4 },
    {dave_name,              dave_vehicle + 4   },
    {convoy_name,            convoy_vehicle + 4 },
    {loki_name,              game_glenn_vehicle },
    {houston_name,           houston_vehicle + 4},
    {boogie_name,            boogie_vehicle + 4 },
    {beezwax_name,           beezwax_vehicle + 4},
    {molo_name,              molo_vehicle + 4   },
    {sid_name,               sid_vehicle + 4    },
    {alien_name,             alien_vehicle + 4  },
    {game_sand_factory_name, game_empty_text    },
    {game_secret_base_name,  game_empty_text    },
};

SHELL_SESSION shell_session;

FONT *shell_font_create(SHELL_FONT_ID id, uint32 mode)
{
    const SHELL_FONT_SOURCE *src;
    XASSERT((uint32)id < SHELL_FONT_COUNT);
    src = &shell_session.fonts[id];
    return font_create_data(src->data, src->bytes, mode);
}

uint32 game_shell_locked_characters(void)
{
    uint32 result = 0;
    uint32 flags;
    FUNCTION_MARKER(0x000012F8, "SHELL.DLL");
    if (campaign_character_progress(0) != 3 || campaign_character_progress(1) != 3)
        result |= 1 << 4;
    if (campaign_character_progress(2) != 3 || campaign_character_progress(3) != 3)
        result |= 1 << 5;
    if (campaign_character_progress(6) != 3 || campaign_character_progress(7) != 3)
        result |= 1 << 10;
    if (campaign_character_progress(8) != 3 || campaign_character_progress(9) != 3)
        result |= 1 << 11;
    if (campaign_character_progress(4) != 3 || campaign_character_progress(10) != 3)
        result |= 1 << 13;
    if (campaign_character_progress(5) != 3 || campaign_character_progress(11) != 3)
        result |= 1 << 14;
    if ((result & 0x6000) != 0)
        result |= 0x1000;
    flags = match_state.cheats;
    if ((flags & 0x40) != 0)
        result &= 0xFFFFF000;
    if ((flags & 0x80) != 0)
        result &= 0xFFFFEFFF;
    if ((flags & 0x100) != 0)
        result &= 0xFFFF9FFF;
    if ((flags & 0x200) != 0)
        result = 0;
    return result;
}

static void shell_fade_to_black(void)
{
    DR_MODE packet = {0};
    HD_CLOCK clock;
    uint32 fields = 0, previous = 0, og_fields = 0, due, step;
    uint64 field;
    float fraction;
    sint32 active = xport_hd != 0, reset;
    FUNCTION_MARKER(0x80015FB4, "SLUS_005.10");
    gpu_set_raster(!active);
    gpu_frame_begin();
    video_setup_bitmap_draw();
    SetDrawMode1(&packet, 1, 1, 0x40);
    DrawPrimNative(&packet, 8);
    gpu_frame_end();
    hd_clock_reset(&clock, xport_frame(), 1);
    do
    {
        xport_poll();
        if (active != (xport_hd != 0))
        {
            active = xport_hd != 0;
            gpu_set_raster(!active);
            hd_clock_reset(&clock, xport_frame(), 1);
            previous = fields;
        }
        due = hd_clock_due(&clock, xport_frame(), &reset);
        if (reset)
            previous = fields;
        for (step = 0; step < due && fields < 16; ++step)
        {
            hd_clock_step(&clock);
            previous = fields;
            ++fields;
        }
        if (active)
        {
            fraction = xport_frame_fract(&field);
            fraction = hd_clock_phase(&clock, field, fraction);
            if (!hd_fade_present(fields == 16 ? 16 : previous + (fields - previous) * fraction))
            {
                XASSERT(0 && "Startup fade presentation failed");
                return;
            }
        }
        else
        {
            gpu_frame_begin();
            while (og_fields < fields)
            {
                video_draw_blended_rect(NULL, 0x101010);
                ++og_fields;
            }
            gpu_frame_end();
            if (!gpu_present())
            {
                XASSERT(0 && "Startup fade presentation failed");
                return;
            }
        }
    } while (fields < 16);
}

static void shell_logo_hold(void)
{
    HD_CLOCK clock;
    uint32 fields = 0, due, step;
    sint32 active = xport_hd != 0, reset, finish = 0;
    if (((input_buttons.pad[0] | input_buttons.pad[1]) & 0x08400000) != 0)
        return;
    gpu_set_raster(!active);
    hd_clock_reset(&clock, xport_frame(), 1);
    do
    {
        xport_poll();
        if (active != (xport_hd != 0))
        {
            active = xport_hd != 0;
            gpu_set_raster(!active);
            hd_clock_reset(&clock, xport_frame(), 1);
        }
        due = hd_clock_due(&clock, xport_frame(), &reset);
        for (step = 0; step < due; ++step)
        {
            hd_clock_step(&clock);
            ++fields;
            input_poll();
            if (fields == 120 || ((input_buttons.pad[0] | input_buttons.pad[1]) & 0x08400000) != 0)
            {
                finish = 1;
                break;
            }
        }
        if (!(active ? hd_fade_present(0) : gpu_present()))
        {
            XASSERT(0 && "Startup logo hold presentation failed");
            return;
        }
    } while (!finish);
}

const char *game_shell_run(void)
{
    char video_name[64];
    RESOURCE_DATA cursor_data;
    uint32 asset, character, flags, prev_flags;
    uint32 bit, stages, result;
    sint32 selection;
    sint32 idx, state;
    uint32 res_offsets[4], font_idx;

    FUNCTION_MARKER(0x0000C784, "SHELL.DLL");
    memset(&shell_session, 0, sizeof(shell_session));
    game_flow.shell_active = 1;
    camera_set_viewport(320, 240, 160, 120);
    if ((sint8)game_flow.phase == 0)
    {
        for (idx = 11; idx >= 0; --idx)
        {
            campaign_progress.stage_bits[(uint32)idx] = (uint8)1;
        }
        /* Preserve the PAD clear mode previously set by card startup */
        ChangeClearPAD(0);
        input_init();
        /* default to stereo before applying a saved audio preference */
        audio_set_settings(1, audio_settings.music_volume, audio_settings.effects_volume);
        profile_load();
#ifndef AP_WEB
        game_movie_play("VIDEO\\ACTLOGO.STR", 1u, 0x08400000u);
#endif
        if (((input_buttons.pad[0] | input_buttons.pad[1]) & 0x08000000) != 0)
            game_flow.phase = 3;
        else
        {
            shell_show_logo();
            shell_logo_hold();
            shell_fade_to_black();
            if (((input_buttons.pad[0] | input_buttons.pad[1]) & 0x08000000) != 0)
                game_flow.phase = 3;
        }
    }
    state = (sint8)game_flow.phase;
    if (state < 2)
    {
        transition_stop(0);
        game_movie_play("VIDEO\\INTRO.STR", 1, 0x08400000);
    }
    else if (state == 2)
    {
        transition_stop(0);
        game_movie_play("VIDEO\\INTRO.STR", 1, 0xFFFFFFFF);
        if (input_buttons.pad[0] != 0 || input_buttons.pad[1] != 0)
            game_flow.phase = 4;
    }

    state = (sint8)game_flow.phase;
    shell_session.res_data = asset_read_file("Shell\\Resource.tbl", &shell_session.res_bytes);
    XASSERT((shell_session.res_data != NULL) && (shell_session.res_bytes >= 4u + sizeof(res_offsets)));
    memcpy(res_offsets, shell_session.res_data + 4, sizeof(res_offsets));
    for (font_idx = 0; font_idx < SHELL_FONT_COUNT; ++font_idx)
    {
        SHELL_FONT_SOURCE *src = &shell_session.fonts[font_idx];
        uint32 offset = res_offsets[font_idx];
        XASSERT((offset <= shell_session.res_bytes) && (shell_session.res_bytes - offset >= 8u));
        src->data = shell_session.res_data + offset;
        src->bytes = shell_session.res_bytes - offset;
        src->glyph_height = src->data[6];
    }
    XASSERT(res_offsets[3] <= shell_session.res_bytes);
    shell_session.background = shell_session.res_data + res_offsets[3];
    shell_session.background_bytes = shell_session.res_bytes - res_offsets[3];
    cursor_data.data = asset_read_file("Shell\\Cursor.bin", &cursor_data.bytes);
    XASSERT(cursor_data.data != NULL);
    shell_session.cursor_model = res_create_bin(cursor_data);
    shell_session.sound_bank = audio_load_bank("Shell\\Sounds.SND");
    if (state < 4)
    {
        transition_stop(0);
        idx = 0;
        while (shell_show_start_prompt() == 0)
        {
            snprintf(video_name, sizeof(video_name), "Video\\Demo%c.str", idx + 0x31);
            game_movie_play(video_name, 1, 0xFFFFFFFF);
            idx = (idx + 1) % 5;
        }
        audio_start_effect(1, shell_session.sound_bank, 8);
        shell_fade_to_black();
    }

    if ((sint8)game_flow.phase == 4 && (sint8)match_state.mode == 0
#if USE_NET
        && !online_ui_pending()
#endif
    )
    {
        if (match_result.win != 0)
        {
            prev_flags = campaign_progress.stage_bits[(uint32)((sint8)match_state.cars[0])];
            state = (sint8)match_state.campaign_stage;
            if (state == 31 - math_lzc(prev_flags))
            {
                character = ((sint8)match_state.cars[0]);
                bit = ((sint8)match_state.campaign_stage) & 31;
                flags = prev_flags & ~(1u << bit) | 2u << bit;
                campaign_progress.stage_bits[character] = (uint8)flags;
                character = ((sint8)match_state.cars[0]);
                stages = campaign_character(character)->stage_count;
                if ((sint32)(uint32)campaign_progress.stage_bits[character] >= (sint32)(1u << (stages & 31)))
                {
                    transition_stop(0);
                    character = ((sint8)match_state.cars[0]);
                    XASSERT(character < SHELL_CHARACTER_COUNT);
                    game_movie_play(shell_characters[character].movie, 1, 0x08400000);
                }
            }
            if (match_result.objective != 0)
            {
                character = ((sint8)match_state.cars[0]);
                bit = ((sint8)match_state.campaign_stage) & 31;
                flags = campaign_progress.stage_bits[character];
                campaign_progress.stage_bits[character] = (uint8)(flags | 1u << bit);
            }
            character = ((sint8)match_state.cars[0]);
            flags = campaign_progress.stage_bits[character];
            if (flags != prev_flags)
            {
                stages = campaign_character(character)->stage_count;
                if (flags == (2u << (stages & 31)) - 1)
                    match_state.mode = (uint8)0xFF;
            }
        }
        if ((sint8)match_state.mode == 0)
        {
            result = shell_select_quest(((sint8)match_state.cars[0]));
            match_state.arena = (uint8)result;
            transition_start(1);
            campaign_prepare_results();
            if ((input_buttons.pad[0] & 0x08400000) != 0)
                goto cleanup;
        }
    }

    result = game_shell_locked_characters();
    shell_session.locked_characters = result;
    match_capture_settings(&match_saved_settings);
    /* returning to menu stays inside this session and retains playback */
    audio_play_music(0);
menu:
#if USE_NET
    if (online_ui_pending() && online_ui_run())
        goto cleanup;
#endif
    match_restore_settings(&match_saved_settings);
    selection = shell_select_mode();
    transition_start(1);
#if USE_NET
    if (selection == SHELL_MENU_ONLINE)
    {
        if (online_ui_run())
            goto cleanup;
        goto menu;
    }
#endif
    if (selection < 0 || selection >= 5)
        goto menu_finish;
    switch (selection)
    {
        case SHELL_MENU_QUEST:
            goto character_menu;
        case SHELL_MENU_ARCADE:
            goto single_menu;
        case SHELL_MENU_VERSUS:
            goto versus_menu;
        case SHELL_MENU_COOPERATIVE:
            goto cooperative_menu;
        case SHELL_MENU_OPTIONS:
            goto options_menu;
        default:
            goto menu_finish;
    }

character_menu:
    asset = shell_session.locked_characters;
    match_state.mode = (uint8)0;
    result = shell_select_car(asset | 0x1000, 0);
    match_state.cars[0] = (uint8)result;
    match_state.cars[1] = (uint8)0xFF;
    transition_start(1);
    if ((input_buttons.pad[0] & 0x00900000) != 0)
        goto menu_finish;
    result = shell_select_quest(((sint8)match_state.cars[0]));
    match_state.arena = (uint8)result;
    transition_start(1);
    campaign_prepare_results();
    if ((input_buttons.pad[0] & 0x00100000) != 0)
        goto character_menu;
    goto menu_finish;

single_menu:
    asset = shell_session.locked_characters;
    match_state.mode = (uint8)1;
    result = shell_select_location(asset);
    match_state.arena = (uint8)result;
    transition_start(1);
    if (((input_buttons.pad[0] | input_buttons.pad[1]) & 0x00900000) != 0)
        goto menu_finish;
    result = shell_select_car(shell_session.locked_characters, 1);
    match_state.cars[0] = (uint8)result;
    match_state.cars[1] = (uint8)0xFF;
    transition_start(1);
    if ((input_buttons.pad[0] & 0x00100000) != 0)
        goto single_menu;
    goto menu_finish;

versus_menu:
    asset = shell_session.locked_characters;
    match_state.mode = (uint8)3;
    result = shell_select_location(asset);
    match_state.arena = (uint8)result;
    transition_start(1);
    if (((input_buttons.pad[0] | input_buttons.pad[1]) & 0x00900000) != 0)
        goto menu_finish;
    result = shell_select_dual_cars(shell_session.locked_characters);
    match_state.cars[0] = (uint8)result;
    match_state.cars[1] = (uint8)(result >> 8);
    transition_start(1);
    if (((input_buttons.pad[0] | input_buttons.pad[1]) & 0x00100000) != 0)
        goto versus_menu;
    goto menu_finish;

cooperative_menu:
    asset = shell_session.locked_characters;
    match_state.mode = (uint8)4;
    result = shell_select_location(asset);
    match_state.arena = (uint8)result;
    transition_start(1);
    if (((input_buttons.pad[0] | input_buttons.pad[1]) & 0x00900000) != 0)
        goto menu_finish;
    result = shell_select_cooperative_cars(shell_session.locked_characters);
    match_state.cars[0] = (uint8)result;
    match_state.cars[1] = (uint8)(result >> 8);
    transition_start(1);
    if (((input_buttons.pad[0] | input_buttons.pad[1]) & 0x00100000) != 0)
        goto cooperative_menu;
    goto menu_finish;

options_menu:
    shell_show_options();
    transition_start(1);
menu_finish:;
    if (((input_buttons.pad[0] | input_buttons.pad[1]) & 0x00900000) != 0)
        goto menu;
    if (selection >= 0)
    {
        match_result.score[1] = 0;
        match_result.score[0] = 0;
    }
cleanup:
    res_destroy(shell_session.cursor_model);
    free(shell_session.res_data);
    tex_forget_src();
    audio_bank_destroy(shell_session.sound_bank);
    memset(&shell_session, 0, sizeof(shell_session));
    character = ((sint8)match_state.arena);
    game_flow.shell_active = 0;
    game_flow.phase = 4;
    return shell_location(character)->path;
}

typedef struct SHELL_INTRO
{
    FONT *font;
    const uint8 *text;
    sint32 ready;
} SHELL_INTRO;

static sint32 shell_intro_tick(void *context)
{
    if (hd_menu_mode() && !hd_menu_active() && !hd_menu_og_frame())
        return 0;
    /* the shared player presents OG after compose; HD redraws the latest completed frame */
    return !hd_menu_active() || hd_menu_present(1);
}

static sint32 shell_intro_quote(SHELL_INTRO *intro)
{
    static const PSX_RECT quote_area = {0, 320, 640, 160};
    if (!hd_menu_ui_begin())
        return 0;
    font_draw_aligned(intro->font, intro->text, &quote_area, 2, 0, 0);
    if (!hd_menu_ui_end())
        return 0;
    intro->ready = 1;
    return 1;
}

static sint32 shell_intro_compose(void *context, const uint8 *rgb, uint32 width, uint32 height, uint32 number)
{
    SHELL_INTRO *intro = context;
    PSX_RECT rect = {96, 112, 448, 160};
    if (width != 448 || height != 160 || !hd_menu_video(0, rgb, width * height * 3, &rect))
        return 0;
    if (!intro->ready && !shell_intro_quote(intro))
        return 0;
    if (!hd_menu_active() && !hd_menu_og_frame())
        return 0;
    input_poll();
    SetDispMask(1);
    return 1;
}

static sint32 shell_intro_finish(void *context, uint32 step)
{
    /* tick precedes decode, so publish the final decoded HD frame before returning */
    return hd_menu_active() && !hd_menu_present(1) ? -1 : 0;
}

static sint32 shell_intro_movie(const char *path, SHELL_INTRO *intro)
{
    char src[260];
    sint32 result;
    XportFmvPresentation presentation = {0};
    XportFmvPlayback playback = {0};
    if (!movie_data_path(path, src, sizeof(src)))
    {
        return 0;
    }
    presentation.controllers = 3;
    presentation.skip_buttons = PADRdown | PADstart;
    presentation.context = intro;
    presentation.tick = shell_intro_tick;
    presentation.compose = shell_intro_compose;
    presentation.finish = shell_intro_finish;
    playback.presentation = &presentation;
    playback.preserve_vsync = 1;
    playback.preserve_volume = 1;
    result = xport_fmv_play_configured(src, 90, 0, &playback);
    if (result >= 0)
        SetDispMask(1);
    return result >= 0;
}

void shell_show_logo(void)
{
    SHELL_INTRO intro = {0};
    FUNCTION_MARKER(0x0000238C, "SHELL.DLL");
    gpu_frame_begin();
    SetDispMask(0);
    video_setup_bitmap_disp(0);
    if (!hd_menu_begin(NULL, 0))
    {
        gpu_frame_end();
        goto failed;
    }
    intro.font = font_load_file("Shell\\Slogan.fnt", 0);
    gpu_frame_end();
    if (intro.font == NULL)
        goto failed;
    intro.text = shell_quotes[((random_next() * 11) >> 15)];
    if (!hd_menu_ui_begin() || !hd_menu_ui_end())
        goto failed;
    if (!hd_menu_active() && !hd_menu_og_frame())
        goto failed;
    if (!shell_intro_movie("Video\\Luxoflux.str", &intro))
        goto failed;
    if (!intro.ready)
    {
        /* a skip before the first source frame still reveals the original quote */
        if (!shell_intro_quote(&intro) || !(hd_menu_active() ? hd_menu_present(1) : hd_menu_og_frame()))
            goto failed;
    }
    if (!hd_menu_transition_source())
        goto failed;
    goto cleanup;
failed:
    XASSERT(0 && "Startup logo presentation failed");
cleanup:
    hd_menu_end();
    if (intro.font != NULL)
        font_destroy(intro.font);
}

static sint32 shell_start_prompt_ui(FONT *font, uint32 cycle, sint32 visible)
{
    if (!hd_menu_ui_begin())
        return 0;
    if (visible)
        font_draw_aligned(font, (const uint8 *)"PRESS START", &shell_prompt_rect, 0x4446, cycle, 0x80060000);
    return hd_menu_ui_end();
}

uint32 shell_show_start_prompt(void)
{
    uint32 bytes = 0, elapsed = 0, result = 0, due, step;
    uint8 *bitmap;
    FONT *font = NULL;
    HD_CLOCK clock;
    sint32 dirty = 1, visible = 1, reset, finish = 0;
    FUNCTION_MARKER(0x000024BC, "SHELL.DLL");
    bitmap = asset_read_file("Shell\\Legal.bs", &bytes);
    XASSERT(bitmap != NULL);
    gpu_frame_begin();
    SetDispMask(0);
    video_setup_bitmap_disp(0);
    if (!hd_menu_begin(bitmap, bytes))
    {
        gpu_frame_end();
        goto failed;
    }
    free(bitmap);
    bitmap = NULL;
    font = shell_font_create(SHELL_FONT_TITLE, 1);
    if (font == NULL)
    {
        gpu_frame_end();
        goto failed;
    }
    font->tint.r = 124;
    font->tint.g = 96;
    font->tint.b = 0;
    SetDispMask(1);
    gpu_frame_end();
    if (!shell_start_prompt_ui(font, 0, visible))
        goto failed;
    hd_clock_reset(&clock, xport_frame(), 1);
    for (;;)
    {
        xport_poll();
        if (hd_menu_mode())
        {
            hd_clock_reset(&clock, xport_frame(), 1);
            dirty = 1;
        }
        due = hd_clock_due(&clock, xport_frame(), &reset);
        for (step = 0; step < due; ++step)
        {
            hd_clock_step(&clock);
            input_poll();
            if (((input_buttons.pad[0] | input_buttons.pad[1]) & 0x08000000) != 0)
            {
                result = finish = 1;
                break;
            }
            if (++elapsed == 1800)
            {
                finish = 1;
                break;
            }
            if (elapsed % 60 == 45 || elapsed % 60 == 0)
            {
                visible = elapsed % 60 == 0;
                if (!shell_start_prompt_ui(font, elapsed / 60, visible))
                    goto failed;
                dirty = 1;
            }
        }
        if (dirty && !hd_menu_active())
        {
            if (!hd_menu_og_frame())
                goto failed;
            dirty = 0;
        }
        if (!hd_menu_present(1))
            goto failed;
        if (finish)
            break;
    }
    if (!hd_menu_transition_source())
        goto failed;
    goto cleanup;
failed:
    XASSERT(0);
cleanup:
    hd_menu_end();
    if (font != NULL)
        font_destroy(font);
    free(bitmap);
    return result;
}

void shell_draw_footer_font(FONT *font, uint32 count, const uint8 *const *text)
{
    uint32 idx = 0, odd = 1, divisor, x;
    PSX_RECT rect;
    video_draw_solid_rect(&shell_footer_lines[0], 0x00326478);
    video_draw_solid_rect(&shell_footer_lines[1], 0);
    font->tint.r = 64;
    font->tint.g = 64;
    font->tint.b = 64;
    divisor = count << 1;
    while ((sint32)idx < (sint32)count)
    {
        x = 608 / (sint32)divisor * odd;
        ++idx;
        rect.w = 0;
        rect.h = 0;
        odd += 2;
        rect.y = 442;
        rect.x = (sint16)x;
        font_draw_aligned(font, text[idx - 1], &rect, 10, idx, divisor);
    }
}

uint32 shell_draw_footer(uint32 count, const uint8 *const *text)
{
    FONT *font;
    FUNCTION_MARKER(0x00001A30, "SHELL.DLL");
    font = shell_font_create(SHELL_FONT_MENU, 1);
    shell_draw_footer_font(font, count, text);
    return font_destroy(font);
}

static sint32 shell_mode_ui(FONT *font, FONT *footer, sint32 minimum, sint32 maximum, sint32 cur, OBJECT *object)
{
    PSX_RECT rect = {90, 296, 320, 0}, cursor = {26, 0, 64, 64};
    sint32 index;
#if USE_NET
    if (minimum == 0)
        rect.y -= 32;
#endif
    if (!hd_menu_ui_begin())
        return 0;
    shell_draw_footer_font(footer, minimum != 0 ? ((sint8)match_state.mode < 0 ? 3 : 4) : ((sint8)match_state.mode < 0 ? 2 : 3), minimum != 0 ? shell_footer_main : shell_footer_main_root);
    rect.h = font->line_height + 2;
    for (index = minimum; index <= maximum; ++index)
    {
        font->tint.r = index == cur ? 128 : 124;
        font->tint.g = index == cur ? 128 : 96;
        font->tint.b = index == cur ? 128 : 0;
#if USE_NET
        uint32 item = minimum == 0 && index >= 2 ? (index == 2 ? 7 : 2) : (uint32)index;
#else
        uint32 item = (uint32)index;
#endif
        font_draw_aligned(font, shell_menu_text.main[item].label, &rect, 0x4440, cur, minimum);
        rect.y += rect.h;
    }
    cursor.y = 280 + (font->line_height + 2) * (cur - minimum);
#if USE_NET
    if (minimum == 0)
        cursor.y -= 32;
#endif
    hd_menu_cursor(object, &cursor);
    return hd_menu_ui_end();
}

sint32 shell_select_mode(void)
{
    FONT *font = NULL, *footer = NULL;
    OBJECT *object = NULL;
    sint32 cur = 0, minimum = 0, maximum = 2 + USE_NET;
    sint32 waiting = 1, ui_dirty = 0, native_dirty = 1, clock_reset, finish = 0;
    uint32 input, due, step;
    uint64 epoch = 0, field;
    float fraction;
    HD_CLOCK clock;
    SHELL_MENU_ACTION action;
    MATRIX matrix;
    FUNCTION_MARKER(0x0000266C, "SHELL.DLL");
    transition_stop(0);
    SetDispMask(0);
    video_setup_bitmap_disp(0);
    matrix_set_identity(&matrix);
    matrix.t[0] = shell_scene.main_camera.vx;
    matrix.t[1] = shell_scene.main_camera.vy;
    matrix.t[2] = shell_scene.main_camera.vz;
    lighting_clear_color();
    lighting_set(1, shell_scene.key_light.v, 0xFFFFFF);
    camera_set(&matrix, 512);
    model_draw_prepare();
    if (!hd_menu_begin(shell_session.background, shell_session.background_bytes))
        goto failed;
    font = shell_font_create(SHELL_FONT_TITLE, 1);
    footer = shell_font_create(SHELL_FONT_MENU, 1);
    object = object_create_hierarchy(shell_session.cursor_model, 0, &object_base_type, 0);
    if (font == NULL || footer == NULL || object == NULL)
        goto failed;
    memset(object->pos.v, 0, sizeof(object->pos.v));
    object_update_matrix(object);
    object_update_extent(object);
    if (!hd_object_capture(object, ++epoch, 1) || !shell_mode_ui(font, footer, minimum, maximum, cur, object))
        goto failed;
    SetDispMask(1);
    hd_clock_reset(&clock, xport_frame(), 1);
    for (;;)
    {
        xport_poll();
        if (hd_menu_mode())
        {
            hd_clock_reset(&clock, xport_frame(), 1);
            if (!hd_object_capture(object, ++epoch, 1))
                goto failed;
            native_dirty = 1;
        }
        due = hd_clock_due(&clock, xport_frame(), &clock_reset);
        if (clock_reset && !hd_object_capture(object, ++epoch, 1))
            goto failed;
        for (step = 0; step < due; ++step)
        {
            hd_clock_step(&clock);
            if (waiting)
            {
                /* preserve the original outer menu field without a blocking VSync */
                waiting = 0;
                if (ui_dirty)
                {
                    if (!shell_mode_ui(font, footer, minimum, maximum, cur, object))
                        goto failed;
                    ui_dirty = 0;
                }
                if (!hd_object_capture(object, ++epoch, 0))
                    goto failed;
                native_dirty = 1;
                continue;
            }
            object->rot.y += 64;
            object_update_matrix(object);
            if (!hd_object_capture(object, ++epoch, 0))
                goto failed;
            native_dirty = 1;
            random_next();
            input_poll();
            input = input_buttons.pad[0] | input_buttons.pad[1];
            if ((input & 0x00200000) != 0 && (sint8)match_state.mode >= 0)
            {
                cur = -1;
                audio_start_effect(1, shell_session.sound_bank, 8);
                finish = 1;
                break;
            }
            if ((input & 0x58500000) == 0)
                continue;
            audio_start_effect(1, shell_session.sound_bank, (input & 0x08400000) != 0 ? 8 : 0);
            if ((input & 0x10000000) != 0 && minimum < cur)
                --cur;
            if ((input & 0x40000000) != 0 && cur < maximum)
                ++cur;
            if (minimum != 0 && (input & 0x00100000) != 0)
            {
                cur = minimum = 0;
                maximum = 2 + USE_NET;
            }
            waiting = ui_dirty = 1;
            if ((input & 0x08400000) == 0 || cur >= 7)
                continue;
#if USE_NET
            action = shell_menu_text.main[minimum == 0 && cur >= 2 ? (cur == 2 ? 7 : 2) : cur].action;
            if (action == SHELL_MENU_ONLINE)
            {
                cur = SHELL_MENU_ONLINE;
                finish = 1;
                break;
            }
#else
            action = shell_menu_text.main[cur].action;
#endif
            if (action == SHELL_MENU_SINGLE_PAGE)
            {
                minimum = cur = 3;
                maximum = 4;
                continue;
            }
            if (action == SHELL_MENU_MULTI_PAGE)
            {
                minimum = cur = 5;
                maximum = 6;
                continue;
            }
            if (action == SHELL_MENU_OPTIONS)
                cur = SHELL_MENU_OPTIONS;
            else if (action == SHELL_MENU_QUEST)
                cur = SHELL_MENU_QUEST;
            else if (action == SHELL_MENU_ARCADE)
                cur = SHELL_MENU_ARCADE;
            else if (action == SHELL_MENU_VERSUS)
                cur = SHELL_MENU_VERSUS;
            else if (action == SHELL_MENU_COOPERATIVE)
                cur = SHELL_MENU_COOPERATIVE;
            else
                goto failed;
            finish = 1;
            break;
        }
        if (native_dirty && !hd_menu_active())
        {
            if (!hd_menu_og_frame())
                goto failed;
            native_dirty = 0;
        }
        fraction = xport_frame_fract(&field);
        if (!hd_menu_present(hd_clock_phase(&clock, field, fraction)))
            goto failed;
        if (finish)
            break;
    }
    if (!hd_menu_transition_source())
        goto failed;
    goto cleanup;
failed:
    XASSERT(0);
    cur = -1;
cleanup:
    hd_menu_end();
    if (object != NULL)
        object_destroy_tree(object);
    res_clear_materials(shell_session.cursor_model);
    if (footer != NULL)
        font_destroy(footer);
    if (font != NULL)
        font_destroy(font);
    return cur;
}

uint32 shell_clear_scr(void)
{
    FUNCTION_MARKER(0x0000223C, "SHELL.DLL");
    video_draw_solid_rect(&shell_scr_rect, 0);
    return 0;
}

static uint32 shell_load_vehicle_models(void)
{
    FUNCTION_MARKER(0x00002264, "SHELL.DLL");
    uint8 *allocation;
    uint32 header[2], remaining = 0, dst = 0, tag;
    if (!asset_stream_open("Shell\\Vehicles.exp"))
        XASSERT(0 && "Shell\\Vehicles.exp");
    asset_read_chunk(header, &remaining);
    remaining = header[1];
    if (header[1] != 0)
    {
        do
        {
            allocation = asset_read_chunk(header, &remaining);
            if (allocation != 0)
                free(allocation);
            else
            {
                tag = header[0] >> 24 & 255 | header[0] >> 8 & 0xFF00 | (header[0] & 0xFF00) << 8 | header[0] << 24;
                if (tag == 0x584F4246)
                {
                    XASSERT(dst < RESOURCE_LIBRARY_CAPACITY);
                    res_library[dst] = res_read_stream(header[1], 0);
                    ++dst;
                }
            }
        } while (remaining != 0);
    }
    return asset_close_stream();
}

static uint32 shell_free_vehicle_models(void)
{
    FUNCTION_MARKER(0x00002334, "SHELL.DLL");
    RESOURCE *object;
    uint32 idx;
    for (idx = 0; idx < 14; ++idx)
    {
        object = res_library[idx];
        if (object != 0)
            res_destroy(object);
    }
    return 0;
}

static void shell_draw_stat_bar(uint32 x, uint32 y, uint32 width, uint32 filled, SPRITE_PACKET *background, SPRITE_PACKET *foreground)
{
    int split = (sint32)filled < (sint32)width;
    FUNCTION_MARKER(0x00004C88, "SHELL.DLL");
    foreground->spr.p[0].xy.x = (sint16)x;
    foreground->spr.p[0].xy.y = (sint16)y;
    foreground->spr.w = (sint16)(split ? filled : width);
    DrawPrimNative(foreground, sizeof(*foreground));
    if (split)
    {
        background->spr.p[0].xy.x = (sint16)(x + filled);
        background->spr.p[0].xy.y = (sint16)y;
        background->spr.w = (sint16)(width - filled);
        DrawPrimNative(background, sizeof(*background));
    }
}

static void set_model_pos(sint32 *dst, const VECTOR *src)
{
    sint32 b = src->vy;
    sint32 c = src->vz;
    dst[0] = src->vx;
    dst[1] = b;
    dst[2] = c;
}

typedef struct SHELL_CAR_UI
{
    FONT *title, *footer, *name;
    SPRITE_PACKET statistics, empty, filled;
    TEXTURE statistics_texture, empty_texture, filled_texture;
} SHELL_CAR_UI;

static void shell_car_ui_draw(SHELL_CAR_UI *ui, uint32 entry, const sint32 bars[3], sint32 opponents)
{
    const SHELL_CHARACTER_INFO *info = &shell_characters[entry];
    uint32 index;
    DrawPrimNative(&ui->statistics, sizeof(ui->statistics));
    ui->title->tint.r = 124;
    ui->title->tint.g = 96;
    ui->title->tint.b = 0;
    font_draw_aligned(ui->title, opponents ? shell_menu_text.enemy_title : shell_menu_text.player_title, &shell_selection_layout.character_title, 10, 0, 0);
    shell_draw_footer_font(ui->footer, 4, opponents ? shell_footer_opponents : shell_footer_characters);
    ui->name->tint.r = 128;
    ui->name->tint.g = 128;
    ui->name->tint.b = 128;
    font_draw_aligned(ui->name, info->vehicle_name, &shell_selection_layout.character_name, 2, 0, 0);
    if (!opponents)
        font_draw_aligned(ui->name, info->name, &shell_selection_layout.character_status, 2, 0, 0);
    ui->name->tint.r = 124;
    ui->name->tint.g = 99;
    ui->name->tint.b = 22;
    font_draw_aligned(ui->name, pad_text_glyph_87, &shell_selection_layout.character_name, 0, 0, 0);
    font_draw_aligned(ui->name, pad_text_glyph_88, &shell_selection_layout.character_name, 1, 0, 0);
    for (index = 0; index < VEHICLE_DISP_STAT_COUNT; ++index)
    {
        shell_draw_stat_bar(408, 106 + 28 * index, 98, bars[index] / 2 * 5, &ui->empty, &ui->filled);
    }
}

static sint32 shell_car_ui(SHELL_CAR_UI *ui, uint32 entry, const sint32 bars[3])
{
    if (!hd_menu_ui_begin())
        return 0;
    shell_car_ui_draw(ui, entry, bars, 0);
    return hd_menu_ui_end();
}

typedef sint32 (*SHELL_OPPONENT_UI_DRAW)(void *context, uint32 count, uint32 pos, const PSX_RECT *rects);

static void shell_select_opponents(const SHELL_IMAGE_SOURCE *res, uint32 excluded, uint32 count, const PSX_RECT *rects, uint32 first, SHELL_OPPONENT_UI_DRAW draw_ui, void *context);

typedef struct SHELL_CAR_OPPONENT_UI
{
    SHELL_CAR_UI *ui;
    const sint32 *bars;
    uint32 entry;
} SHELL_CAR_OPPONENT_UI;

static sint32 shell_car_opponents_ui(void *context, uint32 count, uint32 pos, const PSX_RECT *rects)
{
    SHELL_CAR_OPPONENT_UI *state = context;
    FONT *font = state->ui->name;
    uint32 index;
    if (!hd_menu_ui_begin())
        return 0;
    shell_car_ui_draw(state->ui, state->entry, state->bars, 1);
    for (index = 0; index < count; ++index)
    {
        PSX_RECT label = shell_selection_layout.opponent_label_default;
        label.y = rects[index].y + rects[index].h;
        font->tint.r = font->tint.g = font->tint.b = 128;
        font_draw_aligned(font, shell_menu_text.opponent[(uint32)(sint8)match_state.opponent_flags[index]], &label, 10, 0, 0);
        if (pos / 2 != index)
            continue;
        font->tint.r = 124;
        font->tint.g = 95;
        font->tint.b = 22;
        if ((pos & 1) == 0)
            label = rects[index];
        font_draw_aligned(font, pad_text_glyph_87, &label, 8, 0, 0);
        font_draw_aligned(font, pad_text_glyph_88, &label, 9, 0, 0);
    }
    return hd_menu_ui_end();
}

static sint32 shell_car_layers(const SHELL_IMAGE_TABLE *res, uint32 entry)
{
    const SHELL_CHARACTER_INFO *info = &shell_characters[entry];
    uint32 image = entry == 12 ? 18 : entry < 6 ? 17 : 16;
    if (!hd_menu_layer(0, res->image[image].data, res->image[image].bytes, &shell_selection_layout.character_preview))
        return 0;
    if (info->badge_idx != 255)
    {
        const SHELL_IMAGE_SOURCE *badge = &res->image[info->badge_idx];
        uint16 dimensions[2];
        PSX_RECT rectangle;
        if (badge->bytes < 16)
            return 0;
        memcpy(dimensions, badge->data, sizeof(dimensions));
        rectangle = (PSX_RECT){info->badge_x, info->badge_y, dimensions[0], dimensions[1]};
        return hd_menu_layer(1, badge->data + 4, badge->bytes - 4, &rectangle);
    }
    return hd_menu_layer(1, NULL, 0, NULL);
}

static uint32 shell_car_next_entry(uint32 entry, uint32 input, uint32 excluded)
{
    do
    {
        entry = (entry + (input >> 29 & 1) + ((input & 0x80000000) != 0 ? 12 : 13)) % 13;
    } while ((excluded & 1u << (entry & 31)) != 0);
    return entry;
}

uint32 shell_select_car(uint32 excluded, uint32 confirm)
{
    SHELL_IMAGE_TABLE res;
    SHELL_CAR_UI ui = {0};
    uint32 entry = 0, input, index, due, step, shown_entry;
    uint64 epoch = 0, field;
    HD_CLOCK clock;
    VEHICLE *vehicle;
    OBJECT *model;
    const OBJECT_HANDLER *callback;
    sint32 bars[3] = {0, 0, 0};
    sint32 reset, native_dirty, opponents_back;
    float fraction;
    MATRIX matrix;
    FUNCTION_MARKER(0x00004D24, "SHELL.DLL");
    shell_image_table_load(&res, "Shell\\CharSel1.tbl", 20);
    shell_load_vehicle_models();
    transition_stop(0);
    gpu_frame_begin();
    SetDispMask(0);
    video_setup_bitmap_disp(0);
    shell_image_spr(&ui.statistics, &res.image[13], &ui.statistics_texture, 374, 100);
    shell_image_spr(&ui.empty, &res.image[14], &ui.empty_texture, 0, 0);
    shell_image_spr(&ui.filled, &res.image[15], &ui.filled_texture, 0, 0);
    fallback_tex.page = 256;
    ui.title = shell_font_create(SHELL_FONT_TITLE, 1);
    ui.footer = shell_font_create(SHELL_FONT_MENU, 1);
    ui.name = shell_font_create(SHELL_FONT_MENU, 1);
    gpu_frame_end();
    if (ui.title == NULL || ui.footer == NULL || ui.name == NULL || !hd_menu_begin(NULL, 0))
        XASSERT(0);
restart:
    lighting_clear_color();
    lighting_set(0, shell_scene.key_light.v, 0xFFFFFF);
    matrix_set_identity(&matrix);
    set_model_pos(matrix.t, &shell_scene.selection_camera);
    camera_set(&matrix, 512);
    model_draw_prepare();
select_entry:
    hd_menu_layer(2, NULL, 0, NULL);
    res_clear_materials(res_library[13]);
    if (!shell_car_layers(&res, entry))
        XASSERT(0);
    vehicle = vehicle_create_from_variant(entry & 65535);
    if (entry < 12)
    {
        vehicle->rigid.object.flags |= 8;
        object_create_ground_model(&vehicle->rigid.object, model_create_from_table(res_library[13], 11));
    }
    set_model_pos(vehicle->rigid.object.pos.v, &shell_scene.vehicle_origin);
    object_update_matrix(&vehicle->rigid.object);
    object_update_extent(&vehicle->rigid.object);
    model = object_create_hierarchy(res_library[13], 10, &object_base_type, 0);
    model->model->render_flags = 64;
    model->rot.x = 0xFC00;
    set_model_pos(model->pos.v, &shell_scene.marker_origin);
    object_update_extent(model);
    object_update_matrix(model);
    audio_play_effect(1, shell_session.sound_bank, 4);
    if (!hd_menu_preview(0, &vehicle->rigid.object, &shell_selection_layout.character_confirm_preview, 184, -20) || !hd_menu_preview(1, model, &shell_selection_layout.character_confirm_preview, 184, -20) || !hd_menu_preview_underlay(1, 0) || (hd_menu_active() && !hd_menu_prepare_native()) || !hd_object_capture(&vehicle->rigid.object, ++epoch, 1) || !hd_object_capture(model, epoch, 1) || !shell_car_ui(&ui, entry, bars))
        XASSERT(0);
    SetDispMask(1);
    native_dirty = 1;
    input = 0;
    hd_clock_reset(&clock, xport_frame(), 1);
    for (;;)
    {
        xport_poll();
#if USE_NET
        online_ui_poll();
        if (online_ui_car_abort())
        {
            input = 0x00100000;
            break;
        }
#endif
        if (hd_menu_mode())
        {
            hd_clock_reset(&clock, xport_frame(), 1);
            if ((hd_menu_active() && !hd_menu_prepare_native()) || !hd_object_capture(&vehicle->rigid.object, ++epoch, 1) || !hd_object_capture(model, epoch, 1))
                XASSERT(0);
            native_dirty = 1;
        }
        due = hd_clock_due(&clock, xport_frame(), &reset);
        if (reset && (!hd_object_capture(&vehicle->rigid.object, ++epoch, 1) || !hd_object_capture(model, epoch, 1)))
            XASSERT(0);
        for (step = 0; step < due; ++step)
        {
            hd_clock_step(&clock);
            RotMatrixY(16, &vehicle->rigid.object.matrix);
            callback = vehicle->rigid.object.handler;
            if (callback != NULL)
                object_event(callback, &vehicle->rigid.object, 0, NULL);
            if ((vehicle->rigid.object.flags & 0x01100000) == 0x00100000)
            {
                audio_play_effect(1, shell_session.sound_bank, vehicle->rigid.mass <= 5120 ? 3 : vehicle->rigid.mass <= 8192 ? 1 : 2);
                vehicle->rigid.object.flags |= 0x01000000;
            }
            vehicle->rigid.object.matrix.t[2] = 0x04000000;
            vehicle->rigid.object.matrix.t[0] = 0x04000000;
            for (index = 0; index < VEHICLE_DISP_STAT_COUNT; ++index)
            {
                sint32 delta = (vehicle_tuning[entry].disp_stats[index] << 1) - bars[index];
                bars[index] += delta < -1 ? -1 : delta > 1 ? 1 : delta;
            }
            if ((hd_menu_active() && !hd_menu_prepare_native()) || !hd_object_capture(&vehicle->rigid.object, ++epoch, 0) || !hd_object_capture(model, epoch, 0))
                XASSERT(0);
            input_poll();
            input = input_buttons.pad[0];
            native_dirty = 1;
            if ((input & 0xA8D00000) != 0)
                break;
        }
        if (native_dirty)
        {
            if (!shell_car_ui(&ui, entry, bars))
                XASSERT(0);
            if (!hd_menu_active() && !hd_menu_og_frame())
                XASSERT(0);
            native_dirty = 0;
        }
        fraction = xport_frame_fract(&field);
        if (!hd_menu_present(hd_clock_phase(&clock, field, fraction)))
            XASSERT(0);
        if ((input & 0xA8D00000) != 0)
            break;
    }
    if (confirm != 0 && (input & 0x08400000) != 0)
    {
        vehicle->rigid.object.pos.x = 0x04000000;
        vehicle->rigid.object.pos.y = 0x002FF800 - vehicle->ground_offset;
        vehicle->rigid.object.pos.z = 0x04000000;
        vehicle->rigid.object.rot.y = 1251;
        object_update_matrix(&vehicle->rigid.object);
        if ((hd_menu_active() && !hd_menu_prepare_native()) || !hd_object_capture(&vehicle->rigid.object, ++epoch, 1) || (!hd_menu_active() && !hd_menu_og_frame()) || !hd_menu_present(1))
            XASSERT(0);
    }
    shown_entry = entry;
    entry = shell_car_next_entry(entry, input, excluded);
    opponents_back = 0;
    if ((input & 0x08D00000) != 0)
    {
        audio_start_effect(2, shell_session.sound_bank, (input & 0x08400000) != 0 ? shell_characters[entry].confirmation_sound : 0);
        if (confirm != 0 && (input & 0x08400000) != 0)
        {
            SHELL_CAR_OPPONENT_UI state = {&ui, bars, shown_entry};
            shell_select_opponents(&res.image[19], 1u << entry, SHELL_SINGLE_OPPONENT_COUNT, shell_single_opponent_rects, 2, shell_car_opponents_ui, &state);
            opponents_back = (input_buttons.pad[0] & 0x00100000) != 0;
        }
        else if (!hd_menu_transition_source())
            XASSERT(0);
    }
    hd_menu_preview(0, NULL, &shell_selection_layout.character_confirm_preview, 184, -20);
    hd_menu_preview(1, NULL, &shell_selection_layout.character_confirm_preview, 184, -20);
    object_destroy_tree(model);
    res_clear_materials(vehicle->rigid.object.res);
    object_destroy(&vehicle->rigid.object);
    if ((input & 0x08D00000) == 0)
        goto select_entry;
    if (opponents_back)
        goto restart;
    hd_menu_end();
    font_destroy(ui.title);
    font_destroy(ui.footer);
    font_destroy(ui.name);
    tex_release(&ui.statistics_texture);
    tex_release(&ui.empty_texture);
    tex_release(&ui.filled_texture);
    shell_image_table_release(&res);
    shell_free_vehicle_models();
    video_select_buffer(video_state.ot_buffer_idx);
    return entry;
}

static VEHICLE *shell_create_opponent_preview(uint32 slot)
{
    VEHICLE *object;
    MODEL *mesh;
    object = vehicle_create_from_variant(((sint8)match_state.cars[2 + slot]) & 0xFFFF);
    object->rigid.object.flags |= 8;
    mesh = model_create_from_table(res_library[13], 11);
    object_create_ground_model(&object->rigid.object, mesh);
    object_update_extent(&object->rigid.object);
    object->rigid.object.pos.z = 0x04000000;
    object->rigid.object.pos.x = 0x04000000;
    object->rigid.object.rot.y = 1251;
    object->rigid.object.pos.y += 3143680;
    object_update_matrix(&object->rigid.object);
    return object;
}

static sint32 shell_opponents_bind(VEHICLE *const objects[4], uint32 first, uint32 count, const PSX_RECT *rects)
{
    uint32 index;
    for (index = 0; index < count; ++index)
    {
        OBJECT *root = (sint8)match_state.opponent_flags[index] != 0 ? &objects[index]->rigid.object : NULL;
        if (!hd_menu_preview(first + index, root, &rects[index], 112, -13))
            return 0;
    }
    return 1;
}

static sint32 shell_opponents_capture(VEHICLE *const objects[4], uint32 count, uint64 epoch, sint32 reset)
{
    uint32 index;
    for (index = 0; index < count; ++index)
    {
        if (!hd_object_capture(&objects[index]->rigid.object, epoch, reset))
            return 0;
    }
    return 1;
}

static void shell_select_opponents(const SHELL_IMAGE_SOURCE *res, uint32 excluded, uint32 count, const PSX_RECT *rects, uint32 first, SHELL_OPPONENT_UI_DRAW draw_ui, void *context)
{
    VEHICLE *objects[4] = {0};
    uint8 touched[12] = {0};
    uint32 idx, scan, candidate, pos = 0, slot = 0, input = 0, due, step;
    uint16 dimensions[2];
    HD_CLOCK clock;
    uint64 epoch = 0, field;
    MATRIX matrix;
    PSX_RECT background;
    sint32 dir, changed, reset, dirty, outer_end;
    float fraction;
    const OBJECT_HANDLER *callback;
    XASSERT(count > 0 && count <= 4 && first + count <= 8 && draw_ui != NULL);
    for (idx = 0; idx < 6; ++idx)
    {
        match_state.opponent_flags[idx] = (uint8)(idx < count);
        if (idx < count)
        {
            do
            {
                do
                {
                    candidate = (random_next() * 12) >> 15;
                } while ((excluded & 1u << candidate) != 0);
                for (scan = 0; scan < idx; ++scan)
                {
                    if ((sint8)match_state.cars[2 + scan] == (sint32)candidate)
                        break;
                }
            } while (scan < idx);
            match_state.cars[2 + idx] = (uint8)candidate;
        }
        else
            match_state.cars[2 + idx] = (uint8)255;
    }
    if ((match_state.cheats & 32) != 0)
        excluded = 0;
    XASSERT(res->data != NULL && res->bytes >= 16);
    memcpy(dimensions, res->data, sizeof(dimensions));
    background = (PSX_RECT){0, 0, dimensions[0], dimensions[1]};
    if (!hd_menu_layer(2, res->data + 4, res->bytes - 4, &background))
        XASSERT(0);
    matrix_set_identity(&matrix);
    set_model_pos(matrix.t, &shell_scene.selection_camera);
    camera_set(&matrix, 256);
    model_draw_prepare();
    for (idx = 0; idx < count; ++idx)
    {
        objects[idx] = shell_create_opponent_preview(idx);
        touched[(uint8)match_state.cars[2 + idx]] = 1;
    }
    if (!shell_opponents_bind(objects, first, count, rects) || (hd_menu_active() && !hd_menu_prepare_native()) || !shell_opponents_capture(objects, count, ++epoch, 1))
        XASSERT(0);
    dirty = 1;
activate:
    slot = pos / 2;
    hd_menu_preview(first + slot, NULL, &rects[slot], 112, -13);
    object_destroy(&objects[slot]->rigid.object);
    objects[slot] = shell_create_opponent_preview(slot);
    touched[(uint8)match_state.cars[2 + slot]] = 1;
    if (!shell_opponents_bind(objects, first, count, rects) || (hd_menu_active() && !hd_menu_prepare_native()) || !shell_opponents_capture(objects, count, ++epoch, 1))
        XASSERT(0);
    hd_clock_reset(&clock, xport_frame(), 1);
    dirty = 1;
    for (;;)
    {
        xport_poll();
        if (hd_menu_mode())
        {
            hd_clock_reset(&clock, xport_frame(), 1);
            if ((hd_menu_active() && !hd_menu_prepare_native()) || !shell_opponents_capture(objects, count, ++epoch, 1))
                XASSERT(0);
            dirty = 1;
        }
        due = hd_clock_due(&clock, xport_frame(), &reset);
        if (reset && !shell_opponents_capture(objects, count, ++epoch, 1))
            XASSERT(0);
        outer_end = 0;
        for (step = 0; step < due; ++step)
        {
            hd_clock_step(&clock);
            if (!draw_ui(context, count, pos, rects))
                XASSERT(0);
            if ((hd_menu_active() ? !hd_menu_prepare_native() : !hd_menu_og_frame()) || !shell_opponents_capture(objects, count, ++epoch, 0))
                XASSERT(0);
            dirty = 0;
            RotMatrixY(16, &objects[slot]->rigid.object.matrix);
            callback = objects[slot]->rigid.object.handler;
            if (callback != NULL)
                object_event(callback, &objects[slot]->rigid.object, 0, NULL);
            objects[slot]->rigid.object.matrix.t[2] = 0x04000000;
            objects[slot]->rigid.object.matrix.t[0] = 0x04000000;
            input_poll();
            input = input_buttons.pad[0] | input_buttons.pad[1];
            if ((input & 0xF8D00000) == 0)
                continue;
            audio_start_effect(1, shell_session.sound_bank, (input & 0x08400000) != 0 ? 8 : 0);
            dir = (input >> 29 & 1) - (input >> 31);
            if ((pos & 1) != 0)
            {
                changed = (sint8)match_state.opponent_flags[slot] + dir + 4;
                match_state.opponent_flags[slot] = (uint8)(changed % 4);
            }
            else if (dir != 0)
            {
                do
                {
                    changed = ((sint8)match_state.cars[2 + slot] + dir + 12) % 12;
                    match_state.cars[2 + slot] = (uint8)changed;
                } while ((excluded & 1u << (changed & 31)) != 0);
                outer_end = 1;
            }
            if (!outer_end)
            {
                pos = (pos + (input >> 30 & 1) + 2 * count - ((input & 0x10000000) != 0 ? 1 : 0)) % (2 * count);
                outer_end = pos / 2 != slot || (input & 0x08D00000) != 0;
            }
            if (!shell_opponents_bind(objects, first, count, rects))
                XASSERT(0);
            dirty = 1;
            if (outer_end)
                break;
        }
        if (outer_end)
        {
            if (!shell_opponents_bind(objects, first, count, rects) || (hd_menu_active() && !hd_menu_prepare_native()) || !shell_opponents_capture(objects, count, ++epoch, 1))
                XASSERT(0);
        }
        if (dirty)
        {
            if (!draw_ui(context, count, pos, rects) || (!hd_menu_active() && !hd_menu_og_frame()))
                XASSERT(0);
            dirty = 0;
        }
        fraction = xport_frame_fract(&field);
        if (!hd_menu_present(hd_clock_phase(&clock, field, fraction)))
            XASSERT(0);
        if (!outer_end)
            continue;
        if ((input & 0x08400000) != 0)
        {
            for (scan = 0; scan < count; ++scan)
            {
                if ((sint8)match_state.opponent_flags[scan] != 0)
                    break;
            }
            if (scan == count)
            {
                if ((sint8)match_state.mode == 1 && (match_state.cheats & 4) != 0)
                    match_state.mode = (uint8)2;
                else
                {
                    input = 0;
                    audio_start_effect(1, shell_session.sound_bank, 11);
                }
            }
        }
        if ((input & 0x08D00000) != 0)
            break;
        goto activate;
    }
    if (!hd_menu_transition_source())
        XASSERT(0);
    for (idx = 0; idx < count; ++idx)
    {
        hd_menu_preview(first + idx, NULL, &rects[idx], 112, -13);
        object_destroy(&objects[idx]->rigid.object);
    }
    for (idx = 0; idx < 12; ++idx)
    {
        if (touched[idx])
            res_clear_materials(res_library[idx]);
    }
    hd_menu_layer(2, NULL, 0, NULL);
}

typedef struct SHELL_PAIR_UI
{
    SHELL_CAR_UI fonts;
    const SHELL_PLAYER_LAYOUT *layout;
    sint32 cooperative;
    VRAM_NODE *portraits[2];
    SPRITE_PACKET portrait_sprites[2];
    VEHICLE *objects[2], *visible[2];
    uint32 selected[2], shown[2], state[2], waiting[2];
    sint32 bars[2][3];
} SHELL_PAIR_UI;

static void shell_pair_portrait(SHELL_PAIR_UI *ui, const SHELL_IMAGE_SOURCE *image, uint32 player)
{
    const PSX_RECT *row = &ui->layout->portrait[player];
    VRAM_NODE *allocation;
    SPRITE_PACKET *sprite = &ui->portrait_sprites[player];
    if (ui->portraits[player] != NULL)
        vram_release(ui->portraits[player], 0);
    allocation = vram_allocate(row->w, row->h, 64, 256, 256, 256);
    XASSERT(allocation != NULL);
    ui->portraits[player] = allocation;
    gpu_frame_begin();
    bitmap_draw_img(image->data, image->bytes, allocation->area.x, allocation->area.y, NULL, 2);
    gpu_frame_end();
    memset(sprite, 0, sizeof(*sprite));
    sprite->page.tag = 0x01000000;
    sprite->page.code[0] = (allocation->area.y & 0x100) >> 4 | (allocation->area.x & 0x3FF) >> 6 | 0x120 | (allocation->area.y & 0x200) << 2 | 0xE1000600;
    sprite->spr.tag = 0x04000000;
    sprite->spr.rgbc.rgbc = 0x67000000;
    sprite->spr.p[0].xy.x = row->x;
    sprite->spr.p[0].xy.y = row->y;
    sprite->spr.p[0].uv.u = allocation->area.x & 63;
    sprite->spr.p[0].uv.v = allocation->area.y;
    sprite->spr.w = row->w;
    sprite->spr.h = row->h;
    MargePrimNative(&sprite->page.tag, &sprite->spr.tag);
}

static void shell_pair_ui_draw(SHELL_PAIR_UI *ui, sint32 opponents)
{
    FONT *font = ui->fonts.name;
    uint32 player, index;
    if (opponents)
    {
        video_draw_solid_rect(&shell_cooperative_opponent_clear[0], ui->layout->vehicle_background[0]);
        video_draw_solid_rect(&shell_cooperative_opponent_clear[1], ui->layout->vehicle_background[1]);
    }
    ui->fonts.title->tint.r = 124;
    ui->fonts.title->tint.g = 96;
    ui->fonts.title->tint.b = 0;
    if (ui->cooperative)
        font_draw_aligned(ui->fonts.title, opponents ? shell_menu_text.enemy_title : shell_menu_text.cooperative_title, &shell_selection_heading_rect, 0x444A, 0, 0);
    else
    {
        font_draw_aligned(ui->fonts.title, shell_menu_text.dual_title[0], &shell_selection_layout.dual_title, 0x4442, 0, 0);
        font_draw_aligned(ui->fonts.title, shell_menu_text.dual_title[1], &shell_selection_layout.dual_title, 0x4446, 0, 0);
    }
    shell_draw_footer_font(ui->fonts.footer, 4, opponents ? shell_footer_opponents : shell_footer_characters);
    for (player = 0; player < 2; ++player)
    {
        const PSX_RECT *row = &ui->layout->vehicle_label[player];
        font->tint.r = font->tint.g = font->tint.b = 128;
        if (!opponents)
        {
            if (ui->portraits[player] != NULL)
                DrawPrimNative(&ui->portrait_sprites[player], sizeof(ui->portrait_sprites[player]));
            ui->fonts.statistics.spr.p[0].xy.x = ui->cooperative ? 188 : (player != 0 ? 414 : 94);
            ui->fonts.statistics.spr.p[0].xy.y = ui->cooperative ? (player != 0 ? 280 : 68) : 170;
            DrawPrimNative(&ui->fonts.statistics, sizeof(ui->fonts.statistics));
            if (ui->portraits[player] != NULL)
                font_draw_aligned(font, shell_characters[ui->shown[player]].name, &ui->layout->character_name[player], 10, 0, 0);
        }
        video_draw_solid_rect(row, ui->layout->vehicle_background[player]);
        if (opponents)
            font_draw_aligned(font, shell_menu_text.player[player], row, 2, 0, 0);
        else if (ui->portraits[player] != NULL)
        {
            font_draw_aligned(font, ui->waiting[player] ? shell_menu_text.waiting : shell_characters[ui->shown[player]].vehicle_name, row, 2, 0, 0);
            if (!ui->waiting[player])
            {
                font->tint.rgbc = font->tint.rgbc & 0xFF000000 | ui->layout->stats_color[player];
                font_draw_aligned(font, pad_text_glyph_87, row, 0, 0, 0);
                font_draw_aligned(font, pad_text_glyph_88, row, 1, 0, 0);
            }
        }
        if (!opponents)
        {
            for (index = 0; index < 3; ++index)
            {
                shell_draw_stat_bar(ui->cooperative ? 222 : (player != 0 ? 448 : 128), (ui->cooperative ? (player != 0 ? 286 : 74) : 176) + index * 28, 98, ui->bars[player][index] * 5, &ui->fonts.empty, &ui->fonts.filled);
            }
        }
    }
}

static sint32 shell_pair_ui(SHELL_PAIR_UI *ui)
{
    if (!hd_menu_ui_begin())
        return 0;
    shell_pair_ui_draw(ui, 0);
    return hd_menu_ui_end();
}

static sint32 shell_cooperative_opponents_ui(void *context, uint32 count, uint32 pos, const PSX_RECT *rects)
{
    SHELL_PAIR_UI *ui = context;
    FONT *font = ui->fonts.name;
    uint32 index;
    if (!hd_menu_ui_begin())
        return 0;
    shell_pair_ui_draw(ui, 1);
    for (index = 0; index < count; ++index)
    {
        PSX_RECT label = shell_selection_layout.opponent_label_default;
        label.y = rects[index].y + rects[index].h;
        font->tint.r = font->tint.g = font->tint.b = 128;
        font_draw_aligned(font, shell_menu_text.opponent[(uint32)(sint8)match_state.opponent_flags[index]], &label, 10, 0, 0);
        if (pos / 2 == index)
        {
            font->tint.r = 124;
            font->tint.g = 95;
            font->tint.b = 22;
            if ((pos & 1) == 0)
                label = rects[index];
            font_draw_aligned(font, pad_text_glyph_87, &label, 8, 0, 0);
            font_draw_aligned(font, pad_text_glyph_88, &label, 9, 0, 0);
        }
    }
    return hd_menu_ui_end();
}

static void shell_pair_release_player(SHELL_PAIR_UI *ui, uint32 player)
{
    if (ui->objects[player] != NULL && ui->objects[player] != ui->visible[player])
        object_destroy(&ui->objects[player]->rigid.object);
    if (ui->visible[player] != NULL)
        object_destroy(&ui->visible[player]->rigid.object);
    ui->objects[player] = ui->visible[player] = NULL;
}

static sint32 shell_pair_capture(SHELL_PAIR_UI *ui, OBJECT *common, uint64 epoch, sint32 reset)
{
    uint32 player;
    if (hd_menu_active() && !hd_menu_prepare_native())
        return 0;
    for (player = 0; player < 2; ++player)
    {
        if (ui->visible[player] != NULL && !hd_object_capture(&ui->visible[player]->rigid.object, epoch, reset))
            return 0;
    }
    return hd_object_capture(common, epoch, reset);
}

static uint32 shell_select_pair_cars(uint32 excluded, sint32 cooperative)
{
    SHELL_IMAGE_TABLE res;
    SHELL_PAIR_UI ui = {0};
    OBJECT *common;
    VEHICLE *object;
    const OBJECT_HANDLER *callback;
    HD_CLOCK clock;
    uint64 epoch = 0, field;
    uint32 player, index, input, due, step, result;
    sint32 dirty, reset, finished;
    float fraction;
    MATRIX matrix;
    ui.cooperative = cooperative;
    ui.layout = cooperative ? &shell_cooperative_layout : &shell_dual_layout;
    ui.selected[1] = 6;
    shell_image_table_load(&res, "Shell\\CharSel2.tbl", 19);
    shell_load_vehicle_models();
    transition_stop(0);
    gpu_frame_begin();
    SetDispMask(0);
    video_setup_bitmap_disp(1);
    shell_image_spr(&ui.fonts.statistics, &res.image[13], &ui.fonts.statistics_texture, cooperative ? 188 : 94, cooperative ? 68 : 170);
    shell_image_spr(&ui.fonts.empty, &res.image[14], &ui.fonts.empty_texture, 0, 0);
    shell_image_spr(&ui.fonts.filled, &res.image[15], &ui.fonts.filled_texture, 0, 0);
    ui.fonts.title = shell_font_create(SHELL_FONT_TITLE, 1);
    ui.fonts.footer = shell_font_create(SHELL_FONT_MENU, 1);
    ui.fonts.name = shell_font_create(SHELL_FONT_MENU, 1);
    gpu_frame_end();
    if (ui.fonts.title == NULL || ui.fonts.footer == NULL || ui.fonts.name == NULL || !hd_menu_begin(res.image[cooperative ? 17 : 16].data, res.image[cooperative ? 17 : 16].bytes))
        XASSERT(0);
    lighting_clear_color();
    lighting_set(0, shell_scene.key_light.v, 0xFFFFFF);
    matrix_set_identity(&matrix);
    set_model_pos(matrix.t, &shell_scene.preview_camera);
    camera_set(&matrix, 512);
    model_draw_prepare();
    common = object_create_hierarchy(res_library[13], 10, &object_base_type, 0);
    common->model->render_flags = 64;
    common->rot.x = 0xFC00;
    set_model_pos(common->pos.v, &shell_scene.marker_origin);
    object_update_extent(common);
    object_update_matrix(common);
restart:
    ui.state[0] = ui.state[1] = 0;
    ui.waiting[0] = ui.waiting[1] = 0;
    finished = 0;
    dirty = 1;
    if (!shell_pair_ui(&ui) || !shell_pair_capture(&ui, common, ++epoch, 1))
        XASSERT(0);
    hd_clock_reset(&clock, xport_frame(), 2);
    SetDispMask(1);
    for (;;)
    {
        xport_poll();
        if (hd_menu_mode())
        {
            hd_clock_reset(&clock, xport_frame(), 2);
            if (!shell_pair_capture(&ui, common, ++epoch, 1))
                XASSERT(0);
            dirty = 1;
        }
        due = hd_clock_due(&clock, xport_frame(), &reset);
        if (reset && !shell_pair_capture(&ui, common, ++epoch, 1))
            XASSERT(0);
        for (step = 0; step < due; ++step)
        {
            hd_clock_step(&clock);
            input_poll();
            for (player = 0; player < 2; ++player)
            {
                if (ui.state[player] == 0)
                {
                    if (ui.objects[player] != NULL && ui.objects[player] != ui.visible[player])
                        object_destroy(&ui.objects[player]->rigid.object);
                    shell_pair_portrait(&ui, &res.image[ui.selected[player]], player);
                    ui.shown[player] = ui.selected[player];
                    ui.waiting[player] = 0;
                    object = vehicle_create_from_variant(ui.selected[player] & 65535);
                    ui.objects[player] = object;
                    if (ui.selected[player] < 12)
                    {
                        object->rigid.object.flags |= 8;
                        object_create_ground_model(&object->rigid.object, model_create_from_table(res_library[13], 11));
                    }
                    set_model_pos(object->rigid.object.pos.v, &shell_scene.vehicle_origin);
                    object_update_matrix(&object->rigid.object);
                    object_update_extent(&object->rigid.object);
                    audio_play_effect(player + 1, shell_session.sound_bank, 4);
                    ui.state[player] = 1;
                }
                else
                {
                    if (ui.state[player] == 1)
                    {
                        object = ui.objects[player];
                        fallback_tex.page = ((320 - (player << 8)) & 0x3FF) >> 6 | 0x110;
                        camera_set(&matrix, 512);
                        RotMatrixY(32, &object->rigid.object.matrix);
                        callback = object->rigid.object.handler;
                        if (callback != NULL)
                            object_event(callback, &object->rigid.object, 0, NULL);
                        callback = object->rigid.object.handler;
                        if (callback != NULL)
                            object_event(callback, &object->rigid.object, 0, NULL);
                        if ((object->rigid.object.flags & 0x01100000) == 0x00100000)
                        {
                            audio_play_effect(player + 1, shell_session.sound_bank, (uint32)object->rigid.mass < 5121 ? 3 : (uint32)object->rigid.mass < 8193 ? 1 : 2);
                            object->rigid.object.flags |= 0x01000000;
                        }
                        object->rigid.object.matrix.t[0] = object->rigid.object.matrix.t[2] = 0x04000000;
                        if (ui.visible[player] != NULL && ui.visible[player] != object)
                        {
                            hd_menu_preview(player * 2, NULL, &ui.layout->vehicle_preview[player], 160, -28);
                            object_destroy(&ui.visible[player]->rigid.object);
                        }
                        ui.visible[player] = object;
                        if (!hd_menu_preview(player * 2, &object->rigid.object, &ui.layout->vehicle_preview[player], 160, -28) || !hd_menu_preview(player * 2 + 1, common, &ui.layout->vehicle_preview[player], 160, -28) || !hd_menu_preview_underlay(player * 2 + 1, player * 2))
                            XASSERT(0);
                        hd_menu_preview_background(player * 2, 1, ui.layout->vehicle_background[player]);
                    }
                    for (index = 0; index < 3; ++index)
                    {
                        sint32 delta = (sint32)vehicle_tuning[ui.selected[player]].disp_stats[index] - ui.bars[player][index];
                        ui.bars[player][index] += delta < -1 ? -1 : delta > 1 ? 1 : delta;
                    }
                }
                input = input_buttons.pad[player];
                if ((input & 0xA8D00000) != 0 || (input_buttons.pad[0] & 0x00900000) != 0)
                {
                    audio_start_effect(player + 1, shell_session.sound_bank, 0);
                    if (ui.state[player] != 2 && (input & 0x08400000) != 0 && ui.selected[1 - player] == ui.selected[player] && (match_state.cheats & 32) == 0)
                    {
                        audio_start_effect(player + 1, shell_session.sound_bank, 11);
                        continue;
                    }
                    if ((input & 0x08400000) != 0)
                    {
                        if (ui.state[player] != 2)
                        {
                            audio_start_effect(player + 3, shell_session.sound_bank, shell_characters[ui.selected[player]].confirmation_sound);
                            if (ui.state[1 - player] != 2)
                                ui.waiting[player] = 1;
                            ui.state[player] = 2;
                        }
                    }
                    else
                    {
                        ui.state[player] = 0;
                        ui.selected[player] = shell_car_next_entry(ui.selected[player], input, excluded);
                    }
                }
            }
            finished = (ui.state[0] == 2 && ui.state[1] == 2) || ((input_buttons.pad[0] | input_buttons.pad[1]) & 0x00900000) != 0;
            if (!shell_pair_capture(&ui, common, ++epoch, finished))
                XASSERT(0);
            dirty = 1;
            if (finished)
                break;
        }
        if (dirty)
        {
            if (!shell_pair_ui(&ui) || (!hd_menu_active() && !hd_menu_og_frame()))
                XASSERT(0);
            dirty = 0;
        }
        fraction = xport_frame_fract(&field);
        if (!hd_menu_present(hd_clock_phase(&clock, field, fraction)))
            XASSERT(0);
        if (!finished)
            continue;
        if (!cooperative || ((input_buttons.pad[0] | input_buttons.pad[1]) & 0x08400000) == 0)
        {
            if (cooperative || ((input_buttons.pad[0] | input_buttons.pad[1]) & 0x00900000) != 0)
                audio_start_effect(1, shell_session.sound_bank, cooperative ? 0 : 8);
            if (!hd_menu_transition_source())
                XASSERT(0);
            break;
        }
        shell_select_opponents(&res.image[18], 1u << ui.selected[0] | 1u << ui.selected[1], SHELL_COOPERATIVE_OPPONENT_COUNT, shell_cooperative_opponent_rects, 4, shell_cooperative_opponents_ui, &ui);
        if (((input_buttons.pad[0] | input_buttons.pad[1]) & 0x00100000) == 0)
            break;
        for (player = 0; player < 2; ++player)
        {
            hd_menu_preview(player * 2, NULL, &ui.layout->vehicle_preview[player], 160, -28);
            hd_menu_preview(player * 2 + 1, NULL, &ui.layout->vehicle_preview[player], 160, -28);
            hd_menu_preview_background(player * 2, 0, 0);
            shell_pair_release_player(&ui, player);
        }
        camera_set(&matrix, 512);
        goto restart;
    }
    if (!cooperative)
    {
        for (index = 0; index < 6; ++index)
        {
            match_state.cars[2 + index] = (uint8)255;
        }
    }
    result = ui.selected[0] | ui.selected[1] << 8;
    hd_menu_end();
    for (player = 0; player < 2; ++player)
    {
        shell_pair_release_player(&ui, player);
        if (ui.portraits[player] != NULL)
            vram_release(ui.portraits[player], 0);
    }
    object_destroy_tree(common);
    font_destroy(ui.fonts.title);
    font_destroy(ui.fonts.footer);
    font_destroy(ui.fonts.name);
    tex_release(&ui.fonts.statistics_texture);
    tex_release(&ui.fonts.empty_texture);
    tex_release(&ui.fonts.filled_texture);
    shell_free_vehicle_models();
    video_select_buffer(video_state.ot_buffer_idx);
    shell_image_table_release(&res);
    return result;
}

uint32 shell_select_dual_cars(uint32 excluded)
{
    FUNCTION_MARKER(0x00005660, "SHELL.DLL");
    return shell_select_pair_cars(excluded, 0);
}

uint32 shell_select_cooperative_cars(uint32 excluded)
{
    FUNCTION_MARKER(0x000063E4, "SHELL.DLL");
    return shell_select_pair_cars(excluded, 1);
}

static const SHELL_LOCATION *shell_quest_location(uint32 character, uint32 stage)
{
    const CAMPAIGN_STAGE *row = campaign_stage(character, stage);
    return shell_location(row->arena);
}

static uint32 shell_map_normalize_pair(const sint16 *input, sint16 *output)
{
    sint32 x = input[0];
    sint32 y = input[1];
    uint32 root = SquareRoot0(x * x + (uint32)(y * y));
    sint32 numerator;

    numerator = input[0] * 4096;
    output[0] = (uint16)(root == 0 ? (numerator < 0 ? 1 : 0xFFFFFFFF) : (uint32)((sint64)numerator / (sint32)root));
    numerator = input[1] * 4096;
    output[1] = (uint16)(root == 0 ? (numerator < 0 ? 1 : 0xFFFFFFFF) : (uint32)((sint64)numerator / (sint32)root));
    return root;
}

static uint32 shell_quest_initial_stage(uint32 flags, uint32 count)
{
    uint32 stage = 0;
    if ((sint32)flags < (sint32)(1u << (count & 31)))
        stage = 31u - Lzc(flags);
    else
    {
        while ((sint32)stage < (sint32)(count - 1) && (flags >> (stage & 31) & 1) != 0)
        {
            ++stage;
        }
    }
    return stage;
}

static void shell_quest_routes(uint32 character)
{
    POLY_F4 polygon = {.tag = 0x05000000, .rgbc = {.rgbc = 0x28000000}};
    const CAMPAIGN_CHARACTER *table = campaign_character(character);
    uint32 index;
    for (index = 1; index < table->stage_count; ++index)
    {
        const SHELL_LOCATION *first = shell_quest_location(character, index - 1);
        const SHELL_LOCATION *last = shell_quest_location(character, index);
        sint16 pair[2] = {(uint16)(last->map_x - first->map_x), (uint16)(last->map_y - first->map_y)};
        sint32 offset_x, offset_y;
        shell_map_normalize_pair(pair, pair);
        offset_x = pair[1] / 1024;
        offset_y = pair[0] / 1024;
        polygon.p[0].x = (uint16)(first->map_x + offset_x);
        polygon.p[0].y = (uint16)(first->map_y - offset_y);
        polygon.p[1].x = (uint16)(first->map_x - offset_x);
        polygon.p[1].y = (uint16)(first->map_y + offset_y);
        polygon.p[2].x = (uint16)(last->map_x + offset_x);
        polygon.p[2].y = (uint16)(last->map_y - offset_y);
        polygon.p[3].x = (uint16)(last->map_x - offset_x);
        polygon.p[3].y = (uint16)(last->map_y + offset_y);
        polygon.rgbc.rgbc = 0x28000000 | ((sint32)campaign_progress.stage_bits[character] < (sint32)(1u << index) ? 255 : 0xFF00);
        DrawPrimNative(&polygon, sizeof(polygon));
    }
}

static sint32 shell_quest_ui(FONT *title, FONT *footer, FONT *name, FONT *description, uint32 character, uint32 stage)
{
    const SHELL_LOCATION *location = shell_quest_location(character, stage);
    uint32 flags = campaign_progress.stage_bits[character] >> stage;
    uint32 status = flags == 0 ? 0 : flags == 1 ? 1 : (flags & 1) != 0 ? 2 : 3;
    if (!hd_menu_ui_begin())
        return 0;
    shell_quest_routes(character);
    title->tint.r = 124;
    title->tint.g = 96;
    title->tint.b = 0;
    font_draw_aligned(title, shell_menu_text.quest_title, &shell_selection_layout.campaign_title, 0x444A, 0, 0);
    shell_draw_footer_font(footer, 4, shell_footer_menu);
    font_draw_aligned(name, location->name, &shell_selection_layout.campaign_description, 2, 0, 0);
    font_draw_aligned(description, location->region, &shell_selection_layout.campaign_description, 6, 0, 0);
    video_draw_solid_rect(&shell_selection_layout.campaign_status, 0);
    font_draw_aligned(name, shell_menu_text.quest_status[status], &shell_selection_layout.campaign_status, 2, 0, 0);
    return hd_menu_ui_end();
}

static sint32 shell_quest_capture(OBJECT *cursor, OBJECT *lit, OBJECT *dark, OBJECT *marker, uint64 epoch, sint32 reset)
{
    return (!hd_menu_active() || hd_menu_prepare_native()) && hd_object_capture(cursor, epoch, reset) && hd_object_capture(lit, epoch, reset) && hd_object_capture(dark, epoch, reset) && hd_object_capture(marker, epoch, reset);
}

static uint32 shell_quest_commit(uint32 character, uint32 stage)
{
    const CAMPAIGN_STAGE *rec;
    uint32 slot, idx, val;
    match_state.campaign_stage = stage;
    slot = 0;
    idx = 0;
    for (;;)
    {
        rec = campaign_stage(character, stage);
        if ((sint32)idx >= rec->spawn_count)
            break;
        val = rec->spawns[idx].kind;
        if (val != 0xFFFFFFFF)
        {
            match_state.cars[2 + slot] = (uint8)(val & 127);
            match_state.opponent_flags[slot] = (uint8)1;
            ++slot;
        }
        ++idx;
        if (slot >= 6)
            break;
    }
    while (slot < 6)
    {
        match_state.cars[2 + slot] = (uint8)255;
        ++slot;
    }
    return campaign_stage(character, stage)->arena;
}

uint32 shell_select_quest(uint32 character)
{
    RESOURCE_DATA data, image;
    RESOURCE *asset;
    uint8 *bitmap_data;
    uint32 bitmap_bytes, count, flags, index, input = 0, stage, shown, state = 0, due, step;
    uint64 epoch = 0, field;
    uint16 dimensions[2];
    FONT *title, *footer, *name, *description;
    OBJECT *cursor, *lit, *dark, *marker, *object;
    HD_CLOCK clock;
    MATRIX matrix;
    PSX_RECT background, rectangle;
    sint32 dirty = 1, reset, movement, finished = 0;
    float fraction;
    FUNCTION_MARKER(0x00003544, "SHELL.DLL");
    XASSERT(character < 12);
    if (campaign_progress.stage_bits[character] == 0)
        campaign_progress.stage_bits[character] = 1;
    flags = campaign_progress.stage_bits[character];
    count = campaign_character(character)->stage_count;
    XASSERT(count > 0 && count <= 8);
    stage = shown = shell_quest_initial_stage(flags, count);
    data.data = asset_read_file("Shell\\Locatns.BIN", &data.bytes);
    XASSERT(data.data != NULL);
    asset = res_create_bin(data);
    bitmap_data = asset_read_file("Shell\\Map.bsd", &bitmap_bytes);
    XASSERT(bitmap_data != NULL && bitmap_bytes >= 16);
    transition_stop(0);
    gpu_frame_begin();
    SetDispMask(0);
    video_setup_bitmap_disp(0);
    for (index = 0; index < asset->material_count; ++index)
    {
        image = asset->material_images[index];
        XASSERT(image.bytes >= 8);
        memcpy(&flags, image.data + 4, sizeof(flags));
        flags |= 16;
        memcpy(image.data + 4, &flags, sizeof(flags));
    }
    res_cache_materials(asset);
    title = shell_font_create(SHELL_FONT_TITLE, 1);
    footer = shell_font_create(SHELL_FONT_MENU, 1);
    name = shell_font_create(SHELL_FONT_MENU, 0);
    description = shell_font_create(SHELL_FONT_DETAIL, 0);
    gpu_frame_end();
    memcpy(dimensions, bitmap_data, sizeof(dimensions));
    background = (PSX_RECT){0, 0, dimensions[0], dimensions[1]};
    if (title == NULL || footer == NULL || name == NULL || description == NULL || !hd_menu_begin(NULL, 0) || !hd_menu_layer(0, bitmap_data + 4, bitmap_bytes - 4, &background))
        XASSERT(0);
    free(bitmap_data);
    matrix_set_identity(&matrix);
    set_model_pos(matrix.t, &shell_scene.map_camera);
    lighting_clear_color();
    lighting_set(1, shell_scene.campaign_light.v, 0xFFFFFF);
    camera_set(&matrix, 512);
    model_draw_prepare();
    lit = object_allocate(&object_base_type);
    dark = object_allocate(&object_base_type);
    for (index = 0; index < count; ++index)
    {
        const SHELL_LOCATION *location = shell_quest_location(character, index);
        object = object_create_hierarchy(asset, location->model, &object_base_type, 0);
        object->pos.x = 0;
        object->pos.y = ((sint32)index * 2 - (sint32)count + 1) * 6144;
        object->pos.z = -32768;
        object_update_matrix(object);
        object_append_child(campaign_progress.stage_bits[character] >= (1u << index) ? lit : dark, object);
    }
    object_update_matrix(lit);
    object_update_matrix(dark);
    cursor = object_create_hierarchy(asset, 10, &object_base_type, 0);
    cursor->pos.x = 0;
    cursor->pos.y = ((sint32)stage * 2 - (sint32)count + 1) * 6144;
    cursor->pos.z = -32768;
    object_update_matrix(cursor);
    object_update_extent(cursor);
    marker = object_create_hierarchy(asset, 11, &object_base_type, 0);
    memset(marker->pos.v, 0, sizeof(marker->pos.v));
    object_update_matrix(marker);
    object_update_extent(marker);
    rectangle = (PSX_RECT){shell_quest_location(character, stage)->map_x - 16, shell_quest_location(character, stage)->map_y - 16, 32, 32};
    if (!hd_menu_preview(0, cursor, &shell_selection_layout.campaign_preview, 120, 144) || !hd_menu_preview(1, lit, &shell_selection_layout.campaign_preview, 120, 144) || !hd_menu_preview_nodes(1, 128) || !hd_menu_preview(2, dark, &shell_selection_layout.campaign_preview, 120, 144) || !hd_menu_preview_nodes(2, 0) || !hd_menu_preview(3, marker, &rectangle, 16, 16) || !hd_menu_preview_layer(0, 2) || !shell_quest_ui(title, footer, name, description, character, shown) || !shell_quest_capture(cursor, lit, dark, marker, ++epoch, 1))
        XASSERT(0);
    hd_menu_preview_background(0, 1, 0);
    hd_clock_reset(&clock, xport_frame(), 1);
    SetDispMask(1);
    for (;;)
    {
        xport_poll();
        if (hd_menu_mode())
        {
            hd_clock_reset(&clock, xport_frame(), 1);
            if (!shell_quest_capture(cursor, lit, dark, marker, ++epoch, 1))
                XASSERT(0);
            dirty = 1;
        }
        due = hd_clock_due(&clock, xport_frame(), &reset);
        if (reset && !shell_quest_capture(cursor, lit, dark, marker, ++epoch, 1))
            XASSERT(0);
        for (step = 0; step < due; ++step)
        {
            hd_clock_step(&clock);
            if (state == 0)
            {
                const SHELL_LOCATION *location = shell_quest_location(character, stage);
                shown = stage;
                rectangle = (PSX_RECT){location->map_x - 16, location->map_y - 16, 32, 32};
                if (!hd_menu_preview(3, marker, &rectangle, 16, 16))
                    XASSERT(0);
                marker->rot.y = 0;
                state = 1;
            }
            if (state == 1)
            {
                sint32 target = ((sint32)stage * 2 - (sint32)count + 1) * 6144;
                movement = (target - cursor->pos.y) / 16;
                cursor->pos.y += movement;
                if (movement == 0)
                    state = 2;
                object_update_matrix(cursor);
            }
            marker->rot.y += 64;
            object_update_matrix(marker);
            if (!shell_quest_capture(cursor, lit, dark, marker, ++epoch, 0))
                XASSERT(0);
            input_poll();
            input = input_buttons.pad[0];
            dirty = 1;
            if ((input & 0x58D00000) != 0)
            {
                audio_play_effect(1, shell_session.sound_bank, (input & 0x50000000) != 0 ? 9 : 0);
                state = 0;
                if ((input & 0x40000000) != 0 && stage < count - 1)
                    ++stage;
                if ((input & 0x10000000) != 0 && stage != 0)
                    --stage;
            }
            if ((input & 0x08400000) != 0)
            {
                flags = campaign_progress.stage_bits[character];
                if (flags < (1u << stage))
                    audio_start_effect(1, shell_session.sound_bank, 11);
                else
                    finished = 1;
            }
            if ((input & 0x00900000) != 0)
                finished = 1;
            if (finished || (input & 0x58D00000) != 0)
                break;
        }
        if (dirty)
        {
            if (!shell_quest_ui(title, footer, name, description, character, shown) || (!hd_menu_active() && !hd_menu_og_frame()))
                XASSERT(0);
            dirty = 0;
        }
        fraction = xport_frame_fract(&field);
        if (!hd_menu_present(hd_clock_phase(&clock, field, fraction)))
            XASSERT(0);
        if (finished)
            break;
    }
    audio_start_effect(1, shell_session.sound_bank, (input & 0x08400000) != 0 ? 7 : 0);
    if (!hd_menu_transition_source())
        XASSERT(0);
    hd_menu_end();
    object_destroy_tree(lit);
    object_destroy_tree(dark);
    object_destroy_tree(cursor);
    object_destroy_tree(marker);
    res_destroy(asset);
    font_destroy(title);
    font_destroy(footer);
    font_destroy(name);
    font_destroy(description);
    video_select_buffer(video_state.ot_buffer_idx);
    return shell_quest_commit(character, stage);
}

/* Host rectangle closure for the original immediate TILE operation */

static uint32 shell_show_difficulty(uint32 active);
static void shell_show_scr_offset(uint32 active);
static void shell_show_audio(uint32 active);
static uint32 shell_show_pad(uint32 active, uint32 player);
static sint32 shell_show_profile(uint32 mode);
#if USE_NET
static void shell_show_nickname(void);
#endif

/* Replace only the card row with direct Save and Load actions */
static void shell_draw_options_font(FONT *font, uint32 active, uint32 sel)
{
    uint32 height, idx;
    const uint8 *text;
    PSX_RECT row, cursor;
    height = font->glyph_height + 2;
    row.x = 32;
    row.y = 128;
    row.w = 0;
    row.h = (sint16)height;
    cursor.x = 16;
    cursor.y = (sint16)(128 + sel * height);
    cursor.w = 16;
    cursor.h = (sint16)height;
    for (idx = 0; idx < SHELL_OPTION_COUNT; ++idx)
    {
        font->tint.rgbc = font->tint.rgbc & 0xFF000000 | (active != 0 ? 0x576044 : (idx == sel ? 0x808080 : 0x607C));
        text = shell_option_items[idx].label;
        font_draw_aligned(font, text, &row, 8, 0, sel);
        row.y = (sint16)(row.y + height);
    }
    if (active == 0)
    {
        font->tint.r = 128;
        font->tint.g = 128;
        font->tint.b = 128;
    }
    font_draw_aligned(font, shell_options_cursor, &cursor, 8, 0, sel);
}

typedef struct SHELL_OPTIONS_PANEL
{
    FONT *font, *title;
    SCREEN_CAPTURE *capture;
    HD_CLOCK clock;
    uint64 epoch;
    sint32 dirty, frame_open;
} SHELL_OPTIONS_PANEL;

static sint32 shell_options_panel_begin(SHELL_OPTIONS_PANEL *panel, const PSX_RECT *rectangle, sint32 center_y)
{
    SHELL_OPTIONS_RESOURCES *res = &shell_session.options_res;
    const PSX_RECT background = {0, 0, 224, 480};
    uint16 dimensions[2];
    memset(panel, 0, sizeof(*panel));
    XASSERT(res->background != NULL && res->background_bytes >= 16);
    memcpy(dimensions, res->background, sizeof(dimensions));
    XASSERT(dimensions[0] == 224 && dimensions[1] == 480);
    if (!hd_menu_begin(NULL, 0) || !hd_menu_layer(0, res->background + 4, res->background_bytes - 4, &background))
        return 0;
    if (rectangle != NULL)
    {
        panel->capture = scr_capture_create(rectangle, 184, (uint32)center_y, 0);
        if (panel->capture == NULL)
            return 0;
    }
    panel->dirty = 1;
    hd_clock_reset(&panel->clock, xport_frame(), 1);
    return 1;
}

static sint32 shell_options_panel_fonts(SHELL_OPTIONS_PANEL *panel)
{
    panel->font = shell_font_create(SHELL_FONT_MENU, 1);
    panel->title = shell_font_create(SHELL_FONT_TITLE, 1);
    if (panel->font == NULL || panel->title == NULL)
        return 0;
    panel->title->tint.r = 50;
    panel->title->tint.g = 115;
    panel->title->tint.b = 100;
    return 1;
}

static sint32 shell_options_panel_ui(SHELL_OPTIONS_PANEL *panel, uint32 selection, uint32 active, const uint8 *title)
{
    const PSX_RECT area = {224, 48, 416, 372};
    if (!hd_menu_ui_begin())
        return 0;
    shell_draw_footer_font(panel->font, 4, shell_footer_menu);
    shell_draw_options_font(panel->font, active, selection);
    video_draw_solid_rect(&area, 0);
    font_draw_aligned(panel->title, title, &shell_options_layout.title, 2, 0, 0);
    panel->dirty = 1;
    return 1;
}

static sint32 shell_options_panel_capture(SHELL_OPTIONS_PANEL *panel, OBJECT *first, OBJECT *second, sint32 reset)
{
    ++panel->epoch;
    panel->dirty = 1;
    return (!hd_menu_active() || hd_menu_prepare_native()) && hd_object_capture(first, panel->epoch, reset) && hd_object_capture(second, panel->epoch, reset);
}

static sint32 shell_options_panel_due(SHELL_OPTIONS_PANEL *panel, OBJECT *first, OBJECT *second, uint32 *due)
{
    sint32 reset;
    xport_poll();
    if (hd_menu_mode())
    {
        hd_clock_reset(&panel->clock, xport_frame(), 1);
        if (!shell_options_panel_capture(panel, first, second, 1))
            return 0;
    }
    *due = hd_clock_due(&panel->clock, xport_frame(), &reset);
    if (reset && !shell_options_panel_capture(panel, first, second, 1))
        return 0;
    gpu_frame_begin();
    panel->frame_open = 1;
    return 1;
}

static sint32 shell_options_panel_present(SHELL_OPTIONS_PANEL *panel)
{
    uint64 field;
    float fraction;
    if (panel->dirty && !hd_menu_active())
    {
        if (!hd_menu_og_frame())
            return 0;
        panel->dirty = 0;
    }
    if (panel->frame_open)
    {
        gpu_frame_end();
        panel->frame_open = 0;
    }
    fraction = xport_frame_fract(&field);
    return hd_menu_present(hd_clock_phase(&panel->clock, field, fraction));
}

static void shell_options_panel_end(SHELL_OPTIONS_PANEL *panel)
{
    if (panel->frame_open)
        gpu_frame_end();
    hd_menu_end();
    if (panel->font != NULL)
        font_destroy(panel->font);
    if (panel->title != NULL)
        font_destroy(panel->title);
    if (panel->capture != NULL)
        scr_capture_destroy(panel->capture, 0);
}

/* Save actions need one new press and never enter card or slot selection */
static void shell_profile_file_action(uint32 load)
{
    const PSX_RECT area = {224, 48, 416, 372};
    SHELL_OPTIONS_PANEL panel = {0};
    uint32 input, due, step;
    sint32 result, finish = 0;
    if (!shell_options_panel_begin(&panel, NULL, 0))
        goto failed;
    panel.font = shell_font_create(SHELL_FONT_MENU, 1);
    if (panel.font == NULL || !hd_menu_ui_begin())
        goto failed;
    shell_draw_footer_font(panel.font, 4, shell_footer_menu);
    shell_draw_options_font(panel.font, 0, load ? 8 : 1);
    video_draw_solid_rect(&area, 0);
    if (!hd_menu_ui_end())
        goto failed;
    hd_clock_reset(&panel.clock, xport_frame(), 1);
    for (;;)
    {
        if (!shell_options_panel_due(&panel, NULL, NULL, &due))
            goto failed;
        for (step = 0; step < due; ++step)
        {
            hd_clock_step(&panel.clock);
            input_poll();
            input = input_buttons.pad[0] | input_buttons.pad[1];
            if ((input & 0x00400000) != 0)
            {
                result = load != 0 ? profile_load() : profile_save();
                if (load != 0 && result > 0)
                {
                    shell_session.locked_characters = game_shell_locked_characters();
                    options_apply_video();
                }
            }
            if ((input & 0x50900000) != 0)
            {
                finish = 1;
                break;
            }
        }
        if (!shell_options_panel_present(&panel))
            goto failed;
        if (finish)
            break;
    }
    if (!hd_menu_transition_source())
        goto failed;
    goto cleanup;
failed:
    XASSERT(0);
cleanup:
    shell_options_panel_end(&panel);
}

#if USE_NET
static sint32 shell_nickname_ui(SHELL_OPTIONS_PANEL *panel, const char *text, uint32 active)
{
    const PSX_RECT field = {240, 176, 384, 40};
    const PSX_RECT hint = {240, 232, 384, 128};
    PSX_RECT caret = {240, 207, 8, 2};
    const uint8 *visible = (const uint8 *)text;
    if (!shell_options_panel_ui(panel, SHELL_OPTION_NICKNAME, active, (const uint8 *)"NICKNAME"))
        return 0;
    panel->font->tint.rgbc = panel->font->tint.rgbc & 0xFF000000 | 0x808080;
    while (*visible != 0 && font_measure(panel->font, visible) > (uint32)field.w - 8)
    {
        ++visible;
    }
    font_draw_aligned(panel->font, visible, &field, 8, 0, 0);
    if (active)
    {
        caret.x += (sint16)font_measure(panel->font, visible);
        video_draw_solid_rect(&caret, 0x808080);
    }
    font_draw_aligned(panel->font,
                      (const uint8 *)"A-Z a-z 0-9 space\n16 characters\nEmpty uses character "
                                     "name\nEnter accepts  Esc cancels\nSave stores this name",
                      &hint,
                      0,
                      0,
                      0);
    return hd_menu_ui_end();
}

static void shell_show_nickname(void)
{
    SHELL_OPTIONS_PANEL panel = {0};
    char draft[PROFILE_NICKNAME_LIMIT + 1];
    TEXT_EDIT edit = {draft, 0, sizeof(draft), 0};
    uint32 active = 0, action = 0, due, step, input;
    sint32 finish = 0;
    memcpy(draft, game_options.nickname, sizeof(draft));
    edit.length = (uint32)strlen(draft);
    if (!shell_options_panel_begin(&panel, NULL, 0) || !shell_options_panel_fonts(&panel))
        goto failed;
    for (;;)
    {
        if (!shell_options_panel_due(&panel, NULL, NULL, &due))
            goto failed;
        if (active && !action)
            action = text_edit_apply(&edit);
        for (step = 0; step < due; ++step)
        {
            hd_clock_step(&panel.clock);
            input_poll();
            input = input_buttons.pad[0] | input_buttons.pad[1];
            if (action)
                continue;
            if (active)
            {
                if (input & 0x900000)
                    action = XPORT_TEXT_CANCEL;
                else if (input & 0x8400000)
                    action = XPORT_TEXT_ACCEPT;
            }
            else if (input & 0x50900000)
            {
                finish = 1;
                break;
            }
            else if (input & 0x8400000)
            {
                active = 1;
                xport_text_capture(1);
                edit.serial = xport_text.serial;
            }
        }
        if (action)
        {
            if (action == XPORT_TEXT_ACCEPT)
                memcpy(game_options.nickname, draft, sizeof(draft));
            else
            {
                memcpy(draft, game_options.nickname, sizeof(draft));
                edit.length = (uint32)strlen(draft);
            }
            xport_text_capture(0);
            active = action = 0;
        }
        if (!shell_nickname_ui(&panel, draft, active) || !shell_options_panel_present(&panel))
            goto failed;
        // native presentation can dispatch another input batch
        if (active)
            action = text_edit_apply(&edit);
        if (finish)
            break;
    }
    if (!hd_menu_transition_source())
        goto failed;
    goto cleanup;
failed:
    XASSERT(0);
cleanup:
    xport_text_capture(0);
    shell_options_panel_end(&panel);
}
#endif

static void shell_options_packing_release(VRAM_NODE *packing[10])
{
    uint32 idx;
    for (idx = 0; idx < 10; ++idx)
    {
        if (packing[idx] != NULL)
        {
            vram_release(packing[idx], 0);
            packing[idx] = NULL;
        }
    }
}

void shell_show_options(void)
{
    RESOURCE_DATA asset, anim;
    RESOURCE *object;
    uint32 idx, offsets[20], offset;
    uint8 *colors;
    uint16 pal_color;
    TIM_IMAGE options_image;
    SHELL_OPTIONS_RESOURCES *res = &shell_session.options_res;
    VRAM_NODE *packing[10] = {0};
    uint32 sel = 0, height, input;
    sint32 result, reset = 1;
    MATRIX matrix;
    VECTOR translation;
    FUNCTION_MARKER(0x0000C1C4, "SHELL.DLL");
    asset.data = asset_read_file("Shell\\Options.BIN", &asset.bytes);
    XASSERT(asset.data != NULL);
    anim.data = asset_read_file("Shell\\Options.ANM", &anim.bytes);
    XASSERT(anim.data != NULL);
    object = res_create(asset, anim);
    shell_session.options_model = object;
    res->data = asset_read_file("Shell\\OptTable.tbl", &res->bytes);
    XASSERT((res->data != NULL) && (res->bytes >= 4u + sizeof(offsets)));
    memcpy(offsets, res->data + 4, sizeof(offsets));
    for (idx = 0; idx < 20; ++idx)
    {
        XASSERT(offsets[idx] <= res->bytes);
    }
    offset = offsets[0];
    tex_parse_data(&options_image, res->data + offset, res->bytes - offset);
    XASSERT((options_image.flags & 8) != 0);
    XASSERT((options_image.pal_rect.w <= 0) || ((uint32)options_image.pal_rect.w <= options_image.pal_bytes / 2u));
    colors = res->data + (options_image.pal_pix - res->data);
    for (idx = 0; (sint32)idx < options_image.pal_rect.w; ++idx)
    {
        memcpy(&pal_color, colors + idx * 2, sizeof(pal_color));
        pal_color = (uint16)(1057 * ((29 * (pal_color & 31) + 150 * ((uint32)pal_color >> 5 & 31) + 29 * ((uint32)pal_color >> 10 & 31)) / 256));
        memcpy(colors + idx * 2, &pal_color, sizeof(pal_color));
    }
    for (idx = 0; idx < SHELL_OPTIONS_TEXTURE_COUNT; ++idx)
    {
        offset = offsets[idx];
        tex_parse_data(&res->texs[idx], res->data + offset, res->bytes - offset);
    }
    res->background = res->data + offsets[19];
    res->background_bytes = res->bytes - offsets[19];
    for (;;)
    {
        gpu_frame_begin();
        if (reset)
        {
            shell_options_packing_release(packing);
            transition_stop(0);
            SetDispMask(0);
            video_setup_bitmap_disp(1);
            shell_clear_scr();
            lighting_clear_color();
            lighting_set(0, shell_scene.key_light.v, 0xFFFFFF);
            lighting_set(1, shell_scene.options_fill_light.v, 0x404080);
            matrix_set_identity(&matrix);
            translation.vx = shell_scene.selection_camera.vx;
            translation.vy = shell_scene.selection_camera.vy;
            translation.vz = shell_scene.selection_camera.vz;
            TransMatrix(&matrix, &translation);
            camera_set(&matrix, 512);
            model_draw_prepare();
            /* retain source material packing without storing framebuffer pixels */
            height = shell_session.fonts[SHELL_FONT_MENU].glyph_height;
            packing[0] = vram_allocate(224, height, 1, 1, 1, 1);
            // nickname reuses the menu atlas without another source packing lease
            for (idx = 0; idx < 9; ++idx)
            {
                packing[idx + 1] = vram_allocate(shell_options_layout.cursor_strip.w, height, 1, 1, 1, 1);
            }
            reset = 0;
        }
        res_clear_materials(shell_session.options_model);
        SetDispMask(1);
        gpu_frame_end();
        result = 0;
        switch (shell_option_items[sel].action)
        {
            case SHELL_OPTION_PROFILE:
                result = shell_show_profile(0);
                break;
            case SHELL_OPTION_SAVE:
                shell_profile_file_action(0);
                break;
            case SHELL_OPTION_DIFFICULTY:
                shell_show_difficulty(0);
                break;
            case SHELL_OPTION_CONTROLLER_1:
                shell_show_pad(0, 0);
                break;
            case SHELL_OPTION_CONTROLLER_2:
                shell_show_pad(0, 1);
                break;
            case SHELL_OPTION_AUDIO:
                shell_show_audio(0);
                break;
            case SHELL_OPTION_SCREEN:
                shell_show_scr_offset(0);
                break;
            case SHELL_OPTION_CREDITS:
                result = shell_show_credits();
                /* credits owns its soundtrack until the player closes */
                audio_play_music(0);
                break;
            case SHELL_OPTION_LOAD:
                shell_profile_file_action(1);
                break;
#if USE_NET
            case SHELL_OPTION_NICKNAME:
                shell_show_nickname();
                break;
#endif
            default:

                XASSERT(0);
        }
        if (result < 0)
        {
            reset = 1;
            continue;
        }
        input = input_buttons.pad[0] | input_buttons.pad[1];
        if ((input & 0x10000000) != 0 && sel > 0)
            --sel;
        if ((input & 0x40000000) != 0 && sel + 1 < SHELL_OPTION_COUNT)
            ++sel;
        if ((input & 0x900000) != 0)
            break;
    }
    shell_options_packing_release(packing);
    res_destroy(shell_session.options_model);
    free(res->data);
    tex_forget_src();
    shell_session.options_model = NULL;
    memset(res, 0, sizeof(*res));
}

static sint32 shell_difficulty_ui(SHELL_OPTIONS_PANEL *panel, FONT *font, uint32 active)
{
    if (!shell_options_panel_ui(panel, 2, active, shell_settings_text.difficulty_title))
        return 0;
    font->tint.rgbc = font->tint.rgbc & 0xFF000000 | (active != 0 ? 0x808080 : 0x404040);
    video_draw_solid_rect(&shell_options_layout.difficulty_val, 0);
    font_draw_aligned(font, shell_settings_text.difficulty[game_options.difficulty], &shell_options_layout.difficulty_val, 10, 0, 0);
    if (active != 0)
    {
        font->tint.r = 0;
        font->tint.g = 128;
        font->tint.b = 0;
        font_draw_aligned(font, pad_text_glyph_87, &shell_options_layout.difficulty_val, 8, 0, 0);
        font_draw_aligned(font, pad_text_glyph_88, &shell_options_layout.difficulty_val, 9, 0, 0);
    }
    return hd_menu_ui_end();
}

static uint32 shell_show_difficulty(uint32 active)
{
    SHELL_OPTIONS_PANEL panel = {0};
    FONT *font = NULL;
    VRAM_NODE *packing = NULL;
    OBJECT *model0 = NULL, *model1 = NULL;
    uint32 saved = game_options.difficulty, desired, angle, tick, input, val, due, step;
    sint32 ui_dirty = 0, finish = 0, ready = 0, seed;
    FUNCTION_MARKER(0x00008348, "SHELL.DLL");
    XASSERT(game_options.difficulty < 3);
    if (!shell_options_panel_begin(&panel, &shell_options_layout.difficulty_capture, 24))
        goto failed;
    /* retain the source packing lease before material placement */
    packing = vram_allocate(16, 8, 1, 1, 1, 1);
    if (packing == NULL)
        goto failed;
    model0 = object_create_hierarchy(shell_session.options_model, 0, &object_base_type, 0);
    model1 = object_create_hierarchy(shell_session.options_model, 1, &object_base_type, 8);
    if (model0 == NULL || model1 == NULL || !shell_options_panel_fonts(&panel))
        goto failed;
    font = panel.font;
    model0->model->render_flags = 64;
    set_model_pos(model0->pos.v, &shell_scene.marker_origin);
    object_update_extent(model0);
    object_update_matrix(model0);
    desired = ((uint32)(sint8)game_options.difficulty << 12) / 3;
    set_model_pos(model1->pos.v, &shell_scene.marker_origin);
    model1->rot.y = (uint16)desired;
    object_update_extent(model1);
    object_update_matrix(model1);
    if (!shell_difficulty_ui(&panel, font, active) || !shell_options_panel_capture(&panel, NULL, NULL, 1))
        goto failed;
    hd_clock_reset(&panel.clock, xport_frame(), 1);
    for (;;)
    {
        if (!shell_options_panel_due(&panel, ready ? model1 : NULL, ready ? model0 : NULL, &due))
            goto failed;
        for (step = 0; step < due; ++step)
        {
            hd_clock_step(&panel.clock);
            if (ui_dirty)
            {
                if (!shell_difficulty_ui(&panel, font, active))
                    goto failed;
                ui_dirty = 0;
            }
            angle = (uint16)model1->rot.y;
            model1->rot.y = (uint16)(angle + ((sint16)((((uint32)(sint8)game_options.difficulty << 12) / 3 - angle) << 4)) / 256);
            tick = game_clock.anim_tick;
            game_clock.anim_tick = (uint16)(tick + 1);
            object_animate_tree(model1, (sint16)tick);
            object_update_matrix(model1);
            seed = !ready;
            if (!ready)
            {
                if (!hd_menu_preview(0, model1, &shell_options_layout.difficulty_capture, 184, 24) || !hd_menu_preview(1, model0, &shell_options_layout.difficulty_capture, 184, 24))
                    goto failed;
                hd_menu_preview_background(0, 1, 0);
                if (!hd_menu_preview_surface(0, &panel.capture->saved->area) || !hd_menu_preview_surface(1, &panel.capture->saved->area))
                    goto failed;
                ready = 1;
            }
            if (!shell_options_panel_capture(&panel, model1, model0, seed))
                goto failed;
            input_poll();
            input = input_buttons.pad[0] | input_buttons.pad[1];
            if ((input & (active != 0 ? 0xA8D00000 : 0x58D00000)) == 0)
                continue;
            ui_dirty = 1;
            if (active != 0)
            {
                audio_play_effect(1, shell_session.sound_bank, ((input & 0x900000) != 0 ? 13 : ((input & 0x8400000) != 0 ? 8 : 9)));
                if ((sint32)input < 0)
                    game_options.difficulty = ((uint8)(game_options.difficulty - 1));
                if ((input & 0x20000000) != 0)
                    game_options.difficulty = ((uint8)(game_options.difficulty + 1));
                if ((input & 0x900000) != 0)
                    game_options.difficulty = ((uint8)saved);
                if ((input & 0x8500000) != 0)
                {
                    active = 0;
                }
                val = (((sint8)game_options.difficulty) + 3u) % 3;
                game_options.difficulty = ((uint8)val);
            }
            else
            {
                audio_start_effect(1, shell_session.sound_bank, (input & 0x8500000) != 0 ? 8 : 0);
                if ((input & 0x50100000) != 0)
                {
                    finish = 1;
                    break;
                }
                if ((input & 0x8400000) != 0)
                {
                    active = 1;
                }
            }
            if ((input & 0x800000) != 0)
            {
                finish = 1;
                break;
            }

            break;
        }
        if (!shell_options_panel_present(&panel))
            goto failed;
        if (finish)
            break;
    }
    if (!hd_menu_transition_source())
        goto failed;
    goto cleanup;
failed:
    XASSERT(0);
cleanup:
    shell_options_panel_end(&panel);
    if (model0 != NULL)
        object_destroy_tree(model0);
    if (model1 != NULL)
        object_destroy_tree(model1);
    if (packing != NULL)
        vram_release(packing, 0);
    return 0;
}

static sint32 shell_screen_ui(SHELL_OPTIONS_PANEL *panel, FONT *font, uint32 active)
{
    if (!shell_options_panel_ui(panel, 6, active, shell_settings_text.scr_title))
        return 0;
    if (active != 0)
    {
        font->tint.r = 128;
        font->tint.g = 128;
        font->tint.b = 128;
        font_draw_aligned(font, shell_menu_text.scr_notice, &shell_options_layout.scr_offset_notice, 2, 0, 0);
    }
    return hd_menu_ui_end();
}

static void shell_show_scr_offset(uint32 active)
{
    SHELL_OPTIONS_PANEL panel = {0};
    OBJECT *object = NULL;
    FONT *font = NULL;
    uint32 saved_x = (uint8)game_options.scr_x, saved_y = (uint8)game_options.scr_y;
    uint32 tick, input = 0, raw, due, step;
    sint32 ui_dirty = 0, finish = 0, ready = 0, seed;
    FUNCTION_MARKER(0x0000A0D4, "SHELL.DLL");
    if (!shell_options_panel_begin(&panel, &shell_options_layout.scr_offset_capture, -20))
        goto failed;
    object = object_create_hierarchy(shell_session.options_model, 5, &object_base_type, 8);
    if (object == NULL || !shell_options_panel_fonts(&panel))
        goto failed;
    font = panel.font;
    set_model_pos(object->pos.v, &shell_scene.scr_origin);
    object_update_extent(object);
    object_update_matrix(object);
    if (!shell_screen_ui(&panel, font, active) || !shell_options_panel_capture(&panel, NULL, NULL, 1))
        goto failed;
    hd_clock_reset(&panel.clock, xport_frame(), 1);
    for (;;)
    {
        if (!shell_options_panel_due(&panel, ready ? object : NULL, NULL, &due))
            goto failed;
        for (step = 0; step < due; ++step)
        {
            hd_clock_step(&panel.clock);
            if (ui_dirty)
            {
                if (!shell_screen_ui(&panel, font, active))
                    goto failed;
                ui_dirty = 0;
            }
            tick = game_clock.anim_tick;
            game_clock.anim_tick = (uint16)(tick + 1);
            object_animate_tree(object, (sint16)tick);
            object->rot.y = (uint16)(object->rot.y + 17);
            object->rot.x = (uint16)(object->rot.x + 13);
            object_update_matrix(object);
            seed = !ready;
            if (!ready)
            {
                if (!hd_menu_preview(0, object, &shell_options_layout.scr_offset_capture, 184, -20))
                    goto failed;
                hd_menu_preview_background(0, 1, 0);
                if (!hd_menu_preview_surface(0, &panel.capture->saved->area))
                    goto failed;
                ready = 1;
            }
            if (!shell_options_panel_capture(&panel, object, NULL, seed))
                goto failed;
            input_poll();
            input = input_buttons.pad[0] | input_buttons.pad[1];
            ui_dirty = 1;
            if (active != 0)
            {
                if ((input & 0xF0000000) != 0)
                    audio_play_effect(1, shell_session.sound_bank, 9);
                if ((input & 0x1000) != 0)
                {
                    raw = (uint8)game_options.scr_y;
                    if (game_options.scr_y > 0)
                        game_options.scr_y = ((uint8)(raw - 1));
                }
                if ((input & 0x4000) != 0)
                {
                    raw = (uint8)game_options.scr_y;
                    if (game_options.scr_y < 16)
                        game_options.scr_y = ((uint8)(raw + 1));
                }
                if ((input & 0x8000) != 0)
                {
                    raw = (uint8)game_options.scr_x;
                    if (game_options.scr_x >= -10)
                        game_options.scr_x = ((uint8)(raw - 1));
                }
                if ((input & 0x2000) != 0)
                {
                    raw = (uint8)game_options.scr_x;
                    if (game_options.scr_x < 16)
                        game_options.scr_x = ((uint8)(raw + 1));
                }
                if ((input & 0x900000) != 0)
                {
                    game_options.scr_x = ((uint8)saved_x);
                    game_options.scr_y = ((uint8)saved_y);
                }
                options_apply_video();
                if ((input & 0x8D00000) != 0)
                {
                    audio_start_effect(1, shell_session.sound_bank, (input & 0x900000) != 0 ? 13 : 8);
                    active = 0;
                }
            }
            else
            {
                if ((input & 0x50100000) != 0)
                {
                    finish = 1;
                    break;
                }
                if ((input & 0x8400000) != 0)
                {
                    audio_start_effect(1, shell_session.sound_bank, 8);
                    active = 1;
                }
            }
            if ((input & 0x800000) != 0)
            {
                finish = 1;
                break;
            }
        }
        if (!shell_options_panel_present(&panel))
            goto failed;
        if (finish)
            break;
    }
    audio_start_effect(1, shell_session.sound_bank, (input & 0x900000) != 0 ? 8 : 0);
    if (!hd_menu_transition_source())
        goto failed;
    goto cleanup;
failed:
    XASSERT(0);
cleanup:
    shell_options_panel_end(&panel);
    if (object != NULL)
        object_destroy_tree(object);
}

/* Typed host-text closure of the original width calculation */

/* Flags10 assign both coordinates before rendering a local formatted string */
static void draw_centered_text(FONT *font, const char *text, const PSX_RECT *rect)
{
    uint32 width, delta, adjusted;
    width = font_measure(font, (const uint8 *)text);
    delta = rect->h - font->glyph_height;
    adjusted = delta + (delta >> 31);
    font_draw(font, (const uint8 *)text, rect->x + ((rect->w - width) >> 1), rect->y + (adjusted >> 1 | adjusted & 0x80000000));
}

typedef struct SHELL_AUDIO_VIEW
{
    uint32 active, selection;
    char value[32];
} SHELL_AUDIO_VIEW;

static void shell_audio_value(SHELL_AUDIO_VIEW *view, uint32 active, uint32 selection)
{
    view->active = active;
    view->selection = selection;
    if (!active)
        return;
    if (selection < 2)
    {
        sint32 volume = (sint16)(selection == 0 ? audio_settings.music_volume : audio_settings.effects_volume);
        snprintf(view->value, sizeof(view->value), "%i", (100 * volume + 8192) / 16384);
    }
    else
        snprintf(view->value, sizeof(view->value), "%s", audio_settings.mono != 0 ? shell_settings_text.mono : shell_settings_text.stereo);
}

static sint32 shell_audio_ui(SHELL_OPTIONS_PANEL *panel, uint32 navigation_active, const SHELL_AUDIO_VIEW *view)
{
    FONT *font = panel->font;
    if (!shell_options_panel_ui(panel, 5, navigation_active, shell_settings_text.audio_title))
        return 0;
    font->tint.r = font->tint.g = font->tint.b = 128;
    video_draw_solid_rect(&shell_options_layout.audio_clear, 0);
    if (view->active)
    {
        font_draw_aligned(font, shell_settings_text.audio_label[view->selection], &shell_options_layout.audio_label, 10, 0, 0);
        draw_centered_text(font, view->value, &shell_options_layout.audio_val);
        font->tint.r = 0;
        font->tint.g = 128;
        font->tint.b = 0;
        font_draw_aligned(font, pad_text_glyph_87, &shell_options_layout.audio_label, 8, 0, 0);
        font_draw_aligned(font, pad_text_glyph_88, &shell_options_layout.audio_label, 9, 0, 0);
        font_draw_aligned(font, pad_text_glyph_89, &shell_options_layout.audio_val, 2, 0, 0);
        font_draw_aligned(font, pad_text_glyph_8a, &shell_options_layout.audio_val, 6, 0, 0);
    }
    return hd_menu_ui_end();
}

static void shell_show_audio(uint32 active)
{
    SHELL_OPTIONS_PANEL panel = {0};
    SHELL_AUDIO_VIEW view = {0};
    OBJECT *object = NULL, *child;
    uint32 sel = 0, initialized = 0, input, val, carrier, angle, due, step;
    uint32 saved_music, saved_effects, saved_mono;
    VECTOR3 pos[3];
    sint32 kind, volume, change, ready = 0, seed, waiting = 1, finish = 0;
    FUNCTION_MARKER(0x000097E0, "SHELL.DLL");
    if (!shell_options_panel_begin(&panel, &shell_options_layout.audio_capture, 128))
        goto failed;
    object = object_create_hierarchy(shell_session.options_model, 60, &object_base_type, 0);
    if (object == NULL || !shell_options_panel_fonts(&panel))
        goto failed;
    saved_music = audio_settings.music_volume;
    saved_mono = audio_settings.mono;
    saved_effects = audio_settings.effects_volume;
    for (child = object->child; child != NULL; child = child->next)
    {
        kind = child->id;
        XASSERT(kind >= 0);
        if (kind < 3)
        {
            pos[kind] = child->pos;
            initialized |= 1u << (uint32)kind;
        }
    }
    set_model_pos(object->pos.v, &shell_scene.audio_origin);
    object_update_extent(object);
    object->rot.x = 170;
    object_update_matrix(object);
    if (!shell_audio_ui(&panel, active, &view) || !shell_options_panel_capture(&panel, NULL, NULL, 1))
        goto failed;
    hd_clock_reset(&panel.clock, xport_frame(), 1);
    for (;;)
    {
        if (!shell_options_panel_due(&panel, ready ? object : NULL, NULL, &due))
            goto failed;
        for (step = 0; step < due; ++step)
        {
            hd_clock_step(&panel.clock);
            if (waiting)
            {
                waiting = 0;
                shell_audio_value(&view, active, sel);
                if (!shell_audio_ui(&panel, active, &view))
                    goto failed;
                continue;
            }
            child = object->child;
            while (child != NULL)
            {
                child->model->render_flags = 0xFFFC;
                kind = child->id;
                if (kind == 0 || kind == 1)
                {
                    XASSERT((initialized & (1u << (uint32)kind)) != 0u);
                    volume = (sint16)(kind == 0 ? audio_settings.music_volume : audio_settings.effects_volume);
                    child->pos.y = pos[kind].y + child->matrix.m[1][2] * volume / 4096;
                    child->pos.z = pos[kind].z + child->matrix.m[2][2] * volume / 4096;
                }
                else if (kind == 2)
                    child->rot.x = audio_settings.mono != 0 ? (uint16)-682 : 682;
                object_update_matrix(child);
                child = child->next;
            }
            angle = (uint16)object->rot.y;
            volume = object->rot.y;
            if (active != 0)
            {
                val = volume + (uint32)(((sint16)((0 - angle) << 4)) / 256);
            }
            else
                val = volume + 17u;
            object->rot.y = (uint16)val;
            object_update_matrix(object);

            seed = !ready;
            if (!ready)
            {
                if (!hd_menu_preview(0, object, &shell_options_layout.audio_capture, 184, 128) || !hd_menu_preview_surface(0, &panel.capture->saved->area))
                    goto failed;
                hd_menu_preview_background(0, 1, 0);
                ready = 1;
            }
            if (!shell_options_panel_capture(&panel, object, NULL, seed))
                goto failed;
            input_poll();
            input = input_buttons.pad[0] | input_buttons.pad[1];
            if ((input & 0x50000000) == 0 && !(active != 0 && sel < 2 && (input & 0x5000) != 0) && (input & 0xA8D00000) == 0)
                continue;
            if (active != 0)
            {
                if (sel < 2)
                {
                    volume = (sint16)(sel == 0 ? audio_settings.music_volume : audio_settings.effects_volume);
                    change = input >> 12 & 1;
                    if ((input & 0x4000) != 0)
                        --change;
                    volume += change * 256;
                    if (volume < 0)
                        volume = 0;
                    if (volume > 16383)
                        volume = 16383;
                    if (sel == 0)
                        audio_settings.music_volume = (uint16)volume;
                    else
                        audio_settings.effects_volume = (uint16)volume;
                    if (sel == 1)
                    {
                        val = ((sint16)audio_settings.effects_volume);
                        audio_set_voice_volume(2, (val << 16) + val, val);
                    }
                }
                else if ((input & 0x50000000) != 0)
                    audio_settings.mono = (input & 0x10000000) != 0;
                audio_set_settings(audio_settings.mono == 0, audio_settings.music_volume, audio_settings.effects_volume);
                if ((sint32)input < 0)
                    --sel;
                sel += (input & 0x20000000) != 0 ? 4 : 3;
                sel %= 3;
                if ((input & 0x8500000) != 0)
                {
                    active = 0;
                    if (!shell_audio_ui(&panel, active, &view))
                        goto failed;
                }
                if ((input & 0xA8D00000) != 0 || sel >= 2 && (input & 0x50000000) != 0)
                {
                    audio_stop_voice(2, audio_start_effect(1, shell_session.sound_bank, ((input & 0x900000) != 0 ? 13 : ((input & 0x8400000) != 0 ? 8 : 0))));
                }
            }
            else
            {
                audio_start_effect(1, shell_session.sound_bank, (input & 0x8500000) != 0 ? 8 : 0);
                if ((input & 0x50100000) != 0)
                {
                    finish = 1;
                    break;
                }
                if ((input & 0x8400000) != 0)
                {
                    active = 1;
                    if (!shell_audio_ui(&panel, active, &view))
                        goto failed;
                }
            }
            carrier = 0x80060000;
            if ((input & 0x900000) != 0)
            {
                audio_settings.mono = (uint8)saved_mono;
                audio_settings.music_volume = (uint16)saved_music;
                audio_settings.effects_volume = (uint16)saved_effects;
                carrier = audio_set_settings(saved_mono == 0, saved_music, saved_effects);
            }
            if (active != 0 && sel == 1 && (input & 0xA8400000) != 0)
                audio_start_effect(2, shell_session.sound_bank, 15);
            else if (active == 0 || sel != 1)
                audio_stop_voice(2, active == 0 ? carrier : 0x800000);
            if ((input & 0x800000) != 0)
            {
                finish = 1;
                break;
            }

            waiting = 1;
            break;
        }
        if (!shell_options_panel_present(&panel))
            goto failed;
        if (finish)
            break;
    }
    if (!hd_menu_transition_source())
        goto failed;
    goto cleanup;
failed:
    XASSERT(0);
cleanup:
    shell_options_panel_end(&panel);
    if (object != NULL)
        object_destroy_tree(object);
}

typedef struct SHELL_PAD_PREVIEW
{
    OBJECT *nodes;
    uint32 count, capacity;
} SHELL_PAD_PREVIEW;

typedef struct SHELL_PAD_VIEW
{
    uint32 type, dual, active, sel, binding, calibrating;
    uint32 range_visible, minimum, maximum, sample;
} SHELL_PAD_VIEW;

static uint32 shell_pad_preview_count(const OBJECT *object)
{
    const OBJECT *child;
    uint32 count = 1;
    for (child = object->child; child != NULL; child = child->next)
    {
        count += shell_pad_preview_count(child);
    }
    return count;
}

static OBJECT *shell_pad_preview_copy(SHELL_PAD_PREVIEW *preview, const OBJECT *source, OBJECT *back)
{
    const OBJECT *child;
    OBJECT *copy = &preview->nodes[preview->count++], **link = &copy->child;
    /* render-only values and topology borrow models until the next completed field */
    *copy = *source;
    copy->back = back;
    copy->next = copy->child = NULL;
    back = copy;
    for (child = source->child; child != NULL; child = child->next)
    {
        *link = shell_pad_preview_copy(preview, child, back);
        back = *link;
        link = &back->next;
    }
    return copy;
}

static sint32 shell_pad_preview_capture(SHELL_PAD_PREVIEW *preview, const OBJECT *object)
{
    uint32 count = shell_pad_preview_count(object);
    if (count > preview->capacity)
    {
        OBJECT *nodes = realloc(preview->nodes, (size_t)count * sizeof(*nodes));
        if (nodes == NULL)
            return 0;
        preview->nodes = nodes;
        preview->capacity = count;
    }
    preview->count = 0;
    shell_pad_preview_copy(preview, object, NULL);
    return 1;
}

static sint32 shell_pad_ui(SHELL_OPTIONS_PANEL *panel, uint32 navigation_active, uint32 player, const SHELL_PAD_VIEW *view)
{
    const PSX_RECT area = {224, 48, 416, 372}, heading = {224, 48, 416, 56};
    FONT *font = panel->font;
    const SHELL_CONTROLLER_INFO *type_entry = &shell_pads[view->type];
    const uint8 *const *options;
    const uint8 *text;
    uint32 type = view->type, dual = view->dual, active = view->active, sel = view->sel;
    uint32 calibrating = view->calibrating, control_mask = type_entry->controls & ~0x800u;
    uint32 option_count, val;
    sint32 binding = (sint32)view->binding;
    if (dual)
        control_mask |= 0x800;
    if (!hd_menu_ui_begin())
        return 0;
    shell_draw_footer_font(font, 4, shell_footer_menu);
    shell_draw_options_font(font, navigation_active, player + 3);
    video_draw_solid_rect(&area, 0);
    font_draw_aligned(panel->title, type_entry->title, &heading, 2, 0, 0);
    if (dual)
    {
        font->tint.r = 50;
        font->tint.g = 115;
        font->tint.b = 100;
        font_draw_aligned(font, pad_text_dual_shock_notice, &heading, 6, 0, 0);
    }
    video_draw_solid_rect(&shell_pad_val_clear, 0);
    if (active != 0)
    {
        option_count = sel >= 16 ? type_entry->axis_action_count : type_entry->button_count;
        XASSERT(binding >= 0 && (uint32)binding < option_count);
        font->tint.r = 128;
        font->tint.g = 128;
        font->tint.b = 128;
        if (sel == 11)
        {
            options = shell_pad_toggle;
            val = binding & 1;
        }
        else
        {
            options = (sel >= 16 ? type_entry->axes : type_entry->buttons);
            val = binding;
        }
        text = options[val];
        font_draw_aligned(font, text, &shell_options_layout.pad_val, 10, 0, 0);
        if (sel - 4 < 4)
        {
            font->tint.rgbc = font->tint.rgbc & 0xFF000000 | shell_pad_button_colors[sel - 4];
        }
        if (sel >= 16 || (control_mask & 1u << sel) != 0)
            text = shell_pad_labels[sel + (sel >= 16 && type == 3 ? 4 : 0)];
        else
            text = pad_text_none;
        font_draw_aligned(font, text, &shell_options_layout.pad_label, 10, 0, 0);
        if (sel >= 16 && dual == 0)
        {
            font->tint.r = 64;
            font->tint.g = 64;
            font->tint.b = 64;
            text = (calibrating != 0 ? pad_text_start_when_done : pad_text_calibrate);
            font_draw_aligned(font, text, &shell_options_layout.pad_val, 6, 0, 0);
        }
        font->tint.g = 128;
        font->tint.r = 0;
        font->tint.b = 0;
        if (type != 3 || sel < 16)
        {
            font_draw_aligned(font, pad_text_glyph_87, &shell_options_layout.pad_val, 8, 0, 0);
            font_draw_aligned(font, pad_text_glyph_88, &shell_options_layout.pad_val, 9, 0, 0);
        }
        font_draw_aligned(font, pad_text_glyph_89, &shell_options_layout.pad_label, 2, 0, 0);
        font_draw_aligned(font, pad_text_glyph_8a, &shell_options_layout.pad_label, 6, 0, 0);
    }

    if (view->range_visible)
    {
        PSX_RECT border = shell_pad_axis_border, clear = shell_pad_axis_clear;
        PSX_RECT range = {(sint16)(view->minimum + 64), 222, (sint16)(view->maximum - view->minimum), 16};
        sint32 x = shell_options_layout.pad_capture.x, y = shell_options_layout.pad_capture.y;
        border.x += (sint16)x;
        border.y += (sint16)y;
        clear.x += (sint16)x;
        clear.y += (sint16)y;
        range.x += (sint16)x;
        range.y += (sint16)y;
        video_draw_solid_rect(&border, 0xFFFFFF);
        video_draw_solid_rect(&clear, 0);
        video_draw_solid_rect(&range, 0x8000);
        video_draw_line(view->sample + 64 + x, 222 + y, view->sample + 64 + x, 238 + y, 0xFF00);
    }
    panel->dirty = 1;
    return hd_menu_ui_end();
}

static uint32 shell_show_pad(uint32 active, uint32 player)
{
    SHELL_OPTIONS_PANEL panel = {0};
    SHELL_PAD_PREVIEW preview = {0};
    SHELL_PAD_VIEW view = {0};
    OBJECT *indicator = NULL, *pad = NULL, *child;
    MODEL *indicator_model;
    const OBJECT_TEMPLATE *marker = NULL;
    uint32 type = 0xFFFFFFFF, detected, dual = 0, control_mask = 0;
    const SHELL_CONTROLLER_INFO *type_entry = NULL;
    const uint8 *const *options;
    const PAD_REPORT *raw;
    uint32 sel = 0, mask, map_low = 0, map_high = 0, axis_map = 0;
    uint32 val;
    uint32 input;
    sint32 y;
    sint32 z;
    uint32 flags;
    uint32 shift;
    uint32 tick;
    uint32 calibrating = 0, minimum = 0, maximum = 0, axis_idx, sample;
    uint32 angle, commit, due, step;
    sint32 refresh = 1, ready = 0, finish = 0, initial = 1, seed, indicator_reset;
    sint32 binding;
    uint64 packed;
    FUNCTION_MARKER(0x000088B4, "SHELL.DLL");
    if (!shell_options_panel_begin(&panel, &shell_options_layout.pad_capture, 128))
        goto failed;
    indicator = object_create_hierarchy(shell_session.options_model, 86, &object_base_type, 8);
    if (indicator == NULL || !shell_options_panel_fonts(&panel))
        goto failed;
    flags = indicator->flags;
    raw = &input_queue.live[player];
    indicator_model = indicator->model;
    indicator->flags = flags | 0x410;
    indicator_model->render_flags = 0xFFF8;
    for (;;)
    {
        if (refresh)
        {
            detected = input_pad_type(player);
            if (detected != type || pad_rumble[player].init_state == 2 != dual)
            {
                /* retire borrowed model references before replacing their source tree */
                if (!hd_menu_preview(0, NULL, &shell_options_layout.pad_capture, 184, 128))
                    goto failed;
                ready = 0;
                type = input_pad_type(player);
                type_entry = &shell_pads[type];
                dual = pad_rumble[player].init_state == 2;
                if (pad != NULL)
                    object_destroy_tree(pad);
                pad = object_create_hierarchy(shell_session.options_model, type_entry->model, &object_base_type, 0);
                if (pad == NULL)
                    goto failed;
                y = shell_scene.vehicle_origin.vy;
                z = shell_scene.vehicle_origin.vz;
                pad->pos.x = shell_scene.vehicle_origin.vx;
                pad->pos.y = y;
                pad->pos.z = z;
                pad->rot.x = 341;
                object_update_extent(pad);
                mask = type_entry->controls;
                val = mask & 0xFFFFF7FF;
                control_mask = val;
                if (dual != 0)
                    control_mask = val | 0x800;
                mask = control_mask;
                sel = 0;
                if (mask != 0)
                    while ((mask & 1u << sel) == 0)
                    {
                        ++sel;
                    }
                calibrating = 0;
                map_low = input_bindings.buttons[player][type].low;
                map_high = input_bindings.buttons[player][type].high;
                axis_map = input_bindings.axes[player][type];
            }
            type_entry = &shell_pads[type];
            XASSERT(sel < 16u || sel - 16u < type_entry->axis_count);
            if (sel < 16)
            {
                binding = (sint32)(((uint64)map_high << 32 | map_low) >> (sel * 4) & 15);
            }
            else
                binding = axis_map >> ((sel - 16) * 4 & 31) & 15;
            view = (SHELL_PAD_VIEW){.type = type, .dual = dual, .active = active, .sel = sel, .binding = (uint32)binding, .calibrating = calibrating};
            if (!shell_pad_ui(&panel, active, player, &view))
                goto failed;
            if (active != 0)
            {
                marker = object_find_template(pad, sel + 0x8000 & 0xFFFF);
                if (marker != NULL)
                    object_attach_template(pad, marker, indicator);
                indicator->rot.x = 0;
                indicator->rot.y = 0;
                indicator->rot.z = 0;
            }
            axis_idx = sel - 16;
            refresh = 0;
            if (initial)
            {
                hd_clock_reset(&panel.clock, xport_frame(), 1);
                initial = 0;
            }
        }
        if (!shell_options_panel_due(&panel, ready ? preview.nodes : NULL, NULL, &due))
            goto failed;
        for (step = 0; step < due; ++step)
        {
            hd_clock_step(&panel.clock);
            child = pad->child;
            while (child != NULL)
            {
                if (child != indicator && type == 3)
                {
                    if (child->id == 0)
                        child->rot.z = (uint16)((raw->axes[0] - 128u) << 4);
                    else
                    {
                        child->rot.x = (uint16)(682 * -raw->axes[(uint32)(sint32)child->id] / 256);
                    }
                }
                else if (child != indicator && type >= 4)
                {
                    if (child->id < 2)
                    {
                        child->rot.z = (uint16)(682 * (raw->axes[child->id * 2u] - 128) / 256);
                        child->rot.x = (uint16)(682 * (raw->axes[1 + child->id * 2u] - 128) / 256);
                    }
                }
                object_update_matrix(child);
                child = child->next;
            }
            if (active != 0 && marker != NULL)
            {
                angle = (uint16)pad->rot.y;
                val = angle + ((sint16)((((uint16)marker->rot.y) - angle) << 4)) / 256;
            }
            else
                val = (uint16)pad->rot.y + 17;
            pad->rot.y = (uint16)val;
            object_update_matrix(pad);
            tick = game_clock.anim_tick;
            game_clock.anim_tick = ((uint16)(tick + 1));
            object_animate_tree(indicator, ((sint16)tick));
            view.range_visible = active != 0 && calibrating != 0 && sel >= 16;
            if (view.range_visible)
            {
                view.minimum = minimum;
                view.maximum = maximum;
                view.sample = raw->axes[axis_idx];
                if (!shell_pad_ui(&panel, active, player, &view))
                    goto failed;
            }
            /* copy the completed attached tree before the source control path detaches it */
            if (!hd_menu_preview(0, pad, &shell_options_layout.pad_capture, 184, 128))
                goto failed;
            seed = !ready;
            indicator_reset = indicator->back != NULL && !indicator->hd_transform.valid;
            if (!shell_options_panel_capture(&panel, pad, NULL, seed))
                goto failed;
            /* a new marker attachment must not interpolate an older hidden morph */
            if (indicator_reset && !hd_object_capture(indicator, panel.epoch, 1))
                goto failed;
            if (!shell_pad_preview_capture(&preview, pad) || !hd_menu_preview(0, preview.nodes, &shell_options_layout.pad_capture, 184, 128))
                goto failed;
            hd_menu_preview_background(0, 0, 0);
            ready = 1;
            input_poll();
            if (active != 0 && sel >= 16 && dual == 0)
            {
                if (calibrating == 0)
                {
                    if ((input_buttons.pad[player] & 0x200000) != 0)
                    {
                        sample = raw->axes[sel - 16];
                        calibrating = 1;
                        minimum = sample;
                        maximum = sample;
                        goto control;
                    }
                }
                else
                {
                    sample = raw->axes[axis_idx];
                    val = input_buttons.pad[player];
                    input_buttons.pad[player] = 0;
                    if (sample < minimum)
                        minimum = sample;
                    if (maximum < sample)
                        maximum = sample;
                    if ((val & 0x08000000) != 0)
                    {
                        input_calibrate_axis(input_axis_curve[player][sel - 16], minimum, (type == 3 && sel >= 17 ? (minimum + maximum) / 2 : sample), maximum);
                        calibrating = 0;
                        goto control;
                    }
                }
            }
            if (input_pad_type(player) == type && (pad_rumble[player].init_state == 2) == dual && ((input_buttons.pad[0] | input_buttons.pad[1]) & 0x50900000) == 0 && (input_buttons.pad[player] & 0xA8400000) == 0)
                continue;
        control:
            refresh = 1;
            if (indicator->back != NULL)
                object_detach(indicator);
            input = input_buttons.pad[0] | input_buttons.pad[1];
            audio_start_effect(1, shell_session.sound_bank, ((input & 0x900000) != 0 ? 13 : ((input & 0x8500000) != 0 ? 8 : 0)));
            if (active != 0)
            {
                if (type != 3 || sel < 16)
                {
                    if ((sint32)input_buttons.pad[player] < 0)
                    {
                        binding -= 1u;
                        if (binding < 0)
                        {
                            do
                            {
                                options = (sel >= 16 ? type_entry->axes : type_entry->buttons);
                                binding += 1u;
                            } while (options[binding + 1u] != 0);
                        }
                    }
                    if ((input_buttons.pad[player] & 0x20000000) != 0)
                    {
                        options = (sel >= 16 ? type_entry->axes : type_entry->buttons);
                        binding += 1u;
                        if (options[(uint32)binding] == 0)
                            binding = 0;
                    }
                    if (sel < 16)
                    {
                        shift = sel * 4;
                        packed = (uint64)map_high << 32 | map_low;
                        packed = packed & ~((uint64)15 << shift) | (uint64)(sint64)binding << shift;
                        map_low = (uint32)packed;
                        map_high = (uint32)(packed >> 32);
                    }
                    else
                    {
                        shift = (sel - 16) * 4 & 31;
                        axis_map = (uint16)(axis_map & ~(15u << shift) | (uint32)binding << shift);
                    }
                }
                val = input_buttons.pad[player];
                do
                {
                    if ((val & 0x10000000) != 0)
                        --sel;
                    if ((val & 0x40000000) != 0)
                        ++sel;
                    mask = control_mask;
                    sel &= 31;
                } while (mask != 0 && (mask & 1u << sel) == 0 && (val & 0x50000000) != 0);
                commit = 0;
                if ((input_buttons.pad[player] & 0x8400000) != 0)
                {
                    input_bindings.buttons[player][type].low = map_low;
                    input_bindings.buttons[player][type].high = map_high;
                    input_bindings.axes[player][type] = (uint16)axis_map;
                    commit = (input_buttons.pad[player] & 0x8400000) != 0;
                }
                if (commit == 0)
                {
                    commit = ((input_buttons.pad[0] | input_buttons.pad[1]) & 0x100000) != 0;
                }
                if (commit != 0)
                {
                    type = 0xFFFFFFFF;
                    active = 0;
                    if (!shell_pad_ui(&panel, active, player, &view))
                        goto failed;
                }
            }
            else
            {
                input = input_buttons.pad[0] | input_buttons.pad[1];
                if ((input & 0x50100000) != 0)
                {
                    finish = 1;
                    break;
                }
                if ((input & 0x8400000) != 0)
                {
                    active = 1;
                    if (!shell_pad_ui(&panel, active, player, &view))
                        goto failed;
                }
            }
            if (((input_buttons.pad[0] | input_buttons.pad[1]) & 0x800000) != 0)
            {
                finish = 1;
                break;
            }
            break;
        }
        if (!shell_options_panel_present(&panel))
            goto failed;
        if (finish)
            break;
    }
    if (!hd_menu_transition_source())
        goto failed;
    goto cleanup;
failed:
    XASSERT(0);
cleanup:
    shell_options_panel_end(&panel);
    free(preview.nodes);
    if (indicator != NULL && indicator->back != NULL)
        object_detach(indicator);
    if (pad != NULL)
        object_destroy_tree(pad);
    if (indicator != NULL)
        object_destroy_tree(indicator);
    return 0;
}

static void shell_profile_set_blend(SPRITE_PACKET *packet, uint32 flags)
{
    FUNCTION_MARKER(0x80018C14, "SLUS_005.10");
    packet->spr.rgbc.code = (uint8)(flags & 3 ^ 0x65);
    packet->page.code[0] = packet->page.code[0] & 0xFFFFFF9F | flags & 0x60;
}

static void draw_corner(uint32 x0, uint32 y0, uint32 x1, uint32 y1)
{
    PSX_RECT rect;
    uint32 val;
    FUNCTION_MARKER(0x00007584, "SHELL.DLL");
    const sint32 x0_signed = x0;
    const sint32 x1_signed = x1;
    if (x0_signed < x1_signed)
    {
        val = x1 - x0 + 1;
        rect.x = (sint16)x0;
    }
    else
    {
        val = x0 - x1 + 1;
        rect.x = (sint16)x1;
    }
    rect.w = (sint16)val;
    rect.y = (sint16)y0;
    const sint32 y0_signed = y0;
    const sint32 y1_signed = y1;
    if (y1_signed < y0_signed)
        rect.y = (sint16)(y0 - 1);
    rect.h = 2;
    video_draw_solid_rect(&rect, 0xC0F9);
    if (y0_signed < y1_signed)
    {
        val = y1 - y0 + 1;
        rect.y = (sint16)y0;
    }
    else
    {
        val = y0 - y1 + 1;
        rect.y = (sint16)y1;
    }
    rect.h = (sint16)val;
    rect.x = (sint16)x1;
    if (x0_signed < x1_signed)
        rect.x = (sint16)(x1 - 1);
    rect.w = 2;
    video_draw_solid_rect(&rect, 0xC0F9);
}

static void shell_draw_crossed_rect(const PSX_RECT *rect)
{
    uint32 x, y;
    FUNCTION_MARKER(0x00007668, "SHELL.DLL");
    x = rect->x;
    y = rect->y;
    draw_corner(x, y, x + rect->w, y + rect->h);
    x = rect->x;
    y = rect->y;
    draw_corner(x + rect->w, y + rect->h, x, y);
}

/* Preserve caller-visible GTE state around the shared SDK service */

typedef struct SHELL_PROFILE_PANEL
{
    SHELL_OPTIONS_PANEL panel;
    FONT *caption;
    SPRITE_PACKET icons[15], frames[4];
    TEXTURE texs[15], frame_texs[4];
    uint32 locks, progress[13];
} SHELL_PROFILE_PANEL;

static sint32 shell_profile_ui(SHELL_PROFILE_PANEL *profile, uint32 mode, sint32 sel, uint32 cursor, const uint8 password[14])
{
    SHELL_OPTIONS_PANEL *panel = &profile->panel;
    SPRITE_PACKET *icons = profile->icons, *frames = profile->frames;
    TEXTURE *texs = profile->texs;
    FONT *font = panel->font, *caption_font = profile->caption;
    uint32 idx, val, x, y, locks, progress, badge, mask;
    const DVECTOR *pos;
    char letter[2];
    PSX_RECT rect;
    const PSX_RECT area = {224, 48, 416, 372};
    if (!hd_menu_ui_begin())
        return 0;
    shell_draw_footer_font(font, mode == 2 ? 3 : 4, mode == 2 ? shell_footer_passcode : mode == 1 ? shell_footer_profile : shell_footer_menu);
    shell_draw_options_font(font, mode != 0, 0);
    video_draw_solid_rect(&area, 0);
    font_draw_aligned(panel->title, shell_menu_text.profile_title, &shell_options_layout.title, 2, 0, 0);
    draw_corner(312, 104, 345, 116);
    draw_corner(312, 189, 345, 177);
    draw_corner(551, 104, 518, 116);
    draw_corner(551, 189, 518, 177);
    draw_corner(312, 244, 345, 256);
    draw_corner(312, 329, 345, 317);
    draw_corner(551, 244, 518, 256);
    draw_corner(551, 329, 518, 317);
    shell_draw_crossed_rect(&shell_profile_layout.crossed[0]);
    shell_draw_crossed_rect(&shell_profile_layout.crossed[1]);
    video_draw_solid_rect(&shell_profile_layout.accent[0], 0xC0F9);
    video_draw_solid_rect(&shell_profile_layout.accent[1], 0xC0F9);
    video_draw_solid_rect(&shell_profile_layout.accent[2], 0xC0F9);
    video_draw_solid_rect(&shell_profile_layout.accent[3], 0xC0F9);
    if ((profile->locks & 0x1000) == 0)
    {
        video_draw_solid_rect(&shell_profile_layout.accent[4], 0xC0F9);
        video_draw_solid_rect(&shell_profile_layout.accent[5], 0xC0F9);
    }
    for (idx = 0; idx < 13; ++idx)
    {
        progress = idx < 12 ? profile->progress[idx] : 0;
        badge = progress == 3 ? 3 : 2;
        x = (uint16)shell_profile_layout.icon[idx].vx;
        locks = profile->locks;
        frames[badge].spr.p[0].xy.x = (sint16)x;
        y = (uint16)shell_profile_layout.icon[idx].vy;
        frames[badge].spr.p[0].xy.y = (sint16)y;
        if ((locks & 1u << idx) == 0)
        {
            val = texs[(idx == 12 || (sint32)progress >= 2 ? 1 : 0)].clut;
            icons[idx].spr.p[0].attr = (uint16)val;
            DrawPrimNative(&icons[idx], sizeof(icons[idx]));
        }
        if (idx != 12 || (profile->locks & 0x1000) == 0)
            DrawPrimNative(&frames[badge], sizeof(frames[badge]));
    }
    if ((profile->locks & 0x2000) == 0)
    {
        val = texs[1].clut;
        icons[13].spr.p[0].attr = (uint16)val;
        DrawPrimNative(&icons[13], sizeof(icons[13]));
    }
    if ((profile->locks & 0x4000) == 0)
    {
        val = texs[1].clut;
        icons[13].spr.p[0].attr = (uint16)val;
        DrawPrimNative(&icons[14], sizeof(icons[14]));
    }
    if (mode == 2)
    {
        rect.y = 360;
        rect.w = 20;
        rect.h = 64;
        for (idx = 0; idx < 14; ++idx)
        {
            val = password[idx];
            letter[0] = val < 26 ? (char)(val + 65) : '_';
            letter[1] = 0;
            rect.x = (sint16)(236 + idx * 28);
            font->tint.rgbc = font->tint.rgbc & 0xFF000000 | (idx == cursor ? 0x808080 : 0x404040);
            draw_centered_text(font, letter, &rect);
        }
        rect.x = (sint16)(236 + cursor * 28);
        font->tint.r = 0;
        font->tint.g = 128;
        font->tint.b = 0;
        font_draw_aligned(font, pad_text_glyph_89, &rect, 2, 0, 0);
        font_draw_aligned(font, pad_text_glyph_8a, &rect, 6, 0, 0);
    }
    else if (mode == 1)
    {
        badge = sel < 13 ? 1 : 0;
        pos = &shell_profile_layout.icon[(uint32)sel];
        x = (uint16)pos->vx - 12;
        rect.x = (sint16)x;
        frames[badge].spr.p[0].xy.x = (sint16)x;
        y = (uint16)pos->vy - 12;
        rect.y = (sint16)y;
        val = (uint16)frames[badge].spr.w;
        frames[badge].spr.p[0].xy.y = (sint16)y;
        rect.w = (sint16)val;
        rect.h = frames[badge].spr.h;
        DrawPrimNative(&frames[badge], sizeof(frames[badge]));
        font->tint.r = 128;
        font->tint.g = 128;
        font->tint.b = 128;
        mask = 1u << (sel & 31u);
        if ((shell_session.locked_characters & mask) != 0)
            font_draw_aligned(font, shell_menu_text.quest_status[0], &shell_options_layout.password_entry, 2, 0, 0);
        else if (sel < SHELL_CHARACTER_COUNT)
            font_draw_aligned(font, shell_characters[(uint32)sel].name, &shell_options_layout.password_entry, 2, 0, 0);
        else
        {
            font_draw_aligned(font, shell_location(14u - sel)->name, &shell_options_layout.password_entry, 2, 0, 0);
        }
        if ((shell_session.locked_characters & mask) == 0)
        {
            val = sel < 12 ? campaign_character_progress(sel) : 0;
            font_draw_aligned(caption_font, shell_profile_status[val], &shell_options_layout.password_entry, 6, 0, 0);
        }
    }

    panel->dirty = 1;
    return hd_menu_ui_end();
}

static sint32 shell_show_profile(uint32 mode)
{
    SHELL_PROFILE_PANEL profile = {0};
    SHELL_OPTIONS_PANEL *panel = &profile.panel;
    SPRITE_PACKET *icons = profile.icons, *frames = profile.frames;
    TEXTURE *texs = profile.texs, *frame_texs = profile.frame_texs;
    const SHELL_OPTIONS_RESOURCES *res = &shell_session.options_res;
    uint32 idx, val, input, x, y, due, step;
    uint32 attempts = 0, repeat = 0, cursor = 0;
    const char *movie;
    sint32 sel = 0, next, code, result = 0, finish = 0, movie_kind = 0;
    uint8 password[14] = {0};
    FUNCTION_MARKER(0x000076C0, "SHELL.DLL");
    if (!shell_options_panel_begin(panel, NULL, 0))
        goto failed;
    for (idx = 0; idx < 15; ++idx)
    {
        x = shell_profile_layout.icon[idx].vx;
        y = shell_profile_layout.icon[idx].vy;
        spr_load_image(&icons[idx], &res->texs[idx], &texs[idx], x + 4, y + 4);
        if (idx >= 2)
        {
            vram_release_clut(texs[idx].clut);
            texs[idx].clut = 0;
        }
    }
    spr_load_image(&frames[0], &res->texs[15], &frame_texs[0], 0, 0);
    shell_profile_set_blend(&frames[0], 34);
    spr_load_image(&frames[1], &res->texs[16], &frame_texs[1], 0, 0);
    shell_profile_set_blend(&frames[1], 34);
    spr_load_image(&frames[3], &res->texs[17], &frame_texs[3], 0, 0);
    spr_load_image(&frames[2], &res->texs[18], &frame_texs[2], 0, 0);

    profile.locks = shell_session.locked_characters;
    for (idx = 0; idx < 13; ++idx)
    {
        profile.progress[idx] = idx < 12 ? campaign_character_progress(idx) : 0;
    }
    if (!shell_options_panel_fonts(panel))
        goto failed;
    profile.caption = shell_font_create(SHELL_FONT_DETAIL, 1);
    if (profile.caption == NULL || !shell_profile_ui(&profile, mode, sel, cursor, password))
        goto failed;
    hd_clock_reset(&panel->clock, xport_frame(), 1);
    for (;;)
    {
        if (!shell_options_panel_due(panel, NULL, NULL, &due))
            goto failed;
        for (step = 0; step < due; ++step)
        {
            hd_clock_step(&panel->clock);
            input_poll();
            input = input_buttons.pad[0] | input_buttons.pad[1];
            if (mode == 2)
            {
                val = input & 0xF000;
                if (val != 0)
                {
                    if (repeat != 0)
                    {
                        --repeat;
                        if (repeat == 0)
                        {
                            input |= val << 16;
                            repeat = 9;
                            goto control;
                        }
                    }
                }
                else
                    repeat = 0;
                if ((input & 0xF8500000) != 0)
                {
                    repeat = 30;
                    goto control;
                }
            }
            else if (mode == 1)
            {
                if ((input & 0x8700000) != 0)
                    goto control;
                if ((input & 0xF0000000) != 0)
                {
                    val = math_lzc(input >> 1);
                    next = shell_profile_layout.navigation[val - 1][(uint32)sel];
                    if (next >= 0)
                    {
                        if (next == 12 && (shell_session.locked_characters & 0x1000) != 0)
                            sel = 27u - sel;
                        else
                            sel = next;
                        goto control;
                    }
                }
            }
            else if ((input & 0x58500000) != 0)
                goto control;
            if ((input & 0x800000) != 0)
                goto control;
            continue;
        control:
            audio_start_effect(1, shell_session.sound_bank, (input & 0x8D00000) != 0 ? 8 : 0);
            if (mode == 2)
            {
                if ((input & 0x8400000) != 0)
                {
                    code = shell_find_cheat(password);
                    if (code >= 0)
                    {
                        match_state.cheats |= 1u << (code & 31u);
                        if (code == 1)
                            match_state.gravity = 5760;
                        val = game_shell_locked_characters();
                        shell_session.locked_characters = val;
                        audio_start_effect(1, shell_session.sound_bank, 16);
                        finish = 1;
                        break;
                    }
                    if (campaign_decode_password(password) != 0)
                    {
                        val = game_shell_locked_characters();
                        shell_session.locked_characters = val;
                        finish = 1;
                        break;
                    }
                    --attempts;
                    audio_start_effect(1, shell_session.sound_bank, 11);
                    if (attempts == 0)
                    {
                        for (idx = 14; idx != 0; --idx)
                        {
                            password[idx - 1] = 26;
                        }
                        attempts = 3;
                    }
                }
                if ((sint32)input < 0)
                    cursor = (cursor + 13) % 14;
                if ((input & 0x20000000) != 0)
                    cursor = (cursor + 1) % 14;
                if ((input & 0x10000000) != 0)
                    password[cursor] = (uint8)((password[cursor] + 26) % 27);
                if ((input & 0x40000000) != 0)
                    password[cursor] = (uint8)((password[cursor] + 1) % 27);
                if ((input & 0x100000) != 0)
                {
                    mode = 1;
                }
                goto updated;
            }
            if (mode == 1)
            {
                if ((input & 0x8400000) != 0)
                {
                    if ((match_state.cheats & 0x10) != 0)
                    {
                        movie_kind = 2;
                        result = -1;
                        finish = 1;
                        break;
                    }
                    if (sel < 12 && (sint32)campaign_character_progress(sel) >= 2)
                    {
                        movie_kind = 1;
                        result = -1;
                        finish = 1;
                        break;
                    }
                    audio_start_effect(1, shell_session.sound_bank, 11);
                }
                if ((input & 0x200000) != 0)
                {
                    mode = 2;
                    attempts = 3;
                    for (idx = 14; idx != 0; --idx)
                    {
                        password[idx - 1] = 26;
                    }
                }
                if ((input & 0x100000) != 0)
                {
                    mode = 0;
                }
                if ((input & 0x800000) != 0)
                {
                    finish = 1;
                    break;
                }
                goto updated;
            }
            if ((input & 0x50900000) != 0)
            {
                finish = 1;
                break;
            }
            if ((input & 0x8400000) != 0)
            {
                mode = 1;
            }
        updated:
            if (!shell_profile_ui(&profile, mode, sel, cursor, password))
                goto failed;
            break;
        }
        if (!shell_options_panel_present(panel))
            goto failed;
        if (finish)
            break;
    }
    if (!hd_menu_transition_source())
        goto failed;
    goto cleanup;
failed:
    XASSERT(0);
cleanup:
    shell_options_panel_end(panel);
    if (profile.caption != NULL)
        font_destroy(profile.caption);
    for (idx = 0; idx < 15; ++idx)
    {
        tex_release(&texs[idx]);
    }
    for (idx = 0; idx < 4; ++idx)
    {
        tex_release(&frame_texs[idx]);
    }
    if (movie_kind == 1)
    {
        movie = shell_characters[(uint32)sel].movie;
        game_movie_play(movie, 1, 0x8400000);
    }
    else if (movie_kind == 2)
    {
        for (idx = 0; idx < 12; ++idx)
        {
            movie = shell_characters[shell_ending_order[idx]].movie;
            game_movie_play(movie, 1, 0x840);
            if (((input_buttons.pad[0] | input_buttons.pad[1]) & 0x08000000) != 0)
                break;
        }
    }
    return result;
}

static sint32 shell_location_masks(void)
{
    POLY_G4 masks[2] = {0};
    DR_TPAGE page = {.tag = 0x01000000, .code = {0xE1000640}};
    uint32 index;
    for (index = 0; index < 2; ++index)
    {
        POLY_G4 *packet = &masks[index];
        packet->tag = 0x08000000;
        packet->p[0].rgbc.code = 0x3A;
        packet->p[0].rgbc.r = packet->p[0].rgbc.g = packet->p[0].rgbc.b = 255;
        packet->p[1].rgbc.r = packet->p[1].rgbc.g = packet->p[1].rgbc.b = 255;
        packet->p[1].xy.x = packet->p[3].xy.x = 240;
        packet->p[0].xy.y = packet->p[1].xy.y = index == 0 ? 320 : 0;
        packet->p[2].xy.y = packet->p[3].xy.y = index == 0 ? 288 : 32;
    }
    if (!hd_menu_overlay_begin(3))
        return 0;
    DrawPrimNative(&page, sizeof(page));
    DrawPrimNative(&masks[1], sizeof(masks[1]));
    DrawPrimNative(&masks[0], sizeof(masks[0]));
    return hd_menu_overlay_end(3);
}

static sint32 shell_location_ui(FONT *title, FONT *footer, FONT *details, const SHELL_LOCATION *location, uint32 excluded)
{
    if (!hd_menu_ui_begin())
        return 0;
    title->tint.r = 124;
    title->tint.g = 96;
    title->tint.b = 0;
#if USE_NET
    if (!online_ui_location())
#endif
    {
        font_draw_aligned(title, shell_menu_text.location_title, &shell_selection_layout.map_title, 0x444A, excluded, 0);
        shell_draw_footer_font(footer, 3, shell_footer_map);
    }
    details->tint.r = 0;
    details->tint.g = 128;
    details->tint.b = 0;
#if USE_NET
    if (online_ui_location())
    {
        font_draw_aligned(details, pad_text_glyph_87, &shell_selection_layout.map_preview, 8, 0, 0);
        font_draw_aligned(details, pad_text_glyph_88, &shell_selection_layout.map_preview, 9, 0, 0);
    }
    else
#endif
    {
        font_draw_aligned(details, pad_text_glyph_89, &shell_selection_layout.map_preview, 2, 0, 0);
        font_draw_aligned(details, pad_text_glyph_8a, &shell_selection_layout.map_preview, 6, 0, 0);
    }
    details->tint.r = details->tint.g = details->tint.b = 128;
    font_draw_aligned(details, location->name, &shell_selection_layout.map_details, 2, 0, 0);
    font_draw_aligned(details, location->region, &shell_selection_layout.map_details, 6, 0, 0);
#if USE_NET
    if (online_ui_location())
        online_ui_location_draw(details, (const char *)location->name);
#endif
    return hd_menu_ui_end();
}

static void shell_location_move(uint32 *selection, uint32 count, uint32 input, OBJECT *group)
{
    if ((input & 0x40000000) != 0)
    {
        if (++*selection == count)
        {
            *selection = 0;
            group->pos.y += count * 12288;
        }
    }
    if ((input & 0x10000000) != 0)
    {
        --*selection;
        if ((sint32)*selection < 0)
        {
            *selection = count - 1;
            group->pos.y -= count * 12288;
        }
    }
}

uint32 shell_select_location(uint32 excluded)
{
    RESOURCE_DATA data, image;
    RESOURCE *asset;
    uint8 *bitmap_data;
    uint32 bitmap_bytes, flags, index, input = 0, due, tick;
    uint32 count = 0, locations[10], sel = 0, shown = 0, state = 0;
    uint64 epoch = 0, field;
    FONT *font, *heading, *footer;
    OBJECT *group, *globe, *marker, *object, *visible_globe, *visible_marker;
    HD_CLOCK clock;
    MATRIX matrix;
    PSX_RECT cursor, background;
    uint16 dimensions[2];
    sint32 item, pos = -36864, delta, reset, dirty;
    float fraction;
    FUNCTION_MARKER(0x00002BDC, "SHELL.DLL");
    data.data = asset_read_file("Shell\\Locatns.BIN", &data.bytes);
    XASSERT(data.data != NULL);
    asset = res_create_bin(data);
    bitmap_data = asset_read_file("Shell\\Map.bsd", &bitmap_bytes);
    XASSERT(bitmap_data != NULL && bitmap_bytes >= 16);
    for (index = 0; index < 10; ++index)
    {
        if (index >= 2 || (excluded & 1u << (14 - index)) == 0)
            locations[count++] = index;
    }
#if USE_NET
    if (online_ui_location() && match_state.arena < count)
        sel = match_state.arena;
#endif
    transition_stop(0);
    gpu_frame_begin();
    SetDispMask(0);
    video_setup_bitmap_disp(1);
    for (index = 0; index < asset->material_count; ++index)
    {
        image = asset->material_images[index];
        XASSERT(image.bytes >= 8);
        memcpy(&flags, image.data + 4, sizeof(flags));
        flags |= 16;
        memcpy(image.data + 4, &flags, sizeof(flags));
    }
    res_cache_materials(asset);
    heading = shell_font_create(SHELL_FONT_TITLE, 1);
    footer = shell_font_create(SHELL_FONT_MENU, 1);
    font = shell_font_create(SHELL_FONT_MENU, 1);
    gpu_frame_end();
    memcpy(dimensions, bitmap_data, sizeof(dimensions));
    background = (PSX_RECT){0, 0, dimensions[0], dimensions[1]};
    if (heading == NULL || footer == NULL || font == NULL || !hd_menu_begin(NULL, 0) || !hd_menu_layer(0, bitmap_data + 4, bitmap_bytes - 4, &background))
        XASSERT(0);
    free(bitmap_data);
    matrix_set_identity(&matrix);
    set_model_pos(matrix.t, &shell_scene.map_camera);
    lighting_clear_color();
    lighting_set(1, shell_scene.key_light.v, 0xFFFFFF);
    camera_set(&matrix, 512);
    model_draw_prepare();
    group = object_allocate(&object_base_type);
    for (item = -3; item < (sint32)count + 3; ++item)
    {
        index = locations[(item + count) % count];
        object = object_create_hierarchy(asset, shell_location(index)->model, &object_base_type, 0);
        object->pos.x = 0;
        object->pos.y = pos;
        object->pos.z = -32768;
        object_update_matrix(object);
        object_append_child(group, object);
        pos += 12288;
    }
    object_update_extent(group);
    object_update_matrix(group);
    globe = object_create_hierarchy(asset, 10, &object_base_type, 0);
    set_model_pos(globe->pos.v, &shell_scene.map_globe_origin);
    object_update_matrix(globe);
    object_update_extent(globe);
    marker = object_create_hierarchy(asset, 11, &object_base_type, 0);
    memset(marker->pos.v, 0, sizeof(marker->pos.v));
    object_update_matrix(marker);
    object_update_extent(marker);
    visible_globe = globe;
    visible_marker = marker;
#if USE_NET
    if (online_ui_location())
        visible_globe = visible_marker = NULL;
#endif
    cursor = (PSX_RECT){shell_location(locations[0])->map_x - 16, shell_location(locations[0])->map_y - 16, 32, 32};
    if (!hd_menu_preview(0, NULL, &shell_selection_layout.map_globe, 120, 160) || !hd_menu_preview(1, visible_globe, &shell_selection_layout.map_globe, 120, 160) || !hd_menu_preview(2, group, &shell_selection_layout.map_globe, 120, 160) || !hd_menu_preview(3, NULL, &shell_selection_layout.map_globe, 120, 160) || !hd_menu_preview(4, visible_marker, &cursor, 16, 16) || !hd_menu_preview_layer(1, 2) || !shell_location_masks())
        XASSERT(0);
    hd_menu_preview_background(0, 1, 0);
    if ((hd_menu_active() && !hd_menu_prepare_native()) || !hd_object_capture(globe, ++epoch, 1) || !hd_object_capture(group, epoch, 1) || !hd_object_capture(marker, epoch, 1))
        XASSERT(0);
    SetDispMask(1);
    dirty = 1;
    hd_clock_reset(&clock, xport_frame(), 1);
    for (;;)
    {
        xport_poll();
#if USE_NET
        online_ui_poll();
#endif
        if (hd_menu_mode())
        {
            hd_clock_reset(&clock, xport_frame(), 1);
            if ((hd_menu_active() && !hd_menu_prepare_native()) || !hd_object_capture(globe, ++epoch, 1) || !hd_object_capture(group, epoch, 1) || !hd_object_capture(marker, epoch, 1))
                XASSERT(0);
            dirty = 1;
        }
        due = hd_clock_due(&clock, xport_frame(), &reset);
        if (reset && (!hd_object_capture(globe, ++epoch, 1) || !hd_object_capture(group, epoch, 1) || !hd_object_capture(marker, epoch, 1)))
            XASSERT(0);
        for (tick = 0; tick < due; ++tick)
        {
            hd_clock_step(&clock);
            if (state == 0)
            {
                const SHELL_LOCATION *location = shell_location(locations[sel]);
                shown = sel;
                cursor = (PSX_RECT){location->map_x - 16, location->map_y - 16, 32, 32};
                if (!hd_menu_preview(4, visible_marker, &cursor, 16, 16))
                    XASSERT(0);
                marker->rot.y = 0;
                state = 1;
            }
            if (state == 1)
            {
                delta = (-(sint32)sel * 12288 - group->pos.y) / 16;
                group->pos.y += delta;
                if (delta == 0)
                    state = 2;
                object_update_matrix(group);
                model_draw_prepare();
            }
            marker->rot.y += 64;
            object_update_matrix(marker);
            if (!shell_location_ui(heading, footer, font, shell_location(locations[shown]), excluded) || (hd_menu_active() && !hd_menu_prepare_native()) || !hd_object_capture(globe, ++epoch, 0) || !hd_object_capture(group, epoch, 0) || !hd_object_capture(marker, epoch, 0))
                XASSERT(0);
            input_poll();
            input = input_buttons.pad[0] | input_buttons.pad[1];
#if USE_NET
            if (online_ui_location())
                input = online_ui_location_input(input);
#endif
            if ((input & 0x58500000) != 0)
            {
                audio_play_effect(1, shell_session.sound_bank, (input & 0x50000000) != 0 ? 9 : 0);
                state = 0;
                shell_location_move(&sel, count, input, group);
            }
            dirty = 1;
            if ((input & 0x08500000) != 0)
                break;
        }
        if (dirty)
        {
            if (!shell_location_ui(heading, footer, font, shell_location(locations[shown]), excluded) || (!hd_menu_active() && !hd_menu_og_frame()))
                XASSERT(0);
            dirty = 0;
        }
        fraction = xport_frame_fract(&field);
        if (!hd_menu_present(hd_clock_phase(&clock, field, fraction)))
            XASSERT(0);
#if USE_NET
        online_ui_poll();
#endif
        if ((input & 0x08500000) != 0)
            break;
    }
    audio_start_effect(1, shell_session.sound_bank, (input & 0x08400000) != 0 ? 7 : 0);
    if (!hd_menu_transition_source())
        XASSERT(0);
    hd_menu_end();
    object_destroy_tree(group);
    object_destroy_tree(globe);
    object_destroy_tree(marker);
    res_destroy(asset);
    font_destroy(font);
    font_destroy(heading);
    font_destroy(footer);
    video_select_buffer(video_state.ot_buffer_idx);
    return locations[sel];
}

void shell_draw_image_rect(const SHELL_IMAGE_SOURCE *asset, uint32 x, uint32 y, const PSX_RECT *dst, uint32 flags)
{
    FUNCTION_MARKER(0x0000DC5C, "SHELL.DLL");
    bitmap_draw_img(asset->data, asset->bytes, x, y, dst, flags);
}

typedef struct SHELL_CREDITS_PREVIEW
{
    uint8 *rgb;
    XportFmvFrame held;
    uint32 incoming, pending;
    sint32 active, have_frame, have_input;
} SHELL_CREDITS_PREVIEW;

static sint32 shell_credits_open(SHELL_CREDITS_PREVIEW *preview)
{
    preview->incoming = preview->pending = 0;
    preview->have_frame = preview->have_input = 0;
    preview->active = xport_fmv_open("DATA/VIDEO/CREDITS.STR") > 0;
    return preview->active;
}

static sint32 shell_credits_ui(SHELL_OPTIONS_PANEL *panel)
{
    if (!hd_menu_ui_begin())
        return 0;
    shell_draw_footer_font(panel->font, 4, shell_footer_menu);
    shell_draw_options_font(panel->font, 0, 7);
    font_draw_aligned(panel->title, shell_menu_text.credits_title, &shell_options_layout.title, 2, 1, 0);
    panel->dirty = 1;
    return hd_menu_ui_end();
}

sint32 shell_show_credits(void)
{
    enum
    {
        RGB_BYTES = 320 * 240 * 3
    };

    const PSX_RECT rectangle = {272, 96, 320, 240};
    SHELL_OPTIONS_PANEL panel = {0};
    SHELL_CREDITS_PREVIEW preview = {0};
    XportFmvFrame frame;
    uint32 input = 0, due, step;
    sint32 result, finish = 0;
    FUNCTION_MARKER(0x0000BFA4, "SHELL.DLL");
    if (!shell_options_panel_begin(&panel, NULL, 0) || !shell_options_panel_fonts(&panel) || !shell_credits_ui(&panel))
        goto failed;
    preview.rgb = malloc(2 * RGB_BYTES);
    if (preview.rgb == NULL || !shell_credits_open(&preview))
        goto failed;
    hd_clock_reset(&panel.clock, xport_frame(), 1);
    for (;;)
    {
        if (!shell_options_panel_due(&panel, NULL, NULL, &due))
            goto failed;
        for (step = 0; step < due; ++step)
        {
            hd_clock_step(&panel.clock);
            result = xport_fmv_next(preview.rgb + preview.incoming * RGB_BYTES, RGB_BYTES, &frame);
            if (result == 0)
            {
#if defined(AP_WEB)
                // web video buffering must not prevent menu navigation
                input_poll();
                input = input_buttons.pad[0] | input_buttons.pad[1];
                if (input & 0x58D00000)
                {
                    finish = 1;
                    break;
                }
#endif
                continue;
            }
            if (result == 1 && frame.width == 320 && frame.height == 240 && (!preview.have_frame || frame.number >= preview.held.number))
            {
                if (preview.have_frame)
                {
                    /* expose only a frame whose source lookahead has been validated */
                    if (!hd_menu_video(1, preview.rgb + preview.pending * RGB_BYTES, RGB_BYTES, &rectangle))
                        goto failed;
                    panel.dirty = 1;
                    input_poll();
                    input = input_buttons.pad[0] | input_buttons.pad[1];
                    preview.have_input = 1;
                    if ((input & 0xFFFF0000) != 0)
                        goto restart;
                }
                preview.held = frame;
                preview.pending = preview.incoming;
                preview.incoming = 1 - preview.incoming;
                preview.have_frame = 1;
                continue;
            }
            if (result < 0)
                goto failed;
        restart:
            xport_fmv_close();
            preview.active = 0;
            if (!preview.have_input)
            {
                input_poll();
                input = input_buttons.pad[0] | input_buttons.pad[1];
            }
            if ((input & 0x58D00000) != 0)
            {
                finish = 1;
                break;
            }
            if (!shell_credits_open(&preview))
                goto failed;
        }
        if (!shell_options_panel_present(&panel))
            goto failed;
        if (finish)
            break;
    }
    audio_start_effect(1, shell_session.sound_bank, 0);
    if (!hd_menu_transition_source())
        goto failed;
    goto cleanup;
failed:
    XASSERT(0 && "Credits preview failed");
    input = 0;
cleanup:
    if (preview.active)
        xport_fmv_close();
    shell_options_panel_end(&panel);
    free(preview.rgb);
    if ((input & 0x08400000) == 0)
        return 0;
    game_movie_play("Video\\Credits.str", 1, 0x08400000);
    audio_start_effect(1, shell_session.sound_bank, 0);
    return -1;
}

CAMPAIGN_PROGRESS campaign_progress;

typedef struct CAMPAIGN_STAGE_BIN
{
    uint8 arena;
    uint8 loading_variant;
    sint16 objective_id_min;
    sint16 objective_id_max;
    uint16 spawn_count;
    uint32 spawns_offset;
    uint32 briefing_offset;
} CAMPAIGN_STAGE_BIN;

static struct
{
    uint8 *data;
    uint32 bytes;
    uint32 character_count;
    CAMPAIGN_CHARACTER *characters;
} campaign_quest;

CAMPAIGN_SPAWN campaign_pending_spawn;
CAMPAIGN_TARGET_RANGE campaign_target_range;

static const void *campaign_span(uint32 offset, uint32 count, uint32 stride, uint32 alignment)
{
    XASSERT(((offset <= campaign_quest.bytes) && (count <= (campaign_quest.bytes - offset) / stride)) && ((offset & alignment - 1) == 0));
    return campaign_quest.data + offset;
}

static const uint8 *campaign_briefing(uint32 offset)
{
    const uint8 *text = campaign_span(offset, 0, 1, 1);
    uint32 cursor = offset, character, extra;
    while (cursor < campaign_quest.bytes)
    {
        character = campaign_quest.data[cursor++];
        if (character == 0)
            return text;
        extra = character < 32 ? font_control_skip[character] : 0;
        if (extra > campaign_quest.bytes - cursor)
            break;
        cursor += extra;
    }
    XASSERT(0 && "Unterminated campaign briefing");
    return NULL;
}

void campaign_release(void)
{
    uint32 character;
    FUNCTION_MARKER(0x80012980, "SLUS_005.10");
    for (character = 0; character < campaign_quest.character_count; ++character)
    {
        free(campaign_quest.characters[character].stages);
    }
    free(campaign_quest.characters);
    free(campaign_quest.data);
    memset(&campaign_quest, 0, sizeof(campaign_quest));
}

void campaign_load(void)
{
    const uint32 *header;
    const CAMPAIGN_STAGE_BIN *recs;
    CAMPAIGN_CHARACTER *character;
    CAMPAIGN_STAGE *stage;
    uint32 i, j;
    FUNCTION_MARKER(0x800128D4, "SLUS_005.10");
    campaign_release();
    campaign_quest.data = asset_read_file("Quest.bin", &campaign_quest.bytes);
    XASSERT((campaign_quest.data != NULL) && (campaign_quest.bytes >= 4));
    header = (const uint32 *)campaign_quest.data;
    campaign_quest.character_count = header[0];
    campaign_span(4, campaign_quest.character_count, 8, 4);
    XASSERT(campaign_quest.character_count <= sizeof(campaign_progress.stage_bits));
    campaign_quest.characters = calloc(campaign_quest.character_count, sizeof(*campaign_quest.characters));
    XASSERT((campaign_quest.character_count == 0) || (campaign_quest.characters != NULL));
    for (i = 0; i < campaign_quest.character_count; ++i)
    {
        character = &campaign_quest.characters[i];
        character->stage_count = header[1 + i * 2];
        recs = campaign_span(header[2 + i * 2], character->stage_count, sizeof(*recs), 4);
        character->stages = calloc(character->stage_count, sizeof(*character->stages));
        XASSERT((character->stage_count == 0) || (character->stages != NULL));
        for (j = 0; j < character->stage_count; ++j)
        {
            stage = &character->stages[j];
            stage->arena = recs[j].arena;
            stage->loading_variant = recs[j].loading_variant;
            stage->objective_id_min = recs[j].objective_id_min;
            stage->objective_id_max = recs[j].objective_id_max;
            stage->spawn_count = recs[j].spawn_count;
            stage->spawns = campaign_span(recs[j].spawns_offset, stage->spawn_count, sizeof(*stage->spawns), 2);
            stage->briefing = campaign_briefing(recs[j].briefing_offset);
        }
    }
}

const CAMPAIGN_CHARACTER *campaign_character(uint32 character)
{
    XASSERT(character < campaign_quest.character_count);
    return &campaign_quest.characters[character];
}

const CAMPAIGN_STAGE *campaign_stage(uint32 character, uint32 stage)
{
    const CAMPAIGN_CHARACTER *route = campaign_character(character);
    XASSERT(stage < route->stage_count);
    return &route->stages[stage];
}

static uint8 *campaign_encode_password(uint8 *rec)
{
    uint64 packed = 0, remaining;
    uint32 idx, sum = 0, checksum, rng_hi, rng_lo;
    FUNCTION_MARKER(0x000014D0, "SHELL.DLL");
    for (idx = 0; idx < 12; ++idx)
    {
        packed = packed << 5 | campaign_progress.stage_bits[idx];
    }
    remaining = packed;
    for (idx = 0; idx < 13; ++idx)
    {
        sum += (uint32)(remaining % 26);
        remaining /= 26;
    }
    checksum = sum % 26;
    random_seed(0x31415926);
    for (idx = 0; idx < checksum; ++idx)
    {
        random_next();
    }
    rng_hi = random_next_word() >> 3;
    rng_lo = random_next_word();
    packed ^= (uint64)rng_hi << 32 | rng_lo;
    rec[0] = (uint8)checksum;
    for (idx = 1; idx < 14; ++idx)
    {
        rec[idx] = (uint8)(packed % 26);
        packed /= 26;
    }
    return rec;
}

void campaign_prepare_results(void)
{
    uint32 prev, character, flags, stage, changed, val;
    FUNCTION_MARKER(0x0000C690, "SHELL.DLL");
    prev = game_shell_locked_characters();
    character = ((sint8)match_state.cars[0]);
    flags = campaign_progress.stage_bits[character];
    stage = ((sint8)match_state.campaign_stage);
    val = 31 - math_lzc(flags);
    if (stage == val)
    {
        stage = ((sint8)match_state.campaign_stage);
        val = flags & ~(1u << (stage & 31)) | 2u << (stage & 31);
        campaign_progress.stage_bits[character] = (uint8)val;
    }
    campaign_encode_password(campaign_progress.password[0]);
    val = campaign_progress.stage_bits[character] | 1u << ((uint32)((sint8)match_state.campaign_stage) & 31);
    campaign_progress.stage_bits[character] = (uint8)val;
    campaign_encode_password(campaign_progress.password[1]);
    changed = prev ^ game_shell_locked_characters();
    val = 31 - math_lzc(changed);
    match_result.unlocked_car = val;
    campaign_progress.stage_bits[character] = (uint8)flags;
}

uint32 campaign_decode_password(const uint8 *password)
{
    uint64 packed = 0, working;
    uint32 checksum, rng_hi, rng_lo, sum = 0;
    uint8 progress[12];
    sint32 idx;
    FUNCTION_MARKER(0x00001704, "SHELL.DLL");
    for (idx = 13; idx > 0; --idx)
    {
        if (password[idx] >= 26)
            return 0;
        packed = packed * 26 + password[idx];
    }
    checksum = password[0];
    random_seed(0x31415926);
    while (checksum != 0)
    {
        random_next();
        --checksum;
    }
    rng_hi = random_next_word();
    rng_lo = random_next_word();
    packed ^= (uint64)(rng_hi >> 3) << 32 | rng_lo;
    working = packed;
    for (idx = 0; idx < 13; ++idx)
    {
        // Original wrappers select remainder and quotient from unsigned division
        sum += (uint32)(working % 26);
        working /= 26;
    }
    if (sum % 26 != password[0])
        return 0;
    for (idx = 11; idx >= 0; --idx)
    {
        progress[idx] = packed & 31;
        if (progress[idx] == 0)
            return 0;
        packed >>= 5;
    }
    memcpy(campaign_progress.stage_bits, progress, sizeof(progress));
    return 1;
}

static sint32 campaign_count_target(OBJECT_NODE *node, void *context)
{
    OBJECT *object = node->object;
    uint32 *counts = context;
    FUNCTION_MARKER(0x80022044, "SLUS_005.10");
    if (object->kind != 0 || object->id < campaign_target_range.min || campaign_target_range.max < object->id)
        return 0;
    counts[0] += 1;
    if (object_find_effect_template(object) == 0)
    {
        counts[1] += 1;
    }
    return 0;
}

uint32 campaign_target_threshold_met(void)
{
    uint32 counts[2];
    FUNCTION_MARKER(0x800220D4, "SLUS_005.10");
    memset(counts, 0, sizeof(counts));
    object_tree_visit(object_tree, campaign_count_target, counts);
    return (sint32)(counts[1] << 1) >= (sint32)counts[0];
}

uint32 campaign_character_progress(uint32 character)
{
    uint32 progress, shift, result;
    FUNCTION_MARKER(0x00001294, "SHELL.DLL");
    progress = campaign_progress.stage_bits[character];
    shift = campaign_character(character)->stage_count & 31;
    result = progress >= 2;
    result += (sint32)progress >= (sint32)(1u << shift);
    result += progress == (2u << shift) - 1;
    return result;
}
