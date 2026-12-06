#include <string.h>

#include "game.h"
#include "weapon.h"

const OBJECT_TYPE weapon_type = {sizeof(WEAPON), NULL};

static void vehicle_drop_weapon(VEHICLE *object, uint32 slot);

static uint32 weapon_approach_mount(OBJECT *object, const OBJECT_TEMPLATE *desc)
{
    VECTOR3 delta;
    VECTOR3 absolute;
    sint32 maximum;
    sint32 object_kind;
    sint32 weapon_kind;
    uint32 i, coord[3], count, voice, phase, tick, target;
    VEHICLE *parent;
    OBJECT *weapon;
    const OBJECT_HANDLER *callback;
    OBJECT_EVENT event = {OBJECT_EVENT_OBJECT, {0}};
    const MATRIX *matrix;
    FUNCTION_MARKER(0x8003C288u, "SLUS_005.10");
    for (i = 0u; i < 3u; ++i)
    {
        target = desc->pos.v[i];
        coord[i] = object->pos.v[i];
        delta.v[i] = (target - coord[i]);
    }
    if ((sint8)object->state >= 0)
    {
        for (i = 0u; i < 3u; ++i)
            absolute.v[i] = delta.v[i] < 0 ? (sint32)(0u - delta.v[i]) : delta.v[i];
        maximum = absolute.v[1] < absolute.v[0] ? absolute.v[0] : absolute.v[1];
        if (absolute.v[2] >= maximum)
            maximum = absolute.v[2];
        if (maximum < 2049)
            return 1u;
    }
    object->pos.x = object->pos.x + (uint32)(delta.v[0] / 32) + (delta.v[2] / 8);
    object->pos.y = object->pos.y + (uint32)(delta.v[1] / 16);
    object->pos.z = object->pos.z + (uint32)(delta.v[2] / 32) - (delta.v[0] / 8);
    for (i = 0u; i < 3u; ++i)
        coord[i] = object->pos.v[i];
    for (i = 0u; i < 3u; ++i)
        object->transform.t[i] = coord[i];
    if ((sint8)object->state >= 0)
        return 0u;
    phase = object->phase;
    tick = game_clock.sim_tick;
    if (((tick - phase) & 3u) != 0u)
        return 0u;
    parent = (VEHICLE *)object_parent(object);
    for (i = 0u; i < 3u; ++i)
    {
        weapon = parent->nodes[VEHICLE_NODE_WEAPON_0 + i];
        if (weapon == NULL)
            continue;
        object_kind = (sint8)object->state;
        weapon_kind = (sint8)weapon->state;
        if (weapon_kind != -object_kind)
            continue;
        callback = weapon->handler;
        event.val.object = object;
        if (callback != NULL && object_event(callback, weapon, 15u, &event) != 0u)
            continue;
        weapon = parent->nodes[VEHICLE_NODE_WEAPON_0 + i];
        if (weapon == NULL)
            continue;
        count = weapon->health;
        if (count < 99u)
            weapon->health = count + 1u;
    }
    count = (object->health - 1u) & 0xFFFFu;
    object->health = count;
    if (count != 0u)
        return 0u;
    voice = audio_find_voice();
    matrix = object_world_matrix(object);
    audio_play_at_point(voice, audio_playback.main_bank, 40u, matrix->t);
    object_detach(object);
    object_free_active_tree(object);
    return 0xFFFFFFFFu;
}

uint32 weapon_update_mount(OBJECT *object, uint32 advance)
{
    WEAPON *weapon;
    uint32 voice, coord[3], i, flags, result;
    const OBJECT_TEMPLATE *desc;
    const MATRIX *matrix;
    FUNCTION_MARKER(0x8003C538u, "SLUS_005.10");
    if ((object->flags & 0x10000u) == 0u)
        return 1u;
    weapon = (WEAPON *)object;
    if (advance != 0)
    {
        result = weapon_approach_mount(object, weapon->mount);
        if ((sint32)result <= 0)
            return 0u;
    }
    voice = audio_find_voice();
    matrix = object_world_matrix(object);
    audio_play_at_point(voice, audio_playback.main_bank, 44u, matrix->t);
    flags = object->flags;
    desc = weapon->mount;
    object->flags = flags & ~0x10000u;
    for (i = 0u; i < 3u; ++i)
        coord[i] = desc->pos.v[i];
    for (i = 0u; i < 3u; ++i)
        object->pos.v[i] = coord[i];
    for (i = 0u; i < 3u; ++i)
        coord[i] = object->pos.v[i];
    for (i = 0u; i < 3u; ++i)
        object->transform.t[i] = coord[i];
    object_disable_updates(object);
    return 0u;
}

