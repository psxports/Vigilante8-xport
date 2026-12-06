#include <string.h>

#include "game.h"
#include "weapon.h"

/* collision routing uses the common owned-projectile prefix */
typedef struct SCATTER_PROJECTILE
{
    OWNED_PROJECTILE owned;
    VECTOR3 velocity;
    uint16 age;
} SCATTER_PROJECTILE;

static const OBJECT_TYPE scatter_projectile_type = {sizeof(SCATTER_PROJECTILE), NULL};

static uint32 scatter_blast_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *other;
    sint32 identifier;
    FUNCTION_MARKER(0x8003B138, "SLUS_005.10");
    if (mode == 3)
    {
        other = event->contact->object;
        if (other->kind == 2)
        {
            effect_flash_at(object->transform.t, 0x08808000);
            object->flags = object->flags | 0x20;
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
        return 0xFFFFFFFF;
    }
    return 0;
}

static const OBJECT_HANDLER scatter_blast_handler = {scatter_blast_callback};

static uint32 scatter_projectile_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    SCATTER_PROJECTILE *projectile = (SCATTER_PROJECTILE *)object;
    OBJECT *child, *effect;
    uint32 timer;
    uint32 pos;
    uint32 velocity;
    uint32 z;
    uint32 rotation;
    uint32 x;
    sint32 height;
    uint32 owner_kind, words[3], i, voice, count;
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
        pos = object->transform.t[0];
        velocity = projectile->velocity.v[0];
        object->health = ammo;
        object->transform.t[0] = pos + velocity;
        pos = object->transform.t[1];
        velocity = projectile->velocity.v[1];
        z = object->transform.t[2];
        object->transform.t[1] = pos + velocity;
        velocity = projectile->velocity.v[2];
        object->transform.t[2] = z + velocity;
        velocity = projectile->velocity.v[1];
        child = object->child;
        projectile->velocity.v[1] = velocity + 56;
        rotation = (uint16)child->rotation.z;
        child->rotation.z = rotation + 34;
        if (event != NULL && event->val.scalar != 0)
        {
            child = object->child;
            (void)object_update_matrix(child);
        }
        x = object->transform.t[0];
        z = object->transform.t[2];
        height = terrain_height_at(x, z);
        if (height >= object->transform.t[1])
            return 0;
    }
    else if (mode != 3)
    {
        return 0;
    }
    effect = object_create_hierarchy(resource_library[14u], 43, &object_base_type, 8);
    owner_kind = (uint16)object->id;
    effect->kind = 7;
    effect->flags = 0x514;
    effect->id = owner_kind;
    for (i = 0; i < 3; ++i)
        words[i] = object->transform.t[i];
    for (i = 0; i < 3; ++i)
        effect->pos.v[i] = words[i];
    child = effect->child;
    effect->handler = &scatter_blast_handler;
    child->handler = &object_forward_parent_handler;
    child = effect->child;
    child->flags = 0x410;
    (void)object_activate(effect);
    (void)effect_spawn_at(object->transform.t, 27);
    voice = audio_find_voice();
    table = audio_playback.main_bank;
    (void)audio_start_voice_at_point(voice, table, 65, object->transform.t);
    (void)object_remove_with_level_event(object, mode == 0);
    count = game_flow.special_effect_count;
    game_flow.special_effect_count = count - 1;
    return 0xFFFFFFFF;
}

static const OBJECT_HANDLER scatter_projectile_handler = {scatter_projectile_callback};

