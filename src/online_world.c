#include "online_world.h"

#if USE_NET
    #include <stdlib.h>
    #include <string.h>
    #include "game.h"
    #include "object.h"
    #include "camera.h"
    #include "vehicle.h"
    #include "projectile.h"
    #include "weapon.h"
    #include "effect.h"
    #include "level.h"
    #include "hd.h"
    #include "dll/oilfield.h"
    #include "dll/scrtbase.h"
    #include "dll/airgrave.h"
    #include "dll/canynlnd.h"
    #include "dll/casnocty.h"
    #include "dll/skiresrt.h"
    #include "dll/wildwest.h"
    #include "dll/hoovrdam.h"
    #include "dll/vallyfrm.h"
    #include "dll/sandfact.h"

    #define ONLINE_TYPE(name, maps) extern const OBJECT_TYPE name;
    #define ONLINE_FACTORY(name, maps) extern const OBJECT_FACTORY name;
    #define ONLINE_HANDLER(name, type, maps) extern const OBJECT_HANDLER name;
    #define ONLINE_VARIANT(index)
    #include "online_world_ids.inc"
    #undef ONLINE_TYPE
    #undef ONLINE_FACTORY
    #undef ONLINE_HANDLER
    #undef ONLINE_VARIANT

extern const OBJECT_FACTORY variant_factories[12];

enum
{
    ONLINE_SOURCE_TYPE = 1,
    ONLINE_SOURCE_FACTORY,
    ONLINE_SOURCE_HANDLER
};

    #define ONLINE_TYPE(name, maps) {ONLINE_SOURCE_TYPE, &name, NULL, maps},
    #define ONLINE_FACTORY(name, maps) {ONLINE_SOURCE_FACTORY, &name, NULL, maps},
    #define ONLINE_HANDLER(name, type, maps) {ONLINE_SOURCE_HANDLER, &name, type, maps},
    #define ONLINE_VARIANT(index) {ONLINE_SOURCE_FACTORY, &variant_factories[index], NULL, 0x3FF},

static const struct
{
    uint32 kind;
    const void *value;
    const OBJECT_TYPE *type;
    uint16 maps;
} online_sources[] = {
    {0, NULL, NULL, 0x3FF},

    #include "online_world_ids.inc"
};
    #undef ONLINE_TYPE
    #undef ONLINE_FACTORY
    #undef ONLINE_HANDLER
    #undef ONLINE_VARIANT

static uint32 online_world_source_id(uint32 kind, const void *value)
{
    uint32 index;
    if (value == NULL)
        return 0;
    for (index = 1; index < sizeof(online_sources) / sizeof(*online_sources); ++index)
    {
        if (online_sources[index].kind == kind && online_sources[index].value == value)
            return index;
    }
    return 0xFFFFFFFFu;
}

static sint32 online_world_source_map(const uint8 *data)
{
    static const OBJECT_TYPE *const controllers[10] = {NULL, &sand_factory_type, NULL, NULL, NULL, &hoover_controller_type, &valley_controller_type, NULL, &canyon_controller_type, &ski_controller_type};
    uint32 index;
    if (match_state.arena >= 10)
        return 0;
    for (index = 0; index < 3; ++index)
    {
        uint32 id = data[index * 2] | (uint32)data[index * 2 + 1] << 8;
        if (!(online_sources[id].maps & (1u << match_state.arena)))
            return 0;
        if (online_sources[id].maps != 0x3FF && controllers[match_state.arena] != NULL && (level_objects.controller == NULL || level_objects.controller->type != controllers[match_state.arena]))
            return 0;
    }
    return 1;
}

sint32 online_world_source_write(const OBJECT *object, uint8 *data, uint32 size)
{
    uint32 ids[4], index;
    if (object == NULL || object->type == NULL || data == NULL || size != ONLINE_SOURCE_BYTES)
        return 0;
    ids[0] = online_world_source_id(ONLINE_SOURCE_TYPE, object->type);
    ids[1] = online_world_source_id(ONLINE_SOURCE_FACTORY, object->factory);
    ids[2] = online_world_source_id(ONLINE_SOURCE_HANDLER, object->handler);
    ids[3] = 0;
    if (object->res != NULL)
    {
        for (index = 0; index < RESOURCE_LIBRARY_CAPACITY; ++index)
        {
            if (index != 16 && index != 17 && res_library[index] == object->res)
                break;
        }
        if (index == RESOURCE_LIBRARY_CAPACITY)
            return 0;
        ids[3] = index + 1;
    }
    for (index = 0; index < 4; ++index)
    {
        if (ids[index] > 65535)
            return 0;
    }
    for (index = 0; index < 4; ++index)
    {
        data[index * 2] = (uint8)ids[index];
        data[index * 2 + 1] = (uint8)(ids[index] >> 8);
    }
    return 1;
}

sint32 online_world_source_read(const uint8 *data, uint32 size, ONLINE_OBJECT_SOURCE *source)
{
    uint32 ids[4], index;
    ONLINE_OBJECT_SOURCE decoded;
    if (data == NULL || source == NULL || size != ONLINE_SOURCE_BYTES)
        return 0;
    for (index = 0; index < 4; ++index)
    {
        ids[index] = data[index * 2] | (uint32)data[index * 2 + 1] << 8;
    }
    if (!ids[0] || ids[3] == 17 || ids[3] == 18 || ids[3] > RESOURCE_LIBRARY_CAPACITY || (ids[3] && res_library[ids[3] - 1] == NULL))
        return 0;
    for (index = 0; index < 3; ++index)
    {
        uint32 kind = index + ONLINE_SOURCE_TYPE;
        if (ids[index] >= sizeof(online_sources) / sizeof(*online_sources) || (ids[index] && online_sources[ids[index]].kind != kind))
            return 0;
    }
    decoded.type = online_sources[ids[0]].value;
    decoded.factory = online_sources[ids[1]].value;
    decoded.handler = online_sources[ids[2]].value;
    decoded.resource = ids[3] ? res_library[ids[3] - 1] : NULL;
    *source = decoded;
    return 1;
}

static sint32 online_world_local_type(const OBJECT_TYPE *type)
{
    return type == &follow_camera_type || type == &effect_flash_type;
}

static struct
{
    OBJECT_REF objects[NET_SESSION_ENTITY_SLOTS];
    uint32 generations[NET_SESSION_ENTITY_SLOTS];
    uint32 cursor;
    sint32 active, failed;
} online_world;

typedef struct ONLINE_WORLD_STAGE
{
    OBJECT *objects[NET_SESSION_ENTITY_SLOTS];
    uint32 generations[NET_SESSION_ENTITY_SLOTS];
    // commit starts only after the last object payload has been validated
    union
    {
        struct
        {
            uint32 common[NET_SESSION_ENTITY_SLOTS], payload[NET_SESSION_ENTITY_SLOTS];
            uint32 common_size[NET_SESSION_ENTITY_SLOTS], payload_size[NET_SESSION_ENTITY_SLOTS];
        } offsets;
        OBJECT *old[NET_SESSION_ENTITY_SLOTS];
    } scratch;
    uint32 components[5], sizes[5];
    uint32 cursor, count, controller, sun, nodes;
} ONLINE_WORLD_STAGE;

static ONLINE_WORLD_STAGE *online_world_stage;
static sint32 online_world_stage_graph(ONLINE_WORLD_STAGE *stage);

static OBJECT *online_world_at(uint32 slot)
{
    return online_world_stage != NULL ? online_world_stage->objects[slot] : online_world.objects[slot].object;
}

static OBJECT *online_world_controller(void)
{
    return online_world_stage != NULL ? online_world_find(online_world_stage->controller) : level_objects.controller;
}

static uint32 online_world_fixed_size(const OBJECT_TYPE *type)
{
    if (type == &object_base_type || type == &debris_type || type == &effect_tumble_type)
        return 1;
    if (type == &grp_particle_type)
        return 22;
    if (type == &spark_particle_type)
        return 13;
    if (type == &effect_particle_type)
        return 12;
    if (type == &particle_emitter_type)
        return 16;
    if (type == &spiral_emitter_type)
        return 20;
    if (type == &spiral_particle_type)
        return 18;
    if (type == &splash_emitter_type)
        return 8;
    if (type == &mine_particle_type)
        return 12;
    if (type == &swarm_particle_type)
        return 13;
    if (type == &cloud_strike_type)
        return 6;
    if (type == &cloud_impact_type || type == &quake_impact_type)
        return 4;
    if (type == &scatter_projectile_type)
        return 18;
    if (type == &quake_type)
        return ONLINE_QUAKE_BYTES;
    if (type == &damage_stage_timer_type || type == &oil_sphere_type || type == &oil_pipe_type)
        return 4;
    if (type == &oil_sphere_fragment_type)
        return 20;
    if (type == &oil_particle_type)
        return 12;
    if (type == &oil_emitter_type)
        return 20;
    if (type == &level_light_type)
        return 18;
    if (type == &secret_turret_type || type == &secret_missile_silo_type)
        return 4;
    if (type == &secret_ground_wave_type)
        return ONLINE_SECRET_WAVE_BYTES;
    if (type == &secret_rocket_smoke_type)
        return 14;
    if (type == &secret_homing_rocket_type)
        return 18;
    if (type == &secret_proto_saucer_type)
        return 32;
    if (type == &secret_aurora_type)
        return 36;
    if (type == &bomber_type)
        return 36;
    if (type == &bomb_type || type == &casino_steam_type || type == &canyon_controller_type)
        return 12;
    if (type == &canyon_rock_type)
        return 32;
    if (type == &canyon_beam_type)
        return 8;
    if (type == &ski_gondola_type)
        return 4;
    if (type == &ski_ball_type || type == &wildwest_tumbleweed_type)
        return 20;
    if (type == &wildwest_train_type)
        return 52;
    if (type == &hoover_controller_type || type == &valley_controller_type)
        return 13;
    if (type == &sand_factory_type)
        return 5;
    if (type == &ski_controller_type)
        return 25;
    if (type == &terrain_deform_type)
        return TERRAIN_DEFORM_CELL_COUNT * 2;
    return 0;
}

sint32 online_world_ok(void)
{
    return online_world.active && !online_world.failed;
}

sint32 online_world_validate(void)
{
    uint32 slot;
    uint8 source[ONLINE_SOURCE_BYTES];
    if (!online_world_ok())
        return 0;
    for (slot = 0; slot < NET_SESSION_ENTITY_SLOTS; ++slot)
    {
        const OBJECT *object = online_world.objects[slot].object;
        if (object != NULL && !online_world_source_write(object, source, sizeof(source)))
        {
            online_world.failed = 1;
            return 0;
        }
        if (object != NULL && (object->type == &vehicle_type || object->type == &vehicle_wheel_type || object->type == &projectile_type || object->type == &weapon_type || object->type == &critter_type || object->type == &wildwest_dust_type || object->type == &blimp_type || object->type == &casino_water_type || online_world_fixed_size(object->type)) && !online_world_payload_write(object, NULL, 0))
        {
            online_world.failed = 1;
            return 0;
        }
        if (object != NULL && !online_world_object_write(object, NULL, 0))
        {
            online_world.failed = 1;
            return 0;
        }
    }
    return 1;
}

OBJECT *online_world_find(uint32 identity)
{
    uint32 slot = identity & NET_SESSION_ENTITY_SLOTS;
    if (!online_world.active || !slot || !(identity >> NET_SESSION_ENTITY_BITS))
        return NULL;
    --slot;
    if (online_world_stage != NULL)
        return online_world_stage->generations[slot] == identity >> NET_SESSION_ENTITY_BITS ? online_world_stage->objects[slot] : NULL;
    if (online_world.generations[slot] != identity >> NET_SESSION_ENTITY_BITS)
        return NULL;
    return online_world.objects[slot].object;
}

void online_world_release(OBJECT *object)
{
    uint32 identity = object->net_id;
    if (identity && online_world_find(identity) == object)
        object_ref_clear(&online_world.objects[(identity & NET_SESSION_ENTITY_SLOTS) - 1]);
    object->net_id = 0;
}

void online_world_end(void)
{
    uint32 slot;
    for (slot = 0; slot < NET_SESSION_ENTITY_SLOTS; ++slot)
    {
        OBJECT *object = online_world.objects[slot].object;
        if (object != NULL)
            object->net_id = 0;
        object_ref_clear(&online_world.objects[slot]);
    }
    memset(&online_world, 0, sizeof(online_world));
}

void online_world_begin(void)
{
    online_world_end();
    online_world.active = 1;
    online_world.cursor = NET_SESSION_CAPACITY;
}

static sint32 online_world_bind(OBJECT *object, uint32 slot)
{
    if (online_world.objects[slot].object != NULL || online_world.generations[slot] == (0xFFFFFFFFu >> NET_SESSION_ENTITY_BITS))
        return 0;
    online_world_release(object);
    object->net_id = (++online_world.generations[slot] << NET_SESSION_ENTITY_BITS) | (slot + 1);
    object_ref_set(&online_world.objects[slot], NULL, object);
    return 1;
}

void online_world_track(OBJECT *object)
{
    uint32 count;
    if (!online_world_ok() || online_world_local_type(object->type) || object->net_id)
        return;
    if (online_world_source_id(ONLINE_SOURCE_TYPE, object->type) == 0xFFFFFFFFu)
    {
        online_world.failed = 1;
        return;
    }
    for (count = NET_SESSION_CAPACITY; count < NET_SESSION_ENTITY_SLOTS; ++count)
    {
        uint32 slot = online_world.cursor++;
        if (online_world.cursor == NET_SESSION_ENTITY_SLOTS)
            online_world.cursor = NET_SESSION_CAPACITY;
        if (online_world_bind(object, slot))
            return;
    }
    online_world.failed = 1;
}

sint32 online_world_actor(OBJECT *object, uint32 slot)
{
    if (!online_world_ok() || object == NULL || slot >= NET_SESSION_CAPACITY || online_world_local_type(object->type))
        return 0;
    if ((object->net_id & NET_SESSION_ENTITY_SLOTS) == slot + 1 && online_world_find(object->net_id) == object)
        return 1;
    if (online_world_bind(object, slot))
        return 1;
    online_world.failed = 1;
    return 0;
}

typedef struct ONLINE_CODEC
{
    uint8 *output;
    const uint8 *input;
    uint32 size, position;
    sint32 failed;
} ONLINE_CODEC;

static uint32 online_world_field(ONLINE_CODEC *codec, uint32 value, uint32 bytes)
{
    uint32 index;
    if (codec->failed || !bytes || bytes > 4 || codec->position > codec->size || bytes > codec->size - codec->position)
    {
        codec->failed = 1;
        return 0;
    }
    if (codec->input != NULL)
    {
        value = 0;
        for (index = 0; index < bytes; ++index)
        {
            value |= (uint32)codec->input[codec->position + index] << (index * 8);
        }
    }
    else if (codec->output != NULL)
    {
        for (index = 0; index < bytes; ++index)
        {
            codec->output[codec->position + index] = (uint8)(value >> (index * 8));
        }
    }
    codec->position += bytes;
    return value;
}

    #define ONLINE_U8(field) field = (uint8)online_world_field(codec, (uint8)field, 1)
    #define ONLINE_S8(field) field = (sint8)online_world_field(codec, (uint8)field, 1)
    #define ONLINE_U16(field) field = (uint16)online_world_field(codec, (uint16)field, 2)
    #define ONLINE_S16(field) field = (sint16)online_world_field(codec, (uint16)field, 2)
    #define ONLINE_U32(field) field = online_world_field(codec, field, 4)
    #define ONLINE_S32(field) field = (sint32)online_world_field(codec, (uint32)field, 4)

typedef struct ONLINE_SIMULATION
{
    uint32 tick, frame_count;
    uint16 animation_tick;
    RANDOM_GENERATOR random;
    PAD_INPUT controls[NET_SESSION_CAPACITY];
} ONLINE_SIMULATION;

static sint32 online_world_controls_valid(const PAD_INPUT *controls)
{
    uint32 slot;
    for (slot = 0; slot < NET_SESSION_CAPACITY; ++slot)
    {
        const PAD_INPUT *input = &controls[slot];
        if (input->type < 2 || input->type > 5 || input->repeat_ticks > 20 || ((input->buttons >> 16) & ~input->buttons) || ((input->raw_buttons >> 16) & ~input->raw_buttons))
            return 0;
    }
    return 1;
}

static void online_world_simulation_fields(ONLINE_CODEC *codec, ONLINE_SIMULATION *state)
{
    uint32 slot;
    ONLINE_U32(state->tick);
    ONLINE_U16(state->animation_tick);
    ONLINE_U32(state->frame_count);
    ONLINE_U32(state->random.state);
    ONLINE_U8(state->random.feedback);
    for (slot = 0; slot < NET_SESSION_CAPACITY; ++slot)
    {
        PAD_INPUT *input = &state->controls[slot];
        ONLINE_S16(input->type);
        ONLINE_U16(input->repeat_ticks);
        ONLINE_U32(input->dir_history);
        ONLINE_U32(input->buttons);
        ONLINE_U32(input->raw_buttons);
        ONLINE_U32(input->axes.packed);
        ONLINE_U32(input->prev_axes.packed);
    }
}

uint32 online_world_simulation_write(uint8 *data, uint32 capacity)
{
    ONLINE_SIMULATION state;
    ONLINE_CODEC codec = {data, NULL, capacity, 0, 0};
    uint32 slot;
    if (!input_players_active() || (data == NULL && capacity))
        return 0;
    for (slot = 0; slot < NET_SESSION_CAPACITY; ++slot)
    {
        state.controls[slot] = *input_player(slot);
    }
    if (!online_world_controls_valid(state.controls))
        return 0;
    if (data == NULL)
        return ONLINE_SIMULATION_BYTES;
    if (capacity < ONLINE_SIMULATION_BYTES)
        return 0;
    state.tick = game_clock.sim_tick;
    state.animation_tick = game_clock.anim_tick;
    state.frame_count = game_clock.frame_count;
    state.random = random_get_state();
    online_world_simulation_fields(&codec, &state);
    return codec.failed || codec.position != ONLINE_SIMULATION_BYTES ? 0 : ONLINE_SIMULATION_BYTES;
}

sint32 online_world_simulation_read(const uint8 *data, uint32 size)
{
    ONLINE_SIMULATION state = {0};
    ONLINE_CODEC codec = {NULL, data, size, 0, 0};
    uint32 slot;
    if (!input_players_active() || data == NULL || size != ONLINE_SIMULATION_BYTES)
        return 0;
    online_world_simulation_fields(&codec, &state);
    if (codec.failed || codec.position != size || !online_world_controls_valid(state.controls))
        return 0;
    for (slot = 0; slot < NET_SESSION_CAPACITY; ++slot)
    {
        *input_player(slot) = state.controls[slot];
    }
    game_clock.sim_tick = state.tick;
    game_clock.anim_tick = state.animation_tick;
    game_clock.frame_count = state.frame_count;
    random_set_state(state.random);
    return 1;
}

static void online_world_path_fields(ONLINE_CODEC *codec, NAV_PATH_STATE *path)
{
    ONLINE_S16(path->status);
    ONLINE_U16(path->idx);
    ONLINE_U32(path->count);
    ONLINE_S32(path->target_x);
    ONLINE_S32(path->target_z);
}

static sint32 online_world_path_valid(const NAV_PATH_STATE *path)
{
    if (path->status < -1 || path->status > 1 || path->idx >= NAV_PATH_LIMIT || path->count > NAV_PATH_LIMIT)
        return 0;
    if (!path->count)
        return path->points == NULL;
    return path->points != NULL && path->count >= 2 && path->idx < path->count && !path->points[path->count - 1].x && !path->points[path->count - 1].z;
}

