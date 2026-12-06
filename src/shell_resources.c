#include <stdlib.h>
#include <string.h>

#include "game_text.h"
#include "game.h"
#include "shell_resources.h"
#include "asset_stream.h"

const PSX_RECT shell_single_opponent_rects[SHELL_SINGLE_OPPONENT_COUNT] = {{16, 20, 224, 75}, {16, 119, 224, 75}, {16, 218, 224, 75}, {16, 317, 224, 75}};

const PSX_RECT shell_cooperative_opponent_rects[SHELL_COOPERATIVE_OPPONENT_COUNT] = {{16, 47, 224, 75}, {16, 183, 224, 75}, {16, 319, 224, 75}};

const PSX_RECT shell_scr_rect = {0, 0, 640, 480};
const PSX_RECT shell_prompt_rect = {192, 376, 256, 32};
const PSX_RECT shell_selection_heading_rect = {288, 204, 368, 32};

const SHELL_SCENE_CONSTANTS shell_scene = {{0, 0, -262144, 0}, {0, 0, -131072, 0}, {67108864, 3078144, 66879488, 0}, {67108864, 3078144, 67108864, 0}, {67108864, 3143680, 67108864, 0}, {67108864, 3078144, 66846720, 0}, {67108864, 3078144, 67043328, 0}, {67108864, 3123200, 67108864, 0}, {0, 0, -32768, 0}, {.v = {0, 0, -4096}}, {.v = {0, 0, -2048}}, {.v = {0, -4096, 0}}};

const SHELL_PLAYER_LAYOUT shell_dual_layout = {{{16, 392, 288, 25}, {336, 392, 288, 25}}, {{32, 142, 256, 25}, {352, 142, 256, 25}}, {{108, 40, 92, 92}, {440, 40, 92, 92}}, {{0, 256, 320, 132}, {320, 256, 320, 132}}, {0x00000821u, 0x00101008u}, {0x00162F9Cu, 0x005E662Eu}};

const SHELL_PLAYER_LAYOUT shell_cooperative_layout = {{{322, 168, 300, 25}, {322, 378, 300, 25}}, {{2, 168, 256, 25}, {2, 378, 256, 25}}, {{78, 63, 92, 92}, {78, 276, 92, 92}}, {{320, 34, 320, 132}, {320, 246, 320, 132}}, {0x00000821u, 0x00101008u}, {0x00162F9Cu, 0x005E662Eu}};

const PSX_RECT shell_cooperative_opponent_clear[2] = {{0, 0, 320, 220}, {0, 220, 320, 220}};

const SHELL_PROFILE_LAYOUT shell_profile_layout = {{{256, 88}, {256, 158}, {256, 228}, {256, 298}, {320, 123}, {320, 263}, {560, 88}, {560, 158}, {560, 228}, {560, 298}, {496, 123}, {496, 263}, {408, 193}, {392, 127}, {392, 267}}, {{-1, -1, -1, -1, 0, 2, 10, 10, 11, 11, 13, 14, -1, 4, 5}, {1, 2, 3, -1, 1, 3, 7, 8, 9, -1, 7, 9, 14, 12, -1}, {4, 4, 5, 5, 13, 14, -1, -1, -1, -1, 6, 8, -1, 10, 11}, {-1, 0, 1, 2, 0, 2, -1, 6, 7, 8, 6, 8, 13, -1, 12}}, {{392, 127, 80, 40}, {392, 267, 80, 40}}, {{372, 146, 16, 2}, {476, 146, 16, 2}, {372, 286, 16, 2}, {476, 286, 16, 2}, {431, 172, 2, 16}, {431, 246, 2, 16}}, {224, 360, 416, 56}};

const SHELL_SELECTION_LAYOUT shell_selection_layout = {{0, 0, 256, 480}, {256, 200, 384, 180}, {0, 380, 256, 32}, {376, 32, 240, 384}, {0, 360, 384, 40}, {376, 64, 240, 320}, {0, 64, 360, 0}, {60, 360, 240, 40}, {360, 360, 280, 40}, {376, 64, 240, 288}, {0, 64, 360, 0}, {96, 0, 64, 25}, {0, 0, 224, 75}, {272, 380, 352, 32}, {256, 40, 368, 32}, {320, 48, 0, 64}};

