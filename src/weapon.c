#include <string.h>

#include "game.h"
#include "weapon.h"

const OBJECT_TYPE weapon_type = {sizeof(WEAPON), NULL};

static void vehicle_drop_weapon(VEHICLE *object, uint32 slot);

static sint32 weapon_approach_mount(OBJECT *object, const OBJECT_TEMPLATE *desc)
{
    VECTOR3 delta;
    VECTOR3 absolute;
    sint32 maximum;
    uint32 i, count, voice;
    VEHICLE *parent;
    OBJECT *weapon;
    const OBJECT_HANDLER *callback;
    OBJECT_EVENT event = {OBJECT_EVENT_OBJECT, {0}};
    const MATRIX *matrix;
    FUNCTION_MARKER(0x8003C288, "SLUS_005.10");
    delta.x = desc->pos.x - object->pos.x;
    delta.y = desc->pos.y - object->pos.y;
    delta.z = desc->pos.z - object->pos.z;
    if (object->state >= 0)
    {
        absolute.x = delta.x < 0 ? -delta.x : delta.x;
        absolute.y = delta.y < 0 ? -delta.y : delta.y;
        absolute.z = delta.z < 0 ? -delta.z : delta.z;
        maximum = absolute.y < absolute.x ? absolute.x : absolute.y;
        if (absolute.z >= maximum)
            maximum = absolute.z;
        if (maximum < 2049)
            return 1;
    }
    object->pos.x = object->pos.x + delta.x / 32 + delta.z / 8;
    object->pos.y += delta.y / 16;
    object->pos.z = object->pos.z + delta.z / 32 - delta.x / 8;
    object->matrix.t[0] = object->pos.x;
    object->matrix.t[1] = object->pos.y;
    object->matrix.t[2] = object->pos.z;
    if (object->state >= 0 || (game_clock.sim_tick - object->phase & 3) != 0)
        return 0;
    parent = (VEHICLE *)object_parent(object);
    for (i = 0; i < 3; ++i)
    {
        weapon = parent->nodes[VEHICLE_NODE_WEAPON_0 + i];
        if (weapon == NULL)
            continue;
        if (weapon->state != -object->state)
            continue;
        callback = weapon->handler;
        event.val.object = object;
        if (callback != NULL && object_event(callback, weapon, 15, &event) != 0)
            continue;
        weapon = parent->nodes[VEHICLE_NODE_WEAPON_0 + i];
        if (weapon == NULL)
            continue;
        count = weapon->counter;
        if (count < 99)
            weapon->counter = count + 1;
    }
    count = object->counter - 1 & 0xFFFF;
    object->counter = count;
    if (count != 0)
        return 0;
    voice = audio_find_voice();
    matrix = object_world_matrix(object);
    audio_play_at_point(voice, audio_playback.main_bank, 40, matrix->t);
    object_detach(object);
    object_free_active_tree(object);
    return -1;
}

uint32 weapon_update_mount(OBJECT *object, uint32 advance)
{
    WEAPON *weapon;
    uint32 voice;
    const OBJECT_TEMPLATE *desc;
    const MATRIX *matrix;
    FUNCTION_MARKER(0x8003C538, "SLUS_005.10");
    if ((object->flags & 0x10000) == 0)
        return 1;
    weapon = (WEAPON *)object;
    if (advance != 0 && weapon_approach_mount(object, weapon->mount) <= 0)
        return 0;
    voice = audio_find_voice();
    matrix = object_world_matrix(object);
    audio_play_at_point(voice, audio_playback.main_bank, 44, matrix->t);
    desc = weapon->mount;
    object->flags &= ~0x10000;
    object->pos = desc->pos;
    object->matrix.t[0] = object->pos.x;
    object->matrix.t[1] = object->pos.y;
    object->matrix.t[2] = object->pos.z;
    object_disable_updates(object);
    return 0;
}

const OBJECT_HANDLER *weapon_special_handler(uint32 kind)
{
    static const OBJECT_HANDLER *const handlers[13] = {&weapon_special_0_handler, &weapon_special_1_handler, &weapon_special_2_handler, &weapon_special_3_handler, &weapon_special_4_handler, &weapon_special_5_handler, &weapon_special_6_handler, &weapon_special_7_handler, &weapon_special_8_handler, &weapon_special_9_handler, &weapon_special_10_handler, &weapon_special_11_handler, &weapon_special_12_handler};
    FUNCTION_MARKER(0x8003D1E8, "SLUS_005.10");
    return kind < 13 ? handlers[kind] : NULL;
}