uint32 online_world_path_write(const NAV_PATH_STATE *path, uint8 *data, uint32 capacity)
{
    ONLINE_CODEC state = {data, NULL, capacity, 0, 0}, *codec = &state;
    NAV_PATH_STATE fields;
    uint32 index, size;
    if (path == NULL || !online_world_path_valid(path))
        return 0;
    size = ONLINE_PATH_HEADER + path->count * 4;
    if (data == NULL)
        return capacity ? 0 : size;
    if (capacity < size)
        return 0;
    fields = *path;
    online_world_path_fields(codec, &fields);
    for (index = 0; index < path->count; ++index)
    {
        NAV_PATH_POINT point = path->points[index];
        ONLINE_S16(point.x);
        ONLINE_S16(point.z);
    }
    return state.failed ? 0 : state.position;
}

sint32 online_world_path_read(NAV_PATH_STATE *path, const uint8 *data, uint32 size)
{
    ONLINE_CODEC state = {NULL, data, size, 0, 0}, *codec = &state;
    NAV_PATH_STATE decoded = {0};
    uint32 index;
    if (path == NULL || data == NULL || size < ONLINE_PATH_HEADER)
        return 0;
    online_world_path_fields(codec, &decoded);
    if (decoded.status < -1 || decoded.status > 1 || decoded.idx >= NAV_PATH_LIMIT || decoded.count > NAV_PATH_LIMIT || size != ONLINE_PATH_HEADER + decoded.count * 4)
        return 0;
    if (decoded.count)
    {
        if (decoded.count < 2 || decoded.idx >= decoded.count || data[size - 4] || data[size - 3] || data[size - 2] || data[size - 1])
            return 0;
        decoded.points = malloc(decoded.count * sizeof(*decoded.points));
        if (decoded.points == NULL)
            return 0;
        for (index = 0; index < decoded.count; ++index)
        {
            NAV_PATH_POINT *point = &decoded.points[index];
            point->x = (sint16)online_world_field(codec, 0, 2);
            point->z = (sint16)online_world_field(codec, 0, 2);
        }
    }
    navigation_release_path(path);
    *path = decoded;
    return 1;
}

typedef union ONLINE_PAYLOAD
{
    VEHICLE vehicle;
    VEHICLE_WHEEL wheel;
    PROJECTILE projectile;
    WEAPON weapon;
    GROUP_PARTICLE group;
    SPARK_PARTICLE spark;
    EFFECT_PARTICLE particle;
    PARTICLE_EMITTER emitter;
    SPIRAL_EMITTER spiral_emitter;
    SPIRAL_PARTICLE spiral_particle;
    SPLASH_EMITTER splash;
    MINE_PARTICLE mine;
    SWARM_PARTICLE swarm;
    CLOUD_STRIKE cloud;
    OWNED_PROJECTILE owned;
    CRITTER_PROJECTILE critter;
    SCATTER_PROJECTILE scatter;
    QUAKE_EFFECT quake;
    DAMAGE_STAGE_TIMER damage_timer;
    LEVEL_LIGHT light;
    OIL_SPHERE oil_sphere;
    OIL_SPHERE_FRAGMENT oil_fragment;
    OIL_PARTICLE oil_particle;
    OIL_EMITTER oil_emitter;
    OIL_PIPE oil_pipe;
    SECRET_TURRET secret_turret;
    SECRET_GROUND_WAVE secret_wave;
    SECRET_ROCKET_SMOKE secret_smoke;
    SECRET_HOMING_ROCKET secret_rocket;
    SECRET_MISSILE_SILO secret_silo;
    RIGID_OBJECT rigid;
    SECRET_AURORA secret_aurora;
    AIRGRAVE_BOMBER bomber;
    AIRGRAVE_BOMB bomb;
    CANYON_CONTROLLER canyon;
    CANYON_ROCK rock;
    CANYON_BEAM beam;
    CASINO_STEAM steam;
    SKI_GONDOLA gondola;
    SKI_BALL ball;
    WILDWEST_TRAIN train;
    WILDWEST_DUST dust;
    CASINO_BLIMP blimp;
    WILDWEST_TUMBLEWEED tumbleweed;
    HOOVER_CONTROLLER hoover;
    VALLEY_CONTROLLER valley;
    SAND_FACTORY sand;
    SKI_CONTROLLER ski;
    TERRAIN_DEFORMATION deform;
} ONLINE_PAYLOAD;

static RESOURCE *online_world_resource(uint32 owner);
static uint32 online_world_resource_id(const RESOURCE *resource);

static sint32 online_world_curve_id(const ROAD_CURVE *curve, uint32 *reference)
{
    uint32 owner, index;
    reference[0] = reference[1] = 0;
    if (curve == NULL)
        return 1;
    if (road_graph.junctions == NULL)
        return 0;
    for (owner = 0; owner < road_graph.junction_count; ++owner)
    {
        const ROAD_JUNCTION *junction = road_graph.junctions[owner];
        if (junction == NULL || junction->curves == NULL)
            continue;
        for (index = 0; index < junction->curve_count; ++index)
        {
            if (junction->curves[index] == curve)
            {
                reference[0] = owner + 1;
                reference[1] = index;
                return 1;
            }
        }
    }
    return 0;
}

static sint32 online_world_curve_find(const uint32 *reference, ROAD_CURVE **curve)
{
    const ROAD_JUNCTION *junction;
    *curve = NULL;
    if (!reference[0])
        return !reference[1];
    if (road_graph.junctions == NULL || reference[0] > road_graph.junction_count)
        return 0;
    junction = road_graph.junctions[reference[0] - 1];
    if (junction == NULL || junction->curves == NULL || reference[1] >= junction->curve_count || junction->curves[reference[1]] == NULL)
        return 0;
    *curve = junction->curves[reference[1]];
    return 1;
}

static sint32 online_world_reference_type(uint32 identity, const OBJECT_TYPE *type)
{
    const OBJECT *object = online_world_find(identity);
    return !identity || (object != NULL && object->type == type);
}

static sint32 online_world_canyon_valid(const OBJECT *object, const CANYON_CONTROLLER *state, const uint32 *ids)
{
    if (object->type == &canyon_controller_type)
        return online_world_reference_type(ids[0], &canyon_rock_type) && online_world_reference_type(ids[1], &canyon_rock_type) && state->rock_count <= 6 && (!!ids[0] == !!state->rock_count) && (!!ids[1] == !!state->rock_count) && (state->rock_count != 1 || ids[0] == ids[1]) && (state->rock_count <= 1 || ids[0] != ids[1]);
    if (object->type == &canyon_rock_type)
        return online_world_reference_type(ids[0], &canyon_controller_type) && online_world_reference_type(ids[1], &canyon_rock_type) && online_world_reference_type(ids[2], &canyon_rock_type) && (ids[0] || (!ids[1] && !ids[2])) && online_world_find(ids[1]) != object && online_world_find(ids[2]) != object;
    return 1;
}

static sint32 online_world_fragment_valid(const OBJECT *object, uint32 kind)
{
    return kind <= 65535 && online_world_resource_id(object->res) && object->res->templates != NULL && kind < object->res->template_count;
}

static sint32 online_world_emitter_resource(OBJECT *object, uint32 *owner, sint32 decode)
{
    RESOURCE **resource;
    uint32 kind;
    if (object->type == &particle_emitter_type)
    {
        resource = &((PARTICLE_EMITTER *)object)->res;
        kind = ((PARTICLE_EMITTER *)object)->tpl;
    }
    else if (object->type == &spiral_emitter_type)
    {
        resource = &((SPIRAL_EMITTER *)object)->res;
        kind = ((SPIRAL_EMITTER *)object)->tpl;
    }
    else if (object->type == &splash_emitter_type)
    {
        resource = &((SPLASH_EMITTER *)object)->res;
        kind = ((SPLASH_EMITTER *)object)->child_template;
    }
    else
        return 1;
    if (decode)
        *resource = online_world_resource(*owner);
    else
        *owner = online_world_resource_id(*resource);
    return *owner && *resource != NULL && (*resource)->templates != NULL && kind < (*resource)->template_count;
}

static void online_world_rigid_fields(ONLINE_CODEC *codec, RIGID_OBJECT *rigid)
{
    uint32 axis;
    for (axis = 0; axis < 3; ++axis)
    {
        ONLINE_S32(rigid->vel.v[axis]);
        ONLINE_S32(rigid->angular_vel.v[axis]);
        ONLINE_S16(rigid->inverse_inertia.v[axis]);
    }
    ONLINE_U16(rigid->mass);
}

static void online_world_rolling_fields(ONLINE_CODEC *codec, VECTOR3 *velocity, SVECTOR *spin, uint16 *scale)
{
    uint32 axis;
    for (axis = 0; axis < 3; ++axis)
    {
        ONLINE_S32(velocity->v[axis]);
    }
    ONLINE_S16(spin->vx);
    ONLINE_S16(spin->vy);
    ONLINE_S16(spin->vz);
    ONLINE_U16(*scale);
}

static void online_world_payload_fields(ONLINE_CODEC *codec, OBJECT *object, uint32 *references)
{
    uint32 index;
    if (object->type == &vehicle_type)
    {
        VEHICLE *vehicle = (VEHICLE *)object;
        VEHICLE_CONTROLS *controls = &vehicle->controls;
        online_world_rigid_fields(codec, &vehicle->rigid);
        ONLINE_S32(vehicle->speed);
        ONLINE_S16(controls->steering);
        ONLINE_S16(controls->throttle);
        ONLINE_S16(controls->steering_base);
        ONLINE_S16(controls->steering_speed);
        ONLINE_U16(controls->throttle_limit);
        ONLINE_U16(controls->special_cooldown);
        ONLINE_U16(controls->ai_sound_timer);
        ONLINE_S8(controls->gear);
        ONLINE_U8(controls->sel_weapon);
        ONLINE_U8(controls->drag);
        ONLINE_S8(controls->burnout_count);
        ONLINE_U8(controls->combo_timer);
        ONLINE_S8(controls->combo_target_id);
        ONLINE_U8(controls->combo_weapon_template);
        ONLINE_U8(controls->combo_count);
        ONLINE_U8(controls->combo_total);
        ONLINE_U8(controls->totaled_count);
        ONLINE_U16(controls->target_lock_timer);
        ONLINE_U16(controls->death_timer);
        ONLINE_U8(vehicle->variant);
        if (codec->input != NULL || object->handler == &hoover_vehicle_return_handler)
            ONLINE_U8(vehicle->aux_kind);
        else
            online_world_field(codec, 0, 1);
        ONLINE_S32(vehicle->ground_offset);
        ONLINE_S32(vehicle->air_drag);
        ONLINE_S16(vehicle->target_id);
        for (index = 0; index <= VEHICLE_NODE_COUNT; ++index)
        {
            ONLINE_U32(references[index]);
        }
        for (index = 0; index < VEHICLE_TIMER_COUNT; ++index)
        {
            ONLINE_U16(vehicle->timer[index]);
        }
    }
    else if (object->type == &vehicle_wheel_type)
    {
        VEHICLE_WHEEL *wheel = (VEHICLE_WHEEL *)object;
        ONLINE_S32(wheel->compression_limit);
        ONLINE_S32(wheel->rest_y);
        ONLINE_S32(wheel->initial_y);
        ONLINE_S16(wheel->spring);
        ONLINE_S16(wheel->damper);
        ONLINE_S32(wheel->radius);
        ONLINE_S32(wheel->spin_scale);
        ONLINE_S32(wheel->spin_vel);
    }
    else if (object->type == &projectile_type)
    {
        PROJECTILE *projectile = (PROJECTILE *)object;
        ONLINE_U32(references[0]);
        ONLINE_U32(references[1]);
        for (index = 0; index < 3; ++index)
        {
            ONLINE_S32(projectile->vel.v[index]);
        }
        ONLINE_S16(projectile->timer[0]);
        ONLINE_S16(projectile->timer[1]);
    }
    else if (object->type == &weapon_type)
    {
        references[0] = online_world_field(codec, references[0], 2);
        ONLINE_U32(references[1]);
    }
    else if (object->type == &grp_particle_type)
    {
        GROUP_PARTICLE *particle = (GROUP_PARTICLE *)object;
        for (index = 0; index < 3; ++index)
        {
            ONLINE_S16(particle->spin.v[index]);
            ONLINE_S32(particle->vel.v[index]);
        }
        ONLINE_U32(particle->lifetime);
    }
    else if (object->type == &spark_particle_type)
    {
        SPARK_PARTICLE *particle = (SPARK_PARTICLE *)object;
        for (index = 0; index < 3; ++index)
        {
            ONLINE_S32(particle->vel.v[index]);
        }
        ONLINE_U8(particle->lifetime);
    }
    else if (object->type == &effect_particle_type)
    {
        EFFECT_PARTICLE *particle = (EFFECT_PARTICLE *)object;
        for (index = 0; index < 3; ++index)
        {
            ONLINE_S32(particle->vel.v[index]);
        }
    }
    else if (object->type == &particle_emitter_type)
    {
        PARTICLE_EMITTER *emitter = (PARTICLE_EMITTER *)object;
        ONLINE_U16(emitter->timer);
        ONLINE_U16(emitter->period);
        ONLINE_S32(emitter->speed);
        ONLINE_S32(emitter->vertical);
        ONLINE_U16(emitter->tpl);
        references[0] = online_world_field(codec, references[0], 2);
    }
    else if (object->type == &spiral_emitter_type)
    {
        SPIRAL_EMITTER *emitter = (SPIRAL_EMITTER *)object;
        ONLINE_U16(emitter->timer);
        ONLINE_U16(emitter->period);
        ONLINE_U32(emitter->radial_step);
        ONLINE_S32(emitter->vertical);
        ONLINE_U16(emitter->phase_step);
        ONLINE_U16(emitter->pitch_step);
        ONLINE_U16(emitter->tpl);
        references[0] = online_world_field(codec, references[0], 2);
    }
    else if (object->type == &spiral_particle_type)
    {
        SPIRAL_PARTICLE *particle = (SPIRAL_PARTICLE *)object;
        ONLINE_U16(particle->phase_step);
        ONLINE_U16(particle->pitch_step);
        ONLINE_U16(particle->orbit_phase);
        ONLINE_S32(particle->vertical_vel);
        ONLINE_U32(particle->radius);
        ONLINE_U32(particle->radial_step);
    }
    else if (object->type == &splash_emitter_type)
    {
        SPLASH_EMITTER *emitter = (SPLASH_EMITTER *)object;
        ONLINE_U16(emitter->timer);
        ONLINE_U16(emitter->interval);
        ONLINE_U16(emitter->child_template);
        references[0] = online_world_field(codec, references[0], 2);
    }
    else if (object->type == &mine_particle_type)
    {
        MINE_PARTICLE *particle = (MINE_PARTICLE *)object;
        for (index = 0; index < 3; ++index)
        {
            ONLINE_S32(particle->vel.v[index]);
        }
    }
    else if (object->type == &swarm_particle_type)
    {
        SWARM_PARTICLE *particle = (SWARM_PARTICLE *)object;
        for (index = 0; index < 3; ++index)
        {
            ONLINE_S32(particle->vel.v[index]);
        }
        ONLINE_U8(particle->lifetime);
    }
    else if (object->type == &cloud_strike_type)
    {
        ONLINE_U32(references[0]);
        ONLINE_U16(((CLOUD_STRIKE *)object)->age);
    }
    else if (object->type == &cloud_impact_type || object->type == &quake_impact_type)
    {
        ONLINE_U32(references[0]);
    }
    else if (object->type == &scatter_projectile_type)
    {
        SCATTER_PROJECTILE *projectile = (SCATTER_PROJECTILE *)object;
        ONLINE_U32(references[0]);
        for (index = 0; index < 3; ++index)
        {
            ONLINE_S32(projectile->vel.v[index]);
        }
        ONLINE_U16(projectile->age);
    }
    else if (object->type == &critter_type)
    {
        CRITTER_PROJECTILE *projectile = (CRITTER_PROJECTILE *)object;
        ONLINE_U32(references[0]);
        ONLINE_U32(references[1]);
        ONLINE_S32(projectile->target_id);
        for (index = 0; index < 3; ++index)
        {
            ONLINE_S32(projectile->vel.v[index]);
        }
    }
    else if (object->type == &quake_type)
    {
        QUAKE_EFFECT *quake = (QUAKE_EFFECT *)object;
        uint32 row, column;
        ONLINE_U32(references[0]);
        ONLINE_U32(quake->tick);
        for (row = 0; row < 32; ++row)
        {
            for (column = 0; column < 32; ++column)
            {
                ONLINE_S16(quake->cur[row][column]);
                ONLINE_S16(quake->prev[row][column]);
                ONLINE_U8(quake->radial[row][column]);
            }
        }
    }
    else if (object->type == &damage_stage_timer_type || object->type == &oil_pipe_type)
    {
        ONLINE_U32(references[0]);
    }
    else if (object->type == &oil_sphere_type)
    {
        ONLINE_U32(((OIL_SPHERE *)object)->fragment_template);
    }
    else if (object->type == &oil_sphere_fragment_type)
    {
        OIL_SPHERE_FRAGMENT *fragment = (OIL_SPHERE_FRAGMENT *)object;
        online_world_rolling_fields(codec, &fragment->vel, &fragment->spin, &fragment->spin_scale);
    }
    else if (object->type == &oil_particle_type)
    {
        OIL_PARTICLE *particle = (OIL_PARTICLE *)object;
        for (index = 0; index < 3; ++index)
        {
            ONLINE_S32(particle->vel.v[index]);
        }
    }
    else if (object->type == &oil_emitter_type)
    {
        OIL_EMITTER *emitter = (OIL_EMITTER *)object;
        ONLINE_U16(emitter->timer);
        ONLINE_U16(emitter->period);
        ONLINE_U32(emitter->speed_xz);
        ONLINE_U32(emitter->speed_y);
        ONLINE_U32(emitter->speed_z);
        ONLINE_U32(references[0]);
    }
    else if (object->type == &level_light_type)
    {
        LEVEL_LIGHT *light = (LEVEL_LIGHT *)object;
        ONLINE_U32(light->color.rgbc);
        ONLINE_U32(light->min_distance);
        ONLINE_U32(light->max_distance);
        ONLINE_U16(light->inner_angle);
        ONLINE_U16(light->outer_angle);
        ONLINE_U16(light->power);
    }
    else if (object->type == &secret_turret_type || object->type == &secret_missile_silo_type)
    {
        ONLINE_U32(references[0]);
    }
    else if (object->type == &secret_ground_wave_type)
    {
        SECRET_GROUND_WAVE *wave = (SECRET_GROUND_WAVE *)object;
        uint32 row, column;
        ONLINE_U32(wave->counter);
        for (row = 0; row < 32; ++row)
        {
            for (column = 0; column < 32; ++column)
            {
                ONLINE_U16(wave->cur[row][column]);
                ONLINE_S16(wave->prev[row][column]);
                ONLINE_U8(wave->radius[row][column]);
            }
        }
    }
    else if (object->type == &secret_rocket_smoke_type)
    {
        SECRET_ROCKET_SMOKE *smoke = (SECRET_ROCKET_SMOKE *)object;
        for (index = 0; index < 3; ++index)
        {
            ONLINE_S32(smoke->vel.v[index]);
        }
        ONLINE_U16(smoke->spin);
    }
    else if (object->type == &secret_homing_rocket_type)
    {
        SECRET_HOMING_ROCKET *rocket = (SECRET_HOMING_ROCKET *)object;
        ONLINE_U32(references[0]);
        for (index = 0; index < 3; ++index)
        {
            ONLINE_S32(rocket->vel.v[index]);
        }
        ONLINE_U16(rocket->timer);
    }
    else if (object->type == &secret_proto_saucer_type)
        online_world_rigid_fields(codec, (RIGID_OBJECT *)object);
    else if (object->type == &secret_aurora_type)
    {
        SECRET_AURORA *aurora = (SECRET_AURORA *)object;
        online_world_rigid_fields(codec, &aurora->rigid);
        ONLINE_S32(aurora->speed);
    }
    else if (object->type == &bomber_type)
    {
        online_world_rigid_fields(codec, &((AIRGRAVE_BOMBER *)object)->rigid);
        ONLINE_U32(references[0]);
    }
    else if (object->type == &bomb_type)
    {
        AIRGRAVE_BOMB *bomb = (AIRGRAVE_BOMB *)object;
        for (index = 0; index < 3; ++index)
        {
            ONLINE_S32(bomb->vel.v[index]);
        }
    }
    else if (object->type == &canyon_controller_type)
    {
        ONLINE_U32(references[0]);
        ONLINE_U32(references[1]);
        ONLINE_U32(((CANYON_CONTROLLER *)object)->rock_count);
    }
    else if (object->type == &canyon_rock_type)
    {
        CANYON_ROCK *rock = (CANYON_ROCK *)object;
        online_world_rolling_fields(codec, &rock->vel, &rock->spin, &rock->spin_scale);
        for (index = 0; index < 3; ++index)
        {
            ONLINE_U32(references[index]);
        }
    }
    else if (object->type == &canyon_beam_type)
    {
        ONLINE_U32(references[0]);
        ONLINE_U32(references[1]);
    }
    else if (object->type == &casino_steam_type)
    {
        CASINO_STEAM *steam = (CASINO_STEAM *)object;
        ONLINE_U16(steam->timer);
        ONLINE_U16(steam->period);
        ONLINE_U32(steam->speed);
        ONLINE_U32(steam->vertical);
    }
    else if (object->type == &ski_gondola_type)
    {
        ONLINE_U32(references[0]);
    }
    else if (object->type == &ski_ball_type)
    {
        SKI_BALL *ball = (SKI_BALL *)object;
        online_world_rolling_fields(codec, &ball->vel, &ball->spin, &ball->spin_scale);
    }
    else if (object->type == &wildwest_tumbleweed_type)
    {
        WILDWEST_TUMBLEWEED *tumbleweed = (WILDWEST_TUMBLEWEED *)object;
        online_world_rolling_fields(codec, &tumbleweed->vel, &tumbleweed->spin, &tumbleweed->spin_scale);
    }
    else if (object->type == &wildwest_train_type)
    {
        WILDWEST_TRAIN *train = (WILDWEST_TRAIN *)object;
        online_world_rigid_fields(codec, &train->rigid);
        ONLINE_U32(references[0]);
        ONLINE_U32(references[1]);
        ONLINE_S32(train->speed);
        ONLINE_U32(train->forward);
        ONLINE_U32(train->phase);
    }
    else if (object->type == &blimp_type)
    {
        CASINO_BLIMP *blimp = (CASINO_BLIMP *)object;
        for (index = 0; index < 3; ++index)
        {
            ONLINE_S32(blimp->vel.v[index]);
        }
        ONLINE_U32(references[0]);
        ONLINE_U8(references[1]);
        ONLINE_S16(blimp->steering);
        ONLINE_U16(blimp->timer);
    }
    else if (object->type == &hoover_controller_type)
    {
        HOOVER_CONTROLLER *water = (HOOVER_CONTROLLER *)object;
        ONLINE_U8(references[0]);
        ONLINE_U32(water->water_timer);
        ONLINE_U32(water->water_frame);
        ONLINE_U32(water->contact_counter);
    }
    else if (object->type == &valley_controller_type)
    {
        VALLEY_CONTROLLER *water = (VALLEY_CONTROLLER *)object;
        ONLINE_U8(references[0]);
        ONLINE_U32(water->water_timer);
        ONLINE_U32(water->water_frame);
        ONLINE_U32(water->contact_counter);
    }
    else if (object->type == &sand_factory_type)
    {
        ONLINE_U8(references[0]);
        ONLINE_S32(((SAND_FACTORY *)object)->max_height);
    }
    else if (object->type == &ski_controller_type)
    {
        SKI_CONTROLLER *ski = (SKI_CONTROLLER *)object;
        ONLINE_U8(references[2]);
        ONLINE_U32(ski->cable_count);
        ONLINE_U32(ski->ball_count);
        ONLINE_U32(ski->pine_count);
        ONLINE_U16(ski->phase);
        ONLINE_U16(ski->countdown);
        ONLINE_U32(references[0]);
        ONLINE_U32(references[1]);
    }
    else if (object->type == &terrain_deform_type)
    {
        TERRAIN_DEFORMATION *deform = (TERRAIN_DEFORMATION *)object;
        for (index = 0; index < TERRAIN_DEFORM_CELL_COUNT; ++index)
        {
            ONLINE_U16(deform->delta[index]);
        }
    }
    else if (object->type == &wildwest_dust_type)
        return;
    else if (online_world_fixed_size(object->type) == 1)
    {
        if (online_world_field(codec, 0, 1))
            codec->failed = 1;
    }
    else
        codec->failed = 1;
}

