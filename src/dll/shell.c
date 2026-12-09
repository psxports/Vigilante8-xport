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
#include "object.h"
#include "psx_gpu.h"
#include "skiresrt.h"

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
const SHELL_OPTION_ITEM shell_option_items[9] = {
    {option_text_game_status, SHELL_OPTION_PROFILE     },
    {option_text_save,        SHELL_OPTION_SAVE        },
    {option_text_difficulty,  SHELL_OPTION_DIFFICULTY  },
    {option_text_pad_1,       SHELL_OPTION_CONTROLLER_1},
    {option_text_pad_2,       SHELL_OPTION_CONTROLLER_2},
    {option_text_audio,       SHELL_OPTION_AUDIO       },
    {option_text_scr,         SHELL_OPTION_SCREEN      },
    {option_text_credits,     SHELL_OPTION_CREDITS     },
    {option_text_load,        SHELL_OPTION_LOAD        },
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
    {{menu_text_main_0, SHELL_MENU_SINGLE_PAGE}, {menu_text_main_1, SHELL_MENU_MULTI_PAGE}, {menu_text_main_2, SHELL_MENU_OPTIONS}, {menu_text_main_3, SHELL_MENU_QUEST}, {menu_text_main_4, SHELL_MENU_ARCADE}, {menu_text_main_5, SHELL_MENU_VERSUS}, {menu_text_main_6, SHELL_MENU_COOPERATIVE}},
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
    uint32 i;
    FUNCTION_MARKER(0x80015FB4, "SLUS_005.10");
    video_setup_bitmap_draw();
    SetDrawMode1(&packet, 1, 1, 0x40);
    DrawPrimNative(&packet, 8);
    i = 0;
    do
    {
        VSync(0);
        video_draw_blended_rect(NULL, 0x101010);
        DrawSync(2);
        i += 16;
    } while (i < 256);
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
            idx = 0;
            if (((input_buttons.pad[0] | input_buttons.pad[1]) & 0x08400000) == 0)
            {
                do
                {
                    ++idx;
                    input_poll();
                    VSync(0);
                    if (idx >= 120)
                        break;
                } while (((input_buttons.pad[0] | input_buttons.pad[1]) & 0x08400000) == 0);
            }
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

    if ((sint8)game_flow.phase == 4 && (sint8)match_state.mode == 0)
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
    match_restore_settings(&match_saved_settings);
    selection = shell_select_mode();
    transition_start(1);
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

static void shell_intro_clear(void)
{
    video_draw_solid_rect(&shell_scr_rect, 0);
}

static sint32 shell_intro_compose(void *context, const uint8 *rgb, uint32 width, uint32 height, uint32 number)
{
    uint32 *pix = context;
    uint32 i, pixel, channel, component, val;
    PSX_RECT rect = {96, 112, 448, 160};
    if (width != 448 || height != 160)
        return 0;
    for (i = 0; i < 71680; i += 2)
    {
        val = 0;
        for (pixel = 0; pixel < 2; ++pixel)
        {
            for (channel = 0; channel < 3; ++channel)
            {
                component = (rgb[(i + pixel) * 3 + channel] + 4) >> 3;
                if (component > 31)
                    component = 31;
                val |= component << (pixel * 16 + channel * 5);
            }
        }
        pix[i / 2] = val;
    }
    if (LoadImagePSX(&rect, pix) < 0)
        return 0;
    input_poll();
    SetDispMask(1);
    return 1;
}

static void shell_intro_movie(const char *path)
{
    char src[260];
    uint32 *pix;
    XportFmvPresentation presentation = {0};
    XportFmvPlayback playback = {0};
    if (!movie_data_path(path, src, sizeof(src)))
    {
        return;
    }
    pix = malloc(143360);
    if (pix == NULL)
    {
        return;
    }
    presentation.controllers = 3;
    presentation.skip_buttons = PADRdown | PADstart;
    presentation.context = pix;
    presentation.compose = shell_intro_compose;
    playback.presentation = &presentation;
    playback.preserve_vsync = 1;
    playback.preserve_volume = 1;
    if (!(xport_fmv_play_configured(src, 90, 0, &playback) < 0))
        SetDispMask(1);
    free(pix);
}

void shell_show_logo(void)
{
    FONT *object;
    const uint8 *text;
    static const PSX_RECT quote_area = {0, 320, 640, 160};
    FUNCTION_MARKER(0x0000238C, "SHELL.DLL");
    SetDispMask(0);
    video_setup_bitmap_disp(0);
    object = font_load_file("Shell\\Slogan.fnt", 0);
    shell_intro_clear();
    text = shell_quotes[((random_next() * 11) >> 15)];
    /* Flags2 overwrite both coordinate carriers before their first use */
    font_draw_aligned(object, text, &quote_area, 2, 0, 0);
    shell_intro_movie("Video\\Luxoflux.str");
    font_destroy(object);
}

uint32 shell_show_start_prompt(void)
{
    uint32 bitmap_bytes = 0;
    uint8 *bitmap_data;
    VRAM_NODE *saved_rect;
    uint32 cycle;
    FONT *object;
    uint32 frames;
    FUNCTION_MARKER(0x000024BC, "SHELL.DLL");
    bitmap_data = asset_read_file("Shell\\Legal.bs", &bitmap_bytes);
    XASSERT(bitmap_data != NULL);
    SetDispMask(0);
    video_setup_bitmap_disp(0);
    bitmap_draw(bitmap_data, bitmap_bytes, &shell_scr_rect, &shell_scr_rect, 0);
    SetDispMask(1);
    free(bitmap_data);
    saved_rect = vram_save_rect(&shell_prompt_rect);
    for (cycle = 0; cycle < 30; ++cycle)
    {
        object = shell_font_create(SHELL_FONT_TITLE, 1);
        object->tint.r = 0x7C;
        object->tint.g = 0x60;
        object->tint.b = 0;
        /* Flags4446 assign both coordinate carriers before use */
        font_draw_aligned(object, (const uint8 *)"PRESS START", &shell_prompt_rect, 0x4446, cycle, 0x80060000);
        font_destroy(object);
        for (frames = 0; frames < 45; ++frames)
        {
            VSync(0);
            input_poll();

            if (((input_buttons.pad[0] | input_buttons.pad[1]) & 0x08000000) != 0)
                return 1;
        }
        vram_blit(saved_rect, shell_prompt_rect.x, shell_prompt_rect.y);
        for (frames = 0; frames < 15; ++frames)
        {
            VSync(0);
            input_poll();

            if (((input_buttons.pad[0] | input_buttons.pad[1]) & 0x08000000) != 0)
                return 1;
        }
    }
    return 0;
}

uint32 shell_draw_footer(uint32 count, const uint8 *const *text)
{
    FUNCTION_MARKER(0x00001A30, "SHELL.DLL");
    FONT *font;
    uint32 idx = 0, odd = 1, divisor, x;
    PSX_RECT rect;
    font = shell_font_create(SHELL_FONT_MENU, 1);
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
    return font_destroy(font);
}

sint32 shell_select_mode(void)
{
    SCREEN_CAPTURE *spr;

    uint32 center;
    VRAM_NODE *line0;
    VRAM_NODE *line1;
    FONT *font;
    OBJECT *object;
    sint32 last = -1;
    sint32 cur = 0;
    sint32 minimum = 0;
    sint32 maximum = 2;
    sint32 idx;
    uint32 input;
    uint32 result;
    SHELL_MENU_ACTION action;
    sint32 network_mode;
    MATRIX matrix;
    PSX_RECT rect = {90, 296, 320, 124}, cursor = {26, 0, 64, 64};
    FUNCTION_MARKER(0x0000266C, "SHELL.DLL");
    center = 442 - ((uint32)shell_session.fonts[SHELL_FONT_MENU].glyph_height >> 1);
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
    bitmap_draw(shell_session.background, shell_session.background_bytes, &shell_scr_rect, &shell_scr_rect, 0);
    line0 = vram_save_region(0, center, 640, shell_session.fonts[SHELL_FONT_MENU].glyph_height);
    line1 = vram_save_rect(&rect);
    /* the shell session starts this track once before its menu loop */
    /* (void)audio_play_music(0); */
    font = shell_font_create(SHELL_FONT_TITLE, 1);
    object = object_create_hierarchy(shell_session.cursor_model, 0, &object_base_type, 0);
    memset(object->pos.v, 0, sizeof(object->pos.v));
    object_update_matrix(object);
    object_update_extent(object);
    for (;;)
    {
        video_setup_bitmap_draw();
        VSync(0);
        if (last != minimum)
        {
            vram_blit(line0, 0, center);
            last = minimum;
            if (minimum != 0)
                shell_draw_footer((sint8)match_state.mode < 0 ? 3 : 4, shell_footer_main);
            else
                shell_draw_footer((sint8)match_state.mode < 0 ? 2 : 3, shell_footer_main_root);
            vram_blit(line1, 90, 296);
        }
        rect.y = 296;
        rect.h = font->line_height + 2;
        for (idx = minimum; idx <= maximum; ++idx)
        {
            if (idx == cur)
            {
                font->tint.r = 128;
                font->tint.g = 128;
                font->tint.b = 128;
            }
            else
            {
                font->tint.r = 124;
                font->tint.g = 96;
                font->tint.b = 0;
            }
            font_draw_aligned(font, shell_menu_text.main[idx].label, &rect, 0x4440, cur, minimum);
            rect.y += rect.h;
        }
        SetDispMask(1);
        cursor.y = 280 + (font->line_height + 2) * (cur - minimum);
        spr = scr_capture_create(&cursor, 32, 32, 0xFFFFFFFF);
        for (;;)
        {
            video_swap_buffer();
            object->rot.y += 64;
            object_update_matrix(object);
            scr_capture_draw(spr, 0);
            render_object(object);
            DrawOTag(video_state.ordering + 4095);
            VSync(0);
            DrawSync(0);
            scr_capture_restore(spr);
            random_next();
            input_poll();
            input = input_buttons.pad[0] | input_buttons.pad[1];
            if ((input & 0x00200000) != 0)
            {
                network_mode = (sint8)match_state.mode;
                if (network_mode >= 0)
                {
                    scr_capture_destroy(spr, network_mode);
                    cur = -1;
                    result = audio_start_effect(1, shell_session.sound_bank, 8);
                    goto cleanup;
                }
            }
            if ((input & 0x58500000) != 0)
                break;
        }
        scr_capture_draw(spr, 0);
        result = scr_capture_restore(spr);
        scr_capture_destroy(spr, DrawSync(0));
        audio_start_effect(1, shell_session.sound_bank, (input & 0x08400000) != 0 ? 8 : 0);
        if ((input & 0x10000000) != 0 && minimum < cur)
            --cur;
        if ((input & 0x40000000) != 0 && cur < maximum)
            ++cur;
        if (minimum != 0 && (input & 0x00100000) != 0)
        {
            cur = 0;
            minimum = 0;
            maximum = 2;
        }
        if ((input & 0x08400000) == 0 || cur >= 7)
            continue;
        action = shell_menu_text.main[cur].action;
        if (action == SHELL_MENU_SINGLE_PAGE)
        {
            minimum = 3;
            cur = 3;
            maximum = 4;
            continue;
        }
        if (action == SHELL_MENU_MULTI_PAGE)
        {
            minimum = 5;
            cur = 5;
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
        {
            XASSERT(0);
        }
        break;
    }
cleanup:
    object_destroy_tree(object);
    res_clear_materials(shell_session.cursor_model);
    vram_release(line1, font_destroy(font));
    return cur;
}

static void shell_draw_opponents(const SHELL_IMAGE_SOURCE *res, uint32 excluded, uint32 count, const PSX_RECT *rects);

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

uint32 shell_select_car(uint32 excluded, uint32 confirm)
{
    SCREEN_CAPTURE *heading;
    SHELL_IMAGE_TABLE res;
    uint32 entry = 0;
    FONT *font;
    VEHICLE *vehicle;
    OBJECT *model;
    MODEL *ground;
    const OBJECT_HANDLER *callback;
    FONT *overlay;
    uint32 input, idx, val, result;
    const SHELL_CHARACTER_INFO *info;
    SPRITE_PACKET packet_a, packet_b;
    TEXTURE tex_a, tex_b;
    sint32 bars[3] = {0, 0, 0};
    MATRIX matrix;
    FUNCTION_MARKER(0x00004D24, "SHELL.DLL");
    shell_image_table_load(&res, "Shell\\CharSel1.tbl", 20);
    shell_load_vehicle_models();
    transition_stop(0);
    SetDispMask(0);
    video_setup_bitmap_disp(0);
    video_draw_solid_rect(&shell_scr_rect, 0);
    shell_image_spr(&packet_a, &res.image[13], &tex_a, 374, 100);
    DrawPrimNative(&packet_a, sizeof(packet_a));
    tex_release(&tex_a);
    shell_image_spr(&packet_a, &res.image[14], &tex_a, 0, 0);
    shell_image_spr(&packet_b, &res.image[15], &tex_b, entry, 0);
    fallback_tex.page = 256;
restart:
    video_setup_bitmap_draw();
    font = shell_font_create(SHELL_FONT_TITLE, 1);
    font->tint.r = 124;
    font->tint.g = 96;
    font->tint.b = 0;
    video_draw_solid_rect(&shell_selection_layout.character_title, 0);
    font_draw_aligned(font, shell_menu_text.player_title, &shell_selection_layout.character_title, 10, 0, 0);
    font_destroy(font);
    shell_draw_footer(4, shell_footer_characters);
    lighting_clear_color();
    lighting_set(0, shell_scene.key_light.v, 0xFFFFFF);
    matrix_set_identity(&matrix);
    matrix.t[0] = shell_scene.selection_camera.vx;
    matrix.t[1] = shell_scene.selection_camera.vy;
    matrix.t[2] = shell_scene.selection_camera.vz;
    camera_set(&matrix, 512);
    model_draw_prepare();
select_entry:
    res_clear_materials(res_library[13]);
    heading = scr_capture_create(&shell_selection_layout.character_preview, 184, 0xFFFFFFEC, 0);
    scr_capture_draw(heading, 0);
    idx = entry == 12 ? 72 : ((sint32)entry < 6 ? 68 : 64);
    bitmap_draw(res.image[idx / 4].data, res.image[idx / 4].bytes, &heading->saved->area, &heading->saved->area, 0);
    shell_draw_footer(4, shell_footer_characters);
    info = &shell_characters[entry];
    {
        uint32 item = info->badge_idx;
        if (item != 255)
        {
            VRAM_NODE *dst = heading->saved;
            uint32 dx = info->badge_x, dy = info->badge_y;
            const SHELL_IMAGE_SOURCE *badge_image = &res.image[item];
            uint32 rect_x = ((sint16)(uint16)dst->area.x);
            uint32 rect_y = ((sint16)(uint16)dst->area.y);
            bitmap_draw_img(badge_image->data, badge_image->bytes, rect_x + dx, rect_y + dy, NULL, 0);
        }
    }
    DrawSync(0);
    VSync(0);
    scr_capture_destroy(heading, scr_capture_restore(heading));
    heading = scr_capture_create(&shell_selection_layout.character_confirm_preview, 184, 0xFFFFFFEC, 0);
    overlay = shell_font_create(SHELL_FONT_MENU, 1);
    video_setup_bitmap_draw();
    video_draw_solid_rect(&shell_selection_layout.character_name, 0);
    overlay->tint.r = 128;
    overlay->tint.g = 128;
    overlay->tint.b = 128;
    font_draw_aligned(overlay, info->vehicle_name, &shell_selection_layout.character_name, 2, 0, 0);
    font_draw_aligned(overlay, info->name, &shell_selection_layout.character_status, 2, 0, 0);
    overlay->tint.r = 124;
    overlay->tint.g = 99;
    overlay->tint.b = 22;
    font_draw_aligned(overlay, pad_text_glyph_87, &shell_selection_layout.character_name, 0, 0, 0);
    font_draw_aligned(overlay, pad_text_glyph_88, &shell_selection_layout.character_name, 1, 0, 0);
    vehicle = vehicle_create_from_variant(entry & 65535);
    if ((sint32)entry < 12)
    {
        vehicle->rigid.object.flags |= 8;
        ground = model_create_from_table(res_library[13], 11);
        object_create_ground_model(&vehicle->rigid.object, ground);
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
frame:
    video_swap_buffer();
    RotMatrixY(16, &vehicle->rigid.object.matrix);
    callback = vehicle->rigid.object.handler;
    if (callback != NULL)
        object_event(callback, &vehicle->rigid.object, 0, NULL);
    if ((vehicle->rigid.object.flags & 0x01100000) == 0x00100000)
    {
        audio_play_effect(1, shell_session.sound_bank, ((uint32)vehicle->rigid.mass <= 5120 ? 3 : ((uint32)vehicle->rigid.mass <= 8192 ? 1 : 2)));
        vehicle->rigid.object.flags |= 0x01000000;
    }
    vehicle->rigid.object.matrix.t[2] = 0x04000000;
    vehicle->rigid.object.matrix.t[0] = 0x04000000;
    video_setup_bitmap_draw();
    for (idx = 0; idx < VEHICLE_DISP_STAT_COUNT; ++idx)
    {
        sint32 delta = (vehicle_tuning[entry].disp_stats[idx] << 1) - (uint32)bars[idx];
        sint32 next = bars[idx] + (uint32)(delta < -1 ? -1 : (delta > 1 ? 1 : delta));
        uint32 half = next / 2;
        bars[idx] = next;
        shell_draw_stat_bar(408, 106 + 28 * idx, 98, half * 5, &packet_a, &packet_b);
    }
    scr_capture_draw(heading, 0);
    render_object(&vehicle->rigid.object);
    render_object(model);
    DrawOTag(video_state.ordering + 4095);
    VSync(0);
    DrawSync(0);
    result = scr_capture_restore(heading);
    input_poll();
    SetDispMask(1);
    input = input_buttons.pad[0];
    if ((input & 0xA8D00000) == 0)
        goto frame;
    if (confirm != 0 && (input & 0x08400000) != 0)
    {
        vehicle->rigid.object.pos.x = 0x04000000;
        vehicle->rigid.object.pos.y = 0x002FF800 - (uint32)vehicle->ground_offset;
        vehicle->rigid.object.pos.z = 0x04000000;
        vehicle->rigid.object.rot.y = 1251;
        object_update_matrix(&vehicle->rigid.object);
        video_swap_buffer();
        scr_capture_draw(heading, 0);
        render_object(&vehicle->rigid.object);
        render_object(model);
        DrawOTag(video_state.ordering + 4095);
        DrawSync(0);
        result = scr_capture_restore(heading);
    }
    object_destroy_tree(model);
    res_clear_materials(vehicle->rigid.object.res);
    object_destroy(&vehicle->rigid.object);
    scr_capture_destroy(heading, font_destroy(overlay));
    input = input_buttons.pad[0];
    do
    {
        entry = (entry + (input >> 29 & 1) + ((input & 0x80000000) != 0 ? 12 : 13)) % 13;
    } while ((excluded & 1u << (entry & 31)) != 0);
    input = input_buttons.pad[0];
    if ((input & 0x08D00000) == 0)
        goto select_entry;
    audio_start_effect(2, shell_session.sound_bank, ((input & 0x08400000) != 0 ? shell_characters[entry].confirmation_sound : 0));
    if (confirm != 0 && (input_buttons.pad[0] & 0x08400000) != 0)
    {
        video_setup_bitmap_draw();
        font = shell_font_create(SHELL_FONT_TITLE, 1);
        font->tint.r = 124;
        font->tint.g = 96;
        font->tint.b = 0;
        video_draw_solid_rect(&shell_selection_layout.character_title, 0);
        font_draw_aligned(font, shell_menu_text.enemy_title, &shell_selection_layout.character_title, 10, 0, 0);
        font_destroy(font);
        val = 19;
        shell_draw_opponents(&res.image[val], 1u << entry, SHELL_SINGLE_OPPONENT_COUNT, shell_single_opponent_rects);
        if ((input_buttons.pad[0] & 0x00100000) != 0)
            goto restart;
    }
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

static void shell_draw_opponents(const SHELL_IMAGE_SOURCE *res, uint32 excluded, uint32 count, const PSX_RECT *rects)
{
    PSX_RECT label_area = shell_selection_layout.opponent_label_default;
    SCREEN_CAPTURE *preview;
    uint32 idx, scan, candidate;
    FONT *font;
    VEHICLE *object;
    uint32 val;
    const SOUND_BANK *bank;
    VRAM_NODE *captures[4];
    uint32 pos = 0;
    uint32 slot;
    const PSX_RECT *row;
    const uint8 *label;
    const OBJECT_HANDLER *callback;
    uint32 input;
    sint32 dir, changed;
    MATRIX matrix;
    VECTOR translation;
    FUNCTION_MARKER(0x000042D4, "SHELL.DLL");
    XASSERT(count > 0 && count <= 4);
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
    bitmap_draw_img(res->data, res->bytes, 0, 0, NULL, 0);
    shell_draw_footer(4, shell_footer_opponents);
    model_draw_prepare();
    matrix_set_identity(&matrix);
    translation.vx = shell_scene.selection_camera.vx;
    translation.vy = shell_scene.selection_camera.vy;
    translation.vz = shell_scene.selection_camera.vz;
    TransMatrix(&matrix, &translation);
    preview = scr_capture_create(rects, 112, 0xFFFFFFF3, 0xFFFFFFFF);
    font = shell_font_create(SHELL_FONT_MENU, 1);
    scr_capture_destroy(preview, 0);
    font->tint.r = 128;
    font->tint.g = 128;
    font->tint.b = 128;
    for (idx = 0; idx < count; ++idx)
    {
        row = &rects[idx];
        label_area.y = ((uint16)(row->y + row->h));
        preview = scr_capture_create(row, 112, 0xFFFFFFF3, 0xFFFFFFFF);
        captures[idx] = vram_save_rect(&label_area);
        video_setup_bitmap_draw();
        label = shell_menu_text.opponent[(uint32)((sint8)match_state.opponent_flags[idx])];
        font_draw_aligned(font, label, &label_area, 10, 0, 0);
        object = shell_create_opponent_preview(idx);
        camera_set(&matrix, 256);
        scr_capture_draw(preview, 0);
        video_swap_buffer();
        render_object(&object->rigid.object);
        DrawOTag(video_state.ordering + 4095);
        DrawSync(0);
        val = scr_capture_restore(preview);
        scr_capture_destroy(preview, val);
        res_clear_materials(object->rigid.object.res);
        object_destroy(&object->rigid.object);
    }
    do
    {
        slot = pos / 2;
        row = &rects[slot];
        label_area.y = ((uint16)(row->y + row->h));
        video_swap_buffer();
        video_setup_bitmap_draw();
        shell_draw_image_rect(res, 0, 0, row, 0);
        preview = scr_capture_create(row, 112, 0xFFFFFFF3, 0xFFFFFFFF);
        object = shell_create_opponent_preview(slot);
        camera_set(&matrix, 256);
        model_draw_prepare();
        for (;;)
        {
            video_setup_bitmap_draw();
            vram_blit(captures[slot], label_area.x, label_area.y);
            font->tint.r = 128;
            font->tint.g = 128;
            font->tint.b = 128;
            label = shell_menu_text.opponent[(uint32)((sint8)match_state.opponent_flags[slot])];
            font_draw_aligned(font, label, &label_area, 10, 0, 0);
            font->tint.r = 124;
            font->tint.g = 95;
            font->tint.b = 22;
            if ((pos & 1) != 0)
            {
                font_draw_aligned(font, pad_text_glyph_87, &label_area, 8, 0, 0);
                font_draw_aligned(font, pad_text_glyph_88, &label_area, 9, 0, 0);
            }
            do
            {
                video_swap_buffer();
                scr_capture_draw(preview, 0);
                if ((pos & 1) == 0)
                {
                    font_draw_aligned(font, pad_text_glyph_87, &shell_selection_layout.opponent_controls, 8, 0, 0);
                    font_draw_aligned(font, pad_text_glyph_88, &shell_selection_layout.opponent_controls, 9, 0, 0);
                }
                camera_set(&matrix, 256);
                if ((sint8)match_state.opponent_flags[slot] != 0)
                    render_object(&object->rigid.object);
                DrawOTag(video_state.ordering + 4095);
                RotMatrixY(16, &object->rigid.object.matrix);
                callback = object->rigid.object.handler;
                if (callback != 0)
                    object_event(callback, &object->rigid.object, 0, NULL);
                object->rigid.object.matrix.t[2] = 0x04000000;
                object->rigid.object.matrix.t[0] = 0x04000000;
                VSync(0);
                DrawSync(0);
                scr_capture_restore(preview);
                SetDispMask(1);
                input_poll();
                input = input_buttons.pad[0] | input_buttons.pad[1];
            } while ((input & 0xF8D00000) == 0);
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
                    changed = (sint8)match_state.cars[2 + slot] + dir + 12;
                    changed %= 12;
                    match_state.cars[2 + slot] = (uint8)changed;
                } while ((excluded & 1u << (changed & 31u)) != 0);
                break;
            }
            pos = (pos + (input >> 30 & 1) + 2 * count - ((input & 0x10000000) != 0 ? 1 : 0u)) % (2 * count);
            if (pos / 2 != slot || (input & 0x08D00000) != 0)
                break;
        }
        scr_capture_draw(preview, 0);
        camera_set(&matrix, 256);
        video_swap_buffer();
        if ((sint8)match_state.opponent_flags[slot] != 0)
            render_object(&object->rigid.object);
        DrawOTag(video_state.ordering + 4095);
        DrawSync(0);
        scr_capture_restore(preview);
        res_clear_materials(object->rigid.object.res);
        object_destroy(&object->rigid.object);
        scr_capture_destroy(preview, val);
        video_setup_bitmap_draw();
        font->tint.r = 128;
        font->tint.g = 128;
        font->tint.b = 128;
        vram_blit(captures[slot], label_area.x, label_area.y);
        label = shell_menu_text.opponent[(uint32)((sint8)match_state.opponent_flags[slot])];
        font_draw_aligned(font, label, &label_area, 10, 0, 0);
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
                    bank = shell_session.sound_bank;
                    input = 0;
                    audio_start_effect(1, bank, 11);
                }
            }
        }
    } while ((input & 0x08D00000) == 0);
    val = 0;
    for (idx = 0; idx < count; ++idx)
    {
        val = vram_release(captures[idx], val);
    }
    font_destroy(font);
}

