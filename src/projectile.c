#include <string.h>

#include "game.h"
#include "projectile.h"

const OBJECT_TYPE projectile_type = {sizeof(PROJECTILE), NULL};

PROJECTILE *projectile_create(OBJECT *owner, OBJECT *weapon, uint32 kind, OBJECT *effect)
{
    const OBJECT_TEMPLATE *desc;
    PROJECTILE *projectile;
    OBJECT *object;
    const MATRIX *matrix;
    FUNCTION_MARKER(0x80031300u, "SLUS_005.10");
    desc = object_find_template(weapon, 0x8000u);
    object = (kind & 0x8000u) != 0u ? object_allocate(&projectile_type) : object_create_hierarchy(weapon->resource, kind & 0xFFFFu, &projectile_type, 8u);
    projectile = (PROJECTILE *)object;
    object_ref_set(&projectile->owned.owner, object, owner);
    object->flags = 0x800000u;
    object->kind = 7u;
    object->id = owner->id;
    if (desc != NULL)
        (void)object_compose_template_matrix(&object->transform.sdk, weapon, desc, NULL);
    else
    {
        matrix = object_world_matrix(weapon);
        memcpy(&object->transform.sdk, matrix, sizeof(*matrix));
    }
    memcpy(object->pos.v, object->transform.t, sizeof(object->pos.v));
    if (effect != NULL)
        (void)object_attach_template(weapon, desc, effect);
    return projectile;
}

uint32 projectile_handle_impact(PROJECTILE *projectile, OBJECT *target, uint32 has_contact, uint32 effect_kind, uint32 sound)
{
    OBJECT *object = &projectile->owned.object;
    VEHICLE *vehicle;
    uint32 kind;
    uint32 numerator;
    uint32 divisor;
    uint32 factor;
    sint32 product;
    uint32 i;
    uint32 voice;
    const OBJECT_HANDLER *callback;
    const SOUND_BANK *table;
    VECTOR3 force;
    sint32 component;
    sint32 player;
    sint32 sample;
    const OBJECT_EVENT event = {OBJECT_EVENT_SCALAR, {0}};
    FUNCTION_MARKER(0x80031454, "SLUS_005.10");
    if (has_contact != 0)
    {
        kind = target->kind;
        if (kind == 3)
            return 0;
        if (kind == 2)
        {
            vehicle = (VEHICLE *)target;
            numerator = object->health << 11;
            divisor = vehicle->rigid.mass;
            factor = divisor != 0 ? numerator / divisor : 0xFFFFFFFF;
            for (i = 0; i < 3; ++i)
            {
                product = projectile->velocity.v[i] * factor;
                component = product;
                if (component < -524288)
                    component = -524288;
                else if (component > 524288)
                    component = 524288;
                force.v[i] = component;
            }
            object_apply_force(&vehicle->rigid, force.v, object->transform.t);
            player = target->id;
            if (player < 0)
                input_rumble_set_decay(~(uint32)player, 255, 2, 128);
            if (vehicle->timer[VEHICLE_TIMER_VULNERABILITY] != 0)
                sound = 0xFFFFFFFF;
        }
    }
    sample = (sint16)sound;
    if (sample >= 0)
    {
        voice = audio_find_voice();
        table = audio_playback.main_bank;
        audio_play_at_point(voice, table, sample, object->transform.t);
    }
    effect_spawn_at(object->transform.t, effect_kind & 65535);
    callback = level_objects.handler;
    object_event(callback, object, 17, &event);
    object_remove_registered(object);
    return 0xFFFFFFFF;
}

static const VECTOR3 launcher_recoil = {.v = {0, 0, -131072}};

static uint32 projectile_falling_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object;
    COLLISION_CONTACT *contact = event != NULL ? event->contact : NULL;
    uint32 velocity_y, pos_x, velocity_x, pos_y, pos_z, velocity_z;
    uint32 flags;
    sint32 product_x;
    sint32 product_y;
    sint32 product_z;
    uint32 kind;
    OBJECT *child;
    RESOURCE *asset;
    FUNCTION_MARKER(0x80032AA4, "SLUS_005.10");
    if (mode == 3)
        return projectile_handle_impact(projectile, contact != NULL ? contact->object : NULL, contact != 0, 26, 55);
    if (mode == 0)
    {
        velocity_y = projectile->velocity.v[1];
        pos_x = object->pos.x;
        velocity_x = projectile->velocity.v[0];
        projectile->velocity.v[1] = velocity_y + 56;
        object->pos.x = pos_x + velocity_x;
        pos_y = object->pos.y;
        velocity_y = projectile->velocity.v[1];
        pos_z = object->pos.z;
        object->pos.y = pos_y + velocity_y;
        velocity_z = projectile->velocity.v[2];
        object->pos.z = pos_z + velocity_z;
        pos_x = object->pos.x;
        pos_y = object->pos.y;
        pos_z = object->pos.z;
        object->transform.t[0] = pos_x;
        object->transform.t[1] = pos_y;
        object->transform.t[2] = pos_z;
        flags = object->flags;
        if ((flags & 0x10000) != 0)
        {
            product_x = projectile->velocity.v[0] * 3968u;
            projectile->velocity.v[0] = product_x >> 12;
            product_y = projectile->velocity.v[1] * 3968u;
            product_z = projectile->velocity.v[2] * 3968u;
            projectile->velocity.v[1] = product_y >> 12;
            projectile->velocity.v[2] = product_z >> 12;
        }
    }
    else if (mode == 5)
    {
        model_destroy(object->model);
        child = object->child;
        (void)object_destroy_tree(child);
        flags = object->flags;
        kind = (flags & 0x10000) != 0 ? 31 : 19;
        asset = object->resource;
        (void)object_retarget_hierarchy(object, asset, kind, 8);
        flags = object->flags | 0x84;
        object->flags = flags;
        object->handler = (flags & 0x10000) != 0 ? &projectile_carrier_handler : &projectile_homing_handler;
        projectile->timer[0] = 480;
    }
    return 0;
}

static uint32 projectile_launcher_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object;
    COLLISION_CONTACT *contact = event != NULL ? event->contact : NULL;
    uint32 pos_x, pos_y, pos_z, velocity_x, velocity_y, velocity_z;
    OBJECT *target, *created, *child;
    RESOURCE *asset;
    uint32 voice, momentum_y, momentum_z;
    const SOUND_BANK *table;
    sint32 ground;
    sint32 player;
    VECTOR3 impulse;
    FUNCTION_MARKER(0x80033290, "SLUS_005.10");
    if (mode == 0)
    {
        pos_x = object->pos.x;
        velocity_x = projectile->velocity.v[0];
        object->pos.x = pos_x + velocity_x;
        pos_y = object->pos.y;
        velocity_y = projectile->velocity.v[1];
        pos_z = object->pos.z;
        object->pos.y = pos_y + velocity_y;
        velocity_z = projectile->velocity.v[2];
        object->pos.z = pos_z + velocity_z;
        pos_x = object->pos.x;
        pos_y = object->pos.y;
        pos_z = object->pos.z;
        object->transform.t[0] = pos_x;
        object->transform.t[1] = pos_y;
        object->transform.t[2] = pos_z;
        pos_x = object->pos.x;
        velocity_y = projectile->velocity.v[1];
        pos_z = object->pos.z;
        projectile->velocity.v[1] = velocity_y + 56;
        ground = terrain_height_at(pos_x, pos_z);
        if (ground < object->pos.y)
        {
            (void)effect_spawn_at(object->pos.v, 0);
            voice = audio_find_voice();
            table = audio_playback.main_bank;
            (void)audio_play_at_point(voice, table, 57, object->pos.v);
            (void)object_remove_with_level_event(object, 1);
            return 0xFFFFFFFF;
        }
        return 0;
    }
    if (mode != 3)
        return 0;
    if ((sint8)object->state == 0)
        return projectile_handle_impact(projectile, contact != NULL ? contact->object : NULL, contact != 0, 26, 57);
    target = contact->object;
    if (target->kind == 3)
        return 0;
    asset = resource_library[14u];
    created = object_create_hierarchy(asset, 43, &object_base_type, 8);
    created->flags = 52;
    pos_x = object->pos.x;
    pos_y = object->pos.y;
    pos_z = object->pos.z;
    created->pos.x = pos_x;
    created->pos.y = pos_y;
    created->pos.z = pos_z;
    child = created->child;
    created->handler = &object_animation_release_handler;
    child->handler = &object_forward_parent_handler;
    (void)object_activate(created);
    (void)effect_spawn_at(object->pos.v, 22);
    voice = audio_find_voice();
    table = audio_playback.main_bank;
    (void)audio_play_at_point(voice, table, 55, object->transform.t);
    target = contact->object;
    if (target->kind == 2)
    {
        impulse.v[0] = (projectile->velocity.v[0] * 96u);
        impulse.v[1] = (projectile->velocity.v[1] * 96u);
        impulse.v[2] = (projectile->velocity.v[2] * 96u);
        (void)object_apply_force(&((VEHICLE *)target)->rigid, impulse.v, object->transform.t);
        momentum_z = ((VEHICLE *)target)->rigid.angular_velocity.v[2];
        momentum_y = ((VEHICLE *)target)->rigid.angular_velocity.v[0];
        player = target->id;
        ((VEHICLE *)target)->rigid.velocity.v[1] = 0xFFFB8800;
        ((VEHICLE *)target)->rigid.angular_velocity.v[2] = momentum_z << 4;
        ((VEHICLE *)target)->rigid.angular_velocity.v[0] = momentum_y << 4;
        if (player < 0)
            (void)input_rumble_set_decay(~player, 255, 8, 32);
    }
    (void)object_remove_registered(object);
    return 0xFFFFFFFF;
}

