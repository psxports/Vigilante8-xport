#include <string.h>

#include "game.h"
#include "weapon.h"

static const uint32 emitter_colors[3] = {0x8000080, 0x8008000, 0x8800000};
static const uint16 emitter_kinds[3] = {48, 46, 47};

static sint32 emitter_shell_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x80038CF8, "SLUS_005.10");
    if (mode != 5)
        return 0;
    object->anim = (RESOURCE_DATA){0};
    return -1;
}

const OBJECT_HANDLER emitter_shell_handler = {emitter_shell_callback};

static sint32 emitter_particle_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object;
    OBJECT *target;
    VEHICLE *vehicle;
    const SOUND_BANK *table;
    sint32 height;
    uint32 voice;
    uint32 flags;
    const MATRIX *matrix;
    uint32 words[3], idx;
    VECTOR3 relative;
    sint32 player;
    SVECTOR3 n;
    FUNCTION_MARKER(0x80038A0C, "SLUS_005.10");
    if (mode == 0)
    {
        object->matrix.t[0] += projectile->vel.x;
        object->matrix.t[1] += projectile->vel.y;
        object->matrix.t[2] += projectile->vel.z;
        height = terrain_height_at(object->matrix.t[0], object->matrix.t[2]);
        if (height >= object->matrix.t[1])
            return 0;
    }
    else if (mode == 3)
    {
        target = event->contact->object;
        if (target->kind == 2)
        {
            player = target->id;
            vehicle = (VEHICLE *)target;
            vehicle->rigid.vel.y = 0xFFFD0580;
            vehicle->rigid.angular_vel.z = 50000;
            if (player < 0)
                input_rumble_set_decay(~player, 255, 2, 128);
        }
    }
    else if (mode == 2)
    {
        object_remove_registered(object);
        return -1;
    }
    else if (mode == 5)
    {
        matrix = object_world_matrix(object);
        flags = object->flags;
        object->anim = (RESOURCE_DATA){0};
        object->flags = flags | 0x80;
        words[0] = matrix->t[0];
        words[1] = matrix->t[1];
        words[2] = matrix->t[2];
        object->matrix.t[0] = words[0];
        object->matrix.t[1] = words[1];
        object->matrix.t[2] = words[2];
        target = projectile->target.object;
        if (target != 0)
        {
            relative.x = target->pos.x - matrix->t[0];
            relative.y = target->pos.y - matrix->t[1];
            relative.z = target->pos.z - matrix->t[2];
            vector_normalize_components(&relative, &n);
            projectile->vel.x = (n.x * 22888) >> 12;
            projectile->vel.y = (n.y * 22888) >> 12;
            projectile->vel.z = (n.z * 22888) >> 12;
        }
        else
        {
            matrix_rotate_long(matrix, object->pos.v, projectile->vel.v);
            projectile->vel.x = (projectile->vel.x * 512) >> 12;
            projectile->vel.y = (projectile->vel.y * 512) >> 12;
            projectile->vel.z = (projectile->vel.z * 512) >> 12;
        }
        object_detach(object);
        object_register(object);
        voice = audio_find_voice();
        table = object->res->sound_bank;
        audio_play_at_point(voice, table, 0, matrix->t);
        idx = object->state;
        XASSERT(idx < 3);
        effect_flash_at(matrix->t, emitter_colors[idx]);
        return -1;
    }
    else
    {
        return 0;
    }
    voice = audio_find_voice();
    table = audio_playback.main_bank;
    audio_play_at_point(voice, table, 56, object->matrix.t);
    effect_spawn_at(object->matrix.t, 22);
    object_remove_registered(object);
    return -1;
}

const OBJECT_HANDLER emitter_particle_handler = {emitter_particle_callback};

