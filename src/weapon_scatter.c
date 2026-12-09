#include <string.h>

#include "game.h"
#include "weapon.h"

/* collision routing uses the common owned-projectile prefix */
typedef struct SCATTER_PROJECTILE
{
    OWNED_PROJECTILE owned;
    VECTOR3 vel;
    uint16 age;
} SCATTER_PROJECTILE;

static const OBJECT_TYPE scatter_projectile_type = {sizeof(SCATTER_PROJECTILE), NULL};

static sint32 scatter_blast_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *other;
    sint32 identifier;
    FUNCTION_MARKER(0x8003B138, "SLUS_005.10");
    if (mode == 3)
    {
        other = event->contact->object;
        if (other->kind == 2)
        {
            effect_flash_at(object->matrix.t, 0x08808000);
            object->flags |= 0x20;
            vehicle_stun((VEHICLE *)other);
            identifier = other->id;
            if (identifier < 0)
                input_rumble_set_frames(~identifier, 10);
        }
        return 0;
    }
    if (mode == 5)
    {
        object_remove_registered(object);
        return -1;
    }
    return 0;
}

static const OBJECT_HANDLER scatter_blast_handler = {scatter_blast_callback};

static sint32 scatter_projectile_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    SCATTER_PROJECTILE *projectile = (SCATTER_PROJECTILE *)object;
    OBJECT *child, *effect;
    uint32 timer;
    sint32 height;
    uint32 voice;
    const SOUND_BANK *table;
    sint32 ammo;
    FUNCTION_MARKER(0x8003B1E0, "SLUS_005.10");
    if (mode == 0)
    {
        timer = projectile->age + 1;
        projectile->age = timer;
        ammo = 5 * (sint16)timer;
        if (ammo < 33)
            ammo = 33;
        else if (ammo > 300)
            ammo = 300;
        object->counter = ammo;
        object->matrix.t[0] += projectile->vel.x;
        object->matrix.t[1] += projectile->vel.y;
        object->matrix.t[2] += projectile->vel.z;
        child = object->child;
        projectile->vel.y += 56;
        child->rot.z += 34;
        if (event != NULL && event->val.scalar != 0)
        {
            object_update_matrix(object->child);
        }
        height = terrain_height_at(object->matrix.t[0], object->matrix.t[2]);
        if (height >= object->matrix.t[1])
            return 0;
    }
    else if (mode != 3)
    {
        return 0;
    }
    effect = object_create_hierarchy(res_library[14], 43, &object_base_type, 8);
    effect->kind = 7;
    effect->flags = 0x514;
    effect->id = object->id;
    effect->pos.x = object->matrix.t[0];
    effect->pos.y = object->matrix.t[1];
    effect->pos.z = object->matrix.t[2];
    child = effect->child;
    effect->handler = &scatter_blast_handler;
    child->handler = &object_forward_parent_handler;
    child = effect->child;
    child->flags = 0x410;
    object_activate(effect);
    effect_spawn_at(object->matrix.t, 27);
    voice = audio_find_voice();
    table = audio_playback.main_bank;
    audio_start_voice_at_point(voice, table, 65, object->matrix.t);
    object_remove_with_level_event(object, mode == 0);
    game_flow.special_effect_count -= 1;
    return -1;
}

static const OBJECT_HANDLER scatter_projectile_handler = {scatter_projectile_callback};

