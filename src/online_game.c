#include "online_game.h"

#if USE_NET
    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include "game.h"
    #include "online_ui.h"
    #include "online_world.h"
    #include "text.h"
    #include "psx_gpu.h"
    #include "dll/hoovrdam.h"

static struct
{
    NET_SESSION *session;
    FOLLOW_CAMERA *camera;
    MATCH_STATE saved;
    NET_SESSION_SETTINGS settings;
    ONLINE_DEATHMATCH result;
    ONLINE_SCORE retired[NET_ROOM_MEMBER_LIMIT];
    OBJECT_REF actors[NET_SESSION_CAPACITY];
    uint32 cars[NET_SESSION_CAPACITY], tokens[NET_SESSION_CAPACITY];
    uint32 connections[NET_SESSION_CAPACITY], epoch;
    uint32 local, match, tick, motion_tick, command;
    uint32 received_tick, received_finish, corrected_tick, acknowledged, published_phase;
    NET_SESSION_FRAME history[ONLINE_GAME_HISTORY];
    char names[NET_SESSION_CAPACITY][NET_SESSION_NAME_LIMIT + 1];
    uint32 camera_actor, camera_focus, camera_dead, dirty;
    sint32 replaying, returning, joining, resume_cross, recovering, paused, leave_selected, result_restored;
    uint64 recovery_start;
    struct
    {
        uint32 identity, command;
        float x, y, z;
    } corrections[NET_SESSION_CAPACITY];
} online_game;

VEHICLE *online_game_actor(uint32 slot)
{
    return slot < NET_SESSION_CAPACITY ? (VEHICLE *)online_game.actors[slot].object : NULL;
}

sint32 online_game_active(void)
{
    return online_game.session != NULL;
}

sint32 online_game_replaying(void)
{
    return online_game.replaying;
}

sint32 online_game_replay(const PLAYER_COMMAND commands[NET_SESSION_CAPACITY])
{
    FOLLOW_CAMERA saved, *camera = online_game.camera;
    if (!online_game_active() || online_game.replaying || camera == NULL || !input_players_step(commands))
        return 0;
    saved = *camera;
    online_game.replaying = 1;
    online_game_respawns();
    ++game_clock.frame_count;
    game_step(1);
    object_animate_list((uint16)game_clock.sim_tick);
    online_game_rules();
    online_game.replaying = 0;
    {
        OBJECT_REF owner = camera->owner;
        OBJECT_REF *references = camera->object.references, *owned = camera->object.owned_references;
        *camera = saved;
        camera->owner = owner;
        camera->object.references = references;
        camera->object.owned_references = owned;
    }
    online_game.tick = game_clock.sim_tick;
    return 1;
}

sint32 online_game_begin(NET_SESSION *session)
{
    const NET_SESSION_VIEW *view = net_session_view(session);
    uint32 player, local = NET_SESSION_CAPACITY, starters = 0;
    const NET_SESSION_PLAYER *self = NULL;
    sint32 joining = view->prepared;
    if (online_game_active() || !view->admitted || !view->room.directory.playing || !view->match || !view->seed || view->finished || (joining && view->token == view->room.directory.host))
        return 0;
    for (player = 0; player < view->player_count; ++player)
    {
        if (!joining && view->players[player].slot < NET_SESSION_CAPACITY)
        {
            if (!view->players[player].ready)
                return 0;
            ++starters;
        }
        if (view->players[player].token == view->token)
            self = &view->players[player];
    }
    if (self == NULL || !self->ready || (joining && !view->room.settings.join_in_progress && self->resume != 1))
        return 0;
    local = joining ? 0 : self->slot;
    if (local >= NET_SESSION_CAPACITY || !input_players_begin(local))
        return 0;
    memset(&online_game, 0, sizeof(online_game));
    online_game.saved = match_state;
    online_game.settings = view->room.settings;
    online_game.result.winner = NET_SESSION_CAPACITY;
    for (player = 0; player < NET_SESSION_CAPACITY; ++player)
    {
        online_game.result.killers[player] = NET_SESSION_CAPACITY;
    }
    online_game.local = local;
    online_game.match = view->match;
    online_game.session = session;
    online_game.epoch = view->room.directory.epoch;
    online_game.joining = joining;
    for (player = 0; player < NET_SESSION_CAPACITY; ++player)
    {
        online_game.cars[player] = 255;
    }
    for (player = 0; player < view->player_count; ++player)
    {
        const NET_SESSION_PLAYER *actor = &view->players[player];
        if (joining || actor->slot >= NET_SESSION_CAPACITY)
            continue;
        online_game.cars[actor->slot] = actor->choice;
        online_game.tokens[actor->slot] = actor->token;
        online_game.connections[actor->slot] = net_session_connection(session, actor->token);
        snprintf(online_game.names[actor->slot], sizeof(online_game.names[0]), "%s", actor->name);
    }
    if (joining)
    {
        online_game.cars[local] = self->choice;
        online_game.tokens[local] = self->token;
        online_game.connections[local] = net_session_connection(session, self->token);
        snprintf(online_game.names[local], sizeof(online_game.names[local]), "%s", self->name);
    }
    if (!joining && view->room.settings.fill_bots)
    {
        uint32 count = starters;
        for (player = 0; player < NET_SESSION_CAPACITY && count < view->room.settings.maximum; ++player)
        {
            if (online_game.cars[player] == 255)
            {
                online_game.cars[player] = (view->seed + player) % VEHICLE_VARIANT_COUNT;
                ++count;
            }
        }
    }
    match_state.mode = 6;
    match_state.arena = (uint8)view->room.settings.stage;
    match_state.cheats = 0;
    memset(match_state.cars, 255, sizeof(match_state.cars));
    match_state.cars[0] = (uint8)online_game.cars[local];
    memset(match_state.opponent_flags, 0, sizeof(match_state.opponent_flags));
    random_seed(view->seed);
    return 1;
}

static uint32 online_game_get(const uint8 *data)
{
    return (uint32)data[0] | (uint32)data[1] << 8 | (uint32)data[2] << 16 | (uint32)data[3] << 24;
}

static void online_game_put(uint8 *data, uint32 value)
{
    uint32 byte;
    for (byte = 0; byte < 4; ++byte)
    {
        data[byte] = (uint8)(value >> (byte * 8));
    }
}

static sint32 online_game_scores_valid(const uint32 *cars, const uint32 *tokens, const uint32 *connections, const ONLINE_SCORE *retired)
{
    uint32 slot, other, count = 0;
    for (slot = 0; slot < NET_SESSION_CAPACITY; ++slot)
    {
        if ((cars[slot] != 255 && cars[slot] >= VEHICLE_VARIANT_COUNT) || (cars[slot] == 255 && tokens[slot]) || (!tokens[slot] != !connections[slot]))
            return 0;
        if (tokens[slot])
            ++count;
        for (other = 0; other < slot; ++other)
        {
            if (tokens[slot] && tokens[slot] == tokens[other])
                return 0;
        }
    }
    for (slot = 0; slot < NET_ROOM_MEMBER_LIMIT; ++slot)
    {
        if (!retired[slot].token)
        {
            if (retired[slot].frags)
                return 0;
            continue;
        }
        if (++count > NET_ROOM_MEMBER_LIMIT)
            return 0;
        for (other = 0; other < NET_SESSION_CAPACITY; ++other)
        {
            if (retired[slot].token == tokens[other])
                return 0;
        }
        for (other = 0; other < slot; ++other)
        {
            if (retired[slot].token == retired[other].token)
                return 0;
        }
    }
    return 1;
}

