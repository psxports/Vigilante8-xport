#include "game.h"
#include "pickup.h"
#include "weapon.h"

static const sint16 pickup_models[12] = {11, 12, 10, 0, -1, -1, 2, 4, 6, 9, 8, 14};

static uint32 pickup_choose_variant(uint32 flags)
{
    uint32 attempts, idx;
    FUNCTION_MARKER(0x8003CE24, "SLUS_005.10");
    XASSERT(game_options.difficulty < 3u);
    attempts = 2 - (sint8)game_options.difficulty;
    for (;;)
    {
        idx = (random_next() * 12) >> 15;
        if (pickup_models[idx] < 0)
            continue;
        if ((flags & 1 << (idx + 19 & 31)) == 0)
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
    uint32 idx, flags, special = 0;
    OBJECT *object;
    FUNCTION_MARKER(0x8003CF90, "SLUS_005.10");
    if (src == 0)
        return 0;
    mask &= src->flags;
    if (mask == 0)
        return 0;
    idx = pickup_choose_variant(mask);
    if (idx == 3)
        game_flow.pickups.health_spawned += 1;
    if ((sint32)idx >= 5)
    {
        flags = src->flags;
        if ((flags & 0x40000000) != 0)
            special = (flags & 0x3F000000) != 0;
    }
    src->state = special;
    src->tpl = special != 0 ? 13 : (uint16)pickup_models[idx];
    object = object_clone(src);
    object->tpl = pickup_models[idx];
    return object;
}

OBJECT *pickup_spawn_from_src(uint32 mask, OBJECT *src)
{
    OBJECT *object;
    FUNCTION_MARKER(0x8003D080, "SLUS_005.10");
    object = pickup_clone_from_src(mask, src);
    if (object != 0)
    {
        src->flags |= 0x8000;
        object_activate(object);
    }
    return object;
}

static OBJECT *pickup_spawn_random_from_src(uint32 mask, OBJECT *src)
{
    OBJECT *node = src, *object;
    uint32 count = 0;
    uint32 idx;
    FUNCTION_MARKER(0x8003D0D0, "SLUS_005.10");
    while (node != 0)
    {
        node = node->next;
        ++count;
    }
    idx = (sint32)(random_next() * count) >> 15;
    node = src;
    while (idx-- != 0)
    {
        node = node->next;
    }
    object = pickup_clone_from_src(mask, node);
    if (object != 0)
    {
        src->flags |= 0x8000;
        object_activate(object);
    }
    return object;
}

static sint32 pickup_falling_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *object = base;
    uint32 vel;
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
    base->matrix.t[0] += object->debris.vel.x;
    base->matrix.t[1] += object->debris.vel.y;
    base->matrix.t[2] += object->debris.vel.z;
    object->debris.vel.y += 90;
    height = terrain_height_at(base->matrix.t[0], base->matrix.t[2]);
    if (height >= base->matrix.t[1])
        return 0;
    vel = object->debris.vel.y;
    remaining = object->debris.bounces;
    base->matrix.t[1] = height;
    vel = 0 - vel;
    vel = (sint32)vel / 2;
    remaining = remaining - 1 & 0xFF;
    object->debris.bounces = remaining;
    object->debris.vel.y = vel;
    if (remaining == 0)
    {
        object_schedule(base, 600);
        base->handler = &main_pu_weapon_upgrade_handler;
        base->pos.x = base->matrix.t[0];
        base->pos.y = base->matrix.t[1];
        base->pos.z = base->matrix.t[2];
    }
    return 0;
}

static const OBJECT_HANDLER pickup_falling_handler = {pickup_falling_callback};

OBJECT *pickup_spawn_falling(uint32 mask, const sint32 *pos, const sint32 *vel)
{
    uint32 idx;
    sint32 y;
    sint32 z;
    DEBRIS_MOTION *debris;
    OBJECT *object;
    FUNCTION_MARKER(0x8003CEE0, "SLUS_005.10");
    idx = pickup_choose_variant(mask);
    object = object_create_hierarchy(level_objects.pickup_res, ((uint16)pickup_models[idx]), &debris_type, 0);
    debris = &object->debris;
    debris->active = 1;
    object->handler = &pickup_falling_handler;
    object->pos.x = pos[0];
    object->pos.y = pos[1];
    object->pos.z = pos[2];
    y = vel[1];
    z = vel[2];
    debris->vel.x = vel[0];
    debris->vel.y = y;
    debris->vel.z = z;
    debris->bounces = 2;
    object_activate(object);
    return object;
}

