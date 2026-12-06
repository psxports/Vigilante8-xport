#include <string.h>

#include "game.h"

static sint32 projectile_steering_limit(sint32 val)
{
    if (val < -256)
        return -256;
    if (val > 256)
        return 256;
    return val;
}

static uint32 projectile_carrier_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object;
    OBJECT *target, *effect;
    COLLISION_CONTACT *contact = event != NULL ? event->contact : NULL;
    uint32 flags;
    uint32 velocity_x;
    uint32 velocity_z;
    uint32 pos_x;
    sint32 pos_y;
    uint32 pos_z;
    sint32 raw_error;
    uint32 phase;
    uint32 ticks;
    uint32 timer;
    uint32 voice;
    const SOUND_BANK *table;
    uint32 desired;
    sint32 axis_z;
    sint32 step;
    sint32 ground;
    sint32 trail_rotation;
    MATRIX *matrix;
    FUNCTION_MARKER(0x8003277C, "SLUS_005.10");
    if (mode == 3)
    {
        target = contact->object;
        if (target->kind == 7)
            return 0;
        return projectile_handle_impact(projectile, contact != NULL ? contact->object : NULL, contact != NULL, 26, 55);
    }
    if (mode == 4)
    {
        target = projectile->target.object;
        if (target != NULL)
        {
            flags = target->flags;
            target->flags = flags & 0xFF7FFFFF;
        }
        return 0;
    }
    if (mode != 0)
        return 0;
    desired = object->transform.m[0][2] * 15258 / 4096;
    velocity_x = projectile->velocity.v[0];
    raw_error = desired - velocity_x;
    step = projectile_steering_limit(raw_error / 16);
    axis_z = object->transform.m[2][2];
    velocity_x += step;
    projectile->velocity.v[0] = velocity_x;
    pos_x = object->pos.x;
    object->pos.x = pos_x + velocity_x;
    desired = axis_z * 15258 / 4096;
    velocity_z = projectile->velocity.v[2];
    raw_error = desired - velocity_z;
    step = projectile_steering_limit(raw_error / 16);
    pos_x = object->pos.x;
    pos_z = object->pos.z;
    velocity_z += step;
    projectile->velocity.v[2] = velocity_z;
    pos_z += velocity_z;
    object->pos.z = pos_z;
    ground = terrain_height_at(pos_x, pos_z);
    pos_y = object->pos.y;
    if (ground < pos_y)
    {
        voice = audio_find_voice();
        table = audio_playback.main_bank;
        audio_play_at_point(voice, table, 55, object->pos.v);
        effect_spawn_at(object->pos.v, 12);
        object_remove_with_level_event(object, 1);
        return 0xFFFFFFFF;
    }
    pos_x = object->pos.x;
    pos_y = object->pos.y;
    pos_z = object->pos.z;
    object->transform.t[0] = pos_x;
    object->transform.t[1] = pos_y;
    object->transform.t[2] = pos_z;
    matrix_rotate_axes(&object->transform.sdk, 0, 256, 0);
    phase = object->phase;
    ticks = game_clock.sim_tick;
    if (((ticks - phase) & 31) == 0)
    {
        matrix = &object->transform.sdk;
        MatrixNormal(matrix, matrix);
    }
    if ((projectile->timer[0] & 3) == 0)
    {
        effect = effect_spawn_at(object->pos.v, 18);
        flags = effect->flags;
        effect->flags = flags | 1024;
        trail_rotation = (sint16)projectile->timer[0] * 96;
        effect->rotation.z = trail_rotation;
        object_update_matrix(effect);
    }
    target = projectile->target.object;
    pos_x = object->pos.x;
    pos_y = object->pos.y;
    pos_z = object->pos.z;
    if (target != NULL)
    {
        target->pos.x = pos_x;
        target->pos.y = pos_y;
        target->pos.z = pos_z;
    }
    timer = projectile->timer[0] - 1;
    projectile->timer[0] = timer;
    if ((timer & 65535) != 0)
        return 0;
    voice = audio_find_voice();
    table = audio_playback.main_bank;
    audio_play_at_point(voice, table, 55, object->pos.v);
    effect_spawn_at(object->pos.v, 26);
    object_remove_registered(object);
    return 0xFFFFFFFF;
}