uint32 shell_select_dual_cars(uint32 excluded)
{
    sint32 ox;
    sint32 oy;
    SCREEN_CAPTURE *initial_preview;
    SCREEN_CAPTURE *preview;
    uint32 sel[2] = {0, 6};
    uint32 state[2] = {0, 0};
    VEHICLE *objects[2];
    VRAM_NODE *captures[4];
    sint32 bars[2][3] = {
        {0, 0, 0},
        {0, 0, 0},
    };
    SPRITE_PACKET background, foreground;
    TEXTURE tex_a, tex_b;
    DR_TPAGE mode_packet = {.tag = 0x01000000, .code = {0}};
    SPRT spr = {.tag = 0x04000000, .rgbc = {.rgbc = 0x67000000}};
    SHELL_IMAGE_TABLE res;
    const SOUND_BANK *bank;
    FONT *font;
    FONT *heading;
    OBJECT *common;
    MODEL *mesh;
    VEHICLE *object;
    const OBJECT_HANDLER *callback;
    VRAM_NODE *allocation;
    const PSX_RECT *row;
    uint32 player;
    uint32 idx;
    uint32 val;
    sint32 oz;
    uint32 x;
    uint32 y;
    uint32 offset;
    uint32 input;
    uint32 color;
    uint32 result;
    uint32 ticks;
    sint32 deadline;
    sint32 delta;
    uint32 inc;
    MATRIX matrix;
    VECTOR translation;
    FUNCTION_MARKER(0x00005660, "SHELL.DLL");
    shell_image_table_load(&res, "Shell\\CharSel2.tbl", 19);
    shell_load_vehicle_models();
    transition_stop(0);
    SetDispMask(0);
    video_setup_bitmap_disp(1);
    video_setup_bitmap_draw();
    offset = 16;
    bitmap_draw(res.image[offset].data, res.image[offset].bytes, &shell_scr_rect, &shell_scr_rect, 0);
    heading = shell_font_create(SHELL_FONT_TITLE, 1);
    heading->tint.r = 124;
    heading->tint.g = 96;
    heading->tint.b = 0;
    font_draw_aligned(heading, shell_menu_text.dual_title[0], &shell_selection_layout.dual_title, 0x4442, 0, 0);
    font_draw_aligned(heading, shell_menu_text.dual_title[1], &shell_selection_layout.dual_title, 0x4446, 0, 0);
    heading->tint.r = 124;
    heading->tint.g = 96;
    heading->tint.b = 0;
    font_destroy(heading);
    shell_draw_footer(4, shell_footer_characters);
    initial_preview = scr_capture_create(&shell_dual_layout.vehicle_preview[0], 160, 0, 0);
    common = object_create_hierarchy(res_library[13], 10, &object_base_type, 0);
    mesh = common->model;
    mesh->render_flags = 64;
    common->rot.x = 0xFC00;
    common->pos.x = 0x04000000;
    common->pos.y = 0x002FF800;
    common->pos.z = 0x04000000;
    object_update_extent(common);
    object_update_matrix(common);
    offset = 13;
    shell_image_spr(&background, &res.image[offset], &tex_a, 94, 170);
    DrawPrimNative(&background, sizeof(background));
    background.spr.p[0].xy.x = (sint16)414;
    DrawPrimNative(&background, sizeof(background));
    tex_release(&tex_a);
    offset = 14;
    shell_image_spr(&background, &res.image[offset], &tex_a, 0, 0);
    offset = 15;
    shell_image_spr(&foreground, &res.image[offset], &tex_b, 0, 0);
    DrawSync(0);
    for (idx = 0; idx < 4; ++idx)
    {
        row = idx < 2 ? &shell_dual_layout.character_name[idx] : &shell_dual_layout.portrait[idx - 2];
        captures[idx] = vram_save_rect(row);
    }
    font = shell_font_create(SHELL_FONT_MENU, 1);
    scr_capture_destroy(initial_preview, 0);
    lighting_clear_color();
    matrix_set_identity(&matrix);
    for (;;)
    {
        ticks = game_clock.vblank_tick;
        input_poll();
        for (player = 0; player < 2; ++player)
        {
            video_swap_buffer();
            if (state[player] == 0)
            {
                row = &shell_dual_layout.portrait[player];
                allocation = vram_allocate(row->w, row->h, 64, 256, 256, 256);
                video_setup_bitmap_draw();
                vram_blit(captures[player + 2], row->x, row->y);
                x = allocation->area.x;
                offset = sel[player];
                y = allocation->area.y;
                bitmap_draw_img(res.image[offset].data, res.image[offset].bytes, x, y, NULL, 2);
                y = (uint16)allocation->area.y;
                mode_packet.code[0] = (y & 0x100) >> 4 | (((uint16)allocation->area.x) & 0x3FFu) >> 6 | 0x120 | (y & 0x200) << 2 | 0xE1000600;
                DrawPrimNative(&mode_packet, sizeof(mode_packet));
                val = (uint8)allocation->area.x;
                spr.p[0].uv.u = val & 63;
                val = (uint8)allocation->area.y;
                spr.p[0].uv.v = val;
                val = (uint16)row->x;
                spr.p[0].xy.x = (sint16)val;
                val = (uint16)row->y;
                spr.p[0].xy.y = (sint16)val;
                spr.w = row->w;
                spr.h = row->h;
                DrawPrimNative(&spr, sizeof(spr));
                vram_release(allocation, DrawSync(0));
                row = &shell_dual_layout.character_name[player];
                vram_blit(captures[player], row->x, row->y);
                font_draw_aligned(font, shell_characters[sel[player]].name, row, 10, 0, 0);
                color = shell_dual_layout.vehicle_background[player];
                row = &shell_dual_layout.vehicle_label[player];
                video_draw_solid_rect(row, color);
                font_draw_aligned(font, shell_characters[sel[player]].vehicle_name, row, 2, 0, 0);
                font->tint.rgbc = font->tint.rgbc & 0xFF000000 | shell_dual_layout.stats_color[player];
                font_draw_aligned(font, pad_text_glyph_87, row, 0, 0, 0);
                font_draw_aligned(font, pad_text_glyph_88, row, 1, 0, 0);
                font->tint.r = 128;
                font->tint.g = 128;
                font->tint.b = 128;
                preview = scr_capture_create(&shell_dual_layout.vehicle_preview[0], 0, 0, 0);
                objects[player] = vehicle_create_from_variant(sel[player] & 0xFFFF);
                object = objects[player];
                if ((sint32)sel[player] < 12)
                {
                    object->rigid.object.flags |= 8;
                    mesh = model_create_from_table(res_library[13], 11);
                    object_create_ground_model(&objects[player]->rigid.object, mesh);
                }
                ox = shell_scene.vehicle_origin.vx;
                oy = shell_scene.vehicle_origin.vy;
                oz = shell_scene.vehicle_origin.vz;
                objects[player]->rigid.object.pos.x = ox;
                objects[player]->rigid.object.pos.y = oy;
                objects[player]->rigid.object.pos.z = oz;
                object_update_matrix(&objects[player]->rigid.object);
                object_update_extent(&objects[player]->rigid.object);
                scr_capture_destroy(preview, 0);
                audio_play_effect(player + 1, shell_session.sound_bank, 4);
                ++state[player];
            }
            else if (state[player] == 1 || state[player] == 2)
            {
                if (state[player] == 1)
                {
                    fallback_tex.page = (320 - (player << 8) & 0x3FF) >> 6 | 0x110;
                    color = shell_dual_layout.vehicle_background[player];
                    preview = scr_capture_create(&shell_dual_layout.vehicle_preview[player], 160, 0xFFFFFFE4, color);
                    scr_capture_draw(preview, 0);
                    lighting_set(0, shell_scene.key_light.v, 0xFFFFFF);
                    translation.vx = shell_scene.preview_camera.vx;
                    translation.vy = shell_scene.preview_camera.vy;
                    translation.vz = shell_scene.preview_camera.vz;
                    TransMatrix(&matrix, &translation);
                    camera_set(&matrix, 512);
                    model_draw_prepare();
                    RotMatrixY(32, &objects[player]->rigid.object.matrix);
                    object = objects[player];
                    callback = object->rigid.object.handler;
                    if (callback != 0)
                    {
                        object_event(callback, &object->rigid.object, 0, NULL);
                        object = objects[player];
                        callback = object->rigid.object.handler;
                    }
                    if (callback != 0)
                        object_event(callback, &object->rigid.object, 0, NULL);
                    object = objects[player];
                    if ((object->rigid.object.flags & 0x01100000) == 0x00100000)
                    {
                        audio_play_effect(player + 1, shell_session.sound_bank, ((uint32)object->rigid.mass < 0x1401 ? 3 : ((uint32)object->rigid.mass < 0x2001 ? 1 : 2)));
                        object = objects[player];
                        object->rigid.object.flags |= 0x01000000;
                    }
                    object = objects[player];
                    object->rigid.object.matrix.t[2] = 0x04000000;
                    object->rigid.object.matrix.t[0] = 0x04000000;
                    render_object(&objects[player]->rigid.object);
                    render_object(common);
                    DrawOTag(video_state.ordering + 4095);
                    DrawSync(0);
                    scr_capture_destroy(preview, scr_capture_restore(preview));
                }
                video_setup_bitmap_draw();
                for (idx = 0; idx < 3; ++idx)
                {
                    delta = (uint32)vehicle_tuning[sel[player]].disp_stats[idx] - bars[player][idx];
                    inc = delta < -1 ? -1 : (delta > 1 ? 1 : delta);
                    bars[player][idx] += inc;
                    shell_draw_stat_bar(player != 0 ? 448 : 128, 176 + idx * 28, 98, bars[player][idx] * 5u, &background, &foreground);
                }
            }
            input = input_buttons.pad[player];
            if ((input & 0xA8D00000) != 0 || (input_buttons.pad[0] & 0x00900000) != 0)
            {
                audio_start_effect(player + 1, shell_session.sound_bank, 0);
                if (state[player] != 2)
                {
                    if ((input_buttons.pad[player] & 0x08400000) != 0 && sel[1 - player] == sel[player] && (match_state.cheats & 32) == 0)
                    {
                        audio_start_effect(player + 1, shell_session.sound_bank, 11);
                        continue;
                    }
                    if (sel[player] != sel[1 - player])
                        res_clear_materials(objects[player]->rigid.object.res);
                    object_destroy(&objects[player]->rigid.object);
                }
                input = input_buttons.pad[player];
                if ((input & 0x08400000) != 0)
                {
                    if (state[player] != 2)
                    {
                        bank = shell_session.sound_bank;
                        audio_start_effect(player + 3, bank, shell_characters[sel[player]].confirmation_sound);
                        if (state[1 - player] != 2)
                        {
                            color = shell_dual_layout.vehicle_background[player];
                            row = &shell_dual_layout.vehicle_label[player];
                            video_draw_solid_rect(row, color);
                            font_draw_aligned(font, shell_menu_text.waiting, row, 2, 0, 0);
                        }
                        state[player] = 2;
                    }
                }
                else
                {
                    state[player] = 0;
                    do
                    {
                        input = input_buttons.pad[player];
                        sel[player] = (sel[player] + (input >> 29 & 1) + ((input & 0x80000000) != 0 ? 12 : 13)) % 13;
                    } while ((excluded & 1u << sel[player]) != 0);
                }
            }
            SetDispMask(1);
        }
        video_setup_bitmap_draw();
        deadline = ticks + 2;
        if ((sint32)game_clock.vblank_tick < deadline)
            do
            {
                VSync(0);
            } while ((sint32)game_clock.vblank_tick < deadline);
        if (state[0] == 2 && state[1] == 2)
            break;
        if (((input_buttons.pad[0] | input_buttons.pad[1]) & 0x00900000) != 0)
            break;
    }
    if (((input_buttons.pad[0] | input_buttons.pad[1]) & 0x00900000) != 0)
        audio_start_effect(1, shell_session.sound_bank, 8);
    for (idx = 0; idx < 6; ++idx)
    {
        match_state.cars[2 + idx] = (uint8)255;
    }
    result = 0;
    for (idx = 0; idx < 4; ++idx)
    {
        result = vram_release(captures[idx], result);
    }
    object_destroy_tree(common);
    font_destroy(font);
    shell_free_vehicle_models();
    video_select_buffer(video_state.ot_buffer_idx);
    shell_image_table_release(&res);
    return sel[0] | sel[1] << 8;
}