void vehicle_remove_weapon(VEHICLE *object, uint32 slot)
{
    uint32 sel;
    OBJECT *weapon;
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
        weapon = object->nodes[VEHICLE_NODE_WEAPON_0 + (uint32)object->controls.sel_weapon];
        if (weapon != NULL)
        {
            weapon->id = weapon->id > 30 ? (sint32)weapon->id : 30;
        }
    }
}

void vehicle_remove_equipped_weapon(OBJECT *weapon)
{
    VEHICLE *object;
    uint32 slot;
    FUNCTION_MARKER(0x8002CB7C, "SLUS_005.10");
    object = (VEHICLE *)object_parent(weapon);
    if (object == NULL)
        return;
    for (slot = 0; slot < 3; ++slot)
    {
        if (object->nodes[VEHICLE_NODE_WEAPON_0 + slot] == weapon)
        {
            vehicle_remove_weapon(object, slot);
            return;
        }
    }
}

void vehicle_equip_weapon(VEHICLE *object, OBJECT *weapon)
{
    uint32 slot = 0, sel, raw_type;
    FUNCTION_MARKER(0x8002CBE8, "SLUS_005.10");
    weapon->id = 0;
    object_append_child(&object->rigid.object, weapon);
    if (object->nodes[VEHICLE_NODE_WEAPON_0] != NULL)
    {
        while (slot < 3)
        {
            raw_type = weapon->state;
            if (object->nodes[VEHICLE_NODE_WEAPON_0 + slot]->state == weapon->state)
            {
                weapon->state = 0 - raw_type;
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
        if (object->rigid.object.id > 0 && object->nodes[VEHICLE_NODE_WEAPON_0 + sel]->state == 6)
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
    FUNCTION_MARKER(0x8003D188, "SLUS_005.10");
    callback = weapon->handler;
    key = callback != NULL ? object_event(callback, weapon, 14, NULL) : 0;
    return key != 0 ? object_find_template(&object->rigid.object, key & 65535) : NULL;
}

void vehicle_give_initial_weapons(VEHICLE *object, uint32 mask)
{
    static const struct WEAPON_DEFAULT
    {
        uint16 tpl;
        const OBJECT_HANDLER *handler;
    } defaults[6] = {
        {2,  &weapon_primary_handler},
        {0,  &weapon_type_1_handler },
        {17, &weapon_type_2_handler },
        {7,  &weapon_type_3_handler },
        {10, &weapon_type_4_handler },
        {13, &weapon_type_5_handler },
    };

    uint32 idx, slot;
    WEAPON *weapon;
    OBJECT *child;
    const OBJECT_HANDLER *callback;
    const OBJECT_TEMPLATE *desc;
    FUNCTION_MARKER(0x8002CCE8, "SLUS_005.10");
    for (idx = 0; idx < 7; ++idx)
    {
        if ((mask >> idx & 1) == 0)
            continue;
        if (idx >= 6)
        {
            desc = object_find_template(&object->rigid.object, 0x801F);
            XASSERT(desc != NULL);
            child = object_create_hierarchy(object->rigid.object.res, desc->child, &weapon_type, 8);
            callback = weapon_special_handler(object->variant);
        }
        else
        {
            child = object_create_hierarchy(res_library[15], defaults[idx].tpl, &weapon_type, 8);
            callback = defaults[idx].handler;
        }
        weapon = (WEAPON *)child;
        child->handler = callback;
        callback = child->handler;
        child->id = 0;
        if (callback != NULL)
            object_event(callback, child, 1, NULL);
        desc = weapon_find_mount(object, child);
        if (desc == NULL)
        {
            XASSERT(0 && "Nowhere to put weapon");
            continue;
        }
        object_attach_template(&object->rigid.object, desc, child);
        weapon->mount = desc;
        if (idx == 0)
            object->nodes[VEHICLE_NODE_PRIMARY_WEAPON] = child;
        else
        {
            for (slot = 0; slot < 3; ++slot)
            {
                if (object->nodes[VEHICLE_NODE_WEAPON_0 + slot] == NULL)
                    break;
            }
            if (slot < 3)
                object->nodes[VEHICLE_NODE_WEAPON_0 + slot] = child;
        }
    }
}

static sint32 weapon_primary_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    VEHICLE *owner;
    sint32 interval;
    uint8 countdown;
    FUNCTION_MARKER(0x80031864, "SLUS_005.10");
    if (mode == 0)
    {
        weapon_update_mount(object, (uint32)(event == NULL || (event->val_kind == OBJECT_EVENT_OBJECT ? event->val.object == NULL : event->val.scalar <= 0x80000000)));
        return 0;
    }
    if (mode == 1)
    {
        object->counter = 1280;
        return 0;
    }
    if (mode == 4)
    {
        interval = object->counter - 64;
        object->counter = interval > 1280 ? interval : 1280;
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
        matrix_inverse_transform_long(&owner->rigid.object.matrix, owner->target.object->matrix.t, t.v);
        angle = (sint32)((uint32)ratan2(t.x, t.z) << 20) >> 20;
        if (angle < 0)
            angle = -angle;
        return angle < 113 && t.z <= 511999 ? 1 : 0;
    }
    if (mode == 11)
    {
        OBJECT *effect, *shot;
        PROJECTILE *projectile;
        uint32 i, voice;
        sint32 vel;
        uint32 axis;
        owner = (VEHICLE *)event->val.object;
        countdown = object->state - 1;
        object->state = countdown;
        if ((sint8)countdown != -1)
            return 0;
        effect = object_create_hierarchy(res_library[14], 3, &object_base_type, 8);
        projectile = projectile_create(&owner->rigid.object, object, 4, effect);
        shot = &projectile->owned.object;
        shot->flags = 640;
        shot->counter = owner->timer[VEHICLE_TIMER_0] != 0 ? 14 : 7;
        shot->handler = &projectile_primary_handler;
        for (i = 0; i < 3; ++i)
        {
            vel = owner->rigid.vel.v[i];
            axis = shot->matrix.m[i][2];
            projectile->vel.v[i] = vel / 128 + (axis << 2);
        }
        projectile->timer[0] = 45;
        object_register(shot);
        effect->handler = &object_anim_release_handler;
        if ((owner->rigid.object.flags & 4) == 0)
            object_enable_anim(effect);
        voice = object->voice;
        if (voice == 0)
        {
            object->voice = audio_find_voice();
            voice = object->voice;
        }
        audio_start_voice_at_point(voice, audio_playback.main_bank, 36, shot->pos.v);
        object->state = (uint32)object->counter >> 8;
        object->counter += 32;
        return 0;
    }
    return 0;
}

const OBJECT_HANDLER weapon_primary_handler = {weapon_primary_callback};

static sint32 weapon_type_1_callback(OBJECT *weapon, uint32 mode, const OBJECT_EVENT *event)
{
    VEHICLE *owner;
    PROJECTILE *projectile;
    OBJECT *shot;
    uint32 count, action;
    VECTOR3 local;
    sint32 angle;
    FUNCTION_MARKER(0x80031FA0, "SLUS_005.10");
    switch (mode)
    {
        case 0:
            weapon_update_mount(weapon, (uint32)(event == NULL || (event->val_kind == OBJECT_EVENT_OBJECT ? event->val.object == NULL : event->val.scalar <= 0x80000000)));
            return 0;
        case 13:
            return 1;
        case 11:
            projectile_spawn_spinning(weapon, ((VEHICLE *)event->val.object), 5);
            count = weapon->counter - 1 & 0xFFFF;
            weapon->counter = count;
            if (count == 0)
                vehicle_remove_equipped_weapon(weapon);
            return 30;
        case 9:
            action = event->val.scalar & 0xFFF;
            if (action == 0x422)
            {
                if (weapon->counter < 2)
                    return -1;
                owner = (VEHICLE *)object_parent(weapon);
                projectile = projectile_spawn_spinning(weapon, owner, 20);
                shot = &projectile->owned.object;
                shot->flags |= 0x10000;
                count = weapon->counter - 2 & 0xFFFF;
                weapon->counter = count;
                if (count == 0)
                    vehicle_remove_equipped_weapon(weapon);
                return 120;
            }
            if (action != 0x424)
                return 0;
            if (weapon->counter < 2)
                return -1;
            weapon->attrib = 5;
            goto burst;
        case 2:
        burst:
            owner = (VEHICLE *)object_parent(weapon);
            projectile = projectile_spawn_spinning(weapon, owner, 5);
            shot = &projectile->owned.object;
            shot->flags |= 0x1000000;
            count = weapon->counter - 1 & 0xFFFF;
            weapon->counter = count;
            if (count == 0)
            {
                vehicle_remove_equipped_weapon(weapon);
                return 120;
            }
            count = weapon->attrib - 1 & 0xFFFF;
            weapon->attrib = count;
            if (count != 0)
                object_schedule(weapon, 8);
            return 120;
        case 14:
            return 0x8011;
        case 12:
            owner = (VEHICLE *)event->val.object;
            matrix_inverse_transform_long(&owner->rigid.object.matrix, owner->target.object->matrix.t, local.v);
            if (local.z > 0x1F3FFF)
                return 0;
            angle = (sint32)((uint32)ratan2(local.x, local.z) << 20) >> 20;
            if (angle < 0)
                angle = -angle;
            return angle < 113;
        case 1:
            weapon->counter = 10;
            weapon->state = 1;
            return 0;
        default:
            return 0;
    }
}

static sint32 weapon_booster_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    VEHICLE *target;
    OBJECT *root, *created, *effect;
    DEBRIS_MOTION *debris;
    const OBJECT_TEMPLATE *desc;
    uint32 timer;
    const MATRIX *matrix;
    FUNCTION_MARKER(0x80032C60, "SLUS_005.10");
    if (mode != 0)
        return 0;
    target = (VEHICLE *)object->target.link.object;
    XASSERT(target != NULL);

    if ((target->rigid.object.flags & 0x02000000) != 0)
        return 0;
    timer = (uint16)object->id - 1;
    object->id = timer;
    if ((timer & 0xFFFF) == 0xFFFF)
    {
        root = object_parent(object);
        created = object_create_hierarchy(object->res, 30, &debris_type, 0);
        debris = &created->debris;
        debris->active = 1;
        desc = object_find_template(root, 0x8001);
        object_compose_template_matrix(&created->matrix, root, desc, NULL);
        created->kind = 4;
        created->flags = 160;
        created->handler = &debris_handler;
        debris->vel.y = created->matrix.m[1][2] / 4;
        debris->vel.x = created->matrix.m[0][2] / 4;
        debris->vel.z = created->matrix.m[2][2] / 4;
        debris->bounces = 2;
        object_register(created);
        object_free_active_tree(object_detach(object));
        if (root->counter == 0)
            vehicle_remove_equipped_weapon(root);
        return -1;
    }
    target->rigid.vel.x += target->rigid.object.matrix.m[0][2] * 4;
    target->rigid.vel.y += target->rigid.object.matrix.m[1][2] * 4;
    target->rigid.vel.z += target->rigid.object.matrix.m[2][2] * 4;
    if (((uint16)object->id & 3) != 0)
        return 0;
    matrix = object_world_matrix(object);
    effect = effect_spawn_at(matrix->t, 9);
    effect->flags |= 0x400;
    effect->rot.z = object->id * 96;
    object_update_matrix(effect);
    return 0;
}

static const OBJECT_HANDLER weapon_booster_handler = {weapon_booster_callback};

static sint32 weapon_type_2_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    VEHICLE *vehicle;
    PROJECTILE *projectile;
    OBJECT *shot, *booster;
    const OBJECT_TEMPLATE *desc;
    VECTOR3 src_pos, dst_pos;
    uint32 target, voice, health, command;
    FUNCTION_MARKER(0x8003302C, "SLUS_005.10");
    switch (mode)
    {
        case 0:
            weapon_update_mount(object, (uint32)(event == NULL || (event->val_kind == OBJECT_EVENT_OBJECT ? event->val.object == NULL : event->val.scalar <= 0x80000000)));
            return 0;
        case 1:
            object->counter = 12;
            object->state = 2;
            object->flags |= 0x4000;
            return 0;
        case 13:
            return 2;
        case 14:
            return 0x8012;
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
            shot->counter = health;
            voice = audio_find_voice();
            audio_start_voice_at_point(voice, audio_playback.main_bank, 46, shot->pos.v);
            return 90;
        case 9:
            command = event->val.scalar & 0xFFF;
            if (command == 0x444)
            {
                if (object->counter < 2)
                    return -1;
                booster = object_create_hierarchy(object->res, 19, &object_base_type, 8);
                booster->handler = &weapon_booster_handler;
                vehicle = (VEHICLE *)object_parent(object);
                object_ref_set(&booster->target.link, booster, &vehicle->rigid.object);
                booster->id = 120;
                desc = object_find_template(object, 0x8001);
                object_attach_template(object, desc, booster);
                object_enable_updates(booster);
                object_enable_anim(booster);
                object->counter -= 2;
                return 240;
            }
            if (command != 0x442)
                return 0;
            health = object->counter;
            if (health < 2)
                return -1;
            object->counter = health - 1;
            vehicle = (VEHICLE *)object_parent(object);
            projectile = projectile_spawn_falling(object, vehicle, 32);
            shot = &projectile->owned.object;
            target = shot->flags;
            object_ref_set(&projectile->target, shot, &vehicle->rigid.object);
            shot->flags = target | 0x1010000;
            vehicle->rigid.object.flags |= 0x800000;
            voice = audio_find_voice();
            audio_start_voice_at_point(voice, audio_playback.main_bank, 59, shot->pos.v);
            return 120;
        default:
            return 0;
    }
}