intptr pickup_handle_destroyed_object(OBJECT *object)
{
    OBJECT_NODE *node;
    OBJECT *src;
    uint32 flags, kind, random, product;
    sint32 identifier;
    VECTOR3 vel;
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
            src->flags = flags & ~2 | 0x200;
            return (intptr)pickup_spawn_from_src(0x7F780000, node->object);
        }
        if ((flags & 0x200) != 0)
            return flags & 0x200;
        object_free_node(node);
        object->id = 0;
    }
    src = object_list_get_id_first(&object_active, identifier);
    if (src != 0 && src->kind == 3)
        object_remove_registered(src);
    if (object->counter < 121)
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
    vel.x = ((sint32)product >> 15) - 1525;
    vel.y = -4577;
    random = random_next();
    product = random << 1;
    product = (product + random) << 6;
    product = (product - random) << 2;
    product = (product - random) << 2;
    product -= random;
    vel.z = ((sint32)product >> 15) - 1525;
    return (intptr)pickup_spawn_falling(0x7F780000, object->pos.v, vel.v);
}

enum PICKUP_KIND
{
    PICKUP_HEALTH = 0,
    PICKUP_WEAPON_1 = 2,
    PICKUP_WEAPON_2 = 4,
    PICKUP_WEAPON_3 = 6,
    PICKUP_WEAPON_5 = 8,
    PICKUP_WEAPON_4 = 9,
    PICKUP_TIMER_2 = 10,
    PICKUP_TIMER_0 = 11,
    PICKUP_TIMER_1 = 12,
    PICKUP_SPECIAL = 14,
};