uint32 shell_select_cooperative_cars(uint32 excluded)
{
    sint32 ox;
    sint32 oy;
    SCREEN_CAPTURE *initial_preview;
    SCREEN_CAPTURE *preview;
    uint32 sel[2] = {0, 6};
    uint32 state[2] = {0, 0};
    VEHICLE *objects[2];
    VRAM_NODE *captures[4];
    sint32 bars[2][3] = {
        {0, 0, 0},
        {0, 0, 0},
    };
    SPRITE_PACKET background, foreground;
    TEXTURE tex_a, tex_b;
    DR_TPAGE mode_packet = {.tag = 0x01000000, .code = {0}};
    SPRT spr = {.tag = 0x04000000, .rgbc = {.rgbc = 0x67000000}};
    SHELL_IMAGE_TABLE res;
    const SOUND_BANK *bank;
    FONT *font;
    FONT *heading;
    OBJECT *common;
    MODEL *mesh;
    VEHICLE *object;
    const OBJECT_HANDLER *callback;
    VRAM_NODE *allocation;
    const PSX_RECT *row;
    uint32 player;
    uint32 idx;
    uint32 val;
    sint32 oz;
    uint32 x;
    uint32 y;
    uint32 offset;
    uint32 input;
    uint32 color;
    uint32 result;
    uint32 ticks;
    sint32 deadline;
    sint32 delta;
    uint32 inc;
    MATRIX matrix;
    VECTOR translation;
    FUNCTION_MARKER(0x000063E4, "SHELL.DLL");
    shell_image_table_load(&res, "Shell\\CharSel2.tbl", 19);
    shell_load_vehicle_models();
    transition_stop(0);
    SetDispMask(0);
    for (;;)
    {
        res_clear_materials(res_library[13]);
        state[1] = 0;
        state[0] = 0;
        video_setup_bitmap_disp(1);
        video_setup_bitmap_draw();
        offset = 17;
        bitmap_draw(res.image[offset].data, res.image[offset].bytes, &shell_scr_rect, &shell_scr_rect, 0);
        heading = shell_font_create(SHELL_FONT_TITLE, 1);
        heading->tint.r = 124;
        heading->tint.g = 96;
        heading->tint.b = 0;
        font_draw_aligned(heading, shell_menu_text.cooperative_title, &shell_selection_heading_rect, 0x444A, 0, 0);
        font_destroy(heading);
        shell_draw_footer(4, shell_footer_characters);
        initial_preview = scr_capture_create(&shell_cooperative_layout.vehicle_preview[0], 160, 0, 0);
        common = object_create_hierarchy(res_library[13], 10, &object_base_type, 0);
        mesh = common->model;
        mesh->render_flags = 64;
        common->rot.x = 0xFC00;
        common->pos.x = 0x04000000;
        common->pos.y = 0x002FF800;
        common->pos.z = 0x04000000;
        object_update_extent(common);
        object_update_matrix(common);
        for (idx = 0; idx < 4; ++idx)
        {
            row = idx < 2 ? &shell_cooperative_layout.character_name[idx] : &shell_cooperative_layout.portrait[idx - 2];
            captures[idx] = vram_save_rect(row);
        }
        offset = 13;
        shell_image_spr(&background, &res.image[offset], &tex_a, 188, 68);
        DrawPrimNative(&background, sizeof(background));
        background.spr.p[0].xy.y = (sint16)280;
        DrawPrimNative(&background, sizeof(background));
        tex_release(&tex_a);
        offset = 14;
        shell_image_spr(&background, &res.image[offset], &tex_a, 0, 0);
        offset = 15;
        shell_image_spr(&foreground, &res.image[offset], &tex_b, 0, 0);
        DrawSync(0);
        font = shell_font_create(SHELL_FONT_MENU, 1);
        scr_capture_destroy(initial_preview, 0);
        lighting_clear_color();
        matrix_set_identity(&matrix);
        for (;;)
        {
            ticks = game_clock.vblank_tick;
            input_poll();
            for (player = 0; player < 2; ++player)
            {
                video_swap_buffer();
                if (state[player] == 0)
                {
                    row = &shell_cooperative_layout.portrait[player];
                    allocation = vram_allocate(row->w, row->h, 64, 256, 256, 256);
                    video_setup_bitmap_draw();
                    vram_blit(captures[player + 2], row->x, row->y);
                    x = allocation->area.x;
                    offset = sel[player];
                    y = allocation->area.y;
                    bitmap_draw_img(res.image[offset].data, res.image[offset].bytes, x, y, NULL, 2);
                    y = (uint16)allocation->area.y;
                    mode_packet.code[0] = (y & 0x100) >> 4 | (((uint16)allocation->area.x) & 0x3FFu) >> 6 | 0x120 | (y & 0x200) << 2 | 0xE1000600;
                    DrawPrimNative(&mode_packet, sizeof(mode_packet));
                    val = (uint8)allocation->area.x;
                    spr.p[0].uv.u = val & 63;
                    val = (uint8)allocation->area.y;
                    spr.p[0].uv.v = val;
                    val = (uint16)row->x;
                    spr.p[0].xy.x = (sint16)val;
                    val = (uint16)row->y;
                    spr.p[0].xy.y = (sint16)val;
                    spr.w = row->w;
                    spr.h = row->h;
                    DrawPrimNative(&spr, sizeof(spr));
                    vram_release(allocation, DrawSync(0));
                    video_setup_bitmap_draw();
                    row = &shell_cooperative_layout.character_name[player];
                    vram_blit(captures[player], row->x, row->y);
                    font_draw_aligned(font, shell_characters[sel[player]].name, row, 10, 0, 0);
                    color = shell_cooperative_layout.vehicle_background[player];
                    row = &shell_cooperative_layout.vehicle_label[player];
                    video_draw_solid_rect(row, color);
                    font_draw_aligned(font, shell_characters[sel[player]].vehicle_name, row, 2, 0, 0);
                    font->tint.rgbc = font->tint.rgbc & 0xFF000000 | shell_cooperative_layout.stats_color[player];
                    font_draw_aligned(font, pad_text_glyph_87, row, 0, 0, 0);
                    font_draw_aligned(font, pad_text_glyph_88, row, 1, 0, 0);
                    font->tint.r = 128;
                    font->tint.g = 128;
                    font->tint.b = 128;
                    preview = scr_capture_create(&shell_cooperative_layout.vehicle_preview[0], 0, 0, 0);
                    objects[player] = vehicle_create_from_variant(sel[player] & 0xFFFF);
                    object = objects[player];
                    if ((sint32)sel[player] < 12)
                    {
                        object->rigid.object.flags |= 8;
                        mesh = model_create_from_table(res_library[13], 11);
                        object_create_ground_model(&objects[player]->rigid.object, mesh);
                    }
                    ox = shell_scene.vehicle_origin.vx;
                    oy = shell_scene.vehicle_origin.vy;
                    oz = shell_scene.vehicle_origin.vz;
                    objects[player]->rigid.object.pos.x = ox;
                    objects[player]->rigid.object.pos.y = oy;
                    objects[player]->rigid.object.pos.z = oz;
                    object_update_matrix(&objects[player]->rigid.object);
                    object_update_extent(&objects[player]->rigid.object);
                    scr_capture_destroy(preview, 0);
                    audio_play_effect(player + 1, shell_session.sound_bank, 4);
                    ++state[player];
                }
                else if (state[player] == 1 || state[player] == 2)
                {
                    if (state[player] == 1)
                    {
                        val = (uint16)shell_cooperative_layout.vehicle_preview[0].w;
                        fallback_tex.page = (320 - (player << 8) & 0x3FF) >> 6 | 0x110;
                        color = shell_cooperative_layout.vehicle_background[player];
                        preview = scr_capture_create(&shell_cooperative_layout.vehicle_preview[player], (sint16)val / 2, 0xFFFFFFE4, color);
                        scr_capture_draw(preview, 0);
                        lighting_set(0, shell_scene.key_light.v, 0xFFFFFF);
                        translation.vx = shell_scene.preview_camera.vx;
                        translation.vy = shell_scene.preview_camera.vy;
                        translation.vz = shell_scene.preview_camera.vz;
                        TransMatrix(&matrix, &translation);
                        camera_set(&matrix, 512);
                        model_draw_prepare();
                        RotMatrixY(32, &objects[player]->rigid.object.matrix);
                        object = objects[player];
                        callback = object->rigid.object.handler;
                        if (callback != 0)
                        {
                            object_event(callback, &object->rigid.object, 0, NULL);
                            object = objects[player];
                            callback = object->rigid.object.handler;
                        }
                        if (callback != 0)
                            object_event(callback, &object->rigid.object, 0, NULL);
                        object = objects[player];
                        if ((object->rigid.object.flags & 0x01100000) == 0x00100000)
                        {
                            audio_play_effect(player + 1, shell_session.sound_bank, ((uint32)object->rigid.mass < 0x1401 ? 3 : ((uint32)object->rigid.mass < 0x2001 ? 1 : 2)));
                            object = objects[player];
                            object->rigid.object.flags |= 0x01000000;
                        }
                        object = objects[player];
                        object->rigid.object.matrix.t[2] = 0x04000000;
                        object->rigid.object.matrix.t[0] = 0x04000000;
                        render_object(&objects[player]->rigid.object);
                        render_object(common);
                        DrawOTag(video_state.ordering + 4095);
                        DrawSync(0);
                        scr_capture_destroy(preview, scr_capture_restore(preview));
                    }
                    video_setup_bitmap_draw();
                    for (idx = 0; idx < 3; ++idx)
                    {
                        delta = (uint32)vehicle_tuning[sel[player]].disp_stats[idx] - bars[player][idx];
                        inc = delta < -1 ? -1 : (delta > 1 ? 1 : delta);
                        bars[player][idx] += inc;
                        shell_draw_stat_bar(222, (player != 0 ? 286 : 74) + idx * 28, 98, bars[player][idx] * 5u, &background, &foreground);
                    }
                }
                input = input_buttons.pad[player];
                if ((input & 0xA8D00000) != 0 || (input_buttons.pad[0] & 0x00900000) != 0)
                {
                    audio_start_effect(player + 1, shell_session.sound_bank, 0);
                    if (state[player] != 2)
                    {
                        if ((input_buttons.pad[player] & 0x08400000) != 0 && sel[1 - player] == sel[player] && (match_state.cheats & 32) == 0)
                        {
                            audio_start_effect(player + 1, shell_session.sound_bank, 11);
                            continue;
                        }
                        if (sel[player] != sel[1 - player] || state[1 - player] == 2)
                            res_clear_materials(objects[player]->rigid.object.res);
                        object_destroy(&objects[player]->rigid.object);
                    }
                    input = input_buttons.pad[player];
                    if ((input & 0x08400000) != 0)
                    {
                        if (state[player] != 2)
                        {
                            bank = shell_session.sound_bank;
                            audio_start_effect(player + 3, bank, shell_characters[sel[player]].confirmation_sound);
                            if (state[1 - player] != 2)
                            {
                                color = shell_cooperative_layout.vehicle_background[player];
                                row = &shell_cooperative_layout.vehicle_label[player];
                                video_draw_solid_rect(row, color);
                                font_draw_aligned(font, shell_menu_text.waiting, row, 2, 0, 0);
                            }
                            state[player] = 2;
                        }
                    }
                    else
                    {
                        state[player] = 0;
                        do
                        {
                            input = input_buttons.pad[player];
                            sel[player] = (sel[player] + (input >> 29 & 1) + ((input & 0x80000000) != 0 ? 12 : 13)) % 13;
                        } while ((excluded & 1u << sel[player]) != 0);
                    }
                }
                SetDispMask(1);
            }
            video_setup_bitmap_draw();
            deadline = ticks + 2;
            if ((sint32)game_clock.vblank_tick < deadline)
                do
                {
                    VSync(0);
                } while ((sint32)game_clock.vblank_tick < deadline);
            if (state[0] == 2 && state[1] == 2)
                break;
            if (((input_buttons.pad[0] | input_buttons.pad[1]) & 0x00900000) != 0)
                break;
        }
        video_draw_solid_rect(&shell_cooperative_layout.vehicle_label[0], shell_cooperative_layout.vehicle_background[0]);
        font_draw_aligned(font, shell_menu_text.player[0], &shell_cooperative_layout.vehicle_label[0], 2, 0, 0);
        video_draw_solid_rect(&shell_cooperative_layout.vehicle_label[1], shell_cooperative_layout.vehicle_background[1]);
        font_draw_aligned(font, shell_menu_text.player[1], &shell_cooperative_layout.vehicle_label[1], 2, 0, 0);
        result = tex_release(&tex_a);
        result = tex_release(&tex_b);
        for (idx = 0; idx < 4; ++idx)
        {
            result = vram_release(captures[idx], result);
        }
        object_destroy_tree(common);
        font_destroy(font);
        if (((input_buttons.pad[0] | input_buttons.pad[1]) & 0x08400000) == 0)
        {
            audio_start_effect(1, shell_session.sound_bank, 0);
            break;
        }
        video_setup_bitmap_draw();
        video_draw_solid_rect(&shell_cooperative_opponent_clear[0], shell_cooperative_layout.vehicle_background[0]);
        video_draw_solid_rect(&shell_cooperative_opponent_clear[1], shell_cooperative_layout.vehicle_background[1]);
        heading = shell_font_create(SHELL_FONT_TITLE, 1);
        heading->tint.r = 124;
        heading->tint.g = 96;
        heading->tint.b = 0;
        offset = 17;
        bitmap_draw(res.image[offset].data, res.image[offset].bytes, &shell_scr_rect, &shell_selection_heading_rect, 0);
        font_draw_aligned(heading, shell_menu_text.enemy_title, &shell_selection_heading_rect, 0x444A, 0, 0);
        font_destroy(heading);
        res_clear_materials(res_library[13]);
        offset = 18;
        shell_draw_opponents(&res.image[offset], 1u << sel[0] | 1u << sel[1], SHELL_COOPERATIVE_OPPONENT_COUNT, shell_cooperative_opponent_rects);
        if (((input_buttons.pad[0] | input_buttons.pad[1]) & 0x00100000) == 0)
            break;
    }
    shell_free_vehicle_models();
    video_select_buffer(video_state.ot_buffer_idx);
    shell_image_table_release(&res);
    return sel[0] | sel[1] << 8;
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

uint32 shell_select_quest(uint32 character)
{
    uint32 bitmap_bytes = 0;
    uint8 *bitmap_data;
    SCREEN_CAPTURE *heading;
    SCREEN_CAPTURE *raw = NULL;
    FUNCTION_MARKER(0x00003544, "SHELL.DLL");
    RESOURCE *model_asset;
    RESOURCE_DATA data, image;
    uint32 stage = 0, state = 0, flags, count, val;
    FONT *font;
    VRAM_NODE *saved_rect;
    FONT *name_font;
    FONT *description_font;
    OBJECT *objects[8], *cursor, *marker;
    const CAMPAIGN_STAGE *route, *rec;
    const CAMPAIGN_CHARACTER *table;
    uint32 idx;
    uint32 input;
    sint32 bit;
    uint32 result = 0;
    uint32 slot;
    const SHELL_LOCATION *level, *prev_level;
    sint32 movement;
    uint32 pos;
    MATRIX matrix;
    VECTOR translation;
    PSX_RECT rect;
    static POLY_F4 polygon;
    static uint32 polygon_registered;
    uint32 level_idx;
    OBJECT *object;
    uint32 initialized_objects = 0;
    sint16 pair[2];
    uint16 first_x, first_y, last_x, last_y;
    sint32 offset_x, offset_y;
    flags = campaign_progress.stage_bits[character];
    if (flags == 0)
        campaign_progress.stage_bits[character] = (uint8)1;
    count = campaign_character(character)->stage_count;
    flags = campaign_progress.stage_bits[character];
    if ((sint32)flags < (sint32)(1u << (count & 31)))
        stage = 31u - Lzc(flags);
    else
        while ((sint32)stage < (sint32)(count - 1) && (flags >> (stage & 31) & 1) != 0)
        {
            ++stage;
        }
    data.data = asset_read_file("Shell\\Locatns.BIN", &data.bytes);
    XASSERT(data.data != NULL);
    model_asset = res_create_bin(data);
    bitmap_data = asset_read_file("Shell\\Map.bsd", &bitmap_bytes);
    XASSERT(bitmap_data != NULL);
    transition_stop(0);
    SetDispMask(0);
    video_setup_bitmap_disp(0);
    shell_clear_scr();
    video_setup_bitmap_draw();
    bitmap_draw_img(bitmap_data, bitmap_bytes, 0, 0, NULL, 0);
    free(bitmap_data);
    font = shell_font_create(SHELL_FONT_TITLE, 1);
    font->tint.r = 124;
    font->tint.g = 96;
    font->tint.b = 0;
    font_draw_aligned(font, shell_menu_text.quest_title, &shell_selection_layout.campaign_title, 0x444A, 0, 0);
    font_destroy(font);
    shell_draw_footer(4, shell_footer_menu);
    heading = scr_capture_create(&shell_selection_layout.campaign_preview, shell_selection_layout.campaign_preview.w / 2, shell_selection_layout.campaign_preview.h / 2, 0);
    saved_rect = vram_save_rect(&shell_selection_layout.campaign_description);
    name_font = shell_font_create(SHELL_FONT_MENU, 0);
    description_font = shell_font_create(SHELL_FONT_DETAIL, 0);
    idx = 0;
    while ((sint32)idx < (sint32)model_asset->material_count)
    {
        image = model_asset->material_images[idx];
        XASSERT(image.bytes >= 8);
        memcpy(&val, image.data + 4, sizeof(val));
        val |= 16;
        memcpy(image.data + 4, &val, sizeof(val));
        ++idx;
    }
    matrix_set_identity(&matrix);
    translation = shell_scene.map_camera;
    TransMatrix(&matrix, &translation);
    lighting_clear_color();
    lighting_set(1, shell_scene.campaign_light.v, 0xFFFFFF);
    camera_set(&matrix, 512);
    if (polygon_registered == 0)
    {
        if (!gpu_register_packet_range(&polygon, sizeof(polygon)))
        {
            XASSERT(0);
        }
        polygon_registered = 1;
    }
    polygon.tag = polygon.tag & 0x00FFFFFF | 0x05000000;
    polygon.rgbc.code = 40;
    for (idx = 0; (sint32)idx < (sint32)campaign_character(character)->stage_count; ++idx)
    {
        level = shell_quest_location(character, idx);
        object = object_create_hierarchy(model_asset, level->model, &object_base_type, 0);
        XASSERT(idx < 8);
        objects[idx] = object;
        initialized_objects = idx + 1;
        count = campaign_character(character)->stage_count;
        objects[idx]->pos.x = 0;
        objects[idx]->pos.y = ((idx * 2 - count + 1) * 3) << 11;
        objects[idx]->pos.z = 0xFFFF8000;
        object_update_matrix(objects[idx]);
        if (idx != 0)
        {
            table = campaign_character(character);
            route = &table->stages[idx];
            prev_level = shell_location(route[-1].arena);
            first_x = prev_level->map_x;
            route = &table->stages[idx];
            level_idx = route[-1].arena;
            table = campaign_character(character);
            prev_level = shell_location(level_idx);
            first_y = prev_level->map_y;
            route = &table->stages[idx];
            level = shell_location(route->arena);
            last_x = level->map_x;
            route = &table->stages[idx];
            level = shell_location(route->arena);
            last_y = level->map_y;
            pair[0] = ((uint16)(last_x - first_x));
            pair[1] = ((uint16)(last_y - first_y));
            shell_map_normalize_pair(pair, pair);
            offset_x = pair[1] / 1024;
            offset_y = pair[0] / 1024;
            polygon.p[0].x = (uint16)(first_x + offset_x);
            polygon.p[0].y = (uint16)(first_y - offset_y);
            polygon.p[1].x = (uint16)(first_x - offset_x);
            polygon.p[1].y = (uint16)(first_y + offset_y);
            polygon.p[2].x = (uint16)(last_x + offset_x);
            polygon.p[2].y = (uint16)(last_y - offset_y);
            polygon.p[3].x = (uint16)(last_x - offset_x);
            polygon.p[3].y = (uint16)(last_y + offset_y);
            flags = campaign_progress.stage_bits[character];
            polygon.rgbc.rgbc = polygon.rgbc.rgbc & 0xFFFF0000 | ((uint16)((sint32)flags < (sint32)(1u << (idx & 31)) ? 255 : 0xFF00));
            polygon.rgbc.b = 0;
            DrawPrimNative(&polygon, sizeof(polygon));
        }
    }
    cursor = object_create_hierarchy(model_asset, 10, &object_base_type, 0);
    count = campaign_character(character)->stage_count;
    cursor->pos.x = 0;
    cursor->pos.y = ((stage * 2 - count + 1) * 3) << 11;
    cursor->pos.z = 0xFFFF8000;
    object_update_extent(cursor);
    marker = object_create_hierarchy(model_asset, 11, &object_base_type, 0);
    marker->pos.x = 0;
    marker->pos.y = 0;
    marker->pos.z = 0;
    object_update_matrix(marker);
    object_update_extent(marker);
frame:
    video_swap_buffer();
    if (state == 0)
    {
        table = campaign_character(character);
        route = &table->stages[stage];
        level = shell_location(route->arena);
        rect.x = ((uint16)(level->map_x - 16));
        route = &table->stages[stage];
        level = shell_location(route->arena);
        rect.y = ((uint16)(level->map_y - 16));
        rect.w = 32;
        rect.h = 32;
        flags = campaign_progress.stage_bits[character] >> (stage & 31);
        raw = scr_capture_create(&rect, 16, 16, 0xFFFFFFFF);
        video_setup_bitmap_draw();
        vram_blit(saved_rect, shell_selection_layout.campaign_description.x, shell_selection_layout.campaign_description.y);
        level = shell_quest_location(character, stage);
        font_draw_aligned(name_font, level->name, &shell_selection_layout.campaign_description, 2, 0, 0);
        level = shell_quest_location(character, stage);
        font_draw_aligned(description_font, level->region, &shell_selection_layout.campaign_description, 6, 0, 0);
        video_draw_solid_rect(&shell_selection_layout.campaign_status, 0);
        font_draw_aligned(name_font, flags == 0 ? shell_menu_text.quest_status[0] : (flags == 1 ? shell_menu_text.quest_status[1] : ((flags & 1) != 0 ? shell_menu_text.quest_status[2] : shell_menu_text.quest_status[3])), &shell_selection_layout.campaign_status, 2, 0, 0);
        ++state;
        marker->rot.y = 0;
    }
    if (state == 1)
    {
        count = campaign_character(character)->stage_count;
        pos = cursor->pos.y;
        val = (((stage * 2 - count + 1) * 3) << 11) - pos;
        movement = (sint32)val / 16;
        cursor->pos.y = pos + movement;
        if (movement == 0)
            ++state;
        object_update_matrix(cursor);
        model_draw_prepare();
        scr_capture_draw(heading, 0);
        render_object(cursor);
        for (idx = 0; (sint32)idx < (sint32)campaign_character(character)->stage_count; ++idx)
        {
            flags = campaign_progress.stage_bits[character];
            val = (sint32)flags < (sint32)(1u << (idx & 31)) ? 0 : 128;
            SetBackColor(val, val, val);
            XASSERT(idx < initialized_objects);
            render_node_tree(objects[idx], &camera_view.view);
        }
        DrawOTag(video_state.ordering + 4095);
        DrawSync(0);
        result = scr_capture_restore(heading);
        video_select_buffer(video_state.ot_buffer_idx);
    }
    if (state == 1 || state == 2)
    {
        marker->rot.y = (uint16)(marker->rot.y + 64);
        object_update_matrix(marker);
        scr_capture_draw(raw, 0);
        render_object(marker);
        DrawOTag(video_state.ordering + 4095);
        DrawSync(0);
        VSync(0);
        result = scr_capture_restore(raw);
    }
    input_poll();
    SetDispMask(1);
    input = input_buttons.pad[0];
    if ((input & 0x58D00000) != 0)
    {
        audio_play_effect(1, shell_session.sound_bank, (input & 0x50000000) != 0 ? 9 : 0);
        scr_capture_draw(raw, 0);
        result = scr_capture_restore(raw);
        state = 0;
        scr_capture_destroy(raw, result);
        input = input_buttons.pad[0];
        if ((input & 0x40000000) != 0 && (sint32)stage < (sint32)(campaign_character(character)->stage_count - 1))
            ++stage;
        if ((input_buttons.pad[0] & 0x10000000) != 0 && stage != 0)
            --stage;
    }
    SetDispMask(1);
    if ((input_buttons.pad[0] & 0x08400000) != 0)
    {
        flags = campaign_progress.stage_bits[character];
        bit = 1u << (stage & 31);
        if ((sint32)flags < bit)
            audio_start_effect(1, shell_session.sound_bank, 11);
        if ((input_buttons.pad[0] & 0x08400000) != 0 && campaign_progress.stage_bits[character] >= bit)
            goto cleanup;
    }
    if ((input_buttons.pad[0] & 0x00900000) == 0)
        goto frame;
cleanup:
    input = input_buttons.pad[0];
    result = audio_start_effect(1, shell_session.sound_bank, (input & 0x08400000) != 0 ? 7 : 0);
    result = vram_release(saved_rect, result);
    result = scr_capture_destroy(heading, result);
    idx = 0;
    count = campaign_character(character)->stage_count;
    result = count;
    if ((sint32)count > 0)
    {
        do
        {
            XASSERT(idx < initialized_objects);
            object_destroy_tree(objects[idx]);
            count = campaign_character(character)->stage_count;
            ++idx;
            result = (sint32)idx < (sint32)count;
        } while (result != 0);
    }
    object_destroy_tree(cursor);
    object_destroy_tree(marker);
    res_destroy(model_asset);
    font_destroy(name_font);
    font_destroy(description_font);
    video_select_buffer(video_state.ot_buffer_idx);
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

static VRAM_NODE *options_heading;

/* Host rectangle closure for the original immediate TILE operation */

static uint32 shell_show_difficulty(uint32 active);
static void shell_show_scr_offset(uint32 active);
static void shell_show_audio(uint32 active);
static uint32 shell_show_pad(uint32 active, uint32 player);
static sint32 shell_show_profile(uint32 mode);

static void shell_restore_footer(uint32 count, const uint8 *const *text)
{
    PSX_RECT rect = {224, 420, 416, 60};
    FUNCTION_MARKER(0x00007470, "SHELL.DLL");
    video_setup_bitmap_draw();
    vram_blit(options_heading, 0, 442 - ((uint32)shell_session.fonts[SHELL_FONT_MENU].glyph_height >> 1));
    video_draw_solid_rect(&rect, 0);
    shell_draw_footer(count, text);
}

/* Replace only the card row with direct Save and Load actions */
static void shell_draw_options(uint32 active, uint32 sel)
{
    FONT *font;
    uint32 height, idx;
    const uint8 *text;
    PSX_RECT row, cursor;
    font = shell_font_create(SHELL_FONT_MENU, 1);
    height = font->glyph_height + 2;
    row.x = 32;
    row.y = 128;
    row.w = 0;
    row.h = (sint16)height;
    cursor.x = 16;
    cursor.y = (sint16)(128 + sel * height);
    cursor.w = 16;
    cursor.h = (sint16)height;
    video_setup_bitmap_draw();
    for (idx = 0; idx < 9; ++idx)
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
    font_destroy(font);
}

/* Save actions need one new press and never enter card or slot selection */
static void shell_profile_file_action(uint32 load)
{
    uint32 input;
    sint32 result;
    for (;;)
    {
        video_swap_buffer();
        DrawOTag(video_state.ordering + 4095);
        VSync(0);
        DrawSync(0);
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
            return;
    }
}

void shell_show_options(void)
{
    PSX_RECT row_area = shell_options_layout.cursor_strip;
    RESOURCE_DATA asset, anim;
    RESOURCE *object;
    uint32 idx, offsets[20], offset;
    uint8 *colors;
    uint16 pal_color;
    TIM_IMAGE options_image;
    SHELL_OPTIONS_RESOURCES *res = &shell_session.options_res;
    uint32 sel = 0;
    uint32 height;
    VRAM_NODE *rows[9];
    uint32 input;
    uint32 x, y, width;
    sint32 result;
    MATRIX matrix;
    VECTOR translation;
    PSX_RECT rect;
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
        /* keep the menu track across options transitions */
        /* (void)audio_play_music(0); */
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
        video_setup_bitmap_draw();
        bitmap_draw_img(res->background, res->background_bytes, 0, 0, NULL, 0);
        height = shell_session.fonts[SHELL_FONT_MENU].glyph_height;
        options_heading = vram_save_region(0, 442 - (height >> 1), 224, height);
        row_area.h = ((uint16)(9 * (shell_session.fonts[SHELL_FONT_MENU].glyph_height + 2)));
        for (idx = 0; idx < 9; ++idx)
        {
            height = shell_session.fonts[SHELL_FONT_MENU].glyph_height;
            x = row_area.x;
            y = row_area.y;
            width = row_area.w;
            rows[idx] = vram_save_region(x, y + idx * (height + 2), width, height);
        }
        for (;;)
        {
            shell_restore_footer(4, shell_footer_menu);
            shell_draw_options(0, sel);
            res_clear_materials(shell_session.options_model);
            rect.x = 224;
            rect.y = 48;
            rect.w = 416;
            rect.h = 372;
            video_draw_solid_rect(&rect, 0);
            SetDispMask(1);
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
                default:

                    XASSERT(0);
            }
            if (result < 0)
            {
                vram_release(rows[8], 0);
                break;
            }
            input = input_buttons.pad[0] | input_buttons.pad[1];
            video_setup_bitmap_draw();
            vram_blit(rows[sel], row_area.x, row_area.y + sel * (shell_session.fonts[SHELL_FONT_MENU].glyph_height + 2));
            if ((input & 0x10000000) != 0 && sel > 0)
                --sel;
            if ((input & 0x40000000) != 0 && sel < 8)
                ++sel;
            if ((input & 0x900000) != 0)
            {
                for (idx = 0; idx < 9; ++idx)
                {
                    vram_release(rows[idx], 0);
                }
                vram_release(options_heading, 0);
                options_heading = NULL;
                res_destroy(shell_session.options_model);
                free(res->data);
                tex_forget_src();
                shell_session.options_model = 0;
                memset(res, 0, sizeof(*res));
                return;
            }
        }
    }
}