const OBJECT_HANDLER *weapon_special_handler(uint32 kind)
{
    static const OBJECT_HANDLER *const handlers[13] = {&weapon_special_0_handler, &weapon_special_1_handler, &weapon_special_2_handler, &weapon_special_3_handler, &weapon_special_4_handler, &weapon_special_5_handler, &weapon_special_6_handler, &weapon_special_7_handler, &weapon_special_8_handler, &weapon_special_9_handler, &weapon_special_10_handler, &weapon_special_11_handler, &weapon_special_12_handler};
    FUNCTION_MARKER(0x8003D1E8, "SLUS_005.10");
    return kind < 13 ? handlers[kind] : NULL;
}

void vehicle_remove_weapon(VEHICLE *object, uint32 slot)
{
    uint32 sel, cur;
    OBJECT *weapon;
    sint32 ammunition;
    FUNCTION_MARKER(0x8002CA94, "SLUS_005.10");
    sel = object->controls.sel_weapon;
    vehicle_drop_weapon(object, slot);
    memmove(&object->nodes[VEHICLE_NODE_WEAPON_0 + slot], &object->nodes[VEHICLE_NODE_WEAPON_0 + slot + 1], (2 - slot) * sizeof(*object->nodes));
    object->nodes[VEHICLE_NODE_WEAPON_2] = NULL;
    if (slot < sel)
        object->controls.sel_weapon = sel - 1;
    else if (slot != 0)
    {
        if (sel != slot)
            return;
        if (object->nodes[VEHICLE_NODE_WEAPON_0 + slot] == NULL)
            object->controls.sel_weapon = sel - 1;
    }
    if (sel == slot)
    {
        cur = object->controls.sel_weapon;
        weapon = object->nodes[VEHICLE_NODE_WEAPON_0 + cur];
        if (weapon != NULL)
        {
            ammunition = weapon->id;
            weapon->id = ammunition > 30 ? ammunition : 30;
        }
    }
}

void vehicle_remove_equipped_weapon(OBJECT *weapon)
{
    VEHICLE *object;
    uint32 slot;
    FUNCTION_MARKER(0x8002CB7Cu, "SLUS_005.10");
    object = (VEHICLE *)object_parent(weapon);
    if (object == NULL)
        return;
    for (slot = 0; slot < 3; ++slot)
        if (object->nodes[VEHICLE_NODE_WEAPON_0 + slot] == weapon)
        {
            vehicle_remove_weapon(object, slot);
            return;
        }
}

void vehicle_equip_weapon(VEHICLE *object, OBJECT *weapon)
{
    uint32 slot = 0, sel, raw_type;
    sint32 existing_type, incoming_type;
    FUNCTION_MARKER(0x8002CBE8u, "SLUS_005.10");
    weapon->id = 0;
    object_append_child(&object->rigid.object, weapon);
    if (object->nodes[VEHICLE_NODE_WEAPON_0] != NULL)
    {
        while (slot < 3)
        {
            existing_type = (sint8)object->nodes[VEHICLE_NODE_WEAPON_0 + slot]->state;
            incoming_type = (sint8)weapon->state;
            raw_type = weapon->state;
            if (existing_type == incoming_type)
            {
                weapon->state = -raw_type;
                return;
            }
            ++slot;
            if (slot == 3 || object->nodes[VEHICLE_NODE_WEAPON_0 + slot] == NULL)
                break;
        }
    }
    if (slot == 3)
    {
        sel = object->controls.sel_weapon;
        if (object->rigid.object.id > 0 && (sint8)object->nodes[VEHICLE_NODE_WEAPON_0 + sel]->state == 6)
            sel = sel != 0 ? sel - 1 : 2;
        vehicle_drop_weapon(object, sel);
        slot = sel;
    }
    object->nodes[VEHICLE_NODE_WEAPON_0 + slot] = weapon;
}

static const OBJECT_TEMPLATE *weapon_find_mount(const VEHICLE *object, OBJECT *weapon)
{
    const OBJECT_HANDLER *callback;
    uint32 key;
    FUNCTION_MARKER(0x8003D188u, "SLUS_005.10");
    callback = weapon->handler;
    key = callback != NULL ? object_event(callback, weapon, 14u, NULL) : 0u;
    return key != 0u ? object_find_template(&object->rigid.object, key & 65535u) : NULL;
}

