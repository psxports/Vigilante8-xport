#include "game.h"
#include "effect_particle.h"

const OBJECT_TYPE effect_particle_type = {sizeof(EFFECT_PARTICLE), NULL};
const OBJECT_TYPE particle_emitter_type = {sizeof(PARTICLE_EMITTER), NULL};

static void effect_particle_step(EFFECT_PARTICLE *object)
{
    uint32 x, y, z, velocity_x, velocity_y, velocity_z;
    x = object->object.transform.t[0];
    velocity_x = object->velocity.v[0];
    y = object->object.transform.t[1];
    velocity_y = object->velocity.v[1];
    z = object->object.transform.t[2];
    velocity_z = object->velocity.v[2];
    object->object.transform.t[0] = x + velocity_x;
    object->object.transform.t[1] = y + velocity_y;
    object->object.transform.t[2] = z + velocity_z;
}

static uint32 effect_particle_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    EFFECT_PARTICLE *object = (EFFECT_PARTICLE *)base;
    FUNCTION_MARKER(0x800404C4, "SLUS_005.10");
    if (mode == 0)
        effect_particle_step(object);
    else if (mode == 5)
    {
        object_remove_registered(base);
        return 0xFFFFFFFF;
    }
    return 0;
}

const OBJECT_HANDLER effect_particle_handler = {effect_particle_callback};

static uint32 particle_emitter_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    PARTICLE_EMITTER *object = (PARTICLE_EMITTER *)base;
    OBJECT *parent;
    RESOURCE *asset;
    EFFECT_PARTICLE *child;
    uint32 count;
    uint32 random;
    uint32 kind;
    uint32 trig_phase;
    uint32 spread;
    sint32 product;
    uint32 velocity;
    const MATRIX *matrix;
    sint32 s, c;
    MATRIX *src, *dst;
    FUNCTION_MARKER(0x80040894, "SLUS_005.10");
    if (mode != 0)
    {
        if (mode == 2)
            object->timer = 0xFFFF;
        return 0;
    }
    if ((object->object.flags & 0x20000) != 0)
    {
        parent = object_parent(base);
        XASSERT(parent != NULL);
        matrix = object_world_matrix(parent);
        src = (MATRIX *)matrix;
        dst = &base->transform.sdk;
        TransposeMatrix(src, dst);
    }
    count = object->timer - 1;
    object->timer = count;
    if ((count & 0xFFFF) == 0xFFFF)
    {
        random = random_next();
        asset = object->resource;
        kind = object->template_idx;
        child = (EFFECT_PARTICLE *)object_create_hierarchy(asset, kind, &effect_particle_type, 8);
        child->object.flags = child->object.flags | 0x410;
        trig_phase = random & 0xFFF;
        s = (sint16)rsin(trig_phase);
        spread = object->speed;
        product = spread * s;
        child->velocity.v[0] = product / 4096;
        c = (sint16)rcos(trig_phase);
        spread = object->speed;
        product = spread * c;
        child->velocity.v[2] = product / 4096;
        random = random_next();
        velocity = object->vertical;
        product = random * velocity;
        child->object.transform.t[2] = 0;
        child->object.transform.t[1] = 0;
        child->object.transform.t[0] = 0;
        child->object.handler = &object_animation_destroy_handler;
        child->velocity.v[1] = velocity + (product >> 15);
        object_append_child(base, &child->object);
        count = object->period;
        object->timer = count;
    }
    child = (EFFECT_PARTICLE *)base->child;
    if (child == 0)
    {
        object_remove_registered(base);
        return 0xFFFFFFFF;
    }
    do
    {
        effect_particle_step(child);
        child = (EFFECT_PARTICLE *)child->object.next;
    } while (child != 0);
    return 0;
}

