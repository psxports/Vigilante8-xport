#ifndef GAME_H
#define GAME_H

#include "psx.h"
#include "asset_stream.h"
#include "effect.h"
#include "projectile.h"
#include "weapon.h"
#include "pickup.h"
#include "fixed_math.h"
#include "audio.h"
#include "dll/shell.h"
#include "input.h"
#include "vehicle.h"
#include "collision.h"
#include "object.h"
#include "level.h"
#include "dll/load.h"
#include "dll/skiresrt.h"
#include "dll/shell.h"
#include "profile.h"
#include "video.h"
#include "results.h"
#include "camera.h"
#include "vram.h"
#include "texture.h"
#include "model.h"
#include "resource.h"
#include "text.h"
#include "pause.h"
#include "hud.h"
#include "scene.h"
#include "transition.h"
#include "navigation.h"
#include "road.h"
#include "road.h"
#include "terrain.h"
#include "font.h"
#include "xport.h"

typedef struct GAME_CLOCK
{
    uint32 sim_tick;
    uint16 anim_tick;
    uint32 vblank_tick;
    uint32 use_vblank_ticks;
    uint32 frame_count;
} GAME_CLOCK;

extern GAME_CLOCK game_clock;

uint32 game_prepare_media(void);
void game_bind_events(void);
void game_step(uint32 elapsed);
uint32 game_difficulty(void);

typedef struct LEVEL_PARAMETERS
{
    uint16 model_scale;
    uint16 weapon_limit;
    uint16 supply_limit;
    uint16 health_limit;
    uint16 reserved[4];
} LEVEL_PARAMETERS;

typedef struct PICKUP_POPULATION
{
    uint32 weapons;
    uint32 supplies;
    uint32 health_spawned;
} PICKUP_POPULATION;

typedef struct LEVEL_BOUNDS
{
    uint32 x_min;
    uint32 x_max;
    uint32 z_min;
    uint32 z_max;
} LEVEL_BOUNDS;

typedef struct GAME_FLOW
{
    uint8 phase;
    uint32 shell_active;
    uint32 special_effect_count;
    LEVEL_PARAMETERS level_parameters;
    LEVEL_BOUNDS level_bounds;
    PICKUP_POPULATION pickups;
    uint8 opponent_spawns[6];
    uint32 npc_ticks;
} GAME_FLOW;

extern GAME_FLOW game_flow;

typedef struct MATCH_STATE
{
    uint8 mode;
    uint8 arena;
    uint8 cars[8];
    uint8 opponent_flags[6];
    uint32 cheats;
    uint8 campaign_stage;
    uint32 gravity;
} MATCH_STATE;

typedef struct MATCH_SETTINGS
{
    uint8 mode;
    uint8 arena;
    uint8 cars[6];
    uint8 opponent_flags[4];
} MATCH_SETTINGS;

extern MATCH_STATE match_state;
extern MATCH_SETTINGS match_saved_settings;

void match_capture_settings(MATCH_SETTINGS *dst);
void match_restore_settings(const MATCH_SETTINGS *src);

typedef struct GAME_OPTIONS
{
    uint8 difficulty;
    sint8 scr_x;
    sint8 scr_y;
    char nickname[PROFILE_NICKNAME_LIMIT + 1];
} GAME_OPTIONS;

extern GAME_OPTIONS game_options;
void options_apply_video(void);

#endif
