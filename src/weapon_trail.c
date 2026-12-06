#include <string.h>

#include "game.h"
#include "weapon.h"

static uint32 weapon_trail_7_callback(OBJECT *weapon, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 matrix_tz, target_x, target_y, target_z;
    OBJECT *target, *child, *effect, *created;
    VEHICLE *owner;
    PROJECTILE *projectile;
    RESOURCE *asset;
    SOUND_BANK *table;
    VECTOR3 src_pos, dst_pos;
    uint32 matrix_tx, matrix_ty, angle, flags, advance;
    const MATRIX *matrix;
    uint32 voice;
    sint32 val;
    uint32 ammunition;
    sint32 distance;
    VECTOR3 relative;
    sint32 yaw;
    sint32 pitch;
    static const uint8 dispatch[15] = {0, 1, 2, 255, 255, 255, 255, 255, 255, 255, 10, 11, 12, 13, 14};
    FUNCTION_MARKER(0x80035CF8, "SLUS_005.10");
    if (mode >= 15)
        return 0;
    mode = dispatch[mode];
    switch (mode)
    {
        case 0:
            advance = event == NULL || (event->val_kind == OBJECT_EVENT_OBJECT ? event->val.object == NULL : event->val.scalar <= 0x80000000u);
            if (weapon_update_mount(weapon, advance) == 0)
                return 0;
            owner = (VEHICLE *)event->val.object;
            if (owner->target.object == 0)
                return 0;
            child = weapon->child;
            matrix = object_world_matrix(weapon);
            target = owner->target.object;
            matrix_tx = matrix->t[0];
            target_x = target->pos.x;
            relative.v[0] = target_x - matrix_tx;
            target_y = target->pos.y;
            matrix_ty = matrix->t[1];
            relative.v[1] = target_y - matrix_ty;
            target_z = target->pos.z;
            matrix_tz = matrix->t[2];
            relative.v[2] = target_z - matrix_tz;
            matrix_inverse_rotate_long(matrix, relative.v, relative.v);
            angle = ratan2(relative.v[0], relative.v[2]);
            yaw = (sint32)(angle << 20) >> 20;
            angle = ratan2(relative.v[1], relative.v[2]);
            angle = -angle;
            pitch = (sint32)(angle << 20) >> 20;
            if (pitch < -128)
                pitch = -128;
            else if (pitch > 256)
                pitch = 256;
            child->rotation.y = yaw;
            child->rotation.x = pitch;
            (void)object_update_matrix(child);
            return 0;
        case 1:
            flags = weapon->flags;
            weapon->health = 12;
            weapon->state = 6;
            weapon->flags = flags | 0x4000;
            return 0;
        case 2:
            flags = weapon->flags;
            if ((flags & 0x20000) == 0)
            {
                weapon->flags = flags | 0x20000;
                voice = audio_find_voice();
                asset = weapon->resource;
                table = asset->sound_bank;
                (void)audio_start_effect(voice, table, 1);
            }
            if (weapon->health == 0)
                (void)vehicle_remove_equipped_weapon(weapon);
            return 0;
        case 10:
            voice = audio_find_voice();
            matrix = object_world_matrix(weapon);
            table = audio_playback.main_bank;
            (void)audio_play_at_point(voice, table, 43, matrix->t);
            flags = weapon->flags;
            weapon->flags = flags & 0xFFFDFFFF;
            return 0;
        case 11:
            owner = (VEHICLE *)event->val.object;
            asset = weapon->resource;
            effect = object_create_hierarchy(asset, 60, &object_base_type, 8);
            child = weapon->child;
            projectile = projectile_create(&owner->rigid.object, child, 58, effect);
            created = &projectile->owned.object;
            created->health = 50;
            created->handler = &projectile_trail_handler;
            projectile->timer[1] = 2;
            created->flags = 0x01800084;
            projectile->timer[0] = 8;
            val = (uint32)owner->rigid.velocity.v[0] << 5;
            projectile->velocity.v[0] = val >> 12;
            val = (uint32)owner->rigid.velocity.v[1] << 5;
            projectile->velocity.v[1] = val >> 12;
            val = (uint32)owner->rigid.velocity.v[2] << 5;
            projectile->velocity.v[2] = val >> 12;
            (void)object_register(created);
            effect->flags = 16;
            effect->handler = &object_animation_release_handler;
            if ((owner->rigid.object.flags & 4) == 0)
                (void)object_enable_animation(effect);
            voice = audio_find_voice();
            asset = weapon->resource;
            table = asset->sound_bank;
            (void)audio_play_at_point(voice, table, 0, created->transform.t);
            (void)object_schedule(weapon, 25);
            ammunition = weapon->health - 1;
            weapon->health = ammunition;
            return owner->rigid.object.id < 0 ? 30 : 180;
        case 12:
            owner = (VEHICLE *)event->val.object;
            if (game_flow.special_effect_count != 0)
                return 0;
            if (owner->rigid.angular_velocity.v[0] >= 4577)
                return 0;
            target = owner->target.object;
            src_pos = owner->rigid.object.pos;
            dst_pos = target->pos;
            distance = vector_distance(&src_pos, &dst_pos);
            return distance <= 0x12BFFF;
        case 13:
            return 6;
        case 14:
            return 0x801F;
        case 255:
            return 0;
        default:
            return 0;
    }
}