static sint32 pickup_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    VEHICLE *vehicle;
    RESOURCE *asset;
    uint32 kind, key = 0;
    const OBJECT_HANDLER *callback = NULL;
    WEAPON *weapon;
    const OBJECT_TEMPLATE *desc;
    OBJECT *other, *part, *respawn;
    uint32 voice, sample, i, flags;
    sint32 respawn_id;
    sint32 tpl = -1, cur, capacity, grant, remaining;
    FUNCTION_MARKER(0x8003C61C, "SLUS_005.10");
    if (mode == 0)
    {
        object->rot.y += 68;
        if (event != NULL && event->val.scalar != 0)
            object_update_matrix(object);
        return 0;
    }
    if (mode == 1)
    {
        flags = object->flags;
        capacity = object->lod_distance;
        level_objects.pickup_res = object->res;
        object->kind = 3;
        object->flags = (flags | 0x380) & ~8;
        if (capacity == 0)
            object->lod_distance = 2048000;
        if (object->tpl == 13)
            object->tpl = pickup_models[pickup_choose_variant(object->flags)];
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
            object->flags &= ~0x8000;
        return -1;
    }
    if (mode != 3)
        return 0;
    other = event->contact->object;
    kind = other->kind;
    if (kind != 2)
        return kind == 7;
    vehicle = (VEHICLE *)other;
    asset = res_library[15];
    kind = object->state != 0 && vehicle->rigid.object.id > 0 ? 14 : object->tpl;
    if (kind >= 15)
        return 0;
    switch (kind)
    {
        case PICKUP_HEALTH:
            if (vehicle->variant == 12)
            {
                cur = vehicle->rigid.object.counter;
                capacity = vehicle->rigid.object.attrib;
                cur += 375;
                vehicle->rigid.object.counter = cur < capacity ? cur : capacity;
            }
            else
            {
                remaining = 500;
                for (i = 0; i < 2; ++i)
                {
                    part = vehicle->nodes[VEHICLE_NODE_BODY_0 + i];
                    if (part == NULL)
                        continue;
                    capacity = vehicle->rigid.object.counter;
                    cur = part->counter;
                    capacity -= cur;
                    grant = capacity < remaining ? capacity : remaining;
                    part->counter = cur + grant;
                    remaining -= grant;
                }
                part = vehicle->nodes[VEHICLE_NODE_BODY_2];
                if (part != NULL)
                {
                    cur = part->counter + remaining;
                    capacity = vehicle->rigid.object.counter;
                    part->counter = cur < capacity ? cur : capacity;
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
            tpl = 17;
            key = 0x8012;
            goto equip;
        case PICKUP_WEAPON_1:
            callback = &weapon_type_1_handler;
            tpl = 0;
            key = 0x8011;
            goto equip;
        case PICKUP_WEAPON_3:
            callback = &weapon_type_3_handler;
            tpl = 7;
            key = 0x8013;
            goto equip;
        case PICKUP_WEAPON_4:
            callback = &weapon_type_4_handler;
            tpl = 10;
            key = 0x8014;
            goto equip;
        case PICKUP_WEAPON_5:
            callback = &weapon_type_5_handler;
            tpl = 13;
            key = 0x8015;
            goto equip;
        case PICKUP_SPECIAL:
            desc = object_find_template(&vehicle->rigid.object, 0x801F);
            key = 0x801F;
            kind = vehicle->variant;
            asset = vehicle->rigid.object.res;
            callback = weapon_special_handler(kind);
            tpl = desc != 0 && callback != 0 ? (sint16)desc->child : -1;
            goto equip;
        default:
            return 0;
    }
    voice = audio_find_voice();
    audio_play_at_point(voice, audio_playback.main_bank, sample, object->matrix.t);
    if (vehicle->rigid.object.id == -1)
        effect_flash_at(vehicle->rigid.object.matrix.t, 0x08404040);
    respawn_id = object->id;
    object_remove_registered(object);
    respawn = object_list_get_id_first(&object_srcs, respawn_id);
    if (respawn != 0)
    {
        object_schedule(respawn, 600);
        game_flow.pickups.supplies -= 1;
    }
    return -2;
equip:
    if (tpl >= 0)
    {
        desc = object_find_template(&vehicle->rigid.object, key);
        if (desc == NULL)
            return 0;
        voice = audio_find_voice();
        audio_play_at_point(voice, audio_playback.main_bank, 37, object->matrix.t);
        if (vehicle->rigid.object.id == -1)
            effect_flash_at(vehicle->rigid.object.matrix.t, 0x08404040);
        weapon = (WEAPON *)object_create_hierarchy(asset, tpl, &weapon_type, 8);
        weapon->object.flags = 0x10000;
        weapon->object.handler = callback;
        if (callback != 0)
            object_event(callback, &weapon->object, 1, NULL);
        weapon->object.attrib = weapon->object.counter;
        if ((uint32)object->counter != 0)
            weapon->object.counter = object->counter;
        weapon->mount = desc;
        weapon->object.rot = desc->rot;
        weapon->object.pos.x = object->pos.x - vehicle->rigid.object.pos.x;
        weapon->object.pos.y = object->pos.y - vehicle->rigid.object.pos.y;
        weapon->object.pos.z = object->pos.z - vehicle->rigid.object.pos.z;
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
        game_flow.pickups.weapons -= 1;
    }
    return -2;
}

const OBJECT_FACTORY main_pu_weapon_upgrade_factory = {&object_base_type, NULL};
const OBJECT_HANDLER main_pu_weapon_upgrade_handler = {pickup_callback};

uint32 pickup_fill_weapons(uint32 mask)
{
    uint32 result, random, count, limit;
    OBJECT *src;
    FUNCTION_MARKER(0x800239C0, "SLUS_005.10");
    result = game_flow.pickups.weapons < (uint32)(sint16)game_flow.level_parameters.weapon_limit;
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
    result = game_flow.pickups.supplies < (uint32)(sint16)game_flow.level_parameters.supply_limit;
    while (result != 0)
    {
        mask = 0x780000;
        if ((sint8)match_state.mode == 3)
        {
            if (game_flow.pickups.health_spawned >= (uint32)(sint16)game_flow.level_parameters.health_limit)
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
