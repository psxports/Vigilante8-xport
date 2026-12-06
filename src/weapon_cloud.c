#include <string.h>

#include "game.h"
#include "weapon.h"

typedef struct CLOUD_STRIKE
{
    OBJECT object;
    OBJECT_REF impact;
    uint16 age;
} CLOUD_STRIKE;

static const OBJECT_TYPE cloud_strike_type = {sizeof(CLOUD_STRIKE), NULL};
static const OBJECT_TYPE cloud_impact_type = {sizeof(OWNED_PROJECTILE), NULL};

static uint32 cloud_strike_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    CLOUD_STRIKE *strike = (CLOUD_STRIKE *)object;
    OBJECT *child;
    uint32 height, timer;
    FUNCTION_MARKER(0x8003828C, "SLUS_005.10");
    if (mode == 0)
    {
        height = object->transform.t[1];
        child = strike->impact.object;
        height += 51200;
        object->transform.t[1] = height;
        if (child != NULL)
            child->transform.t[1] = height;
        timer = strike->age + 1;
        strike->age = timer;
        if ((timer & 65535) == 16)
            object_disable_updates(object);
    }
    else if (mode == 5)
    {
        child = strike->impact.object;
        if (child != NULL)
            object_remove_registered(child);
        object_remove_registered(object);
        return 0xFFFFFFFF;
    }
    return 0;
}

static const OBJECT_HANDLER cloud_strike_handler = {cloud_strike_callback};

static uint32 cloud_impact_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *effect, *target, *weapon;
    VEHICLE *vehicle;
    uint32 pos[3], i, flags, voice, random;
    const SOUND_BANK *table;
    sint32 timer;
    FUNCTION_MARKER(0x80038324, "SLUS_005.10");
    if (mode != 3)
        return 0;
    effect = object_create_hierarchy(resource_library[14u], 20, &object_base_type, 8);
    effect->kind = 4;
    effect->flags = 0xB4;
    for (i = 0; i < 3; ++i)
        pos[i] = object->transform.t[i];
    for (i = 0; i < 3; ++i)
        effect->pos.v[i] = pos[i];
    effect->handler = &effect_burst_sparks_handler;
    (void)object_activate(effect);
    flags = object->flags;
    object->flags = flags | 0x20;
    voice = audio_find_voice();
    table = audio_playback.main_bank;
    (void)audio_start_voice_at_point(voice, table, 65, effect->pos.v);
    target = event->contact->object;
    if (target->kind != 2)
        return 0;
    (void)effect_flash_at(effect->pos.v, 0x08C0C000);
    vehicle = (VEHICLE *)target;
    for (i = 0; i < 3; ++i)
    {
        weapon = vehicle->nodes[VEHICLE_NODE_WEAPON_0 + i];
        if (weapon != 0)
        {
            timer = weapon->id;
            if (timer < 180)
                timer = 180;
            weapon->id = timer;
        }
    }
    random = random_next();
    if ((random & 1) != 0)
        (void)vehicle_stun(vehicle);
    return 0;
}

static const OBJECT_HANDLER cloud_impact_handler = {cloud_impact_callback};

static uint32 cloud_projectile_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object;
    CLOUD_STRIKE *strike;
    OWNED_PROJECTILE *owned;
    OBJECT *effect, *impact, *child, *target, *parent, *ancestor;
    uint32 pos, velocity, z, timer, coord;
    uint32 random, words[3], i, voice;
    const SOUND_BANK *table;
    const MATRIX *matrix;
    sint32 tick, dir_x, dir_y, dir_z;
    FUNCTION_MARKER(0x8003846C, "SLUS_005.10");
    if (mode == 0)
    {
        pos = object->transform.t[0];
        velocity = projectile->velocity.v[0];
        object->transform.t[0] = pos + velocity;
        pos = object->transform.t[1];
        velocity = projectile->velocity.v[1];
        z = object->transform.t[2];
        object->transform.t[1] = pos + velocity;
        velocity = projectile->velocity.v[2];
        object->transform.t[2] = z + velocity;
        timer = projectile->timer[0] + 1;
        projectile->timer[0] = timer;
        tick = (sint16)timer;
        if (tick == 30 || tick == 60 || tick == 90)
        {
            target = projectile->target.object;
            if (target == NULL)
            {
                if (tick != 30)
                {
                    (void)random_next();
                    (void)random_next();
                }
                return 0;
            }
            effect = object_create_hierarchy(object->resource, 61, &cloud_strike_type, 8);
            strike = (CLOUD_STRIKE *)effect;
            impact = object_allocate(&cloud_impact_type);
            owned = (OWNED_PROJECTILE *)impact;
            child = effect->child;
            effect->flags = 0xB4;
            effect->handler = &cloud_strike_handler;
            child->handler = &object_forward_parent_handler;
            target = projectile->target.object;
            tick = (sint16)projectile->timer[0];
            coord = target->pos.x;
            if (tick != 30)
            {
                random = random_next();
                coord += (random - 0x4000) << 3;
            }
            effect->pos.x = coord;
            target = projectile->target.object;
            tick = (sint16)projectile->timer[0];
            coord = target->pos.z;
            if (tick != 30)
            {
                random = random_next();
                coord += (random - 0x4000) << 3;
            }
            effect->pos.z = coord;
            target = projectile->target.object;
            coord = target->pos.y;
            object_ref_set(&strike->impact, effect, impact);
            effect->pos.y = coord + 0xFFF38000;
            impact->kind = 7;
            impact->flags = 0x01800000;
            impact->handler = &cloud_impact_handler;
            timer = object->health;
            impact->health = timer;
            for (i = 0; i < 3; ++i)
                words[i] = effect->pos.v[i];
            for (i = 0; i < 3; ++i)
                impact->pos.v[i] = words[i];
            parent = projectile->owned.owner.object;
            object_ref_set(&owned->owner, impact, parent);
            impact->shape = effect->shape;
            voice = audio_find_voice();
            table = audio_playback.main_bank;
            (void)audio_start_voice_at_point(voice, table, 55, effect->pos.v);
            (void)object_activate(effect);
            (void)object_activate(impact);
            return 0;
        }
        if (tick == 121)
        {
            (void)object_remove_registered(object);
            timer = game_flow.special_effect_count;
            game_flow.special_effect_count = timer - 1;
            return 0xFFFFFFFF;
        }
        return 0;
    }
    if (mode == 5)
    {
        parent = object_parent(object);
        ancestor = object_parent(parent);
        child = object->next;
        child->animation = (RESOURCE_DATA){0};
        object->flags = 0x90;
        matrix = object_world_matrix(object);
        memcpy(&object->transform.sdk, matrix, sizeof(object->transform.sdk));
        dir_x = object->transform.m[0][1];
        dir_y = object->transform.m[1][1];
        projectile->velocity.v[0] = (-6103 * dir_x) / 4096;
        dir_z = object->transform.m[2][1];
        projectile->velocity.v[1] = (-6103 * dir_y) / 4096;
        projectile->velocity.v[2] = (-6103 * dir_z) / 4096;
        (void)object_detach(object);
        (void)object_register(object);
        if (ancestor->health == 0)
            (void)vehicle_remove_equipped_weapon(ancestor);
        return 0xFFFFFFFF;
    }
    return 0;
}

