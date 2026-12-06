#ifndef GAME_FLOW_H
#define GAME_FLOW_H

#include "xport.h"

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

#endif
