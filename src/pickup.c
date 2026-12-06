#include "game.h"
#include "game_diagnostics.h"
#include "pickup.h"
#include "weapon.h"

static const sint16 pickup_models[12] = {11, 12, 10, 0, -1, -1, 2, 4, 6, 9, 8, 14};

static uint32 pickup_choose_variant(uint32 flags)
{
    uint32 attempts, idx;
    FUNCTION_MARKER(0x8003CE24, "SLUS_005.10");
    XASSERT(game_options.difficulty < 3u);
    if (game_options.difficulty >= 3u)
        game_fatal("Invalid pickup difficulty");
    attempts = 2 - (sint8)game_options.difficulty;
    for (;;)
    {
        idx = (random_next() * 12) >> 15;
        if (pickup_models[idx] < 0)
            continue;
        if ((flags & (1 << ((idx + 19) & 31))) == 0)
            continue;
        if (idx == 11)
            return idx;
        --attempts;
        if ((flags & 0x40000000) == 0 || attempts == 0xFFFFFFFF)
            return idx;
    }
}

static OBJECT *pickup_clone_from_src(uint32 mask, OBJECT *src)
{
    uint32 idx, flags, special = 0u;
    OBJECT *object;
    FUNCTION_MARKER(0x8003CF90u, "SLUS_005.10");
    if (src == 0u)
        return 0u;
    mask &= src->flags;
    if (mask == 0u)
        return 0u;
    idx = pickup_choose_variant(mask);
    if (idx == 3u)
        game_flow.pickups.health_spawned = game_flow.pickups.health_spawned + 1u;
    if ((sint32)idx >= 5)
    {
        flags = src->flags;
        if ((flags & 0x40000000u) != 0u)
            special = (flags & 0x3F000000u) != 0u;
    }
    src->state = (uint8)special;
    src->template_idx = special != 0u ? 13u : (uint16)pickup_models[idx];
    object = object_clone(src);
    object->template_idx = pickup_models[idx];
    return object;
}

OBJECT *pickup_spawn_from_src(uint32 mask, OBJECT *src)
{
    OBJECT *object;
    FUNCTION_MARKER(0x8003D080u, "SLUS_005.10");
    object = pickup_clone_from_src(mask, src);
    if (object != 0u)
    {
        src->flags = src->flags | 0x8000u;
        (void)object_activate(object);
    }
    return object;
}

static OBJECT *pickup_spawn_random_from_src(uint32 mask, OBJECT *src)
{
    OBJECT *node = src, *object;
    uint32 count = 0;
    sint32 product;
    uint32 idx;
    FUNCTION_MARKER(0x8003D0D0, "SLUS_005.10");
    while (node != 0)
    {
        node = node->next;
        ++count;
    }
    product = random_next() * count;
    idx = product >> 15;
    node = src;
    while (idx-- != 0)
        node = node->next;
    object = pickup_clone_from_src(mask, node);
    if (object != 0)
    {
        src->flags = src->flags | 0x8000;
        (void)object_activate(object);
    }
    return object;
}

static uint32 pickup_falling_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *object = base;
    uint32 x;
    uint32 y;
    uint32 z;
    uint32 velocity;
    sint32 height;
    uint32 remaining;
    FUNCTION_MARKER(0x8003CD0C, "SLUS_005.10");
    if (mode == 1)
    {
        base->kind = 3;
        base->flags = 128;
        return 0;
    }
    if (mode != 0)
        return 0;
    x = base->transform.t[0];
    velocity = object->debris.velocity.v[0];
    base->transform.t[0] = x + velocity;
    y = base->transform.t[1];
    velocity = object->debris.velocity.v[1];
    z = base->transform.t[2];
    base->transform.t[1] = y + velocity;
    velocity = object->debris.velocity.v[2];
    base->transform.t[2] = z + velocity;
    x = base->transform.t[0];
    velocity = object->debris.velocity.v[1];
    z = base->transform.t[2];
    object->debris.velocity.v[1] = velocity + 90;
    height = terrain_height_at(x, z);
    y = base->transform.t[1];
    if (height >= (sint32)y)
        return 0;
    velocity = object->debris.velocity.v[1];
    remaining = object->debris.bounces;
    base->transform.t[1] = height;
    velocity = -velocity;
    velocity = (sint32)velocity / 2;
    remaining = (remaining - 1) & 0xFF;
    object->debris.bounces = remaining;
    object->debris.velocity.v[1] = velocity;
    if (remaining == 0)
    {
        (void)object_schedule(base, 600);
        base->handler = &main_pu_weapon_upgrade_handler;
        x = base->transform.t[0];
        y = base->transform.t[1];
        z = base->transform.t[2];
        base->pos.x = x;
        base->pos.y = y;
        base->pos.z = z;
    }
    return 0;
}