void vehicle_give_initial_weapons(VEHICLE *object, uint32 mask)
{
    static const struct WEAPON_DEFAULT
    {
        uint16 template_idx;
        const OBJECT_HANDLER *handler;
    } defaults[6] = {{2, &weapon_primary_handler}, {0, &weapon_type_1_handler}, {17, &weapon_type_2_handler}, {7, &weapon_type_3_handler}, {10, &weapon_type_4_handler}, {13, &weapon_type_5_handler}};

    uint32 idx, slot, template_idx;
    WEAPON *weapon;
    OBJECT *child;
    const OBJECT_HANDLER *callback;
    const OBJECT_TEMPLATE *desc;
    RESOURCE *asset;
    FUNCTION_MARKER(0x8002CCE8u, "SLUS_005.10");
    for (idx = 0; idx < 7; ++idx)
    {
        if (((mask >> idx) & 1) == 0)
            continue;
        if (idx >= 6)
        {
            desc = object_find_template(&object->rigid.object, 0x801F);
            if (desc == NULL)
                game_fatal("Missing special weapon template");
            asset = object->rigid.object.resource;
            template_idx = desc->child;
            child = object_create_hierarchy(asset, template_idx, &weapon_type, 8);
            callback = weapon_special_handler(object->variant);
        }
        else
        {
            asset = resource_library[15u];
            template_idx = defaults[idx].template_idx;
            child = object_create_hierarchy(asset, template_idx, &weapon_type, 8);
            callback = defaults[idx].handler;
        }
        weapon = (WEAPON *)child;
        child->handler = callback;
        callback = child->handler;
        child->id = 0;
        if (callback != NULL)
            (void)object_event(callback, child, 1, NULL);
        desc = weapon_find_mount(object, child);
        if (desc == NULL)
        {
            game_fatal("Nowhere to put weapon");
            continue;
        }
        (void)object_attach_template(&object->rigid.object, desc, child);
        weapon->mount = desc;
        if (idx == 0)
            object->nodes[VEHICLE_NODE_PRIMARY_WEAPON] = child;
        else
        {
            for (slot = 0; slot < 3; ++slot)
                if (object->nodes[VEHICLE_NODE_WEAPON_0 + slot] == NULL)
                    break;
            if (slot < 3)
                object->nodes[VEHICLE_NODE_WEAPON_0 + slot] = child;
        }
    }
}

static uint32 weapon_primary_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    static const uint8 dispatch[15] = {0, 1, 255, 255, 4, 255, 255, 255, 255, 255, 255, 11, 12, 255, 14};
    VEHICLE *owner;
    sint32 interval;
    uint8 countdown;
    FUNCTION_MARKER(0x80031864, "SLUS_005.10");
    if (mode >= 15)
        return 0;
    mode = dispatch[mode];
    if (mode == 0)
    {
        uint32 advance = event == NULL || (event->val_kind == OBJECT_EVENT_OBJECT ? event->val.object == NULL : event->val.scalar <= 0x80000000u);
        (void)weapon_update_mount(object, advance);
        return 0;
    }
    if (mode == 1)
    {
        object->health = 1280;
        return 0;
    }
    if (mode == 4)
    {
        interval = object->health - 64;
        object->health = interval > 1280 ? interval : 1280;
        object->voice = 0;
        object->state = 0;
        return 0;
    }
    if (mode == 14)
        return 0x8010;
    if (mode == 12)
    {
        VECTOR3 t;
        sint32 angle;
        owner = (VEHICLE *)event->val.object;
        matrix_inverse_transform_long(&owner->rigid.object.transform.sdk, owner->target.object->transform.t, t.v);
        angle = (sint32)((uint32)ratan2(t.v[0], t.v[2]) << 20) >> 20;
        if (angle < 0)
            angle = -angle;
        return angle < 113 && t.v[2] <= 511999 ? 1 : 0;
    }
    if (mode == 11)
    {
        OBJECT *effect, *shot;
        PROJECTILE *projectile;
        uint32 i, voice, prev_interval, next_interval;
        sint32 velocity;
        uint32 axis;
        owner = (VEHICLE *)event->val.object;
        countdown = object->state - 1;
        object->state = countdown;
        if ((sint8)countdown != -1)
            return 0;
        effect = object_create_hierarchy(resource_library[14u], 3, &object_base_type, 8);
        projectile = projectile_create(&owner->rigid.object, object, 4, effect);
        shot = &projectile->owned.object;
        shot->flags = 640;
        shot->health = owner->timer[VEHICLE_TIMER_0] != 0 ? 14 : 7;
        shot->handler = &projectile_primary_handler;
        for (i = 0; i < 3; ++i)
        {
            velocity = owner->rigid.velocity.v[i];
            axis = shot->transform.m[i][2];
            projectile->velocity.v[i] = (velocity / 128) + (axis << 2);
        }
        projectile->timer[0] = 45;
        (void)object_register(shot);
        effect->handler = &object_animation_release_handler;
        if ((owner->rigid.object.flags & 4) == 0)
            (void)object_enable_animation(effect);
        voice = object->voice;
        if (voice == 0)
        {
            voice = audio_find_voice();
            object->voice = voice;
            voice = (sint8)voice;
        }
        (void)audio_start_voice_at_point(voice, audio_playback.main_bank, 36, shot->pos.v);
        prev_interval = object->health;
        next_interval = object->health;
        object->state = prev_interval >> 8;
        object->health = next_interval + 32;
        return 0;
    }
    return 0;
}

const OBJECT_HANDLER weapon_primary_handler = {weapon_primary_callback};

