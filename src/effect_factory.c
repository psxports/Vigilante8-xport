#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "effect_factory.h"

typedef struct GROUP_PARTICLE
{
    OBJECT object;
    TEMPLATE_ROTATION spin;
    VECTOR3 velocity;
    uint32 lifetime;
} GROUP_PARTICLE;

static uint32 effect_grp_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event);
static uint32 effect_delayed_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event);
static uint32 effect_tumble_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event);

const OBJECT_TYPE effect_tumble_type = {sizeof(OBJECT), NULL};
static const OBJECT_TYPE grp_particle_type = {sizeof(GROUP_PARTICLE), NULL};
static const OBJECT_HANDLER grp_handler = {effect_grp_callback};
static const OBJECT_HANDLER delayed_handler = {effect_delayed_callback};
static const OBJECT_HANDLER tumble_handler = {effect_tumble_callback};

static void effect_emit_desc(RESOURCE *resource, uint32 idx, const MATRIX *matrix);
static OBJECT *effect_create_grp(RESOURCE *resource, uint32 kind, const MATRIX *matrix, const sint32 *spread, sint32 count);

OBJECT *effect_create_chain(RESOURCE *resource, uint32 idx, const MATRIX *matrix, uint32 mode)
{
    MATRIX composed;
    OBJECT *head = NULL, *object;
    DEBRIS_MOTION *debris;
    PARTICLE_EMITTER *emitter;
    OBJECT_TEMPLATE *rec;
    uint32 type;
    uint32 category;
    uint32 flags;
    uint32 lifetime;
    uint32 i;
    sint32 val;
    sint32 bound;
    FUNCTION_MARKER(0x8003F4A0, "SLUS_005.10");
    idx &= 0xFFFF;
    while (idx != 0xFFFF)
    {
        XASSERT(idx < resource->template_count);
        if (idx >= resource->template_count)
            game_fatal("Invalid effect template");
        rec = &resource->templates[idx];
        memset((uint8 *)&composed + sizeof(composed.m), 0, offsetof(MATRIX, t) - sizeof(composed.m));
        object_template_matrix(&composed, rec);
        CompMatrixLV((MATRIX *)matrix, &composed, &composed);
        type = rec->model;
        if (type == 0x8502)
        {
            if (mode != 0)
            {
                emitter = particle_emitter_create(resource_library[14u], 18, matrix->t);
                object = &emitter->object;
                object->flags |= 0x20000;
                object_enable_updates(object);
                object_enable_animation(object);
                object_schedule(object, 480);
                if (head != NULL)
                {
                    object->next = head;
                    head->back = object;
                }
                head = object;
            }
            goto next_rec;
        }
        if (type == 0xFFFF && mode != 0)
            goto clone_rec;
        type = rec->model;
        category = type >> 12;
        if (category >= 15)
            goto next_rec;
        switch (category)
        {
            case 0:
                if (mode != 0 && (uint16)rec->id != 0xAAAA)
                    goto clone_rec;
                object = object_create_template(resource, rec, &debris_type);
                debris = &object->debris;
                debris->active = 1;
                goto random_angles;
            case 13:
                type = rec->model;
                rec->model = type & 0xFFF;
                object = object_create_template(resource, rec, &debris_type);
                debris = &object->debris;
                debris->active = 1;
                type = rec->model;
                lifetime = (uint16)rec->id;
                rec->model = type | 0xD000;
                if (lifetime != 0)
                    goto random_angles;
                debris->spin.x = 0;
                debris->spin.y = 0;
                debris->spin.z = 0;
                goto finish_debris;
            case 8:
            case 9:
            case 14:
                lifetime = (uint16)rec->id;
                if (lifetime == 0xAAAA || lifetime == 0)
                    effect_emit_desc(resource, idx, &composed);
                else
                {
                    object = object_allocate(&object_base_type);
                    object->transform.sdk = composed;
                    object->resource = resource;
                    object->template_idx = idx;
                    object->handler = &delayed_handler;
                    lifetime = (uint16)rec->id;
                    object->health = lifetime;
                    lifetime = (uint16)rec->id;
                    object_schedule(object, lifetime);
                }
                goto next_rec;
            default:
                goto next_rec;
        }
    clone_rec:
        object = object_create_hierarchy(resource, idx, &object_base_type, 8);
        object->handler = &object_parent_animation_end_handler;
        if (head != NULL)
        {
            object->next = head;
            head->back = object;
        }
        head = object;
        goto next_rec;
    random_angles:
        debris->spin.x = random_next() & 255;
        debris->spin.y = random_next() & 255;
        debris->spin.z = random_next() & 255;
    finish_debris:
        flags = object->flags;
        object->kind = 1;
        object->flags = flags | 0x180;
        if (object->shape.recs == NULL)
            object->flags = flags | 0x1A0;
        flags = object->flags;
        object->handler = (flags & 16) != 0 ? &debris_billboard_handler : &debris_handler;
        for (i = 0; i < 3; ++i)
        {
            val = (uint32)rec->pos.v[i] << 8;
            debris->velocity.v[i] = val >> 12;
        }
        matrix_rotate_long(matrix, debris->velocity.v, debris->velocity.v);
        object->transform.sdk = composed;
        object_update_extent(object);
        bound = object->extent;
        debris->bounces = bound < 10240 ? 3 : bound < 30720 ? 2 : 1;
        object_register(object);
    next_rec:
        idx = rec->next;
    }
    return head;
}

