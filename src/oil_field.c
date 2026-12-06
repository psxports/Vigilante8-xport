#include <string.h>

#include "game.h"
#include "oil_field.h"

typedef struct OIL_SPHERE
{
    OBJECT object;
    uint32 fragment_template;
} OIL_SPHERE;

typedef struct OIL_SPHERE_FRAGMENT
{
    OBJECT object;
    VECTOR3 velocity;
    SVECTOR spin;
    uint16 spin_scale;
} OIL_SPHERE_FRAGMENT;

static const OBJECT_TYPE oil_sphere_type = {sizeof(OIL_SPHERE), NULL};
static const OBJECT_TYPE oil_sphere_fragment_type = {sizeof(OIL_SPHERE_FRAGMENT), NULL};
static uint32 oil_sphere_fragment_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event);
static uint32 oil_sphere_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event);

static const OBJECT_HANDLER oil_sphere_fragment_handler = {oil_sphere_fragment_callback};
const OBJECT_FACTORY oilfield_sphere_1_factory = {&oil_sphere_type, NULL};
const OBJECT_HANDLER oilfield_sphere_1_handler = {oil_sphere_callback};

static uint32 oil_sphere_fragment_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    OIL_SPHERE_FRAGMENT *fragment = (OIL_SPHERE_FRAGMENT *)object;
    COLLISION_CONTACT *contact = event != NULL ? event->contact : NULL;
    COLLISION_RESULT *resolved;
    FUNCTION_MARKER(0x00000A30, "OILFIELD.DLL");
    if (mode == 0)
    {
        VECTOR3 point;
        SVECTOR n;
        sint32 ground;
        uint32 y;
        uint32 radius;
        point.v[0] = object->transform.t[0];
        y = object->transform.t[1];
        radius = object->extent;
        point.v[1] = y + radius;
        point.v[2] = object->transform.t[2];
        ground = object_ground_height(object, point.v, &n.vx, NULL);
        if (ground < (sint32)(point.v[1] + 2048u))
        {
            sint32 nx = n.vx;
            uint32 vx = fragment->velocity.x;
            uint32 ny = n.vy;
            uint32 vy = fragment->velocity.y;
            sint32 nz = n.vz;
            uint32 vz = fragment->velocity.z;
            sint32 impact = (sint32)(vx * nx + vy * ny + vz * nz) / 2048;
            uint32 scale;
            sint32 spin_x;
            sint32 spin_z;
            if (impact < 0)
            {
                sint32 correction = (sint32)(impact * (uint32)nx) / 4096;
                fragment->velocity.x = vx - correction;
                correction = (sint32)(impact * (uint32)n.vy) / 4096;
                vy = fragment->velocity.y;
                fragment->velocity.y = (sint32)(vy - correction) / 2;
                correction = (sint32)(impact * (uint32)n.vz) / 4096;
                vz = fragment->velocity.z;
                scale = object->extent;
                fragment->velocity.z = vz - correction;
                object->transform.t[1] = ground - scale;
            }
            else
            {
                fragment->velocity.x = vx + nx * 90 / 4096;
                nz = n.vz;
                vz = fragment->velocity.z;
                fragment->velocity.z = vz + nz * 90 / 4096;
            }
            vz = fragment->velocity.z;
            scale = fragment->spin_scale;
            spin_x = (sint32)((-vz) * scale) / 4096;
            vx = fragment->velocity.x;
            spin_z = (sint32)(vx * scale) / 4096;
            fragment->spin.vx = spin_x;
            fragment->spin.vz = spin_z;
        }
        else
        {
            fragment->velocity.y = fragment->velocity.y + 90u;
        }
        matrix_apply_small_rotation(&object->transform.sdk, &object->transform.sdk, &fragment->spin);
        {
            uint32 x = object->transform.t[0];
            uint32 vx = fragment->velocity.x;
            uint32 y = object->transform.t[1];
            uint32 vy = fragment->velocity.y;
            uint32 z = object->transform.t[2];
            uint32 vz = fragment->velocity.z;
            uint32 phase = object->phase;
            uint32 clock = game_clock.sim_tick;
            object->transform.t[0] = x + vx;
            object->transform.t[1] = y + vy;
            object->transform.t[2] = z + vz;
            if (((clock - phase) & 15) == 0)
                MatrixNormal(&object->transform.sdk, &object->transform.sdk);
        }
    }
    else if (mode == 3)
    {
        OBJECT *other = contact->object;
        uint32 type = other->kind;
        if (type == 7)
        {
            if (object_apply_damage(object, other->health) == 0)
                return 0;
        }
        else if (type == 2)
        {
            VECTOR3 force;
            uint32 other_pos = other->transform.t[0];
            uint32 pos = object->transform.t[0];
            force.v[0] = (other_pos - pos) << 3;
            other_pos = other->transform.t[1];
            pos = object->transform.t[1];
            force.v[1] = (other_pos - pos) << 3;
            other_pos = other->transform.t[2];
            pos = object->transform.t[2];
            force.v[2] = (other_pos - pos) << 3;
            (void)force.v;
            object_advance_damage_stage(object);
        }
        else
        {
            uint32 nx;
            uint32 vx;
            uint32 ny;
            uint32 vy;
            uint32 nz;
            uint32 vz;
            sint32 impact;
            col_resolve_contact(object, contact);
            resolved = &contact->result;
            nx = resolved->world_n.vx;
            vx = fragment->velocity.x;
            ny = resolved->world_n.vy;
            vy = fragment->velocity.y;
            nz = resolved->world_n.vz;
            vz = fragment->velocity.z;
            impact = (sint32)(vx * nx + vy * ny + vz * nz) / 2048;
            if (impact < 0)
            {
                sint32 correction = (sint32)(impact * nx) / 4096;
                fragment->velocity.x = vx - correction;
                ny = resolved->world_n.vy;
                correction = (sint32)(impact * ny) / 4096;
                vy = fragment->velocity.y;
                fragment->velocity.y = vy - correction;
                nz = resolved->world_n.vz;
                correction = (sint32)(impact * nz) / 4096;
                vz = fragment->velocity.z;
                fragment->velocity.z = vz - correction;
            }
            return 0;
        }
        object_remove_registered(object);
        return 0xFFFFFFFF;
    }
    return 0;
}