static uint32 shell_show_difficulty(uint32 active)
{
    SCREEN_CAPTURE *handle;
    uint32 saved;
    VRAM_NODE *allocation;
    FONT *font;
    OBJECT *model0, *model1;
    sint32 y;
    sint32 z;
    uint32 desired;
    uint32 angle;
    uint32 tick;
    uint32 input;
    uint32 val;
    uint32 result;
    FUNCTION_MARKER(0x00008348, "SHELL.DLL");
    XASSERT(game_options.difficulty < 3u);
    handle = scr_capture_create(&shell_options_layout.difficulty_capture, 184, 24, 0);
    saved = game_options.difficulty;
    allocation = vram_allocate(16, 8, 1, 1, 1, 1);
    font = shell_font_create(SHELL_FONT_TITLE, 1);
    font->tint.r = 50;
    font->tint.g = 115;
    font->tint.b = 100;
    font_draw_aligned(font, shell_settings_text.difficulty_title, &shell_options_layout.title, 2, 0, 0);
    font_destroy(font);
    model0 = object_create_hierarchy(shell_session.options_model, 0, &object_base_type, 0);
    model0->model->render_flags = 64;
    y = shell_scene.marker_origin.vy;
    z = shell_scene.marker_origin.vz;
    model0->pos.x = shell_scene.marker_origin.vx;
    model0->pos.y = y;
    model0->pos.z = z;
    object_update_extent(model0);
    object_update_matrix(model0);
    model1 = object_create_hierarchy(shell_session.options_model, 1, &object_base_type, 8);
    desired = ((uint32)(sint8)game_options.difficulty << 12) / 3;
    y = shell_scene.marker_origin.vy;
    z = shell_scene.marker_origin.vz;
    model1->pos.x = shell_scene.marker_origin.vx;
    model1->pos.y = y;
    model1->pos.z = z;
    model1->rot.y = (uint16)desired;
    object_update_extent(model1);
    font = shell_font_create(SHELL_FONT_MENU, 1);
    for (;;)
    {
        font->tint.rgbc = font->tint.rgbc & 0xFF000000 | (active != 0 ? 0x808080 : 0x404040);
        video_draw_solid_rect(&shell_options_layout.difficulty_val, 0);
        val = ((sint8)game_options.difficulty);
        font_draw_aligned(font, shell_settings_text.difficulty[val], &shell_options_layout.difficulty_val, 10, 0, 0);
        if (active != 0)
        {
            font->tint.r = 0;
            font->tint.g = 128;
            font->tint.b = 0;
            font_draw_aligned(font, pad_text_glyph_87, &shell_options_layout.difficulty_val, 8, 0, 0);
            font_draw_aligned(font, pad_text_glyph_88, &shell_options_layout.difficulty_val, 9, 0, 0);
        }
        do
        {
            angle = (uint16)model1->rot.y;
            model1->rot.y = (uint16)(angle + ((sint16)((((uint32)(sint8)game_options.difficulty << 12) / 3 - angle) << 4)) / 256);
            video_swap_buffer();
            tick = game_clock.anim_tick;
            game_clock.anim_tick = ((uint16)(tick + 1));
            object_animate_tree(model1, ((sint16)tick));
            object_update_matrix(model1);
            scr_capture_draw(handle, 0);
            render_object(model1);
            render_object(model0);
            DrawOTag(video_state.ordering + 4095);
            VSync(0);
            DrawSync(0);
            scr_capture_restore(handle);
            input_poll();
            input = input_buttons.pad[0] | input_buttons.pad[1];
        } while ((input & (active != 0 ? 0xA8D00000 : 0x58D00000)) == 0);
        video_setup_bitmap_draw();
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
                shell_restore_footer(4, shell_footer_menu);
                shell_draw_options(0, 2);
            }
            val = (((sint8)game_options.difficulty) + 3u) % 3;
            game_options.difficulty = ((uint8)val);
        }
        else
        {
            audio_start_effect(1, shell_session.sound_bank, (input & 0x8500000) != 0 ? 8 : 0);
            if ((input & 0x50100000) != 0)
            {
                val = 0x08400000;
                break;
            }
            if ((input & 0x8400000) != 0)
            {
                active = 1;
                shell_draw_options(1, 2);
            }
        }
        if ((input & 0x800000) != 0)
        {
            val = 0x00800000;
            break;
        }
    }
    result = scr_capture_destroy(handle, val);
    object_destroy_tree(model0);
    object_destroy_tree(model1);
    result = font_destroy(font);
    return vram_release(allocation, result);
}

