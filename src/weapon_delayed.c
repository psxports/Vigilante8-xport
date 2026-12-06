#include <string.h>

#include "game.h"
#include "weapon.h"

static uint32 delayed_trail_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object;
    uint32 pos;
    uint32 velocity;
    uint32 z;
    sint32 product;
    sint32 y_product;
    sint32 z_product;
    uint32 angle;
    uint32 spin;
    FUNCTION_MARKER(0x80039274, "SLUS_005.10");
    if (mode == 0)
    {
        pos = object->pos.x;
        velocity = projectile->velocity.v[0];
        object->pos.x = pos + velocity;
        pos = object->pos.y;
        velocity = projectile->velocity.v[1];
        z = object->pos.z;
        object->pos.y = pos + velocity;
        velocity = projectile->velocity.v[2];
        object->pos.z = z + velocity;
        velocity = projectile->velocity.v[0];
        product = velocity * 3968;
        projectile->velocity.v[0] = product >> 12;
        velocity = projectile->velocity.v[1];
        y_product = velocity * 3968;
        velocity = projectile->velocity.v[2];
        z_product = velocity * 3968;
        projectile->velocity.v[1] = y_product >> 12;
        projectile->velocity.v[2] = z_product >> 12;
        angle = (uint16)object->rotation.z;
        spin = projectile->timer[1];
        object->rotation.z = angle + spin;
        object_update_matrix(object);
    }
    else if (mode == 5)
    {
        object_remove_registered(object);
        return 0xFFFFFFFF;
    }
    return 0;
}

static const OBJECT_HANDLER delayed_trail_handler = {delayed_trail_callback};