static uint32 oil_sphere_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    OIL_SPHERE *sphere = (OIL_SPHERE *)object;
    COLLISION_CONTACT *contact = event != NULL ? event->contact : NULL;
    uint32 val = (mode == 3 || mode == 8) && event != NULL ? event->val.scalar : 0;
    uint32 changed;
    FUNCTION_MARKER(0x00000E78, "OILFIELD.DLL");
    if (mode == 1)
    {
        OBJECT *node = object->child;
        sphere->fragment_template = node->template_idx;
        return 0;
    }
    if (mode == 6)
        return 132;
    if (mode == 3)
        changed = object_apply_contact_damage(object, contact);
    else if (mode == 8)
        changed = object_apply_damage(object, val);
    else
        return 0;
    if (changed != 0)
    {
        RESOURCE *asset = object->resource;
        uint16 kind = sphere->fragment_template;
        OBJECT *child = object_create_hierarchy(asset, kind, &oil_sphere_fragment_type, 8);
        OIL_SPHERE_FRAGMENT *fragment = (OIL_SPHERE_FRAGMENT *)child;
        RESOURCE *owner = object->resource;
        uint32 idx = sphere->fragment_template;
        uint32 radius;
        uint16 health;
        uint32 flags;
        sint32 denominator;
        uint32 spin;
        XASSERT(idx < owner->template_count);
        object_compose_template_matrix(&child->transform.sdk, object, &owner->templates[idx], NULL);
        object_update_extent(child);
        radius = child->extent;
        child->extent = (sint32)(radius * 3072) / 4096;
        child->id = 1000;
        health = object->attributes;
        radius = child->extent;
        child->handler = &oil_sphere_fragment_handler;
        fragment->velocity.y = 0xFFFFF415u;
        flags = child->flags;
        child->health = health;
        child->flags = flags | 0x88;
        denominator = (sint32)(radius * 12867) / 4096;
        spin = denominator != 0 ? 16777216 / denominator : 0xFFFFFFFF;
        fragment->spin_scale = spin;
        object_attach_vehicle_effect(child);
        object_register(child);
        object->handler = &object_default_handler;
        return 0x800223DC;
    }
    return 0;
}

