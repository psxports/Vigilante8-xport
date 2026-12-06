#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "weapon.h"

typedef struct CRITTER_PROJECTILE
{
    OWNED_PROJECTILE owned;
    OBJECT_REF target;
    sint32 target_id;
    VECTOR3 velocity;
    NAV_PATH_STATE navigation;
} CRITTER_PROJECTILE;

static const VECTOR3 critter_recoil = {.v = {0, 65536, 0}};

static void critter_release(OBJECT *object)
{
    CRITTER_PROJECTILE *projectile = (CRITTER_PROJECTILE *)object;
    navigation_release_path(&projectile->navigation);
}

static const OBJECT_TYPE critter_type = {sizeof(CRITTER_PROJECTILE), critter_release};

static void critter_extract_rotation(const MATRIX *src, TEMPLATE_ROTATION *output)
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
    angle = matrix_get_roll(&matrix);
    output->z = angle;
}

static void critter_update_rotation(OBJECT *object)
{
    SVECTOR rotation = {object->rotation.x, object->rotation.y, object->rotation.z, 0};
    FUNCTION_MARKER(0x8001D6E0, "SLUS_005.10");
    RotMatrixYXZ(&rotation, &object->transform.sdk);
}

static uint32 critter_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 object_z, path_coord_x, path_coord_z, target_x, target_z;
    CRITTER_PROJECTILE *projectile = (CRITTER_PROJECTILE *)object;
    OBJECT *target, *effect;
    COLLISION_CONTACT *contact = event != NULL ? event->contact : NULL;
    COLLISION_RESULT *resolved;
    uint32 velocity_y, pos, velocity_x, velocity_z, z, offset, flags;
    uint32 object_x1;
    uint32 object_x0;
    uint32 difference;
    sint32 mag;
    uint32 path_x;
    uint32 path_z;
    uint32 heading;
    NAV_PATH_POINT *path;
    uint32 product_x;
    uint32 product_y;
    uint32 product_z;
    sint32 sum;
    uint32 point_x;
    uint32 voice;
    const RESOURCE *resource;
    const SOUND_BANK *bank;
    uint32 pitch, roll, trig_phase0, trig_phase1, contact_kind, is_far;
    sint32 height;
    sint32 yaw;
    sint32 adjust;
    sint32 signed_roll;
    sint32 n_x;
    uint32 n_y;
    sint32 n_z;
    sint32 impulse;
    sint32 duration;
    sint16 n[4];
    VECTOR3 point;
    FUNCTION_MARKER(0x8003A084, "SLUS_005.10");
    if (mode == 0)
    {
        velocity_y = projectile->velocity.v[1];
        pos = object->transform.t[0];
        velocity_x = projectile->velocity.v[0];
        projectile->velocity.v[1] = velocity_y + 56;
        object->transform.t[0] = pos + velocity_x;
        pos = object->transform.t[1];
        velocity_y = projectile->velocity.v[1];
        z = object->transform.t[2];
        object->transform.t[1] = pos + velocity_y;
        velocity_z = projectile->velocity.v[2];
        object->transform.t[2] = z + velocity_z;
        height = object_ground_height(object, object->transform.t, n, NULL);
        offset = object->extent;
        pos = object->transform.t[1];
        if ((sint32)(height - offset) < (sint32)pos)
        {
            flags = object->flags;
            if ((flags & 1) == 0)
                goto explode;
            target = projectile->target.object;
            if (target == NULL)
                goto explode;
            object_x0 = object->transform.t[0];
            target_x = target->pos.x;
            difference = target_x - object_x0;
            mag = (sint32)difference < 0 ? -difference : difference;
            is_far = mag > 0x27FFF;
            if (!is_far)
            {
                target_z = target->pos.z;
                object_z = object->transform.t[2];
                difference = target_z - object_z;
                mag = (sint32)difference < 0 ? -difference : difference;
                is_far = mag > 0x27FFF;
            }
            if (!is_far)
                goto explode;
            if (object_list_find(&object_active, target) == 0)
                goto explode;
            target = projectile->target.object;
            path = navigation_find_path(object->transform.t, target->pos.v, 0x113A0, 0);
            if (path != 0)
            {
                path_coord_x = path->x;
                path_coord_z = path->z;
                path_x = path_coord_x << 16;
                path_z = path_coord_z << 16;
                free(path);
            }
            else
            {
                target = projectile->target.object;
                path_x = target->pos.x;
                path_z = target->pos.z;
            }
            object_x1 = object->transform.t[0];
            object_z = object->transform.t[2];
            yaw = ratan2((path_x - object_x1), (path_z - object_z));
            offset = object->extent;
            object->rotation.y = yaw;
            velocity_x = projectile->velocity.v[0];
            object->transform.t[1] = height - offset;
            n_x = n[0];
            product_x = n_x * velocity_x;
            n_z = n[2];
            velocity_z = projectile->velocity.v[2];
            product_z = n_z * velocity_z;
            sum = product_x + product_z;
            point_x = object->transform.t[0];
            projectile->velocity.v[1] = (sum / 4096) - 512;
            point.v[0] = point_x;
            point.v[1] = height;
            point.v[2] = object->transform.t[2];
            (void)effect_spawn_at(point.v, 31);
            voice = audio_find_voice();
            resource = object->resource;
            bank = resource->sound_bank;
            audio_play_at_point(voice, bank, 0, point.v);
        }
        pitch = (uint16)object->rotation.x;
        signed_roll = object->rotation.z;
        object->rotation.x = pitch + 136;
        adjust = 1024 - signed_roll;
        if (adjust < -34)
            adjust = -34;
        else if (adjust > 34)
            adjust = 34;
        roll = (uint16)object->rotation.z;
        object->rotation.z = roll + adjust;
        critter_update_rotation(object);
        heading = (uint16)object->rotation.y;
        trig_phase0 = heading & 0xFFF;
        n_x = (sint16)rsin(trig_phase0);
        heading = (uint16)object->rotation.y;
        trig_phase1 = heading & 0xFFF;
        projectile->velocity.v[0] = n_x * 2;
        n_z = (sint16)rcos(trig_phase1);
        projectile->velocity.v[2] = n_z * 2;
        return 0;
    }
    if (mode == 3)
    {
        target = contact->object;
        contact_kind = target->kind;
        if (contact_kind == 2)
        {
            goto explode;
        }
        if (contact_kind == 3)
            return 0;
        (void)col_resolve_contact(object, contact);
        resolved = &contact->result;
        n_x = resolved->world_n.vx;
        velocity_x = projectile->velocity.v[0];
        product_x = velocity_x * n_x;
        n_y = resolved->world_n.vy;
        velocity_y = projectile->velocity.v[1];
        product_y = velocity_y * n_y;
        n_z = resolved->world_n.vz;
        velocity_z = projectile->velocity.v[2];
        product_z = velocity_z * n_z;
        sum = product_x + product_y + product_z;
        impulse = sum / 2048;
        if (impulse >= 0)
            return 0;
        product_x = impulse * (uint32)n_x;
        projectile->velocity.v[0] = velocity_x - (sint32)product_x / 4096;
        n_y = resolved->world_n.vy;
        product_y = impulse * n_y;
        velocity_y = projectile->velocity.v[1];
        projectile->velocity.v[1] = velocity_y - (sint32)product_y / 4096;
        n_z = resolved->world_n.vz;
        product_z = impulse * (uint32)n_z;
        velocity_z = projectile->velocity.v[2];
        projectile->velocity.v[2] = velocity_z - (sint32)product_z / 4096;
        voice = audio_find_voice();
        bank = audio_playback.main_bank;
        audio_play_at_point(voice, bank, 0, object->transform.t);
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

explode:
    duration = (mode == 3 ? contact->object->id < 0 : (sint32)game_clock.frame_count < 0) ? 250 : 100;
    effect = effect_ground_at(object->transform.t, 39, duration);
    (void)object_align_ground(effect, effect->pos.v, &effect->transform.sdk);
    flags = effect->flags;
    effect->flags = flags | 0x10;
    (void)effect_spawn_at(object->transform.t, 0);
    (void)effect_flash_at(object->transform.t, 0x080000FF);
    voice = audio_find_voice();
    bank = audio_playback.main_bank;
    audio_play_at_point(voice, bank, 57, object->transform.t);
    (void)object_remove_registered(object);
    return 0xFFFFFFFF;
}

