#ifndef CAMPAIGN_H
#define CAMPAIGN_H

#include "xport.h"

typedef struct CAMPAIGN_PROGRESS
{
    uint8 stage_bits[12];
    uint8 password[2][14];
} CAMPAIGN_PROGRESS;

extern CAMPAIGN_PROGRESS campaign_progress;

typedef struct CAMPAIGN_SPAWN
{
    sint8 kind;
    uint8 flags;
    sint16 id;
    uint16 health;
} CAMPAIGN_SPAWN;

typedef struct CAMPAIGN_STAGE
{
    uint8 arena;
    uint8 loading_variant;
    sint16 objective_id_min;
    sint16 objective_id_max;
    uint16 spawn_count;
    const CAMPAIGN_SPAWN *spawns;
    const uint8 *briefing;
} CAMPAIGN_STAGE;

typedef struct CAMPAIGN_CHARACTER
{
    uint32 stage_count;
    CAMPAIGN_STAGE *stages;
} CAMPAIGN_CHARACTER;

typedef struct CAMPAIGN_TARGET_RANGE
{
    sint16 min;
    sint16 max;
} CAMPAIGN_TARGET_RANGE;

extern CAMPAIGN_SPAWN campaign_pending_spawn;
extern CAMPAIGN_TARGET_RANGE campaign_target_range;

void campaign_load(void);
void campaign_release(void);
const CAMPAIGN_CHARACTER *campaign_character(uint32 character);
const CAMPAIGN_STAGE *campaign_stage(uint32 character, uint32 stage);

uint32 campaign_target_threshold_met(void);
void campaign_prepare_results(void);
uint32 campaign_decode_password(const uint8 *password);

uint32 campaign_character_progress(uint32 character);

#endif
