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
    FUNCTION_MARKER(0x80031300, "SLUS_005.10");
    desc = object_find_template(weapon, 0x8000);
    object = (kind & 0x8000) != 0 ? object_allocate(&projectile_type) : object_create_hierarchy(weapon->res, kind & 0xFFFF, &projectile_type, 8);
    projectile = (PROJECTILE *)object;
    object_ref_set(&projectile->owned.owner, object, owner);
    object->flags = 0x800000;
    object->kind = 7;
    object->id = owner->id;
#if USE_NET
    object_inherit_credit(object, owner);
#endif
    if (desc != NULL)
        object_compose_template_matrix(&object->matrix, weapon, desc, NULL);
    else
    {
        matrix = object_world_matrix(weapon);
        memcpy(&object->matrix, matrix, sizeof(*matrix));
    }
    object->pos.x = object->matrix.t[0];
    object->pos.y = object->matrix.t[1];
    object->pos.z = object->matrix.t[2];
    if (effect != NULL)
        object_attach_template(weapon, desc, effect);
    return projectile;
}

sint32 projectile_handle_impact(PROJECTILE *projectile, OBJECT *target, uint32 has_contact, uint32 effect_kind, uint32 sound)
{
    OBJECT *object = &projectile->owned.object;
    VEHICLE *vehicle;
    uint32 factor;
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
        if ((uint32)target->kind == 3)
            return 0;
        if ((uint32)target->kind == 2)
        {
            vehicle = (VEHICLE *)target;
            factor = (uint32)(object->counter << 11) / (uint32)vehicle->rigid.mass;
            for (i = 0; i < 3; ++i)
            {
                component = projectile->vel.v[i] * factor;
                if (component < -524288)
                    component = -524288;
                else if (component > 524288)
                    component = 524288;
                force.v[i] = component;
            }
            object_apply_force(&vehicle->rigid, force.v, object->matrix.t);
            player = target->id;
            if (player < 0)
                input_rumble_set_decay(~player, 255, 2, 128);
            if (vehicle->timer[VEHICLE_TIMER_VULNERABILITY] != 0)
                sound = 0xFFFFFFFF;
        }
    }
    sample = (sint16)sound;
    if (sample >= 0)
    {
        voice = audio_find_voice();
        table = audio_playback.main_bank;
        audio_play_at_point(voice, table, sample, object->matrix.t);
    }
    effect_spawn_at(object->matrix.t, effect_kind & 65535);
    callback = level_objects.handler;
    object_event(callback, object, 17, &event);
    object_remove_registered(object);
    return -1;
}

static const VECTOR3 launcher_recoil = {
    .v = {0, 0, -131072}
};

static sint32 projectile_falling_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object;
    COLLISION_CONTACT *contact = event != NULL ? event->contact : NULL;
    FUNCTION_MARKER(0x80032AA4, "SLUS_005.10");
    if (mode == 3)
        return projectile_handle_impact(projectile, contact != NULL ? contact->object : NULL, contact != 0, 26, 55);
    if (mode == 0)
    {
        projectile->vel.y += 56;
        object->pos.x += projectile->vel.x;
        object->pos.y += projectile->vel.y;
        object->pos.z += projectile->vel.z;
        object->matrix.t[0] = object->pos.x;
        object->matrix.t[1] = object->pos.y;
        object->matrix.t[2] = object->pos.z;
        if ((object->flags & 0x10000) != 0)
        {
            projectile->vel.x = (projectile->vel.x * 3968) >> 12;
            projectile->vel.y = (projectile->vel.y * 3968) >> 12;
            projectile->vel.z = (projectile->vel.z * 3968) >> 12;
        }
    }
    else if (mode == 5)
    {
        model_destroy(object->model);
        object_destroy_tree(object->child);
        object_retarget_hierarchy(object, object->res, ((object->flags & 0x10000) != 0 ? 31 : 19), 8);
        object->flags |= 0x84;
        object->handler = (object->flags & 0x10000) != 0 ? &projectile_carrier_handler : &projectile_homing_handler;
        projectile->timer[0] = 480;
    }
    return 0;
}

static sint32 projectile_launcher_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object;
    COLLISION_CONTACT *contact = event != NULL ? event->contact : NULL;
    OBJECT *target, *created, *child;
    uint32 voice;
    sint32 momentum_y;
    sint32 momentum_z;
    const SOUND_BANK *table;
    sint32 ground;
    sint32 player;
    VECTOR3 impulse;
    FUNCTION_MARKER(0x80033290, "SLUS_005.10");
    if (mode == 0)
    {
        object->pos.x += projectile->vel.x;
        object->pos.y += projectile->vel.y;
        object->pos.z += projectile->vel.z;
        object->matrix.t[0] = object->pos.x;
        object->matrix.t[1] = object->pos.y;
        object->matrix.t[2] = object->pos.z;
        projectile->vel.y += 56;
        ground = terrain_height_at(object->pos.x, object->pos.z);
        if (ground < object->pos.y)
        {
            effect_spawn_at(object->pos.v, 0);
            voice = audio_find_voice();
            table = audio_playback.main_bank;
            audio_play_at_point(voice, table, 57, object->pos.v);
            object_remove_with_level_event(object, 1);
            return -1;
        }
        return 0;
    }
    if (mode != 3)
        return 0;
    if (object->state == 0)
        return projectile_handle_impact(projectile, contact != NULL ? contact->object : NULL, contact != 0, 26, 57);
    if (contact->object->kind == 3)
        return 0;
    created = object_create_hierarchy(res_library[14], 43, &object_base_type, 8);
    created->flags = 52;
    created->pos = object->pos;
    child = created->child;
    created->handler = &object_anim_release_handler;
    child->handler = &object_forward_parent_handler;
    object_activate(created);
    effect_spawn_at(object->pos.v, 22);
    voice = audio_find_voice();
    table = audio_playback.main_bank;
    audio_play_at_point(voice, table, 55, object->matrix.t);
    target = contact->object;
    if (target->kind == 2)
    {
        impulse.x = projectile->vel.x * 96;
        impulse.y = projectile->vel.y * 96;
        impulse.z = projectile->vel.z * 96;
        object_apply_force(&((VEHICLE *)target)->rigid, impulse.v, object->matrix.t);
        momentum_z = ((VEHICLE *)target)->rigid.angular_vel.v[2];
        momentum_y = ((VEHICLE *)target)->rigid.angular_vel.v[0];
        player = target->id;
        ((VEHICLE *)target)->rigid.vel.v[1] = 0xFFFB8800;
        ((VEHICLE *)target)->rigid.angular_vel.v[2] = momentum_z * 16;
        ((VEHICLE *)target)->rigid.angular_vel.v[0] = momentum_y * 16;
        if (player < 0)
            input_rumble_set_decay(~player, 255, 8, 32);
    }
    object_remove_registered(object);
    return -1;
}

