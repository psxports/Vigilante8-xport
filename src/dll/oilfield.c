#include <string.h>
#include "game.h"
#include "oilfield.h"

typedef struct OIL_SPHERE
{
    OBJECT object;
    uint32 fragment_template;
} OIL_SPHERE;

typedef struct OIL_SPHERE_FRAGMENT
{
    OBJECT object;
    VECTOR3 vel;
    SVECTOR spin;
    uint16 spin_scale;
} OIL_SPHERE_FRAGMENT;

static const OBJECT_TYPE oil_sphere_type = {sizeof(OIL_SPHERE), NULL};
static const OBJECT_TYPE oil_sphere_fragment_type = {sizeof(OIL_SPHERE_FRAGMENT), NULL};
static sint32 oil_sphere_fragment_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event);
static sint32 oil_sphere_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event);

static const OBJECT_HANDLER oil_sphere_fragment_handler = {oil_sphere_fragment_callback};
const OBJECT_FACTORY oilfield_sphere_1_factory = {&oil_sphere_type, NULL};
const OBJECT_HANDLER oilfield_sphere_1_handler = {oil_sphere_callback};

static sint32 oil_sphere_fragment_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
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
        point.x = object->matrix.t[0];
        point.y = object->matrix.t[1] + object->extent;
        point.z = object->matrix.t[2];
        ground = object_ground_height(object, point.v, &n.vx, NULL);
        if (ground < point.y + 2048)
        {
            sint32 impact = (fragment->vel.x * n.vx + fragment->vel.y * n.vy + fragment->vel.z * n.vz) / 2048;
            if (impact < 0)
            {
                fragment->vel.x -= impact * n.vx / 4096;
                fragment->vel.y = (fragment->vel.y - impact * n.vy / 4096) / 2;
                fragment->vel.z -= impact * n.vz / 4096;
                object->matrix.t[1] = ground - object->extent;
            }
            else
            {
                fragment->vel.x += n.vx * 90 / 4096;
                fragment->vel.z += n.vz * 90 / 4096;
            }
            fragment->spin.vx = -fragment->vel.z * fragment->spin_scale / 4096;
            fragment->spin.vz = fragment->vel.x * fragment->spin_scale / 4096;
        }
        else
        {
            fragment->vel.y += 90;
        }
        matrix_apply_small_rot(&object->matrix, &object->matrix, &fragment->spin);
        {
            uint32 clock = game_clock.sim_tick;
            object->matrix.t[0] += fragment->vel.x;
            object->matrix.t[1] += fragment->vel.y;
            object->matrix.t[2] += fragment->vel.z;
            if ((clock - object->phase & 15) == 0)
                MatrixNormal(&object->matrix, &object->matrix);
        }
    }
    else if (mode == 3)
    {
        OBJECT *other = contact->object;
        if ((uint32)other->kind == 7)
        {
            if (object_apply_damage(object, other->counter) == 0)
                return 0;
        }
        else if ((uint32)other->kind == 2)
        {
            object_advance_damage_stage(object);
        }
        else
        {
            sint32 impact;
            col_resolve_contact(object, contact);
            resolved = &contact->result;
            impact = (fragment->vel.x * resolved->world_n.vx + fragment->vel.y * resolved->world_n.vy + fragment->vel.z * resolved->world_n.vz) / 2048;
            if (impact < 0)
            {
                fragment->vel.x -= impact * resolved->world_n.vx / 4096;
                fragment->vel.y -= impact * resolved->world_n.vy / 4096;
                fragment->vel.z -= impact * resolved->world_n.vz / 4096;
            }
            return 0;
        }
        object_remove_registered(object);
        return -1;
    }
    return 0;
}

