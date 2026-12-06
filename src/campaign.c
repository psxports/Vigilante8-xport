#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "object_lifecycle.h"
#include "shell_resources.h"
#include "movie.h"
#include "bitmap.h"
#include "game_diagnostics.h"
#include "psx.h"
#include "xport.h"
#include "psx_gpu.h"
#include "xport_trace.h"
#include "campaign.h"
#include "asset_stream.h"
#include "game.h"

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
    if (offset > campaign_quest.bytes || count > (campaign_quest.bytes - offset) / stride || (offset & (alignment - 1u)) != 0u)
        game_fatal("Invalid campaign data span");
    return campaign_quest.data + offset;
}

static const uint8 *campaign_briefing(uint32 offset)
{
    const uint8 *text = campaign_span(offset, 0u, 1u, 1u);
    uint32 cursor = offset, character, extra;
    while (cursor < campaign_quest.bytes)
    {
        character = campaign_quest.data[cursor++];
        if (character == 0u)
            return text;
        extra = character < 32u ? font_control_skip[character] : 0u;
        if (extra > campaign_quest.bytes - cursor)
            break;
        cursor += extra;
    }
    game_fatal("Unterminated campaign briefing");
    return NULL;
}

void campaign_release(void)
{
    uint32 character;
    FUNCTION_MARKER(0x80012980u, "SLUS_005.10");
    for (character = 0u; character < campaign_quest.character_count; ++character)
        free(campaign_quest.characters[character].stages);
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
    FUNCTION_MARKER(0x800128D4u, "SLUS_005.10");
    campaign_release();
    campaign_quest.data = asset_read_file("Quest.bin", &campaign_quest.bytes);
    if (campaign_quest.data == NULL || campaign_quest.bytes < 4u)
        game_fatal("Invalid campaign file");
    header = (const uint32 *)campaign_quest.data;
    campaign_quest.character_count = header[0];
    campaign_span(4u, campaign_quest.character_count, 8u, 4u);
    if (campaign_quest.character_count > sizeof(campaign_progress.stage_bits))
        game_fatal("Invalid campaign character count");
    campaign_quest.characters = calloc(campaign_quest.character_count, sizeof(*campaign_quest.characters));
    if (campaign_quest.character_count != 0u && campaign_quest.characters == NULL)
        game_fatal("Cannot allocate campaign characters");
    for (i = 0u; i < campaign_quest.character_count; ++i)
    {
        character = &campaign_quest.characters[i];
        character->stage_count = header[1u + i * 2u];
        recs = campaign_span(header[2u + i * 2u], character->stage_count, sizeof(*recs), 4u);
        character->stages = calloc(character->stage_count, sizeof(*character->stages));
        if (character->stage_count != 0u && character->stages == NULL)
            game_fatal("Cannot allocate campaign stages");
        for (j = 0u; j < character->stage_count; ++j)
        {
            stage = &character->stages[j];
            stage->arena = recs[j].arena;
            stage->loading_variant = recs[j].loading_variant;
            stage->objective_id_min = recs[j].objective_id_min;
            stage->objective_id_max = recs[j].objective_id_max;
            stage->spawn_count = recs[j].spawn_count;
            stage->spawns = campaign_span(recs[j].spawns_offset, stage->spawn_count, sizeof(*stage->spawns), 2u);
            stage->briefing = campaign_briefing(recs[j].briefing_offset);
        }
    }
}

const CAMPAIGN_CHARACTER *campaign_character(uint32 character)
{
    XASSERT(character < campaign_quest.character_count);
    if (character >= campaign_quest.character_count)
        game_fatal("Invalid campaign character");
    return &campaign_quest.characters[character];
}

const CAMPAIGN_STAGE *campaign_stage(uint32 character, uint32 stage)
{
    const CAMPAIGN_CHARACTER *route = campaign_character(character);
    XASSERT(stage < route->stage_count);
    if (stage >= route->stage_count)
        game_fatal("Invalid campaign stage");
    return &route->stages[stage];
}