static sint32 online_world_identity(const OBJECT *object, uint32 *identity)
{
    uint32 slot;
    *identity = 0;
    if (object == NULL)
        return 1;
    for (slot = 0; slot < NET_SESSION_ENTITY_SLOTS; ++slot)
    {
        if (online_world_at(slot) == object)
        {
            uint32 generation = online_world_stage != NULL ? online_world_stage->generations[slot] : online_world.generations[slot];
            *identity = generation << NET_SESSION_ENTITY_BITS | (slot + 1);
            return object->net_id == *identity;
        }
    }
    return 0;
}

static sint32 online_world_vehicle_valid(const VEHICLE *vehicle)
{
    return vehicle->variant < VEHICLE_VARIANT_COUNT && vehicle->rigid.mass && vehicle->controls.gear >= -1 && vehicle->controls.gear <= 3 && vehicle->controls.sel_weapon < 3;
}

static sint32 online_world_node_valid(const OBJECT *object, uint32 slot)
{
    if (object == NULL)
        return 1;
    if (slot >= VEHICLE_NODE_PRIMARY_WEAPON)
        return object->type == &weapon_type;
    if (slot >= VEHICLE_NODE_WHEEL_0)
        return object->type == &vehicle_wheel_type;
    return 1;
}

static sint32 online_world_template_id(const OBJECT_TEMPLATE *definition, uint32 *reference)
{
    uint32 resource;
    uintptr address = (uintptr)definition;
    reference[0] = reference[1] = 0;
    if (definition == NULL)
        return 1;
    for (resource = 0; resource < RESOURCE_LIBRARY_CAPACITY; ++resource)
    {
        const RESOURCE *res = res_library[resource];
        uintptr begin, offset;
        if (resource == 16 || resource == 17 || res == NULL || res->templates == NULL)
            continue;
        begin = (uintptr)res->templates;
        if (address < begin)
            continue;
        offset = address - begin;
        if (offset % sizeof(*definition) == 0 && offset / sizeof(*definition) < res->template_count)
        {
            reference[0] = resource + 1;
            reference[1] = (uint32)(offset / sizeof(*definition));
            return 1;
        }
    }
    return 0;
}

static sint32 online_world_template_find(const uint32 *reference, const OBJECT_TEMPLATE **definition)
{
    uint32 resource = reference[0];
    const RESOURCE *res;
    *definition = NULL;
    if (!resource)
        return !reference[1];
    if (resource > RESOURCE_LIBRARY_CAPACITY || resource == 17 || resource == 18)
        return 0;
    res = res_library[resource - 1];
    if (res == NULL || res->templates == NULL || reference[1] >= res->template_count)
        return 0;
    *definition = &res->templates[reference[1]];
    return 1;
}

// immutable map backing stays local; shared list ownership is restored separately
static sint32 online_world_backing_valid(const OBJECT *object, const ONLINE_PAYLOAD *value, const uint32 *references)
{
    if (object->type == &hoover_controller_type)
        return references[0] == (((const HOOVER_CONTROLLER *)object)->water != NULL) && value->hoover.water_timer < 6;
    if (object->type == &valley_controller_type)
        return references[0] == (((const VALLEY_CONTROLLER *)object)->water != NULL) && value->valley.water_timer < 6;
    if (object->type == &sand_factory_type)
        return references[0] == (((const SAND_FACTORY *)object)->heights != NULL) && value->sand.max_height >= 0 && value->sand.max_height <= 2047;
    if (object->type == &terrain_deform_type)
        return object->extent == TERRAIN_DEFORM_RADIUS;
    if (object->type == &ski_controller_type)
    {
        const SKI_CONTROLLER *ski = (const SKI_CONTROLLER *)object;
        uint32 present = (ski->cables[0] != NULL) | ((ski->cables[1] != NULL) << 1);
        return references[2] == present && (present == 0 || present == 3) && value->ski.cable_count == ski->cable_count && (present ? ski->cable_count != 0 && references[0] && references[1] && references[0] != references[1] : ski->cable_count == 0);
    }
    return 1;
}

static uint32 online_world_water_write(const CASINO_WATER *water, uint8 *data, uint32 capacity)
{
    const CASINO_WATER_ENTRY *node, *previous = NULL;
    uint32 count = 0, identity, size;
    ONLINE_CODEC state = {data, NULL, capacity, 0, 0}, *codec = &state;
    for (node = water->first; node != NULL; node = node->next)
    {
        if (node->prev != previous || count >= (0xFFFFFFFFu - 4u) / 8u || !online_world_identity(node->target.object, &identity) || (node->target.object != NULL && node->target.object->type != &vehicle_type))
            return 0;
        ++count;
        previous = node;
    }
    if (previous != water->last)
        return 0;
    size = 4 + count * 8;
    if (data == NULL)
        return capacity ? 0 : size;
    if (capacity < size)
        return 0;
    ONLINE_U32(count);
    for (node = water->first; node != NULL; node = node->next)
    {
        uint32 deadline = node->deadline;
        online_world_identity(node->target.object, &identity);
        ONLINE_U32(identity);
        ONLINE_U32(deadline);
    }
    return size;
}

static sint32 online_world_water_read(CASINO_WATER *water, const uint8 *data, uint32 size)
{
    CASINO_WATER_ENTRY *first = NULL, *last = NULL, *node;
    ONLINE_CODEC state = {NULL, data, size, 0, 0}, *codec = &state;
    uint32 count = 0, index;
    ONLINE_U32(count);
    if (state.failed || count > (size - 4) / 8 || size != 4 + count * 8)
        return 0;
    for (index = 0; index < count; ++index)
    {
        uint32 identity = 0, deadline = 0;
        OBJECT *target;
        ONLINE_U32(identity);
        ONLINE_U32(deadline);
        target = online_world_find(identity);
        if ((identity && target == NULL) || (target != NULL && target->type != &vehicle_type))
            break;
        node = calloc(1, sizeof(*node));
        if (node == NULL)
            break;
        node->target.object = target;
        node->deadline = deadline;
        node->prev = last;
        if (last != NULL)
            last->next = node;
        else
            first = node;
        last = node;
    }
    if (index != count)
    {
        while (first != NULL)
        {
            node = first->next;
            free(first);
            first = node;
        }
        return 0;
    }
    casino_water_release(&water->object);
    water->first = first;
    water->last = last;
    for (node = first; node != NULL; node = node->next)
    {
        OBJECT *target = node->target.object;
        node->target.object = NULL;
        object_ref_set(&node->target, &water->object, target);
    }
    return 1;
}

uint32 online_world_payload_write(const OBJECT *object, uint8 *data, uint32 capacity)
{
    ONLINE_PAYLOAD copy = {0};
    OBJECT *fields = (OBJECT *)&copy;
    ONLINE_CODEC codec = {data, NULL, data != NULL ? capacity : 0xFFFFFFFFu, 0, 0};
    uint32 references[VEHICLE_NODE_COUNT + 1] = {0}, index, size;
    if (object == NULL || (data == NULL && capacity))
        return 0;
    if (object->type == &casino_water_type)
        return online_world_water_write((const CASINO_WATER *)object, data, capacity);
    if (object->type == &vehicle_type)
    {
        const VEHICLE *vehicle = (const VEHICLE *)object;
        if (!online_world_vehicle_valid(vehicle) || (object->handler == &hoover_vehicle_return_handler && (vehicle->aux_kind < 60 || vehicle->aux_kind > 63)) || !online_world_identity(vehicle->target.object, &references[0]))
            return 0;
        for (index = 0; index < VEHICLE_NODE_COUNT; ++index)
        {
            if (!online_world_node_valid(vehicle->nodes[index], index) || !online_world_identity(vehicle->nodes[index], &references[index + 1]))
                return 0;
        }
        size = online_world_path_write(&vehicle->navigation, NULL, 0);
        if (!size)
            return 0;
        size += ONLINE_VEHICLE_HEADER - ONLINE_PATH_HEADER;
        copy.vehicle = *vehicle;
    }
    else if (object->type == &vehicle_wheel_type)
    {
        size = 28;
        copy.wheel = *(const VEHICLE_WHEEL *)object;
    }
    else if (object->type == &projectile_type)
    {
        const PROJECTILE *projectile = (const PROJECTILE *)object;
        if (!online_world_identity(projectile->owned.owner.object, &references[0]) || !online_world_identity(projectile->target.object, &references[1]))
            return 0;
        size = 24;
        copy.projectile = *projectile;
    }
    else if (object->type == &weapon_type)
    {
        if (!online_world_template_id(((const WEAPON *)object)->mount, references))
            return 0;
        size = 6;
        copy.weapon = *(const WEAPON *)object;
    }
    else if (object->type == &critter_type)
    {
        const CRITTER_PROJECTILE *projectile = (const CRITTER_PROJECTILE *)object;
        if (!online_world_identity(projectile->owned.owner.object, &references[0]) || !online_world_identity(projectile->target.object, &references[1]))
            return 0;
        size = online_world_path_write(&projectile->navigation, NULL, 0);
        if (!size)
            return 0;
        size += ONLINE_CRITTER_HEADER - ONLINE_PATH_HEADER;
        copy.critter = *projectile;
    }
    else if (object->type == &blimp_type)
    {
        const CASINO_BLIMP *blimp = (const CASINO_BLIMP *)object;
        LEVEL_AREA *area = blimp->bounds != NULL ? level_area_find(0) : NULL;
        if (!online_world_identity(blimp->dst, &references[0]) || (blimp->bounds != NULL && (area == NULL || blimp->bounds != &area->rect)))
            return 0;
        references[1] = blimp->bounds != NULL;
        size = online_world_path_write(&blimp->navigation, NULL, 0);
        if (!size)
            return 0;
        size += ONLINE_BLIMP_HEADER - ONLINE_PATH_HEADER;
        copy.blimp = *blimp;
    }
    else if (object->type == &wildwest_dust_type)
    {
        const WILDWEST_DUST *dust = (const WILDWEST_DUST *)object;
        size = online_world_path_write(&dust->path, NULL, 0);
        if (!size)
            return 0;
        copy.dust = *dust;
    }
    else
    {
        size = online_world_fixed_size(object->type);
        if (!size)
            return 0;
        if (object->type == &grp_particle_type)
            copy.group = *(const GROUP_PARTICLE *)object;
        else if (object->type == &spark_particle_type)
            copy.spark = *(const SPARK_PARTICLE *)object;
        else if (object->type == &effect_particle_type)
            copy.particle = *(const EFFECT_PARTICLE *)object;
        else if (object->type == &particle_emitter_type)
            copy.emitter = *(const PARTICLE_EMITTER *)object;
        else if (object->type == &spiral_emitter_type)
            copy.spiral_emitter = *(const SPIRAL_EMITTER *)object;
        else if (object->type == &spiral_particle_type)
            copy.spiral_particle = *(const SPIRAL_PARTICLE *)object;
        else if (object->type == &splash_emitter_type)
            copy.splash = *(const SPLASH_EMITTER *)object;
        else if (object->type == &mine_particle_type)
            copy.mine = *(const MINE_PARTICLE *)object;
        else if (object->type == &swarm_particle_type)
            copy.swarm = *(const SWARM_PARTICLE *)object;
        else if (object->type == &cloud_strike_type)
        {
            copy.cloud = *(const CLOUD_STRIKE *)object;
            if (!online_world_identity(copy.cloud.impact.object, &references[0]))
                return 0;
        }
        else if (object->type == &cloud_impact_type || object->type == &quake_impact_type)
        {
            copy.owned = *(const OWNED_PROJECTILE *)object;
            if (!online_world_identity(copy.owned.owner.object, &references[0]))
                return 0;
        }
        else if (object->type == &scatter_projectile_type)
        {
            copy.scatter = *(const SCATTER_PROJECTILE *)object;
            if (!online_world_identity(copy.scatter.owned.owner.object, &references[0]))
                return 0;
        }
        else if (object->type == &quake_type)
        {
            copy.quake = *(const QUAKE_EFFECT *)object;
            if (!online_world_identity(copy.quake.owner.object, &references[0]) || (references[0] && online_world_find(references[0])->type != &vehicle_type) || copy.quake.tick >= 317)
                return 0;
        }
        else if (object->type == &damage_stage_timer_type)
        {
            copy.damage_timer = *(const DAMAGE_STAGE_TIMER *)object;
            if (!online_world_identity(copy.damage_timer.owner.object, &references[0]))
                return 0;
        }
        else if (object->type == &oil_sphere_type)
        {
            copy.oil_sphere = *(const OIL_SPHERE *)object;
            if (!online_world_fragment_valid(object, copy.oil_sphere.fragment_template))
                return 0;
        }
        else if (object->type == &oil_sphere_fragment_type)
            copy.oil_fragment = *(const OIL_SPHERE_FRAGMENT *)object;
        else if (object->type == &oil_particle_type)
            copy.oil_particle = *(const OIL_PARTICLE *)object;
        else if (object->type == &oil_emitter_type)
        {
            copy.oil_emitter = *(const OIL_EMITTER *)object;
            if (copy.oil_emitter.pool != &oil_particles)
                return 0;
            references[0] = 1;
        }
        else if (object->type == &oil_pipe_type)
        {
            copy.oil_pipe = *(const OIL_PIPE *)object;
            if (!online_world_identity(copy.oil_pipe.emitter.object, &references[0]) || (references[0] && online_world_find(references[0])->type != &oil_emitter_type))
                return 0;
        }
        else if (object->type == &level_light_type)
            copy.light = *(const LEVEL_LIGHT *)object;
        else if (object->type == &secret_turret_type)
        {
            copy.secret_turret = *(const SECRET_TURRET *)object;
            if (!online_world_identity(copy.secret_turret.target.object, &references[0]))
                return 0;
        }
        else if (object->type == &secret_ground_wave_type)
        {
            copy.secret_wave = *(const SECRET_GROUND_WAVE *)object;
            if (copy.secret_wave.counter >= 257)
                return 0;
        }
        else if (object->type == &secret_rocket_smoke_type)
            copy.secret_smoke = *(const SECRET_ROCKET_SMOKE *)object;
        else if (object->type == &secret_homing_rocket_type)
        {
            copy.secret_rocket = *(const SECRET_HOMING_ROCKET *)object;
            if (!online_world_identity(copy.secret_rocket.target.object, &references[0]))
                return 0;
        }
        else if (object->type == &secret_missile_silo_type)
        {
            copy.secret_silo = *(const SECRET_MISSILE_SILO *)object;
            if (!online_world_identity(copy.secret_silo.door, &references[0]))
                return 0;
        }
        else if (object->type == &secret_proto_saucer_type)
            copy.rigid = *(const RIGID_OBJECT *)object;
        else if (object->type == &secret_aurora_type)
            copy.secret_aurora = *(const SECRET_AURORA *)object;
        else if (object->type == &bomber_type)
        {
            copy.bomber = *(const AIRGRAVE_BOMBER *)object;
            if (!online_world_identity(copy.bomber.target.object, &references[0]))
                return 0;
        }
        else if (object->type == &bomb_type)
            copy.bomb = *(const AIRGRAVE_BOMB *)object;
        else if (object->type == &canyon_controller_type)
        {
            copy.canyon = *(const CANYON_CONTROLLER *)object;
            if (!online_world_identity((OBJECT *)copy.canyon.first, &references[0]) || !online_world_identity((OBJECT *)copy.canyon.last, &references[1]) || !online_world_canyon_valid(object, &copy.canyon, references))
                return 0;
        }
        else if (object->type == &canyon_rock_type)
        {
            copy.rock = *(const CANYON_ROCK *)object;
            if (!online_world_identity((OBJECT *)copy.rock.controller, &references[0]) || !online_world_identity((OBJECT *)copy.rock.prev, &references[1]) || !online_world_identity((OBJECT *)copy.rock.next, &references[2]) || !online_world_canyon_valid(object, NULL, references))
                return 0;
        }
        else if (object->type == &canyon_beam_type)
        {
            copy.beam = *(const CANYON_BEAM *)object;
            if (!online_world_identity(copy.beam.anchor.object, &references[0]) || !online_world_identity(copy.beam.passenger.object, &references[1]))
                return 0;
        }
        else if (object->type == &casino_steam_type)
            copy.steam = *(const CASINO_STEAM *)object;
        else if (object->type == &ski_gondola_type)
        {
            copy.gondola = *(const SKI_GONDOLA *)object;
            if (!online_world_identity(copy.gondola.passenger.object, &references[0]))
                return 0;
        }
        else if (object->type == &ski_ball_type)
            copy.ball = *(const SKI_BALL *)object;
        else if (object->type == &wildwest_tumbleweed_type)
            copy.tumbleweed = *(const WILDWEST_TUMBLEWEED *)object;
        else if (object->type == &wildwest_train_type)
        {
            copy.train = *(const WILDWEST_TRAIN *)object;
            if (copy.train.forward > 1 || !online_world_curve_id(copy.train.curve, references))
                return 0;
        }
        else if (object->type == &hoover_controller_type)
        {
            copy.hoover = *(const HOOVER_CONTROLLER *)object;
            references[0] = copy.hoover.water != NULL;
        }
        else if (object->type == &valley_controller_type)
        {
            copy.valley = *(const VALLEY_CONTROLLER *)object;
            references[0] = copy.valley.water != NULL;
        }
        else if (object->type == &sand_factory_type)
        {
            copy.sand = *(const SAND_FACTORY *)object;
            references[0] = copy.sand.heights != NULL;
        }
        else if (object->type == &ski_controller_type)
        {
            copy.ski = *(const SKI_CONTROLLER *)object;
            references[2] = (copy.ski.cables[0] != NULL) | ((copy.ski.cables[1] != NULL) << 1);
            for (index = 0; index < 2; ++index)
            {
                if (!online_world_identity(copy.ski.gondola[index], &references[index]) || (copy.ski.gondola[index] != NULL && copy.ski.gondola[index]->type != &ski_gondola_type))
                    return 0;
            }
        }
        else if (object->type == &terrain_deform_type)
            copy.deform = *(const TERRAIN_DEFORMATION *)object;
        else
            *fields = *object;
        if (!online_world_backing_valid(object, &copy, references) || !online_world_emitter_resource(fields, references, 0))
            return 0;
    }
    if (data == NULL)
        return size;
    if (capacity < size)
        return 0;
    online_world_payload_fields(&codec, fields, references);
    if (object->type == &vehicle_type)
        codec.position += online_world_path_write(&copy.vehicle.navigation, data + codec.position, capacity - codec.position);
    else if (object->type == &critter_type)
        codec.position += online_world_path_write(&copy.critter.navigation, data + codec.position, capacity - codec.position);
    else if (object->type == &blimp_type)
        codec.position += online_world_path_write(&copy.blimp.navigation, data + codec.position, capacity - codec.position);
    else if (object->type == &wildwest_dust_type)
        codec.position += online_world_path_write(&copy.dust.path, data + codec.position, capacity - codec.position);
    return codec.failed || codec.position != size ? 0 : size;
}