static sint32 oil_sphere_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    OIL_SPHERE *sphere = (OIL_SPHERE *)object;
    COLLISION_CONTACT *contact = event != NULL ? event->contact : NULL;
    uint32 val = (mode == 3 || mode == 8) && event != NULL ? event->val.scalar : 0;
    uint32 changed;
    FUNCTION_MARKER(0x00000E78, "OILFIELD.DLL");
    if (mode == 1)
    {
        sphere->fragment_template = object->child->tpl;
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
        RESOURCE *asset = object->res;
        uint16 kind = sphere->fragment_template;
        OBJECT *child = object_create_hierarchy(asset, kind, &oil_sphere_fragment_type, 8);
        OIL_SPHERE_FRAGMENT *fragment = (OIL_SPHERE_FRAGMENT *)child;
        RESOURCE *owner = object->res;
        uint32 idx = sphere->fragment_template;
        sint32 denominator;
        XASSERT(idx < owner->template_count);
        object_compose_template_matrix(&child->matrix, object, &owner->templates[idx], NULL);
        object_update_extent(child);
        child->extent = (sint32)(child->extent * 3072) / 4096;
        child->id = 1000;
        child->handler = &oil_sphere_fragment_handler;
        fragment->vel.y = 0xFFFFF415;
        child->counter = object->attrib;
        child->flags |= 0x88;
        denominator = (sint32)(child->extent * 12867) / 4096;
        fragment->spin_scale = (denominator != 0 ? 16777216 / denominator : 0xFFFF);
        object_attach_vehicle_effect(child);
        object_register(child);
        object->handler = &object_default_handler;
        return -2147343396;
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
    VECTOR3 vel;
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
static const VECTOR3 oil_jet_force = {
    .v = {0, -1024, 4096}
};
static const VECTOR3 oil_radial_force = {
    .v = {0, -4096, 0}
};

static const struct
{
    COLLISION_BOX box;
    COLLISION_SHAPE end;
} oil_jet_shape =
    {
        {{1, 0}, {{-10240, -10240, 0}, {10240, 10240, 262144}}},
        {0,      0                                            }
},
  oil_radial_shape = {{{1, 0}, {{-10240, -262144, -10240}, {10240, 0, 10240}}}, {0, 0}};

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
        pool->free = object->next;
        object->next = 0;
        object_restart_anim(object);
    }
    return object;
}

static sint32 oil_particle_return_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PARTICLE_POOL *pool;

    FUNCTION_MARKER(0x80040470, "SLUS_005.10");
    if (mode != 5)
        return 0;
    object_detach(object);
    pool = object->target.pool;

    object->next = pool->free;
    pool->free = object;
    return -1;
}

static const OBJECT_HANDLER oil_particle_return_handler = {oil_particle_return_callback};

static sint32 oil_jet_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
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
                particle = (OIL_PARTICLE *)child;
                particle->vel.x = 0;
                particle->vel.y = 0;
                child->flags |= 0x410;
                child->matrix.t[2] = 0;
                child->matrix.t[1] = 0;
                child->matrix.t[0] = 0;
                child->handler = &oil_particle_return_handler;
                particle->vel.z = emitter->speed_z + ((sint32)(random_next() * emitter->speed_z) >> 15);
                object_append_child(object, child);
            }
            emitter->timer = emitter->period;
        }
        child = object->child;
        if (child == 0)
        {
            object_remove_registered(object);
            return -1;
        }
        do
        {
            OIL_PARTICLE *moving = (OIL_PARTICLE *)child;
            child->matrix.t[0] += moving->vel.x;
            child->matrix.t[1] += moving->vel.y;
            child->matrix.t[2] += moving->vel.z;
            moving->vel.y -= 64;
            moving->vel.z -= 32;
            child = child->next;
        } while (child != 0);
    }
    else if (mode == 3)
    {
        OBJECT *other = contact->object;
        if (other->kind == 2)
        {
            VECTOR3 force;
            matrix_rotate_long(&object->matrix, oil_jet_force.v, force.v);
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

static sint32 oil_radial_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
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
                uint32 trig_phase = random_next() & 0xFFF;
                particle = (OIL_PARTICLE *)child;
                child->flags |= 0x410;
                particle->vel.x = (sint32)(emitter->speed_xz * ((sint16)rsin(trig_phase))) / 4096;
                particle->vel.z = (sint32)(emitter->speed_xz * ((sint16)rcos(trig_phase))) / 4096;
                child->matrix.t[2] = 0;
                child->matrix.t[1] = 0;
                child->matrix.t[0] = 0;
                child->handler = &oil_particle_return_handler;
                particle->vel.y = emitter->speed_y + ((sint32)(random_next() * emitter->speed_y) >> 15);
                object_append_child(object, child);
            }
            emitter->timer = emitter->period;
        }
        child = object->child;
        if (child == 0)
        {
            object_remove_registered(object);
            return -1;
        }
        do
        {
            OIL_PARTICLE *moving = (OIL_PARTICLE *)child;
            child->matrix.t[0] += moving->vel.x;
            child->matrix.t[1] += moving->vel.y;
            child->matrix.t[2] += moving->vel.z;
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
    MATRIX matrix = {0};
    MATRIX *local;

    OIL_EMITTER *emitter;
    uint32 flags;
    FUNCTION_MARKER(0x0000047C, "OILFIELD.DLL");

    emitter = (OIL_EMITTER *)object_allocate(&oil_emitter_type);
    local = object_template_matrix(&matrix, parent->object.slot.definition);
    CompMatrixLV(&parent->object.matrix, local, &emitter->object.matrix);
    flags = emitter->object.flags;
    emitter->object.handler = &oil_jet_handler;
    emitter->object.extent = 0x40000;
    emitter->object.kind = 7;
    emitter->object.counter = 5;
    emitter->object.shape = (COLLISION_VIEW){&oil_jet_shape.box.header, sizeof(oil_jet_shape)};
    emitter->pool = &oil_particles;
    emitter->period = 3;
    emitter->speed_xz = 0;
    emitter->object.flags = flags | 0x184;
    emitter->speed_y = 0xFFFFFE00;
    emitter->speed_z = 0xC00;
    object_register(&emitter->object);
    return emitter;
}