uint32 online_game_capture(uint8 *data, uint32 capacity)
{
    uint32 slot, world, present = 0;
    if (!online_game_active() || online_game.replaying || !online_game_scores_valid(online_game.cars, online_game.tokens, online_game.connections, online_game.retired))
        return 0;
    if (data == NULL)
    {
        world = online_world_write(NULL, 0);
        return !capacity && world && world <= NET_SESSION_STATE_LIMIT - ONLINE_GAME_HEADER ? world + ONLINE_GAME_HEADER : 0;
    }
    if (capacity <= ONLINE_GAME_HEADER)
        return 0;
    world = online_world_write(data + ONLINE_GAME_HEADER, capacity - ONLINE_GAME_HEADER);
    if (!world || world > NET_SESSION_STATE_LIMIT - ONLINE_GAME_HEADER || world > capacity - ONLINE_GAME_HEADER)
        return 0;
    online_game_put(data, 0x314D3856);
    online_game_put(data + 4, 5);
    online_game_put(data + 8, world + ONLINE_GAME_HEADER);
    online_game_put(data + 12, world);
    for (slot = 0; slot < NET_SESSION_CAPACITY; ++slot)
    {
        VEHICLE *actor = online_game_actor(slot);
        if (actor != NULL && actor->variant != online_game.cars[slot])
            return 0;
        if (actor != NULL)
            present |= 1u << slot;
        online_game_put(data + 16 + slot * 4, online_game.cars[slot]);
        online_game_put(data + 48 + slot * 4, online_game.tokens[slot]);
        online_game_put(data + 228 + slot * 4, online_game.connections[slot]);
    }
    for (slot = 0; slot < NET_SESSION_CAPACITY; ++slot)
    {
        online_game_put(data + 80 + slot * 4, (uint32)online_game.result.frags[slot]);
        online_game_put(data + 112 + slot * 4, online_game.result.killers[slot]);
        online_game_put(data + 160 + slot * 4, online_game.result.killer_tokens[slot]);
        online_game_put(data + 192 + slot * 4, online_game.result.cooldown[slot]);
    }
    online_game_put(data + 144, online_game.result.dead);
    online_game_put(data + 148, online_game.result.elapsed);
    online_game_put(data + 152, online_game.result.phase);
    online_game_put(data + 156, online_game.result.winner);
    online_game_put(data + 224, present);
    for (slot = 0; slot < NET_ROOM_MEMBER_LIMIT; ++slot)
    {
        online_game_put(data + 260 + slot * 8, online_game.retired[slot].token);
        online_game_put(data + 264 + slot * 8, (uint32)online_game.retired[slot].frags);
    }
    return world + ONLINE_GAME_HEADER;
}

typedef struct ONLINE_GAME_SOUND
{
    uint32 identity, car, alive, voice, auxiliary, kind, surface;
    const OBJECT_HANDLER *handler;
} ONLINE_GAME_SOUND;

static void online_game_sound(const ONLINE_GAME_SOUND previous[NET_SESSION_CAPACITY])
{
    uint32 slot;
    for (slot = 0; slot < NET_SESSION_CAPACITY; ++slot)
    {
        const ONLINE_GAME_SOUND *old = &previous[slot];
        VEHICLE *actor = online_game_actor(slot);
        OBJECT *object = actor != NULL ? &actor->rigid.object : NULL;
        sint32 same = object != NULL && object->net_id == old->identity && actor->variant == old->car;
        sint32 alive = object != NULL && object->counter != 0;
        sint32 engine = same && old->alive && alive;
        sint32 alarm = object != NULL && !alive && object->handler == &wreck_countdown_handler;
        sint32 held_alarm = same && !old->alive && old->handler == &wreck_countdown_handler && alarm;
        sint32 auxiliary = engine && object->handler == old->handler && (object->handler == &hoover_vehicle_return_handler || (actor->aux_kind == old->kind && (object->flags & 0x200000) == old->surface));
        if (old->alive)
        {
            if (!engine)
                audio_stop_voice(old->voice, 0);
            if (!auxiliary)
                audio_stop_voice(old->auxiliary, 0);
        }
        else if (old->handler == &wreck_countdown_handler && !held_alarm)
            audio_stop_voice(old->voice, 0);
        if (object == NULL)
            continue;
        if (engine || held_alarm)
            object->voice = (sint8)old->voice;
        else
        {
            object->voice = 0;
            if (alive && online_game.tokens[slot])
            {
                uint32 voice = audio_find_voice();
                object->voice = (sint8)voice;
                audio_start_voice(voice, object->res->engine_bank, 0, 0, voice << 24);
            }
            else if (alarm)
            {
                uint32 voice = audio_find_voice();
                object->voice = (sint8)voice;
                audio_play_at_point(voice, audio_playback.main_bank, 34, object->matrix.t);
            }
        }
        if (auxiliary)
            actor->aux_voice = (uint8)old->auxiliary;
        else
        {
            actor->aux_voice = 0;
            if (object->handler != &hoover_vehicle_return_handler)
                actor->aux_kind = 0;
            else if (alive && (object->state == 0 || object->state == 1 || object->state == 8))
            {
                uint32 voice = audio_find_voice();
                actor->aux_voice = (uint8)voice;
                audio_start_voice(voice, res_library[18]->sound_bank, 3, 0, 0);
                audio_set_voice_volume(object->voice, 0, 0);
            }
        }
    }
}