sint32 online_world_payload_read(OBJECT *object, const uint8 *data, uint32 size)
{
    ONLINE_PAYLOAD decoded = {0};
    OBJECT *fields = (OBJECT *)&decoded, *references[VEHICLE_NODE_COUNT + 1] = {0};
    ONLINE_CODEC codec = {NULL, data, size, 0, 0};
    uint32 identities[VEHICLE_NODE_COUNT + 1] = {0}, count = 0, index;
    const OBJECT_TEMPLATE *definition = NULL;
    if (object == NULL || data == NULL)
        return 0;
    if (object->type == &casino_water_type)
        return online_world_water_read((CASINO_WATER *)object, data, size);
    fields->type = object->type;
    online_world_payload_fields(&codec, fields, identities);
    if (codec.failed)
        return 0;
    if (object->type == &vehicle_type)
    {
        if (!online_world_vehicle_valid(&decoded.vehicle) || (object->handler == &hoover_vehicle_return_handler ? decoded.vehicle.aux_kind < 60 || decoded.vehicle.aux_kind > 63 : decoded.vehicle.aux_kind != 0))
            return 0;
        count = VEHICLE_NODE_COUNT + 1;
    }
    else if (object->type == &projectile_type || object->type == &critter_type)
        count = 2;
    else if (object->type == &canyon_controller_type || object->type == &canyon_beam_type || object->type == &ski_controller_type)
        count = 2;
    else if (object->type == &canyon_rock_type)
        count = 3;
    else if (object->type == &cloud_strike_type || object->type == &cloud_impact_type || object->type == &quake_impact_type || object->type == &scatter_projectile_type || object->type == &quake_type || object->type == &damage_stage_timer_type || object->type == &oil_pipe_type || object->type == &secret_turret_type || object->type == &secret_missile_silo_type || object->type == &secret_homing_rocket_type || object->type == &bomber_type || object->type == &ski_gondola_type || object->type == &blimp_type)
        count = 1;
    else if (object->type == &weapon_type && !online_world_template_find(identities, &definition))
        return 0;
    if (!online_world_emitter_resource(fields, identities, 1))
        return 0;
    for (index = 0; index < count; ++index)
    {
        references[index] = online_world_find(identities[index]);
        if (identities[index] && references[index] == NULL)
            return 0;
        if (object->type == &vehicle_type && index && !online_world_node_valid(references[index], index - 1))
            return 0;
    }
    if (!online_world_backing_valid(object, &decoded, identities))
        return 0;
    if (object->type == &ski_controller_type && ((references[0] != NULL && references[0]->type != &ski_gondola_type) || (references[1] != NULL && references[1]->type != &ski_gondola_type)))
        return 0;
    if (object->type == &quake_type && ((references[0] != NULL && references[0]->type != &vehicle_type) || decoded.quake.tick >= 317))
        return 0;
    if (object->type == &oil_pipe_type && references[0] != NULL && references[0]->type != &oil_emitter_type)
        return 0;
    if (object->type == &oil_sphere_type && !online_world_fragment_valid(object, decoded.oil_sphere.fragment_template))
        return 0;
    if (object->type == &oil_emitter_type && identities[0] != 1)
        return 0;
    if (object->type == &secret_ground_wave_type && decoded.secret_wave.counter >= 257)
        return 0;
    if (!online_world_canyon_valid(object, &decoded.canyon, identities))
        return 0;
    if (object->type == &wildwest_train_type && (decoded.train.forward > 1 || !online_world_curve_find(identities, &decoded.train.curve)))
        return 0;
    if (object->type == &vehicle_type)
    {
        VEHICLE *vehicle = (VEHICLE *)object, *value = &decoded.vehicle;
        if (!online_world_path_read(&value->navigation, data + codec.position, size - codec.position))
            return 0;
        vehicle->rigid.vel = value->rigid.vel;
        vehicle->rigid.angular_vel = value->rigid.angular_vel;
        vehicle->rigid.inverse_inertia = value->rigid.inverse_inertia;
        vehicle->rigid.mass = value->rigid.mass;
        vehicle->speed = value->speed;
        vehicle->controls = value->controls;
        vehicle->variant = value->variant;
        if (object->handler == &hoover_vehicle_return_handler)
            vehicle->aux_kind = value->aux_kind;
        vehicle->ground_offset = value->ground_offset;
        vehicle->air_drag = value->air_drag;
        vehicle->target_id = value->target_id;
        for (index = 0; index < VEHICLE_NODE_COUNT; ++index)
        {
            vehicle->nodes[index] = references[index + 1];
        }
        for (index = 0; index < VEHICLE_TIMER_COUNT; ++index)
        {
            vehicle->timer[index] = value->timer[index];
        }
        navigation_release_path(&vehicle->navigation);
        vehicle->navigation = value->navigation;
        object_ref_set(&vehicle->target, object, references[0]);
    }
    else if (object->type == &critter_type)
    {
        CRITTER_PROJECTILE *projectile = (CRITTER_PROJECTILE *)object, *value = &decoded.critter;
        if (!online_world_path_read(&value->navigation, data + codec.position, size - codec.position))
            return 0;
        projectile->vel = value->vel;
        projectile->target_id = value->target_id;
        navigation_release_path(&projectile->navigation);
        projectile->navigation = value->navigation;
        object_ref_set(&projectile->owned.owner, object, references[0]);
        object_ref_set(&projectile->target, object, references[1]);
    }
    else if (object->type == &blimp_type)
    {
        CASINO_BLIMP *blimp = (CASINO_BLIMP *)object, *value = &decoded.blimp;
        LEVEL_AREA *area = identities[1] ? level_area_find(0) : NULL;
        if (identities[1] > 1 || (identities[1] && area == NULL) || !online_world_path_read(&value->navigation, data + codec.position, size - codec.position))
            return 0;
        navigation_release_path(&blimp->navigation);
        blimp->navigation = value->navigation;
        blimp->vel = value->vel;
        blimp->steering = value->steering;
        blimp->timer = value->timer;
        blimp->dst = references[0];
        blimp->bounds = area != NULL ? &area->rect : NULL;
    }
    else if (object->type == &wildwest_dust_type)
    {
        WILDWEST_DUST *dust = (WILDWEST_DUST *)object;
        if (!online_world_path_read(&decoded.dust.path, data, size))
            return 0;
        navigation_release_path(&dust->path);
        dust->path = decoded.dust.path;
    }
    else
    {
        if (codec.position != size)
            return 0;
        if (object->type == &vehicle_wheel_type)
        {
            VEHICLE_WHEEL *wheel = (VEHICLE_WHEEL *)object, *value = &decoded.wheel;
            wheel->compression_limit = value->compression_limit;
            wheel->rest_y = value->rest_y;
            wheel->initial_y = value->initial_y;
            wheel->spring = value->spring;
            wheel->damper = value->damper;
            wheel->radius = value->radius;
            wheel->spin_scale = value->spin_scale;
            wheel->spin_vel = value->spin_vel;
        }
        else if (object->type == &projectile_type)
        {
            PROJECTILE *projectile = (PROJECTILE *)object;
            projectile->vel = decoded.projectile.vel;
            projectile->timer[0] = decoded.projectile.timer[0];
            projectile->timer[1] = decoded.projectile.timer[1];
            object_ref_set(&projectile->owned.owner, object, references[0]);
            object_ref_set(&projectile->target, object, references[1]);
        }
        else if (object->type == &weapon_type)
            ((WEAPON *)object)->mount = definition;
        else
        {
            // decode again only after the complete fixed record and resource have passed
            ONLINE_CODEC commit = {NULL, data, size, 0, 0};
            online_world_payload_fields(&commit, object, identities);
            if (object->type == &particle_emitter_type)
                ((PARTICLE_EMITTER *)object)->res = decoded.emitter.res;
            else if (object->type == &spiral_emitter_type)
                ((SPIRAL_EMITTER *)object)->res = decoded.spiral_emitter.res;
            else if (object->type == &splash_emitter_type)
                ((SPLASH_EMITTER *)object)->res = decoded.splash.res;
            else if (object->type == &cloud_strike_type)
                object_ref_set(&((CLOUD_STRIKE *)object)->impact, object, references[0]);
            else if (object->type == &cloud_impact_type || object->type == &quake_impact_type)
                object_ref_set(&((OWNED_PROJECTILE *)object)->owner, object, references[0]);
            else if (object->type == &scatter_projectile_type)
                object_ref_set(&((SCATTER_PROJECTILE *)object)->owned.owner, object, references[0]);
            else if (object->type == &quake_type)
                object_ref_set(&((QUAKE_EFFECT *)object)->owner, object, references[0]);
            else if (object->type == &damage_stage_timer_type)
                object_ref_set(&((DAMAGE_STAGE_TIMER *)object)->owner, object, references[0]);
            else if (object->type == &oil_pipe_type)
                object_ref_set(&((OIL_PIPE *)object)->emitter, object, references[0]);
            else if (object->type == &oil_emitter_type)
                ((OIL_EMITTER *)object)->pool = &oil_particles;
            else if (object->type == &secret_turret_type)
                object_ref_set(&((SECRET_TURRET *)object)->target, object, references[0]);
            else if (object->type == &secret_homing_rocket_type)
                object_ref_set(&((SECRET_HOMING_ROCKET *)object)->target, object, references[0]);
            else if (object->type == &secret_missile_silo_type)
                ((SECRET_MISSILE_SILO *)object)->door = references[0];
            else if (object->type == &bomber_type)
                object_ref_set(&((AIRGRAVE_BOMBER *)object)->target, object, references[0]);
            else if (object->type == &canyon_controller_type)
            {
                CANYON_CONTROLLER *controller = (CANYON_CONTROLLER *)object;
                controller->first = (CANYON_ROCK *)references[0];
                controller->last = (CANYON_ROCK *)references[1];
            }
            else if (object->type == &canyon_rock_type)
            {
                CANYON_ROCK *rock = (CANYON_ROCK *)object;
                rock->controller = (CANYON_CONTROLLER *)references[0];
                rock->prev = (CANYON_ROCK *)references[1];
                rock->next = (CANYON_ROCK *)references[2];
            }
            else if (object->type == &canyon_beam_type)
            {
                CANYON_BEAM *beam = (CANYON_BEAM *)object;
                object_ref_set(&beam->anchor, object, references[0]);
                object_ref_set(&beam->passenger, object, references[1]);
            }
            else if (object->type == &ski_gondola_type)
                object_ref_set(&((SKI_GONDOLA *)object)->passenger, object, references[0]);
            else if (object->type == &wildwest_train_type)
                ((WILDWEST_TRAIN *)object)->curve = decoded.train.curve;
            else if (object->type == &ski_controller_type)
            {
                ((SKI_CONTROLLER *)object)->gondola[0] = references[0];
                ((SKI_CONTROLLER *)object)->gondola[1] = references[1];
            }
        }
    }
    return 1;
}

static RESOURCE *online_world_resource(uint32 owner)
{
    if (!owner || owner > RESOURCE_LIBRARY_CAPACITY || owner == 17 || owner == 18)
        return NULL;
    return res_library[owner - 1];
}

static uint32 online_world_resource_id(const RESOURCE *resource)
{
    uint32 owner;
    if (resource == NULL)
        return 0;
    for (owner = 1; owner <= RESOURCE_LIBRARY_CAPACITY; ++owner)
    {
        if (online_world_resource(owner) == resource)
            return owner;
    }
    return 0;
}

static sint32 online_world_data_owner(uint32 kind, uint32 owner, RESOURCE_DATA *view)
{
    RESOURCE *res;
    if (kind == ONLINE_DATA_BIN || kind == ONLINE_DATA_ANIM)
    {
        res = online_world_resource(owner);
        if (res == NULL)
            return 0;
        *view = kind == ONLINE_DATA_BIN ? res->bin : res->anim;
    }
    else if (kind == ONLINE_DATA_ROAD)
    {
        ROAD_JUNCTION *junction;
        if (!owner || owner > road_graph.junction_count || road_graph.junctions == NULL)
            return 0;
        junction = road_graph.junctions[owner - 1];
        if (junction == NULL || junction->model == NULL || junction->model->vertex_count > 0xFFFFFFFFu / sizeof(SVECTOR))
            return 0;
        view->data = (uint8 *)junction->vertices;
        view->bytes = junction->model->vertex_count * sizeof(SVECTOR);
    }
    else
        return 0;
    return view->data != NULL;
}

sint32 online_world_data_view(const ONLINE_DATA_REF *reference, RESOURCE_DATA *view)
{
    RESOURCE_DATA owner;
    if (reference == NULL || view == NULL)
        return 0;
    if (!reference->kind)
    {
        if (reference->owner || reference->offset || reference->bytes)
            return 0;
        *view = (RESOURCE_DATA){0};
        return 1;
    }
    if (!online_world_data_owner(reference->kind, reference->owner, &owner) || reference->offset > owner.bytes || reference->bytes > owner.bytes - reference->offset)
        return 0;
    *view = (RESOURCE_DATA){owner.data + reference->offset, reference->bytes};
    return 1;
}

static sint32 online_world_data_match(const void *data, uint32 bytes, uint32 kind, uint32 owner, ONLINE_DATA_REF *reference)
{
    RESOURCE_DATA view;
    uintptr address = (uintptr)data, begin, offset;
    if (!online_world_data_owner(kind, owner, &view))
        return 0;
    begin = (uintptr)view.data;
    if (address < begin)
        return 0;
    offset = address - begin;
    if (offset > view.bytes || bytes > view.bytes - offset)
        return 0;
    *reference = (ONLINE_DATA_REF){kind, owner, (uint32)offset, bytes};
    return 1;
}

sint32 online_world_data_ref(const void *data, uint32 bytes, ONLINE_DATA_REF *reference)
{
    uint32 owner, kind;
    if (reference == NULL)
        return 0;
    if (data == NULL)
    {
        if (bytes)
            return 0;
        *reference = (ONLINE_DATA_REF){0};
        return 1;
    }
    for (owner = 1; owner <= RESOURCE_LIBRARY_CAPACITY; ++owner)
    {
        for (kind = ONLINE_DATA_BIN; kind <= ONLINE_DATA_ANIM; ++kind)
        {
            if (online_world_data_match(data, bytes, kind, owner, reference))
                return 1;
        }
    }
    for (owner = 0; owner < road_graph.junction_count; ++owner)
    {
        if (online_world_data_match(data, bytes, ONLINE_DATA_ROAD, owner + 1, reference))
            return 1;
    }
    return 0;
}

static void online_world_data_fields(ONLINE_CODEC *codec, ONLINE_DATA_REF *reference)
{
    ONLINE_U32(reference->kind);
    ONLINE_U32(reference->owner);
    ONLINE_U32(reference->offset);
    ONLINE_U32(reference->bytes);
}

static sint32 online_world_texture_id(const TEXTURE *texture, uint32 *reference)
{
    uint32 owner;
    if (texture == &fallback_tex)
    {
        reference[0] = 0;
        reference[1] = 1;
        return 1;
    }
    if (texture == NULL)
        return 0;
    for (owner = 1; owner <= RESOURCE_LIBRARY_CAPACITY; ++owner)
    {
        RESOURCE *res = online_world_resource(owner);
        uintptr begin, address = (uintptr)texture, offset;
        if (res == NULL || res->materials == NULL)
            continue;
        begin = (uintptr)res->materials;
        if (address < begin)
            continue;
        offset = address - begin;
        if (offset % sizeof(*texture) == 0 && offset / sizeof(*texture) < res->material_count && offset / sizeof(*texture) <= 65535)
        {
            reference[0] = owner;
            reference[1] = (uint32)(offset / sizeof(*texture));
            return 1;
        }
    }
    return 0;
}