static uint32 delayed_projectile_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object, *copy;
    OBJECT *parent, *weapon, *child, *target;
    VEHICLE *owner;
    uint32 timer, words[3], grp, i;
    const MATRIX *matrix;
    uint32 pos;
    uint32 velocity;
    uint32 z;
    uint32 target_coord;
    uint32 object_coord;
    sint32 difference;
    uint32 desired;
    uint32 phase, phase_count, random, active_count, owner_kind, horizontal_x, horizontal_z;
    sint32 delay;
    sint32 tick;
    sint32 dir;
    sint32 next_dir;
    sint32 pitch;
    sint32 yaw;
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
    delay = (sint16)projectile->timer[1];
    timer = projectile->timer[1];
    if (delay != 0)
    {
        timer -= 1;
        projectile->timer[1] = timer;
        if ((timer & 0xFFFF) != 0)
            return 0;
        parent = object_parent(object);
        weapon = object_parent(parent);
        owner = (VEHICLE *)object_parent(weapon);
        child = object_create_hierarchy(object->resource, 58, &object_base_type, 8);
        matrix = object_world_matrix(object);
        memcpy(&object->transform.sdk, matrix, sizeof(object->transform.sdk));
        for (i = 0; i < 3; ++i)
            words[i] = object->transform.t[i];
        for (i = 0; i < 3; ++i)
            object->pos.v[i] = words[i];
        owner_kind = owner->rigid.object.id;
        object->id = owner_kind;
        projectile->velocity.v[0] = owner->rigid.velocity.v[0] / 128;
        projectile->velocity.v[1] = owner->rigid.velocity.v[1] / 128;
        projectile->velocity.v[2] = owner->rigid.velocity.v[2] / 128;
        object_ref_set(&projectile->target, object, owner->target.object);
        (void)object_detach(object);
        (void)matrix_set_identity(&child->transform.sdk);
        (void)object_prepend_child(object, child);
        (void)object_enable_animation(object);
        (void)object_list_add(&object_active, object);
        if (weapon->health == 0)
            (void)vehicle_remove_equipped_weapon(weapon);
        return 0;
    }
    pos = object->pos.x;
    velocity = projectile->velocity.v[0];
    object->pos.x = pos + velocity;
    pos = object->pos.y;
    velocity = projectile->velocity.v[1];
    z = object->pos.z;
    object->pos.y = pos + velocity;
    velocity = projectile->velocity.v[2];
    object->pos.z = z + velocity;
    for (i = 0; i < 3; ++i)
        words[i] = object->pos.v[i];
    for (i = 0; i < 3; ++i)
        object->transform.t[i] = words[i];
    timer = projectile->timer[0] + 1;
    projectile->timer[0] = timer;
    if ((timer & 3) == 0)
    {
        child = object_create_hierarchy(resource_library[14u], 19, &projectile_type, 8);
        copy = (PROJECTILE *)child;
        child->kind = 4;
        child->flags = 0x4B4;
        for (i = 0; i < 3; ++i)
            words[i] = object->pos.v[i];
        for (i = 0; i < 3; ++i)
            child->pos.v[i] = words[i];
        child->handler = &delayed_trail_handler;
        tick = (sint16)projectile->timer[0];
        child->rotation.z = tick * 96;
        dir = object->transform.m[0][2];
        copy->velocity.v[0] = -dir;
        dir = object->transform.m[1][2];
        copy->velocity.v[1] = -dir;
        dir = object->transform.m[2][2];
        copy->velocity.v[2] = -dir;
        (void)object_activate(child);
    }
    if ((sint16)projectile->timer[0] >= 9)
    {
        velocity = projectile->velocity.v[1] + 56u;
        projectile->velocity.v[1] = (sint32)velocity < 0 ? velocity : 0;
    }
    if ((sint16)projectile->timer[0] < 30)
    {
        dir = object->transform.m[0][2];
        next_dir = object->transform.m[1][2];
        velocity = projectile->velocity.v[0];
        projectile->velocity.v[0] = velocity + (224 * dir) / 4096;
        dir = object->transform.m[2][2];
        velocity = projectile->velocity.v[1];
        projectile->velocity.v[1] = velocity + (224 * next_dir) / 4096;
        velocity = projectile->velocity.v[2];
        projectile->velocity.v[2] = velocity + (224 * dir) / 4096;
        return 0;
    }
    target = projectile->target.object;
    if (target != NULL)
    {
        dir = target->transform.m[0][2];
        target_coord = target->pos.x;
        object_coord = object->transform.t[0];
        relative.v[0] = target_coord + ((uint32)dir << 5) - object_coord;
        object_coord = object->transform.t[1];
        target_coord = target->pos.y;
        relative.v[1] = target_coord - (object_coord + 0x32000);
        dir = target->transform.m[2][2];
        target_coord = target->pos.z;
        object_coord = object->transform.t[2];
        relative.v[2] = target_coord + ((uint32)dir << 5) - object_coord;
        matrix_inverse_rotate_long(&object->transform.sdk, relative.v, relative.v);
        pitch = relative.v[1] < 0 ? 256 : -256;
        yaw = relative.v[0] > 0 ? 256 : -256;
        matrix_rotate_axes(&object->transform.sdk, pitch, yaw, 0);
    }
    phase = object->phase;
    phase_count = game_clock.sim_tick;
    if (((phase_count - phase) & 31) == 0)
    {
        n_matrix = &object->transform.sdk;
        (void)MatrixNormal(n_matrix, n_matrix);
    }
    dir = object->transform.m[0][2];
    desired = (11444 * dir) / 4096;
    velocity = projectile->velocity.v[0];
    difference = desired - velocity;
    correction = difference / 16;
    if (correction < -256)
        correction = -256;
    else if (correction > 256)
        correction = 256;
    next_dir = object->transform.m[1][2];
    velocity = projectile->velocity.v[0];
    projectile->velocity.v[0] = velocity + correction;
    desired = (11444 * next_dir) / 4096;
    velocity = projectile->velocity.v[1];
    difference = desired - velocity;
    correction = difference / 16;
    if (correction < -256)
        correction = -256;
    else if (correction > 256)
        correction = 256;
    dir = object->transform.m[2][2];
    velocity = projectile->velocity.v[1];
    projectile->velocity.v[1] = velocity + correction;
    desired = (11444 * dir) / 4096;
    velocity = projectile->velocity.v[2];
    difference = desired - velocity;
    correction = difference / 16;
    if (correction < -256)
        correction = -256;
    else if (correction > 256)
        correction = 256;
    velocity = projectile->velocity.v[2];
    tick = (sint16)projectile->timer[0];
    projectile->velocity.v[2] = velocity + correction;
    if (tick < 601)
    {
        if (tick < 61 || target == NULL)
            return 0;
        horizontal_z = relative.v[2];
        horizontal_x = relative.v[0];
        if ((sint32)horizontal_z < 0)
            horizontal_z = -horizontal_z;
        if ((sint32)horizontal_x < 0)
            horizontal_x = -horizontal_x;
        maximum = horizontal_z;
        if (maximum < (sint32)horizontal_x)
            maximum = horizontal_x;
        if (maximum > 0xFFFF)
            return 0;
    }
    for (i = 0; i < 5; ++i)
    {
        child = object_create_hierarchy(object->resource, 57, &projectile_type, 0);
        copy = (PROJECTILE *)child;
        child->kind = 7;
        child->flags = 0x01800080;
        for (grp = 0; grp < 3; ++grp)
            words[grp] = object->pos.v[grp];
        for (grp = 0; grp < 3; ++grp)
            child->pos.v[grp] = words[grp];
        child->handler = &projectile_fragment_handler;
        timer = object->health;
        child->health = timer;
        random = random_next();
        copy->velocity.v[0] = ((random * 2441) >> 15) - 1220;
        random = random_next();
        copy->velocity.v[1] = ((random * 3051) >> 15) + 3051;
        random = random_next();
        copy->velocity.v[2] = ((random * 2441) >> 15) - 1220;
        parent = projectile->owned.owner.object;
        object_ref_set(&copy->owned.owner, child, parent);
        (void)object_activate(child);
    }
    (void)effect_spawn_at(object->pos.v, 12);
    (void)object_remove_registered(object);
    active_count = game_flow.special_effect_count;
    game_flow.special_effect_count = active_count - 1;
    return 0xFFFFFFFF;
}