struct PARTICLE_POOL
{
    OBJECT *free;
};

typedef struct OIL_PARTICLE
{
    OBJECT object;
    VECTOR3 velocity;
} OIL_PARTICLE;

typedef struct OIL_EMITTER
{
    OBJECT object;
    uint16 timer, period;
    uint32 speed_xz, speed_y, speed_z;
    PARTICLE_POOL *pool;
} OIL_EMITTER;

typedef struct OIL_PIPE
{
    OBJECT object;
    OBJECT_REF emitter;
} OIL_PIPE;

static PARTICLE_POOL oil_particles;
static const OBJECT_TYPE oil_particle_type = {sizeof(OIL_PARTICLE), NULL};
static const OBJECT_TYPE oil_emitter_type = {sizeof(OIL_EMITTER), NULL};
static const OBJECT_TYPE oil_pipe_type = {sizeof(OIL_PIPE), NULL};
static const VECTOR3 oil_jet_force = {.v = {0, -1024, 4096}};
static const VECTOR3 oil_radial_force = {.v = {0, -4096, 0}};

static const struct
{
    COLLISION_BOX box;
    COLLISION_SHAPE end;
} oil_jet_shape = {{{1, 0}, {{-10240, -10240, 0}, {10240, 10240, 262144}}}, {0, 0}}, oil_radial_shape = {{{1, 0}, {{-10240, -262144, -10240}, {10240, 0, 10240}}}, {0, 0}};

static void oil_pool_release(void)
{
    OBJECT *head = oil_particles.free;
    oil_particles.free = NULL;
    object_destroy_tree(head);
}

static void oil_build_particle_pool(PARTICLE_POOL *pool, RESOURCE *desc)
{
    OBJECT *head = NULL, *node;
    sint32 idx;
    FUNCTION_MARKER(0x800402B8, "SLUS_005.10");
    for (idx = 0; idx < 128; ++idx)
    {
        node = object_create_hierarchy(desc, 18, &oil_particle_type, 8);
        node->next = head;
        head = node;
        object_ref_clear(&node->target.link);
        node->target.pool = pool;
    }
    pool->free = head;
}

static OBJECT *oil_particle_take(PARTICLE_POOL *pool)
{
    OBJECT *object;
    FUNCTION_MARKER(0x80040378, "SLUS_005.10");
    object = pool->free;
    if (object != 0)
    {
        OBJECT *next = object->next;
        pool->free = next;
        object->next = 0;
        object_restart_animation(object);
    }
    return object;
}

static uint32 oil_particle_return_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PARTICLE_POOL *pool;
    OBJECT *head;
    FUNCTION_MARKER(0x80040470, "SLUS_005.10");
    if (mode != 5)
        return 0;
    object_detach(object);
    pool = object->target.pool;
    head = pool->free;
    object->next = head;
    pool->free = object;
    return 0xFFFFFFFF;
}

static const OBJECT_HANDLER oil_particle_return_handler = {oil_particle_return_callback};

