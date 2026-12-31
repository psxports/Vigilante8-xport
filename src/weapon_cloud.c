#include <string.h>

#include "game.h"
#include "weapon.h"

const OBJECT_TYPE cloud_strike_type = {sizeof(CLOUD_STRIKE), NULL};
const OBJECT_TYPE cloud_impact_type = {sizeof(OWNED_PROJECTILE), NULL};

static sint32 cloud_strike_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    CLOUD_STRIKE *strike = (CLOUD_STRIKE *)object;
    OBJECT *child;
    sint32 height;
    uint32 timer;
    FUNCTION_MARKER(0x8003828C, "SLUS_005.10");
    if (mode == 0)
    {
        height = object->matrix.t[1];
        child = strike->impact.object;
        height += 51200;
        object->matrix.t[1] = height;
        if (child != NULL)
            child->matrix.t[1] = height;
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
        return -1;
    }
    return 0;
}

const OBJECT_HANDLER cloud_strike_handler = {cloud_strike_callback};

static sint32 cloud_impact_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *effect, *target, *weapon;
    VEHICLE *vehicle;
    uint32 i, voice;
    const SOUND_BANK *table;
    sint32 timer;
    FUNCTION_MARKER(0x80038324, "SLUS_005.10");
    if (mode != 3)
        return 0;
    effect = object_create_hierarchy(res_library[14], 20, &object_base_type, 8);
    effect->kind = 4;
    effect->flags = 0xB4;
    effect->pos.x = object->matrix.t[0];
    effect->pos.y = object->matrix.t[1];
    effect->pos.z = object->matrix.t[2];
    effect->handler = &effect_burst_sparks_handler;
    object_activate(effect);
    object->flags |= 0x20;
    voice = audio_find_voice();
    table = audio_playback.main_bank;
    audio_start_voice_at_point(voice, table, 65, effect->pos.v);
    target = event->contact->object;
    if (target->kind != 2)
        return 0;
    effect_flash_at(effect->pos.v, 0x08C0C000);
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
    if ((random_next() & 1) != 0)
        vehicle_stun(vehicle);
    return 0;
}

const OBJECT_HANDLER cloud_impact_handler = {cloud_impact_callback};

static sint32 cloud_projectile_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object;
    CLOUD_STRIKE *strike;
    OWNED_PROJECTILE *owned;
    OBJECT *effect, *child, *target, *parent, *ancestor;
    uint32 coord;
    uint32 words[3], voice;
    const SOUND_BANK *table;
    const MATRIX *matrix;
    FUNCTION_MARKER(0x8003846C, "SLUS_005.10");
    if (mode == 0)
    {
        object->matrix.t[0] += projectile->vel.x;
        object->matrix.t[1] += projectile->vel.y;
        object->matrix.t[2] += projectile->vel.z;
        projectile->timer[0] += 1;
        if (projectile->timer[0] == 30 || projectile->timer[0] == 60 || projectile->timer[0] == 90)
        {
            target = projectile->target.object;
            if (target == NULL)
            {
                if (projectile->timer[0] != 30)
                {
                    random_next();
                    random_next();
                }
                return 0;
            }
            effect = object_create_hierarchy(object->res, 61, &cloud_strike_type, 8);
            strike = (CLOUD_STRIKE *)effect;
            owned = (OWNED_PROJECTILE *)object_allocate(&cloud_impact_type);
            child = effect->child;
            effect->flags = 0xB4;
            effect->handler = &cloud_strike_handler;
            child->handler = &object_forward_parent_handler;
            coord = projectile->target.object->pos.x;
            if (projectile->timer[0] != 30)
            {
                coord += (random_next() - 0x4000) << 3;
            }
            effect->pos.x = coord;
            coord = projectile->target.object->pos.z;
            if (projectile->timer[0] != 30)
            {
                coord += (random_next() - 0x4000) << 3;
            }
            effect->pos.z = coord;
            coord = projectile->target.object->pos.y;
            object_ref_set(&strike->impact, effect, &owned->object);
            effect->pos.y = coord + 0xFFF38000;
            owned->object.kind = 7;
            owned->object.flags = 0x01800000;
            owned->object.handler = &cloud_impact_handler;
            owned->object.counter = object->counter;
            words[0] = effect->pos.x;
            words[1] = effect->pos.y;
            words[2] = effect->pos.z;
            owned->object.pos.x = words[0];
            owned->object.pos.y = words[1];
            owned->object.pos.z = words[2];
            object_ref_set(&owned->owner, &owned->object, projectile->owned.owner.object);
#if USE_NET
            object_inherit_credit(&owned->object, object);
#endif
            owned->object.shape = effect->shape;
            voice = audio_find_voice();
            table = audio_playback.main_bank;
            audio_start_voice_at_point(voice, table, 55, effect->pos.v);
            object_activate(effect);
            object_activate(&owned->object);
            return 0;
        }
        if (projectile->timer[0] == 121)
        {
            object_remove_registered(object);
            game_flow.special_effect_count -= 1;
            return -1;
        }
        return 0;
    }
    if (mode == 5)
    {
        parent = object_parent(object);
        ancestor = object_parent(parent);
        child = object->next;
        child->anim = (RESOURCE_DATA){0};
        object->flags = 0x90;
        matrix = object_world_matrix(object);
        memcpy(&object->matrix, matrix, sizeof(object->matrix));
        projectile->vel.x = -6103 * object->matrix.m[0][1] / 4096;
        projectile->vel.y = -6103 * object->matrix.m[1][1] / 4096;
        projectile->vel.z = -6103 * object->matrix.m[2][1] / 4096;
        object_detach(object);
        object_register(object);
        if (ancestor->counter == 0)
            vehicle_remove_equipped_weapon(ancestor);
        return -1;
    }
    return 0;
}