static void shell_show_scr_offset(uint32 active)
{
    SCREEN_CAPTURE *handle;
    OBJECT *object;
    FONT *font;
    uint32 saved_x;
    uint32 saved_y;
    sint32 y;
    sint32 z;
    uint32 tick, input, raw, result;
    FUNCTION_MARKER(0x0000A0D4, "SHELL.DLL");
    handle = scr_capture_create(&shell_options_layout.scr_offset_capture, 184, 0xFFFFFFEC, 0);
    object = object_create_hierarchy(shell_session.options_model, 5, &object_base_type, 8);
    font = shell_font_create(SHELL_FONT_TITLE, 1);
    saved_x = (uint8)game_options.scr_x;
    saved_y = (uint8)game_options.scr_y;
    y = shell_scene.scr_origin.vy;
    z = shell_scene.scr_origin.vz;
    object->pos.x = shell_scene.scr_origin.vx;
    object->pos.y = y;
    object->pos.z = z;
    object_update_extent(object);
    font->tint.r = 50;
    font->tint.g = 115;
    font->tint.b = 100;
    font_draw_aligned(font, shell_settings_text.scr_title, &shell_options_layout.title, 2, 0, 0);
    font_destroy(font);
    for (;;)
    {
        video_swap_buffer();
        tick = game_clock.anim_tick;
        game_clock.anim_tick = ((uint16)(tick + 1));
        object_animate_tree(object, ((sint16)tick));
        object->rot.y = (uint16)(object->rot.y + 17);
        object->rot.x = (uint16)(object->rot.x + 13);
        object_update_matrix(object);
        scr_capture_draw(handle, 0);
        render_object(object);
        DrawOTag(video_state.ordering + 4095);
        VSync(0);
        DrawSync(0);
        scr_capture_restore(handle);
        input_poll();
        input = input_buttons.pad[0] | input_buttons.pad[1];
        video_setup_bitmap_draw();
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
                video_draw_solid_rect(&shell_options_layout.scr_offset_notice, 0);
                active = 0;
                shell_restore_footer(4, shell_footer_menu);
                shell_draw_options(0, 6);
            }
        }
        else
        {
            if ((input & 0x50100000) != 0)
                break;
            if ((input & 0x8400000) != 0)
            {
                font = shell_font_create(SHELL_FONT_MENU, 1);
                audio_start_effect(1, shell_session.sound_bank, 8);
                font_draw_aligned(font, shell_menu_text.scr_notice, &shell_options_layout.scr_offset_notice, 2, 0, 0);
                font_destroy(font);
                active = 1;
                shell_draw_options(1, 6);
            }
        }
        if ((input & 0x800000) != 0)
            break;
    }
    result = audio_start_effect(1, shell_session.sound_bank, (input & 0x900000) != 0 ? 8 : 0);
    result = scr_capture_destroy(handle, result);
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