static uint32 oil_jet_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    OIL_EMITTER *emitter = (OIL_EMITTER *)object;
    COLLISION_CONTACT *contact = event != NULL ? event->contact : NULL;
    FUNCTION_MARKER(0x000002B0, "OILFIELD.DLL");
    if (mode == 0)
    {
        uint16 timer = emitter->timer - 1;
        OBJECT *child;
        OIL_PARTICLE *particle;
        emitter->timer = timer;
        if (timer == 0xFFFF)
        {
            child = oil_particle_take(emitter->pool);
            if (child != 0)
            {
                uint32 flags = child->flags;
                uint32 random, base;
                particle = (OIL_PARTICLE *)child;
                particle->velocity.v[0] = 0;
                particle->velocity.v[1] = 0;
                child->flags = flags | 0x410;
                random = random_next();
                base = emitter->speed_z;
                child->transform.t[2] = 0;
                child->transform.t[1] = 0;
                child->transform.t[0] = 0;
                child->handler = &oil_particle_return_handler;
                particle->velocity.v[2] = base + ((sint32)(random * base) >> 15);
                object_append_child(object, child);
            }
            emitter->timer = emitter->period;
        }
        child = object->child;
        if (child == 0)
        {
            object_remove_registered(object);
            return 0xFFFFFFFF;
        }
        do
        {
            OIL_PARTICLE *moving = (OIL_PARTICLE *)child;
            uint32 x = child->transform.t[0];
            uint32 vx = moving->velocity.v[0];
            uint32 y = child->transform.t[1];
            uint32 vy = moving->velocity.v[1];
            uint32 vz = moving->velocity.v[2];
            uint32 z = child->transform.t[2];
            child->transform.t[0] = x + vx;
            child->transform.t[1] = y + vy;
            child->transform.t[2] = z + vz;
            moving->velocity.v[1] = vy - 0x40;
            moving->velocity.v[2] = vz - 0x20;
            child = child->next;
        } while (child != 0);
    }
    else if (mode == 3)
    {
        OBJECT *other = contact->object;
        if (other->kind == 2)
        {
            VECTOR3 force;
            matrix_rotate_long(&object->transform.sdk, oil_jet_force.v, force.v);
            object_apply_force(&((VEHICLE *)other)->rigid, force.v, object->pos.v);
            vehicle_start_damage_smoke((VEHICLE *)other);
        }
    }
    else if (mode == 2)
    {
        emitter->timer = 0xFFFF;
    }
    return 0;
}

static const OBJECT_HANDLER oil_jet_handler = {oil_jet_callback};

static uint32 oil_radial_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    OIL_EMITTER *emitter = (OIL_EMITTER *)object;
    COLLISION_CONTACT *contact = event != NULL ? event->contact : NULL;
    FUNCTION_MARKER(0x00000668, "OILFIELD.DLL");
    if (mode == 0)
    {
        uint16 timer = emitter->timer - 1;
        OBJECT *child;
        OIL_PARTICLE *particle;
        emitter->timer = timer;
        if (timer == 0xFFFF)
        {
            child = oil_particle_take(emitter->pool);
            if (child != 0)
            {
                uint32 random = random_next();
                uint32 flags = child->flags;
                uint32 trig_phase = random & 0xFFF;
                uint32 s;
                uint32 c;
                uint32 speed;
                uint32 base;
                particle = (OIL_PARTICLE *)child;
                child->flags = flags | 0x410;
                s = (sint16)rsin(trig_phase);
                speed = emitter->speed_xz;
                particle->velocity.v[0] = (sint32)(speed * s) / 4096;
                c = (sint16)rcos(trig_phase);
                speed = emitter->speed_xz;
                particle->velocity.v[2] = (sint32)(speed * c) / 4096;
                random = random_next();
                base = emitter->speed_y;
                child->transform.t[2] = 0;
                child->transform.t[1] = 0;
                child->transform.t[0] = 0;
                child->handler = &oil_particle_return_handler;
                particle->velocity.v[1] = base + ((sint32)(random * base) >> 15);
                object_append_child(object, child);
            }
            emitter->timer = emitter->period;
        }
        child = object->child;
        if (child == 0)
        {
            object_remove_registered(object);
            return 0xFFFFFFFF;
        }
        do
        {
            OIL_PARTICLE *moving = (OIL_PARTICLE *)child;
            uint32 x = child->transform.t[0];
            uint32 vx = moving->velocity.v[0];
            uint32 y = child->transform.t[1];
            uint32 vy = moving->velocity.v[1];
            uint32 z = child->transform.t[2];
            uint32 vz = moving->velocity.v[2];
            child->transform.t[0] = x + vx;
            child->transform.t[1] = y + vy;
            child->transform.t[2] = z + vz;
            child = child->next;
        } while (child != 0);
    }
    else if (mode == 3)
    {
        OBJECT *other = contact->object;
        if (other->kind == 2)
        {
            object_apply_force(&((VEHICLE *)other)->rigid, oil_radial_force.v, object->pos.v);
            vehicle_start_damage_smoke((VEHICLE *)other);
        }
    }
    else if (mode == 2)
    {
        emitter->timer = 0xFFFF;
    }
    return 0;
}

