#include <string.h>

#include "game.h"
#include "weapon.h"

static const uint32 emitter_colors[3] = {0x8000080, 0x8008000, 0x8800000};
static const uint16 emitter_kinds[3] = {48, 46, 47};

static uint32 emitter_shell_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x80038CF8, "SLUS_005.10");
    if (mode != 5)
        return 0;
    object->animation = (RESOURCE_DATA){0};
    return 0xFFFFFFFF;
}

static const OBJECT_HANDLER emitter_shell_handler = {emitter_shell_callback};

static uint32 emitter_particle_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object;
    OBJECT *target;
    VEHICLE *vehicle;
    const SOUND_BANK *table;
    uint32 pos;
    uint32 velocity;
    uint32 z;
    uint32 x;
    sint32 height;
    uint32 voice;
    uint32 flags;
    const MATRIX *matrix;
    uint32 words[3], i, target_coord, object_coord, idx, color, shifted_y, shifted_z;
    VECTOR3 relative;
    sint32 player;
    VECTOR3_SHORT n;
    FUNCTION_MARKER(0x80038A0C, "SLUS_005.10");
    if (mode == 0)
    {
        pos = object->transform.t[0];
        velocity = projectile->velocity.v[0];
        object->transform.t[0] = pos + velocity;
        pos = object->transform.t[1];
        velocity = projectile->velocity.v[1];
        z = object->transform.t[2];
        object->transform.t[1] = pos + velocity;
        velocity = projectile->velocity.v[2];
        object->transform.t[2] = z + velocity;
        x = object->transform.t[0];
        z = object->transform.t[2];
        height = terrain_height_at(x, z);
        if (height >= object->transform.t[1])
            return 0;
    }
    else if (mode == 3)
    {
        target = event->contact->object;
        if (target->kind == 2)
        {
            player = target->id;
            vehicle = (VEHICLE *)target;
            vehicle->rigid.velocity.v[1] = 0xFFFD0580;
            vehicle->rigid.angular_velocity.v[2] = 50000;
            if (player < 0)
                (void)input_rumble_set_decay(~player, 255, 2, 128);
        }
    }
    else if (mode == 2)
    {
        (void)object_remove_registered(object);
        return 0xFFFFFFFF;
    }
    else if (mode == 5)
    {
        matrix = object_world_matrix(object);
        flags = object->flags;
        object->animation = (RESOURCE_DATA){0};
        object->flags = flags | 0x80;
        for (i = 0; i < 3; ++i)
            words[i] = matrix->t[i];
        for (i = 0; i < 3; ++i)
            object->transform.t[i] = words[i];
        target = projectile->target.object;
        if (target != 0)
        {
            for (i = 0; i < 3; ++i)
            {
                target_coord = target->pos.v[i];
                object_coord = matrix->t[i];
                relative.v[i] = target_coord - object_coord;
            }
            (void)vector_normalize_components(&relative, n.v);
            projectile->velocity.v[0] = (n.v[0] * 22888) >> 12;
            projectile->velocity.v[1] = (n.v[1] * 22888) >> 12;
            projectile->velocity.v[2] = (n.v[2] * 22888) >> 12;
        }
        else
        {
            (void)matrix_rotate_long(matrix, object->pos.v, projectile->velocity.v);
            velocity = (uint32)projectile->velocity.v[0] << 9;
            projectile->velocity.v[0] = (sint32)velocity >> 12;
            shifted_y = (uint32)projectile->velocity.v[1] << 9;
            shifted_z = (uint32)projectile->velocity.v[2] << 9;
            projectile->velocity.v[1] = (sint32)shifted_y >> 12;
            projectile->velocity.v[2] = (sint32)shifted_z >> 12;
        }
        (void)object_detach(object);
        (void)object_register(object);
        voice = audio_find_voice();
        table = object->resource->sound_bank;
        audio_play_at_point(voice, table, 0, matrix->t);
        idx = (sint8)object->state;
        XASSERT(idx < 3);
        color = emitter_colors[idx];
        (void)effect_flash_at(matrix->t, color);
        return 0xFFFFFFFF;
    }
    else
    {
        return 0;
    }
    voice = audio_find_voice();
    table = audio_playback.main_bank;
    audio_play_at_point(voice, table, 56, object->transform.t);
    (void)effect_spawn_at(object->transform.t, 22);
    (void)object_remove_registered(object);
    return 0xFFFFFFFF;
}