const OBJECT_HANDLER weapon_special_7_handler = {weapon_trail_7_callback};

static uint32 weapon_trail_12_callback(OBJECT *weapon, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 matrix_tz, target_x, target_y, target_z;
    OBJECT *target, *child, *effect, *created;
    VEHICLE *owner;
    PROJECTILE *projectile;
    RESOURCE *asset;
    SOUND_BANK *table;
    VECTOR3 src_pos, dst_pos;
    uint32 matrix_tx, matrix_ty, angle, flags, advance;
    const MATRIX *matrix;
    uint32 voice;
    sint32 val;
    uint32 ammunition;
    sint32 distance;
    VECTOR3 relative;
    sint32 yaw;
    sint32 pitch;
    static const uint8 dispatch[15] = {0, 1, 2, 255, 255, 255, 255, 255, 255, 255, 10, 11, 12, 13, 14};
    FUNCTION_MARKER(0x8003607C, "SLUS_005.10");
    if (mode >= 15)
        return 0;
    mode = dispatch[mode];
    switch (mode)
    {
        case 0:
            advance = event == NULL || (event->val_kind == OBJECT_EVENT_OBJECT ? event->val.object == NULL : event->val.scalar <= 0x80000000u);
            if (weapon_update_mount(weapon, advance) == 0)
                return 0;
            owner = (VEHICLE *)event->val.object;
            if (owner->target.object == 0)
                return 0;
            child = weapon->child;
            matrix = object_world_matrix(weapon);
            target = owner->target.object;
            matrix_tx = matrix->t[0];
            target_x = target->pos.x;
            relative.v[0] = target_x - matrix_tx;
            target_y = target->pos.y;
            matrix_ty = matrix->t[1];
            relative.v[1] = target_y - matrix_ty;
            target_z = target->pos.z;
            matrix_tz = matrix->t[2];
            relative.v[2] = target_z - matrix_tz;
            matrix_inverse_rotate_long(matrix, relative.v, relative.v);
            angle = ratan2(relative.v[0], relative.v[2]);
            yaw = (sint32)(angle << 20) >> 20;
            child->rotation.y = yaw;
            angle = ratan2(relative.v[1], relative.v[2]);
            angle = -angle;
            pitch = (sint32)(angle << 20) >> 20;
            child->rotation.x = pitch;
            (void)object_update_matrix(child);
            return 0;
        case 1:
            flags = weapon->flags;
            weapon->health = 12;
            weapon->state = 6;
            weapon->flags = flags | 0x4000;
            return 0;
        case 2:
            flags = weapon->flags;
            if ((flags & 0x20000) == 0)
            {
                weapon->flags = flags | 0x20000;
                voice = audio_find_voice();
                asset = weapon->resource;
                table = asset->sound_bank;
                (void)audio_start_effect(voice, table, 0);
            }
            if (weapon->health == 0)
                (void)vehicle_remove_equipped_weapon(weapon);
            return 0;
        case 10:
            flags = weapon->flags;
            weapon->flags = flags & 0xFFFDFFFF;
            voice = audio_find_voice();
            matrix = object_world_matrix(weapon);
            table = audio_playback.main_bank;
            (void)audio_play_at_point(voice, table, 43, matrix->t);
            return 0;
        case 11:
            owner = (VEHICLE *)event->val.object;
            asset = weapon->resource;
            effect = object_create_hierarchy(asset, 42, &object_base_type, 8);
            child = weapon->child;
            projectile = projectile_create(&owner->rigid.object, child, 40, effect);
            created = &projectile->owned.object;
            created->health = 100;
            created->handler = &projectile_trail_handler;
            projectile->timer[1] = 2;
            created->flags = 0x01800084;
            projectile->timer[0] = 8;
            val = (uint32)owner->rigid.velocity.v[0] << 5;
            projectile->velocity.v[0] = val >> 12;
            val = (uint32)owner->rigid.velocity.v[1] << 5;
            projectile->velocity.v[1] = val >> 12;
            val = (uint32)owner->rigid.velocity.v[2] << 5;
            projectile->velocity.v[2] = val >> 12;
            (void)object_register(created);
            effect->flags = 16;
            effect->handler = &object_animation_release_handler;
            if ((owner->rigid.object.flags & 4) == 0)
                (void)object_enable_animation(effect);
            voice = audio_find_voice();
            asset = weapon->resource;
            table = asset->sound_bank;
            (void)audio_play_at_point(voice, table, 2, created->transform.t);
            (void)object_schedule(weapon, 25);
            ammunition = weapon->health - 1;
            weapon->health = ammunition;
            return owner->rigid.object.id < 0 ? 30 : 180;
        case 12:
            owner = (VEHICLE *)event->val.object;
            if (game_flow.special_effect_count != 0)
                return 0;
            if (owner->rigid.angular_velocity.v[0] >= 4577)
                return 0;
            target = owner->target.object;
            src_pos = owner->rigid.object.pos;
            dst_pos = target->pos;
            distance = vector_distance(&src_pos, &dst_pos);
            return distance <= 0x12BFFF;
        case 13:
            return 6;
        case 14:
            return 0x801F;
        case 255:
            return 0;
        default:
            return 0;
    }
}

const OBJECT_HANDLER weapon_special_12_handler = {weapon_trail_12_callback};