PROJECTILE *projectile_spawn_falling(OBJECT *weapon, VEHICLE *owner, sint16 kind)
{
    PROJECTILE *projectile;
    OBJECT *created, *link;
    VECTOR3 recoil;
    FUNCTION_MARKER(0x80032E48, "SLUS_005.10");
    projectile = projectile_create(&owner->rigid.object, weapon, kind, NULL);
    created = &projectile->owned.object;
    recoil.x = created->matrix.m[0][1] * 32;
    recoil.y = created->matrix.m[1][1] * 32;
    recoil.z = created->matrix.m[2][1] * 32;
    created->flags = 0x00800084;
    created->handler = &projectile_falling_handler;
    object_register(created);
    projectile->vel.x = owner->rigid.vel.x / 128 - created->matrix.m[0][1] * 1750 / 4096;
    projectile->vel.y = owner->rigid.vel.y / 128 - created->matrix.m[1][1] * 1750 / 4096;
    projectile->vel.z = owner->rigid.vel.z / 128 - created->matrix.m[2][1] * 1750 / 4096;
    link = owner->target.object;
    if (link == 0)
        link = &owner->rigid.object;
    object_ref_set(&projectile->target, &projectile->owned.object, link);
    object_apply_force(&owner->rigid, recoil.v, created->pos.v);
    --weapon->counter;
    if (weapon->counter == 0)
        vehicle_remove_equipped_weapon(weapon);
    return projectile;
}

PROJECTILE *projectile_spawn_launcher(OBJECT *weapon, VEHICLE *owner, sint16 kind, uint16 parameter)
{
    PROJECTILE *projectile;
    OBJECT *weapon_child, *effect, *created;
    uint32 voice;
    const SOUND_BANK *table;
    VECTOR3 impulse;
    FUNCTION_MARKER(0x8003351C, "SLUS_005.10");
    weapon_child = weapon->child;
    effect = object_create_hierarchy(res_library[14], 4, &object_base_type, 8);
    projectile = projectile_create(&owner->rigid.object, weapon_child, kind, effect);
    created = &projectile->owned.object;
    created->flags = 0x00800094;
    created->counter = parameter;
    created->handler = &projectile_launcher_handler;
    object_register(created);
    projectile->timer[0] = 60;
    projectile->vel.x = owner->rigid.vel.x / 128 + created->matrix.m[0][2] * 6;
    projectile->vel.y = owner->rigid.vel.y / 128 + created->matrix.m[1][2] * 6;
    projectile->vel.z = owner->rigid.vel.z / 128 + created->matrix.m[2][2] * 6;
    effect->handler = &object_anim_release_handler;
    if ((owner->rigid.object.flags & 4) == 0)
        object_enable_anim(effect);
    matrix_rotate_long(&weapon_child->matrix, launcher_recoil.v, impulse.v);
    col_apply_impulse(&owner->rigid, impulse.v, weapon->pos.v);
    voice = audio_find_voice();
    table = audio_playback.main_bank;
    audio_start_voice_at_point(voice, table, 48, created->pos.v);
    --weapon->counter;
    if (weapon->counter == 0)
        vehicle_remove_equipped_weapon(weapon);
    return projectile;
}

const OBJECT_HANDLER projectile_falling_handler = {projectile_falling_callback};
const OBJECT_HANDLER projectile_launcher_handler = {projectile_launcher_callback};

static const VECTOR3 spinning_recoil = {
    .v = {0, 0, -32768}
};

static sint32 projectile_spinning_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object;
    COLLISION_CONTACT *contact = event != NULL ? event->contact : NULL;
    OBJECT *target;
    uint32 voice;
    const SOUND_BANK *table;
    VECTOR3 delta;
    sint32 ground;
    MATRIX *matrix;
    FUNCTION_MARKER(0x80031BBC, "SLUS_005.10");
    if (mode == 0)
    {
        object->pos.x += projectile->vel.x;
        object->pos.y += projectile->vel.y;
        object->pos.z += projectile->vel.z;
        object->matrix.t[0] = object->pos.x;
        object->matrix.t[1] = object->pos.y;
        object->matrix.t[2] = object->pos.z;
        matrix_rotate_axes(&object->matrix, 0, 0, 512);
        if ((projectile->timer[0] & 31) == 0)
        {
            matrix = &object->matrix;
            MatrixNormal(matrix, matrix);
        }
        --projectile->timer[0];
        if (projectile->timer[0] == 0)
        {
            object_remove_registered(object);
            return -1;
        }
        ground = terrain_height_at(object->pos.x, object->pos.z);
        if (object->pos.y < ground)
            return 0;
        voice = audio_find_voice();
        table = audio_playback.main_bank;
        audio_play_at_point(voice, table, 54, object->pos.v);
        effect_spawn_at(object->pos.v, 12);
        object_remove_with_level_event(object, 1);
        return -1;
    }
    if (mode != 3)
        return 0;
    if ((object->flags & 0x10000) != 0)
    {
        target = contact->object;
        if (target->kind == 2)
        {
            delta.x = object->matrix.t[0] - target->matrix.t[0];
            delta.y = object->matrix.t[1] - target->matrix.t[1];
            delta.z = object->matrix.t[2] - target->matrix.t[2];
            matrix_load_transpose(&target->matrix);
            matrix_rotate_loaded_long(projectile->vel.v, projectile->vel.v);
            matrix_rotate_loaded_long(delta.v, object->matrix.t);
            MulRotMatrix0(&object->matrix, &object->matrix);
            object_list_remove(&object_active, object);
            object->handler = &projectile_attached_handler;
            projectile->timer[0] = 360;
            object_append_child(target, object);
            return 1;
        }
    }
    return projectile_handle_impact(projectile, contact != NULL ? contact->object : NULL, contact != 0, 12, 54);
}

static sint32 projectile_attached_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object;
    OBJECT *parent;
    uint32 voice;
    const SOUND_BANK *table;
    FUNCTION_MARKER(0x80031AFC, "SLUS_005.10");
    if (mode != 0)
        return 0;
    parent = object_parent(object);
    col_apply_impulse(&((VEHICLE *)parent)->rigid, projectile->vel.v, object->matrix.t);
    --projectile->timer[0];
    if (projectile->timer[0] != 0)
        return 0;
    voice = audio_find_voice();
    table = audio_playback.main_bank;
    audio_play_at_point(voice, table, 54, object->matrix.t);
    effect_spawn_at(object->matrix.t, 16);
    parent = object_parent(object);
    vehicle_hit_from((VEHICLE *)parent, -40, object->matrix.t, 1, object);
    object_free_active_tree(object_detach(object));
    return -1;
}