static void shell_show_audio(uint32 active)
{
    SCREEN_CAPTURE *handle;
    OBJECT *object, *child;
    FONT *font;
    uint32 sel = 0, initialized = 0;
    uint32 saved_music, saved_effects, saved_mono, mono;
    sint32 y;
    sint32 z;
    uint32 input;
    uint32 val;
    uint32 result;
    uint32 carrier;
    uint32 angle;
    VECTOR3 pos[3];
    sint32 kind, volume, change;
    char text[32];
    FUNCTION_MARKER(0x000097E0, "SHELL.DLL");
    handle = scr_capture_create(&shell_options_layout.audio_capture, 184, 128, 0);
    object = object_create_hierarchy(shell_session.options_model, 60, &object_base_type, 0);
    saved_music = audio_settings.music_volume;
    saved_mono = audio_settings.mono;
    saved_effects = audio_settings.effects_volume;
    font = shell_font_create(SHELL_FONT_TITLE, 1);
    font->tint.r = 50;
    font->tint.g = 115;
    font->tint.b = 100;
    font_draw_aligned(font, shell_settings_text.audio_title, &shell_options_layout.title, 2, 0, 0);
    font_destroy(font);
    font = shell_font_create(SHELL_FONT_MENU, 1);
    child = object->child;
    while (child != NULL)
    {
        kind = child->id;
        XASSERT(kind >= 0);
        if (kind < 3)
        {
            pos[kind] = child->pos;
            initialized |= 1u << (uint32)kind;
        }
        child = child->next;
    }
    (void)initialized;
    y = shell_scene.audio_origin.vy;
    z = shell_scene.audio_origin.vz;
    object->pos.x = shell_scene.audio_origin.vx;
    object->pos.y = y;
    object->pos.z = z;
    object_update_extent(object);
    object->rot.x = 170;
    for (;;)
    {
        video_setup_bitmap_draw();
        font->tint.r = 128;
        font->tint.g = 128;
        font->tint.b = 128;
        VSync(0);
        video_draw_solid_rect(&shell_options_layout.audio_clear, 0);
        if (active != 0)
        {
            if (sel < 2)
            {
                volume = (sint16)(sel == 0 ? audio_settings.music_volume : audio_settings.effects_volume);
                snprintf(text, sizeof(text), "%i", (100 * volume + 8192) / 16384);
            }
            else
            {
                mono = audio_settings.mono;
                snprintf(text, sizeof(text), "%s", (mono != 0 ? shell_settings_text.mono : shell_settings_text.stereo));
            }
            font_draw_aligned(font, shell_settings_text.audio_label[sel], &shell_options_layout.audio_label, 10, 0, 0);
            draw_centered_text(font, text, &shell_options_layout.audio_val);
            font->tint.r = 0;
            font->tint.g = 128;
            font->tint.b = 0;
            font_draw_aligned(font, pad_text_glyph_87, &shell_options_layout.audio_label, 8, 0, 0);
            font_draw_aligned(font, pad_text_glyph_88, &shell_options_layout.audio_label, 9, 0, 0);
            font_draw_aligned(font, pad_text_glyph_89, &shell_options_layout.audio_val, 2, 0, 0);
            font_draw_aligned(font, pad_text_glyph_8a, &shell_options_layout.audio_val, 6, 0, 0);
        }
        for (;;)
        {
            video_swap_buffer();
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
            scr_capture_draw(handle, 0);
            render_object(object);
            DrawOTag(video_state.ordering + 4095);
            VSync(0);
            DrawSync(0);
            scr_capture_restore(handle);
            input_poll();
            input = input_buttons.pad[0] | input_buttons.pad[1];
            if ((input & 0x50000000) != 0 || active != 0 && sel < 2 && (input & 0x5000) != 0 || (input & 0xA8D00000) != 0)
                break;
        }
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
                shell_restore_footer(4, shell_footer_menu);
                shell_draw_options(0, 5);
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
                break;
            if ((input & 0x8400000) != 0)
            {
                active = 1;
                shell_draw_options(1, 5);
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
            break;
    }
    result = font_destroy(font);
    result = scr_capture_destroy(handle, result);
    object_destroy_tree(object);
}

static uint32 shell_show_pad(uint32 active, uint32 player)
{
    SCREEN_CAPTURE *handle;
    OBJECT *indicator, *pad = NULL, *child;
    MODEL *indicator_model;
    const OBJECT_TEMPLATE *marker = NULL;
    FONT *font, *title_font;
    uint32 type = 0xFFFFFFFF, detected, dual = 0, control_mask = 0;
    const SHELL_CONTROLLER_INFO *type_entry;
    const uint8 *const *options;
    const uint8 *text;
    uint32 option_count;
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
    uint32 angle, result, commit, exit_v0;
    sint32 binding;
    uint64 packed;
    PSX_RECT heading = {224, 48, 416, 56}, range;
    FUNCTION_MARKER(0x000088B4, "SHELL.DLL");
    handle = scr_capture_create(&shell_options_layout.pad_capture, 184, 128, 0);
    indicator = object_create_hierarchy(shell_session.options_model, 86, &object_base_type, 8);
    font = shell_font_create(SHELL_FONT_MENU, 1);
    flags = indicator->flags;
    raw = &input_queue.live[player];
    indicator_model = indicator->model;
    indicator->flags = flags | 0x410;
    indicator_model->render_flags = 0xFFF8;
    for (;;)
    {
        detected = input_pad_type(player);
        if (detected != type || pad_rumble[player].init_state == 2 != dual)
        {
            title_font = shell_font_create(SHELL_FONT_TITLE, 1);
            title_font->tint.r = 50;
            title_font->tint.g = 115;
            title_font->tint.b = 100;
            font->tint.r = 50;
            font->tint.g = 115;
            font->tint.b = 100;
            video_setup_bitmap_draw();
            video_draw_solid_rect(&heading, 0);
            type = input_pad_type(player);
            type_entry = &shell_pads[type];
            font_draw_aligned(title_font, type_entry->title, &heading, 2, 0, 0);
            font_destroy(title_font);
            dual = pad_rumble[player].init_state == 2;
            if (dual != 0)
                font_draw_aligned(font, pad_text_dual_shock_notice, &heading, 6, 0, 0);
            if (pad != NULL)
                object_destroy_tree(pad);
            pad = object_create_hierarchy(shell_session.options_model, type_entry->model, &object_base_type, 0);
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
            marker = object_find_template(pad, sel + 0x8000 & 0xFFFF);
            if (marker != NULL)
                object_attach_template(pad, marker, indicator);
            indicator->rot.x = 0;
            indicator->rot.y = 0;
            indicator->rot.z = 0;
        }
        axis_idx = sel - 16;
        for (;;)
        {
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
            video_swap_buffer();
            scr_capture_draw(handle, 0);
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
            if (active != 0 && calibrating != 0 && sel >= 16)
            {
                range.x = (sint16)(minimum + 64);
                range.y = 222;
                range.w = (sint16)(maximum - minimum);
                range.h = 16;
                sample = raw->axes[axis_idx];
                video_draw_solid_rect(&shell_pad_axis_border, 0xFFFFFF);
                video_draw_solid_rect(&shell_pad_axis_clear, 0);
                video_draw_solid_rect(&range, 0x8000);
                video_draw_line(sample + 64, 222, sample + 64, 238, 0xFF00);
            }
            render_object(pad);
            DrawOTag(video_state.ordering + 4095);
            VSync(0);
            DrawSync(0);
            scr_capture_restore(handle);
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
                        break;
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
                        break;
                    }
                }
            }
            if (input_pad_type(player) != type || pad_rumble[player].init_state == 2 != dual)
                break;
            if (((input_buttons.pad[0] | input_buttons.pad[1]) & 0x50900000) != 0)
                break;
            if ((input_buttons.pad[player] & 0xA8400000) != 0)
                break;
        }
        if (indicator->back != NULL)
            object_detach(indicator);
        input = input_buttons.pad[0] | input_buttons.pad[1];
        audio_start_effect(1, shell_session.sound_bank, ((input & 0x900000) != 0 ? 13 : ((input & 0x8500000) != 0 ? 8 : 0)));
        video_setup_bitmap_draw();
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
                shell_restore_footer(4, shell_footer_menu);
                shell_draw_options(0, player + 3);
            }
        }
        else
        {
            input = input_buttons.pad[0] | input_buttons.pad[1];
            if ((input & 0x50100000) != 0)
            {
                exit_v0 = 0x08400000;
                break;
            }
            if ((input & 0x8400000) != 0)
            {
                active = 1;
                shell_draw_options(1, player + 3);
            }
        }
        if (((input_buttons.pad[0] | input_buttons.pad[1]) & 0x800000) != 0)
        {
            exit_v0 = 0x00800000;
            break;
        }
    }
    result = scr_capture_destroy(handle, exit_v0);
    object_destroy_tree(pad);
    object_destroy_tree(indicator);
    return font_destroy(font);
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

