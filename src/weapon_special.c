#include <string.h>

#include "game.h"
#include "weapon.h"

static const VECTOR3 knockback_recoil = {
    .v = {0, 0, -32768}
};
static const VECTOR3 smoke_shell_recoil = {
    .v = {0, 0, -98304}
};

static sint32 weapon_knockback_callback(OBJECT *weapon, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *target, *child, *nested, *effect, *shot, *debris;
    VEHICLE *owner;
    PROJECTILE *projectile;
    const OBJECT_TEMPLATE *desc;
    VECTOR3 src_pos, dst_pos;
    sint32 angle;
    const MATRIX *matrix;
    uint32 voice;
    uint32 counter;
    VECTOR3 relative;
    VECTOR3 impulse;
    sint32 yaw;
    sint32 pitch;
    FUNCTION_MARKER(0x80036D48, "SLUS_005.10");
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
            if (pitch > 256)
                pitch = 256;
            if (pitch < -128)
                pitch = -128;
            child->rot.y = (uint32)((uint16)child->rot.y) + (yaw - child->rot.y) / 2;
            child->rot.x = (uint32)((uint16)child->rot.x) + (pitch - child->rot.x) / 2;
            object_update_matrix(child);
            if (weapon->id == 0)
                return 0;
            nested = child->child;
            nested->rot.z += 42;
            object_update_matrix(child->child);
            return 0;
        case 1:
            weapon->counter = 50;
            weapon->state = 6;
            weapon->flags |= 0x4000;
            return 0;
        case 10:
            weapon->rot.x = 0;
            weapon->flags &= 0xFFFDFFFF;
            return 0;
        case 11:
            owner = (VEHICLE *)event->val.object;
            child = weapon->child;
            effect = object_create_hierarchy(res_library[14], 13, &object_base_type, 8);
            projectile = projectile_create(&owner->rigid.object, child, 55, effect);
            shot = &projectile->owned.object;
            debris = object_create_hierarchy(weapon->res, 54, &debris_type, 0);
            debris->debris.active = 1;
            shot->flags = ((uint32)(weapon->rot.x != 0) != 0 ? 0x280 : 0x01800280);
            shot->counter = 20;
            shot->handler = &projectile_knockback_handler;
            object_register(shot);
            projectile->vel.x = owner->rigid.vel.x / 128 + shot->matrix.m[0][2] * 6;
            projectile->vel.y = owner->rigid.vel.y / 128 + shot->matrix.m[1][2] * 6;
            projectile->vel.z = owner->rigid.vel.z / 128 + shot->matrix.m[2][2] * 6;
            projectile->timer[0] = 180;
            effect->handler = &object_anim_release_handler;
            if ((owner->rigid.object.flags & 4) == 0)
                object_enable_anim(effect);
            desc = object_find_template(child, 0x8001);
            object_compose_template_matrix(&debris->matrix, child, desc, NULL);
            debris->kind = 4;
            debris->flags = 160;
            debris->handler = &debris_handler;
            debris->debris.vel.x = debris->matrix.m[0][2] / 4;
            debris->debris.vel.y = debris->matrix.m[1][2] / 4;
            debris->debris.vel.z = debris->matrix.m[2][2] / 4;
            debris->debris.bounces = 2;
            object_register(debris);
            matrix_rotate_long(&child->matrix, knockback_recoil.v, impulse.v);
            col_apply_impulse(&owner->rigid, impulse.v, weapon->pos.v);
            if ((weapon->flags & 0x20000) == 0)
            {
                weapon->flags |= 0x20000;
                voice = audio_find_voice();
                audio_vehicle_effect(owner, voice, weapon->res->sound_bank, 1);
            }
            voice = audio_find_voice();
            audio_play_at_point(voice, weapon->res->sound_bank, 0, shot->pos.v);
            --weapon->counter;
            if (weapon->counter == 0)
                vehicle_remove_equipped_weapon(weapon);
            if (owner->rigid.object.id >= 0)
            {
                counter = (uint16)weapon->rot.x;
                weapon->rot.x = counter + 1;
                if ((sint16)counter >= 8)
                {
                    weapon->flags &= 0xFFFBFFFF;
                    return 180;
                }
            }
            weapon->flags |= 0x40000;
            return 12;
        case 12:
            owner = (VEHICLE *)event->val.object;
            if (weapon->rot.x >= 8)
                return 0;
            if (weapon->rot.x != 0)
                return 1;
            if (game_flow.special_effect_count != 0)
                return 0;
            target = owner->target.object;
            src_pos = owner->rigid.object.pos;
            dst_pos = target->pos;
            if ((sint32)vector_distance(&src_pos, &dst_pos) > 0x31FFF)
                return 0;
            return owner->rigid.angular_vel.x < 3051;
        case 13:
            return 6;
        case 14:
            return 0x801F;
        default:
            return 0;
    }
}