PROJECTILE *projectile_spawn_spinning(OBJECT *weapon, VEHICLE *owner, sint16 kind)
{
    PROJECTILE *projectile;
    OBJECT *object, *effect;
    uint32 vel, voice;
    const SOUND_BANK *samples;
    sint32 *pos;
    FUNCTION_MARKER(0x80031DFC, "SLUS_005.10");
    projectile = projectile_create(&owner->rigid.object, weapon, kind, NULL);
    object = &projectile->owned.object;
    pos = object->pos.v;
    effect = effect_spawn_at(pos, 2);
    effect->flags &= ~16;
    memcpy(&effect->matrix, &object->matrix, sizeof(MATRIX));
    object->flags = 0x800084;
    object->counter = (uint32)owner->timer[VEHICLE_TIMER_0] != 0 ? 160 : 80;
    object->handler = &projectile_spinning_handler;
    object_register(object);
    vel = owner->rigid.vel.x;
    vel = (sint32)vel / 128;
    vel += object->matrix.m[0][2] * 4;
    projectile->vel.x = vel;
    vel = owner->rigid.vel.y;
    vel = (sint32)vel / 128;
    vel += object->matrix.m[1][2] * 4;
    projectile->vel.y = vel;
    vel = owner->rigid.vel.z;
    vel = (sint32)vel / 128;
    vel += object->matrix.m[2][2] * 4;
    projectile->vel.z = vel;
    projectile->timer[0] = 240;
    voice = audio_find_voice();
    samples = audio_playback.main_bank;
    audio_start_voice_at_point(voice, samples, 47, pos);
    col_apply_impulse(&owner->rigid, spinning_recoil.v, weapon->pos.v);
    return projectile;
}

const OBJECT_HANDLER projectile_spinning_handler = {projectile_spinning_callback};
const OBJECT_HANDLER projectile_attached_handler = {projectile_attached_callback};

static sint32 projectile_primary_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object;
    OBJECT *target, *effect;
    uint32 voice, sample, kind, count;
    sint32 ground;
    FUNCTION_MARKER(0x80031634, "SLUS_005.10");
    if (mode == 0)
    {
        ground = terrain_height_at(object->pos.x, object->pos.z);
        if (ground >= object->pos.y)
        {
            object->pos.x += projectile->vel.x;
            object->pos.y += projectile->vel.y;
            object->pos.z += projectile->vel.z;
            object->matrix.t[0] = object->pos.x;
            object->matrix.t[1] = object->pos.y;
            object->matrix.t[2] = object->pos.z;
            count = projectile->timer[0] - 1 & 0xFFFF;
            projectile->timer[0] = count;
            if (count != 0)
                return 0;
        }
        else
        {
            effect = effect_spawn_at(object->pos.v, 1);
            effect->rot.z = random_next();
            object_update_matrix(effect);
            voice = audio_find_voice();
            audio_play_at_point(voice, audio_playback.main_bank, ((random_next() & 3) == 0 ? 64 : 61), object->pos.v);
        }
    }
    else if (mode == 3)
    {
        target = event->contact->object;
        if (target->kind == 3)
            return 0;
        effect = effect_spawn_at(object->pos.v, 1);
        effect->flags |= 0x400;
        effect->rot.z = random_next();
        object_update_matrix(effect);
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
    return -1;
}

const OBJECT_HANDLER projectile_primary_handler = {projectile_primary_callback};

static const VECTOR3 ballistic_recoil = {
    .v = {0, 131072, 0}
};

PROJECTILE *projectile_spawn_ballistic(OBJECT *weapon, VEHICLE *owner, sint16 kind, uint16 trail_kind, uint16 blast_strength)
{
    OBJECT *weapon_child, *effect, *created, *link;
    PROJECTILE *projectile;
    VECTOR3 src_pos, dst_pos;
    const SOUND_BANK *table;
    sint32 scale;
    VECTOR3 impulse;
    sint8 voice;
    FUNCTION_MARKER(0x800346CC, "SLUS_005.10");
    weapon_child = weapon->child;
    effect = object_create_hierarchy(res_library[14], 10, &object_base_type, 8);
    projectile = projectile_create(&owner->rigid.object, weapon_child, kind, effect);
    created = &projectile->owned.object;
    created->tpl = trail_kind;
    created->flags = 0x00800490;
    created->counter = blast_strength;
    created->handler = &projectile_ballistic_handler;
    object_register(created);
    projectile->timer[0] = 0;
    link = owner->target.object;
    if (link == 0)
        link = &owner->rigid.object;
    object_ref_set(&projectile->target, &projectile->owned.object, link);
    src_pos.x = created->matrix.t[0];
    src_pos.y = created->matrix.t[1];
    src_pos.z = created->matrix.t[2];
    dst_pos.x = link->matrix.t[0];
    dst_pos.y = link->matrix.t[1];
    dst_pos.z = link->matrix.t[2];
    scale = (sint32)vector_distance(&src_pos, &dst_pos) >> 9;
    if (scale < 4096)
        scale = 4096;
    else if (scale > 8192)
        scale = 8192;
    projectile->vel.x = owner->rigid.vel.x / 128 - created->matrix.m[0][1] * scale / 4096;
    projectile->vel.y = owner->rigid.vel.y / 128 - created->matrix.m[1][1] * scale / 4096;
    projectile->vel.z = owner->rigid.vel.z / 128 - created->matrix.m[2][1] * scale / 4096;
    matrix_set_identity(&created->matrix);
    effect->handler = &object_anim_release_handler;
    effect->flags |= 0x410;
    if ((owner->rigid.object.flags & 4) == 0)
        object_enable_anim(effect);
    matrix_rotate_long(&weapon_child->matrix, ballistic_recoil.v, impulse.v);
    col_apply_impulse(&owner->rigid, impulse.v, weapon->pos.v);
    voice = audio_find_voice();
    created->voice = voice;
    table = audio_playback.main_bank;
    audio_start_voice_at_point(voice, table, 52, created->pos.v);
    return projectile;
}

static const VECTOR3 mine_force = {
    .v = {0, -131072, 0}
};
static const VECTOR3 mine_recoil = {
    .v = {0, 32768, 0}
};

static uint32 projectile_step_mine(PROJECTILE *projectile)
{
    OBJECT *object = &projectile->owned.object;
    uint32 volume, voice, shift, bounce;
    const SOUND_BANK *table;
    sint16 n[4];
    sint32 height;
    FUNCTION_MARKER(0x80034B5C, "SLUS_005.10");
    object->pos.x += projectile->vel.x;
    object->pos.y += projectile->vel.y;
    object->pos.z += projectile->vel.z;
    projectile->vel.x -= projectile->vel.x >> 4;
    projectile->vel.y -= projectile->vel.y >> 4;
    projectile->vel.z -= projectile->vel.z >> 4;
    object->matrix.t[0] = object->pos.x;
    object->matrix.t[1] = object->pos.y;
    object->matrix.t[2] = object->pos.z;
    projectile->vel.y += 56;
    height = object_ground_height(object, object->pos.v, n, NULL);
    if (height >= object->pos.y)
        return 0;
    volume = audio_pos_volume(object->pos.v);
    object->pos.y = height;
    voice = audio_find_voice();
    shift = projectile->timer[0];
    table = audio_playback.main_bank;
    shift &= 31;
    audio_start_voice(voice, table, 50, volume >> shift & (0x40004000 >> shift) + 0xFFFEFFFF, voice);
    projectile->timer[0] += 1;
    if (projectile->vel.y < 762)
        return 1;
    matrix_from_n(&object->matrix, n);
    bounce = -projectile->vel.y;
    bounce += bounce >> 31;
    projectile->vel.y = (sint32)bounce >> 1;
    projectile->vel.x >>= 2;
    projectile->vel.z >>= 2;
    return 0;
}