static uint32 weapon_type_1_callback(OBJECT *weapon, uint32 mode, const OBJECT_EVENT *event)
{
    static const uint8 dispatch[15] = {0, 1, 2, 255, 255, 255, 255, 255, 255, 9, 255, 11, 12, 13, 14};
    VEHICLE *owner;
    PROJECTILE *projectile;
    OBJECT *shot;
    uint32 count, action, flags, advance;
    VECTOR3 local;
    sint32 angle;
    FUNCTION_MARKER(0x80031FA0, "SLUS_005.10");
    if (mode >= 15)
        return 0;
    mode = dispatch[mode];
    switch (mode)
    {
        case 0:
            advance = event == NULL || (event->val_kind == OBJECT_EVENT_OBJECT ? event->val.object == NULL : event->val.scalar <= 0x80000000u);
            (void)weapon_update_mount(weapon, advance);
            return 0;
        case 13:
            return 1;
        case 11:
            owner = (VEHICLE *)event->val.object;
            (void)projectile_spawn_spinning(weapon, owner, 5);
            count = (weapon->health - 1) & 0xFFFF;
            weapon->health = count;
            if (count == 0)
                vehicle_remove_equipped_weapon(weapon);
            return 30;
        case 9:
            action = event->val.scalar & 0xFFF;
            if (action == 0x422)
            {
                if (weapon->health < 2)
                    return 0xFFFFFFFF;
                owner = (VEHICLE *)object_parent(weapon);
                projectile = projectile_spawn_spinning(weapon, owner, 20);
                shot = &projectile->owned.object;
                flags = shot->flags;
                shot->flags = flags | 0x10000;
                count = (weapon->health - 2) & 0xFFFF;
                weapon->health = count;
                if (count == 0)
                    vehicle_remove_equipped_weapon(weapon);
                return 120;
            }
            if (action != 0x424)
                return 0;
            if (weapon->health < 2)
                return 0xFFFFFFFF;
            weapon->attributes = 5;
            goto burst;
        case 2:
        burst:
            owner = (VEHICLE *)object_parent(weapon);
            projectile = projectile_spawn_spinning(weapon, owner, 5);
            shot = &projectile->owned.object;
            flags = shot->flags;
            shot->flags = flags | 0x1000000;
            count = (weapon->health - 1) & 0xFFFF;
            weapon->health = count;
            if (count == 0)
            {
                vehicle_remove_equipped_weapon(weapon);
                return 120;
            }
            count = (weapon->attributes - 1) & 0xFFFF;
            weapon->attributes = count;
            if (count != 0)
                (void)object_schedule(weapon, 8);
            return 120;
        case 14:
            return 0x8011;
        case 12:
            owner = (VEHICLE *)event->val.object;
            matrix_inverse_transform_long(&owner->rigid.object.transform.sdk, owner->target.object->transform.t, local.v);
            if (local.v[2] > 0x1F3FFF)
                return 0;
            angle = (sint32)((uint32)ratan2(local.v[0], local.v[2]) << 20) >> 20;
            if (angle < 0)
                angle = -angle;
            return angle < 113;
        case 1:
            weapon->health = 10;
            weapon->state = 1;
            return 0;
        case 255:
            return 0;
        default:
            game_fatal("Invalid weapon action");
    }
}

static uint32 weapon_booster_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    VEHICLE *target;
    OBJECT *root, *created, *detached, *effect;
    DEBRIS_MOTION *debris;
    RESOURCE *asset;
    const OBJECT_TEMPLATE *desc;
    uint32 timer;
    const MATRIX *matrix;
    uint32 velocity_x, velocity_y, velocity_z, flags;
    sint32 dir_x, dir_y, dir_z, angle;
    FUNCTION_MARKER(0x80032C60, "SLUS_005.10");
    if (mode != 0)
        return 0;
    target = (VEHICLE *)object->target.link.object;
    XASSERT(target != NULL);
    if (target == NULL)
        game_fatal("Expired booster owner link");
    if ((target->rigid.object.flags & 0x02000000) != 0)
        return 0;
    timer = (uint16)object->id - 1;
    object->id = timer;
    if ((timer & 0xFFFF) == 0xFFFF)
    {
        root = object_parent(object);
        asset = object->resource;
        created = object_create_hierarchy(asset, 30, &debris_type, 0);
        debris = &created->debris;
        debris->active = 1;
        desc = object_find_template(root, 0x8001);
        (void)object_compose_template_matrix(&created->transform.sdk, root, desc, NULL);
        dir_x = created->transform.m[0][2];
        created->kind = 4;
        created->flags = 160;
        created->handler = &debris_handler;
        dir_y = created->transform.m[1][2];
        debris->velocity.v[0] = dir_x / 4;
        debris->velocity.v[1] = dir_y / 4;
        dir_z = created->transform.m[2][2];
        debris->velocity.v[2] = dir_z / 4;
        debris->bounces = 2;
        (void)object_register(created);
        detached = object_detach(object);
        object_free_active_tree(detached);
        if (root->health == 0)
            (void)vehicle_remove_equipped_weapon(root);
        return 0xFFFFFFFF;
    }
    dir_x = target->rigid.object.transform.m[0][2];
    velocity_x = target->rigid.velocity.v[0];
    dir_y = target->rigid.object.transform.m[1][2];
    velocity_y = target->rigid.velocity.v[1];
    dir_z = target->rigid.object.transform.m[2][2];
    velocity_z = target->rigid.velocity.v[2];
    target->rigid.velocity.v[0] = velocity_x + dir_x * 4;
    target->rigid.velocity.v[1] = velocity_y + dir_y * 4;
    target->rigid.velocity.v[2] = velocity_z + dir_z * 4;
    if (((uint16)object->id & 3) != 0)
        return 0;
    matrix = object_world_matrix(object);
    effect = effect_spawn_at(matrix->t, 9);
    flags = effect->flags;
    effect->flags = flags | 0x400;
    angle = object->id * 96;
    effect->rotation.z = angle;
    (void)object_update_matrix(effect);
    return 0;
}