PROJECTILE *projectile_spawn_falling(OBJECT *weapon, VEHICLE *owner, sint16 kind)
{
    PROJECTILE *projectile;
    OBJECT *created, *link;
    uint32 ammunition;
    VECTOR3 recoil;
    sint32 owner_velocity;
    sint32 dir;
    FUNCTION_MARKER(0x80032E48, "SLUS_005.10");
    projectile = projectile_create(&owner->rigid.object, weapon, kind, NULL);
    created = &projectile->owned.object;
    recoil.v[0] = created->transform.m[0][1] * 32;
    recoil.v[1] = created->transform.m[1][1] * 32;
    recoil.v[2] = created->transform.m[2][1] * 32;
    created->flags = 0x00800084;
    created->handler = &projectile_falling_handler;
    (void)object_register(created);
    owner_velocity = owner->rigid.velocity.v[0];
    dir = created->transform.m[0][1] * 1750;
    projectile->velocity.v[0] = owner_velocity / 128 - dir / 4096;
    owner_velocity = owner->rigid.velocity.v[1];
    dir = created->transform.m[1][1] * 1750;
    projectile->velocity.v[1] = owner_velocity / 128 - dir / 4096;
    owner_velocity = owner->rigid.velocity.v[2];
    dir = created->transform.m[2][1] * 1750;
    projectile->velocity.v[2] = owner_velocity / 128 - dir / 4096;
    link = owner->target.object;
    if (link == 0)
        link = &owner->rigid.object;
    object_ref_set(&projectile->target, &projectile->owned.object, link);
    (void)object_apply_force(&owner->rigid, recoil.v, created->pos.v);
    ammunition = weapon->health - 1;
    weapon->health = ammunition;
    if ((ammunition & 0xFFFF) == 0)
        (void)vehicle_remove_equipped_weapon(weapon);
    return projectile;
}

PROJECTILE *projectile_spawn_launcher(OBJECT *weapon, VEHICLE *owner, sint16 kind, uint16 parameter)
{
    PROJECTILE *projectile;
    RESOURCE *asset;
    OBJECT *weapon_child, *effect, *created;
    uint32 flags, voice, ammunition;
    const SOUND_BANK *table;
    sint32 owner_velocity;
    sint32 dir;
    VECTOR3 impulse;
    FUNCTION_MARKER(0x8003351C, "SLUS_005.10");
    asset = resource_library[14u];
    weapon_child = weapon->child;
    effect = object_create_hierarchy(asset, 4, &object_base_type, 8);
    projectile = projectile_create(&owner->rigid.object, weapon_child, kind, effect);
    created = &projectile->owned.object;
    created->flags = 0x00800094;
    created->health = parameter;
    created->handler = &projectile_launcher_handler;
    (void)object_register(created);
    projectile->timer[0] = 60;
    owner_velocity = owner->rigid.velocity.v[0];
    dir = created->transform.m[0][2] * 6;
    projectile->velocity.v[0] = owner_velocity / 128 + dir;
    owner_velocity = owner->rigid.velocity.v[1];
    dir = created->transform.m[1][2] * 6;
    projectile->velocity.v[1] = owner_velocity / 128 + dir;
    owner_velocity = owner->rigid.velocity.v[2];
    dir = created->transform.m[2][2] * 6;
    projectile->velocity.v[2] = owner_velocity / 128 + dir;
    effect->handler = &object_animation_release_handler;
    flags = owner->rigid.object.flags;
    if ((flags & 4) == 0)
        (void)object_enable_animation(effect);
    (void)matrix_rotate_long(&weapon_child->transform.sdk, launcher_recoil.v, impulse.v);
    (void)col_apply_impulse(&owner->rigid, impulse.v, weapon->pos.v);
    voice = audio_find_voice();
    table = audio_playback.main_bank;
    (void)audio_start_voice_at_point(voice, table, 48, created->pos.v);
    ammunition = weapon->health - 1;
    weapon->health = ammunition;
    if ((ammunition & 0xFFFF) == 0)
        (void)vehicle_remove_equipped_weapon(weapon);
    return projectile;
}

const OBJECT_HANDLER projectile_falling_handler = {projectile_falling_callback};
const OBJECT_HANDLER projectile_launcher_handler = {projectile_launcher_callback};

static const VECTOR3 spinning_recoil = {.v = {0, 0, -32768}};

static uint32 projectile_spinning_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 pos_x, target_coord;
    PROJECTILE *projectile = (PROJECTILE *)object;
    COLLISION_CONTACT *contact = event != NULL ? event->contact : NULL;
    OBJECT *target;
    uint32 object_coord, pos_y, pos_z, velocity, timer, voice;
    const SOUND_BANK *table;
    VECTOR3 delta;
    sint32 ground;
    MATRIX *matrix;
    FUNCTION_MARKER(0x80031BBC, "SLUS_005.10");
    if (mode == 0)
    {
        pos_x = object->pos.x;
        velocity = projectile->velocity.v[0];
        object->pos.x = pos_x + velocity;
        pos_y = object->pos.y;
        velocity = projectile->velocity.v[1];
        pos_z = object->pos.z;
        object->pos.y = pos_y + velocity;
        velocity = projectile->velocity.v[2];
        object->pos.z = pos_z + velocity;
        pos_x = object->pos.x;
        pos_y = object->pos.y;
        pos_z = object->pos.z;
        object->transform.t[0] = pos_x;
        object->transform.t[1] = pos_y;
        object->transform.t[2] = pos_z;
        matrix_rotate_axes(&object->transform.sdk, 0, 0, 512);
        if ((projectile->timer[0] & 31) == 0)
        {
            matrix = &object->transform.sdk;
            MatrixNormal(matrix, matrix);
        }
        timer = projectile->timer[0] - 1;
        projectile->timer[0] = timer;
        if ((timer & 65535) == 0)
        {
            object_remove_registered(object);
            return 0xFFFFFFFF;
        }
        pos_x = object->pos.x;
        pos_z = object->pos.z;
        ground = terrain_height_at(pos_x, pos_z);
        pos_y = object->pos.y;
        if ((sint32)pos_y < ground)
            return 0;
        voice = audio_find_voice();
        table = audio_playback.main_bank;
        audio_play_at_point(voice, table, 54, object->pos.v);
        effect_spawn_at(object->pos.v, 12);
        object_remove_with_level_event(object, 1);
        return 0xFFFFFFFF;
    }
    if (mode != 3)
        return 0;
    if ((object->flags & 0x10000) != 0)
    {
        target = contact->object;
        if (target->kind == 2)
        {
            object_coord = object->transform.t[0];
            target_coord = target->transform.t[0];
            delta.v[0] = object_coord - target_coord;
            object_coord = object->transform.t[1];
            target_coord = target->transform.t[1];
            delta.v[1] = object_coord - target_coord;
            object_coord = object->transform.t[2];
            target_coord = target->transform.t[2];
            delta.v[2] = object_coord - target_coord;
            matrix_load_transpose(&target->transform.sdk);
            matrix_rotate_loaded_long(projectile->velocity.v, projectile->velocity.v);
            matrix_rotate_loaded_long(delta.v, object->transform.t);
            MulRotMatrix0(&object->transform.sdk, &object->transform.sdk);
            object_list_remove(&object_active, object);
            object->handler = &projectile_attached_handler;
            projectile->timer[0] = 360;
            object_append_child(target, object);
            return 1;
        }
    }
    return projectile_handle_impact(projectile, contact != NULL ? contact->object : NULL, contact != 0, 12, 54);
}

