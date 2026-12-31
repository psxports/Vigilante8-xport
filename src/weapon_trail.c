#include <string.h>

#include "game.h"
#include "weapon.h"

static sint32 weapon_trail_7_callback(OBJECT *weapon, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *target, *child, *effect, *created;
    VEHICLE *owner;
    PROJECTILE *projectile;
    VECTOR3 src_pos, dst_pos;
    sint32 angle;
    const MATRIX *matrix;
    uint32 voice;
    VECTOR3 relative;
    sint32 yaw;
    sint32 pitch;
    FUNCTION_MARKER(0x80035CF8, "SLUS_005.10");
    switch (mode)
    {
        case 0:
            if (weapon_update_mount(weapon, event == NULL || (event->val_kind == OBJECT_EVENT_OBJECT ? event->val.object == NULL : event->val.scalar <= 0x80000000)) == 0)
                return 0;
            owner = (VEHICLE *)event->val.object;
            if (owner->target.object == 0)
                return 0;
            child = weapon->child;
            matrix = object_world_matrix(weapon);
            target = owner->target.object;
            relative.x = target->pos.x - matrix->t[0];
            relative.y = target->pos.y - matrix->t[1];
            relative.z = target->pos.z - matrix->t[2];
            matrix_inverse_rotate_long(matrix, relative.v, relative.v);
            yaw = (sint32)((uint32)ratan2(relative.x, relative.z) << 20) >> 20;
            angle = ratan2(relative.y, relative.z);
            angle = 0 - ((uint32)angle);
            pitch = (sint32)((uint32)angle << 20) >> 20;
            if (pitch < -128)
                pitch = -128;
            else if (pitch > 256)
                pitch = 256;
            child->rot.y = yaw;
            child->rot.x = pitch;
            object_update_matrix(child);
            return 0;
        case 1:
            weapon->counter = 12;
            weapon->state = 6;
            weapon->flags |= 0x4000;
            return 0;
        case 2:;
            if ((weapon->flags & 0x20000) == 0)
            {
                weapon->flags |= 0x20000;
                voice = audio_find_voice();
#if USE_NET
                if (input_players_active())
                    audio_start_voice_at_point(voice, weapon->res->sound_bank, 1, object_world_matrix(weapon)->t);
                else
#endif
                    audio_start_effect(voice, weapon->res->sound_bank, 1);
            }
            if (weapon->counter == 0)
                vehicle_remove_equipped_weapon(weapon);
            return 0;
        case 10:
            voice = audio_find_voice();
            matrix = object_world_matrix(weapon);
            audio_play_at_point(voice, audio_playback.main_bank, 43, matrix->t);
            weapon->flags &= 0xFFFDFFFF;
            return 0;
        case 11:
            owner = (VEHICLE *)event->val.object;
            effect = object_create_hierarchy(weapon->res, 60, &object_base_type, 8);
            projectile = projectile_create(&owner->rigid.object, weapon->child, 58, effect);
            created = &projectile->owned.object;
            created->counter = 50;
            created->handler = &projectile_trail_handler;
            projectile->timer[1] = 2;
            created->flags = 0x01800084;
            projectile->timer[0] = 8;
            projectile->vel.x = (owner->rigid.vel.x * 32) >> 12;
            projectile->vel.y = (owner->rigid.vel.y * 32) >> 12;
            projectile->vel.z = (owner->rigid.vel.z * 32) >> 12;
            object_register(created);
            effect->flags = 16;
            effect->handler = &object_anim_release_handler;
            if ((owner->rigid.object.flags & 4) == 0)
                object_enable_anim(effect);
            voice = audio_find_voice();
            audio_play_at_point(voice, weapon->res->sound_bank, 0, created->matrix.t);
            object_schedule(weapon, 25);
            weapon->counter -= 1;
            return owner->rigid.object.id < 0 ? 30 : 180;
        case 12:
            owner = (VEHICLE *)event->val.object;
            if (game_flow.special_effect_count != 0 || owner->rigid.angular_vel.x >= 4577)
                return 0;
            target = owner->target.object;
            src_pos = owner->rigid.object.pos;
            dst_pos = target->pos;
            return (sint32)vector_distance(&src_pos, &dst_pos) <= 0x12BFFF;
        case 13:
            return 6;
        case 14:
            return 0x801F;
        default:
            return 0;
    }
}