static const OBJECT_HANDLER weapon_booster_handler = {weapon_booster_callback};

static uint32 weapon_type_2_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    static const uint8 dispatch[15] = {0, 1, 255, 255, 255, 255, 255, 255, 255, 9, 255, 11, 12, 13, 14};
    VEHICLE *vehicle;
    PROJECTILE *projectile;
    OBJECT *shot, *booster;
    const OBJECT_TEMPLATE *desc;
    VECTOR3 src_pos, dst_pos;
    uint32 target, voice, health, advance, command;
    FUNCTION_MARKER(0x8003302C, "SLUS_005.10");
    if (mode >= 15)
        return 0;
    mode = dispatch[mode];
    switch (mode)
    {
        case 0:
            advance = event == NULL || (event->val_kind == OBJECT_EVENT_OBJECT ? event->val.object == NULL : event->val.scalar <= 0x80000000u);
            (void)weapon_update_mount(object, advance);
            return 0;
        case 1:
            target = object->flags;
            object->health = 12;
            object->state = 2;
            object->flags = target | 0x4000;
            return 0;
        case 13:
            return 2;
        case 14:
            return 0x8012;
        case 255:
            return 0;
        case 12:
            vehicle = (VEHICLE *)event->val.object;
            src_pos = vehicle->rigid.object.pos;
            dst_pos = vehicle->target.object->pos;
            return vector_distance(&src_pos, &dst_pos) - 1024001 <= 0x2EDFFE;
        case 11:
            vehicle = (VEHICLE *)event->val.object;
            projectile = projectile_spawn_falling(object, vehicle, 21);
            shot = &projectile->owned.object;
            if ((match_state.cheats & 0x400) != 0)
                health = vehicle->timer[VEHICLE_TIMER_0] != 0 ? 300 : 150;
            else
                health = vehicle->timer[VEHICLE_TIMER_0] != 0 ? 120 : 60;
            shot->health = health;
            voice = audio_find_voice();
            (void)audio_start_voice_at_point(voice, audio_playback.main_bank, 46, shot->pos.v);
            return 90;
        case 9:
            command = event->val.scalar & 0xFFF;
            if (command == 0x444)
            {
                if (object->health < 2)
                    return 0xFFFFFFFF;
                booster = object_create_hierarchy(object->resource, 19, &object_base_type, 8);
                booster->handler = &weapon_booster_handler;
                vehicle = (VEHICLE *)object_parent(object);
                object_ref_set(&booster->target.link, booster, &vehicle->rigid.object);
                booster->id = 120;
                desc = object_find_template(object, 0x8001);
                (void)object_attach_template(object, desc, booster);
                (void)object_enable_updates(booster);
                (void)object_enable_animation(booster);
                object->health = object->health - 2;
                return 240;
            }
            if (command != 0x442)
                return 0;
            health = object->health;
            if (health < 2)
                return 0xFFFFFFFF;
            object->health = health - 1;
            vehicle = (VEHICLE *)object_parent(object);
            projectile = projectile_spawn_falling(object, vehicle, 32);
            shot = &projectile->owned.object;
            target = shot->flags;
            object_ref_set(&projectile->target, shot, &vehicle->rigid.object);
            shot->flags = target | 0x1010000;
            vehicle->rigid.object.flags = vehicle->rigid.object.flags | 0x800000;
            voice = audio_find_voice();
            (void)audio_start_voice_at_point(voice, audio_playback.main_bank, 59, shot->pos.v);
            return 120;
        default:
            game_fatal("Invalid weapon action");
    }
}

const OBJECT_HANDLER weapon_type_1_handler = {weapon_type_1_callback};
const OBJECT_HANDLER weapon_type_2_handler = {weapon_type_2_callback};