static uint32 particle_damage_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    PARTICLE_EMITTER *object = (PARTICLE_EMITTER *)base;
    RESOURCE *asset;
    OBJECT *owner, *removed;
    uint32 kind;
    uint32 random;
    uint32 trig_phase;
    uint32 flags;
    sint32 product;
    uint32 velocity;
    uint32 x;
    uint32 y;
    uint32 z;
    const MATRIX *matrix;
    EFFECT_PARTICLE *child;
    sint32 component, damage;
    uint16 next;
    FUNCTION_MARKER(0x8002C210, "SLUS_005.10");
    if (mode == 0)
    {
        next = object->timer - 1;
        object->timer = next;
        if (next != 0xFFFF)
            return 0;
        asset = object->resource;
        kind = object->template_idx;
        child = (EFFECT_PARTICLE *)object_create_hierarchy(asset, kind, &effect_particle_type, 8);
        random = random_next();
        flags = child->object.flags;
        trig_phase = random & 0xFFF;
        child->object.flags = flags | 0x4B4;
        component = (sint16)rsin(trig_phase);
        product = (uint32)object->speed * component;
        child->velocity.v[0] = product / 4096;
        component = (sint16)rcos(trig_phase);
        product = (uint32)object->speed * component;
        child->velocity.v[2] = product / 4096;
        random = random_next();
        velocity = object->vertical;
        product = random * velocity;
        child->velocity.v[1] = velocity + (product >> 15);
        matrix = object_world_matrix(base);
        x = matrix->t[0];
        y = matrix->t[1];
        z = matrix->t[2];
        child->object.transform.t[0] = x;
        child->object.transform.t[1] = y;
        child->object.transform.t[2] = z;
        child->object.handler = &effect_particle_handler;
        object_register(&child->object);
        object->timer = object->period;
        owner = object_hierarchy_root(base);
        damage = -object->object.health;
        vehicle_apply_damage((VEHICLE *)owner, damage, base->transform.t, 1);
        return 0;
    }
    if (mode == 2)
    {
        owner = object_hierarchy_root(base);
        owner->flags = owner->flags & 0xFBFFFFFF;
        removed = object_detach(base);
        object_free_active_tree(removed);
        return 0xFFFFFFFF;
    }
    return 0;
}

const OBJECT_HANDLER particle_emitter_handler = {particle_emitter_callback};
const OBJECT_HANDLER particle_damage_handler = {particle_damage_callback};
const VECTOR3 effect_origin = {{0, 0, 0}};

PARTICLE_EMITTER *particle_emitter_create(RESOURCE *resource, uint32 kind, const sint32 *pos)
{
    PARTICLE_EMITTER *object;
    uint32 flags, x, y, z;
    FUNCTION_MARKER(0x80040A80, "SLUS_005.10");
    object = (PARTICLE_EMITTER *)object_allocate(&particle_emitter_type);
    flags = object->object.flags;
    object->object.flags = flags | 0xA4;
    x = pos[0];
    y = pos[1];
    z = pos[2];
    object->object.pos.x = x;
    object->object.pos.y = y;
    object->object.pos.z = z;
    object->object.handler = &particle_emitter_handler;
    object->object.extent = 65536;
    object_update_matrix(&object->object);
    object->period = 4;
    object->speed = 512;
    object->resource = resource;
    object->template_idx = kind;
    object->vertical = -1536;
    return object;
}

typedef struct SPIRAL_EMITTER
{
    OBJECT object;
    uint16 timer, period;
    uint32 radial_step;
    sint32 vertical;
    uint16 phase_step, pitch_step, template_idx;
    RESOURCE *resource;
} SPIRAL_EMITTER;

typedef struct SPIRAL_PARTICLE
{
    OBJECT object;
    uint16 phase_step, pitch_step, orbit_phase;
    sint32 vertical_velocity;
    uint32 radius, radial_step;
} SPIRAL_PARTICLE;

static const OBJECT_TYPE spiral_emitter_type = {sizeof(SPIRAL_EMITTER), NULL};
static const OBJECT_TYPE spiral_particle_type = {sizeof(SPIRAL_PARTICLE), NULL};