sint32 online_game_correct(const NET_SESSION_STATE *state)
{
    const NET_SESSION_VIEW *view;
    uint32 cars[NET_SESSION_CAPACITY], tokens[NET_SESSION_CAPACITY];
    uint32 connections[NET_SESSION_CAPACITY];
    ONLINE_SCORE retired[NET_ROOM_MEMBER_LIMIT];
    PLAYER_COMMAND commands[NET_SESSION_CAPACITY];
    ONLINE_GAME_SOUND sounds[NET_SESSION_CAPACITY];
    ONLINE_WORLD_BINDING binding = {0};
    ONLINE_DEATHMATCH result = {0};
    NET_SESSION_REPLAY replay;
    uint32 slot, index, acknowledged, present, local;
    if (!online_game_active() || online_game.replaying)
        return 0;
    view = net_session_view(online_game.session);
    if (!view->admitted || !view->prepared || !view->room.directory.playing || view->match != online_game.match || (view->token == view->room.directory.host && !online_game.recovering) || online_game.local >= NET_SESSION_CAPACITY || state == NULL || state->data == NULL || state->size < ONLINE_GAME_HEADER || state->size > NET_SESSION_STATE_LIMIT || (sint32)(state->tick - online_game.corrected_tick) <= 0)
        return 0;
    if (online_game_get(state->data) != 0x314D3856 || online_game_get(state->data + 4) != 5 || online_game_get(state->data + 8) != state->size || online_game_get(state->data + 12) != state->size - ONLINE_GAME_HEADER)
        return 0;
    for (slot = 0; slot < NET_SESSION_CAPACITY; ++slot)
    {
        cars[slot] = online_game_get(state->data + 16 + slot * 4);
        tokens[slot] = online_game_get(state->data + 48 + slot * 4);
        connections[slot] = online_game_get(state->data + 228 + slot * 4);
        if (cars[slot] != 255 && cars[slot] >= VEHICLE_VARIANT_COUNT)
            return 0;
        if (cars[slot] == 255 && tokens[slot])
            return 0;
    }
    for (slot = 0; slot < NET_ROOM_MEMBER_LIMIT; ++slot)
    {
        retired[slot].token = online_game_get(state->data + 260 + slot * 8);
        retired[slot].frags = (sint32)online_game_get(state->data + 264 + slot * 8);
    }
    if (!online_game_scores_valid(cars, tokens, connections, retired))
        return 0;
    local = online_game.local;
    if (online_game.joining)
    {
        local = NET_SESSION_CAPACITY;
        for (index = 0; index < view->player_count; ++index)
        {
            const NET_SESSION_PLAYER *player = &view->players[index];
            if (player->token == view->token && player->ready && player->slot < NET_SESSION_CAPACITY && (view->loaded & (1u << player->slot)) && cars[player->slot] == player->choice)
                local = player->slot;
        }
    }
    if (local >= NET_SESSION_CAPACITY || !view->token || tokens[local] != view->token || connections[local] != net_session_connection(online_game.session, view->token) || cars[local] >= VEHICLE_VARIANT_COUNT)
        return 0;
    for (slot = 0; slot < NET_SESSION_CAPACITY; ++slot)
    {
        result.frags[slot] = (sint32)online_game_get(state->data + 80 + slot * 4);
        result.killers[slot] = online_game_get(state->data + 112 + slot * 4);
        result.killer_tokens[slot] = online_game_get(state->data + 160 + slot * 4);
        result.cooldown[slot] = online_game_get(state->data + 192 + slot * 4);
        if (result.killers[slot] > ONLINE_GAME_DEPARTED || (result.killers[slot] == NET_SESSION_CAPACITY && result.killer_tokens[slot]) || result.cooldown[slot] > ONLINE_GAME_RESPAWN)
            return 0;
    }
    present = online_game_get(state->data + 224);
    result.dead = online_game_get(state->data + 144);
    result.elapsed = online_game_get(state->data + 148);
    result.phase = online_game_get(state->data + 152);
    result.winner = online_game_get(state->data + 156);
    if (result.dead >> NET_SESSION_CAPACITY || result.elapsed > state->tick || result.phase > 2 || (result.phase == 2 ? result.winner >= NET_SESSION_CAPACITY || cars[result.winner] >= VEHICLE_VARIANT_COUNT : result.winner != NET_SESSION_CAPACITY))
        return 0;
    if (present >> NET_SESSION_CAPACITY)
        return 0;
    for (slot = 0; slot < NET_SESSION_CAPACITY; ++slot)
    {
        if ((cars[slot] == 255 && (present & (1u << slot))) || (cars[slot] != 255 && !(present & (1u << slot)) && !(result.dead & (1u << slot))) || (!(result.dead & (1u << slot)) && result.cooldown[slot]))
            return 0;
    }
    // the initial world already contains everything that happened while away
    if (online_game.joining && (online_game.command || state->source[local]))
        return 0;
    acknowledged = online_game.recovering ? 0 : state->source[local];
    if (!net_session_replay_plan(&replay, online_game.history, ONLINE_GAME_HISTORY, local, online_game.command, online_game.acknowledged, acknowledged, result.phase == 2 && view->finished == state->tick))
        return 0;
    for (slot = 0; slot < NET_SESSION_CAPACITY; ++slot)
    {
        VEHICLE *actor = online_game_actor(slot);
        const OBJECT *object = actor != NULL ? &actor->rigid.object : NULL;
        sounds[slot] = (ONLINE_GAME_SOUND){object != NULL ? object->net_id : 0, actor != NULL ? actor->variant : 255, object != NULL && object->counter != 0, object != NULL ? (uint32)object->voice : 0, actor != NULL ? actor->aux_voice : 0, actor != NULL ? actor->aux_kind : 0, object != NULL ? object->flags & 0x200000 : 0, object != NULL ? object->handler : NULL};
    }
    binding.local = local;
    binding.tick = state->tick;
    binding.cars = cars;
    binding.tokens = tokens;
    binding.actors = online_game.actors;
    binding.present = present;
    binding.bootstrap = online_game.joining;
    binding.camera = online_game.camera;
    if (!online_world_read(state->data + ONLINE_GAME_HEADER, state->size - ONLINE_GAME_HEADER, &binding))
        return 0;
    if (online_game.joining)
    {
        online_game.resume_cross = !(present & (1u << local));
        sint32 rebound = input_players_set_local(local);
        XASSERT(rebound);
        online_game.local = local;
        online_game.joining = 0;
    }
    online_game.result = result;
    memcpy(online_game.cars, cars, sizeof(cars));
    memcpy(online_game.tokens, tokens, sizeof(tokens));
    memcpy(online_game.connections, connections, sizeof(connections));
    memcpy(online_game.retired, retired, sizeof(retired));
    online_game.epoch = view->room.directory.epoch;
    online_game.tick = state->tick;
    for (slot = 0; slot < NET_SESSION_CAPACITY; ++slot)
    {
        const PAD_INPUT *input = input_player(slot);
        commands[slot] = (PLAYER_COMMAND){(uint16)input->buttons, (uint16)input->raw_buttons, input->axes.packed, input->type};
    }
    if (!net_session_replay(&replay, commands, online_game_replay))
        return 0;
    for (slot = 0; slot < NET_SESSION_CAPACITY; ++slot)
    {
        VEHICLE *actor = online_game_actor(slot);
        OBJECT *object = actor != NULL ? &actor->rigid.object : NULL;
        online_game.corrections[slot].identity = 0;
        if (object != NULL && object->counter && object->net_id == sounds[slot].identity && object->hd_transform.valid && !online_game.recovering)
        {
            const float *previous = object->hd_transform.current.source.t;
            float x = previous[0] - object->matrix.t[0];
            float y = previous[1] - object->matrix.t[1];
            float z = previous[2] - object->matrix.t[2];
            float radius = (float)object->extent;
            if (x * x + y * y + z * z <= radius * radius)
            {
                online_game.corrections[slot].identity = object->net_id;
                online_game.corrections[slot].command = online_game.command;
                online_game.corrections[slot].x = x;
                online_game.corrections[slot].y = y;
                online_game.corrections[slot].z = z;
            }
        }
        if (slot != online_game.local && actor != NULL && actor->rigid.object.hud_tex == NULL)
            actor->rigid.object.hud_tex = object_acquire_hud_tex(&actor->rigid.object);
    }
    online_game_sound(sounds);
    online_game_camera();
    online_game.corrected_tick = state->tick;
    online_game.acknowledged = acknowledged;
    net_session_state_applied(online_game.session, state->tick);
    return 1;
}

void online_game_smooth(const OBJECT *object, float *position)
{
    uint32 slot = (object->net_id & NET_SESSION_ENTITY_SLOTS) - 1;
    if (slot >= NET_SESSION_CAPACITY || online_game.corrections[slot].identity != object->net_id || !object->counter)
        return;
    uint32 age = online_game.command - online_game.corrections[slot].command;
    if (age < FIELD_RATE / 10)
    {
        float weight = 1.0f - (float)age / (FIELD_RATE / 10);
        position[0] += online_game.corrections[slot].x * weight;
        position[1] += online_game.corrections[slot].y * weight;
        position[2] += online_game.corrections[slot].z * weight;
    }
}

uint32 online_game_resources(void)
{
    return 0xFFFF;
}

static OBJECT *online_game_start(uint32 slot)
{
    return object_list_get_id_first(&object_srcs, slot < 2 ? ~slot : slot - 1);
}

static sint32 online_game_ground(VEHICLE *actor, sint32 x, sint32 z, sint32 *height)
{
    const LEVEL_BOUNDS *bounds = &game_flow.level_bounds;
    sint32 radius = (sint32)actor->rigid.object.extent;
    sint32 first_x, first_z, last_x, last_z, ix, iz;
    sint32 minimum = 0x7FFFFFFF, maximum = 0;
    if (radius <= 0 || radius > 0x1000000 || actor->ground_offset <= 0)
        return 0;
    first_x = (x - radius) & ~65535;
    first_z = (z - radius) & ~65535;
    last_x = (x + radius + 65535) & ~65535;
    last_z = (z + radius + 65535) & ~65535;
    if (first_x < 0 || first_z < 0 || last_x >= 0x8000000 || last_z >= 0x8000000 || (uint32)first_x < bounds->x_min || (uint32)last_x >= bounds->x_max || (uint32)first_z < bounds->z_min || (uint32)last_z >= bounds->z_max)
        return 0;
    for (ix = first_x; ix <= last_x; ix += 65536)
    {
        for (iz = first_z; iz <= last_z; iz += 65536)
        {
            sint32 value;
            // zero leaves are outside the drivable navigation graph
            if (!navigation_cell_flags((uint32)ix, (uint32)iz) || terrain_surface_at((uint32)ix, (uint32)iz)->properties[3] == 7)
                return 0;
            value = (sint32)terrain_height_at((uint32)ix, (uint32)iz);
            if (value < minimum)
                minimum = value;
            if (value > maximum)
                maximum = value;
            if (maximum - minimum > actor->ground_offset)
                return 0;
        }
    }
    *height = (sint32)terrain_height_at((uint32)x, (uint32)z) - actor->ground_offset;
    return 1;
}

