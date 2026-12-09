#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>

#include "vehicle.h"
#include "dll/shell.h"
#include "movie.h"
#include "video.h"
#include "psx_gpu.h"
#include "object.h"
#include "game.h"
#include "psx.h"
#include "xport.h"
#include "xport_trace.h"
#include "asset_stream.h"
#include "text.h"

const VEHICLE_TUNING vehicle_tuning[VEHICLE_VARIANT_COUNT] = {
    {{1, 1}, {64, 64},  {180, 180}, 12, 0,  136, 238, 3486, {.v = {100, 48, 64}},  4096,  450,  22, -2,  {18, 7, 12} },
    {{5, 5}, {80, 88},  {160, 102}, 15, 1,  80,  228, 3579, {.v = {80, 32, 48}},   7372,  625,  11, -1,  {14, 12, 9} },
    {{0, 6}, {72, 112}, {180, 180}, 12, 2,  255, 243, 3891, {.v = {80, 48, 48}},   3072,  400,  28, -10, {8, 5, 20}  },
    {{7, 7}, {64, 64},  {200, 200}, 3,  3,  110, 228, 2305, {.v = {100, 24, 64}},  8192,  650,  0,  0,   {12, 13, 10}},
    {{8, 8}, {48, 48},  {128, 128}, 3,  4,  120, 228, 2394, {.v = {100, 32, 48}},  10240, 700,  6,  -1,  {9, 14, 10} },
    {{2, 3}, {32, 40},  {80, 128},  15, 5,  32,  192, 2075, {.v = {100, 28, 48}},  12288, 800,  9,  -2,  {12, 17, 5} },
    {{1, 1}, {40, 64},  {200, 200}, 15, 6,  56,  241, 3891, {.v = {100, 48, 64}},  5120,  550,  40, -12, {7, 10, 16} },
    {{1, 8}, {50, 50},  {200, 200}, 12, 7,  120, 228, 3268, {.v = {100, 64, 100}}, 6144,  550,  14, 0,   {17, 10, 10}},
    {{1, 1}, {90, 90},  {200, 200}, 3,  8,  80,  245, 2490, {.v = {100, 48, 64}},  3072,  500,  30, -12, {9, 8, 16}  },
    {{1, 1}, {100, 64}, {160, 64},  15, 9,  64,  218, 3735, {.v = {100, 48, 64}},  9216,  675,  3,  0,   {7, 13, 12} },
    {{4, 4}, {48, 48},  {128, 128}, 3,  10, 56,  200, 2490, {.v = {100, 26, 64}},  16384, 900,  1,  -1,  {5, 20, 6}  },
    {{1, 1}, {64, 64},  {200, 200}, 12, 11, 100, 228, 2394, {.v = {100, 48, 64}},  6144,  600,  14, 0,   {20, 11, 7} },
    {{4, 4}, {48, 48},  {128, 128}, 3,  12, 56,  200, 2490, {.v = {64, 64, 64}},   12288, 2175, 1,  -1,  {20, 15, 5} },
};

const uint16 vehicle_gear_pitch[VEHICLE_GEAR_COUNT] = {2048, 0, 2048, 819, 655};
const VECTOR3 vehicle_burnout_impulse = {
    {0, 0, 196608}
};
const VECTOR3 vehicle_burnout_point = {
    {0, 26624, 0}
};

static VEHICLE *vehicle_create(RESOURCE *asset, uint32 idx, const VEHICLE_TUNING *table);

static OBJECT *vehicle_create_variant_0(RESOURCE *res, uint32 idx)
{
    VEHICLE *object;
    FUNCTION_MARKER(0x8002A3E8, "SLUS_005.10");
    object = vehicle_create(res, idx & 0xFFFF, &vehicle_tuning[VEHICLE_VARIANT_0]);
    return &object->rigid.object;
}

static OBJECT *vehicle_create_variant_1(RESOURCE *res, uint32 idx)
{
    VEHICLE *object;
    FUNCTION_MARKER(0x8002A40C, "SLUS_005.10");
    object = vehicle_create(res, idx & 0xFFFF, &vehicle_tuning[VEHICLE_VARIANT_1]);
    return &object->rigid.object;
}

static OBJECT *vehicle_create_variant_2(RESOURCE *res, uint32 idx)
{
    VEHICLE *object;
    FUNCTION_MARKER(0x8002A430, "SLUS_005.10");
    object = vehicle_create(res, idx & 0xFFFF, &vehicle_tuning[VEHICLE_VARIANT_2]);
    return &object->rigid.object;
}