static const OBJECT_HANDLER emitter_particle_handler = {emitter_particle_callback};

static uint32 emitter_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object, *particle;
    RESOURCE *asset;
    OBJECT *created, *parent, *detached, *owner;
    uint32 y, velocity, pitch, yaw, timer, random, choice, kind;
    uint32 angle0, angle1, radius, owner_kind, trig_phase0, trig_phase1;
    sint32 product;
    uint32 ammo;
    uint32 flags;
    uint32 count;
    sint32 trig0;
    sint32 trig1;
    uint32 mixed;
    FUNCTION_MARKER(0x80038D18, "SLUS_005.10");
    if (mode != 0)
        return 0;
    y = object->pos.y;
    velocity = projectile->velocity.v[1];
    pitch = (uint16)object->rotation.x;
    yaw = (uint16)object->rotation.y;
    object->pos.y = y + velocity;
    object->rotation.x = pitch + 91;
    object->rotation.y = yaw + 68;
    if (event != NULL && event->val.scalar != 0)
        (void)object_update_matrix(object);
    velocity = projectile->velocity.v[1];
    if ((sint32)velocity < 0)
        projectile->velocity.v[1] = velocity + 56;
    else
        projectile->velocity.v[1] = 0;
    timer = projectile->timer[0] + 1;
    projectile->timer[0] = timer;
    if ((timer & 15) == 0)
    {
        random = random_next();
        choice = (random * 3) >> 15;
        asset = object->resource;
        XASSERT(choice < 3);
        kind = emitter_kinds[choice];
        created = object_create_hierarchy(asset, kind, &projectile_type, 8);
        particle = (PROJECTILE *)created;
        angle0 = random_next();
        angle1 = random_next();
        radius = object->extent;
        created->kind = 7;
        created->template_idx = 48;
        created->state = choice;
        owner_kind = object->id;
        created->id = owner_kind;
        trig_phase0 = angle0 & 0xFFF;
        trig_phase1 = angle1 & 0xFFF;
        trig0 = (sint16)rcos(trig_phase1);
        trig1 = (sint16)rsin(trig_phase0);
        mixed = (trig0 * trig1) / 4096;
        product = mixed * radius;
        created->pos.x = product / 4096;
        trig0 = (sint16)rsin(trig_phase1);
        product = trig0 * radius;
        created->pos.y = product / 4096;
        trig0 = (sint16)rcos(trig_phase1);
        trig1 = (sint16)rcos(trig_phase0);
        mixed = (trig0 * trig1) / 4096;
        product = mixed * radius;
        /* the original overwrites x again and leaves z untouched */
        created->pos.x = product / 4096;
        created->flags = 0x01800410;
        created->handler = &emitter_particle_handler;
        ammo = object->health;
        created->health = ammo;
        object_ref_set(&particle->target, created, projectile->target.object);
        owner = projectile->owned.owner.object;
        object_ref_set(&particle->owned.owner, created, owner);
        (void)object_update_matrix(created);
        (void)object_append_child(object, created);
        (void)object_schedule(created, 120);
    }
    if ((sint16)projectile->timer[0] != 240)
        return 0;
    parent = object_parent(object);
    ammo = parent->health;
    if (ammo == 0)
    {
        (void)vehicle_remove_equipped_weapon(parent);
    }
    else
    {
        flags = parent->flags;
        parent->flags = flags & 0xFFF7FFFF;
    }
    (void)object_advance_damage_stage(object);
    detached = object_detach(object);
    object_free_active_tree(detached);
    count = game_flow.special_effect_count;
    game_flow.special_effect_count = count - 1;
    return 0xFFFFFFFF;
}