static sint32 online_game_place(VEHICLE *actor, uint32 slot)
{
    static const sint8 directions[8][2] = {
        {1,  0 },
        {0,  1 },
        {-1, 0 },
        {0,  -1},
        {1,  1 },
        {-1, 1 },
        {-1, -1},
        {1,  -1}
    };
    OBJECT *object = &actor->rigid.object;
    VECTOR3 saved_pos = object->pos;
    SVECTOR3 saved_rot = object->rot;
    MATRIX saved_matrix = object->matrix;
    uint32 ring, base, direction, step;
    if (!object->extent || object->extent > 0x1000000)
        return 0;
    step = (object->extent * 2 + 65535) & ~65535;
    // try unoccupied level starts before searching around them
    for (ring = 0; ring <= NET_SESSION_CAPACITY; ++ring)
    {
        for (base = 0; base < NET_SESSION_CAPACITY; ++base)
        {
            const OBJECT *source = online_game_start((slot + base) % NET_SESSION_CAPACITY);
            if (source == NULL)
                continue;
            for (direction = 0; direction < (ring ? 8u : 1u); ++direction)
            {
                sint64 x = (sint64)source->pos.x + (sint64)directions[direction][0] * step * ring;
                sint64 z = (sint64)source->pos.z + (sint64)directions[direction][1] * step * ring;
                sint32 height;
                if (x < 0 || x >= 0x8000000 || z < 0 || z >= 0x8000000 || !online_game_ground(actor, (sint32)x, (sint32)z, &height))
                    continue;
                object->pos = (VECTOR3){(sint32)x, height, (sint32)z};
                object->rot = (SVECTOR3){0, source->rot.y, 0};
                object_update_matrix(object);
                if (!object_intersects_world(object))
                    return 1;
            }
        }
    }
    object->pos = saved_pos;
    object->rot = saved_rot;
    object->matrix = saved_matrix;
    return 0;
}

static VEHICLE *online_game_create(uint32 player, sint32 respawn)
{
    VEHICLE *actor, *old = online_game_actor(player);
    FOLLOW_CAMERA *camera = online_game.camera;
    OBJECT *marker, source;
    uint32 voice, fallback, slot;
    if (online_game.cars[player] >= VEHICLE_VARIANT_COUNT)
        return NULL;
    marker = online_game_start(player);
    fallback = marker == NULL;
    for (slot = 0; marker == NULL && slot < NET_SESSION_CAPACITY; ++slot)
    {
        marker = online_game_start(slot);
    }
    if (marker == NULL)
        return NULL;
    source = *marker;
    actor = vehicle_spawn_src(&source, (sint32)online_game.cars[player]);
    if (actor == NULL)
        return NULL;
    if ((fallback || respawn) && !online_game_place(actor, player))
    {
        object_destroy(&actor->rigid.object);
        return NULL;
    }
    if (!respawn && !online_world_actor(&actor->rigid.object, player))
        return NULL;
    actor->rigid.object.id = (sint16)(online_game.tokens[player] ? ~(sint32)player : (sint32)player + 1);
    actor->rigid.object.state = online_game.tokens[player] ? 1 : 3;
    actor->rigid.object.net_owner = old != NULL && old->rigid.object.net_token == online_game.tokens[player] ? old->rigid.object.net_owner : actor->rigid.object.net_id;
    actor->rigid.object.net_token = online_game.tokens[player];
    memset(&actor->rigid.vel, 0, sizeof(actor->rigid.vel));
    if (old != NULL && old->rigid.object.handler == &wreck_countdown_handler)
        audio_stop_voice((uint32)old->rigid.object.voice, 0);
    if (object_activate(&actor->rigid.object) == NULL)
        return NULL;
    if (respawn)
    {
        if (old != NULL)
            online_world_release(&old->rigid.object);
        if (!online_world_actor(&actor->rigid.object, player))
            return NULL;
        if (camera != NULL && old != NULL && camera->owner.object == &old->rigid.object)
            object_ref_set(&camera->owner, &camera->object, &actor->rigid.object);
        if (old != NULL)
        {
            if (old->rigid.object.back != NULL)
                object_detach(&old->rigid.object);
            if (!object_remove_registered(&old->rigid.object))
                object_free_active(&old->rigid.object);
        }
        if (player == online_game.local)
        {
            actor->camera = camera;
            level_objects.player[PLAYER_SLOT_0] = actor;
        }
        online_game.result.dead &= ~(1u << player);
        online_game.result.killers[player] = NET_SESSION_CAPACITY;
        online_game.result.killer_tokens[player] = 0;
        online_game.result.cooldown[player] = 0;
        online_game.dirty = 1;
    }
    object_ref_set(&online_game.actors[player], NULL, &actor->rigid.object);
    if (!online_game.names[player][0])
        snprintf(online_game.names[player], sizeof(online_game.names[0]), "%s", object_disp_name(actor));
    actor->rigid.object.voice = 0;
    if (online_game.tokens[player])
    {
        voice = audio_find_voice();
        actor->rigid.object.voice = (sint8)voice;
        audio_start_voice(voice, actor->rigid.object.res->engine_bank, 0, 0, voice << 24);
    }
    if (respawn)
        vehicle_update_auto_target(actor, 1);
    return actor;
}

static uint32 online_game_join_slot(const NET_SESSION_VIEW *view)
{
    uint32 slot, player, occupied = 0, count = 0, chosen = NET_SESSION_CAPACITY, least_health = 0;
    sint32 least_frags = 0;
    for (player = 0; player < view->player_count; ++player)
    {
        if (view->players[player].slot < NET_SESSION_CAPACITY)
            occupied |= 1u << view->players[player].slot;
    }
    for (slot = 0; slot < NET_SESSION_CAPACITY; ++slot)
    {
        if (online_game.cars[slot] < VEHICLE_VARIANT_COUNT)
            ++count;
    }
    for (slot = 0; slot < NET_SESSION_CAPACITY; ++slot)
    {
        const VEHICLE *actor;
        uint32 health = 0;
        if (occupied & (1u << slot) || online_game.tokens[slot])
            continue;
        if (online_game.cars[slot] == 255)
        {
            if (count < online_game.settings.maximum)
                return slot;
            continue;
        }
        actor = online_game_actor(slot);
        if (actor != NULL && actor->rigid.object.counter)
        {
            if (actor->variant == VEHICLE_VARIANT_SAUCER)
                health = actor->rigid.object.counter;
            else
            {
                for (uint32 part = 0; part < 3; ++part)
                {
                    if (actor->nodes[part] != NULL)
                        health += actor->nodes[part]->counter;
                }
            }
        }
        if (chosen == NET_SESSION_CAPACITY || online_game.result.frags[slot] < least_frags || (online_game.result.frags[slot] == least_frags && health < least_health))
        {
            chosen = slot;
            least_frags = online_game.result.frags[slot];
            least_health = health;
        }
    }
    return chosen;
}

static void online_game_release(uint32 slot)
{
    VEHICLE *actor = online_game_actor(slot);
    if (actor == NULL)
        return;
    if (actor->rigid.object.handler == &wreck_countdown_handler)
        audio_stop_voice((uint32)actor->rigid.object.voice, 0);
    if (level_objects.player[PLAYER_SLOT_0] == actor)
        level_objects.player[PLAYER_SLOT_0] = NULL;
    online_world_release(&actor->rigid.object);
    if (actor->rigid.object.back != NULL)
        object_detach(&actor->rigid.object);
    if (!object_remove_registered(&actor->rigid.object))
        object_free_active(&actor->rigid.object);
    object_ref_clear(&online_game.actors[slot]);
}