static sint32 projectile_mine_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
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
        object_disable_updates(object);
        object->flags |= 0x300;
        object_list_add(&object_persistent_effects, object);
        if ((sint32)object_list_count(&object_persistent_effects) < 16)
            return 0;
        head = object_persistent_effects.head.next;
        victim = head->object;
        callback = victim->handler;
        if (callback != 0)
            object_event(callback, victim, 2, NULL);
        return 0;
    }
    if (mode == 3)
    {
        target = event->contact->object;
        if ((uint32)target->kind == 0)
            return 1;
        if ((uint32)target->kind == 2)
        {
            object_apply_force(&((VEHICLE *)target)->rigid, mine_force.v, object->pos.v);
            player = target->id;
            if (player < 0)
                input_rumble_set_decay(~player, 255, 4, 64);
        }
    }
    else if (mode != 2)
    {
        return 0;
    }
    object_list_remove(&object_persistent_effects, object);
    voice = audio_find_voice();
    table = audio_playback.main_bank;
    audio_play_at_point(voice, table, 56, object->pos.v);
    effect_spawn_at(object->pos.v, 0);
    object_remove_with_level_event(object, 0);
    return -1;
}

PROJECTILE *projectile_spawn_mine(OBJECT *weapon, VEHICLE *owner, sint16 kind, const OBJECT_HANDLER *callback)
{
    PROJECTILE *projectile;
    OBJECT *created;
    uint32 voice;
    const SOUND_BANK *table;
    FUNCTION_MARKER(0x800354E0, "SLUS_005.10");
    projectile = projectile_create(&owner->rigid.object, weapon, kind, NULL);
    created = &projectile->owned.object;
    created->flags = (uint32)(created->anim.data != NULL ? 0x00800084 : 0x00800080);
    created->counter = (owner->timer[VEHICLE_TIMER_0] != 0 ? 300 : 150);
    created->handler = callback;
    object_register(created);
    object_update_extent(created);
    projectile->timer[0] = 0;
    projectile->vel.x = owner->rigid.vel.x / 128 - created->matrix.m[0][1] / 4;
    projectile->vel.y = owner->rigid.vel.y / 128 - created->matrix.m[1][1] / 4;
    projectile->vel.z = owner->rigid.vel.z / 128 - created->matrix.m[2][1] / 4;
    col_apply_impulse(&owner->rigid, mine_recoil.v, weapon->pos.v);
    voice = audio_find_voice();
    table = audio_playback.main_bank;
    audio_start_voice_at_point(voice, table, 49, created->pos.v);
    return projectile;
}

const OBJECT_HANDLER projectile_mine_handler = {projectile_mine_callback};

const OBJECT_TYPE mine_particle_type = {sizeof(MINE_PARTICLE), NULL};

static sint32 mine_particle_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    MINE_PARTICLE *particle = (MINE_PARTICLE *)object;
    FUNCTION_MARKER(0x80034E70, "SLUS_005.10");
    if (mode == 0)
    {
        object->matrix.t[0] += particle->vel.x;
        object->matrix.t[1] += particle->vel.y;
        object->matrix.t[2] += particle->vel.z;
    }
    else if (mode == 5)
    {
        object_remove_registered(object);
        return -1;
    }
    return 0;
}

const OBJECT_HANDLER mine_particle_handler = {mine_particle_callback};

static sint32 mine_child_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    RESOURCE_DATA stream;
    OBJECT *parent;
    uint32 voice;
    const SOUND_BANK *table;
    FUNCTION_MARKER(0x80034EF8, "SLUS_005.10");
    if (mode != 5)
        return 0;
    if (object->state == 0)
    {
        stream = res_anim_stream(object->res, 26);
        object->anim_tick = game_clock.anim_tick;
        object->anim = stream;
        object->state = 1;
        object->counter = 10;
        parent = object_parent(object);
        effect_flash_at(parent->matrix.t, 0x08800000);
    }
    else if (object->state == 1)
    {
        --object->counter;
        if (object->counter != 0)
            return 0;
        stream = res_anim_stream(object->res, 27);
        object->anim_tick = game_clock.anim_tick;
        object->anim = stream;
        object->state = 2;
    }
    else if (object->state == 2)
    {
        parent = object_parent(object);
        effect_spawn_at(parent->matrix.t, 23);
        voice = audio_find_voice();
        table = audio_playback.main_bank;
        audio_play_at_point(voice, table, 54, parent->matrix.t);
        object_remove_registered(parent);
        return -1;
    }
    return 0;
}

const OBJECT_HANDLER mine_child_handler = {mine_child_callback};

static sint32 projectile_pull_mine_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *target, *created;
    const OBJECT_TEMPLATE *desc;
    MINE_PARTICLE *particle;
    sint32 vel;
    const SOUND_BANK *table;
    VECTOR3 relative;
    sint32 player;
    SVECTOR3 n;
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
            object_disable_updates(object);
            object->flags |= 0x100;
            object_schedule(object, 120);
        }
    }
    else if (mode == 3)
    {
        target = event->contact->object;
        if (target->kind != 2)
            return 0;
        desc = object_find_template(target, ((random_next() * 7) >> 15) - 32752 & 0xFFFF);
        relative.x = object->matrix.t[0] - target->matrix.t[0];
        relative.y = object->matrix.t[1] - target->matrix.t[1] - 20480;
        relative.z = object->matrix.t[2] - target->matrix.t[2];
        vector_normalize_components(&relative, &n);
        vel = ((VEHICLE *)target)->rigid.vel.v[0];
        ((VEHICLE *)target)->rigid.vel.v[0] = vel + n.x * 8;
        vel = ((VEHICLE *)target)->rigid.vel.v[1];
        ((VEHICLE *)target)->rigid.vel.v[1] = vel + n.y * 8;
        vel = ((VEHICLE *)target)->rigid.vel.v[2];
        player = target->id;
        ((VEHICLE *)target)->rigid.vel.v[2] = vel + n.z * 8;
        if (player < 0)
            input_rumble_set_frames(~player, 4);
        if (desc != 0)
        {
            created = object_create_hierarchy(res_library[14], 21, &mine_particle_type, 8);
            particle = (MINE_PARTICLE *)created;
            object_compose_template_matrix(&created->matrix, target, desc, NULL);
            particle->vel.x = n.x;
            particle->vel.y = n.y;
            particle->vel.z = n.z;
            created->handler = &mine_particle_handler;
            created->flags = 180;
            object_register(created);
        }
        if (object->child == 0)
        {
            created = object_create_hierarchy(object->res, 25, &object_base_type, 8);
            created->flags = 16;
            created->pos.x = 0;
            created->pos.y = 0;
            created->pos.z = 0;
            created->handler = &mine_child_handler;
            object_append_child(object, created);
            voice = audio_find_voice();
            object->voice = voice;
            table = audio_playback.main_bank;
            audio_play_at_point(voice, table, 51, object->matrix.t);
        }
    }
    else if (mode == 4)
    {
        audio_stop_voice(object->voice, 4);
    }
    return 0;
}

