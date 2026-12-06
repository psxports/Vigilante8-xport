#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "shell_resources.h"
#include "movie.h"
#include "bitmap.h"
#include "psx_gpu.h"
#include "object_lifecycle.h"
#include "game_diagnostics.h"
#include "psx.h"
#include "xport.h"
#include "xport_trace.h"
#include "asset_stream.h"
#include "game.h"
#include "object_classes.h"

static VEHICLE *vehicle_create(RESOURCE *asset, uint32 idx, const VEHICLE_TUNING *table);

static OBJECT *vehicle_create_variant_0(RESOURCE *resource, uint32 idx)
{
    VEHICLE *object;
    FUNCTION_MARKER(0x8002A3E8, "SLUS_005.10");
    object = vehicle_create(resource, idx & 0xFFFFu, &vehicle_tuning[VEHICLE_VARIANT_0]);
    return &object->rigid.object;
}

static OBJECT *vehicle_create_variant_1(RESOURCE *resource, uint32 idx)
{
    VEHICLE *object;
    FUNCTION_MARKER(0x8002A40C, "SLUS_005.10");
    object = vehicle_create(resource, idx & 0xFFFFu, &vehicle_tuning[VEHICLE_VARIANT_1]);
    return &object->rigid.object;
}

static OBJECT *vehicle_create_variant_2(RESOURCE *resource, uint32 idx)
{
    VEHICLE *object;
    FUNCTION_MARKER(0x8002A430, "SLUS_005.10");
    object = vehicle_create(resource, idx & 0xFFFFu, &vehicle_tuning[VEHICLE_VARIANT_2]);
    return &object->rigid.object;
}

static OBJECT *vehicle_create_variant_3(RESOURCE *resource, uint32 idx)
{
    VEHICLE *object;
    FUNCTION_MARKER(0x8002A454, "SLUS_005.10");
    object = vehicle_create(resource, idx & 0xFFFFu, &vehicle_tuning[VEHICLE_VARIANT_3]);
    return &object->rigid.object;
}

static OBJECT *vehicle_create_variant_4(RESOURCE *resource, uint32 idx)
{
    VEHICLE *object;
    FUNCTION_MARKER(0x8002A478, "SLUS_005.10");
    object = vehicle_create(resource, idx & 0xFFFFu, &vehicle_tuning[VEHICLE_VARIANT_4]);
    return &object->rigid.object;
}

static OBJECT *vehicle_create_variant_5(RESOURCE *resource, uint32 idx)
{
    VEHICLE *object;
    FUNCTION_MARKER(0x8002A49C, "SLUS_005.10");
    object = vehicle_create(resource, idx & 0xFFFFu, &vehicle_tuning[VEHICLE_VARIANT_5]);
    return &object->rigid.object;
}

static OBJECT *vehicle_create_variant_6(RESOURCE *resource, uint32 idx)
{
    VEHICLE *object;
    FUNCTION_MARKER(0x8002A4C0, "SLUS_005.10");
    object = vehicle_create(resource, idx & 0xFFFFu, &vehicle_tuning[VEHICLE_VARIANT_6]);
    return &object->rigid.object;
}

static OBJECT *vehicle_create_variant_7(RESOURCE *resource, uint32 idx)
{
    VEHICLE *object;
    FUNCTION_MARKER(0x8002A4E4, "SLUS_005.10");
    object = vehicle_create(resource, idx & 0xFFFFu, &vehicle_tuning[VEHICLE_VARIANT_7]);
    return &object->rigid.object;
}

static OBJECT *vehicle_create_variant_8(RESOURCE *resource, uint32 idx)
{
    VEHICLE *object;
    FUNCTION_MARKER(0x8002A508, "SLUS_005.10");
    object = vehicle_create(resource, idx & 0xFFFFu, &vehicle_tuning[VEHICLE_VARIANT_8]);
    return &object->rigid.object;
}