static const OBJECT_HANDLER cloud_projectile_handler = {cloud_projectile_callback};

static uint32 weapon_cloud_callback(OBJECT *weapon, uint32 mode, const OBJECT_EVENT *event)
{
    VEHICLE *owner;
    PROJECTILE *projectile;
    OBJECT *created, *child, *nested, *tracked;
    VECTOR3 src_pos, dst_pos;
    uint32 voice;
    const RESOURCE *resource;
    const SOUND_BANK *bank;
    uint32 ammo, count, flags, time;
    sint32 owner_kind, distance;
    static const uint8 dispatch[15] = {0, 1, 255, 255, 255, 255, 255, 255, 255, 255, 255, 11, 12, 13, 14};
    FUNCTION_MARKER(0x8003880C, "SLUS_005.10");
    if (mode >= 15)
        return 0;
    mode = dispatch[mode];
    switch (mode)
    {
        case 0:
            (void)weapon_update_mount(weapon, event == NULL || (event->val_kind == OBJECT_EVENT_OBJECT ? event->val.object == NULL : event->val.scalar <= 0x80000000u));
            return 0;
        case 13:
            return 6;
        case 11:
            owner = (VEHICLE *)event->val.object;
            created = object_create_hierarchy(weapon->resource, 63, &projectile_type, 8);
            projectile = (PROJECTILE *)created;
            child = weapon->child;
            nested = child->child;
            (void)object_restart_animation(nested);
            created->flags = 16;
            created->handler = &cloud_projectile_handler;
            created->pos.x = 0;
            created->pos.y = 0;
            created->pos.z = 0;
            created->health = 300;
            tracked = owner->target.object;
            if (tracked == 0)
                tracked = &owner->rigid.object;
            object_ref_set(&projectile->target, created, tracked);
            projectile->timer[0] = 0;
            object_ref_set(&projectile->owned.owner, created, &owner->rigid.object);
            child = weapon->child;
            (void)object_prepend_child(child, created);
            voice = audio_find_voice();
            resource = weapon->resource;
            bank = resource->sound_bank;
            (void)audio_start_voice_at_point(voice, bank, 0, owner->rigid.object.transform.t);
            voice = audio_find_voice();
            resource = weapon->resource;
            bank = resource->sound_bank;
            (void)audio_start_effect(voice, bank, 1);
            ammo = weapon->health;
            count = game_flow.special_effect_count;
            weapon->health = ammo - 1;
            owner_kind = owner->rigid.object.id;
            game_flow.special_effect_count = count + 1;
            return owner_kind < 0 ? 120 : 240;
        case 12:
            owner = (VEHICLE *)event->val.object;
            if (game_flow.special_effect_count != 0)
                return 0;
            tracked = owner->target.object;
            XASSERT(tracked != NULL);
            src_pos = owner->rigid.object.pos;
            dst_pos = tracked->pos;
            distance = vector_distance(&src_pos, &dst_pos);
            return distance > 0x64000 && distance <= 0x1F3FFF;
        case 14:
            return 0x801F;
        case 1:
            time = weapon->anim_tick;
            flags = weapon->flags;
            weapon->health = 3;
            weapon->state = 6;
            weapon->flags = flags | 0x4000;
            (void)object_animate_tree(weapon, time);
            child = weapon->child;
            nested = child->child;
            nested->animation = (RESOURCE_DATA){0};
            return 0;
        case 255:
            return 0;
        default:
            game_fatal("Invalid cloud weapon mode");
    }
}

const OBJECT_HANDLER weapon_special_1_handler = {weapon_cloud_callback};