static sint32 projectile_cluster_mine_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *created;
    PROJECTILE *mine;
    uint32 voice, count;
    const SOUND_BANK *table;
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
            object_disable_updates(object);
            object->flags |= 0x100;
            object_schedule(object, 120);
        }
        return 0;
    }
    if (mode != 3 || event->contact->object->kind != 2 || (object->flags & 0x80) != 0)
        return 0;
    effect_spawn_at(object->matrix.t, 23);
    effect_flash_at(object->matrix.t, 0x08FFFFFF);
    voice = audio_find_voice();
    table = audio_playback.main_bank;
#if USE_NET
    if (input_players_active())
        audio_start_voice_at_point(voice, table, 22, object->matrix.t);
    else
#endif
        audio_start_effect(voice, table, 22);
    count = 0;
    if (object->counter != 0)
    {
        do
        {
            created = object_create_hierarchy(object->res, 15, &projectile_type, 0);
            mine = (PROJECTILE *)created;
#if USE_NET
            object_inherit_credit(created, object);
#endif
            created->kind = 7;
            created->id = event->contact->object->id;
            created->pos = object->pos;
            created->flags = 128;
            created->counter = 150;
            created->handler = &projectile_mine_handler;
            mine->timer[0] = 0;
            mine->vel.x = ((random_next() * 7629) >> 15) - 3814;
            mine->vel.y = 0xFFFFF415;
            mine->vel.z = ((random_next() * 7629) >> 15) - 3814;
            object_register(created);
            ++count;
        } while (count < object->counter);
    }
    object_remove_registered(object);
    return -1;
}

const OBJECT_HANDLER projectile_pull_mine_handler = {projectile_pull_mine_callback};
const OBJECT_HANDLER projectile_cluster_mine_handler = {projectile_cluster_mine_callback};