static const OBJECT_HANDLER pickup_falling_handler = {pickup_falling_callback};

OBJECT *pickup_spawn_falling(uint32 mask, const sint32 *pos, const sint32 *velocity)
{
    uint32 idx, model, x, y, z;
    RESOURCE *asset;
    DEBRIS_MOTION *debris;
    OBJECT *object;
    FUNCTION_MARKER(0x8003CEE0, "SLUS_005.10");
    idx = pickup_choose_variant(mask);
    asset = level_objects.pickup_resource;
    model = (uint16)pickup_models[idx];
    object = object_create_hierarchy(asset, model, &debris_type, 0);
    debris = &object->debris;
    debris->active = 1;
    object->handler = &pickup_falling_handler;
    x = pos[0];
    y = pos[1];
    z = pos[2];
    object->pos.x = x;
    object->pos.y = y;
    object->pos.z = z;
    x = velocity[0];
    y = velocity[1];
    z = velocity[2];
    debris->velocity.v[0] = x;
    debris->velocity.v[1] = y;
    debris->velocity.v[2] = z;
    debris->bounces = 2;
    (void)object_activate(object);
    return object;
}

intptr pickup_handle_destroyed_object(OBJECT *object)
{
    OBJECT_NODE *node;
    OBJECT *src;
    uint32 flags, kind, random, product;
    sint32 identifier;
    VECTOR3 velocity;
    FUNCTION_MARKER(0x80022120, "SLUS_005.10");
    kind = object->kind;
    if (kind != 0)
        return kind;
    identifier = object->id;
    node = object_list_find_id(&object_srcs, identifier, 0);
    if (node != 0)
    {
        src = node->object;
        flags = src->flags;
        if ((flags & 2) != 0)
        {
            src->flags = (flags & ~2) | 0x200;
            src = node->object;
            return (intptr)pickup_spawn_from_src(0x7F780000, src);
        }
        if ((flags & 0x200) != 0)
            return flags & 0x200;
        object_free_node(node);
        object->id = 0;
    }
    src = object_list_get_id_first(&object_active, identifier);
    if (src != 0 && src->kind == 3)
        object_remove_registered(src);
    if (object->health < 121)
        return 1;
    random = random_next() & 3;
    if (random != 0)
        return random;
    random = random_next();
    product = random << 1;
    product = (product + random) << 6;
    product = (product - random) << 2;
    product = (product - random) << 2;
    product -= random;
    velocity.v[0] = ((sint32)product >> 15) - 1525;
    velocity.v[1] = -4577;
    random = random_next();
    product = random << 1;
    product = (product + random) << 6;
    product = (product - random) << 2;
    product = (product - random) << 2;
    product -= random;
    velocity.v[2] = ((sint32)product >> 15) - 1525;
    return (intptr)pickup_spawn_falling(0x7F780000, object->pos.v, velocity.v);
}

enum PICKUP_ACTION
{
    PICKUP_HEALTH,
    PICKUP_TIMER_0,
    PICKUP_TIMER_2,
    PICKUP_TIMER_1,
    PICKUP_WEAPON_2,
    PICKUP_WEAPON_1,
    PICKUP_WEAPON_3,
    PICKUP_WEAPON_4,
    PICKUP_WEAPON_5,
    PICKUP_SPECIAL,
    PICKUP_SKIP
};

static const enum PICKUP_ACTION pickup_action[15] = {PICKUP_HEALTH, PICKUP_SKIP, PICKUP_WEAPON_1, PICKUP_SKIP, PICKUP_WEAPON_2, PICKUP_SKIP, PICKUP_WEAPON_3, PICKUP_SKIP, PICKUP_WEAPON_5, PICKUP_WEAPON_4, PICKUP_TIMER_2, PICKUP_TIMER_0, PICKUP_TIMER_1, PICKUP_SKIP, PICKUP_SPECIAL};

