#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "level.h"
#include "game.h"
#include "xport_trace.h"
#include "dll/shell.h"
#include "movie.h"
#include "psx_gpu.h"
#include "dll/skiresrt.h"
#include "object.h"
#include "psx.h"
#include "xport.h"
#include "asset_stream.h"
#include "video.h"

static LEVEL_AREA area_head, area_tail;

#if USE_NET
static LEVEL_AREA *area_sources;
static uint32 area_source_count;

LEVEL_AREA_VIEW level_area_view(void)
{
    return (LEVEL_AREA_VIEW){&area_head, &area_tail, area_source_count};
}

LEVEL_AREA *level_area_source(uint32 source)
{
    LEVEL_AREA *area = area_sources;
    while (area != NULL)
    {
        if (area->net_source == source)
            return area;
        area = area->net_next;
    }
    return NULL;
}
#endif

void level_area_remove(LEVEL_AREA *area)
{
    LEVEL_AREA *prev = area->prev, *next = area->next;
    next->prev = prev;
    prev->next = next;
#if USE_NET
    area->next = area->prev = NULL;
#else
    free(area);
#endif
}

void level_areas_reset(void)
{
    area_head.next = &area_tail;
    area_head.prev = NULL;
    area_tail.next = NULL;
    area_tail.prev = &area_head;
#if USE_NET
    area_sources = NULL;
    area_source_count = 0;
#endif
}

void level_areas_release(void)
{
    LEVEL_AREA *area, *next;
#if USE_NET
    area = area_sources;
    while (area != NULL)
    {
        next = area->net_next;
        free(area);
        area = next;
    }
    level_areas_reset();
#else
    while (area_tail.prev != &area_head)
    {
        area = area_head.next;
        next = area->next;
        next->prev = &area_head;
        area_head.next = next;
        free(area);
    }
#endif
}

void level_area_load(const uint8 *src, uint32 bytes)
{
    uint16 words[7];
    uint32 i;
    LEVEL_AREA *area, *prev;
    FUNCTION_MARKER(0x0000063C, "LOAD.DLL");
    XASSERT(bytes >= sizeof(words));
    area = malloc(sizeof(*area));
    XASSERT(area != NULL);
#if USE_NET
    area->net_source = ++area_source_count;
    area->net_next = area_sources;
    area_sources = area;
#endif
    for (i = 0; i < 7; ++i)
    {
        words[i] = src[i * 2] << 8 | src[i * 2 + 1];
    }
    area->rect.x = words[0];
    area->rect.y = words[1];
    area->rect.w = words[2] - words[0] + 1;
    area->rect.h = words[3] - words[1] + 1;
    area->code = words[5];
    area->id = words[6];
    prev = area_tail.prev;
    area_tail.prev = area;
    prev->next = area;
    area->prev = prev;
    area->next = &area_tail;
}

LEVEL_AREA *level_area_find(sint32 id)
{
    LEVEL_AREA *node = area_head.next, *next = node->next;
    FUNCTION_MARKER(0x8001FD9C, "SLUS_005.10");
    while (next != NULL)
    {
        if (node->id == id)
            return node;
        node = next;
        next = node->next;
    }
    return NULL;
}

LEVEL_AREA *level_area_at(uint32 x, uint32 z)
{
    LEVEL_AREA *node = area_head.next, *next = node->next;
    FUNCTION_MARKER(0x8001FD08, "SLUS_005.10");
    x >>= 16;
    z >>= 16;
    while (next != NULL)
    {
        if (x >= (uint32)node->rect.x)
        {
            if (z >= (uint32)node->rect.y)
            {
                if (x <= (uint32)node->rect.x + node->rect.w)
                {
                    if (z <= (uint32)node->rect.y + node->rect.h)
                        return node;
                }
            }
        }
        node = next;
        next = node->next;
    }
    return NULL;
}

LEVEL_OBJECTS level_objects;
const OBJECT_TYPE level_light_type = {sizeof(LEVEL_LIGHT), NULL};