static uint32 weapon_scatter_callback(OBJECT *weapon, uint32 mode, const OBJECT_EVENT *event)
{
    VEHICLE *owner;
    OBJECT *target, *effect, *shot, *child;
    SCATTER_PROJECTILE *projectile;
    const OBJECT_TEMPLATE *desc;
    uint32 target_coord, object_coord, heading, advance;
    const MATRIX *matrix;
    uint32 owner_kind, words[3], i, row, column, count, voice;
    const SOUND_BANK *bank;
    const RESOURCE *resource;
    uint32 ammo, flags;
    static const uint8 dispatch[15] = {0, 1, 255, 255, 255, 255, 255, 255, 255, 255, 255, 11, 12, 13, 14};
    VECTOR3 relative;
    VECTOR3 query;
    VECTOR3 recoil;
    sint32 angle;
    sint32 yaw;
    sint32 pitch;
    sint32 velocity;
    sint32 dir;
    MATRIX local, world;
    SVECTOR spread = {0};
    FUNCTION_MARKER(0x8003B3C8, "SLUS_005.10");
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
            heading = (uint16)weapon->rotation.y;
            yaw = (sint32)((heading + angle) << 20) >> 20;
            if (yaw < -512)
                yaw = -512;
            else if (yaw > 512)
                yaw = 512;
            angle = ratan2(relative.v[1], relative.v[2]);
            heading = (uint16)weapon->rotation.x;
            pitch = (sint32)((heading - angle) << 20) >> 20;
            if (pitch < -227)
                pitch = -227;
            else if (pitch > 227)
                pitch = 227;
            weapon->rotation.y = yaw;
            weapon->rotation.x = pitch;
            (void)object_update_matrix(weapon);
            return 0;
        case 13:
            return 6;
        case 11:
            owner = (VEHICLE *)event->val.object;
            desc = object_find_template(weapon, 0x8000);
            effect = object_create_hierarchy(resource_library[14u], 2, &object_base_type, 8);
            matrix = object_world_matrix(weapon);
            memset(&local, 0, sizeof(local));
            (void)object_template_matrix(&local, desc);
            (void)CompMatrixLV((MATRIX *)matrix, &local, &world);
            effect->flags = 0x24;
            memcpy(&effect->transform.sdk, &world, sizeof(world));
            effect->handler = &object_animation_release_handler;
            (void)object_register(effect);
            for (column = 0; column < 3; ++column)
            {
                for (row = 0; row < 3; ++row)
                {
                    projectile = (SCATTER_PROJECTILE *)object_create_hierarchy(weapon->resource, 53, &scatter_projectile_type, 8);
                    shot = &projectile->owned.object;
                    spread.vx = (sint32)column * 2048 - 2048;
                    spread.vy = -(sint32)row * 2048;
                    spread.vz = 8192;
                    (void)ApplyMatrixSV(&world, &spread, &spread);
                    child = shot->child;
                    shot->flags = 0x01800084;
                    child->flags = 0x410;
                    owner_kind = (uint16)owner->rigid.object.id;
                    shot->kind = 7;
                    shot->id = owner_kind;
                    for (i = 0; i < 3; ++i)
                        words[i] = world.t[i];
                    for (i = 0; i < 3; ++i)
                        shot->transform.t[i] = words[i];
                    shot->health = 0;
                    shot->handler = &scatter_projectile_handler;
                    velocity = owner->rigid.velocity.v[0];
                    dir = spread.vx;
                    projectile->velocity.v[0] = velocity / 128 + dir;
                    velocity = owner->rigid.velocity.v[1];
                    dir = spread.vy;
                    projectile->velocity.v[1] = velocity / 128 + dir;
                    velocity = owner->rigid.velocity.v[2];
                    dir = spread.vz;
                    projectile->velocity.v[2] = velocity / 128 + dir;
                    object_ref_set(&projectile->owned.owner, shot, &owner->rigid.object);
                    (void)object_register(shot);
                    count = game_flow.special_effect_count;
                    game_flow.special_effect_count = count + 1;
                }
            }
            voice = audio_find_voice();
            bank = audio_playback.main_bank;
            (void)audio_start_voice_at_point(voice, bank, 47, world.t);
            voice = audio_find_voice();
            resource = weapon->resource;
            bank = resource->sound_bank;
            (void)audio_start_effect(voice, bank, 0);
            recoil.v[0] = -8 * local.m[0][2];
            recoil.v[1] = -8 * local.m[1][2];
            recoil.v[2] = -8 * local.m[2][2];
            (void)col_apply_impulse(&owner->rigid, recoil.v, local.t);
            ammo = weapon->health - 1;
            weapon->health = ammo;
            if ((ammo & 0xFFFF) == 0)
                (void)vehicle_remove_equipped_weapon(weapon);
            return owner->rigid.object.id < 0 ? 90 : 180;
        case 12:
            owner = (VEHICLE *)event->val.object;
            if (game_flow.special_effect_count != 0)
                return 0;
            target = owner->target.object;
            matrix_inverse_transform_long(&owner->rigid.object.transform.sdk, target->transform.t, query.v);
            if (query.v[2] - 204801u > 0xF9FFE)
                return 0;
            angle = ratan2(query.v[0], query.v[2]);
            angle = (sint32)((uint32)angle << 20) >> 20;
            if (angle < 0)
                angle = -angle;
            return angle < 341;
        case 14:
            return 0x801F;
        case 1:
            flags = weapon->flags;
            weapon->health = 5;
            weapon->state = 6;
            weapon->flags = flags | 0x4000;
            return 0;
        case 255:
            return 0;
        default:
            return 0;
    }
}

const OBJECT_HANDLER weapon_special_0_handler = {weapon_scatter_callback};