static TEXTURE *online_world_texture_find(const uint32 *reference, sint32 load)
{
    RESOURCE *res;
    if (!reference[0])
        return reference[1] == 1 ? &fallback_tex : NULL;
    res = online_world_resource(reference[0]);
    if (res == NULL || res->materials == NULL || reference[1] > 65535 || reference[1] >= res->material_count)
        return NULL;
    return load ? res_get_tex(res, reference[1]) : &res->materials[reference[1]];
}

static const MODEL_PART *online_world_model_part(RESOURCE *resource, uint32 index)
{
    if (resource == NULL || resource->models == NULL || index > 65535 || index >= resource->model_count)
        return NULL;
    return resource->models[index].rec;
}

static void online_world_model_colors(ONLINE_CODEC *codec, RESOURCE *resource, uint32 source, MODEL *model)
{
    const RESOURCE_MODEL *view = &resource->models[source];
    uintptr base = (uintptr)resource->bin.data, first = (uintptr)view->prims;
    uint32 index, offset, packet_offset = 0;
    uint8 *packets = model != NULL ? (model->packets[0] != NULL ? model->packets[0] : model->packets[1]) : NULL;
    if (!view->rec->prim_count)
        return;
    if (first < base || first - base > resource->bin.bytes)
    {
        codec->failed = 1;
        return;
    }
    offset = (uint32)(first - base);
    for (index = 0; index < view->rec->prim_count && !codec->failed; ++index)
    {
        const MODEL_SOURCE_PRIM *prim;
        uint32 kind, step, packet_step, count, corner;
        if (offset > resource->bin.bytes || sizeof(*prim) > resource->bin.bytes - offset)
        {
            codec->failed = 1;
            return;
        }
        prim = (const MODEL_SOURCE_PRIM *)(resource->bin.data + offset);
        kind = prim->color.code >> 2 & 15;
        step = model_prim_formats[kind].src_size;
        packet_step = model_prim_formats[kind].packet_size;
        if (kind == MODEL_BUILD_FT4_RUN)
        {
            step += prim->argument.run_count * 4;
            packet_step += prim->argument.run_count * 40;
        }
        if (step > resource->bin.bytes - offset || (model != NULL && (packets == NULL || packet_offset > model->packet_capacity || packet_step > model->packet_capacity - packet_offset)))
        {
            codec->failed = 1;
            return;
        }
        count = kind == MODEL_BUILD_F3_SPECIAL || kind == MODEL_BUILD_FT3_MATERIAL_SPECIAL || kind == MODEL_BUILD_FT3_SPECIAL ? 1 : kind == MODEL_BUILD_G3_SPECIAL || kind == MODEL_BUILD_GT3_MATERIAL_SPECIAL || kind == MODEL_BUILD_GT3_SPECIAL ? 3 : 0;
        for (corner = 0; corner < count; ++corner)
        {
            RGBC *pixel = model != NULL ? (RGBC *)(packets + packet_offset + 4 + corner * (kind == MODEL_BUILD_G3_SPECIAL ? 8 : 12)) : NULL;
            RGBC color;
            color.rgbc = online_world_field(codec, pixel != NULL && codec->input == NULL ? pixel->rgbc : 0, 3);
            if (codec->input != NULL && pixel != NULL && !codec->failed)
            {
                color.code = packets[packet_offset + 7];
                *pixel = color;
                for (uint32 vertex = 0; vertex < (count == 1 ? 3u : 1u); ++vertex)
                {
                    hd_model_baked_color(model, index, count == 1 ? vertex : corner, &color);
                }
            }
        }
        offset += step;
        packet_offset += packet_step;
    }
}

uint32 online_world_model_write(const MODEL *model, uint8 *data, uint32 capacity)
{
    ONLINE_CODEC state = {data, NULL, capacity, 0, 0}, *codec = &state;
    uint32 owner = 0, source = 0, index, size = 8, textures[256][2];
    const MODEL_PART *part = NULL;
    ONLINE_DATA_REF vertices = {0};
    if (data == NULL && capacity)
        return 0;
    if (model != NULL)
    {
        const RESOURCE_MODEL *view;
        owner = online_world_resource_id(model->net_resource);
        source = model->net_index;
        part = online_world_model_part(model->net_resource, source);
        if (!owner || part == NULL || part->vertex_count > 0xFFFFFFFFu / sizeof(SVECTOR))
            return 0;
        view = &model->net_resource->models[source];
        if (model->vertex_count != part->vertex_count || model->n_count != part->n_count || model->prim_count != part->prim_count || model->ns != view->ns || model->prims != view->prims || model->radius != part->radius || model->scale != part->scale || model->material_base != part->material_base || model->material_count != part->material_slots || (model->material_count && model->materials == NULL))
            return 0;
        if (((uintptr)model->vertices & 1) != 0 || !online_world_data_ref(model->vertices, model->vertex_count * sizeof(SVECTOR), &vertices))
            return 0;
        for (index = 0; index < model->material_count; ++index)
        {
            if (!online_world_texture_id(model->materials[index], textures[index]))
                return 0;
        }
        size = 28 + model->material_count * 8;
        if (model->flags & 4)
        {
            ONLINE_CODEC colors = {NULL, NULL, 0xFFFFFFFFu, 0, 0};
            online_world_model_colors(&colors, model->net_resource, source, NULL);
            if (colors.failed || colors.position > 0xFFFFFFFFu - size)
                return 0;
            size += colors.position;
        }
    }
    if (data == NULL)
        return size;
    if (capacity < size)
        return 0;
    ONLINE_U32(owner);
    ONLINE_U32(source);
    if (model != NULL)
    {
        uint16 flags = model->flags, render_flags = model->render_flags;
        ONLINE_U16(flags);
        ONLINE_U16(render_flags);
        online_world_data_fields(codec, &vertices);
        for (index = 0; index < model->material_count; ++index)
        {
            ONLINE_U32(textures[index][0]);
            ONLINE_U32(textures[index][1]);
        }
        if (flags & 4)
            online_world_model_colors(codec, model->net_resource, source, (MODEL *)model);
    }
    return state.failed ? 0 : state.position;
}

uint32 online_world_model_read(MODEL **model, const uint8 *data, uint32 size)
{
    ONLINE_CODEC state = {NULL, data, size, 0, 0}, *codec = &state;
    uint32 owner = 0, source = 0, index, color_start, textures[256][2] = {0};
    uint16 flags = 0, render_flags = 0;
    ONLINE_DATA_REF vertices = {0};
    RESOURCE_DATA view;
    RESOURCE *res;
    const MODEL_PART *part;
    MODEL *decoded;
    if (model == NULL || data == NULL || size < 8)
        return 0;
    ONLINE_U32(owner);
    ONLINE_U32(source);
    if (!owner)
    {
        if (source)
            return 0;
        model_destroy(*model);
        *model = NULL;
        return state.position;
    }
    res = online_world_resource(owner);
    part = online_world_model_part(res, source);
    if (part == NULL || part->vertex_count > 0xFFFFFFFFu / sizeof(SVECTOR) || size < 28 + (uint32)part->material_slots * 8)
        return 0;
    ONLINE_U16(flags);
    ONLINE_U16(render_flags);
    online_world_data_fields(codec, &vertices);
    if (vertices.bytes != part->vertex_count * sizeof(SVECTOR) || !online_world_data_view(&vertices, &view) || ((uintptr)view.data & 1) != 0)
        return 0;
    for (index = 0; index < part->material_slots; ++index)
    {
        ONLINE_U32(textures[index][0]);
        ONLINE_U32(textures[index][1]);
        if (online_world_texture_find(textures[index], 0) == NULL)
            return 0;
    }
    color_start = state.position;
    if (flags & 4)
        online_world_model_colors(codec, res, source, NULL);
    if (state.failed)
        return 0;
    decoded = model_create(res, source);
    if (decoded == NULL)
        return 0;
    decoded->flags = flags;
    decoded->render_flags = render_flags;
    decoded->vertices = (SVECTOR *)view.data;
    if (flags & 4)
    {
        ONLINE_CODEC colors = {NULL, data, size, color_start, 0};
        online_world_model_colors(&colors, res, source, decoded);
        if (colors.failed)
        {
            model_destroy(decoded);
            return 0;
        }
    }
    for (index = 0; index < part->material_slots; ++index)
    {
        decoded->materials[index] = online_world_texture_find(textures[index], 1);
        if (decoded->materials[index] == NULL)
        {
            model_destroy(decoded);
            return 0;
        }
    }
    model_destroy(*model);
    *model = decoded;
    return state.position;
}

extern const COLLISION_VIEW oil_jet_view, oil_radial_view, casino_steam_view, swarm_collision_view;

static const COLLISION_VIEW *const online_shapes[] = {
    &oil_jet_view,
    &oil_radial_view,
    &casino_steam_view,
    &swarm_collision_view,
};

static sint32 online_world_shape_id(COLLISION_VIEW shape, uint32 *reference)
{
    uint32 owner, index;
    reference[0] = reference[1] = 0;
    if (shape.recs == NULL)
        return !shape.bytes;
    for (index = 0; index < sizeof(online_shapes) / sizeof(*online_shapes); ++index)
    {
        if (shape.recs == online_shapes[index]->recs && shape.bytes == online_shapes[index]->bytes)
        {
            reference[1] = index + 1;
            return 1;
        }
    }
    for (owner = 1; owner <= RESOURCE_LIBRARY_CAPACITY; ++owner)
    {
        const RESOURCE *res = online_world_resource(owner);
        if (res == NULL || res->col_shapes == NULL)
            continue;
        for (index = 0; index < res->col_shape_count; ++index)
        {
            if (shape.recs == res->col_shapes[index].recs && shape.bytes == res->col_shapes[index].bytes)
            {
                reference[0] = owner;
                reference[1] = index;
                return 1;
            }
        }
    }
    return 0;
}

static sint32 online_world_shape_find(const uint32 *reference, COLLISION_VIEW *shape)
{
    const RESOURCE *res;
    if (!reference[0])
    {
        if (reference[1] > sizeof(online_shapes) / sizeof(*online_shapes))
            return 0;
        *shape = reference[1] ? *online_shapes[reference[1] - 1] : (COLLISION_VIEW){0};
        return 1;
    }
    res = online_world_resource(reference[0]);
    if (res == NULL || res->col_shapes == NULL || reference[1] >= res->col_shape_count)
        return 0;
    *shape = res->col_shapes[reference[1]];
    return 1;
}

static void online_world_matrix_fields(ONLINE_CODEC *codec, MATRIX *matrix)
{
    uint32 row, column;
    uint16 hint = matrix_get_scale_hint(matrix);
    for (row = 0; row < 3; ++row)
    {
        for (column = 0; column < 3; ++column)
        {
            ONLINE_S16(matrix->m[row][column]);
        }
        ONLINE_S32(matrix->t[row]);
    }
    ONLINE_U16(hint);
    if (codec->input != NULL)
        matrix_set_scale_hint(matrix, hint);
}

static void online_world_object_fields(ONLINE_CODEC *codec, OBJECT *object, uint32 *references, uint32 *shape, ONLINE_DATA_REF *animation, uint32 *slot, uint32 *target)
{
    uint32 index;
    ONLINE_U32(object->flags);
    ONLINE_U8(object->kind);
    ONLINE_S16(object->id);
    ONLINE_S8(object->state);
    ONLINE_U8(object->phase);
    ONLINE_U16(object->tpl);
    ONLINE_U16(object->counter);
    ONLINE_U16(object->attrib);
    online_world_matrix_fields(codec, &object->matrix);
    for (index = 0; index < 3; ++index)
    {
        ONLINE_S16(object->rot.v[index]);
        ONLINE_S32(object->pos.v[index]);
        ONLINE_S16(object->debris.spin.v[index]);
        ONLINE_S32(object->debris.vel.v[index]);
    }
    ONLINE_U16(object->anim_tick);
    ONLINE_U32(object->extent);
    ONLINE_U32(object->lod_distance);
    ONLINE_U8(object->debris.bounces);
    ONLINE_U8(object->debris.active);
    for (index = 0; index < 5; ++index)
    {
        ONLINE_U32(references[index]);
    }
    ONLINE_U32(shape[0]);
    ONLINE_U32(shape[1]);
    online_world_data_fields(codec, animation);
    for (index = 0; index < 3; ++index)
    {
        ONLINE_U32(slot[index]);
        ONLINE_U32(target[index]);
    }
    ONLINE_U32(object->net_owner);
    ONLINE_U32(object->net_token);
}

static sint32 online_world_animation_valid(const ONLINE_DATA_REF *animation, RESOURCE *resource)
{
    if (!animation->kind)
        return !animation->owner && !animation->offset && !animation->bytes;
    return resource != NULL && animation->kind == ONLINE_DATA_ANIM && animation->owner == online_world_resource_id(resource) && !(animation->offset & 3) && animation->offset <= resource->anim.bytes && animation->bytes == resource->anim.bytes - animation->offset && animation->bytes >= 4;
}

uint32 online_world_object_write(const OBJECT *object, uint8 *data, uint32 capacity)
{
    OBJECT fields;
    ONLINE_CODEC state = {data, NULL, capacity, 8, 0}, *codec = &state;
    uint8 source[ONLINE_SOURCE_BYTES];
    uint32 references[5], shape[2], slot[3] = {0}, target[3] = {0};
    uint32 size, main_size, lod_size, ground_size = 0;
    ONLINE_DATA_REF animation;
    if (object == NULL || (object->net_owner && (!(object->net_owner & NET_SESSION_ENTITY_SLOTS) || !(object->net_owner >> NET_SESSION_ENTITY_BITS))) || (!object->net_owner && object->net_token) || object->release_queued || (data == NULL && capacity) || !online_world_source_write(object, source, sizeof(source)))
        return 0;
    if (!online_world_identity(object->next, &references[0]) || !online_world_identity(object->child, &references[1]) || !online_world_identity(object->back, &references[2]) || !online_world_identity(object->support.object, &references[3]) || !online_world_identity(object->debris.target.object, &references[4]))
        return 0;
    if (!online_world_shape_id(object->shape, shape) || !online_world_data_ref(object->anim.data, object->anim.bytes, &animation) || !online_world_animation_valid(&animation, object->res))
        return 0;
    if (object->flags & 8)
    {
        const GROUND_MODEL *ground = object->slot.ground;
        if (object->type == &oil_pipe_type)
            return 0;
        slot[0] = ground != NULL ? 1 : 3;
        if (ground != NULL)
        {
            if (ground->model == NULL)
                return 0;
            ground_size = online_world_model_write(ground->model, NULL, 0);
            if (!ground_size)
                return 0;
            ground_size += 8;
        }
    }
    else if (object->type == &oil_pipe_type)
    {
        slot[0] = 2;
        if (!online_world_template_id(object->slot.definition, &slot[1]))
            return 0;
    }
    if (object->type == &oil_particle_type)
    {
        if (object->target.pool != &oil_particles)
            return 0;
        target[0] = 2;
        target[1] = 1;
    }
    else if (object->handler == &vallyfrm_silo_1_handler)
    {
        target[0] = 1;
        if (!online_world_template_id(object->target.definition, &target[1]))
            return 0;
    }
    else if (!online_world_identity(object->target.link.object, &target[1]))
        return 0;
    main_size = online_world_model_write(object->model, NULL, 0);
    lod_size = online_world_model_write(object->lod_model, NULL, 0);
    if (!main_size || !lod_size)
        return 0;
    size = ONLINE_OBJECT_HEADER + main_size + lod_size + ground_size;
    if (data == NULL)
        return size;
    if (capacity < size)
        return 0;
    memcpy(data, source, sizeof(source));
    fields = *object;
    online_world_object_fields(codec, &fields, references, shape, &animation, slot, target);
    state.position += online_world_model_write(object->model, data + state.position, capacity - state.position);
    state.position += online_world_model_write(object->lod_model, data + state.position, capacity - state.position);
    if (slot[0] == 1)
    {
        sint32 scale_x = object->slot.ground->scale_x, scale_z = object->slot.ground->scale_z;
        ONLINE_S32(scale_x);
        ONLINE_S32(scale_z);
        state.position += online_world_model_write(object->slot.ground->model, data + state.position, capacity - state.position);
    }
    return state.failed || state.position != size ? 0 : size;
}

sint32 online_world_object_read(OBJECT *object, const uint8 *data, uint32 size)
{
    OBJECT decoded = {0}, *fields = &decoded;
    ONLINE_CODEC state = {NULL, data, size, 8, 0}, *codec = &state;
    ONLINE_OBJECT_SOURCE source;
    ONLINE_DATA_REF animation = {0};
    uint32 identities[5] = {0}, shape[2] = {0}, slot[3] = {0}, target[3] = {0};
    uint32 index, consumed;
    OBJECT *references[5] = {0}, *link = NULL;
    const OBJECT_TEMPLATE *definition = NULL, *target_definition = NULL;
    MODEL *main_model = NULL, *lod_model = NULL, *ground_model = NULL;
    GROUND_MODEL *ground = NULL;
    sint32 scale_x = 0, scale_z = 0;
    if (object == NULL || object->release_queued || data == NULL || size < ONLINE_OBJECT_HEADER || !online_world_source_read(data, ONLINE_SOURCE_BYTES, &source) || source.type != object->type)
        return 0;
    fields->type = source.type;
    fields->factory = source.factory;
    fields->handler = source.handler;
    fields->res = source.resource;
    online_world_object_fields(codec, fields, identities, shape, &animation, slot, target);
    if (state.failed || (fields->net_owner && (!(fields->net_owner & NET_SESSION_ENTITY_SLOTS) || !(fields->net_owner >> NET_SESSION_ENTITY_BITS))) || (!fields->net_owner && fields->net_token) || !online_world_shape_find(shape, &fields->shape) || !online_world_animation_valid(&animation, source.resource) || !online_world_data_view(&animation, &fields->anim))
        return 0;
    for (index = 0; index < 5; ++index)
    {
        references[index] = online_world_find(identities[index]);
        if (identities[index] && references[index] == NULL)
            return 0;
    }
    if (slot[0] == 2)
    {
        if (source.type != &oil_pipe_type || (fields->flags & 8) || !online_world_template_find(&slot[1], &definition))
            return 0;
    }
    else if (slot[0] == 1 || slot[0] == 3)
    {
        if (!(fields->flags & 8) || source.type == &oil_pipe_type || slot[1] || slot[2])
            return 0;
    }
    else if (slot[0] || slot[1] || slot[2] || (fields->flags & 8) || source.type == &oil_pipe_type)
        return 0;
    if (target[0] == 2)
    {
        if (source.type != &oil_particle_type || target[1] != 1 || target[2])
            return 0;
    }
    else if (target[0] == 1)
    {
        if (source.handler != &vallyfrm_silo_1_handler || !online_world_template_find(&target[1], &target_definition))
            return 0;
    }
    else
    {
        if (target[0] || target[2] || source.type == &oil_particle_type || source.handler == &vallyfrm_silo_1_handler)
            return 0;
        link = online_world_find(target[1]);
        if (target[1] && link == NULL)
            return 0;
    }
    consumed = online_world_model_read(&main_model, data + state.position, size - state.position);
    if (!consumed)
        goto failed;
    state.position += consumed;
    consumed = online_world_model_read(&lod_model, data + state.position, size - state.position);
    if (!consumed)
        goto failed;
    state.position += consumed;
    if (slot[0] == 1)
    {
        ONLINE_S32(scale_x);
        ONLINE_S32(scale_z);
        if (state.failed)
            goto failed;
        consumed = online_world_model_read(&ground_model, data + state.position, size - state.position);
        if (!consumed || ground_model == NULL)
            goto failed;
        state.position += consumed;
        ground = ground_model_create(ground_model, 0, 0);
        if (ground == NULL)
            goto failed;
        ground->scale_x = scale_x;
        ground->scale_z = scale_z;
    }
    if (state.position != size)
        goto failed;
    model_destroy(object->model);
    model_destroy(object->lod_model);
    if (object->flags & 8)
        ground_model_destroy(object->slot.ground);
    object->net_owner = fields->net_owner;
    object->net_token = fields->net_token;
    object->flags = fields->flags;
    object->kind = fields->kind;
    object->id = fields->id;
    object->state = fields->state;
    object->phase = fields->phase;
    object->tpl = fields->tpl;
    object->counter = fields->counter;
    object->attrib = fields->attrib;
    for (index = 0; index < 3; ++index)
    {
        uint32 column;
        for (column = 0; column < 3; ++column)
        {
            object->matrix.m[index][column] = fields->matrix.m[index][column];
        }
        object->matrix.t[index] = fields->matrix.t[index];
    }
    matrix_set_scale_hint(&object->matrix, matrix_get_scale_hint(&fields->matrix));
    object->rot = fields->rot;
    object->pos = fields->pos;
    object->anim_tick = fields->anim_tick;
    object->extent = fields->extent;
    object->lod_distance = fields->lod_distance;
    object->debris.spin = fields->debris.spin;
    object->debris.vel = fields->debris.vel;
    object->debris.bounces = fields->debris.bounces;
    object->debris.active = fields->debris.active;
    object->next = references[0];
    object->child = references[1];
    object->back = references[2];
    object->shape = fields->shape;
    object->anim = fields->anim;
    object->res = fields->res;
    object->handler = fields->handler;
    object->factory = fields->factory;
    object->model = main_model;
    object->lod_model = lod_model;
    if (slot[0] == 2)
        object->slot.definition = (OBJECT_TEMPLATE *)definition;
    else
        object->slot.ground = ground;
    object_ref_set(&object->support, object, references[3]);
    object_ref_set(&object->debris.target, object, references[4]);
    object_ref_clear(&object->target.link);
    if (target[0] == 2)
        object->target.pool = &oil_particles;
    else if (target[0] == 1)
        object->target.definition = (OBJECT_TEMPLATE *)target_definition;
    else
        object_ref_set(&object->target.link, object, link);
    return 1;
failed:
    model_destroy(main_model);
    model_destroy(lod_model);
    if (ground != NULL)
        ground_model_destroy(ground);
    else
        model_destroy(ground_model);
    return 0;
}