static sint32 emitter_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object, *particle;
    RESOURCE *asset;
    OBJECT *created, *parent;
    uint32 timer;
    uint32 choice;
    uint32 trig_phase0, trig_phase1;
    FUNCTION_MARKER(0x80038D18, "SLUS_005.10");
    if (mode != 0)
        return 0;
    object->pos.y += projectile->vel.y;
    object->rot.x += 91;
    object->rot.y += 68;
    if (event != NULL && event->val.scalar != 0)
        object_update_matrix(object);
    if (projectile->vel.y < 0)
        projectile->vel.y += 56;
    else
        projectile->vel.y = 0;
    timer = projectile->timer[0] + 1;
    projectile->timer[0] = timer;
    if ((timer & 15) == 0)
    {
        choice = (random_next() * 3) >> 15;
        asset = object->res;
        XASSERT(choice < 3);
        created = object_create_hierarchy(asset, emitter_kinds[choice], &projectile_type, 8);
        particle = (PROJECTILE *)created;
        created->kind = 7;
        created->tpl = 48;
        created->state = choice;
        created->id = object->id;
        trig_phase0 = random_next() & 0xFFF;
        trig_phase1 = random_next() & 0xFFF;
        created->pos.x = (sint32)(((sint16)rcos(trig_phase1)) * ((sint16)rsin(trig_phase0)) / 4096 * object->extent) / 4096;
        created->pos.y = (sint32)(((sint16)rsin(trig_phase1)) * object->extent) / 4096;
        /* the original overwrites x again and leaves z untouched */
        created->pos.x = (sint32)(((sint16)rcos(trig_phase1)) * ((sint16)rcos(trig_phase0)) / 4096 * object->extent) / 4096;
        created->flags = 0x01800410;
        created->handler = &emitter_particle_handler;
        created->counter = object->counter;
        object_ref_set(&particle->target, created, projectile->target.object);
        object_ref_set(&particle->owned.owner, created, projectile->owned.owner.object);
#if USE_NET
        object_inherit_credit(created, object);
#endif
        object_update_matrix(created);
        object_append_child(object, created);
        object_schedule(created, 120);
    }
    if (projectile->timer[0] != 240)
        return 0;
    parent = object_parent(object);
    if (!parent->counter)
    {
        vehicle_remove_equipped_weapon(parent);
    }
    else
    {
        parent->flags &= 0xFFF7FFFF;
    }
    object_advance_damage_stage(object);
    object_free_active_tree(object_detach(object));
    game_flow.special_effect_count -= 1;
    return -1;
}

const OBJECT_HANDLER emitter_handler = {emitter_callback};

static sint32 weapon_emitter_callback(OBJECT *weapon, uint32 mode, const OBJECT_EVENT *event)
{
    VEHICLE *owner;
    PROJECTILE *projectile;
    OBJECT *created, *effect, *node, *tracked, *child;
    const OBJECT_TEMPLATE *desc;
    VECTOR3 src_pos, dst_pos;
    uint32 flags;
    uint32 voice;
    const RESOURCE *res;
    const SOUND_BANK *bank;
    uint32 ammo;
    sint32 distance;
    FUNCTION_MARKER(0x80038FC0, "SLUS_005.10");
    switch (mode)
    {
        case 0:
            weapon_update_mount(weapon, event == NULL || (event->val_kind == OBJECT_EVENT_OBJECT ? event->val.object == NULL : event->val.scalar <= 0x80000000));
            return 0;
        case 13:
            return 6;
        case 11:
            owner = (VEHICLE *)event->val.object;
            desc = object_find_template(weapon, 0x8000);
            created = object_create_hierarchy(weapon->res, 49, &projectile_type, 8);
            projectile = (PROJECTILE *)created;
            effect = object_create_hierarchy(res_library[14], 2, &object_base_type, 8);
            created->id = owner->rigid.object.id;
            created->pos = desc->pos;
            node = created->child;
            created->flags = 0x80;
            created->handler = &emitter_handler;
            created->counter = 50;
            projectile->vel.y -= 2048;
            tracked = owner->target.object;
            object_ref_set(&projectile->owned.owner, created, &owner->rigid.object);
#if USE_NET
            object_inherit_credit(created, &owner->rigid.object);
#endif
            object_ref_set(&projectile->target, created, tracked);
            while (node != 0)
            {
                flags = node->flags;
                node->handler = &emitter_shell_handler;
                if ((flags & 0x10) != 0)
                    node->flags = flags | 0x400;
                node = node->next;
            }
            object_update_extent(created);
            object_enable_updates(created);
            object_append_child(weapon, created);
            effect->handler = &object_anim_release_handler;
            effect->flags |= 0x10;
            object_attach_template(weapon, desc, effect);
            object_restart_anim(weapon->child);
            if ((owner->rigid.object.flags & 4) == 0)
                object_enable_anim(weapon);
            voice = audio_find_voice();
            res = weapon->res;
            bank = res->sound_bank;
            audio_vehicle_effect(owner, voice, bank, 1);
            ammo = weapon->counter;
            flags = weapon->flags;
            game_flow.special_effect_count += 1;
            weapon->counter = ammo - 1;
            weapon->flags = flags | 0x80000;
            return 360;
        case 12:
            owner = (VEHICLE *)event->val.object;
            if (game_flow.special_effect_count != 0)
                return 0;
            tracked = owner->target.object;
            XASSERT(tracked != NULL);
            src_pos = owner->rigid.object.pos;
            dst_pos = tracked->pos;
            distance = vector_distance(&src_pos, &dst_pos);
            return distance <= 0x12BFFF && distance > 0x32000;
        case 5:
            child = weapon->child;
            child->anim = (RESOURCE_DATA){0};
            object_disable_anim(weapon);
            return -1;
        case 14:
            return 0x801F;
        case 1:
            child = weapon->child;
            child->handler = &object_forward_parent_handler;
            weapon->counter = 3;
            weapon->state = 6;
            weapon->flags |= 0x4000;
            return 0;
        default:
            return 0;
    }
}

const OBJECT_HANDLER weapon_special_8_handler = {weapon_emitter_callback};