static void effect_emit_desc(RESOURCE *resource, uint32 idx, const MATRIX *matrix)
{
    static const uint16 particle_kind[11] = {0, 0, 12, 26, 16, 17, 23, 20, 22, 25, 32896};
    static const uint32 flash_color[8] = {0x08808080, 0x08008080, 0x085080B4, 0x08000080, 0x08800080, 0x08C8801E, 0x08008000, 0x80065888};
    static const VECTOR3 spread = {{1024, 1024, 2048}};
    static const uint8 sound_offset[4] = {24, 12, 8, 0};
    static const uint8 sound_sample[38] = {0, 1, 2, 3, 4, 5, 6, 7, 23, 24, 30, 0, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 0, 54, 55, 56, 57, 58, 0, 65, 59, 60, 61, 62, 63, 64, 0};
    uint32 code, grp, flags, kind, sample_idx, sample, voice, child;
    const SOUND_BANK *bank;
    OBJECT *object;
    OBJECT_TEMPLATE *rec;
    FUNCTION_MARKER(0x8003F0B4, "SLUS_005.10");
    idx &= 0xFFFF;
    XASSERT(idx < resource->template_count);
    if (idx >= resource->template_count)
        game_fatal("Invalid effect descriptor");
    rec = &resource->templates[idx];
    code = rec->model;
    grp = code >> 12;
    if (grp == 8)
    {
        if (((code + 0x7C00) & 0xFFFF) < 11)
        {
            code = rec->model;
            kind = particle_kind[code - 0x8400];
            effect_spawn_at(matrix->t, kind);
        }
        else if (code == 0x8500 || code == 0x8501)
        {
            kind = code == 0x8500 ? 7 : 11;
            object = effect_create_grp(resource_library[14u], kind, matrix, spread.v, 8);
            object_register(object);
        }
        else if (code == 0x8600)
            effect_spawn_at(matrix->t, 36);
        else if (code == 0x8601)
            effect_spawn_at(matrix->t, 37);
        else if (code == 0x8602)
            effect_spawn_at(matrix->t, 38);
        else if (code == 0x8700)
        {
            object = effect_ground_at(matrix->t, 39, 100);
            flags = object->flags;
            object->flags = flags | 16;
            effect_spawn_at(matrix->t, 0);
        }
        else
        {
            code = rec->model;
            if (code == 0x8701)
            {
                effect_ground_at(matrix->t, 46, 100);
                effect_spawn_at(matrix->t, 12);
            }
            else if (code == 0x8702)
            {
                object = effect_ground_at(matrix->t, 41, 200);
                flags = object->flags;
                object->flags = flags | 16;
            }
            else if (code == 0x8703)
                effect_ground_at(matrix->t, 48, 200);
            else if (((code + 0x7800) & 0xFFFF) < 8)
            {
                code = rec->model;
                kind = flash_color[code - 0x8800];
                effect_flash_at(matrix->t, kind);
            }
        }
    }
    else if (grp == 9)
    {
        voice = audio_find_voice();
        code = rec->model;
        grp = (code >> 8) & 15;
        XASSERT(grp < 4);
        if (grp >= 4)
            game_fatal("Invalid effect sound group");
        sample_idx = sound_offset[grp] + (code & 255);
        XASSERT(sample_idx < sizeof(sound_sample));
        if (sample_idx >= sizeof(sound_sample))
            game_fatal("Invalid effect sound sample");
        bank = audio_playback.main_bank;
        sample = sound_sample[sample_idx];
        audio_play_at_point(voice, bank, sample, matrix->t);
    }
    else if (grp == 14)
    {
        rec->model = code & 0xFFF;
        object = object_create_hierarchy(resource, idx, &effect_tumble_type, 0);
        code = rec->model;
        rec->model = code | 0xE000;
        flags = object->flags;
        object->kind = 1;
        object->handler = &tumble_handler;
        object->flags = flags | 0x10080;
        object->transform.sdk = *matrix;
        object->rotation.y = 12;
        object_update_extent(object);
        object_register(object);
    }
    child = rec->child;
    if (child != 0xFFFF)
        effect_create_chain(resource, child, matrix, 0);
}