const SHELL_OPTIONS_LAYOUT shell_options_layout = {{224, 48, 416, 0}, {256, 160, 384, 224}, {256, 112, 384, 240}, {256, 104, 384, 248}, {256, 160, 384, 180}, {224, 360, 416, 48}, {256, 384, 352, 36}, {256, 352, 144, 60}, {400, 352, 224, 60}, {256, 352, 224, 60}, {480, 352, 144, 60}, {224, 384, 416, 36}, {16, 128, 16, 256}, {256, 352, 384, 60}};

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

const SHELL_CONTROLLER_INFO shell_pads[6] = {{pad_text_unplugged, pad_no_actions, NULL, 1u, 0u, 0x00000000u, 36u, 0u}, {pad_text_unsupported_pad, pad_no_actions, NULL, 1u, 0u, 0x00000000u, 36u, 0u}, {pad_text_pad, pad_digital_buttons, NULL, 13u, 0u, 0x0000F1FFu, 22u, 0u}, {pad_text_steering_wheel, pad_wheel_buttons, pad_wheel_axes, 9u, 4u, 0x0007F03Cu, 87u, 3u}, {pad_text_analog_joystick, pad_analog_buttons, pad_analog_axes, 11u, 5u, 0x000FF1FFu, 64u, 4u}, {pad_text_analog_pad, pad_analog_buttons, pad_analog_axes, 11u, 5u, 0x000FF7FFu, 38u, 4u}};

const uint8 *const shell_pad_labels[23] = {pad_text_l2, pad_text_r2, pad_text_l1, pad_text_r1, pad_text_glyph_83, pad_text_glyph_80, pad_text_glyph_82, pad_text_glyph_81, pad_text_select, pad_text_l3, pad_text_r3, pad_text_dual_shock, pad_text_up, pad_text_right, pad_text_down, pad_text_left, pad_text_r_stick_glyph_85, pad_text_r_stick_glyph_84, pad_text_l_stick_glyph_85, pad_text_l_stick_glyph_84, pad_text_wheel, pad_text_right_pedal, pad_text_left_pedal};

const uint8 *const shell_pad_toggle[2] = {pad_text_off, pad_text_on};
const uint32 shell_pad_button_colors[4] = {0x00408040u, 0x00202080u, 0x00804040u, 0x00804080u};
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

const SHELL_SETTINGS_TEXT shell_settings_text = {settings_difficulty_title, {settings_unleaded, settings_super_unleaded, settings_premium_high_octane}, settings_audio_title, {settings_music, settings_sound_effects, settings_mode}, settings_mono, settings_stereo, settings_scr_title};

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
const SHELL_OPTION_ITEM shell_option_items[9] = {{option_text_game_status, SHELL_OPTION_PROFILE}, {option_text_save, SHELL_OPTION_SAVE}, {option_text_difficulty, SHELL_OPTION_DIFFICULTY}, {option_text_pad_1, SHELL_OPTION_CONTROLLER_1}, {option_text_pad_2, SHELL_OPTION_CONTROLLER_2}, {option_text_audio, SHELL_OPTION_AUDIO}, {option_text_scr, SHELL_OPTION_SCREEN}, {option_text_credits, SHELL_OPTION_CREDITS}, {option_text_load, SHELL_OPTION_LOAD}};
const uint8 shell_options_cursor[] = "\177";
const PSX_RECT shell_footer_lines[2] = {{0, 420, 640, 2}, {0, 422, 640, 2}};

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

const SHELL_MENU_TEXT shell_menu_text = {{{menu_text_main_0, SHELL_MENU_SINGLE_PAGE}, {menu_text_main_1, SHELL_MENU_MULTI_PAGE}, {menu_text_main_2, SHELL_MENU_OPTIONS}, {menu_text_main_3, SHELL_MENU_QUEST}, {menu_text_main_4, SHELL_MENU_ARCADE}, {menu_text_main_5, SHELL_MENU_VERSUS}, {menu_text_main_6, SHELL_MENU_COOPERATIVE}}, {menu_text_opponent_0, menu_text_opponent_1, menu_text_opponent_2, menu_text_opponent_3}, menu_text_location_title, menu_text_quest_title, menu_text_player_title, menu_text_enemy_title, {menu_text_dual_title_0, menu_text_dual_title_1}, menu_text_cooperative_title, {menu_text_player_0, menu_text_player_1}, menu_text_waiting, menu_text_credits_title, menu_text_scr_notice, menu_text_profile_title, {menu_text_quest_status_0, menu_text_quest_status_1, menu_text_quest_status_2, menu_text_quest_status_3}};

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

