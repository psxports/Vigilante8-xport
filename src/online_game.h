#ifndef ONLINE_GAME_H
#define ONLINE_GAME_H

#include "online.h"

#if USE_NET
enum
{
    ONLINE_GAME_HISTORY = 256,
    ONLINE_GAME_HEADER = 260 + NET_ROOM_MEMBER_LIMIT * 8,
    ONLINE_GAME_DEPARTED = NET_SESSION_CAPACITY + 1,
    ONLINE_GAME_RESPAWN = FIELD_RATE * 3
};

typedef struct ONLINE_DEATHMATCH
{
    sint32 frags[NET_SESSION_CAPACITY];
    uint32 killers[NET_SESSION_CAPACITY];
    uint32 killer_tokens[NET_SESSION_CAPACITY], cooldown[NET_SESSION_CAPACITY];
    uint32 dead, elapsed, phase, winner;
} ONLINE_DEATHMATCH;

typedef struct ONLINE_SCORE
{
    uint32 token;
    sint32 frags;
} ONLINE_SCORE;

typedef struct VEHICLE VEHICLE;
typedef struct OBJECT OBJECT;
sint32 online_game_begin(NET_SESSION *session);
sint32 online_game_active(void);
sint32 online_game_replaying(void);
sint32 online_game_replay(const PLAYER_COMMAND commands[NET_SESSION_CAPACITY]);
uint32 online_game_capture(uint8 *data, uint32 capacity);
sint32 online_game_correct(const NET_SESSION_STATE *state);
uint32 online_game_resources(void);
sint32 online_game_spawn(void);
sint32 online_game_respawn(uint32 slot);
void online_game_respawns(void);
void online_game_camera(void);
void online_game_smooth(const OBJECT *object, float *position);
sint32 online_game_loaded(void);
sint32 online_game_prepared(void);
sint32 online_game_sync(void);
void online_game_members(void);
VEHICLE *online_game_actor(uint32 slot);
VEHICLE *online_game_target(const OBJECT *origin);
void online_game_tick(void);
void online_game_complete(void);
const ONLINE_DEATHMATCH *online_game_result(void);
const char *online_game_name(uint32 slot);
const char *online_game_nameplate(uint32 slot);
sint32 online_game_return_ready(void);
sint32 online_game_return_requested(void);
sint32 online_game_overlay(void);
void online_game_draw(uint32 *ordering);
void online_game_hit(VEHICLE *vehicle, const OBJECT *source);
void online_game_rules(void);
void online_game_untarget(VEHICLE *vehicle);
void online_game_death(VEHICLE *vehicle);
void online_game_end(void);
#endif
#endif