static uint32 effect_delayed_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    RESOURCE *resource;
    uint32 idx;
    FUNCTION_MARKER(0x8003F45C, "SLUS_005.10");
    if (mode == 2)
    {
        resource = base->resource;
        idx = base->template_idx;
        effect_emit_desc(resource, idx, &base->transform.sdk);
        object_dispose(base);
    }
    return 0;
}

static OBJECT *effect_create_grp(RESOURCE *resource, uint32 kind, const MATRIX *matrix, const sint32 *spread, sint32 count)
{
    OBJECT *parent;
    GROUP_PARTICLE *child;
    uint32 flags;
    uint32 x;
    uint32 y;
    uint32 z;
    uint32 random;
    uint32 range;
    sint32 product;
    sint32 idx;
    sint32 half;
    VECTOR3 velocity;
    FUNCTION_MARKER(0x80040C40, "SLUS_005.10");
    parent = object_allocate(&object_base_type);
    flags = parent->flags;
    parent->flags = flags | 0xA0;
    x = matrix->t[0];
    y = matrix->t[1];
    z = matrix->t[2];
    parent->pos.x = x;
    parent->pos.y = y;
    parent->pos.z = z;
    parent->handler = &grp_handler;
    parent->extent = 65536;
    object_update_matrix(parent);
    SetRotMatrix((MATRIX *)matrix);
    for (idx = 0; idx < count; ++idx)
    {
        child = (GROUP_PARTICLE *)object_create_hierarchy(resource, kind & 0xFFFF, &grp_particle_type, 0);
        random = random_next();
        range = spread[0];
        product = (random << 1) * range;
        velocity.v[0] = (product >> 15) - range;
        random = random_next();
        range = spread[1];
        product = (random << 1) * range;
        velocity.v[1] = (product >> 15) - range;
        random = random_next();
        range = spread[2];
        half = (sint32)range / 2;
        product = random * half;
        velocity.v[2] = (product >> 15) + range;
        matrix_rotate_loaded_long(velocity.v, child->velocity.v);
        child->spin.x = random_next() & 31;
        child->spin.y = random_next() & 31;
        child->spin.z = random_next() & 31;
        child->object.pos.x = 0;
        child->object.pos.y = 0;
        child->object.pos.z = 0;
        random = random_next();
        child->lifetime = ((random * 15) >> 15) + 15;
        object_append_child(parent, &child->object);
    }
    return parent;
}