static sint32 projectile_trail_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object, *copy;
    const OBJECT_TEMPLATE *desc;
    OBJECT *created, *target;
    VEHICLE *vehicle;
    uint32 voice, slot;
    const SOUND_BANK *table;
    sint32 player;
    VECTOR3 impulse;
    FUNCTION_MARKER(0x800359C0, "SLUS_005.10");
    if (mode == 0)
    {
        object->matrix.t[0] += projectile->vel.x;
        object->matrix.t[1] += projectile->vel.y;
        object->matrix.t[2] += projectile->vel.z;
        object->pos.x = object->matrix.t[0];
        object->pos.y = object->matrix.t[1];
        object->pos.z = object->matrix.t[2];
        --projectile->timer[1];
        if (projectile->timer[1] != 0 || projectile->timer[0] == 0)
            return 0;
        created = object_create_hierarchy(object->res, object->tpl, &projectile_type, 8);
        copy = (PROJECTILE *)created;
        desc = object_find_template(object, 0x8000);
        created->kind = 7;
        created->flags = 0x01800084;
        created->id = object->id;
        created->handler = &projectile_trail_handler;
        created->counter = object->counter;
        object_activate(created);
        copy->timer[1] = 3;
        copy->timer[0] = projectile->timer[0] - 1;
        copy->vel = projectile->vel;
        object_ref_set(&copy->owned.owner, created, projectile->owned.owner.object);
#if USE_NET
        object_inherit_credit(created, object);
#endif
        memmove(&created->matrix, &object->matrix, sizeof(created->matrix));
        matrix_transform_long(&object->matrix, desc->pos.v, created->matrix.t);
        return 0;
    }
    if (mode == 3)
    {
        effect_spawn_sparks(object->pos.v);
        object->flags |= 0x20;
        voice = audio_find_voice();
        table = audio_playback.main_bank;
        audio_play_at_point(voice, table, 65, object->matrix.t);
        effect_flash_at(object->matrix.t, 0x08C0C000);
        target = event->contact->object;
        if (target->kind != 2)
            return 0;
        player = target->id;
        if (player < 0)
            input_rumble_set_frames(~player, 20);
        if (((sint32)random_next() * 10) >> 15 != 0)
            return 0;
        vehicle = (VEHICLE *)target;
        for (slot = 0; slot < 3; ++slot)
        {
            if (vehicle->timer[slot] != 0)
            {
                impulse.x = (((sint32)random_next() * 3051) >> 15) - 1525;
                impulse.y = -4577;
                impulse.z = (((sint32)random_next() * 3051) >> 15) - 1525;
                pickup_spawn_falling(0x80000 << slot, target->matrix.t, impulse.v);
                vehicle->timer[slot] = 0;
            }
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

const OBJECT_HANDLER projectile_trail_handler = {projectile_trail_callback};

static sint32 projectile_knockback_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object;
    OBJECT *effect, *target, *sel;
    VEHICLE *vehicle;
    uint32 voice, slot;
    const SOUND_BANK *table;
    const MATRIX *matrix;
    sint32 ground;
    VECTOR3 impulse;
    sint32 player;
    FUNCTION_MARKER(0x80036AD8, "SLUS_005.10");
    if (mode == 0)
    {
        object->pos.x += projectile->vel.x;
        object->pos.y += projectile->vel.y;
        object->pos.z += projectile->vel.z;
        object->matrix.t[0] = object->pos.x;
        object->matrix.t[1] = object->pos.y;
        object->matrix.t[2] = object->pos.z;
        --projectile->timer[0];
        if (projectile->timer[0] != -1)
        {
            ground = terrain_height_at(object->pos.x, object->pos.z);
            if (ground >= object->pos.y)
                return 0;
        }
        effect = effect_spawn_at(object->pos.v, 16);
        effect->rot.z = random_next();
        object_update_matrix(effect);
        voice = audio_find_voice();
        table = audio_playback.main_bank;
        audio_play_at_point(voice, table, 57, object->pos.v);
        object_remove_with_level_event(object, 1);
        return 0;
    }
    if (mode != 3)
        return 0;
    target = event->contact->object;
    if (target->kind == 3)
        return -1;
    effect = effect_spawn_at(object->pos.v, 16);
    effect->flags |= 0x400;
    effect->rot.z = random_next();
    object_update_matrix(effect);
    voice = audio_find_voice();
    table = audio_playback.main_bank;
    audio_play_at_point(voice, table, 57, object->pos.v);
    if (target->kind == 2)
    {
        vehicle = (VEHICLE *)target;
        impulse.x = projectile->vel.x * 16;
        impulse.y = projectile->vel.y * 16;
        impulse.z = projectile->vel.z * 16;
        object_apply_force(&vehicle->rigid, impulse.v, object->matrix.t);
        player = target->id;
        if (player < 0)
            input_rumble_set_frames(~player, 10);
        if ((random_next() & 7) == 0)
        {
            slot = (random_next() * 3) >> 15;
            sel = vehicle->nodes[VEHICLE_NODE_WEAPON_0 + slot];
            if (sel != 0)
            {
                matrix = object_world_matrix(sel);
                effect_spawn_at(matrix->t, 45);
                vehicle_remove_weapon(vehicle, slot);
            }
        }
    }
    object_remove_with_level_event(object, 0);
    return -1;
}

static sint32 projectile_stun_mine_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object;
    uint32 voice;
    const SOUND_BANK *table;
    FUNCTION_MARKER(0x80037B94, "SLUS_005.10");
    if (mode == 0)
    {
        object->pos.x += projectile->vel.x;
        object->pos.y += projectile->vel.y;
        object->pos.z += projectile->vel.z;
        projectile->vel.x = (projectile->vel.x * 3968) >> 12;
        projectile->vel.y = (projectile->vel.y * 3968) >> 12;
        projectile->vel.z = (projectile->vel.z * 3968) >> 12;
        object->rot.z += projectile->timer[1];
        if (event != NULL && event->val.scalar != 0)
            object_update_matrix(object);
        return 0;
    }
    if (mode == 3)
    {
        if ((object->flags & 0x10000) != 0 || event->contact->object->kind != 2)
            return 0;
        object->flags |= 0x10000;
        voice = audio_find_voice();
        table = audio_playback.main_bank;
        audio_play_at_point(voice, table, 32, object->pos.v);
        if ((random_next() * 5) >> 15 == 0)
        {
            vehicle_stun((VEHICLE *)event->contact->object);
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

const OBJECT_HANDLER projectile_knockback_handler = {projectile_knockback_callback};
const OBJECT_HANDLER projectile_stun_mine_handler = {projectile_stun_mine_callback};

static sint32 fragment_blast_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *target;
    VEHICLE *vehicle;
    VECTOR3 force;
    FUNCTION_MARKER(0x8003935C, "SLUS_005.10");
    if (mode == 3)
    {
        target = event->contact->object;
        if (target->kind != 2)
            return 0;
        vehicle = (VEHICLE *)target;
        force.x = (target->matrix.t[0] - object->matrix.t[0]) * 2;
        force.y = target->matrix.t[1] - object->matrix.t[1];
        force.z = (target->matrix.t[2] - object->matrix.t[2]) * 2;
        object_apply_force(&vehicle->rigid, force.v, object->matrix.t);
        vehicle_hit_from(vehicle, -object->counter, effect_origin.v, 1, object);
        effect_flash_at(object->matrix.t, 0x08404040);
        object->flags |= 32;
    }
    else if (mode == 5)
    {
        object_remove_registered(object);
        return -1;
    }
    return 0;
}

const OBJECT_HANDLER fragment_blast_handler = {fragment_blast_callback};

static sint32 projectile_fragment_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object;
    OBJECT *effect;
    sint32 height;
    uint32 voice;
    const SOUND_BANK *table;
    FUNCTION_MARKER(0x80039458, "SLUS_005.10");
    if (mode == 0)
    {
        object->matrix.t[0] += projectile->vel.x;
        object->matrix.t[1] += projectile->vel.y;
        object->matrix.t[2] += projectile->vel.z;
        projectile->vel.y += 90;
        height = terrain_height_at(object->matrix.t[0], object->matrix.t[2]);
        if (height >= object->matrix.t[1])
            return 0;
        effect = effect_ground_at(object->matrix.t, 0, 100);
        effect->handler = &fragment_blast_handler;
#if USE_NET
        object_inherit_credit(effect, object);
#endif
        effect->flags |= 0x110;
        voice = audio_find_voice();
        table = audio_playback.main_bank;
        audio_start_voice_at_point(voice, table, 56, object->matrix.t);
        object_remove_with_level_event(object, 1);
        return -1;
    }
    if (mode == 3)
    {
        if (event->contact->object->kind == 2)
            effect_flash_at(object->matrix.t, 0x08404040);
        return projectile_handle_impact(projectile, event->contact != NULL ? event->contact->object : NULL, event->contact != NULL, 26, 56);
    }
    return 0;
}

static sint32 projectile_smoke_shell_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object;
    OBJECT *effect, *target;
    VEHICLE *vehicle;
    sint32 height;
    uint32 voice;
    const SOUND_BANK *table;
    FUNCTION_MARKER(0x8003A9DC, "SLUS_005.10");
    if (mode == 0)
    {
        object->pos.x += projectile->vel.x;
        object->pos.y += projectile->vel.y;
        object->pos.z += projectile->vel.z;
        object->matrix.t[0] = object->pos.x;
        object->matrix.t[1] = object->pos.y;
        object->matrix.t[2] = object->pos.z;
        projectile->vel.y += 56;
        height = terrain_height_at(object->pos.x, object->pos.z);
        if (height >= object->pos.y)
            return 0;
        effect = effect_ground_at(object->pos.v, 46, 40);
        object_align_ground(effect, effect->pos.v, &effect->matrix);
        object_remove_with_level_event(object, 1);
        return -1;
    }
    if (mode == 3)
    {
        target = event->contact->object;
        effect_ground_at(object->pos.v, 46, 0);
        effect_spawn_at(object->pos.v, 12);
        voice = audio_find_voice();
        table = audio_playback.main_bank;
        audio_play_at_point(voice, table, 57, object->pos.v);
        if (target->kind == 2 && ((VEHICLE *)target)->timer[VEHICLE_TIMER_VULNERABILITY] == 0)
        {
            vehicle = (VEHICLE *)target;
            effect_flash_at(target->matrix.t, 0x080000FF);
            vehicle_start_damage_smoke(vehicle, object);
        }
        object_remove_with_level_event(object, 0);
        return -1;
    }
    return 0;
}

const OBJECT_HANDLER projectile_fragment_handler = {projectile_fragment_callback};
const OBJECT_HANDLER projectile_smoke_shell_handler = {projectile_smoke_shell_callback};