static uint32 projectile_attached_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object;
    OBJECT *parent, *detached;
    uint32 timer, voice;
    const SOUND_BANK *table;
    FUNCTION_MARKER(0x80031AFC, "SLUS_005.10");
    if (mode != 0)
        return 0;
    parent = object_parent(object);
    col_apply_impulse(&((VEHICLE *)parent)->rigid, projectile->velocity.v, object->transform.t);
    timer = projectile->timer[0] - 1;
    projectile->timer[0] = timer;
    if ((timer & 65535) != 0)
        return 0;
    voice = audio_find_voice();
    table = audio_playback.main_bank;
    audio_play_at_point(voice, table, 54, object->transform.t);
    effect_spawn_at(object->transform.t, 16);
    parent = object_parent(object);
    vehicle_apply_damage_if_vulnerable((VEHICLE *)parent, -40, object->transform.t, 1);
    detached = object_detach(object);
    object_free_active_tree(detached);
    return 0xFFFFFFFF;
}

PROJECTILE *projectile_spawn_spinning(OBJECT *weapon, VEHICLE *owner, sint16 kind)
{
    PROJECTILE *projectile;
    OBJECT *object, *effect;
    uint32 flags, velocity, voice;
    const SOUND_BANK *samples;
    sint32 *pos;
    FUNCTION_MARKER(0x80031DFC, "SLUS_005.10");
    projectile = projectile_create(&owner->rigid.object, weapon, kind, NULL);
    object = &projectile->owned.object;
    pos = object->pos.v;
    effect = effect_spawn_at(pos, 2);
    flags = effect->flags;
    effect->flags = flags & ~16;
    memcpy(&effect->transform.sdk, &object->transform.sdk, sizeof(MATRIX));
    object->flags = 0x800084;
    flags = owner->timer[VEHICLE_TIMER_0];
    object->health = flags != 0 ? 160 : 80;
    object->handler = &projectile_spinning_handler;
    (void)object_register(object);
    velocity = owner->rigid.velocity.v[0];
    velocity = (sint32)velocity / 128;
    velocity += object->transform.m[0][2] * 4;
    projectile->velocity.v[0] = velocity;
    velocity = owner->rigid.velocity.v[1];
    velocity = (sint32)velocity / 128;
    velocity += object->transform.m[1][2] * 4;
    projectile->velocity.v[1] = velocity;
    velocity = owner->rigid.velocity.v[2];
    velocity = (sint32)velocity / 128;
    velocity += object->transform.m[2][2] * 4;
    projectile->velocity.v[2] = velocity;
    projectile->timer[0] = 240;
    voice = audio_find_voice();
    samples = audio_playback.main_bank;
    (void)audio_start_voice_at_point(voice, samples, 47, pos);
    (void)col_apply_impulse(&owner->rigid, spinning_recoil.v, weapon->pos.v);
    return projectile;
}

const OBJECT_HANDLER projectile_spinning_handler = {projectile_spinning_callback};
const OBJECT_HANDLER projectile_attached_handler = {projectile_attached_callback};

static uint32 projectile_primary_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object;
    OBJECT *target, *effect;
    uint32 voice, sample, kind, count;
    uint32 x, y, z, dx, dy, dz;
    sint32 ground;
    FUNCTION_MARKER(0x80031634, "SLUS_005.10");
    if (mode == 0)
    {
        x = object->pos.x;
        z = object->pos.z;
        ground = terrain_height_at(x, z);
        if (ground >= object->pos.y)
        {
            x = object->pos.x;
            dx = projectile->velocity.v[0];
            object->pos.x = x + dx;
            y = object->pos.y;
            dy = projectile->velocity.v[1];
            z = object->pos.z;
            object->pos.y = y + dy;
            dz = projectile->velocity.v[2];
            object->pos.z = z + dz;
            x = object->pos.x;
            y = object->pos.y;
            z = object->pos.z;
            object->transform.t[0] = x;
            object->transform.t[1] = y;
            object->transform.t[2] = z;
            count = (projectile->timer[0] - 1) & 0xFFFF;
            projectile->timer[0] = count;
            if (count != 0)
                return 0;
        }
        else
        {
            effect = effect_spawn_at(object->pos.v, 1);
            effect->rotation.z = random_next();
            (void)object_update_matrix(effect);
            voice = audio_find_voice();
            sample = (random_next() & 3) == 0 ? 64 : 61;
            audio_play_at_point(voice, audio_playback.main_bank, sample, object->pos.v);
        }
    }
    else if (mode == 3)
    {
        target = event->contact->object;
        if (target->kind == 3)
            return 0;
        effect = effect_spawn_at(object->pos.v, 1);
        effect->flags = effect->flags | 0x400;
        effect->rotation.z = random_next();
        (void)object_update_matrix(effect);
        if (target->kind != 2 || ((VEHICLE *)target)->timer[VEHICLE_TIMER_VULNERABILITY] == 0)
        {
            voice = audio_find_voice();
            sample = 64;
            if ((random_next() & 3) != 0)
            {
                sample = 62;
                if (target->kind != 2)
                {
                    kind = (uint16)target->id;
                    if (kind - 96 < 32)
                        sample = 62;
                    else if (kind - 64 < 32 || kind - 129 < 31)
                        sample = 63;
                    else
                        sample = 61;
                }
            }
            audio_play_at_point(voice, audio_playback.main_bank, sample, object->pos.v);
        }
    }
    else
    {
        return 0;
    }
    object_remove_registered(object);
    return 0xFFFFFFFF;
}

const OBJECT_HANDLER projectile_primary_handler = {projectile_primary_callback};

static const VECTOR3 ballistic_recoil = {.v = {0, 131072, 0}};