static uint32 effect_grp_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    GROUP_PARTICLE *child, *next;
    uint32 remaining, x, y, z, delta;
    FUNCTION_MARKER(0x80040B38, "SLUS_005.10");
    if (mode != 0)
        return 0;
    child = (GROUP_PARTICLE *)base->child;
    if (child == NULL)
    {
        object_remove_registered(base);
        return 0;
    }
    do
    {
        remaining = child->lifetime;
        next = (GROUP_PARTICLE *)child->object.next;
        --remaining;
        child->lifetime = remaining;
        if (remaining == 0)
        {
            object_detach(&child->object);
            object_destroy_tree(&child->object);
        }
        else
        {
            x = child->object.pos.x;
            delta = child->velocity.v[0];
            child->object.pos.x = x + delta;
            y = child->object.pos.y;
            delta = child->velocity.v[1];
            z = child->object.pos.z;
            child->object.pos.y = y + delta;
            delta = child->velocity.v[2];
            child->object.pos.z = z + delta;
            x = (uint16)child->object.rotation.x;
            delta = (uint16)child->spin.x;
            child->object.rotation.x = x + delta;
            y = (uint16)child->object.rotation.y;
            delta = (uint16)child->spin.y;
            z = (uint16)child->object.rotation.z;
            child->object.rotation.y = y + delta;
            delta = (uint16)child->spin.z;
            child->object.rotation.z = z + delta;
            object_update_matrix(&child->object);
            delta = child->velocity.v[1];
            child->velocity.v[1] = delta + 90;
        }
        child = next;
    } while (child != NULL);
    return 0;
}

static uint32 effect_tumble_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x8003ED38, "SLUS_005.10");
    if (mode == 0)
    {
        const COLLISION_SHAPE *desc = object->shape.recs;
        VECTOR3 point, t;
        sint32 angular_step;
        uint32 angle;
        sint32 ground;
        if (desc != NULL && desc->kind == 1)
        {
            const COLLISION_BOUNDS *bounds = &((const COLLISION_BOX *)desc)->bounds;
            uint32 lower_x = bounds->lower.x;
            uint32 upper_x = bounds->upper.x;
            point.x = (sint32)(lower_x + upper_x) / 2;
            point.y = bounds->lower.y;
            point.z = bounds->upper.z;
        }
        else
        {
            point.x = 0;
            point.z = 0;
            point.y = -object->extent;
        }
        matrix_rotate_axes(&object->transform.sdk, object->rotation.x, 0, 0);
        angular_step = object->rotation.y;
        angle = (uint16)object->rotation.x;
        object->rotation.x = angle + angular_step / 8;
        matrix_transform_long(&object->transform.sdk, point.v, t.v);
        ground = terrain_height_at(t.u[0], t.u[2]);
        if ((sint32)t.u[1] < ground)
            return 0;
    }
    else if (mode != 3)
    {
        return 0;
    }
    object_disable_updates(object);
    object_advance_damage_stage(object);
    if (object->model != NULL)
        return 0;
    object_remove_registered(object);
    return 0xFFFFFFFF;
}

static uint32 effect_ground_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event);
static uint32 effect_flash_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event);
const OBJECT_HANDLER effect_ground_handler = {effect_ground_callback};
static const OBJECT_HANDLER flash_handler = {effect_flash_callback};

OBJECT *effect_spawn_at(const sint32 *pos, uint32 kind)
{
    OBJECT *effect, *child;
    VECTOR3 coords;
    uint32 i;
    FUNCTION_MARKER(0x8003FD24, "SLUS_005.10");
    effect = object_create_hierarchy(resource_library[14u], kind & 0xFFFF, &object_base_type, 8);
    effect->kind = 1;
    effect->flags = 52;
    for (i = 0; i < 3; ++i)
        coords.v[i] = pos[i];
    effect->pos = coords;
    child = effect->child;
    effect->handler = &object_animation_release_handler;
    while (child != NULL)
    {
        child->handler = &object_forward_parent_handler;
        child = child->next;
    }
    object_activate(effect);
    return effect;
}

OBJECT *effect_ground_at(const sint32 *pos, uint16 kind, sint32 duration)
{
    OBJECT *effect, *child;
    const COLLISION_BOUNDS *bounds;
    uint32 size, x, y, z;
    FUNCTION_MARKER(0x8003FDCC, "SLUS_005.10");
    effect = object_create_hierarchy(resource_library[14u], kind, &object_base_type, 8);
    effect->kind = 7;
    effect->flags = duration != 0 ? 0x104 : 0x124;
    bounds = &((const COLLISION_BOX *)effect->shape.recs)->bounds;
    size = bounds->upper.x;
    effect->extent = size;
    x = pos[0];
    y = pos[1];
    z = pos[2];
    effect->pos.x = x;
    effect->pos.y = y;
    effect->pos.z = z;
    child = effect->child;
    effect->handler = &effect_ground_handler;
    effect->health = duration / 12;
    child->handler = &object_forward_parent_handler;
    object_activate(effect);
    return effect;
}