const OBJECT_HANDLER cloud_projectile_handler = {cloud_projectile_callback};

static sint32 weapon_cloud_callback(OBJECT *weapon, uint32 mode, const OBJECT_EVENT *event)
{
    VEHICLE *owner;
    PROJECTILE *projectile;
    OBJECT *created, *nested, *tracked;
    VECTOR3 src_pos, dst_pos;
    uint32 voice;
    const RESOURCE *res;
    const SOUND_BANK *bank;
    uint32 count;
    sint32 owner_kind, distance;
    FUNCTION_MARKER(0x8003880C, "SLUS_005.10");
    switch (mode)
    {
        case 0:
            weapon_update_mount(weapon, event == NULL || (event->val_kind == OBJECT_EVENT_OBJECT ? event->val.object == NULL : event->val.scalar <= 0x80000000));
            return 0;
        case 13:
            return 6;
        case 11:
            owner = (VEHICLE *)event->val.object;
            created = object_create_hierarchy(weapon->res, 63, &projectile_type, 8);
            projectile = (PROJECTILE *)created;
            object_restart_anim(weapon->child->child);
            created->flags = 16;
            created->handler = &cloud_projectile_handler;
            created->pos.x = 0;
            created->pos.y = 0;
            created->pos.z = 0;
            created->counter = 300;
            tracked = owner->target.object;
            if (tracked == 0)
                tracked = &owner->rigid.object;
            object_ref_set(&projectile->target, created, tracked);
            projectile->timer[0] = 0;
            object_ref_set(&projectile->owned.owner, created, &owner->rigid.object);
#if USE_NET
            object_inherit_credit(created, &owner->rigid.object);
#endif
            object_prepend_child(weapon->child, created);
            voice = audio_find_voice();
            res = weapon->res;
            bank = res->sound_bank;
            audio_start_voice_at_point(voice, bank, 0, owner->rigid.object.matrix.t);
            voice = audio_find_voice();
            res = weapon->res;
            bank = res->sound_bank;
            audio_vehicle_effect(owner, voice, bank, 1);
            count = game_flow.special_effect_count;
            weapon->counter -= 1;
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
            weapon->counter = 3;
            weapon->state = 6;
            weapon->flags |= 0x4000;
            object_animate_tree(weapon, weapon->anim_tick);
            nested = weapon->child->child;
            nested->anim = (RESOURCE_DATA){0};
            return 0;
        default:
            return 0;
    }
}

const OBJECT_HANDLER weapon_special_1_handler = {weapon_cloud_callback};