const OBJECT_HANDLER projectile_carrier_handler = {projectile_carrier_callback};

static uint32 projectile_homing_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object;
    COLLISION_CONTACT *contact = event != NULL ? event->contact : NULL;
    OBJECT *target, *effect;
    uint32 flags, voice, timer, phase, ticks;
    const SOUND_BANK *table;
    uint32 velocity_x, velocity_y, velocity_z, pos_x, pos_y, pos_z;
    sint32 raw_error;
    uint32 target_coord;
    uint32 absolute_x;
    uint32 absolute_z;
    sint32 axis_y;
    sint32 axis_z;
    uint32 desired;
    sint32 step_x;
    sint32 step_y;
    sint32 step_z;
    sint32 ground;
    sint32 clearance;
    VECTOR3 relative;
    sint32 half_height;
    sint32 angle;
    sint32 pitch;
    sint32 yaw;
    sint32 trail_rotation;
    sint64 product;
    MATRIX *matrix, *effect_matrix;
    FUNCTION_MARKER(0x800321C0, "SLUS_005.10");
    if (mode == 3)
    {
        if ((match_state.cheats & 1024) == 0)
            return projectile_handle_impact(projectile, contact != NULL ? contact->object : NULL, contact != NULL, 26, 55);
        effect = effect_ground_at(object->pos.v, 46, 40);
        effect->rotation.x = 2048;
        effect->rotation.y = 0;
        effect->rotation.z = 0;
        object_update_matrix(effect);
        matrix = &object->transform.sdk;
        effect_matrix = &effect->transform.sdk;
        MulMatrix2(matrix, effect_matrix);
        voice = audio_find_voice();
        table = audio_playback.main_bank;
        audio_play_at_point(voice, table, 54, object->pos.v);
        object_remove_registered(object);
        return 0xFFFFFFFF;
    }
    if (mode == 4)
    {
        if ((object->flags & 0x10000) != 0)
        {
            target = projectile->target.object;
            if (target != NULL)
            {
                flags = target->flags;
                target->flags = flags & 0xFF7FFFFF;
            }
        }
        return 0;
    }
    if (mode == 9)
    {
        target = projectile->target.object;
        if (target == (event != NULL ? event->val.object : NULL))
            object_ref_set(&projectile->target, object, projectile->owned.owner.object);
        return 0;
    }
    if (mode != 0)
        return 0;
    desired = object->transform.m[0][2] * 15258 / 4096;
    velocity_x = projectile->velocity.v[0];
    raw_error = desired - velocity_x;
    step_x = projectile_steering_limit(raw_error / 16);
    axis_y = object->transform.m[1][2];
    velocity_x = projectile->velocity.v[0];
    desired = axis_y * 15258 / 4096;
    projectile->velocity.v[0] = velocity_x + step_x;
    velocity_y = projectile->velocity.v[1];
    raw_error = desired - velocity_y;
    step_y = raw_error / 8;
    axis_z = object->transform.m[2][2];
    projectile->velocity.v[1] = velocity_y + step_y;
    desired = axis_z * 15258 / 4096;
    velocity_z = projectile->velocity.v[2];
    raw_error = desired - velocity_z;
    step_z = projectile_steering_limit(raw_error / 16);
    velocity_z = projectile->velocity.v[2];
    pos_x = object->pos.x;
    velocity_x = projectile->velocity.v[0];
    projectile->velocity.v[2] = velocity_z + step_z;
    object->pos.x = pos_x + velocity_x;
    pos_y = object->pos.y;
    velocity_y = projectile->velocity.v[1];
    pos_z = object->pos.z;
    object->pos.y = pos_y + velocity_y;
    velocity_z = projectile->velocity.v[2];
    object->pos.z = pos_z + velocity_z;
    pos_x = object->pos.x;
    pos_z = object->pos.z;
    ground = terrain_height_at(pos_x, pos_z);
    pos_y = object->pos.y;
    if (ground < (sint32)pos_y)
    {
        if ((match_state.cheats & 1024) != 0)
        {
            effect = effect_ground_at(object->pos.v, 46, 40);
            object_align_ground(effect, effect->pos.v, &effect->transform.sdk);
            voice = audio_find_voice();
            table = audio_playback.main_bank;
            audio_play_at_point(voice, table, 54, object->pos.v);
        }
        else
        {
            voice = audio_find_voice();
            table = audio_playback.main_bank;
            audio_play_at_point(voice, table, 55, object->pos.v);
            effect_spawn_at(object->pos.v, 12);
        }
        object_remove_with_level_event(object, 1);
        return 0xFFFFFFFF;
    }
    pos_x = object->pos.x;
    pos_y = object->pos.y;
    pos_z = object->pos.z;
    object->transform.t[0] = pos_x;
    object->transform.t[1] = pos_y;
    object->transform.t[2] = pos_z;
    target = projectile->target.object;
    if (target != NULL)
    {
        pos_x = object->pos.x;
        target_coord = target->pos.x;
        relative.v[0] = target_coord - pos_x;
        target = projectile->target.object;
        pos_y = object->pos.y;
        target_coord = target->pos.y;
        XASSERT(target->shape.recs != NULL && target->shape.bytes >= 12u);
        if (target->shape.recs == NULL || target->shape.bytes < 12u)
            game_fatal("Missing homing target collision data");
        memcpy(&half_height, (const uint8 *)target->shape.recs + 8, sizeof(half_height));
        half_height /= 2;
        relative.v[1] = target_coord - pos_y + half_height;
        target = projectile->target.object;
        pos_z = object->pos.z;
        target_coord = target->pos.z;
        relative.v[2] = target_coord - pos_z;
        velocity_x = projectile->velocity.v[0];
        pos_x = object->pos.x;
        velocity_z = projectile->velocity.v[2];
        pos_z = object->pos.z;
        ground = terrain_height_at(pos_x + (velocity_x << 4), pos_z + (velocity_z << 4));
        pos_y = object->pos.y;
        clearance = ground - (pos_y + 20480);
        if (clearance < relative.v[1])
        {
            absolute_z = relative.v[2];
            if (relative.v[2] < 0)
                absolute_z = -absolute_z;
            absolute_x = relative.v[0];
            if (relative.v[0] < 0)
                absolute_x = -absolute_x;
            product = (sint64)clearance * relative.v[2];
            if ((sint32)absolute_x >= (sint32)absolute_z)
                product = (sint64)clearance * relative.v[0];
            relative.v[1] = (uint32)__divdi3PSX(product, ((sint64)relative.v[2]));
        }
        matrix_inverse_rotate_long(&object->transform.sdk, relative.v, relative.v);
        angle = ratan2(0u - relative.v[1], relative.v[2]);
        pitch = projectile_steering_limit(angle);
        yaw = relative.v[0] > 0 ? 256 : -256;
        matrix_rotate_axes(&object->transform.sdk, pitch, yaw, 0);
    }
    phase = object->phase;
    ticks = game_clock.sim_tick;
    if (((ticks - phase) & 31) == 0)
    {
        matrix = &object->transform.sdk;
        MatrixNormal(matrix, matrix);
    }
    if ((projectile->timer[0] & 3) == 0)
    {
        effect = effect_spawn_at(object->pos.v, 9);
        flags = effect->flags;
        effect->flags = flags | 1024;
        trail_rotation = (sint16)projectile->timer[0] * 96;
        effect->rotation.z = trail_rotation;
        object_update_matrix(effect);
    }
    timer = projectile->timer[0] - 1;
    projectile->timer[0] = timer;
    if ((timer & 65535) != 0)
        return 0;
    voice = audio_find_voice();
    table = audio_playback.main_bank;
    audio_play_at_point(voice, table, 55, object->pos.v);
    effect_spawn_at(object->pos.v, 26);
    object_remove_registered(object);
    return 0xFFFFFFFF;
}

const OBJECT_HANDLER projectile_homing_handler = {projectile_homing_callback};