const OBJECT_HANDLER weapon_type_1_handler = {weapon_type_1_callback};
const OBJECT_HANDLER weapon_type_2_handler = {weapon_type_2_callback};

static sint32 weapon_type_3_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 voice, i, j, command;
    OBJECT *parent, *pos, *shot;
    VEHICLE *vehicle;
    PROJECTILE *projectile;
    VECTOR3 src_pos, dst_pos;
    const MATRIX *matrix;
    sint32 component;
    sint32 origin;
    uint32 health;
    VECTOR3 delta;
    sint32 yaw;
    sint32 pitch;
    sint32 range;
    sint32 original_pitch;
    sint32 original_yaw;
    sint32 vel, axis;
    FUNCTION_MARKER(0x800336FC, "SLUS_005.10");
    switch (mode)
    {
        case 0:
            if (weapon_update_mount(object, event == NULL || (event->val_kind == OBJECT_EVENT_OBJECT ? event->val.object == NULL : event->val.scalar <= 0x80000000)) == 0)
                return 0;
            vehicle = (VEHICLE *)event->val.object;
            if (vehicle->target.object == NULL)
                return 0;
            parent = object->child;
            matrix = object_world_matrix(object);
            pos = vehicle->target.object;
            delta.x = pos->pos.x - matrix->t[0];
            for (j = 1; j < 3; ++j)
            {
                component = pos->pos.v[j];
                origin = matrix->t[j];
                delta.v[j] = component - origin;
            }
            matrix_inverse_rotate_long(matrix, delta.v, delta.v);
            yaw = (sint32)((uint32)ratan2(delta.x, delta.z) << 20) >> 20;
            range = math_sqrt64_approx((sint64)delta.x * delta.x + (uint64)((sint64)delta.z * delta.z));
            pitch = (sint32)((0u - ratan2((sint32)((uint32)(uint64)((sint64)24576 * delta.y / (sint64)range)) - (uint32)((sint32)(range * 56u) / 49152), 24576)) << 20) >> 20;
            if (pitch > 256)
                pitch = 256;
            if (pitch < -128)
                pitch = -128;
            parent->rot.y = (uint32)((uint16)parent->rot.y) + (yaw - parent->rot.y) / 4;
            parent->rot.x = (uint32)((uint16)parent->rot.x) + (pitch - parent->rot.x) / 4;
            object_update_matrix(parent);
            return 0;
        case 1:
            object->counter = 12;
            object->state = 3;
            object->flags |= 0x4000;
            return 0;
        case 13:
            return 3;
        case 14:
            return 0x8013;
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
            projectile_spawn_launcher(object, vehicle, 6, vehicle->timer[VEHICLE_TIMER_0] != 0 ? 150 : 75);
            return 60;
        case 9:
            command = event->val.scalar & 0xFFF;
            if (command != 0x242 && command != 0x244)
                return 0;
            health = object->counter;
            if (health < 2)
                return -1;
            if (command == 0x242)
            {
                object->counter = health - 1;
                vehicle = (VEHICLE *)object_parent(object);
                projectile = projectile_spawn_launcher(object, vehicle, 35, 40);
                shot = &projectile->owned.object;
                shot->state = 1;
                shot->flags |= 0x1000000;
                return 120;
            }
            vehicle = (VEHICLE *)object_parent(object);
            parent = object->child;
            original_pitch = parent->rot.x;
            original_yaw = parent->rot.y;
            projectile = projectile_spawn_launcher(object, vehicle, 6, 75);
            shot = &projectile->owned.object;
            shot->flags |= 0x1000000;
            health = object->counter;
            for (i = 1; i < 6 && health != 0; ++i)
            {
                parent->rot.x = original_pitch + (uint32)((sint32)(192 * random_next()) >> 15) - 96;
                parent->rot.y = original_yaw + (uint32)((sint32)(192 * random_next()) >> 15) - 96;
                object_update_matrix(parent);
                projectile = projectile_create(&vehicle->rigid.object, parent, 6, NULL);
                shot = &projectile->owned.object;
                shot->flags = 0x1800094;
                shot->counter = 75;
                shot->handler = &projectile_launcher_handler;
                object_register(shot);
                projectile->timer[0] = 60;
                for (j = 0; j < 3; ++j)
                {
                    vel = vehicle->rigid.vel.v[j];
                    axis = shot->matrix.m[j][2];
                    projectile->vel.v[j] = vel / 128 + (uint32)(6 * axis);
                }
                health = object->counter - 1 & 0xFFFF;
                object->counter = health;
            }
            parent->rot.x = original_pitch;
            parent->rot.y = original_yaw;
            object_update_matrix(parent);
            if (object->counter == 0)
                vehicle_remove_equipped_weapon(object);
            return 120;
        default:
            return 0;
    }
}