static uint32 weapon_type_3_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    static const uint8 dispatch[15] = {0, 1, 255, 255, 255, 255, 255, 255, 255, 9, 10, 11, 12, 13, 14};
    uint32 target, voice, i, j, advance, command;
    OBJECT *parent, *pos, *shot;
    VEHICLE *vehicle;
    PROJECTILE *projectile;
    VECTOR3 src_pos, dst_pos;
    const MATRIX *matrix;
    uint32 component, origin, health, yaw_word, pitch_word;
    VECTOR3 delta;
    sint32 yaw;
    sint32 pitch;
    sint32 range;
    sint32 quotient;
    sint32 gravity;
    sint32 original_pitch;
    sint32 original_yaw;
    sint32 cur_yaw, cur_pitch, velocity, axis;
    uint64 sq;
    FUNCTION_MARKER(0x800336FC, "SLUS_005.10");
    if (mode >= 15)
        return 0;
    mode = dispatch[mode];
    switch (mode)
    {
        case 0:
            advance = event == NULL || (event->val_kind == OBJECT_EVENT_OBJECT ? event->val.object == NULL : event->val.scalar <= 0x80000000u);
            if (weapon_update_mount(object, advance) == 0)
                return 0;
            vehicle = (VEHICLE *)event->val.object;
            if (vehicle->target.object == NULL)
                return 0;
            parent = object->child;
            matrix = object_world_matrix(object);
            pos = vehicle->target.object;
            origin = matrix->t[0];
            component = pos->pos.x;
            delta.v[0] = (component - origin);
            for (j = 1; j < 3; ++j)
            {
                component = pos->pos.v[j];
                origin = matrix->t[j];
                delta.v[j] = (component - origin);
            }
            matrix_inverse_rotate_long(matrix, delta.v, delta.v);
            yaw = (sint32)((uint32)ratan2(delta.v[0], delta.v[2]) << 20) >> 20;
            sq = ((sint64)delta.v[0] * delta.v[0]) + (uint64)((sint64)delta.v[2] * delta.v[2]);
            range = math_sqrt64_approx(sq);
            quotient = ((uint32)__divdi3PSX(((sint64)24576 * delta.v[1]), ((sint64)range)));
            gravity = (sint32)(range * 56u) / 49152;
            pitch = (sint32)((0u - ratan2((quotient - (uint32)gravity), 24576)) << 20) >> 20;
            if (pitch > 256)
                pitch = 256;
            if (pitch < -128)
                pitch = -128;
            cur_yaw = parent->rotation.y;
            yaw_word = (uint16)parent->rotation.y;
            cur_pitch = parent->rotation.x;
            parent->rotation.y = yaw_word + ((yaw - cur_yaw) / 4);
            pitch_word = (uint16)parent->rotation.x;
            parent->rotation.x = pitch_word + ((pitch - cur_pitch) / 4);
            (void)object_update_matrix(parent);
            return 0;
        case 1:
            target = object->flags;
            object->health = 12;
            object->state = 3;
            object->flags = target | 0x4000;
            return 0;
        case 13:
            return 3;
        case 14:
            return 0x8013;
        case 255:
            return 0;
        case 12:
            vehicle = (VEHICLE *)event->val.object;
            src_pos = vehicle->rigid.object.pos;
            dst_pos = vehicle->target.object->pos;
            if ((sint32)vector_distance(&src_pos, &dst_pos) > 4095999)
                return 0;
            return vehicle->speed < 4577;
        case 10:
            voice = audio_find_voice();
            matrix = object_world_matrix(object);
            audio_play_at_point(voice, audio_playback.main_bank, 43, matrix->t);
            return 0;
        case 11:
            vehicle = (VEHICLE *)event->val.object;
            (void)projectile_spawn_launcher(object, vehicle, 6, vehicle->timer[VEHICLE_TIMER_0] != 0 ? 150 : 75);
            return 60;
        case 9:
            command = event->val.scalar & 0xFFF;
            if (command != 0x242 && command != 0x244)
                return 0;
            health = object->health;
            if (health < 2)
                return 0xFFFFFFFF;
            if (command == 0x242)
            {
                object->health = health - 1;
                vehicle = (VEHICLE *)object_parent(object);
                projectile = projectile_spawn_launcher(object, vehicle, 35, 40);
                shot = &projectile->owned.object;
                target = shot->flags;
                shot->state = 1;
                shot->flags = target | 0x1000000;
                return 120;
            }
            vehicle = (VEHICLE *)object_parent(object);
            parent = object->child;
            original_pitch = parent->rotation.x;
            original_yaw = parent->rotation.y;
            projectile = projectile_spawn_launcher(object, vehicle, 6, 75);
            shot = &projectile->owned.object;
            shot->flags = shot->flags | 0x1000000;
            health = object->health;
            for (i = 1; i < 6 && health != 0; ++i)
            {
                parent->rotation.x = original_pitch + (uint32)((sint32)(192 * random_next()) >> 15) - 96;
                parent->rotation.y = original_yaw + (uint32)((sint32)(192 * random_next()) >> 15) - 96;
                (void)object_update_matrix(parent);
                projectile = projectile_create(&vehicle->rigid.object, parent, 6, NULL);
                shot = &projectile->owned.object;
                shot->flags = 0x1800094;
                shot->health = 75;
                shot->handler = &projectile_launcher_handler;
                (void)object_register(shot);
                projectile->timer[0] = 60;
                for (j = 0; j < 3; ++j)
                {
                    velocity = vehicle->rigid.velocity.v[j];
                    axis = shot->transform.m[j][2];
                    projectile->velocity.v[j] = (velocity / 128) + (uint32)(6 * axis);
                }
                health = (object->health - 1) & 0xFFFF;
                object->health = health;
            }
            parent->rotation.x = original_pitch;
            parent->rotation.y = original_yaw;
            (void)object_update_matrix(parent);
            if (object->health == 0)
                (void)vehicle_remove_equipped_weapon(object);
            return 120;
        default:
            game_fatal("Invalid weapon action");
    }
}