PROJECTILE *projectile_spawn_ballistic(OBJECT *weapon, VEHICLE *owner, sint16 kind, uint16 trail_kind, uint16 blast_strength)
{
    RESOURCE *asset;
    OBJECT *weapon_child, *effect, *created, *link;
    PROJECTILE *projectile;
    VECTOR3 src_pos, dst_pos;
    uint32 flags;
    sint32 distance;
    const SOUND_BANK *table;
    sint32 scale;
    sint32 owner_velocity;
    sint32 dir;
    VECTOR3 impulse;
    sint8 voice;
    FUNCTION_MARKER(0x800346CC, "SLUS_005.10");
    asset = resource_library[14u];
    weapon_child = weapon->child;
    effect = object_create_hierarchy(asset, 10, &object_base_type, 8);
    projectile = projectile_create(&owner->rigid.object, weapon_child, kind, effect);
    created = &projectile->owned.object;
    created->template_idx = trail_kind;
    created->flags = 0x00800490;
    created->health = blast_strength;
    created->handler = &projectile_ballistic_handler;
    (void)object_register(created);
    projectile->timer[0] = 0;
    link = owner->target.object;
    if (link == 0)
        link = &owner->rigid.object;
    object_ref_set(&projectile->target, &projectile->owned.object, link);
    memcpy(src_pos.v, created->transform.t, sizeof(src_pos.v));
    memcpy(dst_pos.v, link->transform.t, sizeof(dst_pos.v));
    distance = vector_distance(&src_pos, &dst_pos);
    scale = distance >> 9;
    if (scale < 4096)
        scale = 4096;
    else if (scale > 8192)
        scale = 8192;
    owner_velocity = owner->rigid.velocity.v[0];
    dir = created->transform.m[0][1] * scale;
    projectile->velocity.v[0] = owner_velocity / 128 - dir / 4096;
    owner_velocity = owner->rigid.velocity.v[1];
    dir = created->transform.m[1][1] * scale;
    projectile->velocity.v[1] = owner_velocity / 128 - dir / 4096;
    owner_velocity = owner->rigid.velocity.v[2];
    dir = created->transform.m[2][1] * scale;
    projectile->velocity.v[2] = owner_velocity / 128 - dir / 4096;
    (void)matrix_set_identity(&created->transform.sdk);
    flags = effect->flags;
    effect->handler = &object_animation_release_handler;
    effect->flags = flags | 0x410;
    flags = owner->rigid.object.flags;
    if ((flags & 4) == 0)
        (void)object_enable_animation(effect);
    (void)matrix_rotate_long(&weapon_child->transform.sdk, ballistic_recoil.v, impulse.v);
    (void)col_apply_impulse(&owner->rigid, impulse.v, weapon->pos.v);
    voice = audio_find_voice();
    created->voice = voice;
    table = audio_playback.main_bank;
    (void)audio_start_voice_at_point(voice, table, 52, created->pos.v);
    return projectile;
}

static const VECTOR3 mine_force = {.v = {0, -131072, 0}};
static const VECTOR3 mine_recoil = {.v = {0, 32768, 0}};

static uint32 projectile_step_mine(PROJECTILE *projectile)
{
    OBJECT *object = &projectile->owned.object;
    uint32 pos_x, pos_y, pos_z, velocity_x, velocity_y, velocity_z;
    uint32 volume, voice, shift, mask, timer, bounce;
    const SOUND_BANK *table;
    sint16 n[4];
    sint32 height;
    FUNCTION_MARKER(0x80034B5C, "SLUS_005.10");
    pos_x = object->pos.x;
    velocity_x = projectile->velocity.v[0];
    object->pos.x = pos_x + velocity_x;
    pos_y = object->pos.y;
    velocity_y = projectile->velocity.v[1];
    pos_z = object->pos.z;
    object->pos.y = pos_y + velocity_y;
    velocity_z = projectile->velocity.v[2];
    object->pos.z = pos_z + velocity_z;
    velocity_x = projectile->velocity.v[0];
    velocity_y = projectile->velocity.v[1];
    velocity_z = projectile->velocity.v[2];
    projectile->velocity.v[0] = velocity_x - ((sint32)velocity_x >> 4);
    projectile->velocity.v[1] = velocity_y - ((sint32)velocity_y >> 4);
    projectile->velocity.v[2] = velocity_z - ((sint32)velocity_z >> 4);
    pos_x = object->pos.x;
    pos_y = object->pos.y;
    pos_z = object->pos.z;
    object->transform.t[0] = pos_x;
    object->transform.t[1] = pos_y;
    object->transform.t[2] = pos_z;
    velocity_y = projectile->velocity.v[1];
    projectile->velocity.v[1] = velocity_y + 56;
    height = object_ground_height(object, object->pos.v, n, NULL);
    if (height >= object->pos.y)
        return 0;
    volume = audio_pos_volume(object->pos.v);
    object->pos.y = height;
    voice = audio_find_voice();
    shift = (sint16)projectile->timer[0];
    table = audio_playback.main_bank;
    shift &= 31;
    mask = (0x40004000 >> shift) + 0xFFFEFFFF;
    (void)audio_start_voice(voice, table, 50, (volume >> shift) & mask, voice);
    timer = projectile->timer[0];
    velocity_y = projectile->velocity.v[1];
    projectile->timer[0] = timer + 1;
    if ((sint32)velocity_y < 762)
        return 1;
    (void)matrix_from_n(&object->transform.sdk, n);
    velocity_y = projectile->velocity.v[1];
    velocity_x = projectile->velocity.v[0];
    velocity_z = projectile->velocity.v[2];
    bounce = -velocity_y;
    bounce += bounce >> 31;
    projectile->velocity.v[1] = (sint32)bounce >> 1;
    projectile->velocity.v[0] = (sint32)velocity_x >> 2;
    projectile->velocity.v[2] = (sint32)velocity_z >> 2;
    return 0;
}

static uint32 projectile_mine_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 flags;
    sint32 count;
    uint32 kind;
    uint32 voice;
    OBJECT_NODE *head;
    OBJECT *victim, *target;
    const OBJECT_HANDLER *callback;
    const SOUND_BANK *table;
    sint32 player;
    FUNCTION_MARKER(0x80034CEC, "SLUS_005.10");
    if (mode == 0)
    {
        if (projectile_step_mine((PROJECTILE *)object) == 0)
            return 0;
        object->id = 0;
        (void)object_disable_updates(object);
        flags = object->flags;
        object->flags = flags | 0x300;
        (void)object_list_add(&object_persistent_effects, object);
        count = object_list_count(&object_persistent_effects);
        if (count < 16)
            return 0;
        head = object_persistent_effects.head.next;
        victim = head->object;
        callback = victim->handler;
        if (callback != 0)
            (void)object_event(callback, victim, 2, NULL);
        return 0;
    }
    if (mode == 3)
    {
        target = event->contact->object;
        kind = target->kind;
        if (kind == 0)
            return 1;
        if (kind == 2)
        {
            (void)object_apply_force(&((VEHICLE *)target)->rigid, mine_force.v, object->pos.v);
            player = target->id;
            if (player < 0)
                (void)input_rumble_set_decay(~player, 255, 4, 64);
        }
    }
    else if (mode != 2)
    {
        return 0;
    }
    (void)object_list_remove(&object_persistent_effects, object);
    voice = audio_find_voice();
    table = audio_playback.main_bank;
    (void)audio_play_at_point(voice, table, 56, object->pos.v);
    (void)effect_spawn_at(object->pos.v, 0);
    (void)object_remove_with_level_event(object, 0);
    return 0xFFFFFFFF;
}

PROJECTILE *projectile_spawn_mine(OBJECT *weapon, VEHICLE *owner, sint16 kind, const OBJECT_HANDLER *callback)
{
    PROJECTILE *projectile;
    OBJECT *created;
    uint32 flags, lifetime, voice;
    const SOUND_BANK *table;
    sint32 owner_velocity, dir;
    FUNCTION_MARKER(0x800354E0, "SLUS_005.10");
    projectile = projectile_create(&owner->rigid.object, weapon, kind, NULL);
    created = &projectile->owned.object;
    flags = created->animation.data != NULL ? 0x00800084 : 0x00800080;
    created->flags = flags;
    lifetime = owner->timer[VEHICLE_TIMER_0] != 0 ? 300 : 150;
    created->health = lifetime;
    created->handler = callback;
    (void)object_register(created);
    (void)object_update_extent(created);
    projectile->timer[0] = 0;
    owner_velocity = owner->rigid.velocity.v[0];
    dir = created->transform.m[0][1];
    projectile->velocity.v[0] = owner_velocity / 128 - dir / 4;
    owner_velocity = owner->rigid.velocity.v[1];
    dir = created->transform.m[1][1];
    projectile->velocity.v[1] = owner_velocity / 128 - dir / 4;
    owner_velocity = owner->rigid.velocity.v[2];
    dir = created->transform.m[2][1];
    projectile->velocity.v[2] = owner_velocity / 128 - dir / 4;
    (void)col_apply_impulse(&owner->rigid, mine_recoil.v, weapon->pos.v);
    voice = audio_find_voice();
    table = audio_playback.main_bank;
    (void)audio_start_voice_at_point(voice, table, 49, created->pos.v);
    return projectile;
}