static const OBJECT_HANDLER oil_radial_handler = {oil_radial_callback};

static OIL_EMITTER *oil_jet_create(OIL_PIPE *parent)
{
    MATRIX transform = {0};
    MATRIX *local;
    OBJECT *child;
    OIL_EMITTER *emitter;
    uint32 flags;
    FUNCTION_MARKER(0x0000047C, "OILFIELD.DLL");
    child = object_allocate(&oil_emitter_type);
    emitter = (OIL_EMITTER *)child;
    local = object_template_matrix(&transform, parent->object.attachment.definition);
    CompMatrixLV(&parent->object.transform.sdk, local, &child->transform.sdk);
    flags = child->flags;
    child->handler = &oil_jet_handler;
    child->extent = 0x40000;
    child->kind = 7;
    child->health = 5;
    child->shape = (COLLISION_VIEW){&oil_jet_shape.box.header, sizeof(oil_jet_shape)};
    emitter->pool = &oil_particles;
    emitter->period = 3;
    emitter->speed_xz = 0;
    child->flags = flags | 0x184;
    emitter->speed_y = 0xFFFFFE00;
    emitter->speed_z = 0xC00;
    object_register(child);
    return emitter;
}

static uint32 oil_pipe_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    OIL_PIPE *pipe = (OIL_PIPE *)object;
    uint32 changed;
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x00000540, "OILFIELD.DLL");
    if (mode == 2)
    {
        OIL_EMITTER *emitter = oil_jet_create(pipe);
        OBJECT *child = &emitter->object;
        uint32 voice;
        const SOUND_BANK *table;
        object_schedule(child, 60);
        object_schedule(object, 240);
        voice = audio_find_voice();
        table = audio_playback.main_bank;
        audio_play_at_point(voice, table, 59, child->transform.t);
        return 0;
    }
    if (mode == 1)
    {
        const OBJECT_TEMPLATE *desc = object_find_template(object, 0x8000);
        OBJECT *child;
        object->attachment.definition = (OBJECT_TEMPLATE *)desc;
        child = &oil_jet_create(pipe)->object;
        object_ref_set(&pipe->emitter, object, child);
        return 0;
    }
    if (mode == 3)
        changed = object_apply_col_damage(object, event->contact->object);
    else if (mode == 8)
        changed = object_apply_damage(object, val);
    else
        return 0;
    if (changed != 0)
    {
        OBJECT *child = pipe->emitter.object;
        if (child != 0)
        {
            object_schedule(child, 0);
            object_schedule(object, 240);
            object_ref_clear(&pipe->emitter);
        }
    }
    return 0;
}

static uint32 oil_pump_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 changed;
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x00000870, "OILFIELD.DLL");
    if (mode == 2)
    {
        OBJECT *child = object_allocate(&oil_emitter_type);
        OIL_EMITTER *emitter = (OIL_EMITTER *)child;
        uint32 x, z, height, flags, voice;
        const SOUND_BANK *table;
        child->transform.sdk = object->transform.sdk;
        x = child->transform.t[0];
        z = child->transform.t[2];
        height = terrain_height_at(x, z);
        flags = child->flags;
        child->transform.t[1] = height;
        child->handler = &oil_radial_handler;
        child->extent = 0x40000;
        child->kind = 7;
        child->health = 10;
        child->shape = (COLLISION_VIEW){&oil_radial_shape.box.header, sizeof(oil_radial_shape)};
        emitter->pool = &oil_particles;
        emitter->period = 4;
        emitter->speed_xz = 512;
        child->flags = flags | 0x184;
        emitter->speed_y = 0xFFFFFA00;
        emitter->speed_z = 0;
        object_register(child);
        object_schedule(child, 60);
        object_schedule(object, 900);
        voice = audio_find_voice();
        table = audio_playback.main_bank;
        audio_play_at_point(voice, table, 59, child->transform.t);
        return 0;
    }
    if (mode == 3)
        changed = object_apply_col_damage(object, event->contact->object);
    else if (mode == 8)
        changed = object_apply_damage(object, val);
    else
        return 0;
    if (changed != 0 && (object->flags & 1) == 0)
    {
        object_schedule(object, 240);
        object_ref_clear(&object->support);
    }
    return 0;
}