static const OBJECT_HANDLER critter_handler = {critter_callback};

static uint32 weapon_critter_callback(OBJECT *weapon, uint32 mode, const OBJECT_EVENT *event)
{
    VEHICLE *owner;
    CRITTER_PROJECTILE *projectile;
    OBJECT *src, *created, *tracked, *detached, *target, *incoming;
    RESOURCE *asset;
    const SOUND_BANK *table;
    VECTOR3 src_pos, dst_pos;
    uint32 ammo, kind, owner_kind;
    const MATRIX *matrix;
    uint32 words[3], i, voice, flags;
    sint32 desired_kind, velocity, dir, basis, distance, tracked_tag;
    static const uint8 dispatch[16] = {0, 1, 255, 255, 255, 255, 255, 255, 255, 255, 255, 11, 12, 13, 14, 15};
    FUNCTION_MARKER(0x8003A56C, "SLUS_005.10");
    if (mode >= 16)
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
            ammo = weapon->health;
            src = weapon->child;
            desired_kind = 3 - (sint32)ammo;
            if (desired_kind < 0)
                desired_kind = 0;
            while (src->id != desired_kind)
                src = src->next;
            asset = src->resource;
            kind = src->template_idx;
            created = object_create_hierarchy(asset, kind, &critter_type, 0);
            projectile = (CRITTER_PROJECTILE *)created;
            owner_kind = (uint16)owner->rigid.object.id;
            created->id = owner_kind;
            matrix = object_world_matrix(src);
            memcpy(&created->transform.sdk, matrix, sizeof(created->transform.sdk));
            critter_extract_rotation(&created->transform.sdk, &created->rotation);
            for (i = 0; i < 3; ++i)
                words[i] = created->transform.t[i];
            for (i = 0; i < 3; ++i)
                created->pos.v[i] = words[i];
            created->kind = 7;
            created->flags = 0x01800080;
            created->health = 0;
            created->handler = &critter_handler;
            for (i = 0; i < 3; ++i)
            {
                velocity = owner->rigid.velocity.v[i];
                dir = created->transform.m[i][1];
                basis = created->transform.m[i][0];
                projectile->velocity.v[i] = velocity / 128 - (1750 * dir) / 4096 + (800 * basis) / 4096;
            }
            object_ref_set(&projectile->owned.owner, created, &owner->rigid.object);
            tracked = owner->target.object;
            if (tracked == 0)
                tracked = &owner->rigid.object;
            object_ref_set(&projectile->target, created, tracked);
            tracked_tag = tracked->id;
            projectile->target_id = tracked_tag;
            (void)object_activate(created);
            (void)object_schedule(created, 1800);
            (void)col_apply_impulse(&owner->rigid, critter_recoil.v, src->pos.v);
            voice = audio_find_voice();
            table = audio_playback.main_bank;
            (void)audio_start_voice_at_point(voice, table, 20, created->pos.v);
            voice = audio_find_voice();
            asset = weapon->resource;
            table = asset->sound_bank;
            (void)audio_start_effect(voice, table, 1);
            if (weapon->health < 4)
            {
                detached = object_detach(src);
                (void)object_destroy_tree(detached);
            }
            ammo = weapon->health - 1;
            weapon->health = ammo;
            if ((ammo & 0xFFFF) == 0)
                (void)vehicle_remove_equipped_weapon(weapon);
            return owner->rigid.object.id < 0 ? 180 : 240;
        case 15:
            incoming = event->val.object;
            src = incoming->child;
            detached = object_detach(src);
            ammo = weapon->health;
            desired_kind = 2 - (sint32)ammo;
            if (desired_kind < 0)
                desired_kind = 0;
            detached->health = desired_kind;
            (void)object_prepend_child(weapon, detached);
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
            flags = weapon->flags;
            weapon->health = 3;
            weapon->state = 6;
            weapon->flags = flags | 0x4000;
            return 0;
        case 255:
            return 0;
        default:
            game_fatal("Invalid critter weapon mode");
    }
}

const OBJECT_HANDLER weapon_special_5_handler = {weapon_critter_callback};