static sint32 weapon_stun_mine_callback(OBJECT *weapon, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *shot;
    VEHICLE *owner;
    PROJECTILE *projectile;
    const OBJECT_TEMPLATE *desc;
    const MATRIX *matrix;
    uint32 count, voice;
    const RESOURCE *res;
    const SOUND_BANK *bank;
    sint32 counter;
    VECTOR3 relative;
    sint32 angle;
    FUNCTION_MARKER(0x80037D34, "SLUS_005.10");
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
            projectile = (PROJECTILE *)object_create_hierarchy(res_library[14], 15, &projectile_type, 8);
            shot = &projectile->owned.object;
            shot->flags = 0x01800594;
            shot->id = owner->rigid.object.id;
            shot->kind = 7;
            shot->counter = (random_next() & 1) + 1;
            object_ref_set(&projectile->owned.owner, shot, &owner->rigid.object);
#if USE_NET
            object_inherit_credit(shot, &owner->rigid.object);
#endif
            if (desc != 0)
            {
                object_compose_template_matrix(&shot->matrix, weapon, desc, NULL);
            }
            else
            {
                matrix = object_world_matrix(weapon);
                memcpy(&shot->matrix, matrix, sizeof(*matrix));
            }
            shot->pos.x = shot->matrix.t[0];
            shot->pos.y = shot->matrix.t[1];
            shot->pos.z = shot->matrix.t[2];
            shot->handler = &projectile_stun_mine_handler;
            projectile->vel.x = owner->rigid.vel.x / 128 - shot->matrix.m[0][2] / 2;
            projectile->vel.y = owner->rigid.vel.y / 128 - shot->matrix.m[1][2] / 2;
            projectile->vel.z = owner->rigid.vel.z / 128 - shot->matrix.m[2][2] / 2;
            projectile->timer[1] = ((random_next() * 68) >> 15) - 34;
            object_register(shot);
            count = (uint16)weapon->rot.x + 1;
            weapon->rot.x = count;
            if ((count & 0xFFFF) == 1)
            {
                voice = audio_find_voice();
                res = weapon->res;
                bank = res->sound_bank;
                audio_vehicle_effect(owner, voice, bank, 0);
            }
            count = weapon->counter - 1;
            weapon->counter = count;
            if ((count & 0xFFFF) == 0)
                vehicle_remove_equipped_weapon(weapon);
            if (owner->rigid.object.id >= 0 && weapon->rot.x >= 20)
            {
                weapon->flags &= 0xFFFBFFFF;
                return 180;
            }
            weapon->flags |= 0x40000;
            return 10;
        case 10:
            weapon->rot.x = 0;
            return 0;
        case 12:
            owner = (VEHICLE *)event->val.object;
            counter = weapon->rot.x;
            if (counter != 0)
                return counter < 20;
            if (game_flow.special_effect_count != 0)
                return 0;
            matrix_inverse_transform_long(&owner->rigid.object.matrix, owner->target.object->matrix.t, relative.v);
            if (relative.z >= 0 || relative.z <= -307200)
                return 0;
            angle = ratan2(relative.x, relative.z);
            angle = (sint32)((uint32)angle << 20) >> 20;
            if (angle < 0)
                angle = -angle;
            return angle >= 0x556;
        case 14:
            return 0x801F;
        case 1:
            weapon->counter = 40;
            weapon->state = 6;
            return 0;
        default:
            return 0;
    }
}