enum
{
    ONLINE_ORDER_ACTIVE,
    ONLINE_ORDER_SOURCES,
    ONLINE_ORDER_UPDATING,
    ONLINE_ORDER_ANIMATED,
    ONLINE_ORDER_SCHEDULED,
    ONLINE_ORDER_PERSISTENT,
    ONLINE_ORDER_LIGHTS,
    ONLINE_ORDER_PENDING,
    ONLINE_ORDER_SUPPORTS,
    ONLINE_ORDER_SPATIAL
};

static sint32 online_world_order_list(ONLINE_CODEC *codec, OBJECT_LIST *list, uint32 kind, sint32 apply, uint32 *total, uint8 *spatial)
{
    uint8 local_seen[(NET_SESSION_ENTITY_SLOTS + 7) / 8] = {0};
    uint8 *seen = spatial != NULL ? spatial : local_seen;
    OBJECT_NODE *node, *anchor = list->head.next;
    uint32 count = 0, index, previous = 0, walked = 0;
    sint32 local = kind == ONLINE_ORDER_ACTIVE || kind == ONLINE_ORDER_UPDATING;
    if (codec->input == NULL)
    {
        if (anchor == NULL || list->tail.prev == NULL)
            return 0;
        for (node = anchor; node != &list->tail; node = node->next)
        {
            if (node == NULL || node->object == NULL || ++walked > NET_SESSION_ENTITY_SLOTS)
                return 0;
            if (online_world_local_type(node->object->type))
            {
                if (!local)
                    return 0;
                continue;
            }
            ++count;
        }
    }
    count = online_world_field(codec, count, 4);
    if (codec->failed || count > NET_SESSION_ENTITY_SLOTS - *total)
        return 0;
    *total += count;
    node = list->head.next;
    for (index = 0; index < count; ++index)
    {
        OBJECT *object;
        uint32 identity = 0, deadline = 0, slot, mask;
        if (codec->input == NULL)
        {
            while (online_world_local_type(node->object->type))
            {
                node = node->next;
            }
            identity = node->object->net_id;
            if (!identity || online_world_find(identity) != node->object)
                return 0;
            if (kind == ONLINE_ORDER_SCHEDULED || kind == ONLINE_ORDER_SUPPORTS)
                deadline = node->deadline;
            node = node->next;
        }
        identity = online_world_field(codec, identity, 4);
        deadline = online_world_field(codec, deadline, 4);
        object = online_world_find(identity);
        if (codec->failed || object == NULL || object->release_queued || online_world_local_type(object->type))
            return 0;
        slot = (identity & NET_SESSION_ENTITY_SLOTS) - 1;
        mask = 1u << (slot & 7);
        if (seen[slot >> 3] & mask)
            return 0;
        seen[slot >> 3] |= (uint8)mask;
        if ((kind == ONLINE_ORDER_UPDATING && !(object->flags & 0x80)) || (kind == ONLINE_ORDER_ANIMATED && !(object->flags & 4)) || (kind == ONLINE_ORDER_SCHEDULED && (!(object->flags & 1) || (index && deadline < previous))) || (kind == ONLINE_ORDER_LIGHTS && object->type != &level_light_type) || (kind == ONLINE_ORDER_SUPPORTS && (object->type != &object_base_type || (index && deadline <= previous))) || (kind != ONLINE_ORDER_SCHEDULED && kind != ONLINE_ORDER_SUPPORTS && deadline))
            return 0;
        previous = deadline;
        if (apply)
        {
            // retain local observers after the authoritative gameplay order
            OBJECT_NODE *added = object_node_take(object), *before = anchor->prev;
            added->deadline = deadline;
            added->prev = before;
            added->next = anchor;
            before->next = added;
            anchor->prev = added;
        }
    }
    return 1;
}

static sint32 online_world_order_tree(ONLINE_CODEC *codec, OBJECT_TREE *tree, sint32 apply, uint32 *total, uint8 *spatial)
{
    uint32 kind = tree == NULL ? 3 : tree->kind;
    uint32 split;
    if (kind > 3 || online_world_field(codec, kind, 1) != kind || codec->failed)
        return 0;
    if (kind == 3)
        return tree == NULL;
    if (!kind)
        return online_world_order_list(codec, &tree->objects, ONLINE_ORDER_SPATIAL, apply, total, spatial);
    split = tree->branch.split;
    if (online_world_field(codec, split, 4) != split || codec->failed)
        return 0;
    return online_world_order_tree(codec, tree->branch.child[0], apply, total, spatial) && online_world_order_tree(codec, tree->branch.child[1], apply, total, spatial);
}

static sint32 online_world_order(ONLINE_CODEC *codec, sint32 apply, uint32 *total)
{
    OBJECT_LIST *lists[] = {&object_active, &object_srcs, &object_updating, &object_animated, &object_scheduled, &object_persistent_effects, &level_objects.lights, &level_objects.pending};
    OBJECT *controller = online_world_controller();
    uint8 spatial[(NET_SESSION_ENTITY_SLOTS + 7) / 8] = {0};
    uint32 owner = 0, index;
    if (online_world_field(codec, 1, 4) != 1 || codec->failed)
        return 0;
    if (controller != NULL && controller->type == &ski_controller_type)
    {
        owner = controller->net_id;
        if (!owner || online_world_find(owner) != controller)
            return 0;
    }
    if (online_world_field(codec, owner, 4) != owner || codec->failed)
        return 0;
    for (index = 0; index < sizeof(lists) / sizeof(*lists); ++index)
    {
        if (!online_world_order_list(codec, lists[index], index, apply, total, index == ONLINE_ORDER_ACTIVE ? spatial : NULL))
            return 0;
    }
    if (owner)
    {
        SKI_CONTROLLER *ski = (SKI_CONTROLLER *)controller;
        uint32 before = *total;
        if (!online_world_order_list(codec, &ski->supports, ONLINE_ORDER_SUPPORTS, apply, total, NULL) || ski->cable_count != (*total - before) * 2)
            return 0;
    }
    return online_world_order_tree(codec, object_tree, apply, total, spatial);
}

static void online_world_order_clear(OBJECT_LIST *list)
{
    OBJECT_NODE *node = list->head.next, *next;
    while (node != &list->tail)
    {
        next = node->next;
        if (!online_world_local_type(node->object->type))
            object_node_recycle(node);
        node = next;
    }
    // loading can leave an empty pending list with its old tail backlink
    if (list->head.next == &list->tail)
        object_list_init(list);
}

static void online_world_order_clear_tree(OBJECT_TREE *tree)
{
    if (tree == NULL)
        return;
    if (!tree->kind)
        online_world_order_clear(&tree->objects);
    else
    {
        online_world_order_clear_tree(tree->branch.child[0]);
        online_world_order_clear_tree(tree->branch.child[1]);
    }
}

uint32 online_world_order_write(uint8 *data, uint32 capacity)
{
    ONLINE_CODEC codec = {data, NULL, data == NULL ? 0xFFFFFFFFu : capacity, 0, 0};
    uint32 total = 0;
    if (!online_world_ok() || !object_checkpoint_ready() || (data == NULL && capacity) || !online_world_order(&codec, 0, &total))
        return 0;
    return codec.position;
}

sint32 online_world_order_read(const uint8 *data, uint32 size)
{
    ONLINE_CODEC codec = {NULL, data, size, 0, 0};
    ONLINE_CODEC current = {NULL, NULL, 0xFFFFFFFFu, 0, 0};
    OBJECT_LIST *lists[] = {&object_active, &object_srcs, &object_updating, &object_animated, &object_scheduled, &object_persistent_effects, &level_objects.lights, &level_objects.pending};
    uint32 total = 0, released = 0, index;
    if (!online_world_ok() || !object_checkpoint_ready() || data == NULL || !online_world_order(&codec, 0, &total) || codec.position != size || !online_world_order(&current, 0, &released) || total > released + object_nodes_available())
        return 0;
    for (index = 0; index < sizeof(lists) / sizeof(*lists); ++index)
    {
        online_world_order_clear(lists[index]);
    }
    if (level_objects.controller != NULL && level_objects.controller->type == &ski_controller_type)
        online_world_order_clear(&((SKI_CONTROLLER *)level_objects.controller)->supports);
    online_world_order_clear_tree(object_tree);
    codec.position = total = 0;
    if (!online_world_order(&codec, 1, &total))
    {
        XASSERT(0);
        return 0;
    }
    return 1;
}

static sint32 online_world_navigation_node(ONLINE_CODEC *codec, NAV_MAP_VIEW view, uint32 index, uint32 depth, sint32 apply)
{
    NAV_MAP_RECORD *record = view.records + index;
    uint32 quadrant, parent = record->parent_delta;
    if (depth >= 11 || parent > index || online_world_field(codec, parent, 2) != parent || codec->failed)
        return 0;
    for (quadrant = 0; quadrant < 4; ++quadrant)
    {
        uint32 current = record->entry[quadrant];
        uint32 value = online_world_field(codec, current, 2);
        if (codec->failed)
            return 0;
        if (!current || (current & 0x8000))
        {
            if ((value && !(value & 0x8000)) || (value & 0x6000))
                return 0;
            if (apply)
                record->entry[quadrant] = (uint16)value;
        }
        else
        {
            uint32 previous;
            if (value != current || current >= view.count - index || view.records[index + current].parent_delta != current)
                return 0;
            for (previous = 0; previous < quadrant; ++previous)
            {
                if (record->entry[previous] == current)
                    return 0;
            }
            if (!online_world_navigation_node(codec, view, index + current, depth + 1, apply))
                return 0;
        }
    }
    return 1;
}

static sint32 online_world_navigation(ONLINE_CODEC *codec, sint32 apply)
{
    NAV_MAP_VIEW view = navigation_map_view();
    if (view.records == NULL || !view.count || online_world_field(codec, 1, 4) != 1 || online_world_field(codec, view.count, 4) != view.count || codec->failed)
        return 0;
    return online_world_navigation_node(codec, view, 0, 0, apply);
}

uint32 online_world_navigation_write(uint8 *data, uint32 capacity)
{
    ONLINE_CODEC codec = {data, NULL, data == NULL ? 0xFFFFFFFFu : capacity, 0, 0};
    if (!online_world_ok() || !object_checkpoint_ready() || (data == NULL && capacity) || !online_world_navigation(&codec, 0))
        return 0;
    return codec.position;
}

sint32 online_world_navigation_read(const uint8 *data, uint32 size)
{
    ONLINE_CODEC codec = {NULL, data, size, 0, 0};
    if (!online_world_ok() || !object_checkpoint_ready() || data == NULL || !online_world_navigation(&codec, 0) || codec.position != size)
        return 0;
    codec.position = 0;
    return online_world_navigation(&codec, 1);
}

static sint32 online_world_water(TERRAIN_WATER_ANIMATION **water, uint32 *owner)
{
    OBJECT *controller = online_world_controller();
    *water = NULL;
    *owner = 0;
    if (controller != NULL && controller->type == &hoover_controller_type)
        *water = ((HOOVER_CONTROLLER *)controller)->water;
    else if (controller != NULL && controller->type == &valley_controller_type)
        *water = ((VALLEY_CONTROLLER *)controller)->water;
    else
        return 1;
    *owner = controller->net_id;
    return *water != NULL && *owner && online_world_find(*owner) == controller;
}

static sint32 online_world_water_matches(const TERRAIN_SURFACE *surfaces, const TERRAIN_WATER_ANIMATION *water, uint32 frame)
{
    uint32 index;
    for (index = 0; index < TERRAIN_WATER_SURFACES; ++index)
    {
        const TERRAIN_SURFACE_CORNER *corners = frame ? water->frame[frame - 1][index].corner : water->original[index];
        if (memcmp(surfaces[50 + index].corner, corners, sizeof(water->original[index])))
            return 0;
    }
    return 1;
}

static sint32 online_world_terrain(ONLINE_CODEC *codec, sint32 apply)
{
    TERRAIN_HD_SOURCE view = terrain_hd_source();
    TERRAIN_WATER_ANIMATION *water;
    uint32 index, group, owner, frame = 0;
    if (view.zones == NULL || view.map == NULL || view.surfaces == NULL || !online_world_water(&water, &owner) || online_world_field(codec, 1, 4) != 1 || codec->failed)
        return 0;
    for (group = 0; group < 2; ++group)
    {
        uint32 mask = 0;
        for (index = 0; index < 32; ++index)
        {
            if (view.zones[group * 32 + index] != NULL)
                mask |= 1u << index;
        }
        if (online_world_field(codec, mask, 4) != mask || codec->failed)
            return 0;
    }
    for (index = 0; index < 34 * 32; ++index)
    {
        uint32 slot;
        for (slot = 0; slot < 64; ++slot)
        {
            if (view.map[index] != NULL && view.map[index] == view.zones[slot])
                break;
        }
        if (slot == 64 || online_world_field(codec, slot, 1) != slot || codec->failed)
            return 0;
    }
    if (online_world_field(codec, owner, 4) != owner || codec->failed)
        return 0;
    if (codec->input == NULL && water != NULL)
    {
        while (frame <= TERRAIN_WATER_FRAMES && !online_world_water_matches(view.surfaces, water, frame))
        {
            ++frame;
        }
    }
    frame = online_world_field(codec, frame, 1);
    if (codec->failed || frame > TERRAIN_WATER_FRAMES || (!water && frame))
        return 0;
    for (index = 0; index < 64; ++index)
    {
        TERRAIN_ZONE *zone = view.zones[index];
        uint32 x, z;
        if (zone == NULL)
            continue;
        for (x = 0; x < 64; ++x)
        {
            for (z = 0; z < 64; ++z)
            {
                uint32 height = online_world_field(codec, zone->height_light[x][z], 2);
                uint32 material = online_world_field(codec, zone->material[x][z], 1);
                if (codec->failed)
                    return 0;
                if (apply)
                {
                    zone->height_light[x][z] = (uint16)height;
                    zone->material[x][z] = (uint8)material;
                }
            }
        }
    }
    for (index = 0; index < 256; ++index)
    {
        TERRAIN_SURFACE *surface = terrain_surface(index);
        uint32 property;
        for (property = 0; property < 8; ++property)
        {
            uint32 value = property < 7 ? surface->properties[property] : surface->alternate;
            value = online_world_field(codec, value, 2);
            if (codec->failed)
                return 0;
            if (apply && property < 7)
                surface->properties[property] = (uint16)value;
            else if (apply)
                surface->alternate = (uint16)value;
        }
    }
    if (apply && water != NULL)
    {
        for (index = 0; index < TERRAIN_WATER_SURFACES; ++index)
        {
            const TERRAIN_SURFACE_CORNER *corners = frame ? water->frame[frame - 1][index].corner : water->original[index];
            memcpy(terrain_surface(50 + index)->corner, corners, sizeof(water->original[index]));
        }
    }
    return 1;
}

uint32 online_world_terrain_write(uint8 *data, uint32 capacity)
{
    ONLINE_CODEC codec = {data, NULL, data == NULL ? 0xFFFFFFFFu : capacity, 0, 0};
    if (!online_world_ok() || !object_checkpoint_ready() || (data == NULL && capacity) || !online_world_terrain(&codec, 0))
        return 0;
    return codec.position;
}

sint32 online_world_terrain_read(const uint8 *data, uint32 size)
{
    ONLINE_CODEC codec = {NULL, data, size, 0, 0};
    if (!online_world_ok() || !object_checkpoint_ready() || data == NULL || !online_world_terrain(&codec, 0) || codec.position != size)
        return 0;
    codec.position = 0;
    if (!online_world_terrain(&codec, 1))
        return 0;
    road_surface_resample_area(0x4000000, 0x4000000, 0x8000000);
    return 1;
}

typedef struct ONLINE_GLOBAL_STATE
{
    uint32 gravity, effects, npc;
    PICKUP_POPULATION pickups;
    uint32 capacity, progress, waves;
    uint8 spawns[6];
} ONLINE_GLOBAL_STATE;