static OBJECT *vehicle_create_variant_9(RESOURCE *resource, uint32 idx)
{
    VEHICLE *object;
    FUNCTION_MARKER(0x8002A52C, "SLUS_005.10");
    object = vehicle_create(resource, idx & 0xFFFFu, &vehicle_tuning[VEHICLE_VARIANT_9]);
    return &object->rigid.object;
}

static OBJECT *vehicle_create_variant_10(RESOURCE *resource, uint32 idx)
{
    VEHICLE *object;
    FUNCTION_MARKER(0x8002A574, "SLUS_005.10");
    object = vehicle_create(resource, idx & 0xFFFFu, &vehicle_tuning[VEHICLE_VARIANT_10]);
    return &object->rigid.object;
}

static OBJECT *vehicle_create_variant_11(RESOURCE *resource, uint32 idx)
{
    VEHICLE *object;
    FUNCTION_MARKER(0x8002A550, "SLUS_005.10");
    object = vehicle_create(resource, idx & 0xFFFFu, &vehicle_tuning[VEHICLE_VARIANT_11]);
    return &object->rigid.object;
}

static uint32 vehicle_spawn_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    VEHICLE *object = (VEHICLE *)base;
    uint32 pos, flags;
    VEHICLE *player_target;
    FUNCTION_MARKER(0x8002A350, "SLUS_005.10");
    if (mode == 1u)
    {
        flags = object->rigid.object.flags;
        pos = object->rigid.object.pos.y;
        object->rigid.object.flags = flags | 0x88u;
        flags = (uint8)(object->rigid.object.flags >> 24);
        object->rigid.object.handler = &vehicle_handler;
        pos -= 0x8000u;
        object->rigid.object.pos.y = pos;
        object->rigid.object.transform.t[1] = pos;
        vehicle_give_initial_weapons(object, flags | 1u);
        flags = (uint16)object->rigid.object.flags;
        player_target = level_objects.player[PLAYER_SLOT_0];
        object->rigid.object.flags = flags;
        object_ref_set(&object->target, &object->rigid.object, player_target != NULL ? &player_target->rigid.object : NULL);
    }
    return 0u;
}

static const OBJECT_HANDLER vehicle_spawn_handler = {vehicle_spawn_callback};

static const OBJECT_FACTORY variant_factories[12] = {
    {&vehicle_type, vehicle_create_variant_0}, {&vehicle_type, vehicle_create_variant_1}, {&vehicle_type, vehicle_create_variant_2}, {&vehicle_type, vehicle_create_variant_3}, {&vehicle_type, vehicle_create_variant_4}, {&vehicle_type, vehicle_create_variant_5}, {&vehicle_type, vehicle_create_variant_6}, {&vehicle_type, vehicle_create_variant_7}, {&vehicle_type, vehicle_create_variant_8}, {&vehicle_type, vehicle_create_variant_9}, {&vehicle_type, vehicle_create_variant_10}, {&vehicle_type, vehicle_create_variant_11},
};

static const OBJECT_CLASS vehicle_classes[VEHICLE_VARIANT_COUNT] = {{&variant_factories[0], &vehicle_spawn_handler}, {&variant_factories[1], &vehicle_spawn_handler}, {&variant_factories[2], &vehicle_spawn_handler}, {&variant_factories[3], &vehicle_spawn_handler}, {&variant_factories[4], &vehicle_spawn_handler}, {&variant_factories[5], &vehicle_spawn_handler}, {&variant_factories[6], &vehicle_spawn_handler}, {&variant_factories[7], &vehicle_spawn_handler}, {&variant_factories[8], &vehicle_spawn_handler}, {&variant_factories[9], &vehicle_spawn_handler}, {&variant_factories[10], &vehicle_spawn_handler}, {&variant_factories[11], &vehicle_spawn_handler}, {&main_saucer_1_factory, &main_saucer_1_handler}};