const OBJECT_HANDLER projectile_mine_handler = {projectile_mine_callback};

typedef struct MINE_PARTICLE
{
    OBJECT object;
    VECTOR3 velocity;
} MINE_PARTICLE;

static const OBJECT_TYPE mine_particle_type = {sizeof(MINE_PARTICLE), NULL};

static uint32 mine_particle_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    MINE_PARTICLE *particle = (MINE_PARTICLE *)object;
    uint32 pos, velocity, z;
    FUNCTION_MARKER(0x80034E70, "SLUS_005.10");
    if (mode == 0)
    {
        pos = object->transform.t[0];
        velocity = particle->velocity.v[0];
        object->transform.t[0] = pos + velocity;
        pos = object->transform.t[1];
        velocity = particle->velocity.v[1];
        z = object->transform.t[2];
        object->transform.t[1] = pos + velocity;
        velocity = particle->velocity.v[2];
        object->transform.t[2] = z + velocity;
    }
    else if (mode == 5)
    {
        object_remove_registered(object);
        return 0xFFFFFFFF;
    }
    return 0;
}

static const OBJECT_HANDLER mine_particle_handler = {mine_particle_callback};

static uint32 mine_child_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    sint8 state;
    RESOURCE_DATA stream;
    OBJECT *parent;
    uint32 clock, timer, voice;
    const SOUND_BANK *table;
    FUNCTION_MARKER(0x80034EF8, "SLUS_005.10");
    if (mode != 5)
        return 0;
    state = object->state;
    if (state == 0)
    {
        stream = resource_animation_stream(object->resource, 26);
        clock = game_clock.anim_tick;
        object->animation = stream;
        object->state = 1;
        object->health = 10;
        object->anim_tick = clock;
        parent = object_parent(object);
        effect_flash_at(parent->transform.t, 0x08800000);
    }
    else if (state == 1)
    {
        timer = object->health - 1;
        object->health = timer;
        if ((timer & 65535) != 0)
            return 0;
        stream = resource_animation_stream(object->resource, 27);
        clock = game_clock.anim_tick;
        object->animation = stream;
        object->state = 2;
        object->anim_tick = clock;
    }
    else if (state == 2)
    {
        parent = object_parent(object);
        effect_spawn_at(parent->transform.t, 23);
        voice = audio_find_voice();
        table = audio_playback.main_bank;
        audio_play_at_point(voice, table, 54, parent->transform.t);
        object_remove_registered(parent);
        return 0xFFFFFFFF;
    }
    return 0;
}

static const OBJECT_HANDLER mine_child_handler = {mine_child_callback};

static uint32 projectile_pull_mine_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *target, *created;
    RESOURCE *asset;
    const OBJECT_TEMPLATE *desc;
    MINE_PARTICLE *particle;
    uint32 random, kind, component0, component1, velocity, flags;
    const SOUND_BANK *table;
    VECTOR3 relative;
    sint32 player;
    sint16 n[4];
    sint8 voice;
    FUNCTION_MARKER(0x8003502C, "SLUS_005.10");
    if (mode == 2)
    {
        object->id = 0;
    }
    else if (mode == 0)
    {
        if (projectile_step_mine((PROJECTILE *)object) != 0)
        {
            (void)object_disable_updates(object);
            flags = object->flags;
            object->flags = flags | 0x100;
            (void)object_schedule(object, 120);
        }
    }
    else if (mode == 3)
    {
        target = event->contact->object;
        if (target->kind != 2)
            return 0;
        random = random_next();
        kind = (((random * 7) >> 15) - 32752) & 0xFFFF;
        desc = object_find_template(target, kind);
        component0 = object->transform.t[0];
        component1 = target->transform.t[0];
        relative.v[0] = component0 - component1;
        component0 = object->transform.t[1];
        component1 = target->transform.t[1];
        relative.v[1] = component0 - component1 - 20480;
        component0 = object->transform.t[2];
        component1 = target->transform.t[2];
        relative.v[2] = component0 - component1;
        (void)vector_normalize_components(&relative, n);
        velocity = ((VEHICLE *)target)->rigid.velocity.v[0];
        ((VEHICLE *)target)->rigid.velocity.v[0] = velocity + n[0] * 8;
        velocity = ((VEHICLE *)target)->rigid.velocity.v[1];
        ((VEHICLE *)target)->rigid.velocity.v[1] = velocity + n[1] * 8;
        velocity = ((VEHICLE *)target)->rigid.velocity.v[2];
        player = target->id;
        ((VEHICLE *)target)->rigid.velocity.v[2] = velocity + n[2] * 8;
        if (player < 0)
            (void)input_rumble_set_frames(~player, 4);
        if (desc != 0)
        {
            asset = resource_library[14u];
            created = object_create_hierarchy(asset, 21, &mine_particle_type, 8);
            particle = (MINE_PARTICLE *)created;
            (void)object_compose_template_matrix(&created->transform.sdk, target, desc, NULL);
            particle->velocity.v[0] = n[0];
            particle->velocity.v[1] = n[1];
            particle->velocity.v[2] = n[2];
            created->handler = &mine_particle_handler;
            created->flags = 180;
            (void)object_register(created);
        }
        if (object->child == 0)
        {
            asset = object->resource;
            created = object_create_hierarchy(asset, 25, &object_base_type, 8);
            created->flags = 16;
            created->pos.x = 0;
            created->pos.y = 0;
            created->pos.z = 0;
            created->handler = &mine_child_handler;
            (void)object_append_child(object, created);
            voice = audio_find_voice();
            object->voice = voice;
            table = audio_playback.main_bank;
            (void)audio_play_at_point(voice, table, 51, object->transform.t);
        }
    }
    else if (mode == 4)
    {
        voice = object->voice;
        (void)audio_stop_voice(voice, 4);
    }
    return 0;
}

static uint32 projectile_cluster_mine_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *target, *created;
    RESOURCE *asset;
    PROJECTILE *mine;
    uint32 flags, voice, count, owner_kind;
    const SOUND_BANK *table;
    uint32 pos_x, pos_y, pos_z, random, velocity;
    FUNCTION_MARKER(0x800352AC, "SLUS_005.10");
    if (mode == 2)
    {
        object->id = 0;
        return 0;
    }
    if (mode == 0)
    {
        if (projectile_step_mine((PROJECTILE *)object) != 0)
        {
            (void)object_disable_updates(object);
            flags = object->flags;
            object->flags = flags | 0x100;
            (void)object_schedule(object, 120);
        }
        return 0;
    }
    if (mode != 3)
        return 0;
    target = event->contact->object;
    if (target->kind != 2)
        return 0;
    if ((object->flags & 0x80) != 0)
        return 0;
    (void)effect_spawn_at(object->transform.t, 23);
    (void)effect_flash_at(object->transform.t, 0x08FFFFFF);
    voice = audio_find_voice();
    table = audio_playback.main_bank;
    (void)audio_start_effect(voice, table, 22);
    count = 0;
    if (object->health != 0)
    {
        do
        {
            asset = object->resource;
            created = object_create_hierarchy(asset, 15, &projectile_type, 0);
            mine = (PROJECTILE *)created;
            created->kind = 7;
            target = event->contact->object;
            owner_kind = (uint16)target->id;
            created->id = owner_kind;
            pos_x = object->pos.x;
            pos_y = object->pos.y;
            pos_z = object->pos.z;
            created->pos.x = pos_x;
            created->pos.y = pos_y;
            created->pos.z = pos_z;
            created->flags = 128;
            created->health = 150;
            created->handler = &projectile_mine_handler;
            mine->timer[0] = 0;
            random = random_next();
            velocity = ((random * 7629) >> 15) - 3814;
            mine->velocity.v[0] = velocity;
            mine->velocity.v[1] = 0xFFFFF415;
            random = random_next();
            velocity = ((random * 7629) >> 15) - 3814;
            mine->velocity.v[2] = velocity;
            (void)object_register(created);
            ++count;
        } while (count < object->health);
    }
    (void)object_remove_registered(object);
    return 0xFFFFFFFF;
}

