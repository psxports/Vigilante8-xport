#include <string.h>

#include "game.h"
#include "weapon.h"

static const VECTOR3 knockback_recoil = {.v = {0, 0, -32768}};
static const VECTOR3 smoke_shell_recoil = {.v = {0, 0, -98304}};

static uint32 weapon_knockback_callback(OBJECT *weapon, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 matrix_tz, target_x, target_y, target_z;
    OBJECT *target, *child, *nested, *effect, *shot, *debris;
    VEHICLE *owner;
    PROJECTILE *projectile;
    RESOURCE *asset;
    SOUND_BANK *table;
    const OBJECT_TEMPLATE *desc;
    VECTOR3 src_pos, dst_pos;
    uint32 matrix_tx, matrix_ty, angle, raw_yaw, raw_pitch;
    const MATRIX *matrix;
    uint32 flags, voice;
    uint32 ammunition, counter, spin;
    VECTOR3 relative;
    VECTOR3 impulse;
    sint32 yaw;
    sint32 pitch;
    sint32 cur_yaw;
    sint32 cur_pitch;
    sint32 owner_velocity, dir, dir_y, dir_z, distance;
    static const uint8 dispatch[15] = {0, 1, 255, 255, 255, 255, 255, 255, 255, 255, 10, 11, 12, 13, 14};
    FUNCTION_MARKER(0x80036D48, "SLUS_005.10");
    if (mode >= 15)
        return 0;
    mode = dispatch[mode];
    switch (mode)
    {
        case 0:
            if (weapon_update_mount(weapon, event == NULL || (event->val_kind == OBJECT_EVENT_OBJECT ? event->val.object == NULL : event->val.scalar <= 0x80000000u)) == 0)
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
            if (pitch > 256)
                pitch = 256;
            if (pitch < -128)
                pitch = -128;
            raw_yaw = (uint16)child->rotation.y;
            cur_yaw = child->rotation.y;
            cur_pitch = child->rotation.x;
            child->rotation.y = raw_yaw + (yaw - cur_yaw) / 2;
            raw_pitch = (uint16)child->rotation.x;
            child->rotation.x = raw_pitch + (pitch - cur_pitch) / 2;
            (void)object_update_matrix(child);
            if (weapon->id == 0)
                return 0;
            nested = child->child;
            spin = (uint16)nested->rotation.z;
            nested->rotation.z = spin + 42;
            nested = child->child;
            (void)object_update_matrix(nested);
            return 0;
        case 1:
            flags = weapon->flags;
            weapon->health = 50;
            weapon->state = 6;
            weapon->flags = flags | 0x4000;
            return 0;
        case 10:
            flags = weapon->flags;
            weapon->rotation.x = 0;
            weapon->flags = flags & 0xFFFDFFFF;
            return 0;
        case 11:
            owner = (VEHICLE *)event->val.object;
            asset = resource_library[14u];
            child = weapon->child;
            effect = object_create_hierarchy(asset, 13, &object_base_type, 8);
            projectile = projectile_create(&owner->rigid.object, child, 55, effect);
            shot = &projectile->owned.object;
            asset = weapon->resource;
            debris = object_create_hierarchy(asset, 54, &debris_type, 0);
            debris->debris.active = 1;
            counter = weapon->rotation.x != 0;
            flags = counter != 0 ? 0x280 : 0x01800280;
            shot->health = 20;
            shot->flags = flags;
            shot->handler = &projectile_knockback_handler;
            (void)object_register(shot);
            owner_velocity = owner->rigid.velocity.v[0];
            dir = shot->transform.m[0][2] * 6;
            projectile->velocity.v[0] = owner_velocity / 128 + dir;
            owner_velocity = owner->rigid.velocity.v[1];
            dir = shot->transform.m[1][2] * 6;
            projectile->velocity.v[1] = owner_velocity / 128 + dir;
            owner_velocity = owner->rigid.velocity.v[2];
            dir = shot->transform.m[2][2] * 6;
            projectile->velocity.v[2] = owner_velocity / 128 + dir;
            projectile->timer[0] = 180;
            effect->handler = &object_animation_release_handler;
            if ((owner->rigid.object.flags & 4) == 0)
                (void)object_enable_animation(effect);
            desc = object_find_template(child, 0x8001);
            (void)object_compose_template_matrix(&debris->transform.sdk, child, desc, NULL);
            dir = debris->transform.m[0][2];
            debris->kind = 4;
            debris->flags = 160;
            debris->handler = &debris_handler;
            dir_y = debris->transform.m[1][2];
            debris->debris.velocity.v[0] = dir / 4;
            dir_z = debris->transform.m[2][2];
            debris->debris.velocity.v[1] = dir_y / 4;
            debris->debris.velocity.v[2] = dir_z / 4;
            debris->debris.bounces = 2;
            (void)object_register(debris);
            (void)matrix_rotate_long(&child->transform.sdk, knockback_recoil.v, impulse.v);
            (void)col_apply_impulse(&owner->rigid, impulse.v, weapon->pos.v);
            flags = weapon->flags;
            if ((flags & 0x20000) == 0)
            {
                weapon->flags = flags | 0x20000;
                voice = audio_find_voice();
                asset = weapon->resource;
                table = asset->sound_bank;
                (void)audio_start_effect(voice, table, 1);
            }
            voice = audio_find_voice();
            asset = weapon->resource;
            table = asset->sound_bank;
            (void)audio_play_at_point(voice, table, 0, shot->pos.v);
            ammunition = weapon->health - 1;
            weapon->health = ammunition;
            if ((ammunition & 0xFFFF) == 0)
                (void)vehicle_remove_equipped_weapon(weapon);
            if (owner->rigid.object.id >= 0)
            {
                counter = (uint16)weapon->rotation.x;
                weapon->rotation.x = counter + 1;
                if ((sint16)counter >= 8)
                {
                    flags = weapon->flags;
                    weapon->flags = flags & 0xFFFBFFFF;
                    return 180;
                }
            }
            flags = weapon->flags;
            weapon->flags = flags | 0x40000;
            return 12;
        case 12:
            owner = (VEHICLE *)event->val.object;
            cur_pitch = weapon->rotation.x;
            if (cur_pitch >= 8)
                return 0;
            if (cur_pitch != 0)
                return 1;
            if (game_flow.special_effect_count != 0)
                return 0;
            target = owner->target.object;
            src_pos = owner->rigid.object.pos;
            dst_pos = target->pos;
            distance = vector_distance(&src_pos, &dst_pos);
            if (distance > 0x31FFF)
                return 0;
            return owner->rigid.angular_velocity.v[0] < 3051;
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

static uint32 weapon_stun_mine_callback(OBJECT *weapon, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *tracked, *shot;
    VEHICLE *owner;
    PROJECTILE *projectile;
    const OBJECT_TEMPLATE *desc;
    uint32 owner_kind, random;
    const MATRIX *matrix;
    uint32 words[3], i, count, voice;
    const RESOURCE *resource;
    const SOUND_BANK *bank;
    uint32 flags;
    sint32 velocity;
    sint32 dir;
    sint32 counter;
    VECTOR3 relative;
    sint32 angle;
    static const uint8 dispatch[15] = {0, 1, 255, 255, 255, 255, 255, 255, 255, 255, 10, 11, 12, 13, 14};
    FUNCTION_MARKER(0x80037D34, "SLUS_005.10");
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
            desc = object_find_template(weapon, 0x8000);
            projectile = (PROJECTILE *)object_create_hierarchy(resource_library[14u], 15, &projectile_type, 8);
            shot = &projectile->owned.object;
            shot->flags = 0x01800594;
            owner_kind = (uint16)owner->rigid.object.id;
            shot->kind = 7;
            shot->id = owner_kind;
            random = random_next();
            shot->health = (random & 1) + 1;
            object_ref_set(&projectile->owned.owner, shot, &owner->rigid.object);
            if (desc != 0)
            {
                (void)object_compose_template_matrix(&shot->transform.sdk, weapon, desc, NULL);
            }
            else
            {
                matrix = object_world_matrix(weapon);
                memcpy(&shot->transform.sdk, matrix, sizeof(*matrix));
            }
            for (i = 0; i < 3; ++i)
                words[i] = shot->transform.t[i];
            for (i = 0; i < 3; ++i)
                shot->pos.v[i] = words[i];
            shot->handler = &projectile_stun_mine_handler;
            velocity = owner->rigid.velocity.v[0];
            dir = shot->transform.m[0][2];
            projectile->velocity.v[0] = velocity / 128 - dir / 2;
            velocity = owner->rigid.velocity.v[1];
            dir = shot->transform.m[1][2];
            projectile->velocity.v[1] = velocity / 128 - dir / 2;
            velocity = owner->rigid.velocity.v[2];
            dir = shot->transform.m[2][2];
            projectile->velocity.v[2] = velocity / 128 - dir / 2;
            random = random_next();
            projectile->timer[1] = ((random * 68) >> 15) - 34;
            (void)object_register(shot);
            count = (uint16)weapon->rotation.x + 1;
            weapon->rotation.x = count;
            if ((count & 0xFFFF) == 1)
            {
                voice = audio_find_voice();
                resource = weapon->resource;
                bank = resource->sound_bank;
                (void)audio_start_effect(voice, bank, 0);
            }
            count = weapon->health - 1;
            weapon->health = count;
            if ((count & 0xFFFF) == 0)
                (void)vehicle_remove_equipped_weapon(weapon);
            if (owner->rigid.object.id >= 0 && weapon->rotation.x >= 20)
            {
                flags = weapon->flags;
                weapon->flags = flags & 0xFFFBFFFF;
                return 180;
            }
            flags = weapon->flags;
            weapon->flags = flags | 0x40000;
            return 10;
        case 10:
            weapon->rotation.x = 0;
            return 0;
        case 12:
            owner = (VEHICLE *)event->val.object;
            counter = weapon->rotation.x;
            if (counter != 0)
                return counter < 20;
            if (game_flow.special_effect_count != 0)
                return 0;
            tracked = owner->target.object;
            matrix_inverse_transform_long(&owner->rigid.object.transform.sdk, tracked->transform.t, relative.v);
            if (relative.v[2] >= 0 || relative.v[2] <= -307200)
                return 0;
            angle = ratan2(relative.v[0], relative.v[2]);
            angle = (sint32)((uint32)angle << 20) >> 20;
            if (angle < 0)
                angle = -angle;
            return angle >= 0x556;
        case 14:
            return 0x801F;
        case 1:
            weapon->health = 40;
            weapon->state = 6;
            return 0;
        case 255:
            return 0;
        default:
            return 0;
    }
}

static uint32 weapon_smoke_shell_callback(OBJECT *weapon, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *target, *child, *effect, *shot;
    VEHICLE *owner;
    PROJECTILE *projectile;
    RESOURCE *global_asset;
    const OBJECT_TEMPLATE *desc;
    uint32 target_coord, object_coord, distance, quotient_word;
    const MATRIX *matrix;
    uint32 owner_kind, words[3], i;
    uint32 ammo, flags, voice;
    const RESOURCE *resource;
    const SOUND_BANK *bank;
    uint32 counter, yaw_bits, pitch_bits;
    VECTOR3 relative;
    VECTOR3 impulse;
    VECTOR3 query;
    sint32 angle, desired_yaw, desired_pitch, old_yaw, old_pitch, query_counter;
    sint32 signed_scaled, high_product, ballistic_drop, velocity, dir;
    uint64 sq_x, sq_z, radicand;
    sint64 numerator, magic_product;
    static const uint8 dispatch[15] = {0, 1, 255, 255, 255, 255, 255, 255, 255, 255, 10, 11, 12, 13, 14};
    FUNCTION_MARKER(0x8003AB64, "SLUS_005.10");
    if (mode >= 15)
        return 0;
    mode = dispatch[mode];
    switch (mode)
    {
        case 0:
            if (weapon_update_mount(weapon, event == NULL || (event->val_kind == OBJECT_EVENT_OBJECT ? event->val.object == NULL : event->val.scalar <= 0x80000000u)) == 0)
                return 0;
            owner = (VEHICLE *)event->val.object;
            if (owner->target.object == 0)
                return 0;
            child = weapon->child;
            matrix = object_world_matrix(weapon);
            target = owner->target.object;
            object_coord = matrix->t[0];
            target_coord = target->pos.x;
            relative.v[0] = target_coord - object_coord;
            target_coord = target->pos.y;
            object_coord = matrix->t[1];
            relative.v[1] = target_coord - object_coord;
            target_coord = target->pos.z;
            object_coord = matrix->t[2];
            relative.v[2] = target_coord - object_coord;
            matrix_inverse_rotate_long(matrix, relative.v, relative.v);
            angle = ratan2(relative.v[0], relative.v[2]);
            desired_yaw = (sint32)((uint32)angle << 20) >> 20;
            if (desired_yaw > 1024)
                desired_yaw = 1024;
            else if (desired_yaw < -1024)
                desired_yaw = -1024;
            sq_x = (sint64)relative.v[0] * relative.v[0];
            sq_z = (sint64)relative.v[2] * relative.v[2];
            radicand = sq_x + sq_z;
            distance = math_sqrt64_approx(radicand);
            numerator = (sint64)relative.v[1] * 12288;
            quotient_word = __divdi3PSX(numerator, ((sint64)(sint32)distance));
            signed_scaled = (distance * 56);
            magic_product = (sint64)signed_scaled * 0x2AAAAAAB;
            high_product = (sint32)(magic_product >> 32);
            ballistic_drop = (high_product >> 12) - (signed_scaled >> 31);
            angle = ratan2(quotient_word - ballistic_drop, 12288);
            desired_pitch = (sint32)((0u - angle) << 20) >> 20;
            if (desired_pitch > 341)
                desired_pitch = 341;
            else if (desired_pitch < -113)
                desired_pitch = -113;
            old_yaw = child->rotation.y;
            yaw_bits = (uint16)child->rotation.y;
            old_pitch = child->rotation.x;
            child->rotation.y = yaw_bits + (desired_yaw - old_yaw) / 4;
            pitch_bits = (uint16)child->rotation.x;
            child->rotation.x = pitch_bits + (desired_pitch - old_pitch) / 4;
            (void)object_update_matrix(child);
            return 0;
        case 13:
            return 6;
        case 11:
            owner = (VEHICLE *)event->val.object;
            global_asset = resource_library[14u];
            child = weapon->child;
            effect = object_create_hierarchy(global_asset, 4, &object_base_type, 8);
            ammo = weapon->health;
            desc = object_find_template(child, (ammo & 1) | 0x8000);
            projectile = (PROJECTILE *)object_create_hierarchy(resource_library[14u], 24, &projectile_type, 8);
            shot = &projectile->owned.object;
            (void)object_compose_template_matrix(&shot->transform.sdk, child, desc, NULL);
            owner_kind = (uint16)owner->rigid.object.id;
            shot->kind = 7;
            shot->id = owner_kind;
            for (i = 0; i < 3; ++i)
                words[i] = shot->transform.t[i];
            for (i = 0; i < 3; ++i)
                shot->pos.v[i] = words[i];
            shot->health = 25;
            shot->handler = &projectile_smoke_shell_handler;
            shot->flags = 0x01800094;
            projectile->timer[0] = 60;
            object_ref_set(&projectile->owned.owner, shot, &owner->rigid.object);
            for (i = 0; i < 3; ++i)
            {
                velocity = owner->rigid.velocity.v[i];
                dir = shot->transform.m[i][2];
                projectile->velocity.v[i] = velocity / 128 + 3 * dir;
            }
            (void)object_register(shot);
            (void)object_attach_template(child, desc, effect);
            effect->handler = &object_animation_release_handler;
            if ((owner->rigid.object.flags & 4) == 0)
                (void)object_enable_animation(effect);
            (void)matrix_rotate_long(&child->transform.sdk, smoke_shell_recoil.v, impulse.v);
            (void)col_apply_impulse(&owner->rigid, impulse.v, weapon->pos.v);
            voice = audio_find_voice();
            bank = audio_playback.main_bank;
            (void)audio_start_voice_at_point(voice, bank, 48, shot->pos.v);
            flags = weapon->flags;
            if ((flags & 0x20000) == 0)
            {
                weapon->flags = flags | 0x20000;
                voice = audio_find_voice();
                resource = weapon->resource;
                bank = resource->sound_bank;
                (void)audio_start_effect(voice, bank, 0);
            }
            ammo = weapon->health - 1;
            weapon->health = ammo;
            if ((ammo & 0xFFFF) == 0)
                (void)vehicle_remove_equipped_weapon(weapon);
            if (owner->rigid.object.id >= 0)
            {
                counter = (uint16)weapon->rotation.x;
                weapon->rotation.x = counter + 1;
                if ((sint16)counter >= 6)
                {
                    flags = weapon->flags;
                    weapon->flags = flags & 0xFFFBFFFF;
                    return 180;
                }
            }
            flags = weapon->flags;
            weapon->flags = flags | 0x40000;
            return 40;
        case 10:
            flags = weapon->flags;
            weapon->rotation.x = 0;
            weapon->flags = flags & 0xFFFDFFFF;
            return 0;
        case 12:
            owner = (VEHICLE *)event->val.object;
            query_counter = weapon->rotation.x;
            if (query_counter != 0)
                return query_counter < 6;
            if (game_flow.special_effect_count != 0)
                return 0;
            if (owner->rigid.angular_velocity.v[0] >= 3052)
                return 0;
            target = owner->target.object;
            matrix_inverse_transform_long(&owner->rigid.object.transform.sdk, target->transform.t, query.v);
            if (query.v[2] - 614401u > 0x95FFE)
                return 0;
            angle = ratan2(query.v[0], query.v[2]);
            angle = (sint32)((uint32)angle << 20) >> 20;
            if (angle < 0)
                angle = -angle;
            return angle < 682;
        case 14:
            return 0x801F;
        case 1:
            flags = weapon->flags;
            weapon->health = 16;
            weapon->state = 6;
            weapon->flags = flags | 0x4000;
            return 0;
        case 255:
            return 0;
        default:
            return 0;
    }
}

const OBJECT_HANDLER weapon_special_2_handler = {weapon_knockback_callback};
const OBJECT_HANDLER weapon_special_10_handler = {weapon_stun_mine_callback};
const OBJECT_HANDLER weapon_special_11_handler = {weapon_smoke_shell_callback};