static const SHELL_LOCATION shell_locations[SHELL_LOCATION_COUNT] = {{4u, location_name_0, location_region_0, 138u, 182u, location_path_0}, {1u, location_name_1, location_region_1, 220u, 166u, location_path_1}, {8u, location_name_2, location_region_2, 308u, 276u, location_path_2}, {5u, location_name_3, location_region_3, 172u, 296u, location_path_3}, {0u, location_name_4, location_region_2, 252u, 228u, location_path_4}, {3u, location_name_5, location_region_5, 166u, 224u, location_path_5}, {7u, location_name_6, location_region_6, 84u, 222u, location_path_6}, {6u, location_name_7, location_region_0, 116u, 144u, location_path_7}, {2u, location_name_8, location_region_1, 192u, 186u, location_path_8}, {9u, location_name_9, location_region_9, 270u, 182u, location_path_9}};

const uint8 *const shell_profile_status[4] = {profile_status_0, profile_status_1, profile_status_2, profile_status_3};

const SHELL_LOCATION *shell_location(uint32 idx)
{
    XASSERT(idx < SHELL_LOCATION_COUNT);
    if (idx >= SHELL_LOCATION_COUNT)
        game_fatal("Invalid location index");
    return &shell_locations[idx];
}

void shell_image_table_load(SHELL_IMAGE_TABLE *table, const char *path, uint32 count)
{
    uint32 idx, offset;
    memset(table, 0, sizeof(*table));
    if (count > SHELL_IMAGE_TABLE_CAPACITY)
        game_fatal("Invalid Shell image table count");
    table->data = asset_read_file(path, &table->bytes);
    if (table->data == NULL || table->bytes < 4u + count * 4u)
        game_fatal(path);
    for (idx = 0u; idx < count; ++idx)
    {
        memcpy(&offset, table->data + 4u + idx * 4u, sizeof(offset));
        if (offset > table->bytes)
            game_fatal("Invalid Shell image table offset");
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

const SHELL_CHARACTER_INFO shell_characters[SHELL_CHARACTER_COUNT] = {{chassey_name, "Video\\Chassey.str", chassey_vehicle, 29, 0, 12, 47}, {clyde_name, "Video\\Clyde.str", clyde_vehicle, 25, 1, 20, 26}, {sheila_name, "Video\\Sheila.str", sheila_vehicle, 27, 2, 32, 44}, {torque_name, "Video\\Torque.str", torque_vehicle, 17, 3, 42, 24}, {dave_name, "Video\\Dave.str", dave_vehicle, 21, 4, 36, 24}, {convoy_name, "Video\\Convoy.str", convoy_vehicle, 20, 5, 38, 24}, {loki_name, "Video\\Loki.str", loki_vehicle, 22, 6, 17, 31}, {houston_name, "Video\\Houston3.str", houston_vehicle, 28, 7, 52, 32}, {boogie_name, "Video\\Boogie.str", boogie_vehicle, 19, 8, 36, 23}, {beezwax_name, "Video\\Beezwax.str", beezwax_vehicle, 18, 9, 32, 35}, {molo_name, "Video\\Molo.str", molo_vehicle, 23, 10, 22, 32}, {sid_name, "Video\\Sid.str", sid_vehicle, 24, 11, 67, 17}, {alien_name, "Video\\Chassey.str", alien_vehicle, 26, 255, 24, 31}};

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

static const uint8 shell_cheat_codes[][14] = {{0xA1, 0xA8, 0x5E, 0xA0, 0x40, 0xDA, 0xAA, 0xCB, 0xEB, 0x9F, 0x25, 0x26, 0xA8, 0xDC}, {0xBE, 0xA2, 0x54, 0xA6, 0x57, 0xDA, 0xD8, 0xAC, 0xEE, 0x96, 0x36, 0x2A, 0xB0, 0xD6}, {0xAB, 0xA8, 0x30, 0xA0, 0x5D, 0xD8, 0xB0, 0xBF, 0xEF, 0x92, 0x25, 0x2A, 0xAA, 0xC8}, {0xA5, 0xC7, 0x47, 0xBA, 0x58, 0xD3, 0xD8, 0xA5, 0xF3, 0x83, 0x40, 0x27, 0xAD, 0xCA}, {0xBF, 0xA2, 0x55, 0xD3, 0x55, 0xD3, 0xB4, 0xCB, 0xF1, 0x98, 0x36, 0x2A, 0xA1, 0xDC}, {0xBF, 0xA6, 0x5D, 0xB6, 0x34, 0xDC, 0xB0, 0xAA, 0xEE, 0x96, 0x23, 0x37, 0xA1, 0xDD}, {0xAB, 0xA6, 0x5E, 0xB4, 0x47, 0xBF, 0xB9, 0xA7, 0xF0, 0xF7, 0x28, 0x26, 0xB6, 0xCA},
                                              {0xA5, 0xA9, 0x46, 0xBA, 0x40, 0xDA, 0xD8, 0xBD, 0xF5, 0x84, 0x29, 0x37, 0xAB, 0xDD}, {0xBF, 0xA2, 0x53, 0xA1, 0x51, 0xCB, 0xD8, 0xA7, 0xF3, 0x94, 0x21, 0x2F, 0xA1, 0xDC}, {0xAB, 0xAE, 0x5D, 0xBE, 0x51, 0xBF, 0xBC, 0xAA, 0x9C, 0x80, 0x2F, 0x31, 0xAF, 0xDC}, {0xA8, 0xA2, 0x51, 0xB7, 0x58, 0xC6, 0xD8, 0xA6, 0xF5, 0x84, 0x33, 0x2A, 0xA8, 0xCA}, {0xAF, 0xAF, 0x51, 0xBD, 0x53, 0xDA, 0xD8, 0xA3, 0xF3, 0x82, 0x33, 0x37, 0xAB, 0xC1}, {0xA4, 0xA6, 0x42, 0xB7, 0x51, 0xCC, 0xAC, 0xCB, 0xF3, 0x91, 0x40, 0x22, 0xA8, 0xC3}, {0}};

sint32 shell_find_cheat(const uint8 *password)
{
    uint8 encoded[14];
    const uint8(*table)[14] = shell_cheat_codes;
    uint32 seed = 123, next, idx = 0;
    sint32 compared;
    FUNCTION_MARKER(0x00001958u, "SHELL.DLL");
    for (idx = 0; idx < 14; ++idx)
    {
        seed = 43u * seed + 67u;
        if (password[idx] < 26)
            encoded[idx] = (password[idx] + 65u) ^ seed;
        else
            encoded[idx] = seed ^ 32u;
    }
    if ((*table)[0] == 0)
        return -1;
    idx = 0;
    for (;;)
    {
        compared = memcmp(*table, encoded, 14);
        ++table;
        if (compared == 0)
            return idx;
        next = (*table)[0];
        ++idx;
        if (next == 0)
            return -1;
    }
}

static const uint8 game_glenn_vehicle[] = "Glenn";
static const uint8 game_sand_factory_name[] = "Sand Factory";
static const uint8 game_secret_base_name[] = "Secret Base";

const GAME_CHARACTER_TEXT game_characters[GAME_CHARACTER_COUNT] = {{chassey_name, chassey_vehicle + 4}, {clyde_name, clyde_vehicle + 4}, {sheila_name, sheila_vehicle + 4}, {torque_name, torque_vehicle + 4}, {dave_name, dave_vehicle + 4}, {convoy_name, convoy_vehicle + 4}, {loki_name, game_glenn_vehicle}, {houston_name, houston_vehicle + 4}, {boogie_name, boogie_vehicle + 4}, {beezwax_name, beezwax_vehicle + 4}, {molo_name, molo_vehicle + 4}, {sid_name, sid_vehicle + 4}, {alien_name, alien_vehicle + 4}, {game_sand_factory_name, game_empty_text}, {game_secret_base_name, game_empty_text}};