const OBJECT_HANDLER projectile_pull_mine_handler = {projectile_pull_mine_callback};
const OBJECT_HANDLER projectile_cluster_mine_handler = {projectile_cluster_mine_callback};

static uint32 projectile_trail_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object, *copy;
    RESOURCE *asset;
    const OBJECT_TEMPLATE *desc;
    OBJECT *created, *target;
    VEHICLE *vehicle;
    OBJECT *owner;
    uint32 coord, velocity_component, pos_x, pos_y, pos_z, timer, kind;
    uint32 owner_kind, lifetime, remaining, words[3];
    uint32 flags, voice, random, slot;
    const SOUND_BANK *table;
    sint32 player;
    VECTOR3 impulse;
    FUNCTION_MARKER(0x800359C0, "SLUS_005.10");
    if (mode == 0)
    {
        coord = object->transform.t[0];
        velocity_component = projectile->velocity.v[0];
        object->transform.t[0] = coord + velocity_component;
        coord = object->transform.t[1];
        velocity_component = projectile->velocity.v[1];
        pos_z = object->transform.t[2];
        object->transform.t[1] = coord + velocity_component;
        velocity_component = projectile->velocity.v[2];
        object->transform.t[2] = pos_z + velocity_component;
        pos_x = object->transform.t[0];
        pos_y = object->transform.t[1];
        pos_z = object->transform.t[2];
        object->pos.x = pos_x;
        object->pos.y = pos_y;
        object->pos.z = pos_z;
        timer = projectile->timer[1] - 1;
        projectile->timer[1] = timer;
        if ((timer & 0xFFFF) != 0)
            return 0;
        if ((sint16)projectile->timer[0] == 0)
            return 0;
        asset = object->resource;
        kind = object->template_idx;
        created = object_create_hierarchy(asset, kind, &projectile_type, 8);
        copy = (PROJECTILE *)created;
        desc = object_find_template(object, 0x8000);
        owner_kind = (uint16)object->id;
        created->kind = 7;
        created->flags = 0x01800084;
        created->id = owner_kind;
        lifetime = object->health;
        created->handler = &projectile_trail_handler;
        created->health = lifetime;
        (void)object_activate(created);
        remaining = projectile->timer[0];
        copy->timer[1] = 3;
        copy->timer[0] = remaining - 1;
        words[0] = projectile->velocity.v[0];
        words[1] = projectile->velocity.v[1];
        words[2] = projectile->velocity.v[2];
        copy->velocity.v[0] = words[0];
        copy->velocity.v[1] = words[1];
        copy->velocity.v[2] = words[2];
        owner = projectile->owned.owner.object;
        object_ref_set(&copy->owned.owner, created, owner);
        memcpy(&created->transform.sdk, &object->transform.sdk, sizeof(created->transform.sdk));
        (void)matrix_transform_long(&object->transform.sdk, desc->pos.v, created->transform.t);
        return 0;
    }
    if (mode == 3)
    {
        (void)effect_spawn_sparks(object->pos.v);
        flags = object->flags;
        object->flags = flags | 0x20;
        voice = audio_find_voice();
        table = audio_playback.main_bank;
        (void)audio_play_at_point(voice, table, 65, object->transform.t);
        (void)effect_flash_at(object->transform.t, 0x08C0C000);
        target = event->contact->object;
        if (target->kind != 2)
            return 0;
        player = target->id;
        if (player < 0)
            (void)input_rumble_set_frames(~player, 20);
        random = random_next();
        if ((random * 10 >> 15) != 0)
            return 0;
        vehicle = (VEHICLE *)target;
        for (slot = 0; slot < 3; ++slot)
        {
            if (vehicle->timer[slot] != 0)
            {
                random = random_next();
                impulse.v[0] = ((random * 3051) >> 15) - 1525;
                impulse.v[1] = -4577;
                random = random_next();
                impulse.v[2] = ((random * 3051) >> 15) - 1525;
                (void)pickup_spawn_falling(0x80000 << slot, target->transform.t, impulse.v);
                vehicle->timer[slot] = 0;
            }
        }
        return 0;
    }
    if (mode == 5)
    {
        (void)object_remove_registered(object);
        return 0xFFFFFFFF;
    }
    return 0;
}

const OBJECT_HANDLER projectile_trail_handler = {projectile_trail_callback};

static uint32 projectile_knockback_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object;
    OBJECT *effect, *target, *sel;
    VEHICLE *vehicle;
    uint32 pos_x, pos_y, pos_z, velocity, timer, random;
    uint32 voice, flags, slot;
    const SOUND_BANK *table;
    const MATRIX *matrix;
    sint32 ground;
    VECTOR3 impulse;
    sint32 player;
    FUNCTION_MARKER(0x80036AD8, "SLUS_005.10");
    if (mode == 0)
    {
        pos_x = object->pos.x;
        velocity = projectile->velocity.v[0];
        object->pos.x = pos_x + velocity;
        pos_y = object->pos.y;
        velocity = projectile->velocity.v[1];
        pos_z = object->pos.z;
        object->pos.y = pos_y + velocity;
        velocity = projectile->velocity.v[2];
        object->pos.z = pos_z + velocity;
        pos_x = object->pos.x;
        pos_y = object->pos.y;
        pos_z = object->pos.z;
        object->transform.t[0] = pos_x;
        object->transform.t[1] = pos_y;
        object->transform.t[2] = pos_z;
        timer = projectile->timer[0] - 1;
        projectile->timer[0] = timer;
        if ((timer & 0xFFFF) != 0xFFFF)
        {
            pos_x = object->pos.x;
            pos_z = object->pos.z;
            ground = terrain_height_at(pos_x, pos_z);
            if (ground >= object->pos.y)
                return 0;
        }
        effect = effect_spawn_at(object->pos.v, 16);
        random = random_next();
        effect->rotation.z = random;
        (void)object_update_matrix(effect);
        voice = audio_find_voice();
        table = audio_playback.main_bank;
        (void)audio_play_at_point(voice, table, 57, object->pos.v);
        (void)object_remove_with_level_event(object, 1);
        return 0;
    }
    if (mode != 3)
        return 0;
    target = event->contact->object;
    if (target->kind == 3)
        return 0xFFFFFFFF;
    effect = effect_spawn_at(object->pos.v, 16);
    flags = effect->flags;
    effect->flags = flags | 0x400;
    random = random_next();
    effect->rotation.z = random;
    (void)object_update_matrix(effect);
    voice = audio_find_voice();
    table = audio_playback.main_bank;
    (void)audio_play_at_point(voice, table, 57, object->pos.v);
    if (target->kind == 2)
    {
        vehicle = (VEHICLE *)target;
        impulse.v[0] = (uint32)projectile->velocity.v[0] << 4;
        impulse.v[1] = (uint32)projectile->velocity.v[1] << 4;
        impulse.v[2] = (uint32)projectile->velocity.v[2] << 4;
        (void)object_apply_force(&vehicle->rigid, impulse.v, object->transform.t);
        player = target->id;
        if (player < 0)
            (void)input_rumble_set_frames(~player, 10);
        random = random_next();
        if ((random & 7) == 0)
        {
            random = random_next();
            slot = (random * 3) >> 15;
            sel = vehicle->nodes[VEHICLE_NODE_WEAPON_0 + slot];
            if (sel != 0)
            {
                matrix = object_world_matrix(sel);
                (void)effect_spawn_at(matrix->t, 45);
                (void)vehicle_remove_weapon(vehicle, slot);
            }
        }
    }
    (void)object_remove_with_level_event(object, 0);
    return 0xFFFFFFFF;
}