static OBJECT *vehicle_create_variant_3(RESOURCE *res, uint32 idx)
{
    VEHICLE *object;
    FUNCTION_MARKER(0x8002A454, "SLUS_005.10");
    object = vehicle_create(res, idx & 0xFFFF, &vehicle_tuning[VEHICLE_VARIANT_3]);
    return &object->rigid.object;
}

static OBJECT *vehicle_create_variant_4(RESOURCE *res, uint32 idx)
{
    VEHICLE *object;
    FUNCTION_MARKER(0x8002A478, "SLUS_005.10");
    object = vehicle_create(res, idx & 0xFFFF, &vehicle_tuning[VEHICLE_VARIANT_4]);
    return &object->rigid.object;
}

static OBJECT *vehicle_create_variant_5(RESOURCE *res, uint32 idx)
{
    VEHICLE *object;
    FUNCTION_MARKER(0x8002A49C, "SLUS_005.10");
    object = vehicle_create(res, idx & 0xFFFF, &vehicle_tuning[VEHICLE_VARIANT_5]);
    return &object->rigid.object;
}

static OBJECT *vehicle_create_variant_6(RESOURCE *res, uint32 idx)
{
    VEHICLE *object;
    FUNCTION_MARKER(0x8002A4C0, "SLUS_005.10");
    object = vehicle_create(res, idx & 0xFFFF, &vehicle_tuning[VEHICLE_VARIANT_6]);
    return &object->rigid.object;
}

static OBJECT *vehicle_create_variant_7(RESOURCE *res, uint32 idx)
{
    VEHICLE *object;
    FUNCTION_MARKER(0x8002A4E4, "SLUS_005.10");
    object = vehicle_create(res, idx & 0xFFFF, &vehicle_tuning[VEHICLE_VARIANT_7]);
    return &object->rigid.object;
}

static OBJECT *vehicle_create_variant_8(RESOURCE *res, uint32 idx)
{
    VEHICLE *object;
    FUNCTION_MARKER(0x8002A508, "SLUS_005.10");
    object = vehicle_create(res, idx & 0xFFFF, &vehicle_tuning[VEHICLE_VARIANT_8]);
    return &object->rigid.object;
}

static OBJECT *vehicle_create_variant_9(RESOURCE *res, uint32 idx)
{
    VEHICLE *object;
    FUNCTION_MARKER(0x8002A52C, "SLUS_005.10");
    object = vehicle_create(res, idx & 0xFFFF, &vehicle_tuning[VEHICLE_VARIANT_9]);
    return &object->rigid.object;
}

static OBJECT *vehicle_create_variant_10(RESOURCE *res, uint32 idx)
{
    VEHICLE *object;
    FUNCTION_MARKER(0x8002A574, "SLUS_005.10");
    object = vehicle_create(res, idx & 0xFFFF, &vehicle_tuning[VEHICLE_VARIANT_10]);
    return &object->rigid.object;
}

static OBJECT *vehicle_create_variant_11(RESOURCE *res, uint32 idx)
{
    VEHICLE *object;
    FUNCTION_MARKER(0x8002A550, "SLUS_005.10");
    object = vehicle_create(res, idx & 0xFFFF, &vehicle_tuning[VEHICLE_VARIANT_11]);
    return &object->rigid.object;
}

static sint32 vehicle_spawn_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    VEHICLE *object = (VEHICLE *)base;
    sint32 pos;
    VEHICLE *player_target;
    FUNCTION_MARKER(0x8002A350, "SLUS_005.10");
    if (mode == 1)
    {
        pos = object->rigid.object.pos.y;
        object->rigid.object.flags |= 0x88;
        object->rigid.object.handler = &vehicle_handler;
        pos -= 32768;
        object->rigid.object.pos.y = pos;
        object->rigid.object.matrix.t[1] = pos;
        vehicle_give_initial_weapons(object, ((uint8)(object->rigid.object.flags >> 24)) | 1);
        player_target = level_objects.player[PLAYER_SLOT_0];
        object->rigid.object.flags = ((uint16)object->rigid.object.flags);
        object_ref_set(&object->target, &object->rigid.object, player_target != NULL ? &player_target->rigid.object : NULL);
    }
    return 0;
}

static const OBJECT_HANDLER vehicle_spawn_handler = {vehicle_spawn_callback};

static const OBJECT_FACTORY variant_factories[12] = {
    {&vehicle_type, vehicle_create_variant_0 },
    {&vehicle_type, vehicle_create_variant_1 },
    {&vehicle_type, vehicle_create_variant_2 },
    {&vehicle_type, vehicle_create_variant_3 },
    {&vehicle_type, vehicle_create_variant_4 },
    {&vehicle_type, vehicle_create_variant_5 },
    {&vehicle_type, vehicle_create_variant_6 },
    {&vehicle_type, vehicle_create_variant_7 },
    {&vehicle_type, vehicle_create_variant_8 },
    {&vehicle_type, vehicle_create_variant_9 },
    {&vehicle_type, vehicle_create_variant_10},
    {&vehicle_type, vehicle_create_variant_11},
};