uint32 vehicle_set_health(VEHICLE *object, uint32 val)
{
    uint32 idx;
    OBJECT *part;
    FUNCTION_MARKER(0x8002E604, "SLUS_005.10");
    object->rigid.object.attrib = val;
    object->rigid.object.counter = val;
    for (idx = 0; idx < 3; ++idx)
    {
        part = object->nodes[VEHICLE_NODE_BODY_0 + idx];
        if (part != NULL)
            part->counter = val;
    }
    return 0;
}

OBJECT *object_src_find_nearest(const sint32 *pos)
{
    OBJECT_NODE *cur = object_srcs.head.next, *next = cur->next;
    OBJECT *object;
    VECTOR3 src_pos, dst_pos;
    uint32 best = 0xFFFFFFFF, distance;
    OBJECT *result = NULL;
    FUNCTION_MARKER(0x80021DB0, "SLUS_005.10");
    while (next != 0)
    {
        object = cur->object;
        if ((uint16)object->id - 1 < 31u)
        {
            memcpy(src_pos.v, pos, sizeof(src_pos.v));
            dst_pos = object->pos;
            distance = vector_distance(&src_pos, &dst_pos);
            if (distance < best)
            {
                best = distance;
                result = object;
            }
        }
        cur = next;
        next = cur->next;
    }
    return result;
}

VEHICLE *vehicle_spawn_campaign(const CAMPAIGN_SPAWN *spawn)
{
    OBJECT *src;
    VEHICLE *object;
    uint32 selector;
    sint32 identifier, kind;
    FUNCTION_MARKER(0x80021F30, "SLUS_005.10");
    identifier = spawn->id;
    if (identifier != 0)
        src = object_list_get_id_first(&object_srcs, identifier);
    else
        src = object_src_find_nearest(level_objects.player[PLAYER_SLOT_0]->rigid.object.matrix.t);
    if (src == 0)
        return 0;
    src->counter = spawn->health;
    kind = spawn->kind;
    if (kind < 0)
    {
        selector = ~kind;
        XASSERT(selector < sizeof(match_state.cars));
        kind = (sint8)match_state.cars[selector];
    }
    object = vehicle_spawn_src(src, kind);
    object->rigid.object.flags |= (uint32)spawn->flags << 24;
    return object;
}

VEHICLE *vehicle_spawn_by_id(sint32 identifier)
{
    OBJECT *src;
    FUNCTION_MARKER(0x80021FD8, "SLUS_005.10");
    src = object_list_get_id_first(&object_srcs, identifier);
    if (src == 0)
        return 0;
    return vehicle_spawn_src(src, ((sint8)match_state.cars[(identifier < 0 ? ~(uint32)identifier : identifier + 1u)]));
}

uint32 audio_vehicle_effect(const VEHICLE *owner, uint32 voice, const SOUND_BANK *bank, uint32 sample)
{
#if USE_NET
    if (input_players_active() && input_local_port(~(uint32)owner->rigid.object.id) != 0)
    {
        if (bank == audio_playback.main_bank && sample == 21)
            return 0;
        return audio_start_voice_at_point(voice, bank, sample, owner->rigid.object.matrix.t);
    }
#else
    (void)owner;
#endif
    return audio_start_effect(voice, bank, sample);
}

#if USE_NET
static uint32 online_stereo_volume(const VECTOR3 *vector, uint32 len, sint32 volume)
{
    sint32 pan = len ? (sint32)((sint64)vector->x * 4096 / len) : 0;
    if (pan < -4096)
        pan = -4096;
    if (pan > 4096)
        pan = 4096;
    uint32 left = (uint32)((4096 - pan) * volume / 8192);
    uint32 right = (uint32)((4096 + pan) * volume / 8192);
    return left | (right << 16);
}
#endif

static sint32 load_sound_attenuation(uint32 len)
{
    return (sint32)((uint32)((sint16)audio_settings.effects_volume) << 9) / ((sint32)(len + 0x200000) / 4096);
}

static sint32 pos_volume_mono(const VECTOR3 *vector)
{
    FUNCTION_MARKER(0x800445B8, "SLUS_005.10");
    return (sint16)load_sound_attenuation(vector_len(vector));
}