static sint32 online_game_depart(uint32 slot)
{
    uint32 index, available = NET_ROOM_MEMBER_LIMIT;
    for (index = 0; index < NET_ROOM_MEMBER_LIMIT; ++index)
    {
        if (online_game.retired[index].token == online_game.tokens[slot])
            return 0;
        if (!online_game.retired[index].token && available == NET_ROOM_MEMBER_LIMIT)
            available = index;
    }
    if (available == NET_ROOM_MEMBER_LIMIT || !online_game.tokens[slot])
        return 0;
    // keep the last occupant in the slot-indexed part of the score table
    if (online_game.retired[slot].token)
    {
        for (index = NET_SESSION_CAPACITY; index < NET_ROOM_MEMBER_LIMIT; ++index)
        {
            if (!online_game.retired[index].token)
            {
                available = index;
                break;
            }
        }
        online_game.retired[available] = online_game.retired[slot];
    }
    online_game.retired[slot] = (ONLINE_SCORE){online_game.tokens[slot], online_game.result.frags[slot]};
    online_game_release(slot);
    online_game.cars[slot] = 255;
    online_game.tokens[slot] = online_game.connections[slot] = 0;
    online_game.result.frags[slot] = 0;
    online_game.result.dead &= ~(1u << slot);
    online_game.result.killers[slot] = NET_SESSION_CAPACITY;
    online_game.result.killer_tokens[slot] = online_game.result.cooldown[slot] = 0;
    online_game.names[slot][0] = 0;
    online_game.dirty = 1;
    return 1;
}

static void online_game_restore_result(const NET_SESSION_VIEW *view)
{
    const NET_SESSION_STANDINGS *result = &view->standings;
    if (!view->finished || online_game.epoch == view->room.directory.epoch || online_game.corrected_tick == view->finished || online_game.result_restored)
        return;
    // the final roster survived but the previous host left mid-download
    online_game.result.phase = 2;
    online_game.result.elapsed = result->elapsed;
    online_game.result.winner = result->winner;
    memcpy(online_game.result.frags, result->scores, sizeof(result->scores));
    memcpy(online_game.names, result->names, sizeof(result->names));
    memcpy(online_game.cars, result->choices, sizeof(result->choices));
    online_game.tick = view->finished;
    online_game.result_restored = 1;
}

sint32 online_game_sync(void)
{
    const NET_SESSION_VIEW *view = net_session_view(online_game.session);
    NET_SESSION_STATE state;
    if (!view->admitted || view->match != online_game.match || !view->room.directory.playing)
    {
        online_game.returning = 1;
        return 0;
    }
    online_game_restore_result(view);
    if (net_session_handoff_wait(online_game.session, xport_frame()))
        return 0;
    if (online_game.epoch == view->room.directory.epoch || view->finished)
        return 1;
    if (!online_game.recovering)
    {
        online_game.recovering = 1;
        online_game.recovery_start = xport_frame();
        online_game.command = online_game.acknowledged = 0;
        online_game.received_tick = online_game.received_finish = online_game.corrected_tick = online_game.motion_tick = 0;
    }
    if (net_session_state_read(online_game.session, online_game.match, &state) != NET_OK || !online_game_correct(&state))
    {
        if (xport_frame() - online_game.recovery_start >= FIELD_RATE * 30)
            online_game.returning = 1;
        return 0;
    }
    online_game.recovering = 0;
    online_game.received_tick = state.tick;
    if (view->token == view->room.directory.host)
    {
        online_game.command = state.tick;
        online_game.dirty = 1;
    }
    return 1;
}

void online_game_members(void)
{
    const NET_SESSION_VIEW *view;
    uint32 player, slot;
    if (!online_game_active() || online_game.replaying || online_game.joining)
        return;
    view = net_session_view(online_game.session);
    if (view->prepared && !view->finished && online_game.result.phase != 2 && view->token == view->room.directory.host && online_game.epoch == view->room.directory.epoch)
    {
        for (slot = 0; slot < NET_SESSION_CAPACITY; ++slot)
        {
            if (online_game.tokens[slot] && online_game.connections[slot] != net_session_connection(online_game.session, online_game.tokens[slot]))
                online_game_depart(slot);
        }
        for (player = 0; player < view->player_count; ++player)
        {
            const NET_SESSION_PLAYER *incoming = &view->players[player];
            uint32 old_car, old_token, old_connection, record, connection;
            char old_name[NET_SESSION_NAME_LIMIT + 1];
            if (!incoming->ready)
                continue;
            connection = net_session_connection(online_game.session, incoming->token);
            if (!connection)
                continue;
            for (record = 0; record < NET_ROOM_MEMBER_LIMIT; ++record)
            {
                if (online_game.retired[record].token == incoming->token)
                    break;
            }
            slot = incoming->slot;
            if (slot == NET_SESSION_CAPACITY && !view->room.settings.join_in_progress)
            {
                net_session_resume_decision(online_game.session, incoming->token, record < NET_ROOM_MEMBER_LIMIT);
                if (record == NET_ROOM_MEMBER_LIMIT)
                    continue;
            }
            if (!net_session_player_loaded(online_game.session, incoming->token))
                continue;
            if (slot == NET_SESSION_CAPACITY)
            {
                slot = online_game_join_slot(view);
                if (record < NET_SESSION_CAPACITY && slot < NET_SESSION_CAPACITY && !online_game.tokens[record] &&
                    (online_game.cars[record] != 255 || online_game.cars[slot] == 255))
                {
                    uint32 i = 0;
                    while (i < view->player_count && view->players[i].slot != record)
                    {
                        ++i;
                    }
                    if (i == view->player_count)
                        slot = record;
                }
                if (slot == NET_SESSION_CAPACITY || net_session_assign_slot(online_game.session, incoming->token, slot) != NET_OK)
                    continue;
            }
            if (slot >= NET_SESSION_CAPACITY || online_game.tokens[slot])
                continue;
            old_car = online_game.cars[slot];
            old_token = online_game.tokens[slot];
            old_connection = online_game.connections[slot];
            memcpy(old_name, online_game.names[slot], sizeof(old_name));
            if (record < NET_ROOM_MEMBER_LIMIT)
                online_game_release(slot);
            online_game.cars[slot] = incoming->choice;
            online_game.tokens[slot] = incoming->token;
            online_game.connections[slot] = connection;
            online_game.names[slot][0] = 0;
            if (record < NET_ROOM_MEMBER_LIMIT)
            {
                online_game.result.frags[slot] = online_game.retired[record].frags;
                online_game.retired[record] = (ONLINE_SCORE){0};
                online_game.result.dead |= 1u << slot;
                online_game.result.killers[slot] = NET_SESSION_CAPACITY;
                online_game.result.killer_tokens[slot] = online_game.result.cooldown[slot] = 0;
                online_game.dirty = 1;
            }
            else if (online_game_create(slot, 1) == NULL)
            {
                online_game.cars[slot] = old_car;
                online_game.tokens[slot] = old_token;
                online_game.connections[slot] = old_connection;
                memcpy(online_game.names[slot], old_name, sizeof(old_name));
                continue;
            }
            else
                online_game.result.frags[slot] = 0;
        }
        if (online_game.settings.fill_bots)
        {
            uint32 count = 0;
            for (slot = 0; slot < NET_SESSION_CAPACITY; ++slot)
            {
                if (online_game.cars[slot] < VEHICLE_VARIANT_COUNT)
                    ++count;
            }
            for (slot = 0; slot < NET_SESSION_CAPACITY && count < online_game.settings.maximum; ++slot)
            {
                if (online_game.cars[slot] != 255)
                    continue;
                online_game.cars[slot] = (view->seed + slot) % VEHICLE_VARIANT_COUNT;
                if (online_game_create(slot, 1) == NULL)
                    online_game.cars[slot] = 255;
                else
                {
                    online_game.result.frags[slot] = 0;
                    ++count;
                }
            }
        }
    }
    for (slot = 0; slot < NET_SESSION_CAPACITY; ++slot)
    {
        const char *name = NULL;
        if (online_game.cars[slot] >= VEHICLE_VARIANT_COUNT)
            continue;
        if (!online_game.tokens[slot])
            name = (const char *)game_characters[online_game.cars[slot]].vehicle;
        else
        {
            for (player = 0; player < view->player_count; ++player)
            {
                if (view->players[player].token == online_game.tokens[slot])
                    name = view->players[player].name;
            }
        }
        if (name != NULL)
            snprintf(online_game.names[slot], sizeof(online_game.names[slot]), "%s", name);
    }
}