static const OBJECT_CLASS vehicle_classes[VEHICLE_VARIANT_COUNT] = {
    {&variant_factories[0],  &vehicle_spawn_handler},
    {&variant_factories[1],  &vehicle_spawn_handler},
    {&variant_factories[2],  &vehicle_spawn_handler},
    {&variant_factories[3],  &vehicle_spawn_handler},
    {&variant_factories[4],  &vehicle_spawn_handler},
    {&variant_factories[5],  &vehicle_spawn_handler},
    {&variant_factories[6],  &vehicle_spawn_handler},
    {&variant_factories[7],  &vehicle_spawn_handler},
    {&variant_factories[8],  &vehicle_spawn_handler},
    {&variant_factories[9],  &vehicle_spawn_handler},
    {&variant_factories[10], &vehicle_spawn_handler},
    {&variant_factories[11], &vehicle_spawn_handler},
    {&main_saucer_1_factory, &main_saucer_1_handler},
};

VEHICLE *vehicle_create_from_variant(uint32 idx)
{
    uint32 variant;
    const OBJECT_FACTORY *factory;
    FUNCTION_MARKER(0x80021C20, "SLUS_005.10");
    variant = idx & 0xFFFF;
    XASSERT(variant < VEHICLE_VARIANT_COUNT);

    factory = vehicle_classes[variant].factory;
    return (VEHICLE *)object_create_factory(factory, res_library[variant], 0, 0);
}

VEHICLE *vehicle_spawn_src(OBJECT *src, sint32 kind)
{
    VEHICLE *object;
    RESOURCE *res;
    const OBJECT_CLASS *object_class;
    FUNCTION_MARKER(0x80021E5C, "SLUS_005.10");
    XASSERT(kind >= 0 && kind < VEHICLE_VARIANT_COUNT);

    object_class = &vehicle_classes[kind];
    src->factory = object_class->factory;
    src->handler = object_class->handler;
    res = res_library[kind];
    src->tpl = 0;
    src->res = res;
    object = (VEHICLE *)object_clone(src);
    if (src->id > 0)
    {
        object->rigid.vel.x = object->rigid.object.matrix.m[0][2] * 4577 / 32;
        object->rigid.vel.y = 0;
        object->rigid.vel.z = object->rigid.object.matrix.m[2][2] * 4577 / 32;
    }
    return object;
}