static uint32 pos_volume_stereo(const VECTOR3 *vector)
{
    FUNCTION_MARKER(0x80044600, "SLUS_005.10");
    uint32 len = vector_len(vector);
    sint32 volume = load_sound_attenuation(len);
    sint32 shift;
    sint32 pan = 0;
#if USE_NET
    if (input_players_active())
        return online_stereo_volume(vector, len, volume);
#endif
    xport_gte_write_data(30, len);
    shift = xport_gte_read_data(31) - 1;
    if (shift > 12)
        shift = 12;
    if (len != 0)
        pan = (sint32)((uint32)vector->x << (shift & 31u)) / ((sint32)len >> (12u - shift & 31));
    return (sint32)((4096 - (uint32)pan) * volume) / 8192 | (uint32)((sint32)(((uint32)pan + 4096) * volume) / 8192) << 16;
}

uint32 audio_pos_volume(const sint32 *pos)
{
    VECTOR3 t0, t1;
    sint32 left, right, limit;
    uint32 mono;
    FUNCTION_MARKER(0x800446DC, "SLUS_005.10");
    matrix_transform_long(&camera_view.view, pos, t0.v);
    if (video_state.split_layout == 0)
    {
        if (audio_settings.mono == 0)
            return pos_volume_stereo(&t0);
        left = pos_volume_mono(&t0);
        return ((uint32)left << 16) + left;
    }
    matrix_transform_long(&camera_view.saved_view[0], pos, t1.v);
    mono = audio_settings.mono;
    left = pos_volume_mono(&t0);
    right = pos_volume_mono(&t1);
    if (mono != 0)
    {
        limit = (sint16)audio_settings.effects_volume;
        if (left + right < limit)
            limit = left + right;
        return ((uint32)limit << 16) + limit;
    }
    return (uint32)left << 16 | right;
}

void audio_play_at_point(uint32 voice, const SOUND_BANK *bank, uint32 sample, const sint32 *pos)
{
    FUNCTION_MARKER(0x8004483C, "SLUS_005.10");
    audio_play_voice(voice, bank, sample, audio_pos_volume(pos));
}

static sint32 loop_volume_mono(const VECTOR3 *vector)
{
    sint32 delta;
    sint32 product;
    FUNCTION_MARKER(0x80044890, "SLUS_005.10");
    delta = 0x200000 - vector_len(vector);
    if (delta < 0)
        return 0;
    product = (delta >> 12) * (uint32)((sint16)audio_settings.effects_volume);
    if (product < 0)
        product += 511;
    return (sint32)((uint32)product << 7) >> 16;
}

static uint32 loop_volume_stereo(const VECTOR3 *vector)
{
    sint32 len;
    sint32 volume;
    sint32 pan;
    FUNCTION_MARKER(0x800448EC, "SLUS_005.10");
    len = vector_len(vector);
    if (len > 0x1FFFFF)
        return 0;
    volume = (sint32)((sint32)(0x200000u - len) / 4096 * (uint32)((sint16)audio_settings.effects_volume)) / 512;
#if USE_NET
    if (input_players_active())
        return online_stereo_volume(vector, len, volume);
#endif
    pan = len != 0 ? (vector->x * 4096 / len) : 0;
    return (sint32)((4096 - (uint32)pan) * volume) / 8192 | (uint32)((sint32)(((uint32)pan + 4096) * volume) / 8192) << 16;
}

uint32 audio_loop_volume(const sint32 *pos)
{
    VECTOR3 t0, t1;
    sint32 left, right, limit;
    FUNCTION_MARKER(0x800449BC, "SLUS_005.10");
    matrix_transform_long(&camera_view.view, pos, t0.v);
    if (video_state.split_layout == 0)
    {
        if (audio_settings.mono == 0)
            return loop_volume_stereo(&t0);
        left = loop_volume_mono(&t0);
        return ((uint32)left << 16) + left;
    }
    matrix_transform_long(&camera_view.saved_view[0], pos, t1.v);
    if (audio_settings.mono != 0)
    {
        left = loop_volume_mono(&t0);
        right = loop_volume_mono(&t1);
        limit = (sint16)audio_settings.effects_volume;
        if (left + right < limit)
            limit = left + right;
        return ((uint32)limit << 16) + limit;
    }
    left = loop_volume_mono(&t0);
    return (uint32)left << 16 | loop_volume_mono(&t1);
}