const OBJECT_HANDLER weapon_special_7_handler = {weapon_trail_7_callback};

static sint32 weapon_trail_12_callback(OBJECT *weapon, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *target, *child, *effect, *created;
    VEHICLE *owner;
    PROJECTILE *projectile;
    VECTOR3 src_pos, dst_pos;
    sint32 angle;
    const MATRIX *matrix;
    uint32 voice;
    VECTOR3 relative;
    FUNCTION_MARKER(0x8003607C, "SLUS_005.10");
    switch (mode)
    {
        case 0:
            if (weapon_update_mount(weapon, event == NULL || (event->val_kind == OBJECT_EVENT_OBJECT ? event->val.object == NULL : event->val.scalar <= 0x80000000)) == 0)
                return 0;
            owner = (VEHICLE *)event->val.object;
            if (owner->target.object == 0)
                return 0;
            child = weapon->child;
            matrix = object_world_matrix(weapon);
            target = owner->target.object;
            relative.x = target->pos.x - matrix->t[0];
            relative.y = target->pos.y - matrix->t[1];
            relative.z = target->pos.z - matrix->t[2];
            matrix_inverse_rotate_long(matrix, relative.v, relative.v);
            child->rot.y = (sint32)((uint32)ratan2(relative.x, relative.z) << 20) >> 20;
            angle = ratan2(relative.y, relative.z);
            angle = 0 - ((uint32)angle);
            child->rot.x = (sint32)((uint32)angle << 20) >> 20;
            object_update_matrix(child);
            return 0;
        case 1:
            weapon->counter = 12;
            weapon->state = 6;
            weapon->flags |= 0x4000;
            return 0;
        case 2:;
            if ((weapon->flags & 0x20000) == 0)
            {
                weapon->flags |= 0x20000;
                voice = audio_find_voice();
#if USE_NET
                if (input_players_active())
                    audio_start_voice_at_point(voice, weapon->res->sound_bank, 0, object_world_matrix(weapon)->t);
                else
#endif
                    audio_start_effect(voice, weapon->res->sound_bank, 0);
            }
            if (weapon->counter == 0)
                vehicle_remove_equipped_weapon(weapon);
            return 0;
        case 10:
            weapon->flags &= 0xFFFDFFFF;
            voice = audio_find_voice();
            matrix = object_world_matrix(weapon);
            audio_play_at_point(voice, audio_playback.main_bank, 43, matrix->t);
            return 0;
        case 11:
            owner = (VEHICLE *)event->val.object;
            effect = object_create_hierarchy(weapon->res, 42, &object_base_type, 8);
            projectile = projectile_create(&owner->rigid.object, weapon->child, 40, effect);
            created = &projectile->owned.object;
            created->counter = 100;
            created->handler = &projectile_trail_handler;
            projectile->timer[1] = 2;
            created->flags = 0x01800084;
            projectile->timer[0] = 8;
            projectile->vel.x = (owner->rigid.vel.x * 32) >> 12;
            projectile->vel.y = (owner->rigid.vel.y * 32) >> 12;
            projectile->vel.z = (owner->rigid.vel.z * 32) >> 12;
            object_register(created);
            effect->flags = 16;
            effect->handler = &object_anim_release_handler;
            if ((owner->rigid.object.flags & 4) == 0)
                object_enable_anim(effect);
            voice = audio_find_voice();
            audio_play_at_point(voice, weapon->res->sound_bank, 2, created->matrix.t);
            object_schedule(weapon, 25);
            weapon->counter -= 1;
            return owner->rigid.object.id < 0 ? 30 : 180;
        case 12:
            owner = (VEHICLE *)event->val.object;
            if (game_flow.special_effect_count != 0 || owner->rigid.angular_vel.x >= 4577)
                return 0;
            target = owner->target.object;
            src_pos = owner->rigid.object.pos;
            dst_pos = target->pos;
            return (sint32)vector_distance(&src_pos, &dst_pos) <= 0x12BFFF;
        case 13:
            return 6;
        case 14:
            return 0x801F;
        default:
            return 0;
    }
}

const OBJECT_HANDLER weapon_special_12_handler = {weapon_trail_12_callback};