static const OBJECT_HANDLER emitter_handler = {emitter_callback};

static uint32 weapon_emitter_callback(OBJECT *weapon, uint32 mode, const OBJECT_EVENT *event)
{
    VEHICLE *owner;
    PROJECTILE *projectile;
    OBJECT *created, *effect, *node, *tracked, *child;
    const OBJECT_TEMPLATE *desc;
    VECTOR3 src_pos, dst_pos;
    uint32 owner_kind, words[3], i;
    uint32 velocity, flags, voice;
    const RESOURCE *resource;
    const SOUND_BANK *bank;
    uint32 count, ammo;
    sint32 distance;
    static const uint8 dispatch[15] = {0, 1, 255, 255, 255, 5, 255, 255, 255, 255, 255, 11, 12, 13, 14};
    FUNCTION_MARKER(0x80038FC0, "SLUS_005.10");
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
            created = object_create_hierarchy(weapon->resource, 49, &projectile_type, 8);
            projectile = (PROJECTILE *)created;
            effect = object_create_hierarchy(resource_library[14u], 2, &object_base_type, 8);
            owner_kind = owner->rigid.object.id;
            created->id = owner_kind;
            for (i = 0; i < 3; ++i)
                words[i] = desc->pos.v[i];
            for (i = 0; i < 3; ++i)
                created->pos.v[i] = words[i];
            node = created->child;
            velocity = projectile->velocity.v[1];
            created->flags = 0x80;
            created->handler = &emitter_handler;
            created->health = 50;
            projectile->velocity.v[1] = velocity - 2048;
            tracked = owner->target.object;
            object_ref_set(&projectile->owned.owner, created, &owner->rigid.object);
            object_ref_set(&projectile->target, created, tracked);
            while (node != 0)
            {
                flags = node->flags;
                node->handler = &emitter_shell_handler;
                if ((flags & 0x10) != 0)
                    node->flags = flags | 0x400;
                node = node->next;
            }
            (void)object_update_extent(created);
            (void)object_enable_updates(created);
            (void)object_append_child(weapon, created);
            flags = effect->flags;
            effect->handler = &object_animation_release_handler;
            effect->flags = flags | 0x10;
            (void)object_attach_template(weapon, desc, effect);
            child = weapon->child;
            (void)object_restart_animation(child);
            if ((owner->rigid.object.flags & 4) == 0)
                (void)object_enable_animation(weapon);
            voice = audio_find_voice();
            resource = weapon->resource;
            bank = resource->sound_bank;
            (void)audio_start_effect(voice, bank, 1);
            count = game_flow.special_effect_count;
            ammo = weapon->health;
            flags = weapon->flags;
            game_flow.special_effect_count = count + 1;
            weapon->health = ammo - 1;
            weapon->flags = flags | 0x80000;
            return 360;
        case 12:
            owner = (VEHICLE *)event->val.object;
            if (game_flow.special_effect_count != 0)
                return 0;
            tracked = owner->target.object;
            XASSERT(tracked != NULL);
            src_pos = owner->rigid.object.pos;
            dst_pos = tracked->pos;
            distance = vector_distance(&src_pos, &dst_pos);
            return distance <= 0x12BFFF && distance > 0x32000;
        case 5:
            child = weapon->child;
            child->animation = (RESOURCE_DATA){0};
            (void)object_disable_animation(weapon);
            return 0xFFFFFFFF;
        case 14:
            return 0x801F;
        case 1:
            child = weapon->child;
            child->handler = &object_forward_parent_handler;
            flags = weapon->flags;
            weapon->health = 3;
            weapon->state = 6;
            weapon->flags = flags | 0x4000;
            return 0;
        case 255:
            return 0;
        default:
            game_fatal("Invalid emitter weapon mode");
    }
}

const OBJECT_HANDLER weapon_special_8_handler = {weapon_emitter_callback};