static uint32 projectile_stun_mine_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object;
    OBJECT *contact_object;
    uint32 x, y, z, velocity_x, velocity_y, velocity_z;
    sint32 product_y;
    sint32 product_z;
    uint32 flags;
    uint32 voice;
    uint32 random;
    const SOUND_BANK *table;
    uint32 rotation, spin;
    FUNCTION_MARKER(0x80037B94, "SLUS_005.10");
    if (mode == 0)
    {
        x = object->pos.x;
        velocity_x = projectile->velocity.v[0];
        object->pos.x = x + velocity_x;
        y = object->pos.y;
        velocity_y = projectile->velocity.v[1];
        z = object->pos.z;
        object->pos.y = y + velocity_y;
        velocity_z = projectile->velocity.v[2];
        object->pos.z = z + velocity_z;
        velocity_x = projectile->velocity.v[0];
        projectile->velocity.v[0] = (sint32)(velocity_x * 3968) >> 12;
        velocity_y = projectile->velocity.v[1];
        product_y = velocity_y * 3968;
        velocity_z = projectile->velocity.v[2];
        product_z = velocity_z * 3968;
        projectile->velocity.v[1] = product_y >> 12;
        projectile->velocity.v[2] = product_z >> 12;
        rotation = (uint16)object->rotation.z;
        spin = projectile->timer[1];
        object->rotation.z = rotation + spin;
        if (event != NULL && event->val.scalar != 0)
            (void)object_update_matrix(object);
        return 0;
    }
    if (mode == 3)
    {
        flags = object->flags;
        if ((flags & 0x10000) != 0)
            return 0;
        contact_object = event->contact->object;
        if (contact_object->kind != 2)
            return 0;
        object->flags = flags | 0x10000;
        voice = audio_find_voice();
        table = audio_playback.main_bank;
        audio_play_at_point(voice, table, 32, object->pos.v);
        random = random_next();
        if (((random * 5) >> 15) == 0)
        {
            contact_object = event->contact->object;
            (void)vehicle_stun((VEHICLE *)contact_object);
        }
        return 0;
    }
    if (mode == 5)
    {
        (void)object_remove_registered(object);
        return 0xFFFFFFFF;
    }
    return 0;
}

const OBJECT_HANDLER projectile_knockback_handler = {projectile_knockback_callback};
const OBJECT_HANDLER projectile_stun_mine_handler = {projectile_stun_mine_callback};

static uint32 fragment_blast_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *target;
    VEHICLE *vehicle;
    uint32 component0, component1, flags;
    VECTOR3 force;
    sint32 damage;
    FUNCTION_MARKER(0x8003935C, "SLUS_005.10");
    if (mode == 3)
    {
        target = event->contact->object;
        if (target->kind != 2)
            return 0;
        vehicle = (VEHICLE *)target;
        component0 = target->transform.t[0];
        component1 = object->transform.t[0];
        force.v[0] = (component0 - component1) << 1;
        component0 = target->transform.t[1];
        component1 = object->transform.t[1];
        force.v[1] = component0 - component1;
        component0 = target->transform.t[2];
        component1 = object->transform.t[2];
        force.v[2] = (component0 - component1) << 1;
        object_apply_force(&vehicle->rigid, force.v, object->transform.t);
        damage = -object->health;
        vehicle_apply_damage_if_vulnerable(vehicle, damage, effect_origin.v, 1);
        effect_flash_at(object->transform.t, 0x08404040);
        flags = object->flags;
        object->flags = flags | 32;
    }
    else if (mode == 5)
    {
        object_remove_registered(object);
        return 0xFFFFFFFF;
    }
    return 0;
}

static const OBJECT_HANDLER fragment_blast_handler = {fragment_blast_callback};

static uint32 projectile_fragment_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object;
    OBJECT *effect, *target;
    uint32 pos;
    uint32 velocity;
    uint32 z;
    uint32 x;
    sint32 height;
    uint32 flags;
    uint32 voice;
    const SOUND_BANK *table;
    FUNCTION_MARKER(0x80039458, "SLUS_005.10");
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
        velocity = projectile->velocity.v[1];
        z = object->transform.t[2];
        projectile->velocity.v[1] = velocity + 90;
        height = terrain_height_at(x, z);
        if (height >= object->transform.t[1])
            return 0;
        effect = effect_ground_at(object->transform.t, 0, 100);
        flags = effect->flags;
        effect->handler = &fragment_blast_handler;
        effect->flags = flags | 0x110;
        voice = audio_find_voice();
        table = audio_playback.main_bank;
        (void)audio_start_voice_at_point(voice, table, 56, object->transform.t);
        (void)object_remove_with_level_event(object, 1);
        return 0xFFFFFFFF;
    }
    if (mode == 3)
    {
        target = event->contact->object;
        if (target->kind == 2)
            (void)effect_flash_at(object->transform.t, 0x08404040);
        return projectile_handle_impact(projectile, event->contact != NULL ? event->contact->object : NULL, event->contact != NULL, 26, 56);
    }
    return 0;
}

static uint32 projectile_smoke_shell_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object;
    OBJECT *effect, *target;
    VEHICLE *vehicle;
    uint32 pos, velocity, z, words[3], i, x, height, voice;
    const SOUND_BANK *table;
    FUNCTION_MARKER(0x8003A9DC, "SLUS_005.10");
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
        for (i = 0; i < 3; ++i)
            words[i] = object->pos.v[i];
        for (i = 0; i < 3; ++i)
            object->transform.t[i] = words[i];
        x = object->pos.x;
        velocity = projectile->velocity.v[1];
        z = object->pos.z;
        projectile->velocity.v[1] = velocity + 56;
        height = terrain_height_at(x, z);
        if ((sint32)height >= object->pos.y)
            return 0;
        effect = effect_ground_at(object->pos.v, 46, 40);
        (void)object_align_ground(effect, effect->pos.v, &effect->transform.sdk);
        (void)object_remove_with_level_event(object, 1);
        return 0xFFFFFFFF;
    }
    if (mode == 3)
    {
        target = event->contact->object;
        (void)effect_ground_at(object->pos.v, 46, 0);
        (void)effect_spawn_at(object->pos.v, 12);
        voice = audio_find_voice();
        table = audio_playback.main_bank;
        audio_play_at_point(voice, table, 57, object->pos.v);
        if (target->kind == 2 && ((VEHICLE *)target)->timer[VEHICLE_TIMER_VULNERABILITY] == 0)
        {
            vehicle = (VEHICLE *)target;
            (void)effect_flash_at(target->transform.t, 0x080000FF);
            (void)vehicle_start_damage_smoke(vehicle);
        }
        (void)object_remove_with_level_event(object, 0);
        return 0xFFFFFFFF;
    }
    return 0;
}

const OBJECT_HANDLER projectile_fragment_handler = {projectile_fragment_callback};
const OBJECT_HANDLER projectile_smoke_shell_handler = {projectile_smoke_shell_callback};

static sint32 ballistic_divide_nonzero(sint32 numerator, sint32 divisor)
{
    if (numerator == (-2147483647 - 1) && divisor == -1)
        return numerator;
    return numerator / divisor;
}