static uint32 oil_controller_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x000000E4, "OILFIELD.DLL");
    if (mode == 1)
    {
        OBJECT *src = object_list_get_id_first(&object_srcs, 0x100);
        OBJECT *active = pickup_spawn_from_src(0x7F000000, src);
        RESOURCE *desc = resource_library[14u];
        game_flow.pickups.weapons = active != 0;
        oil_build_particle_pool(&oil_particles, desc);
    }
    if (mode == 1 || mode == 2)
    {
        vehicle_schedule_ai();
        object_schedule(object, 0xF0);
    }
    else if (mode == 17)
    {
        pickup_handle_destroyed_object(object);
    }
    else if (mode == 4)
    {
        oil_pool_release();
    }
    return 0;
}

const OBJECT_FACTORY oilfield_oil_field_factory = {&object_base_type, NULL};
const OBJECT_HANDLER oilfield_oil_field_handler = {oil_controller_callback};
const OBJECT_FACTORY oilfield_pipe_end_1_factory = {&oil_pipe_type, NULL};
const OBJECT_HANDLER oilfield_pipe_end_1_handler = {oil_pipe_callback};
const OBJECT_FACTORY oilfield_oil_pump_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER oilfield_oil_pump_1_handler = {oil_pump_callback};

static uint32 oil_rig_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x000001CC, "OILFIELD.DLL");
    if (mode == 1)
    {
        OBJECT *resource = object_create_hierarchy(resource_library[14u], 0x24, &object_base_type, 8);
        uint32 random, scale;
        RESOURCE *asset;
        const OBJECT_TEMPLATE *desc;
        resource->shape = (COLLISION_VIEW){0};
        random = random_next();
        asset = resource_library[14u];
        XASSERT(asset->animation.data != NULL && asset->animation.bytes >= sizeof(scale));
        if (asset->animation.data == NULL || asset->animation.bytes < sizeof(scale))
            game_fatal("Missing oil rig animation data");
        memcpy(&scale, asset->animation.data, sizeof(scale));
        resource->anim_tick = (sint32)(random * scale) >> 15;
        desc = object_find_template(object, 0x8000);
        object_attach_template(object, desc, resource);
        scale = object->flags;
        object->handler = &object_default_handler;
        object->flags = scale | 4;
    }
    return object_default_callback(object, mode, event);
}

static uint32 oil_gate_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 changed;
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x00001028, "OILFIELD.DLL");
    if (mode == 3)
        changed = object_apply_col_damage(object, event->contact->object);
    else if (mode == 8)
        changed = object_apply_damage(object, val);
    else
        return 0;
    if (changed != 0)
    {
        PSX_RECT rect;
        OBJECT_NODE *node;
        OBJECT_NODE *next;
        rect.x = object->pos.x / 65536;
        rect.y = object->pos.z / 65536;
        rect.w = 1;
        rect.h = 1;
        navigation_fill_area(&rect, 0x8F80);
        node = object_srcs.head.next;
        next = node->next;
        while (next != 0)
        {
            OBJECT *candidate = node->object;
            sint32 identity = object->id;
            sint32 candidate_identity = candidate->id;
            if (candidate_identity == identity)
                candidate->flags = candidate->flags & 0xFFFFFFFD;
            node = next;
            next = next->next;
        }
    }
    return 0;
}

const OBJECT_FACTORY oilfield_rig_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER oilfield_rig_1_handler = {oil_rig_callback};
const OBJECT_FACTORY oilfield_pipe_gate_gate_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER oilfield_pipe_gate_gate_1_handler = {oil_gate_callback};