static uint32 pickup_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    VEHICLE *vehicle;
    RESOURCE *asset;
    uint32 kind, target, key = 0;
    const OBJECT_HANDLER *callback = NULL;
    WEAPON *weapon;
    const OBJECT_TEMPLATE *desc;
    OBJECT *other, *part, *respawn;
    uint32 voice, sample, i, flags;
    uint32 pickup_health, pickup_pos, vehicle_pos;
    sint32 special, respawn_id;
    sint32 template_idx = -1, cur, capacity, grant, remaining;
    FUNCTION_MARKER(0x8003C61C, "SLUS_005.10");
    if (mode == 0)
    {
        object->rotation.y = object->rotation.y + 68;
        if (event != NULL && event->val.scalar != 0)
            object_update_matrix(object);
        return 0;
    }
    if (mode == 1)
    {
        asset = object->resource;
        flags = object->flags;
        capacity = object->lod_distance;
        level_objects.pickup_resource = asset;
        object->kind = 3;
        object->flags = (flags | 0x380) & ~8;
        if (capacity == 0)
            object->lod_distance = 2048000;
        if (object->template_idx == 13)
            object->template_idx = pickup_models[pickup_choose_variant(object->flags)];
        return 0;
    }
    if (mode == 2)
    {
        if (object->kind == 3)
        {
            effect_spawn_at(object->pos.v, 23);
            object_remove_registered(object);
        }
        else
            object->flags = object->flags & ~0x8000;
        return 0xFFFFFFFF;
    }
    if (mode != 3)
        return 0;
    other = event->contact->object;
    kind = other->kind;
    if (kind != 2)
        return kind == 7;
    vehicle = (VEHICLE *)other;
    special = (sint8)object->state;
    asset = resource_library[15u];
    kind = special != 0 && vehicle->rigid.object.id > 0 ? 14 : object->template_idx;
    if (kind >= 15)
        return 0;
    target = pickup_action[kind];
    switch (target)
    {
        case PICKUP_HEALTH:
            if (vehicle->variant == 12)
            {
                cur = vehicle->rigid.object.health;
                capacity = vehicle->rigid.object.attributes;
                cur += 375;
                vehicle->rigid.object.health = cur < capacity ? cur : capacity;
            }
            else
            {
                remaining = 500;
                for (i = 0; i < 2; ++i)
                {
                    part = vehicle->nodes[VEHICLE_NODE_BODY_0 + i];
                    if (part == NULL)
                        continue;
                    capacity = vehicle->rigid.object.health;
                    cur = part->health;
                    capacity -= cur;
                    grant = capacity < remaining ? capacity : remaining;
                    part->health = cur + grant;
                    remaining -= grant;
                }
                part = vehicle->nodes[VEHICLE_NODE_BODY_2];
                if (part != NULL)
                {
                    cur = part->health + remaining;
                    capacity = vehicle->rigid.object.health;
                    part->health = cur < capacity ? cur : capacity;
                }
            }
            sample = 39;
            break;
        case PICKUP_TIMER_0:
            vehicle->timer[VEHICLE_TIMER_0] = 900;
            sample = 38;
            break;
        case PICKUP_TIMER_2:
            vehicle->timer[VEHICLE_TIMER_POSITION] = 900;
            sample = 38;
            break;
        case PICKUP_TIMER_1:
            vehicle->timer[VEHICLE_TIMER_VULNERABILITY] = 900;
            sample = 38;
            break;
        case PICKUP_WEAPON_2:
            callback = &weapon_type_2_handler;
            template_idx = 17;
            key = 0x8012;
            goto equip;
        case PICKUP_WEAPON_1:
            callback = &weapon_type_1_handler;
            template_idx = 0;
            key = 0x8011;
            goto equip;
        case PICKUP_WEAPON_3:
            callback = &weapon_type_3_handler;
            template_idx = 7;
            key = 0x8013;
            goto equip;
        case PICKUP_WEAPON_4:
            callback = &weapon_type_4_handler;
            template_idx = 10;
            key = 0x8014;
            goto equip;
        case PICKUP_WEAPON_5:
            callback = &weapon_type_5_handler;
            template_idx = 13;
            key = 0x8015;
            goto equip;
        case PICKUP_SPECIAL:
            desc = object_find_template(&vehicle->rigid.object, 0x801F);
            key = 0x801F;
            kind = vehicle->variant;
            asset = vehicle->rigid.object.resource;
            callback = weapon_special_handler(kind);
            template_idx = desc != 0 && callback != 0 ? (sint16)desc->child : -1;
            goto equip;
        case PICKUP_SKIP:
            return 0;
        default:
            game_fatal("Invalid pickup action");
            return 0;
    }
    voice = audio_find_voice();
    audio_play_at_point(voice, audio_playback.main_bank, sample, object->transform.t);
    if (vehicle->rigid.object.id == -1)
        effect_flash_at(vehicle->rigid.object.transform.t, 0x08404040);
    respawn_id = object->id;
    object_remove_registered(object);
    respawn = object_list_get_id_first(&object_srcs, respawn_id);
    if (respawn != 0)
    {
        object_schedule(respawn, 600);
        game_flow.pickups.supplies = game_flow.pickups.supplies - 1;
    }
    return 0xFFFFFFFE;