static sint32 weapon_type_4_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile;
    OBJECT *shot;
    VEHICLE *vehicle;
    VECTOR3 src_pos, dst_pos;
    uint32 count, command;
    sint32 remaining;
    FUNCTION_MARKER(0x80034920, "SLUS_005.10");
    switch (mode)
    {
        case 0:
            weapon_update_mount(object, (uint32)(event == NULL || (event->val_kind == OBJECT_EVENT_OBJECT ? event->val.object == NULL : event->val.scalar <= 0x80000000)));
            return 0;
        case 1:
            object->counter = 10;
            object->state = 4;
            object->flags |= 0x4000;
            return 0;
        case 13:
            return 4;
        case 14:
            return 0x8014;
        case 12:
            vehicle = (VEHICLE *)event->val.object;
            src_pos = vehicle->rigid.object.pos;
            dst_pos = vehicle->target.object->pos;
            return vector_distance(&src_pos, &dst_pos) + 0xFFE0BFFF <= 0x1F3FFE;
        case 11:
            vehicle = (VEHICLE *)event->val.object;
            projectile_spawn_ballistic(object, vehicle, 16, 8, vehicle->timer[VEHICLE_TIMER_0] != 0 ? 150 : 75);
            count = object->counter - 1;
            object->counter = count;
            count &= 0xFFFF;
            break;
        case 9:
            command = event->val.scalar & 0xFFF;
            if (command != 0x222 && command != 0x224)
                return 0;
            if (object->counter < 2)
                return -1;
            vehicle = (VEHICLE *)object_parent(object);
            if (command == 0x222)
            {
                projectile = projectile_spawn_ballistic(object, vehicle, 36, 28, 37);
                shot = &projectile->owned.object;
                shot->state = 1;
                shot->flags |= 0x1000000;
                count = object->counter - 2;
                object->counter = count;
                count &= 0xFFFF;
            }
            else
            {
                count = object->counter;
                if (count > 5)
                    count = 5;
                projectile = projectile_spawn_ballistic(object, vehicle, 37, 35, count * 75);
                shot = &projectile->owned.object;
                shot->state = 2;
                shot->flags |= 0x1000020;
                remaining = object->counter - 5;
                count = remaining > 0 ? remaining : 0;
                object->counter = count;
            }
            break;
        default:
            return 0;
    }
    if (count == 0)
        vehicle_remove_equipped_weapon(object);
    return 120;
}

