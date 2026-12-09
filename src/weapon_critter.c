#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "weapon.h"

typedef struct CRITTER_PROJECTILE
{
    OWNED_PROJECTILE owned;
    OBJECT_REF target;
    sint32 target_id;
    VECTOR3 vel;
    NAV_PATH_STATE navigation;
} CRITTER_PROJECTILE;

static const VECTOR3 critter_recoil = {
    .v = {0, 65536, 0}
};

static void critter_release(OBJECT *object)
{
    navigation_release_path(&((CRITTER_PROJECTILE *)object)->navigation);
}

static const OBJECT_TYPE critter_type = {sizeof(CRITTER_PROJECTILE), critter_release};

static void critter_extract_rot(const MATRIX *src, SVECTOR3 *output)
{
    MATRIX matrix;
    sint32 angle;
    FUNCTION_MARKER(0x80016CEC, "SLUS_005.10");
    matrix = *src;
    angle = matrix_get_yaw(&matrix);
    output->y = angle;
    RotMatrixY(-angle, &matrix);
    angle = matrix_get_pitch(&matrix);
    output->x = angle;
    RotMatrixX(-angle, &matrix);
    output->z = matrix_get_roll(&matrix);
}

static void critter_update_rot(OBJECT *object)
{
    SVECTOR rot = {object->rot.x, object->rot.y, object->rot.z, 0};
    FUNCTION_MARKER(0x8001D6E0, "SLUS_005.10");
    RotMatrixYXZ(&rot, &object->matrix);
}

static sint32 critter_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    CRITTER_PROJECTILE *projectile = (CRITTER_PROJECTILE *)object;
    OBJECT *target, *effect;
    COLLISION_CONTACT *contact = event != NULL ? event->contact : NULL;
    COLLISION_RESULT *resolved;
    uint32 difference;
    uint32 path_x;
    uint32 path_z;
    NAV_PATH_POINT *path;
    uint32 voice;
    const RESOURCE *res;
    const SOUND_BANK *bank;
    uint32 is_far;
    sint32 height;
    sint32 adjust;
    sint32 impulse;
    sint16 n[4];
    VECTOR3 point;
    FUNCTION_MARKER(0x8003A084, "SLUS_005.10");
    if (mode == 0)
    {
        projectile->vel.y += 56;
        object->matrix.t[0] += projectile->vel.x;
        object->matrix.t[1] += projectile->vel.y;
        object->matrix.t[2] += projectile->vel.z;
        height = object_ground_height(object, object->matrix.t, n, NULL);
        if ((sint32)(height - object->extent) < object->matrix.t[1])
        {
            if ((object->flags & 1) == 0)
                goto explode;
            target = projectile->target.object;
            if (target == NULL)
                goto explode;
            difference = target->pos.x - object->matrix.t[0];
            is_far = (sint32)((sint32)difference < 0 ? (0 - difference) : difference) > 0x27FFF;
            if (!is_far)
            {
                difference = target->pos.z - object->matrix.t[2];
                is_far = (sint32)((sint32)difference < 0 ? (0 - difference) : difference) > 0x27FFF;
            }
            if (!is_far)
                goto explode;
            if (object_list_find(&object_active, target) == 0)
                goto explode;
            path = navigation_find_path(object->matrix.t, projectile->target.object->pos.v);
            if (path != 0)
            {
                path_x = (uint32)path->x << 16;
                path_z = (uint32)path->z << 16;
                free(path);
            }
            else
            {
                target = projectile->target.object;
                path_x = target->pos.x;
                path_z = target->pos.z;
            }
            object->rot.y = ratan2(path_x - object->matrix.t[0], path_z - object->matrix.t[2]);
            object->matrix.t[1] = height - object->extent;
            projectile->vel.y = (n[0] * projectile->vel.x + n[2] * projectile->vel.z) / 4096 - 512;
            point.x = object->matrix.t[0];
            point.y = height;
            point.z = object->matrix.t[2];
            effect_spawn_at(point.v, 31);
            voice = audio_find_voice();
            res = object->res;
            bank = res->sound_bank;
            audio_play_at_point(voice, bank, 0, point.v);
        }
        object->rot.x += 136;
        adjust = 1024 - object->rot.z;
        if (adjust < -34)
            adjust = -34;
        else if (adjust > 34)
            adjust = 34;
        object->rot.z = (uint32)object->rot.z + adjust;
        critter_update_rot(object);
        projectile->vel.x = ((sint16)rsin(((uint16)object->rot.y) & 0xFFF)) * 2;
        projectile->vel.z = ((sint16)rcos(((uint16)object->rot.y) & 0xFFF)) * 2;
        return 0;
    }
    if (mode == 3)
    {
        if ((uint32)contact->object->kind == 2)
        {
            goto explode;
        }
        if ((uint32)contact->object->kind == 3)
            return 0;
        col_resolve_contact(object, contact);
        resolved = &contact->result;
        impulse = (projectile->vel.x * resolved->world_n.vx + projectile->vel.y * resolved->world_n.vy + projectile->vel.z * resolved->world_n.vz) / 2048;
        if (impulse >= 0)
            return 0;
        projectile->vel.x -= impulse * resolved->world_n.vx / 4096;
        projectile->vel.y -= impulse * resolved->world_n.vy / 4096;
        projectile->vel.z -= impulse * resolved->world_n.vz / 4096;
        voice = audio_find_voice();
        bank = audio_playback.main_bank;
        audio_play_at_point(voice, bank, 0, object->matrix.t);
        return 0;
    }
    if (mode == 9)
    {
        if (projectile->target.object == (event != NULL ? event->val.object : NULL))
        {
            object_ref_set(&projectile->target, object, projectile->owned.owner.object);
        }
    }
    else if (mode == 4)
    {
        navigation_release_path(&projectile->navigation);
    }
    return 0;