equip:
    if (template_idx >= 0)
    {
        voice = audio_find_voice();
        audio_play_at_point(voice, audio_playback.main_bank, 37, object->transform.t);
        if (vehicle->rigid.object.id == -1)
            effect_flash_at(vehicle->rigid.object.transform.t, 0x08404040);
        weapon = (WEAPON *)object_create_hierarchy(asset, template_idx, &weapon_type, 8);
        weapon->object.flags = 0x10000;
        weapon->object.handler = callback;
        if (callback != 0)
            object_event(callback, &weapon->object, 1, NULL);
        weapon->object.attributes = weapon->object.health;
        pickup_health = object->health;
        if (pickup_health != 0)
            weapon->object.health = pickup_health;
        desc = object_find_template(&vehicle->rigid.object, key);
        weapon->mount = desc;
        weapon->object.rotation = desc->rotation;
        for (i = 0; i < 3; ++i)
        {
            pickup_pos = object->pos.v[i];
            vehicle_pos = vehicle->rigid.object.pos.v[i];
            weapon->object.pos.v[i] = pickup_pos - vehicle_pos;
        }
        object_update_matrix(&weapon->object);
        object_enable_updates(&weapon->object);
        vehicle_equip_weapon(vehicle, &weapon->object);
    }
    respawn_id = object->id;
    object_remove_registered(object);
    respawn = object_list_get_id_first(&object_srcs, respawn_id);
    if (respawn != 0)
    {
        object_schedule(respawn, 600);
        game_flow.pickups.weapons = game_flow.pickups.weapons - 1;
    }
    return 0xFFFFFFFE;
}

const OBJECT_FACTORY main_pu_weapon_upgrade_factory = {&object_base_type, NULL};
const OBJECT_HANDLER main_pu_weapon_upgrade_handler = {pickup_callback};

uint32 pickup_fill_weapons(uint32 mask)
{
    uint32 result, random, count, limit;
    OBJECT *src;
    FUNCTION_MARKER(0x800239C0, "SLUS_005.10");
    limit = (sint16)game_flow.level_parameters.weapon_limit;
    count = game_flow.pickups.weapons;
    result = count < limit;
    while (result != 0)
    {
        random = random_next();
        count = object_list_count_eligible(&object_srcs, mask);
        src = object_list_nth_eligible(&object_srcs, mask, (sint32)(random * count) >> 15);
        result = pickup_spawn_random_from_src(mask, src) != NULL;
        if (result == 0)
            break;
        count = game_flow.pickups.weapons;
        limit = (sint16)game_flow.level_parameters.weapon_limit;
        ++count;
        game_flow.pickups.weapons = count;
        result = count < limit;
    }
    return result;
}

uint32 pickup_fill_supplies(void)
{
    uint32 result, mask, random, count, limit;
    OBJECT *src;
    FUNCTION_MARKER(0x80023A60, "SLUS_005.10");
    limit = (sint16)game_flow.level_parameters.supply_limit;
    count = game_flow.pickups.supplies;
    result = count < limit;
    while (result != 0)
    {
        mask = 0x780000;
        if ((sint8)match_state.mode == 3)
        {
            limit = (sint16)game_flow.level_parameters.health_limit;
            count = game_flow.pickups.health_spawned;
            if (count >= limit)
                mask = 0x380000;
        }
        if (mask == 0x780000 && (random_next() & 3) == 0)
            mask = 0x380000;
        random = random_next();
        count = object_list_count_eligible(&object_srcs, mask);
        src = object_list_nth_eligible(&object_srcs, mask, (sint32)(random * count) >> 15);
        result = pickup_spawn_random_from_src(mask, src) != NULL;
        if (result == 0)
            break;
        count = game_flow.pickups.supplies;
        limit = (sint16)game_flow.level_parameters.supply_limit;
        ++count;
        game_flow.pickups.supplies = count;
        result = count < limit;
    }
    return result;
}