static uint32 weapon_type_4_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    static const uint8 dispatch[15] = {0, 1, 255, 255, 255, 255, 255, 255, 255, 9, 255, 11, 12, 13, 14};
    PROJECTILE *projectile;
    OBJECT *shot;
    VEHICLE *vehicle;
    VECTOR3 src_pos, dst_pos;
    uint32 count, flags, advance, command;
    sint32 remaining;
    FUNCTION_MARKER(0x80034920, "SLUS_005.10");
    if (mode >= 15)
        return 0;
    mode = dispatch[mode];
    switch (mode)
    {
        case 0:
            advance = event == NULL || (event->val_kind == OBJECT_EVENT_OBJECT ? event->val.object == NULL : event->val.scalar <= 0x80000000u);
            (void)weapon_update_mount(object, advance);
            return 0;
        case 1:
            flags = object->flags;
            object->health = 10;
            object->state = 4;
            object->flags = flags | 0x4000;
            return 0;
        case 13:
            return 4;
        case 14:
            return 0x8014;
        case 255:
            return 0;
        case 12:
            vehicle = (VEHICLE *)event->val.object;
            src_pos = vehicle->rigid.object.pos;
            dst_pos = vehicle->target.object->pos;
            return vector_distance(&src_pos, &dst_pos) + 0xFFE0BFFF <= 0x1F3FFE;
        case 11:
            vehicle = (VEHICLE *)event->val.object;
            (void)projectile_spawn_ballistic(object, vehicle, 16, 8, vehicle->timer[VEHICLE_TIMER_0] != 0 ? 150 : 75);
            count = object->health - 1;
            object->health = count;
            count &= 0xFFFF;
            break;
        case 9:
            command = event->val.scalar & 0xFFF;
            if (command != 0x222 && command != 0x224)
                return 0;
            if (object->health < 2)
                return 0xFFFFFFFF;
            vehicle = (VEHICLE *)object_parent(object);
            if (command == 0x222)
            {
                projectile = projectile_spawn_ballistic(object, vehicle, 36, 28, 37);
                shot = &projectile->owned.object;
                flags = shot->flags;
                shot->state = 1;
                shot->flags = flags | 0x1000000;
                count = object->health - 2;
                object->health = count;
                count &= 0xFFFF;
            }
            else
            {
                count = object->health;
                if (count > 5)
                    count = 5;
                projectile = projectile_spawn_ballistic(object, vehicle, 37, 35, count * 75);
                shot = &projectile->owned.object;
                flags = shot->flags;
                shot->state = 2;
                shot->flags = flags | 0x1000020;
                remaining = object->health - 5;
                count = remaining > 0 ? remaining : 0;
                object->health = count;
            }
            break;
        default:
            game_fatal("Invalid weapon action");
    }
    if (count == 0)
        (void)vehicle_remove_equipped_weapon(object);
    return 120;
}

const OBJECT_HANDLER weapon_type_3_handler = {weapon_type_3_callback};
const OBJECT_HANDLER weapon_type_4_handler = {weapon_type_4_callback};