static uint32 spiral_emitter_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    SPIRAL_EMITTER *object = (SPIRAL_EMITTER *)base;
    uint32 update_matrix = event != NULL ? event->val.scalar : 0;
    OBJECT *parent;
    RESOURCE *asset;
    SPIRAL_PARTICLE *child;
    uint32 count, kind, step, random;
    const MATRIX *matrix;
    uint32 vertical;
    uint32 velocity;
    uint32 pitch;
    uint32 pitch_step;
    uint32 phase;
    uint32 phase_step;
    uint32 trig_phase;
    uint32 radius;
    sint32 product;
    sint32 s, c;
    MATRIX *src, *dst;
    FUNCTION_MARKER(0x80040540, "SLUS_005.10");
    if (mode != 0)
    {
        if (mode == 2)
            object->timer = 0xFFFF;
        return 0;
    }
    if ((object->object.flags & 0x20000) != 0)
    {
        parent = object_parent(base);
        XASSERT(parent != NULL);
        matrix = object_world_matrix(parent);
        src = (MATRIX *)matrix;
        dst = &base->transform.sdk;
        TransposeMatrix(src, dst);
    }
    count = object->timer - 1;
    object->timer = count;
    if ((count & 0xFFFF) == 0xFFFF)
    {
        asset = object->resource;
        kind = object->template_idx;
        child = (SPIRAL_PARTICLE *)object_create_hierarchy(asset, kind, &spiral_particle_type, 8);
        child->object.flags = child->object.flags | 0x410;
        child->phase_step = object->phase_step;
        child->pitch_step = object->pitch_step;
        step = object->radial_step;
        child->radial_step = step;
        random = random_next();
        velocity = object->vertical;
        product = random * velocity;
        child->vertical_velocity = velocity + (product >> 15);
        child->object.pos.x = 0;
        child->object.pos.y = 0;
        child->object.pos.z = 0;
        child->object.handler = &object_animation_destroy_handler;
        if ((object->object.flags & 0x10000) != 0)
        {
            random = random_next();
            child->orbit_phase = random;
        }
        object_append_child(base, &child->object);
        count = object->period;
        object->timer = count;
    }
    child = (SPIRAL_PARTICLE *)base->child;
    if (child == 0)
    {
        if (object->object.back != 0)
            object_free_active_tree(object_detach(base));
        else
            object_remove_registered(base);
        return 0xFFFFFFFF;
    }
    do
    {
        vertical = child->object.pos.y;
        velocity = child->vertical_velocity;
        pitch = (uint16)child->object.rotation.z;
        pitch_step = child->pitch_step;
        phase = child->orbit_phase;
        phase_step = child->phase_step;
        phase += phase_step;
        child->orbit_phase = phase;
        trig_phase = phase & 0xFFF;
        child->object.pos.y = vertical + velocity;
        child->object.rotation.z = pitch + pitch_step;
        s = (sint16)rsin(trig_phase);
        radius = child->radius;
        product = radius * s;
        phase = child->orbit_phase;
        child->object.pos.x = product / 4096;
        trig_phase = phase & 0xFFF;
        c = (sint16)rcos(trig_phase);
        radius = child->radius;
        product = radius * c;
        step = child->radial_step;
        child->object.pos.z = product / 4096;
        child->radius = radius + step;
        if (update_matrix != 0)
            object_update_matrix(&child->object);
        child = (SPIRAL_PARTICLE *)child->object.next;
    } while (child != 0);
    return 0;
}

static const OBJECT_HANDLER spiral_handler = {spiral_emitter_callback};

OBJECT *spiral_emitter_create(RESOURCE *resource, uint32 kind, const sint32 *pos)
{
    SPIRAL_EMITTER *object;
    uint32 x, y, z;
    FUNCTION_MARKER(0x800407B4, "SLUS_005.10");
    object = (SPIRAL_EMITTER *)object_allocate(&spiral_emitter_type);
    object->object.flags |= 0xA4;
    x = pos[0];
    y = pos[1];
    z = pos[2];
    object->object.pos.x = x;
    object->object.pos.y = y;
    object->object.pos.z = z;
    object->object.handler = &spiral_handler;
    object->object.extent = 65536;
    object_update_matrix(&object->object);
    object->period = 7;
    object->resource = resource;
    object->template_idx = kind;
    object->radial_step = 256;
    object->vertical = -512;
    object->phase_step = 64;
    object->pitch_step = 32;
    return &object->object;
}