VEHICLE *vehicle_create_from_variant(uint32 idx)
{
    uint32 variant;
    const OBJECT_FACTORY *factory;
    RESOURCE *resource;
    FUNCTION_MARKER(0x80021C20, "SLUS_005.10");
    variant = idx & 0xFFFFu;
    XASSERT(variant < VEHICLE_VARIANT_COUNT);
    if (variant >= VEHICLE_VARIANT_COUNT)
        abort();
    factory = vehicle_classes[variant].factory;
    resource = resource_library[variant];
    return (VEHICLE *)object_create_factory(factory, resource, 0, 0);
}

VEHICLE *vehicle_spawn_src(OBJECT *src, sint32 kind)
{
    VEHICLE *object;
    RESOURCE *resource;
    const OBJECT_CLASS *object_class;
    sint32 component;
    FUNCTION_MARKER(0x80021E5C, "SLUS_005.10");
    XASSERT(kind >= 0 && kind < VEHICLE_VARIANT_COUNT);
    if (kind < 0 || kind >= VEHICLE_VARIANT_COUNT)
        abort();
    object_class = &vehicle_classes[kind];
    src->factory = object_class->factory;
    src->handler = object_class->handler;
    resource = resource_library[kind];
    src->template_idx = 0;
    src->resource = resource;
    object = (VEHICLE *)object_clone(src);
    if (src->id > 0)
    {
        component = object->rigid.object.transform.m[0][2] * 4577;
        object->rigid.velocity.v[0] = component / 32;
        object->rigid.velocity.v[1] = 0;
        component = object->rigid.object.transform.m[2][2] * 4577;
        object->rigid.velocity.v[2] = component / 32;
    }
    return object;
}