uint32 audio_start_voice_at_point(uint32 voice, const SOUND_BANK *bank, uint32 sample, const sint32 *point)
{
    uint32 volume;
    FUNCTION_MARKER(0x800447E8, "SLUS_005.10");
    volume = audio_pos_volume(point);
    return audio_start_voice(voice, bank, sample, volume, volume);
}

static uint32 swap_word_bytes(uint32 val)
{
    return val >> 24 | val >> 8 & 0xFF00 | val << 8 & 0xFF0000 | val << 24;
}

void level_prepare_res(uint32 mask)
{
    uint32 output = 0;
    uint8 *allocation;
    uint32 header[2], remaining = 0;
    FUNCTION_MARKER(0x800227A4, "SLUS_005.10");
    object_lists_reset();
    memcpy(game_flow.opponent_spawns, match_state.opponent_flags, sizeof(game_flow.opponent_spawns));
    level_areas_reset();
    level_objects.sun_lens_flare = NULL;
    memset(res_library, 0, sizeof(res_library));
    mask &= 0xFFFF;
    if (mask != 0)
    {
        asset_open_stream("Common.exp");
        asset_read_chunk(header, &remaining);
        remaining = header[1];
        do
        {
            allocation = asset_read_chunk(header, &remaining);
            if (allocation != 0)
                free(allocation);
            else if (swap_word_bytes(header[0]) == 0x584F4246)
            {
                if ((mask & 1) != 0)
                    res_library[output] = res_read_stream(header[1], 0);
                else
                    asset_seek_stream(header[1], 1);
                ++output;
                mask >>= 1;
            }
        } while (mask != 0);
        asset_close_stream();
    }
    level_objects.player[PLAYER_SLOT_1] = NULL;
    level_objects.player[PLAYER_SLOT_0] = NULL;
    level_objects.controller = NULL;
    navigation_release_map();
    level_objects.destruction_capacity = 0;
    level_objects.destruction_progress = 0;
    game_flow.special_effect_count = 0;
    game_flow.pickups.health_spawned = 0;
    game_flow.pickups.supplies = 0;
    game_flow.pickups.weapons = 0;
}

uint32 level_release(void)
{
    RESOURCE *res;
    OBJECT_NODE *node;
    sint32 idx;
    FUNCTION_MARKER(0x80022A1C, "SLUS_005.10");
    object_destroy_tree(level_objects.sun_lens_flare);
    OBJECT *controller = level_objects.controller;
    if (controller != NULL)
        object_dispose(object_deactivate(controller));
    navigation_release_map();
    object_list_release(&object_srcs);
    object_list_release(&object_active);
    object_tree_release(object_tree);
    object_tree = NULL;
    while (object_scheduled.tail.prev != &object_scheduled.head)
    {
        node = object_scheduled.head.next;
        object_free_active(node->object);
    }
    level_areas_release();
    if (res_library[17] == res_library[16])
        res_library[17] = NULL;
    idx = 0;
    do
    {
        res = res_library[idx];
        if (res != NULL)
            res_destroy(res);
        ++idx;
    } while (idx < RESOURCE_LIBRARY_CAPACITY);
    return tex_release(&fallback_tex);
}

uint32 xport_libsnd_sequence_call(uint32 target, uint32 argc, const uint32 *arguments)
{
    XASSERT(0);
    return 0;
}

void level_enter(const char *message, const uint8 *text, uint32 flags)
{
    OBJECT *object;
    FUNCTION_MARKER(0x80022BA8, "SLUS_005.10");
    level_load(message, text, flags);
    object = level_objects.controller;
    object_event(level_objects.handler, object, 1, NULL);
    object = level_objects.controller;
    if ((object->flags & 0x80) != 0)
        object_list_add(&object_updating, object);
}
