#include <string.h>

#include "game.h"
#include "weapon.h"

static sint32 delayed_trail_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object;
    FUNCTION_MARKER(0x80039274, "SLUS_005.10");
    if (mode == 0)
    {
        object->pos.x += projectile->vel.x;
        object->pos.y += projectile->vel.y;
        object->pos.z += projectile->vel.z;
        projectile->vel.x = (projectile->vel.x * 3968) >> 12;
        projectile->vel.y = (projectile->vel.y * 3968) >> 12;
        projectile->vel.z = (projectile->vel.z * 3968) >> 12;
        object->rot.z += projectile->timer[1];
        object_update_matrix(object);
    }
    else if (mode == 5)
    {
        object_remove_registered(object);
        return -1;
    }
    return 0;
}

const OBJECT_HANDLER delayed_trail_handler = {delayed_trail_callback};

static sint32 delayed_projectile_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object, *copy;
    OBJECT *parent, *weapon, *child, *target;
    VEHICLE *owner;
    uint32 timer, words[3], i;
    const MATRIX *matrix;
    uint32 vel;
    sint32 horizontal_x;
    sint32 horizontal_z;
    sint32 pitch;
    sint32 correction;
    VECTOR3 relative;
    sint32 maximum;
    MATRIX *n_matrix;
    FUNCTION_MARKER(0x8003959C, "SLUS_005.10");
    if (mode == 9)
    {
        if (projectile->target.object == (event != NULL ? event->val.object : NULL))
        {
            object_ref_set(&projectile->target, object, projectile->owned.owner.object);
        }
        return 0;
    }
    if (mode != 0)
        return 0;
    timer = projectile->timer[1];
    if (projectile->timer[1] != 0)
    {
        timer -= 1;
        projectile->timer[1] = timer;
        if ((timer & 0xFFFF) != 0)
            return 0;
        parent = object_parent(object);
        weapon = object_parent(parent);
        owner = (VEHICLE *)object_parent(weapon);
        child = object_create_hierarchy(object->res, 58, &object_base_type, 8);
        matrix = object_world_matrix(object);
        memcpy(&object->matrix, matrix, sizeof(object->matrix));
        words[0] = object->matrix.t[0];
        words[1] = object->matrix.t[1];
        words[2] = object->matrix.t[2];
        object->pos.x = words[0];
        object->pos.y = words[1];
        object->pos.z = words[2];
        object->id = owner->rigid.object.id;
        projectile->vel.x = owner->rigid.vel.x / 128;
        projectile->vel.y = owner->rigid.vel.y / 128;
        projectile->vel.z = owner->rigid.vel.z / 128;
        object_ref_set(&projectile->target, object, owner->target.object);
        object_detach(object);
        matrix_set_identity(&child->matrix);
        object_prepend_child(object, child);
        object_enable_anim(object);
        object_list_add(&object_active, object);
        if (weapon->counter == 0)
            vehicle_remove_equipped_weapon(weapon);
        return 0;
    }
    object->pos.x += projectile->vel.x;
    object->pos.y += projectile->vel.y;
    object->pos.z += projectile->vel.z;
    words[0] = object->pos.x;
    words[1] = object->pos.y;
    words[2] = object->pos.z;
    object->matrix.t[0] = words[0];
    object->matrix.t[1] = words[1];
    object->matrix.t[2] = words[2];
    timer = projectile->timer[0] + 1;
    projectile->timer[0] = timer;
    if ((timer & 3) == 0)
    {
        child = object_create_hierarchy(res_library[14], 19, &projectile_type, 8);
        copy = (PROJECTILE *)child;
        child->kind = 4;
        child->flags = 0x4B4;
        words[0] = object->pos.x;
        words[1] = object->pos.y;
        words[2] = object->pos.z;
        child->pos.x = words[0];
        child->pos.y = words[1];
        child->pos.z = words[2];
        child->handler = &delayed_trail_handler;
        child->rot.z = projectile->timer[0] * 96;
        copy->vel.x = -object->matrix.m[0][2];
        copy->vel.y = -object->matrix.m[1][2];
        copy->vel.z = -object->matrix.m[2][2];
        object_activate(child);
    }
    if (projectile->timer[0] >= 9)
    {
        vel = projectile->vel.y + 56;
        projectile->vel.y = (sint32)vel < 0 ? vel : 0;
    }
    if (projectile->timer[0] < 30)
    {
        projectile->vel.x += 224 * object->matrix.m[0][2] / 4096;
        projectile->vel.y += 224 * object->matrix.m[1][2] / 4096;
        projectile->vel.z += 224 * object->matrix.m[2][2] / 4096;
        return 0;
    }
    target = projectile->target.object;
    if (target != NULL)
    {
        relative.x = target->pos.x + ((uint32)target->matrix.m[0][2] << 5) - object->matrix.t[0];
        relative.y = target->pos.y - (object->matrix.t[1] + 204800);
        relative.z = target->pos.z + ((uint32)target->matrix.m[2][2] << 5) - object->matrix.t[2];
        matrix_inverse_rotate_long(&object->matrix, relative.v, relative.v);
        pitch = relative.y < 0 ? 256 : -256;
        matrix_rotate_axes(&object->matrix, pitch, (relative.x > 0 ? 256 : -256), 0);
    }
    if ((game_clock.sim_tick - object->phase & 31) == 0)
    {
        n_matrix = &object->matrix;
        MatrixNormal(n_matrix, n_matrix);
    }
    correction = (11444 * object->matrix.m[0][2] / 4096 - projectile->vel.x) / 16;
    if (correction < -256)
        correction = -256;
    else if (correction > 256)
        correction = 256;
    projectile->vel.x += correction;
    correction = (11444 * object->matrix.m[1][2] / 4096 - projectile->vel.y) / 16;
    if (correction < -256)
        correction = -256;
    else if (correction > 256)
        correction = 256;
    projectile->vel.y += correction;
    correction = (11444 * object->matrix.m[2][2] / 4096 - projectile->vel.z) / 16;
    if (correction < -256)
        correction = -256;
    else if (correction > 256)
        correction = 256;
    projectile->vel.z += correction;
    if (projectile->timer[0] < 601)
    {
        if (projectile->timer[0] < 61 || target == NULL)
            return 0;
        horizontal_z = relative.z;
        horizontal_x = relative.x;
        if (horizontal_z < 0)
            horizontal_z = -horizontal_z;
        if (horizontal_x < 0)
            horizontal_x = -horizontal_x;
        maximum = horizontal_z;
        if (maximum < horizontal_x)
            maximum = horizontal_x;
        if (maximum > 0xFFFF)
            return 0;
    }
    for (i = 0; i < 5; ++i)
    {
        child = object_create_hierarchy(object->res, 57, &projectile_type, 0);
        copy = (PROJECTILE *)child;
        child->kind = 7;
        child->flags = 0x01800080;
        words[0] = object->pos.x;
        words[1] = object->pos.y;
        words[2] = object->pos.z;
        child->pos.x = words[0];
        child->pos.y = words[1];
        child->pos.z = words[2];
        child->handler = &projectile_fragment_handler;
        child->counter = object->counter;
        copy->vel.x = ((random_next() * 2441) >> 15) - 1220;
        copy->vel.y = ((random_next() * 3051) >> 15) + 3051;
        copy->vel.z = ((random_next() * 2441) >> 15) - 1220;
        object_ref_set(&copy->owned.owner, child, projectile->owned.owner.object);
#if USE_NET
        object_inherit_credit(child, object);
#endif
        object_activate(child);
    }
    effect_spawn_at(object->pos.v, 12);
    object_remove_registered(object);
    game_flow.special_effect_count -= 1;
    return -1;
}