sint32 online_game_spawn(void)
{
    uint32 player;
    for (player = 0; player < NET_SESSION_CAPACITY; ++player)
    {
        if (online_game.cars[player] < VEHICLE_VARIANT_COUNT && online_game_create(player, 0) == NULL)
            return 0;
    }
    level_objects.player[PLAYER_SLOT_0] = online_game_actor(online_game.local);
    level_objects.player[PLAYER_SLOT_1] = NULL;
    for (player = 0; player < NET_SESSION_CAPACITY; ++player)
    {
        if (online_game_actor(player) != NULL)
            vehicle_update_auto_target(online_game_actor(player), 1);
    }
    {
        VEHICLE *actor = level_objects.player[PLAYER_SLOT_0];
        actor->camera = follow_camera_create(&actor->rigid.object, 256);
        online_game.camera = actor->camera;
        object_enable_updates(&actor->camera->object);
        follow_camera_place(actor->camera);
    }
    online_game_camera();
    return 1;
}

sint32 online_game_respawn(uint32 slot)
{
    VEHICLE *old = online_game_actor(slot);
    if (!online_game_active() || slot >= NET_SESSION_CAPACITY || online_game.result.phase == 2 || !(online_game.result.dead & (1u << slot)) || (old != NULL && old->rigid.object.counter))
        return 0;
    return online_game_create(slot, 1) != NULL;
}

void online_game_respawns(void)
{
    uint32 slot;
    if (online_game.result.phase == 2)
        return;
    for (slot = 0; slot < NET_SESSION_CAPACITY; ++slot)
    {
        if (!(online_game.result.dead & (1u << slot)))
            continue;
        if (online_game.tokens[slot] ? (input_player(slot)->raw_buttons & (PADRdown << 16)) != 0 : online_game.result.cooldown[slot] <= 1)
            online_game_respawn(slot);
    }
    online_game_camera();
}

void online_game_camera(void)
{
    VEHICLE *local = online_game_actor(online_game.local), *focus = local;
    FOLLOW_CAMERA *camera = online_game.camera;
    uint32 dead, orbit, killer, identity, focused;
    if (online_game.replaying || camera == NULL)
        return;
    dead = local == NULL || local->rigid.object.counter == 0;
    killer = online_game.result.killers[online_game.local];
    if (dead && killer < NET_SESSION_CAPACITY && killer != online_game.local && online_game_actor(killer) != NULL)
    {
        VEHICLE *candidate = online_game_actor(killer);
        uint32 author = online_game.tokens[killer] ? online_game.tokens[killer] : candidate->rigid.object.net_owner;
        if (author == online_game.result.killer_tokens[online_game.local])
            focus = candidate;
    }
    identity = local != NULL ? local->rigid.object.net_id : 0;
    focused = focus != NULL ? focus->rigid.object.net_id : 0;
    orbit = focus == NULL || focus->rigid.object.counter == 0 ? 0x20000 : 0;
    if (online_game.camera_actor != identity || online_game.camera_focus != focused || online_game.camera_dead != dead || camera->owner.object != (focus != NULL ? &focus->rigid.object : NULL) || (camera->object.flags & 0x20000) != orbit)
    {
        timed_path_release(&camera->path);
        camera->object.flags &= ~0x1E0000u;
        memset(&camera->vel, 0, sizeof(camera->vel));
        object_ref_set(&camera->owner, &camera->object, focus != NULL ? &focus->rigid.object : NULL);
        follow_camera_reset(camera);
        camera->object.flags |= orbit;
        follow_camera_place(camera);
        if (local != NULL && online_game.camera_actor != identity)
            local->rigid.object.hud_tex = object_acquire_hud_tex(&local->rigid.object);
        online_game.camera_actor = identity;
        online_game.camera_focus = focused;
        online_game.camera_dead = dead;
    }
}

sint32 online_game_loaded(void)
{
    return online_world_write(NULL, 0) != 0 && net_session_loaded(online_game.session, online_game.match) == NET_OK;
}

sint32 online_game_prepared(void)
{
    const NET_SESSION_VIEW *view = net_session_view(online_game.session);
    NET_SESSION_STATE state;
    if (!view->admitted || view->match != online_game.match || !view->room.directory.playing)
        return -1;
    if (!view->prepared)
        return 0;
    if (!online_game.joining)
        return 1;
    if (net_session_state_read(online_game.session, online_game.match, &state) == NET_OK && online_game_correct(&state))
        return 1;
    return view->finished ? -1 : 0;
}

VEHICLE *online_game_target(const OBJECT *object)
{
    VEHICLE *target = NULL;
    VECTOR3 origin;
    uint32 slot, minimum = 0xFFFFFFFF;
    memcpy(origin.v, object->matrix.t, sizeof(origin.v));
    for (slot = 0; slot < NET_SESSION_CAPACITY; ++slot)
    {
        VEHICLE *candidate = online_game_actor(slot);
        VECTOR3 point;
        uint32 distance;
        if (candidate == NULL || &candidate->rigid.object == object || !candidate->rigid.object.counter || !(candidate->rigid.object.flags & 0x4000))
            continue;
        memcpy(point.v, candidate->rigid.object.matrix.t, sizeof(point.v));
        distance = vector_distance(&origin, &point);
        if (target == NULL || distance < minimum)
        {
            target = candidate;
            minimum = distance;
        }
    }
    return target;
}

static void online_game_apply_motion(const NET_SESSION_MOTION_FRAME *frame)
{
    uint32 slot, row, column;
    for (slot = 0; slot < NET_SESSION_CAPACITY; ++slot)
    {
        const NET_SESSION_MOTION *motion = &frame->actors[slot];
        VEHICLE *actor = online_game_actor(slot);
        OBJECT *object;
        if (slot == online_game.local || !(frame->mask & (1u << slot)) || actor == NULL || motion->token != online_game.tokens[slot] || motion->choice != online_game.cars[slot])
            continue;
        object = &actor->rigid.object;
        if (online_world_find(motion->entity) != object)
            continue;
        object->matrix.t[0] = motion->position[0];
        object->matrix.t[1] = motion->position[1];
        object->matrix.t[2] = motion->position[2];
        object->pos.x = motion->center[0];
        object->pos.y = motion->center[1];
        object->pos.z = motion->center[2];
        actor->rigid.vel.x = motion->velocity[0];
        actor->rigid.vel.y = motion->velocity[1];
        actor->rigid.vel.z = motion->velocity[2];
        actor->rigid.angular_vel.x = motion->spin[0];
        actor->rigid.angular_vel.y = motion->spin[1];
        actor->rigid.angular_vel.z = motion->spin[2];
        for (row = 0; row < 3; ++row)
        {
            for (column = 0; column < 3; ++column)
            {
                object->matrix.m[row][column] = motion->rotation[row][column];
            }
        }
    }
}