static sint32 online_world_global_fields(ONLINE_CODEC *codec, ONLINE_GLOBAL_STATE *state)
{
    uint32 roots[4], index;
    uint16 parameters[8] = {game_flow.level_parameters.model_scale, game_flow.level_parameters.weapon_limit, game_flow.level_parameters.supply_limit, game_flow.level_parameters.health_limit, game_flow.level_parameters.reserved[0], game_flow.level_parameters.reserved[1], game_flow.level_parameters.reserved[2], game_flow.level_parameters.reserved[3]};
    uint32 bounds[4] = {game_flow.level_bounds.x_min, game_flow.level_bounds.x_max, game_flow.level_bounds.z_min, game_flow.level_bounds.z_max};
    if (match_state.mode != 6 || match_state.arena >= 10 || online_world_field(codec, 1, 4) != 1 || online_world_field(codec, match_state.mode, 1) != match_state.mode || online_world_field(codec, match_state.arena, 1) != match_state.arena)
        return 0;
    ONLINE_U32(state->gravity);
    if (online_world_field(codec, match_state.cheats, 4) != match_state.cheats || !online_world_identity(online_world_controller(), &roots[0]) || !online_world_identity(online_world_stage != NULL ? online_world_find(online_world_stage->sun) : level_objects.sun_lens_flare, &roots[1]))
        return 0;
    roots[2] = online_world_source_id(ONLINE_SOURCE_HANDLER, level_objects.handler);
    roots[3] = online_world_resource_id(level_objects.pickup_res);
    if (level_objects.pickup_res != NULL && !roots[3])
        return 0;
    for (index = 0; index < 4; ++index)
    {
        uint32 width = index < 2 ? 4 : 2;
        if ((width == 2 && roots[index] > 65535) || online_world_field(codec, roots[index], width) != roots[index])
            return 0;
    }
    for (index = 0; index < 8; ++index)
    {
        if (online_world_field(codec, parameters[index], 2) != parameters[index])
            return 0;
    }
    for (index = 0; index < 4; ++index)
    {
        if (online_world_field(codec, bounds[index], 4) != bounds[index])
            return 0;
    }
    ONLINE_U32(state->effects);
    ONLINE_U32(state->npc);
    ONLINE_U32(state->pickups.weapons);
    ONLINE_U32(state->pickups.supplies);
    ONLINE_U32(state->pickups.health_spawned);
    ONLINE_U32(state->capacity);
    ONLINE_U32(state->progress);
    ONLINE_U32(state->waves);
    for (index = 0; index < 6; ++index)
    {
        ONLINE_U8(state->spawns[index]);
    }
    return !codec->failed && (!state->waves || (online_world_controller() != NULL && online_world_controller()->type == &valley_controller_type));
}

static sint32 online_world_global_oil(ONLINE_CODEC *codec, sint32 apply)
{
    uint8 seen[(NET_SESSION_ENTITY_SLOTS + 7) / 8] = {0};
    uint32 count = 0, index, particles = 0;
    OBJECT *object = oil_particles.free, **link = &oil_particles.free;
    if (codec->input == NULL)
    {
        while (object != NULL)
        {
            uint32 identity;
            if (++count > OIL_PARTICLE_COUNT || !online_world_identity(object, &identity) || object->type != &oil_particle_type)
                return 0;
            object = object->next;
        }
    }
    count = online_world_field(codec, count, 4);
    if (codec->failed || count > OIL_PARTICLE_COUNT)
        return 0;
    object = oil_particles.free;
    for (index = 0; index < count; ++index)
    {
        uint32 identity = codec->input == NULL ? object->net_id : 0;
        uint32 slot, mask;
        identity = online_world_field(codec, identity, 4);
        object = online_world_find(identity);
        if (codec->failed || object == NULL || object->type != &oil_particle_type || object->release_queued || object->back != NULL || object->target.pool != &oil_particles)
            return 0;
        slot = (identity & NET_SESSION_ENTITY_SLOTS) - 1;
        mask = 1u << (slot & 7);
        if (seen[slot >> 3] & mask)
            return 0;
        seen[slot >> 3] |= (uint8)mask;
        if (apply)
        {
            *link = object;
            link = &object->next;
        }
        if (codec->input == NULL)
            object = object->next;
    }
    for (index = 0; index < NET_SESSION_ENTITY_SLOTS; ++index)
    {
        object = online_world_at(index);
        if (object != NULL && object->type == &oil_particle_type)
        {
            if (++particles > OIL_PARTICLE_COUNT || object->target.pool != &oil_particles || (object->back == NULL) != ((seen[index >> 3] & (1u << (index & 7))) != 0))
                return 0;
        }
    }
    if (apply)
        *link = NULL;
    return 1;
}

static sint32 online_world_global_deforms(ONLINE_CODEC *codec, sint32 apply)
{
    TERRAIN_DEFORMATION **head = terrain_deform_head(), **link = head, *deform;
    uint8 seen[(NET_SESSION_ENTITY_SLOTS + 7) / 8] = {0};
    uint32 count = 0, index;
    if (head == NULL)
        return 0;
    deform = *head;
    if (codec->input == NULL)
    {
        while (deform != NULL)
        {
            uint32 identity;
            if (++count > NET_SESSION_ENTITY_SLOTS || !online_world_identity((OBJECT *)deform, &identity) || deform->object.type != &terrain_deform_type || deform->back != link)
                return 0;
            link = &deform->next;
            deform = deform->next;
        }
    }
    count = online_world_field(codec, count, 4);
    if (codec->failed || count > NET_SESSION_ENTITY_SLOTS)
        return 0;
    link = head;
    deform = *head;
    for (index = 0; index < count; ++index)
    {
        uint32 identity = codec->input == NULL ? deform->object.net_id : 0;
        uint32 slot, mask;
        OBJECT *object;
        identity = online_world_field(codec, identity, 4);
        object = online_world_find(identity);
        if (codec->failed || object == NULL || object->type != &terrain_deform_type || object->release_queued)
            return 0;
        slot = (identity & NET_SESSION_ENTITY_SLOTS) - 1;
        mask = 1u << (slot & 7);
        if (seen[slot >> 3] & mask)
            return 0;
        seen[slot >> 3] |= (uint8)mask;
        deform = (TERRAIN_DEFORMATION *)object;
        if (apply)
        {
            *link = deform;
            deform->back = link;
            link = &deform->next;
        }
        if (codec->input == NULL)
            deform = deform->next;
    }
    for (index = 0; index < NET_SESSION_ENTITY_SLOTS; ++index)
    {
        OBJECT *object = online_world_at(index);
        if (object != NULL && object->type == &terrain_deform_type && !(seen[index >> 3] & (1u << (index & 7))))
            return 0;
    }
    if (apply)
        *link = NULL;
    return 1;
}

static sint32 online_world_global_areas(ONLINE_CODEC *codec, sint32 apply)
{
    LEVEL_AREA_VIEW view = level_area_view();
    LEVEL_AREA *area, *prev;
    uint32 count = 0, index, previous = 0;
    if (view.head == NULL || view.tail == NULL || online_world_field(codec, view.count, 4) != view.count || codec->failed)
        return 0;
    if (codec->input == NULL)
    {
        for (area = view.head->next; area != view.tail; area = area->next)
        {
            if (area == NULL || ++count > view.count || level_area_source(area->net_source) != area)
                return 0;
        }
    }
    count = online_world_field(codec, count, 4);
    if (codec->failed || count > view.count)
        return 0;
    area = view.head->next;
    if (apply)
    {
        while (area != view.tail)
        {
            LEVEL_AREA *next = area->next;
            area->next = area->prev = NULL;
            area = next;
        }
        view.head->next = view.tail;
        view.tail->prev = view.head;
    }
    prev = view.head;
    for (index = 0; index < count; ++index)
    {
        uint32 source = codec->input == NULL ? area->net_source : 0;
        source = online_world_field(codec, source, 4);
        if (codec->failed || source <= previous || source > view.count || (area = level_area_source(source)) == NULL)
            return 0;
        previous = source;
        if (apply)
        {
            prev->next = area;
            area->prev = prev;
            area->next = view.tail;
            view.tail->prev = area;
            prev = area;
        }
        if (codec->input == NULL)
            area = area->next;
    }
    return 1;
}

static sint32 online_world_globals(ONLINE_CODEC *codec, sint32 apply)
{
    ONLINE_GLOBAL_STATE state;
    state.gravity = match_state.gravity;
    state.effects = game_flow.special_effect_count;
    state.npc = game_flow.npc_ticks;
    state.pickups = game_flow.pickups;
    state.capacity = level_objects.destruction_capacity;
    state.progress = level_objects.destruction_progress;
    state.waves = online_world_controller() != NULL && online_world_controller()->type == &valley_controller_type ? valley_farm_state.wave_count : 0;
    memcpy(state.spawns, game_flow.opponent_spawns, sizeof(state.spawns));
    if (!online_world_global_fields(codec, &state) || !online_world_global_oil(codec, apply) || !online_world_global_deforms(codec, apply) || !online_world_global_areas(codec, apply))
        return 0;
    if (apply)
    {
        match_state.gravity = state.gravity;
        game_flow.special_effect_count = state.effects;
        game_flow.npc_ticks = state.npc;
        game_flow.pickups = state.pickups;
        memcpy(game_flow.opponent_spawns, state.spawns, sizeof(state.spawns));
        level_objects.destruction_capacity = state.capacity;
        level_objects.destruction_progress = state.progress;
        if (online_world_controller() != NULL && online_world_controller()->type == &valley_controller_type)
            valley_farm_state.wave_count = state.waves;
    }
    return 1;
}

uint32 online_world_globals_write(uint8 *data, uint32 capacity)
{
    ONLINE_CODEC codec = {data, NULL, data == NULL ? 0xFFFFFFFFu : capacity, 0, 0};
    if (!online_world_ok() || !object_checkpoint_ready() || (data == NULL && capacity) || !online_world_globals(&codec, 0))
        return 0;
    return codec.position;
}

sint32 online_world_globals_read(const uint8 *data, uint32 size)
{
    ONLINE_CODEC codec = {NULL, data, size, 0, 0};
    if (!online_world_ok() || !object_checkpoint_ready() || data == NULL || !online_world_globals(&codec, 0) || codec.position != size)
        return 0;
    codec.position = 0;
    return online_world_globals(&codec, 1);
}

enum
{
    ONLINE_WORLD_MAGIC = 0x31573856,
    ONLINE_WORLD_VERSION = 4,
    ONLINE_WORLD_HEADER = 28,
    ONLINE_WORLD_GLOBALS = 0,
    ONLINE_WORLD_SIMULATION,
    ONLINE_WORLD_ORDER,
    ONLINE_WORLD_NAVIGATION,
    ONLINE_WORLD_TERRAIN,
    ONLINE_WORLD_COMPONENTS = 5
};

static uint32 (*const online_world_writers[ONLINE_WORLD_COMPONENTS])(uint8 *, uint32) = {online_world_globals_write, online_world_simulation_write, online_world_order_write, online_world_navigation_write, online_world_terrain_write};

uint32 online_world_write(uint8 *data, uint32 capacity)
{
    ONLINE_CODEC state = {data, NULL, capacity, 0, 0}, *codec = &state;
    uint32 sizes[ONLINE_WORLD_COMPONENTS], size = ONLINE_WORLD_HEADER + NET_SESSION_ENTITY_SLOTS * 4;
    uint32 count = 0, slot, index, roots[2];
    if (!online_world_ok() || online_world_stage != NULL || !object_checkpoint_ready() || (data == NULL && capacity) || online_world.cursor < NET_SESSION_CAPACITY || online_world.cursor >= NET_SESSION_ENTITY_SLOTS || !online_world_identity(level_objects.controller, &roots[0]) || !online_world_identity(level_objects.sun_lens_flare, &roots[1]) || !online_world_stage_graph(NULL))
        return 0;
    for (slot = 0; slot < NET_SESSION_ENTITY_SLOTS; ++slot)
    {
        const OBJECT *object = online_world.objects[slot].object;
        uint32 common, payload, identity;
        if (online_world.generations[slot] > (0xFFFFFFFFu >> NET_SESSION_ENTITY_BITS))
            return 0;
        if (object == NULL)
            continue;
        if (object->release_queued || !online_world_identity(object, &identity) || (identity & NET_SESSION_ENTITY_SLOTS) != slot + 1 || (slot < NET_SESSION_CAPACITY && object->type != &vehicle_type))
            return 0;
        common = online_world_object_write(object, NULL, 0);
        payload = online_world_payload_write(object, NULL, 0);
        if (!common || !payload || common > ONLINE_WORLD_LIMIT - 12 || payload > ONLINE_WORLD_LIMIT - 12 - common || size > ONLINE_WORLD_LIMIT - 12 - common - payload)
            return 0;
        size += 12 + common + payload;
        ++count;
    }
    for (index = 0; index < ONLINE_WORLD_COMPONENTS; ++index)
    {
        sizes[index] = online_world_writers[index](NULL, 0);
        if (!sizes[index] || sizes[index] > ONLINE_WORLD_LIMIT - 4 || size > ONLINE_WORLD_LIMIT - 4 - sizes[index])
            return 0;
        size += 4 + sizes[index];
    }
    if (data == NULL)
        return size;
    if (capacity < size)
        return 0;
    online_world_field(codec, ONLINE_WORLD_MAGIC, 4);
    online_world_field(codec, ONLINE_WORLD_VERSION, 4);
    online_world_field(codec, size, 4);
    online_world_field(codec, count, 4);
    online_world_field(codec, online_world.cursor, 4);
    online_world_field(codec, roots[0], 4);
    online_world_field(codec, roots[1], 4);
    for (slot = 0; slot < NET_SESSION_ENTITY_SLOTS; ++slot)
    {
        online_world_field(codec, online_world.generations[slot], 4);
    }
    for (slot = 0; slot < NET_SESSION_ENTITY_SLOTS; ++slot)
    {
        const OBJECT *object = online_world.objects[slot].object;
        uint32 common, payload;
        if (object == NULL)
            continue;
        common = online_world_object_write(object, NULL, 0);
        payload = online_world_payload_write(object, NULL, 0);
        online_world_field(codec, object->net_id, 4);
        online_world_field(codec, common, 4);
        online_world_field(codec, payload, 4);
        if (common != online_world_object_write(object, data + codec->position, common))
            return 0;
        codec->position += common;
        if (payload != online_world_payload_write(object, data + codec->position, payload))
            return 0;
        codec->position += payload;
    }
    for (index = 0; index < ONLINE_WORLD_COMPONENTS; ++index)
    {
        online_world_field(codec, sizes[index], 4);
        if (sizes[index] != online_world_writers[index](data + codec->position, sizes[index]))
            return 0;
        codec->position += sizes[index];
    }
    return codec->failed || codec->position != size ? 0 : size;
}

static void online_world_discard(OBJECT **objects)
{
    uint32 slot;
    for (slot = 0; slot < NET_SESSION_ENTITY_SLOTS; ++slot)
    {
        OBJECT *object = objects[slot];
        if (object == NULL)
            continue;
        while (object->owned_references != NULL)
        {
            object_ref_clear(object->owned_references);
        }
        while (object->references != NULL)
        {
            object_ref_clear(object->references);
        }
    }
    for (slot = 0; slot < NET_SESSION_ENTITY_SLOTS; ++slot)
    {
        OBJECT *object = objects[slot];
        if (object == NULL)
            continue;
        if (object->type == &vehicle_type)
            navigation_release_path(&((VEHICLE *)object)->navigation);
        else if (object->type == &critter_type)
            navigation_release_path(&((CRITTER_PROJECTILE *)object)->navigation);
        else if (object->type == &blimp_type)
            navigation_release_path(&((CASINO_BLIMP *)object)->navigation);
        else if (object->type == &wildwest_dust_type)
            navigation_release_path(&((WILDWEST_DUST *)object)->path);
        else if (object->type == &casino_water_type)
            casino_water_release(object);
        model_destroy(object->model);
        model_destroy(object->lod_model);
        if (object->flags & 8)
            ground_model_destroy(object->slot.ground);
        free(object);
        objects[slot] = NULL;
    }
}

static sint32 online_world_stage_root(uint32 identity, const OBJECT *local)
{
    OBJECT *object = online_world_find(identity);
    if (local == NULL)
        return object == NULL && !identity;
    if (object == NULL || object->type != local->type || object->res != local->res || object->factory != local->factory)
        return 0;
    if (local->type == &hoover_controller_type)
        ((HOOVER_CONTROLLER *)object)->water = ((const HOOVER_CONTROLLER *)local)->water;
    else if (local->type == &valley_controller_type)
        ((VALLEY_CONTROLLER *)object)->water = ((const VALLEY_CONTROLLER *)local)->water;
    else if (local->type == &sand_factory_type)
        ((SAND_FACTORY *)object)->heights = ((const SAND_FACTORY *)local)->heights;
    else if (local->type == &ski_controller_type)
    {
        SKI_CONTROLLER *ski = (SKI_CONTROLLER *)object;
        const SKI_CONTROLLER *source = (const SKI_CONTROLLER *)local;
        ski->cables[0] = source->cables[0];
        ski->cables[1] = source->cables[1];
        ski->cable_count = source->cable_count;
        object_list_init(&ski->supports);
    }
    return 1;
}

static sint32 online_world_stage_parse(ONLINE_WORLD_STAGE *stage, const uint8 *data, uint32 size)
{
    ONLINE_CODEC state = {NULL, data, size, 0, 0}, *codec = &state;
    uint32 index, previous = 0;
    if (online_world_field(codec, 0, 4) != ONLINE_WORLD_MAGIC || online_world_field(codec, 0, 4) != ONLINE_WORLD_VERSION || online_world_field(codec, 0, 4) != size)
        return 0;
    stage->count = online_world_field(codec, 0, 4);
    stage->cursor = online_world_field(codec, 0, 4);
    stage->controller = online_world_field(codec, 0, 4);
    stage->sun = online_world_field(codec, 0, 4);
    if (codec->failed || stage->count > NET_SESSION_ENTITY_SLOTS || stage->cursor < NET_SESSION_CAPACITY || stage->cursor >= NET_SESSION_ENTITY_SLOTS)
        return 0;
    for (index = 0; index < NET_SESSION_ENTITY_SLOTS; ++index)
    {
        stage->generations[index] = online_world_field(codec, 0, 4);
        if (codec->failed || stage->generations[index] > (0xFFFFFFFFu >> NET_SESSION_ENTITY_BITS))
            return 0;
    }
    for (index = 0; index < stage->count; ++index)
    {
        uint32 identity = online_world_field(codec, 0, 4);
        uint32 common = online_world_field(codec, 0, 4), payload = online_world_field(codec, 0, 4);
        uint32 slot = identity & NET_SESSION_ENTITY_SLOTS;
        ONLINE_OBJECT_SOURCE source;
        OBJECT *object;
        if (codec->failed || slot <= previous || !(identity >> NET_SESSION_ENTITY_BITS) || common < ONLINE_OBJECT_HEADER || common > size - codec->position || payload > size - codec->position - common)
            return 0;
        previous = slot--;
        if (stage->generations[slot] != identity >> NET_SESSION_ENTITY_BITS || !online_world_source_read(data + codec->position, ONLINE_SOURCE_BYTES, &source) || !online_world_source_map(data + codec->position) || online_world_local_type(source.type) || (slot < NET_SESSION_CAPACITY && source.type != &vehicle_type) || source.type->size < sizeof(OBJECT) || source.type->size > sizeof(ONLINE_PAYLOAD) || source.handler == &follow_camera_handler || source.handler == &flash_handler)
            return 0;
        object = calloc(1, source.type->size);
        if (object == NULL)
            return 0;
        stage->objects[slot] = object;
        object->type = source.type;
        object->factory = source.factory;
        object->res = source.resource;
        object->handler = source.handler;
        object->net_id = identity;
        object->voice = 0;
        stage->scratch.offsets.common[slot] = codec->position;
        stage->scratch.offsets.common_size[slot] = common;
        codec->position += common;
        stage->scratch.offsets.payload[slot] = codec->position;
        stage->scratch.offsets.payload_size[slot] = payload;
        codec->position += payload;
        if (!payload || ((source.type == &hoover_controller_type || source.type == &valley_controller_type || source.type == &sand_factory_type || source.type == &ski_controller_type) && identity != stage->controller))
            return 0;
    }
    for (index = 0; index < ONLINE_WORLD_COMPONENTS; ++index)
    {
        stage->sizes[index] = online_world_field(codec, 0, 4);
        stage->components[index] = codec->position;
        if (codec->failed || !stage->sizes[index] || stage->sizes[index] > size - codec->position)
            return 0;
        codec->position += stage->sizes[index];
    }
    return !codec->failed && codec->position == size;
}