const OBJECT_HANDLER delayed_projectile_handler = {delayed_projectile_callback};

static sint32 weapon_delayed_callback(OBJECT *weapon, uint32 mode, const OBJECT_EVENT *event)
{
    VEHICLE *owner;
    PROJECTILE *projectile;
    OBJECT *target, *child, *src, *created, *detached, *node, *incoming;
    const SOUND_BANK *table;
    VECTOR3 src_pos, dst_pos;
    uint32 phase, voice;
    uint32 ammo;
    sint32 distance, desired_kind;
    FUNCTION_MARKER(0x80039D14, "SLUS_005.10");
    switch (mode)
    {
        case 0:
            if (weapon_update_mount(weapon, event == NULL || (event->val_kind == OBJECT_EVENT_OBJECT ? event->val.object == NULL : event->val.scalar <= 0x80000000)) == 0)
                return 0;
            if (event != NULL && (event->val_kind == OBJECT_EVENT_OBJECT ? event->val.object != NULL : (sint32)event->val.scalar < 0))
                return 0;
            phase = weapon->phase;
            child = weapon->child;
            if (phase < 30)
            {
                child->rot.x -= 17;
            }
            else if (phase >= 61)
            {
                child->rot.x += 17;
            }
            if (event != NULL && event->val.scalar != 0)
                object_update_matrix(child);
            phase = weapon->phase + 1;
            weapon->phase = phase;
            if ((phase & 0xFF) == 91)
                object_disable_updates(weapon);
            return 0;
        case 13:
            return 6;
        case 11:
            owner = (VEHICLE *)event->val.object;
            if ((weapon->flags & 0x80) != 0)
            {
                voice = audio_find_voice();
                table = audio_playback.main_bank;
                audio_vehicle_effect(owner, voice, table, 21);
            }
            else
            {
                src = weapon->child->child;
                created = object_create_hierarchy(src->res, src->tpl, &projectile_type, 0);
                projectile = (PROJECTILE *)created;
                created->id = 3;
                memmove(&created->matrix, &src->matrix, sizeof(created->matrix));
                created->kind = 7;
                created->counter = 100;
                created->handler = &delayed_projectile_handler;
                object_ref_set(&projectile->owned.owner, created, &owner->rigid.object);
#if USE_NET
                object_inherit_credit(created, &owner->rigid.object);
#endif
                object_ref_set(&projectile->target, created, &owner->rigid.object);
                projectile->timer[1] = 30;
                object_enable_updates(created);
                if (weapon->counter < 4)
                {
                    object_destroy_tree(object_detach(src));
                }
                object_append_child(weapon->child, created);
                voice = audio_find_voice();
                table = audio_playback.main_bank;
                audio_start_voice_at_point(voice, table, 46, owner->rigid.object.matrix.t);
                voice = audio_find_voice();
                table = weapon->res->sound_bank;
                audio_vehicle_effect(owner, voice, table, 0);
                ammo = weapon->counter;
                game_flow.special_effect_count += 1;
                weapon->counter = ammo - 1;
                weapon->phase = 0;
                object_enable_updates(weapon);
            }
            return owner->rigid.object.id < 0 ? 300 : 360;
        case 12:
            owner = (VEHICLE *)event->val.object;
            if (game_flow.special_effect_count != 0)
                return 0;
            target = owner->target.object;
            XASSERT(target != NULL);
            src_pos = owner->rigid.object.pos;
            dst_pos = target->pos;
            distance = vector_distance(&src_pos, &dst_pos);
            return distance <= 0x3E7FFF && distance > 0x96000;
        case 15:
            incoming = event->val.object;
            desired_kind = weapon->child->child->id;
            if (desired_kind == 0)
                return 0;
            desired_kind -= 1;
            node = incoming->child->child;
            while (node->id != desired_kind)
            {
                node = node->next;
            }
            detached = object_detach(node);
            object_prepend_child(weapon->child, detached);
            return 0;
        case 14:
            return 0x801F;
        case 1:
            weapon->counter = 3;
            weapon->state = 6;
            weapon->flags |= 0x4000;
            return 0;
        default:
            return 0;
    }
}

const OBJECT_HANDLER weapon_special_6_handler = {weapon_delayed_callback};