static const OBJECT_HANDLER delayed_projectile_handler = {delayed_projectile_callback};

static uint32 weapon_delayed_callback(OBJECT *weapon, uint32 mode, const OBJECT_EVENT *event)
{
    VEHICLE *owner;
    PROJECTILE *projectile;
    OBJECT *target, *child, *src, *created, *detached, *node, *incoming;
    RESOURCE *asset;
    const SOUND_BANK *table;
    VECTOR3 src_pos, dst_pos;
    uint32 phase, rotation, flags, voice, kind;
    uint32 count, ammo;
    sint32 distance, desired_kind;
    static const uint8 dispatch[16] = {0, 1, 255, 255, 255, 255, 255, 255, 255, 255, 255, 11, 12, 13, 14, 15};
    FUNCTION_MARKER(0x80039D14, "SLUS_005.10");
    if (mode >= 16)
        return 0;
    mode = dispatch[mode];
    switch (mode)
    {
        case 0:
            if (weapon_update_mount(weapon, event == NULL || (event->val_kind == OBJECT_EVENT_OBJECT ? event->val.object == NULL : event->val.scalar <= 0x80000000u)) == 0)
                return 0;
            if (event != NULL && (event->val_kind == OBJECT_EVENT_OBJECT ? event->val.object != NULL : (sint32)event->val.scalar < 0))
                return 0;
            phase = weapon->phase;
            child = weapon->child;
            if (phase < 30)
            {
                rotation = (uint16)child->rotation.x;
                child->rotation.x = rotation - 17;
            }
            else if (phase >= 61)
            {
                rotation = (uint16)child->rotation.x;
                child->rotation.x = rotation + 17;
            }
            if (event != NULL && event->val.scalar != 0)
                (void)object_update_matrix(child);
            phase = weapon->phase + 1;
            weapon->phase = phase;
            if ((phase & 0xFF) == 91)
                (void)object_disable_updates(weapon);
            return 0;
        case 13:
            return 6;
        case 11:
            owner = (VEHICLE *)event->val.object;
            if ((weapon->flags & 0x80) != 0)
            {
                voice = audio_find_voice();
                table = audio_playback.main_bank;
                (void)audio_start_effect(voice, table, 21);
            }
            else
            {
                child = weapon->child;
                src = child->child;
                asset = src->resource;
                kind = src->template_idx;
                created = object_create_hierarchy(asset, kind, &projectile_type, 0);
                projectile = (PROJECTILE *)created;
                created->id = 3;
                created->transform = src->transform;
                created->kind = 7;
                created->health = 100;
                created->handler = &delayed_projectile_handler;
                object_ref_set(&projectile->owned.owner, created, &owner->rigid.object);
                object_ref_set(&projectile->target, created, &owner->rigid.object);
                projectile->timer[1] = 30;
                (void)object_enable_updates(created);
                if (weapon->health < 4)
                {
                    detached = object_detach(src);
                    (void)object_destroy_tree(detached);
                }
                child = weapon->child;
                (void)object_append_child(child, created);
                voice = audio_find_voice();
                table = audio_playback.main_bank;
                (void)audio_start_voice_at_point(voice, table, 46, owner->rigid.object.transform.t);
                voice = audio_find_voice();
                asset = weapon->resource;
                table = asset->sound_bank;
                (void)audio_start_effect(voice, table, 0);
                count = game_flow.special_effect_count;
                ammo = weapon->health;
                game_flow.special_effect_count = count + 1;
                weapon->health = ammo - 1;
                weapon->phase = 0;
                (void)object_enable_updates(weapon);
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
            child = weapon->child;
            node = child->child;
            desired_kind = node->id;
            if (desired_kind == 0)
                return 0;
            desired_kind -= 1;
            child = incoming->child;
            node = child->child;
            while (node->id != desired_kind)
                node = node->next;
            detached = object_detach(node);
            child = weapon->child;
            (void)object_prepend_child(child, detached);
            return 0;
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
            game_fatal("Invalid delayed weapon mode");
    }
}

const OBJECT_HANDLER weapon_special_6_handler = {weapon_delayed_callback};