static sint32 weapon_scatter_callback(OBJECT *weapon, uint32 mode, const OBJECT_EVENT *event)
{
    VEHICLE *owner;
    OBJECT *target, *effect, *shot, *child;
    SCATTER_PROJECTILE *projectile;
    const OBJECT_TEMPLATE *desc;
    const MATRIX *matrix;
    uint32 words[3], row, column, voice;
    const SOUND_BANK *bank;
    const RESOURCE *res;
    VECTOR3 relative;
    VECTOR3 query;
    VECTOR3 recoil;
    sint32 angle;
    sint32 yaw;
    sint32 pitch;
    MATRIX local, world;
    SVECTOR spread = {0};
    FUNCTION_MARKER(0x8003B3C8, "SLUS_005.10");
    switch (mode)
    {
        case 0:
            if (weapon_update_mount(weapon, event == NULL || (event->val_kind == OBJECT_EVENT_OBJECT ? event->val.object == NULL : event->val.scalar <= 0x80000000)) == 0)
                return 0;
            owner = (VEHICLE *)event->val.object;
            if (owner->target.object == 0)
                return 0;
            matrix = object_world_matrix(weapon);
            target = owner->target.object;
            relative.x = target->pos.x - matrix->t[0];
            relative.y = target->pos.y - matrix->t[1];
            relative.z = target->pos.z - matrix->t[2];
            matrix_inverse_rotate_long(matrix, relative.v, relative.v);
            angle = ratan2(relative.x, relative.z);
            yaw = (sint32)(((uint32)((uint16)weapon->rot.y) + angle) << 20) >> 20;
            if (yaw < -512)
                yaw = -512;
            else if (yaw > 512)
                yaw = 512;
            angle = ratan2(relative.y, relative.z);
            pitch = (sint32)(((uint32)((uint16)weapon->rot.x) - angle) << 20) >> 20;
            if (pitch < -227)
                pitch = -227;
            else if (pitch > 227)
                pitch = 227;
            weapon->rot.y = yaw;
            weapon->rot.x = pitch;
            object_update_matrix(weapon);
            return 0;
        case 13:
            return 6;
        case 11:
            owner = (VEHICLE *)event->val.object;
            desc = object_find_template(weapon, 0x8000);
            effect = object_create_hierarchy(res_library[14], 2, &object_base_type, 8);
            matrix = object_world_matrix(weapon);
            memset(&local, 0, sizeof(local));
            object_template_matrix(&local, desc);
            CompMatrixLV((MATRIX *)matrix, &local, &world);
            effect->flags = 0x24;
            memcpy(&effect->matrix, &world, sizeof(world));
            effect->handler = &object_anim_release_handler;
            object_register(effect);
            for (column = 0; column < 3; ++column)
            {
                for (row = 0; row < 3; ++row)
                {
                    projectile = (SCATTER_PROJECTILE *)object_create_hierarchy(weapon->res, 53, &scatter_projectile_type, 8);
                    shot = &projectile->owned.object;
                    spread.vx = (sint32)column * 2048 - 2048;
                    spread.vy = -(sint32)row * 2048;
                    spread.vz = 8192;
                    ApplyMatrixSV(&world, &spread, &spread);
                    child = shot->child;
                    shot->flags = 0x01800084;
                    child->flags = 0x410;
                    shot->id = owner->rigid.object.id;
                    shot->kind = 7;
                    words[0] = world.t[0];
                    words[1] = world.t[1];
                    words[2] = world.t[2];
                    shot->matrix.t[0] = words[0];
                    shot->matrix.t[1] = words[1];
                    shot->matrix.t[2] = words[2];
                    shot->counter = 0;
                    shot->handler = &scatter_projectile_handler;
                    projectile->vel.x = owner->rigid.vel.x / 128 + spread.vx;
                    projectile->vel.y = owner->rigid.vel.y / 128 + spread.vy;
                    projectile->vel.z = owner->rigid.vel.z / 128 + spread.vz;
                    object_ref_set(&projectile->owned.owner, shot, &owner->rigid.object);
                    object_register(shot);
                    game_flow.special_effect_count += 1;
                }
            }
            voice = audio_find_voice();
            bank = audio_playback.main_bank;
            audio_start_voice_at_point(voice, bank, 47, world.t);
            voice = audio_find_voice();
            res = weapon->res;
            bank = res->sound_bank;
            audio_start_effect(voice, bank, 0);
            recoil.x = -8 * local.m[0][2];
            recoil.y = -8 * local.m[1][2];
            recoil.z = -8 * local.m[2][2];
            col_apply_impulse(&owner->rigid, recoil.v, local.t);
            --weapon->counter;
            if (weapon->counter == 0)
                vehicle_remove_equipped_weapon(weapon);
            return owner->rigid.object.id < 0 ? 90 : 180;
        case 12:
            owner = (VEHICLE *)event->val.object;
            if (game_flow.special_effect_count != 0)
                return 0;
            matrix_inverse_transform_long(&owner->rigid.object.matrix, owner->target.object->matrix.t, query.v);
            if (query.z - 204801u > 0xF9FFE)
                return 0;
            angle = ratan2(query.x, query.z);
            angle = (sint32)((uint32)angle << 20) >> 20;
            if (angle < 0)
                angle = -angle;
            return angle < 341;
        case 14:
            return 0x801F;
        case 1:
            weapon->counter = 5;
            weapon->state = 6;
            weapon->flags |= 0x4000;
            return 0;
        default:
            return 0;
    }
}

const OBJECT_HANDLER weapon_special_0_handler = {weapon_scatter_callback};