const OBJECT_HANDLER weapon_type_3_handler = {weapon_type_3_callback};
const OBJECT_HANDLER weapon_type_4_handler = {weapon_type_4_callback};

static sint32 weapon_type_5_callback(OBJECT *weapon, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 target, count, used, random, pos_x, pos_z, advance, sum = 0;
    VEHICLE *vehicle, *other;
    PROJECTILE *projectile;
    OBJECT *shot;
    VECTOR3 src_pos, dst_pos;
    VECTOR3 local;
    sint32 angle;
    SVECTOR3 n;
    FUNCTION_MARKER(0x8003565C, "SLUS_005.10");

    switch (mode)
    {
        case 0:
            advance = event == NULL || (event->val_kind == OBJECT_EVENT_OBJECT ? event->val.object == NULL : event->val.scalar <= 0x80000000);
            weapon_update_mount(weapon, advance);
            return 0;
        case 13:
            return 5;
        case 14:
            return 0x8015;
        case 1:
            weapon->counter = 6;
            weapon->state = 5;
            return 0;
        case 11:
            projectile_spawn_mine(weapon, (VEHICLE *)event->val.object, 15, &projectile_mine_handler);
            count = weapon->counter - 1 & 0xFFFF;
            weapon->counter = count;
            if (count == 0)
                vehicle_remove_equipped_weapon(weapon);
            return 60;
        case 9:
            used = event->val.scalar & 0xFFF;
            if (used != 306 && used != 308)
                return 0;
            if (weapon->counter < 2)
                return -1;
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
                used = weapon->counter;
                if (used >= 6)
                    used = 6;
                shot->counter = used;
            }
            else
                used = 2;
            count = weapon->counter - used & 0xFFFF;
            weapon->counter = count;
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
                pos_x = vehicle->rigid.object.matrix.t[0];
                pos_z = vehicle->rigid.object.matrix.t[2];
                if ((navigation_cell_flags(pos_x, pos_z) & 0xFF) == 128)
                    return 1;
            }
            if ((random & 15) != 0)
                return 0;
            XASSERT(vehicle->target.object != NULL && vehicle->target.object->kind == 2);
            other = (VEHICLE *)vehicle->target.object;
            matrix_inverse_transform_long(&vehicle->rigid.object.matrix, other->rigid.object.matrix.t, local.v);
            if (local.z >= 0 || local.z <= -614400)
                return 0;
            angle = (sint32)((uint32)ratan2(local.x, local.z) << 20) >> 20;
            if (angle < 0)
                angle = -angle;
            if (angle < 1707)
                return 0;
            src_pos.x = other->rigid.object.matrix.t[0];
            src_pos.y = other->rigid.object.matrix.t[1];
            src_pos.z = other->rigid.object.matrix.t[2];
            dst_pos.x = vehicle->rigid.object.matrix.t[0];
            dst_pos.y = vehicle->rigid.object.matrix.t[1];
            dst_pos.z = vehicle->rigid.object.matrix.t[2];
            vector_dir(&n, &src_pos, &dst_pos);
            sum += other->rigid.vel.x / 128 * (uint32)n.x;
            sum += other->rigid.vel.y / 128 * (uint32)n.y;
            sum += other->rigid.vel.z / 128 * (uint32)n.z;
            return -local.z < (sint32)sum / 4096 * 60;
        default:
            return 0;
    }
}

const OBJECT_HANDLER weapon_type_5_handler = {weapon_type_5_callback};

static void vehicle_drop_weapon(VEHICLE *object, uint32 slot)
{
    OBJECT *detached;
    uint32 voice;
    const SOUND_BANK *table;
    FUNCTION_MARKER(0x8002C99C, "SLUS_005.10");
    XASSERT(slot < 3 && object->nodes[VEHICLE_NODE_WEAPON_0 + slot] != NULL);
    detached = object_detach_to_debris(object->nodes[VEHICLE_NODE_WEAPON_0 + slot]);
    detached->id = object->rigid.object.id;
    detached->debris.vel.x += object->rigid.vel.x / 128;
    detached->debris.vel.y += object->rigid.vel.y / 128;
    detached->debris.vel.z += object->rigid.vel.z / 128;
    voice = audio_find_voice();
    table = audio_playback.main_bank;
    audio_play_at_point(voice, table, 41, detached->matrix.t);
    if (detached->counter == 0)
        return;
    if (detached->state == 6)
        return;
    detached->handler = &weapon_pickup_handler;
    return;
}