static uint32 projectile_ballistic_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object;
    RESOURCE *asset;
    OBJECT *created, *node, *next, *child, *target;
    VEHICLE *vehicle;
    const void *removed;
    uint32 kind, flags, time;
    uint32 component0, component1, pos_x, pos_y, pos_z, velocity;
    uint32 root;
    uint32 divisor;
    sint32 term;
    uint32 quotient;
    sint32 error;
    uint32 count;
    const SOUND_BANK *table;
    sint32 phase;
    sint32 voice;
    sint32 variant;
    sint32 player;
    sint32 relative_x;
    uint32 relative_y;
    sint32 relative_z;
    sint32 ground;
    sint32 vertical_speed;
    uint64 sq_x, sq_z, radicand;
    FUNCTION_MARKER(0x8003403C, "SLUS_005.10");
    if (mode == 0)
    {
        if ((sint16)projectile->timer[0] < 20)
        {
            asset = resource_library[14u];
            kind = object->template_idx;
            created = object_create_hierarchy(asset, kind, &object_base_type, 8);
            flags = created->flags;
            phase = (sint16)game_clock.anim_tick;
            created->flags = flags | 0x410;
            time = phase * 2 - object->anim_tick;
            (void)object_animate(created, time);
            (void)object_prepend_child(object, created);
            time = projectile->timer[0];
            projectile->timer[0] = time + 1;
        }
        node = object->child;
        next = node->next;
        while (next != 0)
        {
            component0 = next->transform.t[0];
            component1 = projectile->velocity.v[0];
            node->transform.t[0] = component0 - component1;
            component0 = next->transform.t[1];
            component1 = projectile->velocity.v[1];
            node->transform.t[1] = component0 - component1;
            component0 = next->transform.t[2];
            component1 = projectile->velocity.v[2];
            node->transform.t[2] = component0 - component1;
            node = next;
            next = node->next;
        }
        velocity = projectile->velocity.v[0];
        node->transform.t[0] = -velocity;
        velocity = projectile->velocity.v[1];
        node->transform.t[1] = -velocity;
        velocity = projectile->velocity.v[2];
        node->transform.t[2] = -velocity;
        component0 = object->pos.x;
        component1 = projectile->velocity.v[0];
        object->pos.x = component0 + component1;
        component0 = object->pos.y;
        component1 = projectile->velocity.v[1];
        pos_z = object->pos.z;
        object->pos.y = component0 + component1;
        velocity = projectile->velocity.v[2];
        object->pos.z = pos_z + velocity;
        pos_x = object->pos.x;
        pos_y = object->pos.y;
        pos_z = object->pos.z;
        object->transform.t[0] = pos_x;
        object->transform.t[1] = pos_y;
        object->transform.t[2] = pos_z;
        velocity = projectile->velocity.v[1];
        if (velocity + 56 < 56)
        {
            voice = object->voice;
            table = audio_playback.main_bank;
            (void)audio_start_voice_at_point(voice, table, 53, object->pos.v);
            flags = object->flags;
            object->id = 0;
            object->flags = flags & 0xFFFFFFDF;
        }
        velocity = projectile->velocity.v[1];
        target = projectile->target.object;
        projectile->velocity.v[1] = velocity + 56;
        if (target != 0)
        {
            component0 = target->pos.x;
            component1 = object->pos.x;
            relative_x = component0 - component1;
            component0 = target->pos.y;
            component1 = object->pos.y;
            relative_y = component0 - component1;
            component0 = target->pos.z;
            component1 = object->pos.z;
            relative_z = component0 - component1;
            sq_x = (sint64)relative_x * relative_x;
            sq_z = (sint64)relative_z * relative_z;
            radicand = sq_x + sq_z;
            (void)math_sqrt64_approx(radicand);
            vertical_speed = projectile->velocity.v[1];
            sq_x = (sint64)vertical_speed * vertical_speed;
            term = relative_y * 112;
            radicand = sq_x + (sint64)term;
            root = math_sqrt64_approx(radicand);
            velocity = projectile->velocity.v[1];
            divisor = root - velocity;
            if ((sint64)radicand >= 0 && divisor != 0)
            {
                term = relative_x * 56u;
                quotient = ballistic_divide_nonzero(term, divisor);
                velocity = projectile->velocity.v[0];
                error = quotient - velocity;
                projectile->velocity.v[0] = velocity + error / 32;
                term = relative_z * 56u;
                quotient = ballistic_divide_nonzero(term, divisor);
                velocity = projectile->velocity.v[2];
                error = quotient - velocity;
                projectile->velocity.v[2] = velocity + error / 32;
            }
        }
        (void)object_update_extent(object);
        pos_x = object->pos.x;
        pos_z = object->pos.z;
        ground = terrain_height_at(pos_x, pos_z);
        if (ground >= object->pos.y)
            return 0;
        variant = (sint8)object->state;
        if (variant < 0 || variant > 2)
            return 0;
        if (variant < 2)
        {
            (void)effect_spawn_at(object->pos.v, 0);
            voice = object->voice;
            table = audio_playback.main_bank;
            (void)audio_play_at_point(voice, table, 57, object->pos.v);
        }
        else
        {
            count = object->health;
            created = effect_ground_at(object->pos.v, 39, count);
            flags = created->flags;
            table = audio_playback.main_bank;
            created->flags = flags | 0x10;
            voice = object->voice;
            (void)audio_play_at_point(voice, table, 57, object->pos.v);
            pos_x = object->pos.x;
            count = object->health;
            pos_z = object->pos.z;
            terrain_deform(pos_x, pos_z, count << 7);
            (void)effect_spawn_at(object->pos.v, 0);
            (void)effect_flash_at(object->pos.v, 0x08000080);
        }
        (void)object_remove_with_level_event(object, 1);
        return 0xFFFFFFFF;
    }
    if (mode == 3)
    {
        target = event->contact->object;
        if (target->kind == 3)
            return 0;
        variant = (sint8)object->state;
        if (variant == 0)
            return projectile_handle_impact(projectile, event->contact != NULL ? event->contact->object : NULL, event->contact != NULL, 26, 57);
        if (variant == 1)
        {
            asset = resource_library[14u];
            created = object_create_hierarchy(asset, 43, &object_base_type, 8);
            created->flags = 52;
            pos_x = object->pos.x;
            pos_y = object->pos.y;
            pos_z = object->pos.z;
            created->pos.x = pos_x;
            created->pos.y = pos_y;
            created->pos.z = pos_z;
            child = created->child;
            created->handler = &object_animation_release_handler;
            child->handler = &object_forward_parent_handler;
            (void)object_activate(created);
            (void)effect_spawn_at(object->pos.v, 22);
            voice = audio_find_voice();
            table = audio_playback.main_bank;
            (void)audio_play_at_point(voice, table, 55, object->transform.t);
            target = event->contact->object;
            if (target->kind == 2)
            {
                vehicle = (VEHICLE *)target;
                player = target->id;
                vehicle->rigid.velocity.v[1] = 0xFFF70F80;
                vehicle->rigid.inverse_inertia.x = (sint16)52000;
                vehicle->rigid.inverse_inertia.y = 0;
                if (player < 0)
                    (void)input_rumble_set_decay(~player, 255, 2, 128);
            }
            (void)object_remove_registered(object);
            return 0xFFFFFFFF;
        }
        if (variant == 2)
        {
            (void)effect_flash_at(object->pos.v, 0x08000080);
            target = event->contact->object;
            if (target->kind == 2 && (target->flags & 0x100000) != 0)
            {
                created = effect_ground_at(object->pos.v, 39, 0);
                (void)object_align_ground(created, created->pos.v, &created->transform.sdk);
                flags = created->flags;
                created->flags = flags | 0x10;
                pos_x = object->pos.x;
                count = object->health;
                pos_z = object->pos.z;
                terrain_deform(pos_x, pos_z, count << 8);
                return projectile_handle_impact(projectile, event->contact != NULL ? event->contact->object : NULL, event->contact != NULL, 26, 57);
            }
            (void)effect_ground_at(object->pos.v, 48, 200);
            voice = audio_find_voice();
            table = audio_playback.main_bank;
            (void)audio_start_voice_at_point(voice, table, 57, object->pos.v);
            (void)object_remove_registered(object);
            return 0xFFFFFFFF;
        }
    }
    else if (mode != 9)
    {
        return 0;
    }
    target = projectile->target.object;
    removed = mode == 3 ? (const void *)event->contact : (event != NULL ? (const void *)event->val.object : NULL);
    if ((const void *)target == removed)
    {
        object_ref_set(&projectile->target, object, projectile->owned.owner.object);
    }
    return 0;
}

const OBJECT_HANDLER projectile_ballistic_handler = {projectile_ballistic_callback};