static VEHICLE *vehicle_create(RESOURCE *asset, uint32 idx, const VEHICLE_TUNING *table)
{
    VEHICLE *object;
    OBJECT *child;
    uint32 src, j, kind, val, flags, slot;
    VEHICLE_WHEEL *part;
    const OBJECT_TEMPLATE *node, *definition;
    sint32 denominator;
    FUNCTION_MARKER(0x8002E630u, "SLUS_005.10");
    idx &= 0xFFFFu;
    object = (VEHICLE *)object_create_hierarchy(asset, idx, &vehicle_type, asset->animation.data != NULL ? 8u : 0u);
    flags = object->rigid.object.flags;
    object->rigid.object.id = 0u;
    object->rigid.object.kind = 2u;
    object->rigid.object.flags = flags | 0x6000u;
    object->rigid.object.health = table->health;
    val = table->variant;
    object->engine_pitch = 1024u;
    object->variant = val;
    object->air_drag = table->air_drag;
    if (asset->animation.data != NULL)
        object->rigid.object.flags = object->rigid.object.flags | 4u;
    val = object->rigid.object.pos.y;
    object->rigid.object.handler = &vehicle_handler;
    object->ground_offset = -val;
    for (j = 0u; j < 12u; ++j)
        object->nodes[VEHICLE_NODE_COUNT - 1 - j] = 0u;
    for (child = object->rigid.object.child; child != 0u; child = child->next)
    {
        if ((uint16)child->id < 4u)
        {
            child->state = object_count_damage_stages(child) + 1u;
            slot = (sint16)(uint16)child->id;
            val = table->health;
            child->health = val;
            object->nodes[slot] = child;
        }
    }
    for (j = 0u; j < 4u; ++j)
    {
        kind = 9u;
        if ((match_state.cheats & 1u) == 0u)
            kind = table->wheel_template[j >> 1];
        part = (VEHICLE_WHEEL *)object_create_hierarchy(resource_library[13u], kind, &vehicle_wheel_type, 0u);
        part->object.kind = 8u;
        definition = &resource_library[13u]->templates[kind];
        node = resource_find_child_template(asset, idx, j + 0x8000u);
        object_attach_template(&object->rigid.object, node, &part->object);
        object->nodes[VEHICLE_NODE_WHEEL_0 + j] = &part->object;
        src = node->child;
        val = src == 0xFFFFu ? 0u : asset->templates[src].pos.v[1];
        src = part->object.pos.y;
        part->compression_limit = val;
        part->initial_y = src;
        part->rest_y = src;
        part->spring = table->spring[j >> 1];
        part->damper = table->damper[j >> 1];
        val = 0u - definition->pos.v[1];
        denominator = (sint32)(val * 25734u) / 4096;
        part->radius = val;
        /* MIPS DIV returns minus one for this positive dividend and zero divisor */
        val = denominator != 0 ? (uint32)(16777216 / denominator) : 0xFFFFFFFFu;
        part->spin_scale = val;
        val = random_next() & 0xFFFFu;
        src = (j & 1u) << 11;
        memcpy(&part->object.rotation.x, &val, sizeof(val));
        part->object.rotation.z = src;
        val = table->wheel_flags;
        flags = part->object.flags;
        val = (((val >> j) & 1u) << 16) | (j << 19);
        if (j < 2u)
            val |= 0x20000u;
        part->object.flags = flags | val;
        object_update_matrix(&part->object);
    }
    child = object_allocate(&object_base_type);
    object->nodes[VEHICLE_NODE_WEAPON_MOUNT] = child;
    node = resource_find_child_template(asset, idx, 0x8100u);
    if (node != 0u)
        object_attach_template(&object->rigid.object, node, child);
    else
    {
        child->pos.y = 0xFFFFAAABu;
        object_update_matrix(child);
        object_append_child(&object->rigid.object, child);
    }
    object->rigid.inverse_inertia = table->inverse_inertia;
    val = table->mass;
    object->rigid.mass = val;
    memset(&object->rigid.angular_velocity, 0, sizeof(object->rigid.angular_velocity));
    val = object->rigid.angular_velocity.v[0];
    src = object->rigid.angular_velocity.v[1];
    flags = object->rigid.angular_velocity.v[2];
    object->rigid.velocity.v[0] = val;
    object->rigid.velocity.v[1] = src;
    object->rigid.velocity.v[2] = flags;
    object_ref_clear(&object->rigid.object.target.link);
    object_ref_clear(&object->rigid.object.support);
    memset(&object->controls, 0, sizeof(object->controls));
    object->controls.gear = 1u;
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
    static const uint32 flags_by_choice[4] = {0x02000000u, 0x04000000u, 0x08000000u, 0x10000000u};
    uint32 lane;
    uint32 flags;
    uint32 choice;
    uint32 sel;
    sint32 product;
    VEHICLE *object;
    FUNCTION_MARKER(0x80023B40u, "SLUS_005.10");
    for (lane = 0u; lane < 4u; ++lane)
    {
        if ((sint8)match_state.cars[2 + lane] < 0)
            continue;
        if ((sint8)game_flow.opponent_spawns[lane] == 0)
            continue;
        if (object_list_get_id_first(&object_active, lane + 1) != 0u)
            continue;
        object = vehicle_spawn_by_id((sint32)lane + 1);
        if (object == 0u)
            continue;
        flags = object->rigid.object.flags;
        object->rigid.object.state = 1u;
        object->rigid.object.flags = flags & 0xFFFFFFu;
        sel = 0u;
        while (sel < 3u)
        {
            choice = (random_next() << 2u) >> 15u;
            flags = object->rigid.object.flags;
            choice = flags_by_choice[choice];
            if ((flags & choice) != 0u)
                continue;
            object->rigid.object.flags = flags | choice;
            ++sel;
        }
        if ((sint8)game_options.difficulty == 0)
            (void)vehicle_set_health(object, object->rigid.object.health >> 1u);
        (void)object_activate(&object->rigid.object);
        product = ((object->rigid.object.transform.m[0][2])) * 4577u;
        object->rigid.velocity.v[0] = (product / 32);
        object->rigid.velocity.v[1] = 0u;
        product = ((object->rigid.object.transform.m[2][2])) * 4577u;
        object->rigid.velocity.v[2] = (product / 32);
        --game_flow.opponent_spawns[lane];
    }
    return 0u;
}