static sint32 weapon_smoke_shell_callback(OBJECT *weapon, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *target, *child, *effect, *shot;
    VEHICLE *owner;
    PROJECTILE *projectile;
    const OBJECT_TEMPLATE *desc;
    uint32 distance;
    const MATRIX *matrix;
    uint32 i;
    uint32 voice;
    const RESOURCE *res;
    const SOUND_BANK *bank;
    uint32 counter;
    VECTOR3 relative;
    VECTOR3 impulse;
    VECTOR3 query;
    sint32 angle, desired_yaw, desired_pitch, query_counter;
    sint32 signed_scaled, vel, dir;
    FUNCTION_MARKER(0x8003AB64, "SLUS_005.10");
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
            desired_yaw = (sint32)((uint32)ratan2(relative.x, relative.z) << 20) >> 20;
            if (desired_yaw > 1024)
                desired_yaw = 1024;
            else if (desired_yaw < -1024)
                desired_yaw = -1024;
            distance = math_sqrt64_approx((sint64)relative.x * relative.x + (uint64)((sint64)relative.z * relative.z));
            signed_scaled = distance * 56;
            desired_pitch = (sint32)((0u - ratan2((uint32)((uint64)((sint64)relative.y * 12288 / (sint64)((sint32)distance))) - ((((sint32)(((sint64)signed_scaled * 0x2AAAAAAB) >> 32)) >> 12) - (signed_scaled >> 31)), 12288)) << 20) >> 20;
            if (desired_pitch > 341)
                desired_pitch = 341;
            else if (desired_pitch < -113)
                desired_pitch = -113;
            child->rot.y = (uint32)((uint16)child->rot.y) + (desired_yaw - child->rot.y) / 4;
            child->rot.x = (uint32)((uint16)child->rot.x) + (desired_pitch - child->rot.x) / 4;
            object_update_matrix(child);
            return 0;
        case 13:
            return 6;
        case 11:
            owner = (VEHICLE *)event->val.object;
            child = weapon->child;
            effect = object_create_hierarchy(res_library[14], 4, &object_base_type, 8);
            desc = object_find_template(child, weapon->counter & 1 | 0x8000);
            projectile = (PROJECTILE *)object_create_hierarchy(res_library[14], 24, &projectile_type, 8);
            shot = &projectile->owned.object;
            object_compose_template_matrix(&shot->matrix, child, desc, NULL);
            shot->id = owner->rigid.object.id;
            shot->kind = 7;
            shot->pos.x = shot->matrix.t[0];
            shot->pos.y = shot->matrix.t[1];
            shot->pos.z = shot->matrix.t[2];
            shot->counter = 25;
            shot->handler = &projectile_smoke_shell_handler;
            shot->flags = 0x01800094;
            projectile->timer[0] = 60;
            object_ref_set(&projectile->owned.owner, shot, &owner->rigid.object);
#if USE_NET
            object_inherit_credit(shot, &owner->rigid.object);
#endif
            for (i = 0; i < 3; ++i)
            {
                vel = owner->rigid.vel.v[i];
                dir = shot->matrix.m[i][2];
                projectile->vel.v[i] = vel / 128 + 3 * dir;
            }
            object_register(shot);
            object_attach_template(child, desc, effect);
            effect->handler = &object_anim_release_handler;
            if ((owner->rigid.object.flags & 4) == 0)
                object_enable_anim(effect);
            matrix_rotate_long(&child->matrix, smoke_shell_recoil.v, impulse.v);
            col_apply_impulse(&owner->rigid, impulse.v, weapon->pos.v);
            voice = audio_find_voice();
            bank = audio_playback.main_bank;
            audio_start_voice_at_point(voice, bank, 48, shot->pos.v);
            if ((weapon->flags & 0x20000) == 0)
            {
                weapon->flags |= 0x20000;
                voice = audio_find_voice();
                res = weapon->res;
                bank = res->sound_bank;
                audio_vehicle_effect(owner, voice, bank, 0);
            }
            --weapon->counter;
            if (weapon->counter == 0)
                vehicle_remove_equipped_weapon(weapon);
            if (owner->rigid.object.id >= 0)
            {
                counter = (uint16)weapon->rot.x;
                weapon->rot.x = counter + 1;
                if ((sint16)counter >= 6)
                {
                    weapon->flags &= 0xFFFBFFFF;
                    return 180;
                }
            }
            weapon->flags |= 0x40000;
            return 40;
        case 10:
            weapon->rot.x = 0;
            weapon->flags &= 0xFFFDFFFF;
            return 0;
        case 12:
            owner = (VEHICLE *)event->val.object;
            query_counter = weapon->rot.x;
            if (query_counter != 0)
                return query_counter < 6;
            if (game_flow.special_effect_count != 0 || owner->rigid.angular_vel.x >= 3052)
                return 0;
            matrix_inverse_transform_long(&owner->rigid.object.matrix, owner->target.object->matrix.t, query.v);
            if (query.z - 614401u > 0x95FFE)
                return 0;
            angle = ratan2(query.x, query.z);
            angle = (sint32)((uint32)angle << 20) >> 20;
            if (angle < 0)
                angle = -angle;
            return angle < 682;
        case 14:
            return 0x801F;
        case 1:
            weapon->counter = 16;
            weapon->state = 6;
            weapon->flags |= 0x4000;
            return 0;
        default:
            return 0;
    }
}

const OBJECT_HANDLER weapon_special_2_handler = {weapon_knockback_callback};
const OBJECT_HANDLER weapon_special_10_handler = {weapon_stun_mine_callback};
const OBJECT_HANDLER weapon_special_11_handler = {weapon_smoke_shell_callback};