static uint32 weapon_type_5_callback(OBJECT *weapon, uint32 mode, const OBJECT_EVENT *event)
{
    static const uint8 dispatch[15] = {0, 1, 255, 255, 255, 255, 255, 255, 255, 9, 255, 11, 12, 13, 14};
    uint32 target, count, used, random, i, pos_x, pos_z, advance, sum = 0;
    VEHICLE *vehicle, *other;
    PROJECTILE *projectile;
    OBJECT *shot;
    VECTOR3 src_pos, dst_pos;
    VECTOR3 local;
    sint32 angle;
    sint32 speed;
    sint32 velocity;
    VECTOR3_SHORT n;
    FUNCTION_MARKER(0x8003565C, "SLUS_005.10");
    if (mode >= 15)
        return 0;
    mode = dispatch[mode];
    switch (mode)
    {
        case 0:
            advance = event == NULL || (event->val_kind == OBJECT_EVENT_OBJECT ? event->val.object == NULL : event->val.scalar <= 0x80000000u);
            weapon_update_mount(weapon, advance);
            return 0;
        case 13:
            return 5;
        case 14:
            return 0x8015;
        case 1:
            weapon->health = 6;
            weapon->state = 5;
            return 0;
        case 11:
            projectile_spawn_mine(weapon, (VEHICLE *)event->val.object, 15, &projectile_mine_handler);
            count = (weapon->health - 1) & 0xFFFF;
            weapon->health = count;
            if (count == 0)
                vehicle_remove_equipped_weapon(weapon);
            return 60;
        case 9:
            used = event->val.scalar & 0xFFF;
            if (used != 306 && used != 308)
                return 0;
            if (weapon->health < 2)
                return 0xFFFFFFFF;
            vehicle = (VEHICLE *)object_parent(weapon);
            projectile = projectile_spawn_mine(weapon, vehicle, used == 306 ? 28 : 24, used == 306 ? &projectile_pull_mine_handler : &projectile_cluster_mine_handler);
            shot = &projectile->owned.object;
            count = vector_len(&((const COLLISION_BOX *)shot->shape.recs)->bounds.upper);
            target = shot->flags;
            shot->extent = count;
            shot->kind = 3;
            shot->flags = target | 0x1000000;
            if (used == 308)
            {
                used = weapon->health;
                if (used >= 6)
                    used = 6;
                shot->health = used;
            }
            else
                used = 2;
            count = (weapon->health - used) & 0xFFFF;
            weapon->health = count;
            if (count == 0)
                vehicle_remove_equipped_weapon(weapon);
            return 120;
        case 12:
            vehicle = (VEHICLE *)event->val.object;
            random = random_next();
            if ((random & 0x3FF) == 0)
                return 1;
            if ((random & 0xFF) == 0)
            {
                pos_x = vehicle->rigid.object.transform.t[0];
                pos_z = vehicle->rigid.object.transform.t[2];
                if ((navigation_cell_flags(pos_x, pos_z) & 0xFF) == 128)
                    return 1;
            }
            if ((random & 15) != 0)
                return 0;
            XASSERT(vehicle->target.object != NULL && vehicle->target.object->kind == 2);
            other = (VEHICLE *)vehicle->target.object;
            matrix_inverse_transform_long(&vehicle->rigid.object.transform.sdk, other->rigid.object.transform.t, local.v);
            if (local.v[2] >= 0 || local.v[2] <= -614400)
                return 0;
            angle = (sint32)((uint32)ratan2(local.v[0], local.v[2]) << 20) >> 20;
            if (angle < 0)
                angle = -angle;
            if (angle < 1707)
                return 0;
            memcpy(src_pos.v, other->rigid.object.transform.t, sizeof(src_pos.v));
            memcpy(dst_pos.v, vehicle->rigid.object.transform.t, sizeof(dst_pos.v));
            vector_dir(n.v, &src_pos, &dst_pos);
            for (i = 0; i < 3; ++i)
            {
                velocity = other->rigid.velocity.v[i];
                sum += (velocity / 128) * (uint32)n.v[i];
            }
            speed = ((sint32)sum / 4096) * 60;
            return -local.v[2] < speed;
        case 255:
            return 0;
        default:
            return 0;
    }
}

const OBJECT_HANDLER weapon_type_5_handler = {weapon_type_5_callback};

static void vehicle_drop_weapon(VEHICLE *object, uint32 slot)
{
    OBJECT *detached;
    uint32 axis, velocity, voice;
    const SOUND_BANK *table;
    sint32 inherited;
    FUNCTION_MARKER(0x8002C99C, "SLUS_005.10");
    XASSERT(slot < 3 && object->nodes[VEHICLE_NODE_WEAPON_0 + slot] != NULL);
    if (slot >= 3 || object->nodes[VEHICLE_NODE_WEAPON_0 + slot] == NULL)
        game_fatal("Cannot drop an empty weapon slot");
    detached = object_detach_to_debris(object->nodes[VEHICLE_NODE_WEAPON_0 + slot]);
    detached->id = (uint16)object->rigid.object.id;
    for (axis = 0; axis < 3; ++axis)
    {
        inherited = object->rigid.velocity.v[axis] / 128;
        velocity = detached->debris.velocity.v[axis];
        detached->debris.velocity.v[axis] = velocity + inherited;
    }
    voice = audio_find_voice();
    table = audio_playback.main_bank;
    audio_play_at_point(voice, table, 41, detached->transform.t);
    if (detached->health == 0)
        return;
    if ((sint8)detached->state == 6)
        return;
    detached->handler = &weapon_pickup_handler;
    return;
}