explode:;
    effect = effect_ground_at(object->matrix.t, 39, ((mode == 3 ? contact->object->id < 0 : (sint32)game_clock.frame_count < 0) ? 250 : 100));
    object_align_ground(effect, effect->pos.v, &effect->matrix);
    effect->flags |= 0x10;
    effect_spawn_at(object->matrix.t, 0);
    effect_flash_at(object->matrix.t, 0x080000FF);
    voice = audio_find_voice();
    bank = audio_playback.main_bank;
    audio_play_at_point(voice, bank, 57, object->matrix.t);
    object_remove_registered(object);
    return -1;
}

static const OBJECT_HANDLER critter_handler = {critter_callback};

static sint32 weapon_critter_callback(OBJECT *weapon, uint32 mode, const OBJECT_EVENT *event)
{
    VEHICLE *owner;
    CRITTER_PROJECTILE *projectile;
    OBJECT *src, *created, *tracked, *detached, *target, *incoming;
    const SOUND_BANK *table;
    VECTOR3 src_pos, dst_pos;
    const MATRIX *matrix;
    uint32 i, voice;
    sint32 desired_kind, vel, dir, basis, distance;
    FUNCTION_MARKER(0x8003A56C, "SLUS_005.10");
    switch (mode)
    {
        case 0:
            weapon_update_mount(weapon, event == NULL || (event->val_kind == OBJECT_EVENT_OBJECT ? event->val.object == NULL : event->val.scalar <= 0x80000000));
            return 0;
        case 13:
            return 6;
        case 11:
            owner = (VEHICLE *)event->val.object;
            src = weapon->child;
            desired_kind = 3 - weapon->counter;
            if (desired_kind < 0)
                desired_kind = 0;
            while (src->id != desired_kind)
            {
                src = src->next;
            }
            created = object_create_hierarchy(src->res, src->tpl, &critter_type, 0);
            projectile = (CRITTER_PROJECTILE *)created;
            created->id = owner->rigid.object.id;
            matrix = object_world_matrix(src);
            memcpy(&created->matrix, matrix, sizeof(created->matrix));
            critter_extract_rot(&created->matrix, &created->rot);
            created->pos.x = created->matrix.t[0];
            created->pos.y = created->matrix.t[1];
            created->pos.z = created->matrix.t[2];
            created->kind = 7;
            created->flags = 0x01800080;
            created->counter = 0;
            created->handler = &critter_handler;
            for (i = 0; i < 3; ++i)
            {
                vel = owner->rigid.vel.v[i];
                dir = created->matrix.m[i][1];
                basis = created->matrix.m[i][0];
                projectile->vel.v[i] = vel / 128 - 1750 * dir / 4096 + 800 * basis / 4096;
            }
            object_ref_set(&projectile->owned.owner, created, &owner->rigid.object);
            tracked = owner->target.object;
            if (tracked == 0)
                tracked = &owner->rigid.object;
            object_ref_set(&projectile->target, created, tracked);
            projectile->target_id = tracked->id;
            object_activate(created);
            object_schedule(created, 1800);
            col_apply_impulse(&owner->rigid, critter_recoil.v, src->pos.v);
            voice = audio_find_voice();
            table = audio_playback.main_bank;
            audio_start_voice_at_point(voice, table, 20, created->pos.v);
            voice = audio_find_voice();
            table = weapon->res->sound_bank;
            audio_start_effect(voice, table, 1);
            if (weapon->counter < 4)
            {
                object_destroy_tree(object_detach(src));
            }
            --weapon->counter;
            if (weapon->counter == 0)
                vehicle_remove_equipped_weapon(weapon);
            return owner->rigid.object.id < 0 ? 180 : 240;
        case 15:
            incoming = event->val.object;
            detached = object_detach(incoming->child);
            desired_kind = 2 - weapon->counter;
            if (desired_kind < 0)
                desired_kind = 0;
            detached->counter = desired_kind;
            object_prepend_child(weapon, detached);
            return 0;
        case 12:
            owner = (VEHICLE *)event->val.object;
            if (game_flow.special_effect_count != 0)
                return 0;
            target = owner->target.object;
            XASSERT(target != NULL);
            src_pos = owner->rigid.object.pos;
            dst_pos = target->pos;
            distance = vector_distance(&src_pos, &dst_pos);
            return distance > 0xFA000 && distance <= 0x3E7FFF;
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

const OBJECT_HANDLER weapon_special_5_handler = {weapon_critter_callback};