static VEHICLE *vehicle_create(RESOURCE *asset, uint32 idx, const VEHICLE_TUNING *table)
{
    VEHICLE *object;
    OBJECT *child;
    uint32 j, kind, val, flags, slot;
    VEHICLE_WHEEL *part;
    const OBJECT_TEMPLATE *node, *definition;
    sint32 denominator;
    FUNCTION_MARKER(0x8002E630, "SLUS_005.10");
    idx &= 0xFFFF;
    object = (VEHICLE *)object_create_hierarchy(asset, idx, &vehicle_type, asset->anim.data != NULL ? 8 : 0);
    object->rigid.object.id = 0;
    object->rigid.object.kind = 2;
    object->rigid.object.flags |= 0x6000;
    object->rigid.object.counter = table->health;
    val = table->variant;
    object->engine_pitch = 1024;
    object->variant = val;
    object->air_drag = table->air_drag;
    if (asset->anim.data != NULL)
        object->rigid.object.flags |= 4;
    val = object->rigid.object.pos.y;
    object->rigid.object.handler = &vehicle_handler;
    object->ground_offset = 0 - val;
    for (j = 0; j < 12; ++j)
    {
        object->nodes[VEHICLE_NODE_COUNT - 1 - j] = 0;
    }
    for (child = object->rigid.object.child; child != 0; child = child->next)
    {
        if ((uint16)child->id < 4)
        {
            child->state = object_count_damage_stages(child) + 1;
            slot = (sint16)(uint16)child->id;
            val = table->health;
            child->counter = val;
            object->nodes[slot] = child;
        }
    }
    for (j = 0; j < 4; ++j)
    {
        kind = 9;
        if ((match_state.cheats & 1) == 0)
            kind = table->wheel_template[j >> 1];
        part = (VEHICLE_WHEEL *)object_create_hierarchy(res_library[13], kind, &vehicle_wheel_type, 0);
        part->object.kind = 8;
        definition = &res_library[13]->templates[kind];
        node = res_find_child_template(asset, idx, j + 0x8000);
        object_attach_template(&object->rigid.object, node, &part->object);
        object->nodes[VEHICLE_NODE_WHEEL_0 + j] = &part->object;
        val = (uint32)node->child == 0xFFFF ? 0u : asset->templates[node->child].pos.v[1];
        part->compression_limit = val;
        part->initial_y = part->object.pos.y;
        part->rest_y = part->object.pos.y;
        part->spring = table->spring[j >> 1];
        part->damper = table->damper[j >> 1];
        val = -definition->pos.y;
        denominator = (sint32)(val * 25734) / 4096;
        part->radius = val;
        /* MIPS DIV returns minus one for this positive dividend and zero divisor */
        val = denominator != 0 ? (uint32)(16777216 / denominator) : 0xFFFFFFFF;
        part->spin_scale = val;
        val = random_next() & 0xFFFF;
        memcpy(&part->object.rot.x, &val, sizeof(val));
        part->object.rot.z = (j & 1) << 11;
        val = table->wheel_flags;
        flags = part->object.flags;
        val = (val >> j & 1) << 16 | j << 19;
        if (j < 2)
            val |= 0x20000;
        part->object.flags = flags | val;
        object_update_matrix(&part->object);
    }
    child = object_allocate(&object_base_type);
    object->nodes[VEHICLE_NODE_WEAPON_MOUNT] = child;
    node = res_find_child_template(asset, idx, 0x8100);
    if (node != 0)
        object_attach_template(&object->rigid.object, node, child);
    else
    {
        child->pos.y = 0xFFFFAAAB;
        object_update_matrix(child);
        object_append_child(&object->rigid.object, child);
    }
    object->rigid.inverse_inertia = table->inverse_inertia;
    val = table->mass;
    object->rigid.mass = val;
    memset(&object->rigid.angular_vel, 0, sizeof(object->rigid.angular_vel));
    val = object->rigid.angular_vel.x;
    object->rigid.vel.x = val;
    object->rigid.vel.y = object->rigid.angular_vel.y;
    object->rigid.vel.z = object->rigid.angular_vel.z;
    object_ref_clear(&object->rigid.object.target.link);
    object_ref_clear(&object->rigid.object.support);
    memset(&object->controls, 0, sizeof(object->controls));
    object->controls.gear = 1;
    object->controls.throttle_limit = table->throttle_limit;
    object->controls.steering_base = table->steering_base;
    object->controls.steering_speed = table->steering_speed;
    val = table->drag;
    object->controls.drag = val;
    object->rigid.object.hud_tex = object_acquire_hud_tex(&object->rigid.object);
    return object;
}

uint32 vehicle_spawn_opponents(void)
{
    static const uint32 flags_by_choice[4] = {0x02000000, 0x04000000, 0x08000000, 0x10000000};
    uint32 lane;
    uint32 choice;
    uint32 sel;
    VEHICLE *object;
    FUNCTION_MARKER(0x80023B40, "SLUS_005.10");
    for (lane = 0; lane < 4; ++lane)
    {
        if ((sint8)match_state.cars[2 + lane] < 0)
            continue;
        if ((sint8)game_flow.opponent_spawns[lane] == 0)
            continue;
        if (object_list_get_id_first(&object_active, lane + 1) != 0)
            continue;
        object = vehicle_spawn_by_id((sint32)lane + 1);
        if (object == 0)
            continue;
        object->rigid.object.state = 1;
        object->rigid.object.flags &= 0xFFFFFF;
        sel = 0;
        while (sel < 3)
        {
            choice = (random_next() << 2) >> 15;
            choice = flags_by_choice[choice];
            if ((object->rigid.object.flags & choice) != 0)
                continue;
            object->rigid.object.flags |= choice;
            ++sel;
        }
        if ((sint8)game_options.difficulty == 0)
            vehicle_set_health(object, object->rigid.object.counter >> 1);
        object_activate(&object->rigid.object);
        object->rigid.vel.x = (sint32)(object->rigid.object.matrix.m[0][2] * 4577u) / 32;
        object->rigid.vel.y = 0;
        object->rigid.vel.z = (sint32)(object->rigid.object.matrix.m[2][2] * 4577u) / 32;
        --game_flow.opponent_spawns[lane];
    }
    return 0;
}

const uint8 *object_disp_name(const VEHICLE *object)
{
    uint32 character;
    FUNCTION_MARKER(0x8002B940, "SLUS_005.10");
    if (object->rigid.object.id == -1)
        return game_player_one;
    if (object->rigid.object.id == -2)
        return game_player_two;
    character = object->variant;
    XASSERT(character < GAME_CHARACTER_COUNT);

    return game_characters[character].vehicle;
}