static sint32 projectile_ballistic_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object;
    OBJECT *created, *node, *next, *child, *target;
    VEHICLE *vehicle;
    const void *removed;
    uint32 root;
    sint32 divisor;
    const SOUND_BANK *table;
    sint32 phase;
    sint32 voice;
    sint32 player;
    sint32 relative_x;
    sint32 relative_y;
    sint32 relative_z;
    sint32 ground;
    uint64 radicand;
    FUNCTION_MARKER(0x8003403C, "SLUS_005.10");
    if (mode == 0)
    {
        if (projectile->timer[0] < 20)
        {
            created = object_create_hierarchy(res_library[14], object->tpl, &object_base_type, 8);
            phase = (sint16)game_clock.anim_tick;
            created->flags |= 0x410;
            object_animate(created, (uint32)(phase * 2 - object->anim_tick));
            object_prepend_child(object, created);
            projectile->timer[0] += 1;
        }
        node = object->child;
        next = node->next;
        while (next != 0)
        {
            node->matrix.t[0] = next->matrix.t[0] - projectile->vel.x;
            node->matrix.t[1] = next->matrix.t[1] - projectile->vel.y;
            node->matrix.t[2] = next->matrix.t[2] - projectile->vel.z;
            node = next;
            next = node->next;
        }
        node->matrix.t[0] = -projectile->vel.x;
        node->matrix.t[1] = -projectile->vel.y;
        node->matrix.t[2] = -projectile->vel.z;
        object->pos.x += projectile->vel.x;
        object->pos.y += projectile->vel.y;
        object->pos.z += projectile->vel.z;
        object->matrix.t[0] = object->pos.x;
        object->matrix.t[1] = object->pos.y;
        object->matrix.t[2] = object->pos.z;
        if (projectile->vel.y >= -56 && projectile->vel.y < 0)
        {
            table = audio_playback.main_bank;
            audio_start_voice_at_point(object->voice, table, 53, object->pos.v);
            object->id = 0;
            object->flags &= 0xFFFFFFDF;
        }
        target = projectile->target.object;
        projectile->vel.y += 56;
        if (target != 0)
        {
            relative_x = target->pos.x - object->pos.x;
            relative_y = target->pos.y - object->pos.y;
            relative_z = target->pos.z - object->pos.z;
            math_sqrt64_approx((sint64)relative_x * relative_x + (uint64)((sint64)relative_z * relative_z));
            radicand = (sint64)projectile->vel.y * projectile->vel.y + relative_y * 112;
            root = math_sqrt64_approx(radicand);
            divisor = root - projectile->vel.y;
            if ((sint64)radicand >= 0 && divisor != 0)
            {
                projectile->vel.x += (relative_x * 56 / divisor - projectile->vel.x) / 32;
                projectile->vel.z += (relative_z * 56 / divisor - projectile->vel.z) / 32;
            }
        }
        object_update_extent(object);
        ground = terrain_height_at(object->pos.x, object->pos.z);
        if (ground >= object->pos.y || object->state < 0 || object->state > 2)
            return 0;
        if (object->state < 2)
        {
            effect_spawn_at(object->pos.v, 0);
            table = audio_playback.main_bank;
            audio_play_at_point(object->voice, table, 57, object->pos.v);
        }
        else
        {
            created = effect_ground_at(object->pos.v, 39, object->counter);
            table = audio_playback.main_bank;
            created->flags |= 0x10;
            audio_play_at_point(object->voice, table, 57, object->pos.v);
            terrain_deform(object->pos.x, object->pos.z, (uint32)object->counter << 7);
            effect_spawn_at(object->pos.v, 0);
            effect_flash_at(object->pos.v, 0x08000080);
        }
        object_remove_with_level_event(object, 1);
        return -1;
    }
    if (mode == 3)
    {
        if (event->contact->object->kind == 3)
            return 0;
        if (object->state == 0)
            return projectile_handle_impact(projectile, event->contact != NULL ? event->contact->object : NULL, event->contact != NULL, 26, 57);
        if (object->state == 1)
        {
            created = object_create_hierarchy(res_library[14], 43, &object_base_type, 8);
            created->flags = 52;
            created->pos = object->pos;
            child = created->child;
            created->handler = &object_anim_release_handler;
            child->handler = &object_forward_parent_handler;
            object_activate(created);
            effect_spawn_at(object->pos.v, 22);
            voice = audio_find_voice();
            table = audio_playback.main_bank;
            audio_play_at_point(voice, table, 55, object->matrix.t);
            target = event->contact->object;
            if (target->kind == 2)
            {
                vehicle = (VEHICLE *)target;
                player = target->id;
                vehicle->rigid.vel.y = 0xFFF70F80;
                vehicle->rigid.inverse_inertia.x = -13536;
                vehicle->rigid.inverse_inertia.y = 0;
                if (player < 0)
                    input_rumble_set_decay(~player, 255, 2, 128);
            }
            object_remove_registered(object);
            return -1;
        }
        if (object->state == 2)
        {
            effect_flash_at(object->pos.v, 0x08000080);
            if (event->contact->object->kind == 2 && (event->contact->object->flags & 0x100000) != 0)
            {
                created = effect_ground_at(object->pos.v, 39, 0);
                object_align_ground(created, created->pos.v, &created->matrix);
                created->flags |= 0x10;
                terrain_deform(object->pos.x, object->pos.z, (uint32)object->counter << 8);
                return projectile_handle_impact(projectile, event->contact != NULL ? event->contact->object : NULL, event->contact != NULL, 26, 57);
            }
            effect_ground_at(object->pos.v, 48, 200);
            voice = audio_find_voice();
            table = audio_playback.main_bank;
            audio_start_voice_at_point(voice, table, 57, object->pos.v);
            object_remove_registered(object);
            return -1;
        }
    }
    else if (mode != 9)
    {
        return 0;
    }
    target = projectile->target.object;
    removed = mode == 3 ? (const void *)event->contact : (event != NULL ? (const void *)event->val.object : NULL);
    if (target == removed)
    {
        object_ref_set(&projectile->target, object, projectile->owned.owner.object);
    }
    return 0;
}

const OBJECT_HANDLER projectile_ballistic_handler = {projectile_ballistic_callback};

static sint32 projectile_steering_limit(sint32 val)
{
    if (val < -256)
        return -256;
    if (val > 256)
        return 256;
    return val;
}

static void projectile_avoid_terrain(VECTOR3 *relative, sint32 clearance)
{
    sint64 distance_x = relative->x;
    sint64 distance_z = relative->z;
    sint64 height;
    if (clearance >= relative->y)
        return;
    if (distance_x < 0)
        distance_x = -distance_x;
    if (distance_z < 0)
        distance_z = -distance_z;
    height = clearance;
    if (distance_z != 0)
        height = (sint64)clearance * (distance_x > distance_z ? distance_x : distance_z) / distance_z;
    if (height < -2147483647)
        height = -2147483647;
    if (height < relative->y)
        relative->y = (sint32)height;
}