static uint32 effect_ground_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *other;
    VECTOR3 pos, other_pos;
    VECTOR3_SHORT n;
    VECTOR3 impulse;
    sint32 kind;
    FUNCTION_MARKER(0x8003EFC8, "SLUS_005.10");
    if (mode == 5)
    {
        object_remove_registered(base);
        return 0xFFFFFFFF;
    }
    if (mode != 3)
        return 0;
    other = event->contact->object;
    if (other->kind != 2)
        return 0;
    pos.v[0] = base->transform.t[0];
    pos.v[1] = base->transform.t[1];
    pos.v[2] = base->transform.t[2];
    other_pos.v[0] = other->transform.t[0];
    other_pos.v[1] = other->transform.t[1];
    other_pos.v[2] = other->transform.t[2];
    vector_dir(n.v, &pos, &other_pos);
    impulse.v[0] = n.v[0] * 24;
    impulse.v[1] = n.v[1] * 12;
    impulse.v[2] = n.v[2] * 24;
    object_apply_force(&((VEHICLE *)other)->rigid, impulse.v, base->transform.t);
    kind = other->id;
    if (kind < 0)
        input_rumble_set_decay(~(uint32)kind, 255, 2, 128);
    return 0;
}

void effect_flash_at(const sint32 *pos, uint32 color)
{
    OBJECT *effect;
    FUNCTION_MARKER(0x8003FEA8, "SLUS_005.10");
    if (video_state.split_layout != 0)
        return;
    if (visibility_test(pos, 0) == 0)
        return;
    effect = object_allocate(&object_base_type);
    effect->flags = 160;
    effect->transform.t[2] = 128;
    effect->transform.t[0] = color;
    effect->handler = &flash_handler;
    object_register(effect);
}

static uint32 effect_flash_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 ticks = event != NULL ? event->val.scalar : 0;
    uint32 distance, factor, channel[3], progress, step, i;
    sint32 product, color;
    FUNCTION_MARKER(0x8003EE88, "SLUS_005.10");
    if (mode != 0 || ticks == 0)
        return 0;
    distance = base->transform.t[2] - 128u;
    if ((sint32)distance < 0)
        distance = -distance;
    factor = 128 - distance;
    for (i = 3; i != 0; --i)
    {
        product = (factor * (((uint32)base->transform.t[0] >> (8 * (i - 1))) & 255));
        color = (((scene_flash_color >> (8 * (i - 1))) & 255) + (product / 128));
        channel[i - 1] = color < 255 ? (uint32)color : 255;
    }
    scene_flash_color = (channel[2] << 16) | (channel[1] << 8) | channel[0];
    step = (uint32)base->transform.t[0] >> 24;
    progress = base->transform.t[2];
    progress += step * ticks;
    base->transform.t[2] = progress;
    if ((sint32)progress < 256)
        return 0;
    object_remove_registered(base);
    return 0xFFFFFFFF;
}

typedef struct SPARK_PARTICLE
{
    OBJECT object;
    uint8 lifetime;
    VECTOR3 velocity;
} SPARK_PARTICLE;

static const OBJECT_TYPE spark_particle_type = {sizeof(SPARK_PARTICLE), NULL};