void online_game_complete(void)
{
    const NET_SESSION_VIEW *view = net_session_view(online_game.session);
    NET_SESSION_MOTION_FRAME frame = {0};
    uint32 slot, row, column, player;
    online_game_rules();
    online_game_camera();
    if (view->finished || view->token != view->room.directory.host || online_game.epoch != view->room.directory.epoch || (online_game.tick != 1 && online_game.tick % 3 && online_game.result.phase == online_game.published_phase && !online_game.dirty))
        return;
    frame.tick = online_game.tick;
    for (slot = 0; slot < NET_SESSION_CAPACITY; ++slot)
    {
        VEHICLE *actor = online_game_actor(slot);
        NET_SESSION_MOTION *motion = &frame.actors[slot];
        const OBJECT *object;
        if (actor == NULL)
            continue;
        if (online_game.tokens[slot])
        {
            for (player = 0; player < view->player_count; ++player)
            {
                if (view->players[player].token == online_game.tokens[slot])
                    break;
            }
            if (player == view->player_count)
                continue;
        }
        frame.mask |= 1u << slot;
        motion->token = online_game.tokens[slot];
        motion->choice = online_game.cars[slot];
        object = &actor->rigid.object;
        motion->entity = object->net_id;
        motion->position[0] = object->matrix.t[0];
        motion->position[1] = object->matrix.t[1];
        motion->position[2] = object->matrix.t[2];
        motion->center[0] = object->pos.x;
        motion->center[1] = object->pos.y;
        motion->center[2] = object->pos.z;
        motion->velocity[0] = actor->rigid.vel.x;
        motion->velocity[1] = actor->rigid.vel.y;
        motion->velocity[2] = actor->rigid.vel.z;
        motion->spin[0] = actor->rigid.angular_vel.x;
        motion->spin[1] = actor->rigid.angular_vel.y;
        motion->spin[2] = actor->rigid.angular_vel.z;
        for (row = 0; row < 3; ++row)
        {
            for (column = 0; column < 3; ++column)
            {
                motion->rotation[row][column] = object->matrix.m[row][column];
            }
        }
    }
    net_session_motion_publish(online_game.session, online_game.match, &frame);
    if (online_game.tick == 1 || online_game.tick % 30 == 0 || online_game.result.phase != online_game.published_phase || online_game.dirty)
    {
        uint32 size = online_game_capture(NULL, 0);
        if (size && net_session_state_capture(online_game.session, online_game.match, online_game.tick, size, online_game_capture) == NET_OK)
        {
            online_game.published_phase = online_game.result.phase;
            online_game.dirty = 0;
            if (online_game.result.phase == 2)
            {
                NET_SESSION_STANDINGS standings = {0};
                standings.elapsed = online_game.result.elapsed;
                standings.winner = online_game.result.winner;
                memcpy(standings.choices, online_game.cars, sizeof(standings.choices));
                memcpy(standings.names, online_game.names, sizeof(standings.names));
                memcpy(standings.scores, online_game.result.frags, sizeof(standings.scores));
                sint32 finished = net_session_finish(online_game.session, online_game.match, online_game.tick, online_game.tokens, &standings);
                XASSERT(finished == NET_OK);
            }
        }
    }
}

void online_game_tick(void)
{
    PLAYER_COMMAND local;
    NET_SESSION_STATE state;
    NET_SESSION_FRAME frame = {0};
    NET_SESSION_MOTION_FRAME motion;
    uint32 player;
    const NET_SESSION_VIEW *view = net_session_view(online_game.session);
    if (net_session_state_read(online_game.session, online_game.match, &state) == NET_OK && ((sint32)(state.tick - online_game.received_tick) > 0 || (state.tick == view->finished && state.tick == online_game.received_tick && online_game.received_finish != state.tick && (sint32)(state.tick - online_game.corrected_tick) > 0)))
    {
        online_game.received_tick = state.tick;
        if (state.tick == view->finished)
            online_game.received_finish = state.tick;
        online_game_correct(&state);
    }
    local = input_player_sample();
    uint32 pressed = input_buttons.pad[0] >> 16;
    if (view->finished || online_game.result.phase == 2)
        online_game.paused = 0;
    else if (pressed & PADstart)
    {
        online_game.paused = !online_game.paused;
        online_game.leave_selected = 0;
    }
    else if (online_game.paused)
    {
        if (pressed & (PADLup | PADLdown))
            online_game.leave_selected = !online_game.leave_selected;
        if (pressed & PADRdown)
        {
            if (online_game.leave_selected)
                online_game.returning = 1;
            else
                online_game.paused = 0;
            online_game.resume_cross = 1;
        }
    }
    if (online_game.paused)
        local = (PLAYER_COMMAND){0, 0, 0x80808080, 2};
    if (online_game.resume_cross && !online_game.paused)
    {
        if (!(local.raw_buttons & PADRdown))
            online_game.resume_cross = 0;
        local.raw_buttons &= ~PADRdown;
    }
    if (!online_game.corrected_tick && net_session_view(online_game.session)->token != net_session_view(online_game.session)->room.directory.host && net_session_motion_read(online_game.session, online_game.match, &motion) == NET_OK && (sint32)(motion.tick - online_game.motion_tick) > 0)
    {
        online_game_apply_motion(&motion);
        online_game.motion_tick = motion.tick;
    }
    for (player = 0; player < NET_SESSION_CAPACITY; ++player)
    {
        frame.commands[player] = (PLAYER_COMMAND){0, 0, 0x80808080, 2};
    }
    sint32 submitted = net_session_step(online_game.session, online_game.match, online_game.command + 1, &local, &frame);
    ++online_game.tick;
    frame.commands[online_game.local] = local;
    if (submitted == NET_OK)
    {
        ++online_game.command;
        frame.source[online_game.local] = online_game.command;
        frame.tick = online_game.command;
        online_game.history[online_game.command % ONLINE_GAME_HISTORY] = frame;
    }
    if (!input_players_step(frame.commands))
        XASSERT(0);
    online_game_respawns();
    if (online_game_return_ready() && (input_buttons.pad[0] & (PADRdown << 16)))
        online_game.returning = 1;
}

const ONLINE_DEATHMATCH *online_game_result(void)
{
    return &online_game.result;
}

const char *online_game_name(uint32 slot)
{
    return slot < NET_SESSION_CAPACITY && online_game.cars[slot] < VEHICLE_VARIANT_COUNT ? online_game.names[slot] : "";
}

const char *online_game_nameplate(uint32 slot)
{
    const char *name = online_game_name(slot);
    return slot != online_game.local && *name ? name : NULL;
}

sint32 online_game_return_ready(void)
{
    const NET_SESSION_VIEW *view;
    if (!online_game_active())
        return 0;
    view = net_session_view(online_game.session);
    return online_game.result.phase == 2 && online_game.tick - online_game.result.elapsed >= FIELD_RATE / 2 && view->finished && view->finished >= online_game.result.elapsed && ((view->token == view->room.directory.host && online_game.published_phase == 2) || online_game.corrected_tick == view->finished || online_game.result_restored);
}

sint32 online_game_return_requested(void)
{
    return online_game.returning;
}

sint32 online_game_overlay(void)
{
    return online_game.paused || online_game.result.phase == 2 || (input_buttons.pad[0] & PADRup) != 0;
}

static void online_game_text(const char *text, sint32 y, uint32 *ordering)
{
    font_attach_text(main_font, (const uint8 *)text, (320 - (sint32)font_word_width(main_font, text)) / 2, y, ordering);
}