static sint32 oil_pipe_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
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
        audio_play_at_point(voice, table, 59, child->matrix.t);
        return 0;
    }
    if (mode == 1)
    {
        const OBJECT_TEMPLATE *desc = object_find_template(object, 0x8000);
        OBJECT *child;
        object->slot.definition = (OBJECT_TEMPLATE *)desc;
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

static sint32 oil_pump_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 changed;
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x00000870, "OILFIELD.DLL");
    if (mode == 2)
    {
        OBJECT *child = object_allocate(&oil_emitter_type);
        OIL_EMITTER *emitter = (OIL_EMITTER *)child;
        uint32 flags, voice;
        const SOUND_BANK *table;
        memmove(&child->matrix, &object->matrix, sizeof(child->matrix));
        child->matrix.t[1] = terrain_height_at(child->matrix.t[0], child->matrix.t[2]);
        flags = child->flags;
        child->handler = &oil_radial_handler;
        child->extent = 0x40000;
        child->kind = 7;
        child->counter = 10;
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
        audio_play_at_point(voice, table, 59, child->matrix.t);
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

static sint32 oil_controller_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x000000E4, "OILFIELD.DLL");
    if (mode == 1)
    {
        OBJECT *src = object_list_get_id_first(&object_srcs, 0x100);
        OBJECT *active = pickup_spawn_from_src(0x7F000000, src);
        RESOURCE *desc = res_library[14];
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

static sint32 oil_rig_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x000001CC, "OILFIELD.DLL");
    if (mode == 1)
    {
        OBJECT *res = object_create_hierarchy(res_library[14], 0x24, &object_base_type, 8);
        uint32 random, scale;
        RESOURCE *asset;
        const OBJECT_TEMPLATE *desc;
        res->shape = (COLLISION_VIEW){0};
        random = random_next();
        asset = res_library[14];
        XASSERT(asset->anim.data != NULL && asset->anim.bytes >= sizeof(scale));

        memcpy(&scale, asset->anim.data, sizeof(scale));
        res->anim_tick = (sint32)(random * scale) >> 15;
        desc = object_find_template(object, 0x8000);
        object_attach_template(object, desc, res);
        scale = object->flags;
        object->handler = &object_default_handler;
        object->flags = scale | 4;
    }
    return object_default_callback(object, mode, event);
}

static sint32 oil_gate_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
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
            if (candidate->id == object->id)
                candidate->flags &= 0xFFFFFFFD;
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