static uint32 sparks_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    RESOURCE *asset;
    OBJECT *child, *next;
    SPARK_PARTICLE *particle;
    uint32 idx, random, lifetime, x, y, z, velocity_x, velocity_y, velocity_z;
    FUNCTION_MARKER(0x8004007C, "SLUS_005.10");
    if (mode == 1)
    {
        XASSERT(object->child == NULL);
        for (idx = 0; idx < 8; ++idx)
        {
            asset = resource_library[14u];
            child = object_create_hierarchy(asset, 21, &spark_particle_type, 8);
            particle = (SPARK_PARTICLE *)child;
            child->transform.t[2] = 0;
            child->transform.t[1] = 0;
            child->transform.t[0] = 0;
            random = random_next();
            particle->velocity.v[0] = ((sint32)(random << 11) >> 15) - 1024;
            random = random_next();
            particle->velocity.v[1] = -((sint32)(random << 12) >> 15);
            random = random_next();
            particle->velocity.v[2] = ((sint32)(random << 11) >> 15) - 1024;
            child->flags = 16;
            random = random_next();
            particle->lifetime = ((sint32)(random << 3) >> 15) + 24;
            object_append_child(object, child);
        }
        return 0;
    }
    if (mode == 5)
    {
        object_remove_registered(object);
        return 0xFFFFFFFF;
    }
    if (mode != 0)
        return 0;
    child = object->child;
    while (child != 0)
    {
        particle = (SPARK_PARTICLE *)child;
        lifetime = particle->lifetime;
        next = child->next;
        lifetime -= 1;
        particle->lifetime = lifetime;
        if ((lifetime & 0xFF) != 0)
        {
            x = child->transform.t[0];
            velocity_x = particle->velocity.v[0];
            child->transform.t[0] = x + velocity_x;
            y = child->transform.t[1];
            velocity_y = particle->velocity.v[1];
            z = child->transform.t[2];
            child->transform.t[1] = y + velocity_y;
            velocity_z = particle->velocity.v[2];
            child->transform.t[2] = z + velocity_z;
            velocity_y = particle->velocity.v[1];
            particle->velocity.v[1] = velocity_y + 56;
        }
        else
        {
            (void)object_detach(child);
            object_destroy_tree(child);
        }
        child = next;
    }
    return 0;
}

static const OBJECT_HANDLER sparks_handler = {sparks_callback};

OBJECT *effect_spawn_sparks(const sint32 *pos)
{
    OBJECT *object;
    uint32 x, y, z;
    FUNCTION_MARKER(0x80040234, "SLUS_005.10");
    object = object_create_hierarchy(resource_library[14u], 22, &object_base_type, 8);
    object->kind = 4;
    object->flags = 180;
    x = pos[0];
    y = pos[1];
    z = pos[2];
    object->pos.x = x;
    object->pos.y = y;
    object->pos.z = z;
    object->handler = &sparks_handler;
    object_activate(object);
    return object;
}

static uint32 burst_sparks_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *child, *next;
    SPARK_PARTICLE *particle;
    uint32 lifetime, x, y, z, velocity_x, velocity_y, velocity_z;
    uint32 random, i;
    FUNCTION_MARKER(0x800380C8, "SLUS_005.10");
    if (mode == 0)
    {
        child = object->child;
        while (child != 0)
        {
            particle = (SPARK_PARTICLE *)child;
            lifetime = particle->lifetime;
            next = child->next;
            lifetime -= 1;
            particle->lifetime = lifetime;
            if ((lifetime & 0xFF) != 0)
            {
                x = child->pos.x;
                velocity_x = particle->velocity.v[0];
                child->pos.x = x + velocity_x;
                y = child->pos.y;
                velocity_y = particle->velocity.v[1];
                z = child->pos.z;
                child->pos.y = y + velocity_y;
                velocity_z = particle->velocity.v[2];
                child->pos.z = z + velocity_z;
                velocity_y = particle->velocity.v[1];
                particle->velocity.v[1] = velocity_y + 56;
                (void)object_update_matrix(child);
            }
            else
            {
                (void)object_detach(child);
                (void)object_destroy_tree(child);
            }
            child = next;
        }
        return 0;
    }
    if (mode == 1)
    {
        XASSERT(object->child == NULL);
        for (i = 0; i < 8; ++i)
        {
            child = object_create_hierarchy(resource_library[14u], 21, &spark_particle_type, 8);
            particle = (SPARK_PARTICLE *)child;
            child->pos.x = 0;
            child->pos.y = 0;
            child->pos.z = 0;
            random = random_next();
            particle->velocity.v[0] = (random >> 3) - 2048;
            random = random_next();
            particle->velocity.v[1] = -(random >> 2);
            random = random_next();
            particle->velocity.v[2] = (random >> 3) - 2048;
            child->flags = 16;
            random = random_next();
            particle->lifetime = ((random * 8) >> 15) + 24;
            (void)object_append_child(object, child);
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

const OBJECT_HANDLER effect_burst_sparks_handler = {burst_sparks_callback};