void online_game_draw(uint32 *ordering)
{
    const ONLINE_DEATHMATCH *result = &online_game.result;
    RGBC tint = main_font->tint;
    char text[64];
    uint32 slot, count = 0, order[NET_SESSION_CAPACITY], row, at;
    main_font->tint.r = main_font->tint.g = main_font->tint.b = 128;
    if (!online_game_overlay() && !hd_game_active())
    {
        MATRIXF camera = hd_matrix_float(&camera_view.view);
        for (slot = 0; slot < NET_SESSION_CAPACITY; ++slot)
        {
            const char *name = online_game_nameplate(slot);
            VEHICLE *actor = online_game_actor(slot);
            float x, y;
            if (!name || !actor || !hd_object_screen(&actor->rigid.object, &camera, 1, camera_view.proj, 320, 240, &x, &y))
                continue;
            uint32 width = font_word_width(main_font, name);
            if ((uint32)x >= width / 2 && (uint32)x + (width + 1) / 2 <= 320 && y >= main_font->glyph_height)
                font_attach_text(main_font, (const uint8 *)name, (uint32)x - width / 2, (uint32)y - main_font->glyph_height, ordering);
        }
    }
    if (online_game.settings.score_limit)
        snprintf(text, sizeof(text), "FRAGS %d / %u", result->frags[online_game.local], online_game.settings.score_limit);
    else
        snprintf(text, sizeof(text), "FRAGS %d", result->frags[online_game.local]);
    online_game_text(text, 4, ordering);
    if (result->phase == 1)
        online_game_text("SUDDEN DEATH", 22, ordering);
    else if (online_game.settings.minutes)
    {
        uint32 limit = online_game.settings.minutes * FIELD_RATE * 60u;
        uint32 remaining = result->elapsed < limit ? (limit - result->elapsed + FIELD_RATE - 1) / FIELD_RATE : 0;
        snprintf(text, sizeof(text), "%u:%02u", remaining / 60, remaining % 60);
        online_game_text(text, 22, ordering);
    }
    if ((result->dead & (1u << online_game.local)) && result->phase != 2)
        online_game_text("\202 RESPAWN", 216, ordering);
    if (online_game_overlay())
    {
        if (online_game.paused)
        {
            online_game_text("PAUSE", 88, ordering);
            main_font->tint.b = online_game.leave_selected ? 128 : 32;
            online_game_text(online_game.leave_selected ? "RESUME" : "> RESUME <", 110, ordering);
            main_font->tint.b = online_game.leave_selected ? 32 : 128;
            online_game_text(online_game.leave_selected ? "> LEAVE MATCH <" : "LEAVE MATCH", 128, ordering);
            main_font->tint.b = 128;
            online_game_text("\202 OK    START RESUME", 150, ordering);
        }
        else
        {
            for (slot = 0; slot < NET_SESSION_CAPACITY; ++slot)
            {
                if (online_game.cars[slot] >= VEHICLE_VARIANT_COUNT)
                    continue;
                for (at = count; at > 0 && result->frags[order[at - 1]] < result->frags[slot]; --at)
                {
                    order[at] = order[at - 1];
                }
                order[at] = slot;
                ++count;
            }
            if (result->phase == 2 && result->winner < NET_SESSION_CAPACITY)
                snprintf(text, sizeof(text), "%s WINS", online_game_name(result->winner));
            else
                snprintf(text, sizeof(text), "DEATHMATCH");
            online_game_text(text, 60, ordering);
            for (row = 0; row < count; ++row)
            {
                slot = order[row];
                main_font->tint.b = slot == online_game.local ? 32 : 128;
                snprintf(text, sizeof(text), "%s  %d", online_game_name(slot), result->frags[slot]);
                online_game_text(text, 80 + (sint32)row * main_font->line_height, ordering);
            }
            if (result->phase == 2)
                online_game_text(online_game_return_ready() ? "\202 LOBBY" : "PREPARING RESULT", 216, ordering);
        }
        TILE *panel = gpu_packet_alloc(sizeof(*panel));
        if (panel != NULL)
        {
            panel->tag = 0x03000000;
            panel->rgbc.rgbc = 0x60000000;
            panel->p[0].x = 44;
            panel->p[0].y = online_game.paused ? 76 : 54;
            panel->w = 232;
            panel->h = online_game.paused ? 94 : result->phase == 2 ? 184 : 160;
            AddPrim(ordering, panel);
            video_defer_packets(panel);
        }
        else
            XASSERT(0);
    }
    main_font->tint = tint;
}

void online_game_hit(VEHICLE *vehicle, const OBJECT *source)
{
    uint32 slot, killer = NET_SESSION_CAPACITY, author = 0;
    for (slot = 0; slot < NET_SESSION_CAPACITY; ++slot)
    {
        if (online_game_actor(slot) == vehicle)
            break;
    }
    if (online_game.result.phase == 2 || slot == NET_SESSION_CAPACITY || (online_game.result.dead & (1u << slot)))
        return;
    if (source != NULL && source->net_owner)
    {
        killer = ONLINE_GAME_DEPARTED;
        author = source->net_token;
        for (uint32 candidate = 0; candidate < NET_SESSION_CAPACITY; ++candidate)
        {
            const VEHICLE *actor = online_game_actor(candidate);
            if (online_game.cars[candidate] >= VEHICLE_VARIANT_COUNT || source->net_token != online_game.tokens[candidate])
                continue;
            if (source->net_token || (actor != NULL && actor->rigid.object.net_owner == source->net_owner))
            {
                killer = candidate;
                author = source->net_token ? source->net_token : source->net_owner;
                break;
            }
        }
    }
    online_game.result.killers[slot] = killer;
    online_game.result.killer_tokens[slot] = author;
}

void online_game_rules(void)
{
    ONLINE_DEATHMATCH *result = &online_game.result;
    uint32 slot, leader = NET_SESSION_CAPACITY, tied = 0, changed = 0;
    sint32 best = 0;
    if (!online_game_active() || result->phase == 2)
        return;
    if (result->elapsed != 0xFFFFFFFFu)
        ++result->elapsed;
    for (slot = 0; slot < NET_SESSION_CAPACITY; ++slot)
    {
        const VEHICLE *actor = online_game_actor(slot);
        if (actor != NULL && !actor->rigid.object.counter && !(result->dead & (1u << slot)))
        {
            uint32 killer = result->killers[slot];
            uint32 credited = killer < NET_SESSION_CAPACITY ? killer : killer == NET_SESSION_CAPACITY ? slot : NET_SESSION_CAPACITY;
            result->dead |= 1u << slot;
            result->cooldown[slot] = online_game.tokens[slot] ? 0 : ONLINE_GAME_RESPAWN;
            changed = 1;
            if (credited == slot)
            {
                sint32 *score = &result->frags[slot];
                if (*score != (-2147483647 - 1))
                    --*score;
            }
            else if (credited < NET_SESSION_CAPACITY && result->frags[credited] != 2147483647)
                ++result->frags[credited];
            else if (killer == ONLINE_GAME_DEPARTED && result->killer_tokens[slot])
            {
                for (uint32 record = 0; record < NET_ROOM_MEMBER_LIMIT; ++record)
                {
                    ONLINE_SCORE *score = &online_game.retired[record];
                    if (score->token == result->killer_tokens[slot] && score->frags != 2147483647)
                        ++score->frags;
                }
            }
        }
        else if ((result->dead & (1u << slot)) && result->cooldown[slot])
            --result->cooldown[slot];
    }
    if (net_session_view(online_game.session)->token != net_session_view(online_game.session)->room.directory.host || online_game.epoch != net_session_view(online_game.session)->room.directory.epoch || online_game.replaying || (result->phase == 1 && !changed))
        return;
    for (slot = 0; slot < NET_SESSION_CAPACITY; ++slot)
    {
        if (online_game.cars[slot] >= VEHICLE_VARIANT_COUNT)
            continue;
        if (leader == NET_SESSION_CAPACITY || result->frags[slot] > best)
        {
            best = result->frags[slot];
            leader = slot;
            tied = 0;
        }
        else if (result->frags[slot] == best)
            tied = 1;
    }
    if (leader == NET_SESSION_CAPACITY || (!result->phase && (!online_game.settings.score_limit || best < (sint32)online_game.settings.score_limit) && (!online_game.settings.minutes || result->elapsed < online_game.settings.minutes * FIELD_RATE * 60u)))
        return;
    result->phase = tied ? 1 : 2;
    result->winner = tied ? NET_SESSION_CAPACITY : leader;
}

void online_game_untarget(VEHICLE *vehicle)
{
    vehicle->rigid.object.flags &= ~0x4000u;
    for (uint32 slot = 0; slot < NET_SESSION_CAPACITY; ++slot)
    {
        VEHICLE *actor = online_game_actor(slot);
        if (!actor || actor->target.object != &vehicle->rigid.object)
            continue;
        actor->rigid.object.flags &= ~0x10000000u;
        actor->controls.target_lock_timer = 0;
        object_ref_clear(&actor->target);
    }
}

void online_game_death(VEHICLE *vehicle)
{
    online_game_untarget(vehicle);
    if (vehicle->camera != NULL && !online_game.replaying)
        vehicle->camera->object.flags |= 0x20000;
    object_ref_clear(&vehicle->target);
}

void online_game_end(void)
{
    uint32 slot, match = online_game.match;
    const NET_SESSION_VIEW *view = net_session_view(online_game.session);
    sint32 finished = online_game_return_ready() || (online_game.joining && view->admitted && view->match == match && view->finished);
    online_world_end();
    for (slot = 0; slot < NET_SESSION_CAPACITY; ++slot)
    {
        object_ref_clear(&online_game.actors[slot]);
    }
    match_state = online_game.saved;
    input_players_end();
    memset(&online_game, 0, sizeof(online_game));
    online_ui_game_exit(match, finished);
}
#endif