static sint32 online_world_stage_components(ONLINE_WORLD_STAGE *stage, const uint8 *data, sint32 apply, ONLINE_WORLD_BINDING *binding)
{
    ONLINE_CODEC codec;
    ONLINE_SIMULATION simulation = {0};
    uint32 index, total = 0;
    for (index = 0; index < ONLINE_WORLD_COMPONENTS; ++index)
    {
        codec = (ONLINE_CODEC){NULL, data + stage->components[index], stage->sizes[index], 0, 0};
        if (index == ONLINE_WORLD_GLOBALS)
        {
            if (!online_world_globals(&codec, apply))
                return 0;
        }
        else if (index == ONLINE_WORLD_SIMULATION)
        {
            if (!input_players_active() || codec.size != ONLINE_SIMULATION_BYTES)
                return 0;
            online_world_simulation_fields(&codec, &simulation);
            if (!online_world_controls_valid(simulation.controls) || (binding != NULL && simulation.tick != binding->tick))
                return 0;
            if (apply && !online_world_simulation_read(codec.input, codec.size))
                return 0;
        }
        else if (index == ONLINE_WORLD_ORDER)
        {
            if (!online_world_order(&codec, apply, &total))
                return 0;
            stage->nodes = total;
        }
        else if (index == ONLINE_WORLD_NAVIGATION)
        {
            if (!online_world_navigation(&codec, apply))
                return 0;
        }
        else if (!online_world_terrain(&codec, apply))
            return 0;
        if (codec.failed || codec.position != codec.size)
            return 0;
    }
    return 1;
}

static sint32 online_world_pointer_type(const OBJECT *object, const OBJECT_TYPE *type)
{
    uint32 identity;
    return online_world_identity(object, &identity) && online_world_reference_type(identity, type);
}

static sint32 online_world_target_roles(const OBJECT *object)
{
    if (object->type == &canyon_controller_type || object->type == &hoover_controller_type || object->type == &valley_controller_type || object->type == &sand_factory_type || object->type == &ski_controller_type)
    {
        if (object != online_world_controller())
            return 0;
    }
    if (object->type == &projectile_type)
    {
        const OBJECT *owner = ((const PROJECTILE *)object)->owned.owner.object;
        const OBJECT_TYPE *expected = object->handler == &secret_turret_bolt_handler ? &secret_turret_type : &vehicle_type;
        if (!online_world_pointer_type(owner, expected))
            return 0;
    }
    else if (object->type == &critter_type || object->type == &scatter_projectile_type || object->type == &cloud_impact_type || object->type == &quake_impact_type)
    {
        if (!online_world_pointer_type(((const OWNED_PROJECTILE *)object)->owner.object, &vehicle_type))
            return 0;
    }
    else if (object->type == &cloud_strike_type)
    {
        if (!online_world_pointer_type(((const CLOUD_STRIKE *)object)->impact.object, &cloud_impact_type))
            return 0;
    }
    else if (object->type == &secret_turret_type)
    {
        if (!online_world_pointer_type(((const SECRET_TURRET *)object)->target.object, &vehicle_type))
            return 0;
    }
    else if (object->type == &secret_missile_silo_type)
    {
        const OBJECT *door = ((const SECRET_MISSILE_SILO *)object)->door;
        if (!online_world_pointer_type(door, &object_base_type) || (door != NULL && object_parent(door) != object))
            return 0;
    }
    else if (object->type == &canyon_beam_type)
    {
        const CANYON_BEAM *beam = (const CANYON_BEAM *)object;
        if (!online_world_pointer_type(beam->anchor.object, &object_base_type) || !online_world_pointer_type(beam->passenger.object, &vehicle_type) || object->state < 0 || object->state > 2 || (object->state == 2 && beam->anchor.object == NULL))
            return 0;
    }
    else if (object->type == &canyon_rock_type)
    {
        const CANYON_ROCK *rock = (const CANYON_ROCK *)object;
        if (rock->controller != NULL && &rock->controller->object != online_world_controller())
            return 0;
    }
    else if (object->type == &ski_gondola_type)
    {
        if (!online_world_pointer_type(((const SKI_GONDOLA *)object)->passenger.object, &vehicle_type))
            return 0;
    }
    if (object->handler == &blimp_rider_handler)
    {
        if (object->id >= 0 || object->id < -NET_SESSION_CAPACITY || object->target.link.object == NULL || !online_world_pointer_type(object->target.link.object, &blimp_type))
            return 0;
    }
    else if (object->handler == &ski_rider_handler)
    {
        if (object->id >= 0 || object->id < -NET_SESSION_CAPACITY || !online_world_pointer_type(object->target.link.object, &ski_gondola_type) || (!(object->flags & 1) && object->target.link.object == NULL))
            return 0;
    }
    return 1;
}

static sint32 online_world_stage_graph(ONLINE_WORLD_STAGE *stage)
{
    uint8 owners[NET_SESSION_ENTITY_SLOTS] = {0}, colors[NET_SESSION_ENTITY_SLOTS] = {0};
    uint32 slot;
    if (match_state.mode != 6 || match_state.arena >= 10)
        return 0;
    for (slot = 0; slot < NET_SESSION_ENTITY_SLOTS; ++slot)
    {
        OBJECT *object = stage != NULL ? stage->objects[slot] : online_world_at(slot), *links[2];
        uint32 index, identity;
        uint8 source[ONLINE_SOURCE_BYTES];
        if (object == NULL)
            continue;
        if (!online_world_source_write(object, source, sizeof(source)) || !online_world_source_map(source) || !online_world_identity(object, &identity) || (identity & NET_SESSION_ENTITY_SLOTS) != slot + 1 || !online_world_identity(object->back, &identity) || object->kind > 8 || (object->kind == 2 && object->type != &vehicle_type) || (object->res != NULL && object->tpl >= object->res->template_count) || !online_world_payload_write(object, NULL, 0))
            return 0;
        if (object->factory != NULL && object->factory->type != NULL && object->factory->type != object->type)
        {
            if (object->factory != &detached_debris_factory || !object->debris.active || (object->type != &object_base_type && object->type != &weapon_type && object->type != &vehicle_wheel_type && object->type != &debris_type))
                return 0;
        }
        if (object->handler != NULL)
        {
            uint32 handler = online_world_source_id(ONLINE_SOURCE_HANDLER, object->handler);
            if (handler == 0xFFFFFFFFu || (online_sources[handler].type != NULL && online_sources[handler].type != object->type))
                return 0;
        }
        links[0] = object->child;
        links[1] = object->type == &oil_particle_type && object->back == NULL ? NULL : object->next;
        for (index = 0; index < 2; ++index)
        {
            OBJECT *next = links[index];
            if (!online_world_identity(next, &identity) || (next != NULL && (next->back != object || ++owners[(identity & NET_SESSION_ENTITY_SLOTS) - 1] != 1)))
                return 0;
        }
    }
    for (slot = 0; slot < NET_SESSION_ENTITY_SLOTS; ++slot)
    {
        OBJECT *object = stage != NULL ? stage->objects[slot] : online_world_at(slot), *node = object;
        if (object == NULL)
            continue;
        if ((object->back != NULL) != (owners[slot] != 0))
            return 0;
        while (node != NULL && !colors[(node->net_id & NET_SESSION_ENTITY_SLOTS) - 1])
        {
            colors[(node->net_id & NET_SESSION_ENTITY_SLOTS) - 1] = 1;
            node = node->back;
        }
        if (node != NULL && colors[(node->net_id & NET_SESSION_ENTITY_SLOTS) - 1] == 1)
            return 0;
        node = object;
        while (node != NULL && colors[(node->net_id & NET_SESSION_ENTITY_SLOTS) - 1] == 1)
        {
            colors[(node->net_id & NET_SESSION_ENTITY_SLOTS) - 1] = 2;
            node = node->back;
        }
    }
    for (slot = 0; slot < NET_SESSION_ENTITY_SLOTS; ++slot)
    {
        OBJECT *object = stage != NULL ? stage->objects[slot] : online_world_at(slot), *node;
        if (object == NULL)
            continue;
        if (!online_world_target_roles(object))
            return 0;
        if (object->type == &canyon_controller_type)
        {
            CANYON_CONTROLLER *controller = (CANYON_CONTROLLER *)object;
            CANYON_ROCK *rock = controller->first, *previous = NULL;
            uint32 count = 0;
            while (rock != NULL)
            {
                if (++count > 6 || rock->controller != controller || rock->prev != previous)
                    return 0;
                previous = rock;
                rock = rock->next;
            }
            if (count != controller->rock_count || previous != controller->last)
                return 0;
        }
        if (object->type == &canyon_rock_type)
        {
            CANYON_ROCK *rock = (CANYON_ROCK *)object, *node;
            uint32 count = 0;
            if (rock->controller != NULL)
            {
                node = rock->controller->first;
                while (node != NULL && node != rock && ++count < 6)
                {
                    node = node->next;
                }
                if (node != rock)
                    return 0;
            }
        }
        if (object->handler == &grp_handler || object->handler == &sparks_handler || object->handler == &effect_burst_sparks_handler || object->handler == &particle_emitter_handler || object->handler == &spiral_handler || object->handler == &oil_jet_handler || object->handler == &oil_radial_handler)
        {
            const OBJECT_TYPE *expected = object->handler == &grp_handler ? &grp_particle_type : object->handler == &sparks_handler || object->handler == &effect_burst_sparks_handler ? &spark_particle_type : object->handler == &spiral_handler ? &spiral_particle_type : object->handler == &oil_jet_handler || object->handler == &oil_radial_handler ? &oil_particle_type : &effect_particle_type;
            for (node = object->child; node != NULL; node = node->next)
            {
                if (node->type != expected)
                    return 0;
            }
        }
        if (object->handler != NULL && online_sources[online_world_source_id(ONLINE_SOURCE_HANDLER, object->handler)].type == &weapon_type)
        {
            node = object_parent(object);
            if (node == NULL || node->type != &vehicle_type || ((object->flags & 0x10000) && ((WEAPON *)object)->mount == NULL))
                return 0;
        }
        if (object->type == &vehicle_type)
        {
            VEHICLE *vehicle = (VEHICLE *)object;
            uint32 index;
            if (!online_world_vehicle_valid(vehicle) || (object->handler == &hoover_vehicle_return_handler && (vehicle->aux_kind < 60 || vehicle->aux_kind > 63)) || object->id < -NET_SESSION_CAPACITY || vehicle->rigid.object.res == NULL || vehicle->rigid.object.res != res_library[vehicle->variant])
                return 0;
            for (index = 0; index < VEHICLE_NODE_COUNT; ++index)
            {
                node = vehicle->nodes[index];
                if (!online_world_node_valid(node, index))
                    return 0;
                while (node != NULL && node != object)
                {
                    node = object_parent(node);
                }
                if (vehicle->nodes[index] != NULL && node != object)
                    return 0;
            }
        }
    }
    return 1;
}

static OBJECT *online_world_replaced(ONLINE_WORLD_STAGE *stage, const OBJECT *old)
{
    uint32 slot;
    OBJECT *object;
    if (old == NULL || !old->net_id)
        return NULL;
    slot = (old->net_id & NET_SESSION_ENTITY_SLOTS) - 1;
    object = stage->objects[slot];
    return object != NULL && object->net_id == old->net_id && object->type == old->type ? object : NULL;
}

sint32 online_world_read(const uint8 *data, uint32 size, ONLINE_WORLD_BINDING *binding)
{
    ONLINE_WORLD_STAGE *stage;
    ONLINE_CODEC current = {NULL, NULL, 0xFFFFFFFFu, 0, 0};
    OBJECT **old;
    FOLLOW_CAMERA *camera = NULL;
    uint32 local_identity = 0;
    OBJECT_LIST *lists[] = {&object_active, &object_srcs, &object_updating, &object_animated, &object_scheduled, &object_persistent_effects, &level_objects.lights, &level_objects.pending};
    uint32 slot, index, released = 0;
    sint32 result = 0;
    if (!online_world_ok() || online_world_stage != NULL || !object_checkpoint_ready() || match_state.mode != 6 || match_state.arena >= 10 || data == NULL || size < ONLINE_WORLD_HEADER + NET_SESSION_ENTITY_SLOTS * 4 || size > ONLINE_WORLD_LIMIT || !online_world_order(&current, 0, &released))
        return 0;
    if (binding != NULL)
    {
        VEHICLE *local = level_objects.player[PLAYER_SLOT_0];
        camera = binding->camera;
        if (binding->local >= NET_SESSION_CAPACITY || binding->present >> NET_SESSION_CAPACITY || binding->bootstrap < 0 || binding->bootstrap > 1 || binding->cars == NULL || binding->tokens == NULL || binding->actors == NULL || camera == NULL || camera->object.type != &follow_camera_type)
            return 0;
        if (local != NULL && (local->rigid.object.type != &vehicle_type || (!binding->bootstrap && (local->rigid.object.net_id & NET_SESSION_ENTITY_SLOTS) != binding->local + 1) || local->camera != camera))
            return 0;
        if (binding->cars[binding->local] >= VEHICLE_VARIANT_COUNT || !binding->tokens[binding->local])
            return 0;
        local_identity = local != NULL ? local->rigid.object.net_id : 0;
    }
    stage = calloc(1, sizeof(*stage));
    if (stage == NULL)
        return 0;
    if (!online_world_stage_parse(stage, data, size))
        goto finished;
    online_world_stage = stage;
    if (!online_world_stage_root(stage->controller, level_objects.controller) || !online_world_stage_root(stage->sun, level_objects.sun_lens_flare))
        goto finished;
    for (slot = 0; slot < NET_SESSION_ENTITY_SLOTS; ++slot)
    {
        if (stage->objects[slot] != NULL && !online_world_object_read(stage->objects[slot], data + stage->scratch.offsets.common[slot], stage->scratch.offsets.common_size[slot]))
            goto finished;
    }
    for (slot = 0; slot < NET_SESSION_ENTITY_SLOTS; ++slot)
    {
        if (stage->objects[slot] != NULL && !online_world_payload_read(stage->objects[slot], data + stage->scratch.offsets.payload[slot], stage->scratch.offsets.payload_size[slot]))
            goto finished;
    }
    if (!online_world_stage_graph(stage) || !online_world_stage_components(stage, data, 0, binding) || stage->nodes > released + object_nodes_available())
        goto finished;
    if (binding != NULL)
    {
        for (slot = 0; slot < NET_SESSION_CAPACITY; ++slot)
        {
            const VEHICLE *actor = (const VEHICLE *)stage->objects[slot];
            uint32 other;
            if (binding->actors[slot].owner != NULL)
                goto finished;
            if (binding->cars[slot] != 255 && binding->cars[slot] >= VEHICLE_VARIANT_COUNT)
                goto finished;
            if (binding->cars[slot] == 255 && binding->tokens[slot])
                goto finished;
            for (other = 0; other < slot; ++other)
            {
                if (binding->tokens[slot] && binding->tokens[slot] == binding->tokens[other])
                    goto finished;
            }
            if (!(binding->present & (1u << slot)))
            {
                if (actor != NULL)
                    goto finished;
                continue;
            }
            if (binding->cars[slot] >= VEHICLE_VARIANT_COUNT || actor == NULL || actor->variant != binding->cars[slot] || !actor->rigid.object.net_owner || actor->rigid.object.net_token != binding->tokens[slot] || actor->rigid.object.id != (binding->tokens[slot] ? ~(sint32)slot : (sint32)slot + 1) || (slot == binding->local && !binding->tokens[slot]))
                goto finished;
            for (other = 0; other < slot; ++other)
            {
                const OBJECT *previous = stage->objects[other];
                if (previous != NULL && actor->rigid.object.net_owner == previous->net_owner)
                    goto finished;
            }
        }
    }
    online_world_stage = NULL;
    for (index = 0; index < sizeof(lists) / sizeof(*lists); ++index)
    {
        online_world_order_clear(lists[index]);
    }
    if (level_objects.controller != NULL && level_objects.controller->type == &ski_controller_type)
        online_world_order_clear(&((SKI_CONTROLLER *)level_objects.controller)->supports);
    online_world_order_clear_tree(object_tree);
    old = stage->scratch.old;
    for (slot = 0; slot < NET_SESSION_ENTITY_SLOTS; ++slot)
    {
        OBJECT *object = online_world.objects[slot].object;
        old[slot] = object;
        object_ref_clear(&online_world.objects[slot]);
        if (object == NULL)
            continue;
        while (object->owned_references != NULL)
        {
            object_ref_clear(object->owned_references);
        }
    }
    for (slot = 0; slot < NET_SESSION_ENTITY_SLOTS; ++slot)
    {
        OBJECT *object = old[slot], *replacement = online_world_replaced(stage, object);
        if (object == NULL)
            continue;
        while (object->references != NULL)
        {
            OBJECT_REF *ref = object->references;
            object_ref_set(ref, ref->owner, replacement);
        }
        if (replacement != NULL)
        {
            replacement->hd_transform = object->hd_transform;
            replacement->hd_capture_tick = object->hd_capture_tick;
            replacement->hd_previous_extent = object->hd_previous_extent;
            replacement->hd_current_extent = object->hd_current_extent;
            replacement->voice = object->voice;
            replacement->hud_tex = object->hud_tex;
            if (object->type == &vehicle_type)
            {
                VEHICLE *vehicle = (VEHICLE *)replacement, *local = (VEHICLE *)object;
                vehicle->camera = local->camera;
                vehicle->aux_voice = local->aux_voice;
                if (replacement->handler != &hoover_vehicle_return_handler && object->handler != &hoover_vehicle_return_handler)
                    vehicle->aux_kind = local->aux_kind;
                vehicle->engine_pitch = local->engine_pitch;
                vehicle->engine_gain = local->engine_gain;
            }
        }
    }
    for (index = 0; index < PLAYER_SLOT_COUNT; ++index)
    {
        level_objects.player[index] = (VEHICLE *)online_world_replaced(stage, (OBJECT *)level_objects.player[index]);
    }
    memcpy(online_world.generations, stage->generations, sizeof(stage->generations));
    online_world.cursor = stage->cursor;
    for (slot = 0; slot < NET_SESSION_ENTITY_SLOTS; ++slot)
    {
        object_ref_set(&online_world.objects[slot], NULL, stage->objects[slot]);
    }
    level_objects.controller = online_world_find(stage->controller);
    level_objects.sun_lens_flare = online_world_find(stage->sun);
    // every remaining operation was validated and needs no allocation or events
    result = online_world_stage_components(stage, data, 1, binding);
    XASSERT(result);
    road_surface_resample_area(0x4000000, 0x4000000, 0x8000000);
    if (binding != NULL)
    {
        VEHICLE *local = (VEHICLE *)stage->objects[binding->local];
        for (slot = 0; slot < NET_SESSION_CAPACITY; ++slot)
        {
            object_ref_set(&binding->actors[slot], NULL, stage->objects[slot]);
        }
        level_objects.player[PLAYER_SLOT_0] = local;
        level_objects.player[PLAYER_SLOT_1] = NULL;
        binding->reset = local_identity != (local != NULL ? local->rigid.object.net_id : 0);
        if (local != NULL)
        {
            local->camera = camera;
            binding->reset |= camera->owner.object == NULL;
            if (binding->reset)
                object_ref_set(&camera->owner, &camera->object, &local->rigid.object);
        }
    }
    online_world_discard(old);
    free(stage);
    return result;

finished:
    online_world_stage = NULL;
    online_world_discard(stage->objects);
    free(stage);
    return 0;
}

#endif