static sint32 projectile_carrier_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object;
    OBJECT *target, *effect;
    COLLISION_CONTACT *contact = event != NULL ? event->contact : NULL;
    sint32 vel_x;
    uint32 vel_z;
    sint32 pos_y;
    uint32 pos_z;
    uint32 voice;
    const SOUND_BANK *table;
    sint32 step;
    sint32 ground;
    MATRIX *matrix;
    FUNCTION_MARKER(0x8003277C, "SLUS_005.10");
    if (mode == 3)
    {
        if (contact->object->kind == 7)
            return 0;
        return projectile_handle_impact(projectile, contact != NULL ? contact->object : NULL, contact != NULL, 26, 55);
    }
    if (mode == 4)
    {
        target = projectile->target.object;
        if (target != NULL)
        {
            target->flags &= 0xFF7FFFFF;
        }
        return 0;
    }
    if (mode != 0)
        return 0;
    vel_x = projectile->vel.x;
    vel_x = (uint32)vel_x + projectile_steering_limit((sint32)(object->matrix.m[0][2] * 15258 / 4096 - (uint32)vel_x) / 16);
    projectile->vel.x = vel_x;
    object->pos.x += vel_x;
    vel_z = projectile->vel.z;
    step = projectile_steering_limit((sint32)(object->matrix.m[2][2] * 15258 / 4096 - vel_z) / 16);
    pos_z = object->pos.z;
    vel_z += step;
    projectile->vel.z = vel_z;
    pos_z += vel_z;
    object->pos.z = pos_z;
    ground = terrain_height_at(object->pos.x, pos_z);
    if (ground < object->pos.y)
    {
        voice = audio_find_voice();
        table = audio_playback.main_bank;
        audio_play_at_point(voice, table, 55, object->pos.v);
        effect_spawn_at(object->pos.v, 12);
        object_remove_with_level_event(object, 1);
        return -1;
    }
    object->matrix.t[0] = object->pos.x;
    object->matrix.t[1] = object->pos.y;
    object->matrix.t[2] = object->pos.z;
    matrix_rotate_axes(&object->matrix, 0, 256, 0);
    if ((game_clock.sim_tick - object->phase & 31) == 0)
    {
        matrix = &object->matrix;
        MatrixNormal(matrix, matrix);
    }
    if ((projectile->timer[0] & 3) == 0)
    {
        effect = effect_spawn_at(object->pos.v, 18);
        effect->flags |= 1024;
        effect->rot.z = projectile->timer[0] * 96;
        object_update_matrix(effect);
    }
    target = projectile->target.object;
    pos_y = object->pos.y;
    pos_z = object->pos.z;
    if (target != NULL)
    {
        target->pos.x = object->pos.x;
        target->pos.y = pos_y;
        target->pos.z = pos_z;
    }
    --projectile->timer[0];
    if (projectile->timer[0] != 0)
        return 0;
    voice = audio_find_voice();
    table = audio_playback.main_bank;
    audio_play_at_point(voice, table, 55, object->pos.v);
    effect_spawn_at(object->pos.v, 26);
    object_remove_registered(object);
    return -1;
}

const OBJECT_HANDLER projectile_carrier_handler = {projectile_carrier_callback};

static sint32 projectile_homing_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object;
    COLLISION_CONTACT *contact = event != NULL ? event->contact : NULL;
    OBJECT *target, *effect;
    uint32 voice;
    const SOUND_BANK *table;
    sint32 pos_y;
    sint32 target_coord;
    sint32 step_x;
    sint32 step_z;
    sint32 ground;
    VECTOR3 relative;
    sint32 half_height;
    sint32 angle;
    sint32 pitch;
    MATRIX *matrix, *effect_matrix;
    FUNCTION_MARKER(0x800321C0, "SLUS_005.10");
    if (mode == 3)
    {
        if ((match_state.cheats & 1024) == 0)
            return projectile_handle_impact(projectile, contact != NULL ? contact->object : NULL, contact != NULL, 26, 55);
        effect = effect_ground_at(object->pos.v, 46, 40);
        effect->rot.x = 2048;
        effect->rot.y = 0;
        effect->rot.z = 0;
        object_update_matrix(effect);
        matrix = &object->matrix;
        effect_matrix = &effect->matrix;
        MulMatrix2(matrix, effect_matrix);
        voice = audio_find_voice();
        table = audio_playback.main_bank;
        audio_play_at_point(voice, table, 54, object->pos.v);
        object_remove_registered(object);
        return -1;
    }
    if (mode == 4)
    {
        if ((object->flags & 0x10000) != 0)
        {
            target = projectile->target.object;
            if (target != NULL)
            {
                target->flags &= 0xFF7FFFFF;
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
    step_x = projectile_steering_limit((object->matrix.m[0][2] * 15258 / 4096 - projectile->vel.x) / 16);
    projectile->vel.x += step_x;
    projectile->vel.y += (object->matrix.m[1][2] * 15258 / 4096 - projectile->vel.y) / 8;
    step_z = projectile_steering_limit((object->matrix.m[2][2] * 15258 / 4096 - projectile->vel.z) / 16);
    projectile->vel.z += step_z;
    object->pos.x += projectile->vel.x;
    object->pos.y += projectile->vel.y;
    object->pos.z += projectile->vel.z;
    ground = terrain_height_at(object->pos.x, object->pos.z);
    if (ground < object->pos.y)
    {
        if ((match_state.cheats & 1024) != 0)
        {
            effect = effect_ground_at(object->pos.v, 46, 40);
            object_align_ground(effect, effect->pos.v, &effect->matrix);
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
        return -1;
    }
    object->matrix.t[0] = object->pos.x;
    object->matrix.t[1] = object->pos.y;
    object->matrix.t[2] = object->pos.z;
    target = projectile->target.object;
    if (target != NULL)
    {
        relative.x = target->pos.x - object->pos.x;
        target = projectile->target.object;
        pos_y = object->pos.y;
        target_coord = target->pos.y;
        XASSERT(target->shape.recs != NULL && target->shape.bytes >= 12u);
        memcpy(&half_height, (const uint8 *)target->shape.recs + 8, sizeof(half_height));
        half_height /= 2;
        relative.y = target_coord - pos_y + half_height;
        relative.z = projectile->target.object->pos.z - object->pos.z;
        ground = terrain_height_at(object->pos.x + ((uint32)projectile->vel.x << 4), object->pos.z + ((uint32)projectile->vel.z << 4));
        projectile_avoid_terrain(&relative, ground - (object->pos.y + 20480));
        matrix_inverse_rotate_long(&object->matrix, relative.v, relative.v);
        angle = ratan2(-relative.y, relative.z);
        pitch = projectile_steering_limit(angle);
        matrix_rotate_axes(&object->matrix, pitch, (relative.x > 0 ? 256 : -256), 0);
    }
    if ((game_clock.sim_tick - object->phase & 31) == 0)
    {
        matrix = &object->matrix;
        MatrixNormal(matrix, matrix);
    }
    if ((projectile->timer[0] & 3) == 0)
    {
        effect = effect_spawn_at(object->pos.v, 9);
        effect->flags |= 1024;
        effect->rot.z = projectile->timer[0] * 96;
        object_update_matrix(effect);
    }
    --projectile->timer[0];
    if (projectile->timer[0] != 0)
        return 0;
    voice = audio_find_voice();
    table = audio_playback.main_bank;
    audio_play_at_point(voice, table, 55, object->pos.v);
    effect_spawn_at(object->pos.v, 26);
    object_remove_registered(object);
    return -1;
}

const OBJECT_HANDLER projectile_homing_handler = {projectile_homing_callback};