static sint32 shell_show_profile(uint32 mode)
{
    SPRITE_PACKET icons[15], frames[4];
    TEXTURE texs[15], frame_texs[4];
    FONT *font, *caption_font;
    uint32 idx, val, input;
    const SHELL_OPTIONS_RESOURCES *res = &shell_session.options_res;
    uint32 x;
    uint32 y;
    const DVECTOR *pos;
    uint32 locks;
    uint32 progress;
    uint32 badge;
    VRAM_NODE *saved = 0;
    uint32 attempts = 0;
    uint32 repeat = 0, cursor = 0, mask;
    const char *movie;
    sint32 sel = 0, next, code;
    uint8 password[14] = {0};
    char letter[2];
    PSX_RECT rect;
    FUNCTION_MARKER(0x000076C0, "SHELL.DLL");
    font = shell_font_create(SHELL_FONT_TITLE, 1);
    font->tint.r = 50;
    font->tint.g = 115;
    font->tint.b = 100;
    font_draw_aligned(font, shell_menu_text.profile_title, &shell_options_layout.title, 2, 0, 0);
    font_destroy(font);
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
    if ((shell_session.locked_characters & 0x1000) == 0)
    {
        video_draw_solid_rect(&shell_profile_layout.accent[4], 0xC0F9);
        video_draw_solid_rect(&shell_profile_layout.accent[5], 0xC0F9);
    }
    for (idx = 0; idx < 13; ++idx)
    {
        progress = idx < 12 ? campaign_character_progress(idx) : 0;
        badge = progress == 3 ? 3 : 2;
        x = (uint16)shell_profile_layout.icon[idx].vx;
        locks = shell_session.locked_characters;
        frames[badge].spr.p[0].xy.x = (sint16)x;
        y = (uint16)shell_profile_layout.icon[idx].vy;
        frames[badge].spr.p[0].xy.y = (sint16)y;
        if ((locks & 1u << idx) == 0)
        {
            val = texs[(idx == 12 || (sint32)progress >= 2 ? 1 : 0)].clut;
            icons[idx].spr.p[0].attr = (uint16)val;
            DrawPrimNative(&icons[idx], sizeof(icons[idx]));
        }
        if (idx != 12 || (shell_session.locked_characters & 0x1000) == 0)
            DrawPrimNative(&frames[badge], sizeof(frames[badge]));
    }
    if ((shell_session.locked_characters & 0x2000) == 0)
    {
        val = texs[1].clut;
        icons[13].spr.p[0].attr = (uint16)val;
        DrawPrimNative(&icons[13], sizeof(icons[13]));
    }
    if ((shell_session.locked_characters & 0x4000) == 0)
    {
        val = texs[1].clut;
        icons[13].spr.p[0].attr = (uint16)val;
        DrawPrimNative(&icons[14], sizeof(icons[14]));
    }
    for (;;)
    {
        font = shell_font_create(SHELL_FONT_MENU, 1);
        caption_font = shell_font_create(SHELL_FONT_DETAIL, 1);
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
            saved = vram_save_rect(&rect);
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
        for (;;)
        {
            VSync(0);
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
                            break;
                        }
                    }
                }
                else
                    repeat = 0;
                if ((input & 0xF8500000) != 0)
                {
                    repeat = 30;
                    break;
                }
            }
            else if (mode == 1)
            {
                if ((input & 0x8700000) != 0)
                    break;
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
                        break;
                    }
                }
            }
            else if ((input & 0x58500000) != 0)
                break;
            if ((input & 0x800000) != 0)
                break;
        }
        audio_start_effect(1, shell_session.sound_bank, (input & 0x8D00000) != 0 ? 8 : 0);
        font_destroy(font);
        font_destroy(caption_font);
        if (mode == 2)
        {
            video_draw_solid_rect(&shell_profile_layout.password_clear, 0);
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
                    break;
                }
                if (campaign_decode_password(password) != 0)
                {
                    val = game_shell_locked_characters();
                    shell_session.locked_characters = val;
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
                shell_restore_footer(4, shell_footer_profile);
                mode = 1;
            }
            continue;
        }
        if (mode == 1)
        {
            video_draw_solid_rect(&shell_profile_layout.password_clear, 0);
            vram_release(saved, vram_blit(saved, rect.x, rect.y));
            if ((input & 0x8400000) != 0)
            {
                if ((match_state.cheats & 0x10) != 0)
                {
                    for (idx = 0; idx < 12; ++idx)
                    {
                        movie = shell_characters[shell_ending_order[idx]].movie;
                        game_movie_play(movie, 1, 0x840);
                        if (((input_buttons.pad[0] | input_buttons.pad[1]) & 0x08000000) != 0)
                            break;
                    }
                    return -1;
                }
                if (sel < 12 && (sint32)campaign_character_progress(sel) >= 2)
                {
                    movie = shell_characters[(uint32)sel].movie;
                    game_movie_play(movie, 1, 0x8400000);
                    return -1;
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
                shell_restore_footer(3, shell_footer_passcode);
            }
            if ((input & 0x100000) != 0)
            {
                mode = 0;
                shell_restore_footer(4, shell_footer_menu);
                shell_draw_options(0, 0);
            }
            if ((input & 0x800000) != 0)
                break;
            continue;
        }
        if ((input & 0x50900000) != 0)
            break;
        if ((input & 0x8400000) != 0)
        {
            mode = 1;
            shell_restore_footer(4, shell_footer_profile);
            shell_draw_options(1, 0);
        }
    }
    for (idx = 0; idx < 15; ++idx)
    {
        tex_release(&texs[idx]);
    }
    tex_release(&frame_texs[0]);
    tex_release(&frame_texs[1]);
    tex_release(&frame_texs[3]);
    tex_release(&frame_texs[2]);
    return 0;
}

// Registered packet addresses remain valid after the synchronous menu returns
typedef struct SHELL_LOCATION_PACKETS
{
    POLY_G4 masks[4];
    DR_TPAGE pages[2];
} SHELL_LOCATION_PACKETS;

static SHELL_LOCATION_PACKETS *shell_location_packet_storage(void)
{
    static SHELL_LOCATION_PACKETS packets;
    return &packets;
}

