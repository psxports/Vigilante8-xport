#ifndef VEHICLE_H
#define VEHICLE_H

#include "vehicle_physics.h"
#include "vehicle_tuning.h"
#include "navigation.h"
#include "campaign.h"
#include "object_callback.h"

typedef struct FOLLOW_CAMERA FOLLOW_CAMERA;

enum VEHICLE_AI_STATE
{
    VEHICLE_AI_IDLE,
    VEHICLE_AI_DRIVE_STRAIGHT,
    VEHICLE_AI_PURSUE_TARGET,
    VEHICLE_AI_SEEK_RESOURCE,
    VEHICLE_AI_FIRE_PRIMARY,
    VEHICLE_AI_COUNT
};

enum VEHICLE_NODE
{
    VEHICLE_NODE_BODY_0,
    VEHICLE_NODE_BODY_1,
    VEHICLE_NODE_BODY_2,
    VEHICLE_NODE_WEAPON_MOUNT,
    VEHICLE_NODE_WHEEL_0,
    VEHICLE_NODE_WHEEL_1,
    VEHICLE_NODE_WHEEL_2,
    VEHICLE_NODE_WHEEL_3,
    VEHICLE_NODE_PRIMARY_WEAPON,
    VEHICLE_NODE_WEAPON_0,
    VEHICLE_NODE_WEAPON_1,
    VEHICLE_NODE_WEAPON_2,
    VEHICLE_NODE_COUNT
};

enum VEHICLE_TIMER
{
    VEHICLE_TIMER_0,
    VEHICLE_TIMER_VULNERABILITY,
    VEHICLE_TIMER_POSITION,
    VEHICLE_TIMER_COUNT
};

typedef struct VEHICLE_CONTROLS
{
    sint16 steering, throttle, steering_base, steering_speed;
    uint16 throttle_limit, special_cooldown, ai_sound_timer;
    sint8 gear;
    uint8 sel_weapon, drag;
    sint8 burnout_count;
    uint8 combo_timer;
    sint8 combo_target_id;
    uint8 combo_weapon_template, combo_count, combo_total, totaled_count;
    uint16 target_lock_timer, death_timer;
} VEHICLE_CONTROLS;

struct VEHICLE
{
    RIGID_OBJECT rigid;
    sint32 speed;
    VEHICLE_CONTROLS controls;
    NAV_PATH_STATE navigation;
    uint8 variant, aux_kind, aux_voice;
    uint16 engine_pitch;
    sint16 engine_gain;
    sint32 ground_offset, air_drag;
    FOLLOW_CAMERA *camera;
    OBJECT_REF target;
    sint16 target_id;
    OBJECT *nodes[VEHICLE_NODE_COUNT];
    uint16 timer[VEHICLE_TIMER_COUNT];
};

extern const OBJECT_TYPE vehicle_type;
extern const OBJECT_HANDLER vehicle_handler;
extern const OBJECT_FACTORY main_saucer_1_factory;
extern const OBJECT_HANDLER main_saucer_1_handler;

extern const OBJECT_HANDLER vehicle_wreck_handler;
extern const OBJECT_HANDLER weapon_pickup_handler;
void vehicle_destroy(VEHICLE *object);
void vehicle_announce_destroyed(VEHICLE *object);
void vehicle_restore_handler(VEHICLE *object);
void vehicle_update_auto_target(VEHICLE *object, uint32 clear);

VEHICLE *vehicle_spawn_campaign(const CAMPAIGN_SPAWN *spawn);
VEHICLE *vehicle_spawn_by_id(sint32 id);
uint32 vehicle_set_health(VEHICLE *object, uint32 val);

uint32 vehicle_spawn_opponents(void);
uint32 vehicle_play_voice(const VEHICLE *object);

VEHICLE *vehicle_create_from_variant(uint32 idx);
VEHICLE *vehicle_spawn_src(OBJECT *src, sint32 kind);

void vehicle_start_damage_smoke(VEHICLE *object);
void vehicle_show_shield(VEHICLE *object);

void vehicle_remove_weapon(VEHICLE *object, uint32 slot);
void vehicle_remove_equipped_weapon(OBJECT *weapon);
void vehicle_equip_weapon(VEHICLE *object, OBJECT *weapon);

void vehicle_give_initial_weapons(VEHICLE *object, uint32 mask);

uint32 vehicle_stun(VEHICLE *object);

void vehicle_message(char *message, uint32 count);
uint32 vehicle_schedule_ai(void);

#endif