static uint8 *campaign_encode_password(uint8 *rec)
{
    uint64 packed = 0u, remaining;
    uint32 idx, sum = 0u, checksum, rng_hi, rng_lo;
    FUNCTION_MARKER(0x000014D0u, "SHELL.DLL");
    for (idx = 0u; idx < 12u; ++idx)
        packed = (packed << 5u) | campaign_progress.stage_bits[idx];
    remaining = packed;
    for (idx = 0u; idx < 13u; ++idx)
    {
        sum += (uint32)(remaining % 26u);
        remaining /= 26u;
    }
    checksum = sum % 26u;
    random_seed(0x31415926u);
    for (idx = 0u; idx < checksum; ++idx)
        (void)random_next();
    rng_hi = random_next_word() >> 3u;
    rng_lo = random_next_word();
    packed ^= ((uint64)rng_hi << 32u) | rng_lo;
    rec[0] = (uint8)checksum;
    for (idx = 1u; idx < 14u; ++idx)
    {
        rec[idx] = (uint8)(packed % 26u);
        packed /= 26u;
    }
    return rec;
}

void campaign_prepare_results(void)
{
    uint32 prev, character, flags, stage, changed, val;
    FUNCTION_MARKER(0x0000C690u, "SHELL.DLL");
    prev = game_shell_locked_characters();
    character = ((sint8)match_state.cars[0]);
    flags = campaign_progress.stage_bits[character];
    stage = ((sint8)match_state.campaign_stage);
    val = 31u - shell_lzc(flags);
    if (stage == val)
    {
        stage = ((sint8)match_state.campaign_stage);
        val = (flags & ~(1u << (stage & 31u))) | (2u << (stage & 31u));
        campaign_progress.stage_bits[character] = (uint8)(val);
    }
    campaign_encode_password(campaign_progress.password[0]);
    stage = ((sint8)match_state.campaign_stage);
    val = campaign_progress.stage_bits[character] | (1u << (stage & 31u));
    campaign_progress.stage_bits[character] = (uint8)(val);
    campaign_encode_password(campaign_progress.password[1]);
    changed = prev ^ game_shell_locked_characters();
    val = 31u - shell_lzc(changed);
    match_result.unlocked_car = val;
    campaign_progress.stage_bits[character] = (uint8)(flags);
}

uint32 campaign_decode_password(const uint8 *password)
{
    uint64 packed = 0, working;
    uint32 checksum, rng_hi, rng_lo, sum = 0;
    uint8 progress[12];
    sint32 idx;
    FUNCTION_MARKER(0x00001704u, "SHELL.DLL");
    for (idx = 13; idx > 0; --idx)
    {
        if (password[idx] >= 26)
            return 0;
        packed = packed * 26 + password[idx];
    }
    checksum = password[0];
    random_seed(0x31415926u);
    while (checksum != 0)
    {
        (void)random_next();
        --checksum;
    }
    rng_hi = random_next_word();
    rng_lo = random_next_word();
    packed ^= ((uint64)(rng_hi >> 3) << 32) | rng_lo;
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

static uint32 campaign_count_target(OBJECT_NODE *node, void *context)
{
    OBJECT *object = node->object;
    uint32 *counts = context;
    uint32 count;
    sint32 kind;
    FUNCTION_MARKER(0x80022044, "SLUS_005.10");
    if (object->kind != 0)
        return 0;
    kind = object->id;
    if (kind < campaign_target_range.min)
        return 0;
    if (campaign_target_range.max < kind)
        return 0;
    count = counts[0];
    counts[0] = count + 1;
    if (object_find_effect_template(object) == 0)
    {
        count = counts[1];
        counts[1] = count + 1;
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
    FUNCTION_MARKER(0x00001294u, "SHELL.DLL");
    progress = campaign_progress.stage_bits[character];
    shift = campaign_character(character)->stage_count & 31u;
    result = progress >= 2u;
    result += (sint32)progress >= (sint32)(1u << shift);
    result += progress == (2u << shift) - 1u;
    return result;
}