uint32 shell_select_location(uint32 excluded)
{
    sint32 oy;
    sint32 oz;
    uint32 bitmap_bytes = 0;
    uint8 *bitmap_data;
    SCREEN_CAPTURE *cursor = NULL;
    SCREEN_CAPTURE *map_frame;
    RESOURCE *asset;
    RESOURCE_DATA data, image;
    FONT *font, *heading;
    uint32 flags, idx;
    uint32 count = 0;
    uint32 locations[10];
    VRAM_NODE *title_frame;
    OBJECT *grp, *globe, *marker;
    uint32 sel = 0;
    uint32 state = 0;
    uint32 pos = 0xFFFF7000;
    sint32 camera_y;
    sint32 camera_z;
    OBJECT *object;
    uint32 input, val, frame;
    const SHELL_LOCATION *location;
    uint32 *ordering;
    sint32 item, step;
    MATRIX matrix;
    VECTOR translation;
    PSX_RECT rect;
    POLY_G4 *packet;
    SHELL_LOCATION_PACKETS *packets = shell_location_packet_storage();
    FUNCTION_MARKER(0x00002BDC, "SHELL.DLL");
    data.data = asset_read_file("Shell\\Locatns.BIN", &data.bytes);
    XASSERT(data.data != NULL);
    asset = res_create_bin(data);
    bitmap_data = asset_read_file("Shell\\Map.bsd", &bitmap_bytes);
    XASSERT(bitmap_data != NULL);
    for (idx = 0; idx < 10; ++idx)
    {
        if (idx >= 2 || (excluded & 1u << (14 - idx)) == 0)
            locations[count++] = idx;
    }
    transition_stop(0);
    SetDispMask(0);
    video_setup_bitmap_disp(1);
    shell_clear_scr();
    video_setup_bitmap_draw();
    bitmap_draw_img(bitmap_data, bitmap_bytes, 0, 0, NULL, 0);
    free(bitmap_data);
    heading = shell_font_create(SHELL_FONT_TITLE, 1);
    heading->tint.r = 124;
    heading->tint.g = 96;
    heading->tint.b = 0;
    font_draw_aligned(heading, shell_menu_text.location_title, &shell_selection_layout.map_title, 0x444A, excluded, 0);
    font_destroy(heading);
    shell_draw_footer(3, shell_footer_map);
    title_frame = vram_save_rect(&shell_selection_layout.map_details);
    map_frame = scr_capture_create(&shell_selection_layout.map_globe, (sint16)((uint16)shell_selection_layout.map_globe.w) / 2, (sint32)(uint32)shell_selection_layout.map_globe.h / 2, 0);
    idx = 0;
    while ((sint32)idx < (sint32)asset->material_count)
    {
        image = asset->material_images[idx];
        XASSERT(image.bytes >= 8);
        memcpy(&flags, image.data + 4, sizeof(flags));
        flags |= 16;
        memcpy(image.data + 4, &flags, sizeof(flags));
        ++idx;
    }
    res_cache_materials(asset);
    font = shell_font_create(SHELL_FONT_MENU, 1);
    matrix_set_identity(&matrix);
    camera_y = shell_scene.map_camera.vy;
    camera_z = shell_scene.map_camera.vz;
    translation.vx = shell_scene.map_camera.vx;
    translation.vy = camera_y;
    translation.vz = camera_z;
    TransMatrix(&matrix, &translation);
    lighting_clear_color();
    lighting_set(1, shell_scene.key_light.v, 0xFFFFFF);
    camera_set(&matrix, 512);
    grp = object_allocate(&object_base_type);
    for (item = -3; item < (sint32)count + 3; ++item)
    {
        idx = locations[(item + count) % count];
        object = object_create_hierarchy(asset, shell_location(idx)->model, &object_base_type, 0);
        object->pos.x = 0;
        object->pos.y = pos;
        object->pos.z = 0xFFFF8000;
        object_update_matrix(object);
        object_append_child(grp, object);
        pos += 12288;
    }
    object_update_extent(grp);
    memset(packets, 0, sizeof(*packets));
    if (!gpu_register_packet_range(packets, sizeof(*packets)))
    {
        XASSERT(0);
    }
    for (idx = 0; idx < 4; ++idx)
    {
        packet = &packets->masks[idx];
        packet->tag = 0x08000000;
        packet->p[0].rgbc.code = 0x3A;
        packet->p[0].rgbc.r = packet->p[0].rgbc.g = packet->p[0].rgbc.b = 255;
        packet->p[1].rgbc.r = packet->p[1].rgbc.g = packet->p[1].rgbc.b = 255;
        packet->p[0].xy.x = (uint16)0;
        packet->p[2].xy.x = (uint16)0;
        packet->p[3].xy.x = (uint16)240;
        packet->p[1].xy.x = (uint16)240;
        val = (idx & 2) != 0 ? 0 : 320;
        packet->p[1].xy.y = (uint16)val;
        packet->p[0].xy.y = (uint16)val;
        val = (idx & 2) != 0 ? 32 : 288;
        packet->p[3].xy.y = (uint16)val;
        packet->p[2].xy.y = (uint16)val;
    }
    packets->pages[0].tag = 0x01000000;
    packets->pages[0].code[0] = 0xE1000640;
    packets->pages[1].tag = 0x01000000;
    packets->pages[1].code[0] = 0xE1000640;
    globe = object_create_hierarchy(asset, 10, &object_base_type, 0);
    oy = shell_scene.map_globe_origin.vy;
    oz = shell_scene.map_globe_origin.vz;
    globe->pos.x = shell_scene.map_globe_origin.vx;
    globe->pos.y = oy;
    globe->pos.z = oz;
    object_update_matrix(globe);
    object_update_extent(globe);
    marker = object_create_hierarchy(asset, 11, &object_base_type, 0);
    memset(marker->pos.v, 0, sizeof(marker->pos.v));
    object_update_matrix(marker);
    object_update_extent(marker);
    font->tint.r = 0;
    font->tint.g = 128;
    font->tint.b = 0;
    font_draw_aligned(font, pad_text_glyph_89, &shell_selection_layout.map_preview, 2, 0, 0);
    font_draw_aligned(font, pad_text_glyph_8a, &shell_selection_layout.map_preview, 6, 0, 0);
    font->tint.r = 128;
    font->tint.g = 128;
    font->tint.b = 128;
    do
    {
        video_swap_buffer();
        if (state == 0)
        {
            location = shell_location(locations[sel]);
            rect.x = location->map_x - 16;
            rect.y = location->map_y - 16;
            rect.w = rect.h = 32;
            cursor = scr_capture_create(&rect, 16, 16, 0xFFFFFFFF);
            video_setup_bitmap_draw();
            state = 1;
            vram_blit(title_frame, shell_selection_layout.map_details.x, shell_selection_layout.map_details.y);
            font_draw_aligned(font, shell_location(locations[sel])->name, &shell_selection_layout.map_details, 2, 0, 0);
            font_draw_aligned(font, shell_location(locations[sel])->region, &shell_selection_layout.map_details, 6, 0, 0);
            marker->rot.y = 0;
        }
        if (state == 1)
        {
            pos = grp->pos.y;
            step = (sint32)((0 - sel) * 12288 - pos) / 16;
            grp->pos.y = pos + step;
            if (step == 0)
                ++state;
            object_update_matrix(grp);
            model_draw_prepare();
            scr_capture_draw(map_frame, 0);
            render_object(globe);
            render_object(grp);
            frame = video_state.ot_buffer_idx;
            ordering = video_state.ordering;
            AddPrim(ordering, &packets->masks[frame]);
            frame = video_state.ot_buffer_idx;
            ordering = video_state.ordering;
            AddPrim(ordering, &packets->masks[frame + 2]);
            frame = video_state.ot_buffer_idx;
            ordering = video_state.ordering;
            AddPrim(ordering, &packets->pages[frame]);
            DrawOTag(video_state.ordering + 4095);
            VSync(0);
            DrawSync(0);
            scr_capture_restore(map_frame);
            video_select_buffer(video_state.ot_buffer_idx);
        }
        marker->rot.y += 64;
        object_update_matrix(marker);
        scr_capture_draw(cursor, 0);
        render_object(marker);
        DrawOTag(video_state.ordering + 4095);
        if (state == 2)
            VSync(0);
        DrawSync(0);
        scr_capture_restore(cursor);
        input_poll();
        SetDispMask(1);
        input = input_buttons.pad[0] | input_buttons.pad[1];
        if ((input & 0x58500000) != 0)
        {
            audio_play_effect(1, shell_session.sound_bank, ((input & 0x50000000) != 0 ? 9 : 0));
            state = 0;
            scr_capture_draw(cursor, 0);
            scr_capture_destroy(cursor, scr_capture_restore(cursor));
            if ((input & 0x40000000) != 0)
            {
                if (++sel == count)
                {
                    sel = 0;
                    grp->pos.y += count * 12288;
                }
            }
            if ((input & 0x10000000) != 0)
            {
                --sel;
                if ((sint32)sel < 0)
                {
                    sel = count - 1;
                    grp->pos.y -= count * 12288;
                }
            }
        }
        SetDispMask(1);
    } while ((input & 0x08500000) == 0);
    val = audio_start_effect(1, shell_session.sound_bank, ((input & 0x08400000) != 0 ? 7 : 0));
    val = vram_release(title_frame, val);
    val = scr_capture_destroy(map_frame, val);
    object_destroy_tree(grp);
    object_destroy_tree(globe);
    object_destroy_tree(marker);
    res_destroy(asset);
    font_destroy(font);
    video_select_buffer(video_state.ot_buffer_idx);
    return locations[sel];
}

void shell_draw_image_rect(const SHELL_IMAGE_SOURCE *asset, uint32 x, uint32 y, const PSX_RECT *dst, uint32 flags)
{
    FUNCTION_MARKER(0x0000DC5C, "SHELL.DLL");
    bitmap_draw_img(asset->data, asset->bytes, x, y, dst, flags);
}

static uint32 credits_rgb15(const uint8 *rgb)
{
    uint32 channel, val = 0, component;
    for (channel = 0; channel < 3; ++channel)
    {
        component = (rgb[channel] + 4u) >> 3;
        if (component > 31)
            component = 31;
        val |= component << (channel * 5);
    }
    return val;
}

static sint32 credits_preview(const PSX_RECT pages[2], VRAM_NODE *const handles[2], uint32 *input)
{
    uint32 pix0, pix1;

    enum
    {
        RGB_BYTES = 230400,
        PIXELS = 76800
    };

    uint8 *storage, *rgb[2];
    uint32 *pix, incoming = 0, pending = 0, slot = 0, i, pad_bits0, pad_bits1;
    XportFmvFrame frame, held;
    PSX_RECT rect;
    sint32 result, have_frame = 0, have_input = 0;
    storage = (uint8 *)malloc(2 * RGB_BYTES + PIXELS * 2);
    if (storage == NULL)
    {
        return 0;
    }
    rgb[0] = storage;
    rgb[1] = storage + RGB_BYTES;
    pix = (uint32 *)(storage + 2 * RGB_BYTES);
    result = xport_fmv_open("DATA/VIDEO/CREDITS.STR");
    if (result <= 0)
    {
        free(storage);
        return 0;
    }
    for (;;)
    {
        result = xport_fmv_next(rgb[incoming], RGB_BYTES, &frame);
        if (result == 0)
        {
            psx_native_poll_events();
            continue;
        }
        if (result != 1)
        {
            break;
        }
        if (frame.width != 320 || frame.height != 240)
        {
            break;
        }
        if (have_frame)
        {
            // The original advance validates its lookahead before returning a page
            if (frame.number < held.number)
                break;
            for (i = 0; i < PIXELS; i += 2)
            {
                pix0 = credits_rgb15(rgb[pending] + i * 3);
                pix1 = credits_rgb15(rgb[pending] + (i + 1) * 3);
                pix[i / 2] = pix0 | pix1 << 16;
            }
            slot = 1 - slot;
            rect = pages[slot];
            LoadImagePSX(&rect, pix);
            vram_blit(handles[slot], 272, 96);
            input_poll();
            pad_bits0 = input_buttons.pad[0];
            pad_bits1 = input_buttons.pad[1];
            *input = pad_bits0 | pad_bits1;
            have_input = 1;
            if ((*input & 0xFFFF0000) != 0)
                break;
        }
        held = frame;
        pending = incoming;
        incoming = 1 - incoming;
        have_frame = 1;
    }
    xport_fmv_close();
    free(storage);
    return have_input;
}

sint32 shell_show_credits(void)
{
    FONT *font;
    VRAM_NODE *handles[2];
    uint32 input = 0;
    uint32 val;
    PSX_RECT pages[2];
    FUNCTION_MARKER(0x0000BFA4, "SHELL.DLL");
    font = shell_font_create(SHELL_FONT_TITLE, 1);
    font->tint.r = 50;
    font->tint.g = 115;
    font->tint.b = 100;
    font_draw_aligned(font, shell_menu_text.credits_title, &shell_options_layout.title, 2, 1, 0);
    font_destroy(font);
    do
    {
        handles[0] = vram_allocate(320, 240, 1, 1, 1, 1);
        handles[1] = vram_allocate(320, 240, 1, 1, 1, 1);
        pages[1].x = handles[1]->area.x;
        pages[0].x = handles[0]->area.x;
        pages[0].y = handles[0]->area.y;
        pages[1].y = handles[1]->area.y;
        pages[0].w = pages[1].w = 320;
        pages[0].h = pages[1].h = 240;
        if (!credits_preview(pages, handles, &input))
        {
            input_poll();
            input = input_buttons.pad[0] | input_buttons.pad[1];
        }
        val = vram_release(handles[0], 0);
        vram_release(handles[1], val);
    } while ((input & 0x58D00000) == 0);
    audio_start_effect(1, shell_session.sound_bank, 0);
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
