#include <string.h>
#include "game.h"
#include "effect.h"
#include "vehicle.h"
#include <stddef.h>
#include <stdlib.h>

static void advance_debris_pos(OBJECT *object)
{
    object->matrix.t[0] += object->debris.vel.x;
    object->matrix.t[1] += object->debris.vel.y;
    object->matrix.t[2] += object->debris.vel.z;
}

static sint32 debris_contact_proj(OBJECT *object, const COLLISION_RESULT *resolved, uint32 *vel_x_ret, sint32 *n_x_ret)
{
    sint32 n_x;
    uint32 vel_x;
    sint32 product;
    n_x = resolved->world_n.vx;
    vel_x = object->debris.vel.x;
    product = vel_x * n_x + (uint32)object->debris.vel.y * resolved->world_n.vy + (uint32)object->debris.vel.z * resolved->world_n.vz;
    *vel_x_ret = vel_x;
    if (n_x_ret != NULL)
        *n_x_ret = n_x;
    return product / 2048;
}

static sint32 bounce_debris_from_ground(OBJECT *object, uint32 height)
{
    uint32 count;
    count = object->debris.bounces;
    object->matrix.t[1] = height;
    count -= 1;
    object->debris.bounces = count;
    object->debris.vel.y = -object->debris.vel.y / 2;
    if ((count & 0xFF) != 0)
        return 0;
    return -1;
}

static void reset_debris_bounce_count(OBJECT *object)
{
    object->debris.bounces = (sint32)object->extent < 0x2800 ? 3 : (sint32)object->extent < 0x7800 ? 2 : 1;
}

static sint32 debris_billboard_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *object = base;
    COLLISION_RESULT *resolved;
    uint32 height;
    uint32 vel_x;
    sint32 proj, n_x;
    FUNCTION_MARKER(0x8003E8A0, "SLUS_005.10");
    if (mode == 0)
    {
        advance_debris_pos(object);
        object->debris.vel.y += 90;
        height = terrain_height_at(object->matrix.t[0], object->matrix.t[2]);
        if ((sint32)height < object->matrix.t[1])
        {
            sint32 result = bounce_debris_from_ground(object, height);
            if (result < 0)
                object_remove_registered(base);
            return result;
        }
        return 0;
    }
    if (mode == 1)
    {
        base->debris.active = 1;
        reset_debris_bounce_count(object);
        return 0;
    }
    if (mode != 3)
        return 0;
    col_resolve_contact(base, event->contact);
    resolved = &event->contact->result;
    proj = debris_contact_proj(object, resolved, &vel_x, &n_x);
    if (proj < 0)
    {
        object->debris.vel.x = vel_x - (sint32)((uint32)proj * n_x) / 4096;
        object->debris.vel.y -= (sint32)((uint32)proj * resolved->world_n.vy) / 4096;
        object->debris.vel.z -= (sint32)((uint32)proj * resolved->world_n.vz) / 4096;
    }
    reset_debris_bounce_count(object);
    return 0;
}

static sint32 debris_step(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *object = base;
    COLLISION_RESULT *resolved;
    VECTOR3 impulse;
    sint32 proj;
    sint32 kind;
    sint32 vel;
    uint32 vel_x;
    sint32 height;
    OBJECT *other;
    if (mode == 1)
    {
        base->debris.active = 1;
        return 0;
    }
    if (mode == 0)
    {
        advance_debris_pos(object);
        matrix_rotate_axes(&base->matrix, object->debris.spin.x, object->debris.spin.y, object->debris.spin.z);
        vel = object->debris.vel.y + 90;
        object->debris.vel.y = vel;
        if (vel <= 0)
            return 0;
        height = object_ground_height(base, base->matrix.t, NULL, NULL);
        if (height < object->matrix.t[1])
            return bounce_debris_from_ground(object, height);
        return 0;
    }
    if (mode != 3)
        return 0;
    other = event->contact->object;
    if (other->kind != 2)
        return 0;
    col_resolve_contact(base, event->contact);
    resolved = &event->contact->result;
    proj = debris_contact_proj(object, resolved, &vel_x, NULL);
    if (proj >= 0)
        return 0;
    impulse.x = vel_x << 7;
    impulse.y = object->debris.vel.y * 128;
    impulse.z = object->debris.vel.z * 128;
    object_apply_force(&((VEHICLE *)other)->rigid, impulse.v, base->matrix.t);
    kind = other->id;
    if (kind < 0)
        input_rumble_set_decay(~kind, 255, 2, 128);
    object->debris.vel.x -= (sint32)((uint32)proj * resolved->world_n.vx) / 4096;
    object->debris.vel.y -= (sint32)((uint32)proj * resolved->world_n.vy) / 4096;
    object->debris.vel.z -= (sint32)((uint32)proj * resolved->world_n.vz) / 4096;
    return 0;
}

static sint32 debris_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    sint32 result;
    FUNCTION_MARKER(0x8003EAB0, "SLUS_005.10");
    result = debris_step(base, mode, event);
    if (result < 0)
        object_remove_registered(base);
    return result;
}

static sint32 pickup_debris_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    static const sint8 respawn_kind[18] = {2, -1, -1, -1, -1, -1, -1, 6, -1, -1, 9, -1, -1, 8, -1, -1, -1, 4};
    MATRIX matrix;
    RESOURCE *asset;
    OBJECT *spawned;
    uint32 ammo, idx;
    sint32 result;
    sint32 kind;
    FUNCTION_MARKER(0x8003CB64, "SLUS_005.10");
    result = debris_step(base, mode, event);
    if (result >= 0)
        return result;
    memcpy(&matrix, &base->matrix, sizeof(matrix));
    asset = base->res;
    ammo = base->counter;
    idx = base->tpl;
    object_remove_registered(base);
    if (asset == res_library[15])
    {
        if (idx >= 18)
            return result;
        kind = respawn_kind[idx];
        if (kind < 0)
            return result;
    }
    else
        kind = 14;
    spawned = object_create_factory(&main_pu_weapon_upgrade_factory, level_objects.pickup_res, kind, 0);
    spawned->counter = ammo;
    memmove(&spawned->matrix, &matrix, sizeof(spawned->matrix));
    spawned->pos.x = matrix.t[0];
    spawned->pos.y = matrix.t[1];
    spawned->pos.z = matrix.t[2];
    spawned->phase = random_next();
    spawned->handler = &main_pu_weapon_upgrade_handler;
    object_activate(spawned);
    object_prepare_lod(spawned);
    object_schedule(spawned, 600);
    return result;
}

const OBJECT_TYPE debris_type = {sizeof(OBJECT), NULL};
const OBJECT_HANDLER debris_billboard_handler = {debris_billboard_callback};
const OBJECT_HANDLER debris_handler = {debris_callback};

const OBJECT_HANDLER weapon_pickup_handler = {pickup_debris_callback};

static const OBJECT_FACTORY detached_debris_factory = {&debris_type, NULL};

OBJECT *object_detach_to_debris(OBJECT *object)
{
    OBJECT *parent, *child;
    const MATRIX *matrix;
    MATRIX *object_matrix;
    FUNCTION_MARKER(0x8003FF28, "SLUS_005.10");
    XASSERT(object != NULL && (object->type == &object_base_type || object->type == &weapon_type || object->type == &vehicle_wheel_type || object->type == &debris_type));

    parent = object_parent(object);
    XASSERT(parent != NULL);

    matrix = object_world_matrix(parent);
    object_deactivate(object);
    object_matrix = &object->matrix;
    CompMatrixLV(((MATRIX *)matrix), object_matrix, object_matrix);
    object_detach(object);
    object->kind = 1;
    object->handler = &debris_handler;
    object->flags = (object->flags | 0x80) & 0xFFFFBFFF;
    object->factory = &detached_debris_factory;
    object->debris.active = 1;
    child = object->child;
    if (child != 0)
        child->back = object;
    object->debris.vel.x = (object->pos.x * 512) >> 12;
    object->debris.vel.y = (object->pos.y * 512) >> 12;
    object->debris.vel.z = (object->pos.z * 512) >> 12;
    object->debris.spin.x = random_next() & 0xFF;
    object->debris.spin.y = random_next() & 0xFF;
    object->debris.spin.z = random_next() & 0xFF;
    object->pos.x = object->matrix.t[0];
    object->pos.y = object->matrix.t[1];
    object->pos.z = object->matrix.t[2];
    object->debris.bounces = 2;
    matrix_rotate_long(matrix, object->debris.vel.v, object->debris.vel.v);
    object_activate(object);
    return object;
}

typedef struct GROUP_PARTICLE
{
    OBJECT object;
    SVECTOR3 spin;
    VECTOR3 vel;
    uint32 lifetime;
} GROUP_PARTICLE;

static sint32 effect_grp_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event);
static sint32 effect_delayed_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event);
static sint32 effect_tumble_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event);

const OBJECT_TYPE effect_tumble_type = {sizeof(OBJECT), NULL};
static const OBJECT_TYPE grp_particle_type = {sizeof(GROUP_PARTICLE), NULL};
static const OBJECT_HANDLER grp_handler = {effect_grp_callback};
static const OBJECT_HANDLER delayed_handler = {effect_delayed_callback};
static const OBJECT_HANDLER tumble_handler = {effect_tumble_callback};

static void effect_emit_desc(RESOURCE *res, uint32 idx, const MATRIX *matrix);
static OBJECT *effect_create_grp(RESOURCE *res, uint32 kind, const MATRIX *matrix, const sint32 *spread, sint32 count);

OBJECT *effect_create_chain(RESOURCE *res, uint32 idx, const MATRIX *matrix, uint32 mode)
{
    MATRIX composed;
    OBJECT *head = NULL, *object;
    DEBRIS_MOTION *debris;
    PARTICLE_EMITTER *emitter;
    OBJECT_TEMPLATE *rec;
    uint32 category;
    uint32 flags;
    uint32 lifetime;
    FUNCTION_MARKER(0x8003F4A0, "SLUS_005.10");
    idx &= 0xFFFF;
    while (idx != 0xFFFF)
    {
        XASSERT(idx < res->template_count);
        rec = &res->templates[idx];
        memset((uint8 *)&composed + sizeof(composed.m), 0, offsetof(MATRIX, t) - sizeof(composed.m));
        object_template_matrix(&composed, rec);
        CompMatrixLV((MATRIX *)matrix, &composed, &composed);
        if ((uint32)rec->model == 0x8502)
        {
            if (mode != 0)
            {
                emitter = particle_emitter_create(res_library[14], 18, matrix->t);
                object = &emitter->object;
                object->flags |= 0x20000;
                object_enable_updates(object);
                object_enable_anim(object);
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
        if ((uint32)rec->model == 0xFFFF && mode != 0)
            goto clone_rec;
        category = (uint32)rec->model >> 12;
        if (category >= 15)
            goto next_rec;
        switch (category)
        {
            case 0:
                if (mode != 0 && (uint16)rec->id != 0xAAAA)
                    goto clone_rec;
                object = object_create_template(res, rec, &debris_type);
                debris = &object->debris;
                debris->active = 1;
                goto random_angles;
            case 13:
                rec->model &= 0xFFF;
                object = object_create_template(res, rec, &debris_type);
                debris = &object->debris;
                debris->active = 1;
                rec->model |= 0xD000;
                if ((uint32)((uint16)rec->id) != 0)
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
                    effect_emit_desc(res, idx, &composed);
                else
                {
                    object = object_allocate(&object_base_type);
                    memmove(&object->matrix, &composed, sizeof(object->matrix));
                    object->res = res;
                    object->tpl = idx;
                    object->handler = &delayed_handler;
                    object->counter = rec->id;
                    object_schedule(object, ((uint16)rec->id));
                }
                goto next_rec;
            default:
                goto next_rec;
        }
    clone_rec:
        object = object_create_hierarchy(res, idx, &object_base_type, 8);
        object->handler = &object_parent_anim_end_handler;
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
        debris->vel.x = (rec->pos.x * 256) >> 12;
        debris->vel.y = (rec->pos.y * 256) >> 12;
        debris->vel.z = (rec->pos.z * 256) >> 12;
        matrix_rotate_long(matrix, debris->vel.v, debris->vel.v);
        memmove(&object->matrix, &composed, sizeof(object->matrix));
        object_update_extent(object);
        debris->bounces = (sint32)object->extent < 10240 ? 3 : (sint32)object->extent < 30720 ? 2 : 1;
        object_register(object);
    next_rec:
        idx = rec->next;
    }
    return head;
}

static void effect_emit_desc(RESOURCE *res, uint32 idx, const MATRIX *matrix)
{
    static const uint16 particle_kind[11] = {0, 0, 12, 26, 16, 17, 23, 20, 22, 25, 32896};
    static const uint32 flash_color[8] = {0x08808080, 0x08008080, 0x085080B4, 0x08000080, 0x08800080, 0x08C8801E, 0x08008000, 0x80065888};
    static const VECTOR3 spread = {
        {1024, 1024, 2048}
    };
    static const uint8 sound_offset[4] = {24, 12, 8, 0};
    static const uint8 sound_sample[38] = {0, 1, 2, 3, 4, 5, 6, 7, 23, 24, 30, 0, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 0, 54, 55, 56, 57, 58, 0, 65, 59, 60, 61, 62, 63, 64, 0};
    uint32 code, grp, sample_idx, voice, child;
    const SOUND_BANK *bank;
    OBJECT *object;
    OBJECT_TEMPLATE *rec;
    FUNCTION_MARKER(0x8003F0B4, "SLUS_005.10");
    idx &= 0xFFFF;
    XASSERT(idx < res->template_count);
    rec = &res->templates[idx];
    code = rec->model;
    grp = code >> 12;
    if (grp == 8)
    {
        if ((code + 0x7C00 & 0xFFFF) < 11)
        {
            effect_spawn_at(matrix->t, particle_kind[(uint32)rec->model - 0x8400]);
        }
        else if (code == 0x8500 || code == 0x8501)
        {
            object_register(effect_create_grp(res_library[14], (code == 0x8500 ? 7 : 11), matrix, spread.v, 8));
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
            object->flags |= 16;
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
                object->flags |= 16;
            }
            else if (code == 0x8703)
                effect_ground_at(matrix->t, 48, 200);
            else if ((code + 0x7800 & 0xFFFF) < 8)
            {
                effect_flash_at(matrix->t, flash_color[(uint32)rec->model - 0x8800]);
            }
        }
    }
    else if (grp == 9)
    {
        voice = audio_find_voice();
        code = rec->model;
        grp = code >> 8 & 15;
        XASSERT(grp < 4);
        sample_idx = sound_offset[grp] + (code & 255);
        XASSERT(sample_idx < sizeof(sound_sample));
        bank = audio_playback.main_bank;
        audio_play_at_point(voice, bank, sound_sample[sample_idx], matrix->t);
    }
    else if (grp == 14)
    {
        rec->model = code & 0xFFF;
        object = object_create_hierarchy(res, idx, &effect_tumble_type, 0);
        rec->model |= 0xE000;
        object->kind = 1;
        object->handler = &tumble_handler;
        object->flags |= 0x10080;
        memmove(&object->matrix, matrix, sizeof(object->matrix));
        object->rot.y = 12;
        object_update_extent(object);
        object_register(object);
    }
    child = rec->child;
    if (child != 0xFFFF)
        effect_create_chain(res, child, matrix, 0);
}

static sint32 effect_delayed_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x8003F45C, "SLUS_005.10");
    if (mode == 2)
    {
        effect_emit_desc(base->res, base->tpl, &base->matrix);
        object_dispose(base);
    }
    return 0;
}

static OBJECT *effect_create_grp(RESOURCE *res, uint32 kind, const MATRIX *matrix, const sint32 *spread, sint32 count)
{
    OBJECT *parent;
    GROUP_PARTICLE *child;
    sint32 idx;
    VECTOR3 vel;
    FUNCTION_MARKER(0x80040C40, "SLUS_005.10");
    parent = object_allocate(&object_base_type);
    parent->flags |= 0xA0;
    parent->pos.x = matrix->t[0];
    parent->pos.y = matrix->t[1];
    parent->pos.z = matrix->t[2];
    parent->handler = &grp_handler;
    parent->extent = 65536;
    object_update_matrix(parent);
    SetRotMatrix((MATRIX *)matrix);
    for (idx = 0; idx < count; ++idx)
    {
        child = (GROUP_PARTICLE *)object_create_hierarchy(res, kind & 0xFFFF, &grp_particle_type, 0);
        vel.x = ((sint32)((random_next() << 1) * spread[0]) >> 15) - (uint32)spread[0];
        vel.y = ((sint32)((random_next() << 1) * spread[1]) >> 15) - (uint32)spread[1];
        vel.z = ((sint32)(random_next() * ((sint32)(uint32)spread[2] / 2)) >> 15) + (uint32)spread[2];
        matrix_rotate_loaded_long(vel.v, child->vel.v);
        child->spin.x = random_next() & 31;
        child->spin.y = random_next() & 31;
        child->spin.z = random_next() & 31;
        child->object.pos.x = 0;
        child->object.pos.y = 0;
        child->object.pos.z = 0;
        child->lifetime = ((random_next() * 15) >> 15) + 15;
        object_append_child(parent, &child->object);
    }
    return parent;
}

static sint32 effect_grp_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    GROUP_PARTICLE *child, *next;
    uint32 remaining;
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
            child->object.pos.x += child->vel.x;
            child->object.pos.y += child->vel.y;
            child->object.pos.z += child->vel.z;
            child->object.rot.x += child->spin.x;
            child->object.rot.y += child->spin.y;
            child->object.rot.z += child->spin.z;
            object_update_matrix(&child->object);
            child->vel.y += 90;
        }
        child = next;
    } while (child != NULL);
    return 0;
}

static sint32 effect_tumble_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x8003ED38, "SLUS_005.10");
    if (mode == 0)
    {
        const COLLISION_SHAPE *desc = object->shape.recs;
        VECTOR3 point, t;
        sint32 ground;
        if (desc != NULL && desc->kind == 1)
        {
            const COLLISION_BOUNDS *bounds = &((const COLLISION_BOX *)desc)->bounds;
            point.x = (bounds->lower.x + bounds->upper.x) / 2;
            point.y = bounds->lower.y;
            point.z = bounds->upper.z;
        }
        else
        {
            point.x = 0;
            point.z = 0;
            point.y = 0 - object->extent;
        }
        matrix_rotate_axes(&object->matrix, object->rot.x, 0, 0);
        object->rot.x += object->rot.y / 8;
        matrix_transform_long(&object->matrix, point.v, t.v);
        ground = terrain_height_at(t.u.x, t.u.z);
        if ((sint32)t.u.y < ground)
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
    return -1;
}

static sint32 effect_ground_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event);
static sint32 effect_flash_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event);
const OBJECT_HANDLER effect_ground_handler = {effect_ground_callback};
static const OBJECT_HANDLER flash_handler = {effect_flash_callback};

OBJECT *effect_spawn_at(const sint32 *pos, uint32 kind)
{
    OBJECT *effect, *child;
    VECTOR3 coords;
    uint32 i;
    FUNCTION_MARKER(0x8003FD24, "SLUS_005.10");
    effect = object_create_hierarchy(res_library[14], kind & 0xFFFF, &object_base_type, 8);
    effect->kind = 1;
    effect->flags = 52;
    for (i = 0; i < 3; ++i)
    {
        coords.v[i] = pos[i];
    }
    effect->pos = coords;
    child = effect->child;
    effect->handler = &object_anim_release_handler;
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
    uint32 y, z;
    FUNCTION_MARKER(0x8003FDCC, "SLUS_005.10");
    effect = object_create_hierarchy(res_library[14u], kind, &object_base_type, 8);
    effect->kind = 7;
    effect->flags = duration != 0 ? 0x104 : 0x124;
    bounds = &((const COLLISION_BOX *)effect->shape.recs)->bounds;
    effect->extent = bounds->upper.x;
    y = pos[1];
    z = pos[2];
    effect->pos.x = (uint32)(pos[0]);
    effect->pos.y = y;
    effect->pos.z = z;
    child = effect->child;
    effect->handler = &effect_ground_handler;
    effect->counter = duration / 12;
    child->handler = &object_forward_parent_handler;
    object_activate(effect);
    return effect;
}

static sint32 effect_ground_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *other;
    VECTOR3 pos, other_pos;
    SVECTOR3 n;
    VECTOR3 impulse;
    sint32 kind;
    FUNCTION_MARKER(0x8003EFC8, "SLUS_005.10");
    if (mode == 5)
    {
        object_remove_registered(base);
        return -1;
    }
    if (mode != 3)
        return 0;
    other = event->contact->object;
    if (other->kind != 2)
        return 0;
    pos.x = base->matrix.t[0];
    pos.y = base->matrix.t[1];
    pos.z = base->matrix.t[2];
    other_pos.x = other->matrix.t[0];
    other_pos.y = other->matrix.t[1];
    other_pos.z = other->matrix.t[2];
    vector_dir(&n, &pos, &other_pos);
    impulse.x = n.x * 24;
    impulse.y = n.y * 12;
    impulse.z = n.z * 24;
    object_apply_force(&((VEHICLE *)other)->rigid, impulse.v, base->matrix.t);
    kind = other->id;
    if (kind < 0)
        input_rumble_set_decay(~kind, 255, 2, 128);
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
    effect->matrix.t[2] = 128;
    effect->matrix.t[0] = color;
    effect->handler = &flash_handler;
    object_register(effect);
}

static sint32 effect_flash_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 ticks = event != NULL ? event->val.scalar : 0;
    uint32 distance, channel[3], progress, i;
    sint32 color;
    FUNCTION_MARKER(0x8003EE88, "SLUS_005.10");
    if (mode != 0 || ticks == 0)
        return 0;
    distance = base->matrix.t[2] - 128;
    if ((sint32)distance < 0)
        distance = 0 - distance;
    for (i = 3; i != 0; --i)
    {
        color = (scene_flash_color >> (8 * (i - 1)) & 255) + (sint32)((128 - distance) * ((uint32)base->matrix.t[0] >> (8 * (i - 1)) & 255)) / 128;
        channel[i - 1] = color < 255 ? (uint32)color : 255;
    }
    scene_flash_color = channel[2] << 16 | channel[1] << 8 | channel[0];
    progress = base->matrix.t[2];
    progress += ((uint32)base->matrix.t[0] >> 24) * ticks;
    base->matrix.t[2] = progress;
    if ((sint32)progress < 256)
        return 0;
    object_remove_registered(base);
    return -1;
}

typedef struct SPARK_PARTICLE
{
    OBJECT object;
    uint8 lifetime;
    VECTOR3 vel;
} SPARK_PARTICLE;

static const OBJECT_TYPE spark_particle_type = {sizeof(SPARK_PARTICLE), NULL};

static sint32 sparks_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *child, *next;
    SPARK_PARTICLE *particle;
    uint32 idx, lifetime;
    FUNCTION_MARKER(0x8004007C, "SLUS_005.10");
    if (mode == 1)
    {
        XASSERT(object->child == NULL);
        for (idx = 0; idx < 8; ++idx)
        {
            child = object_create_hierarchy(res_library[14], 21, &spark_particle_type, 8);
            particle = (SPARK_PARTICLE *)child;
            child->matrix.t[2] = 0;
            child->matrix.t[1] = 0;
            child->matrix.t[0] = 0;
            particle->vel.x = ((sint32)(random_next() << 11) >> 15) - 1024;
            particle->vel.y = -((sint32)(random_next() << 12) >> 15);
            particle->vel.z = ((sint32)(random_next() << 11) >> 15) - 1024;
            child->flags = 16;
            particle->lifetime = ((sint32)(random_next() << 3) >> 15) + 24;
            object_append_child(object, child);
        }
        return 0;
    }
    if (mode == 5)
    {
        object_remove_registered(object);
        return -1;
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
            child->matrix.t[0] += particle->vel.x;
            child->matrix.t[1] += particle->vel.y;
            child->matrix.t[2] += particle->vel.z;
            particle->vel.y += 56;
        }
        else
        {
            object_detach(child);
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
    FUNCTION_MARKER(0x80040234, "SLUS_005.10");
    object = object_create_hierarchy(res_library[14], 22, &object_base_type, 8);
    object->kind = 4;
    object->flags = 180;
    object->pos.x = pos[0];
    object->pos.y = pos[1];
    object->pos.z = pos[2];
    object->handler = &sparks_handler;
    object_activate(object);
    return object;
}

static sint32 burst_sparks_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *child, *next;
    SPARK_PARTICLE *particle;
    uint32 lifetime;
    uint32 i;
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
                child->pos.x += particle->vel.x;
                child->pos.y += particle->vel.y;
                child->pos.z += particle->vel.z;
                particle->vel.y += 56;
                object_update_matrix(child);
            }
            else
            {
                object_detach(child);
                object_destroy_tree(child);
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
            child = object_create_hierarchy(res_library[14], 21, &spark_particle_type, 8);
            particle = (SPARK_PARTICLE *)child;
            child->pos.x = 0;
            child->pos.y = 0;
            child->pos.z = 0;
            particle->vel.x = (random_next() >> 3) - 2048;
            particle->vel.y = 0 - (random_next() >> 2);
            particle->vel.z = (random_next() >> 3) - 2048;
            child->flags = 16;
            particle->lifetime = ((random_next() * 8) >> 15) + 24;
            object_append_child(object, child);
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

const OBJECT_HANDLER effect_burst_sparks_handler = {burst_sparks_callback};

const OBJECT_TYPE effect_particle_type = {sizeof(EFFECT_PARTICLE), NULL};
const OBJECT_TYPE particle_emitter_type = {sizeof(PARTICLE_EMITTER), NULL};

static void effect_particle_step(EFFECT_PARTICLE *object)
{
    object->object.matrix.t[0] += object->vel.x;
    object->object.matrix.t[1] += object->vel.y;
    object->object.matrix.t[2] += object->vel.z;
}

static sint32 effect_particle_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    EFFECT_PARTICLE *object = (EFFECT_PARTICLE *)base;
    FUNCTION_MARKER(0x800404C4, "SLUS_005.10");
    if (mode == 0)
        effect_particle_step(object);
    else if (mode == 5)
    {
        object_remove_registered(base);
        return -1;
    }
    return 0;
}

const OBJECT_HANDLER effect_particle_handler = {effect_particle_callback};

static sint32 particle_emitter_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    PARTICLE_EMITTER *object = (PARTICLE_EMITTER *)base;
    OBJECT *parent;
    EFFECT_PARTICLE *child;
    uint32 random;
    uint32 trig_phase;
    sint32 vel;
    const MATRIX *matrix;
    MATRIX *dst;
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
        dst = &base->matrix;
        TransposeMatrix(((MATRIX *)matrix), dst);
    }
    --object->timer;
    if (object->timer == 0xFFFF)
    {
        random = random_next();
        child = (EFFECT_PARTICLE *)object_create_hierarchy(object->res, object->tpl, &effect_particle_type, 8);
        child->object.flags |= 0x410;
        trig_phase = random & 0xFFF;
        child->vel.x = (sint32)((uint32)object->speed * ((sint16)rsin(trig_phase))) / 4096;
        child->vel.z = (sint32)((uint32)object->speed * ((sint16)rcos(trig_phase))) / 4096;
        vel = object->vertical;
        child->object.matrix.t[2] = 0;
        child->object.matrix.t[1] = 0;
        child->object.matrix.t[0] = 0;
        child->object.handler = &object_anim_destroy_handler;
        child->vel.y = (uint32)vel + ((sint32)(random_next() * vel) >> 15);
        object_append_child(base, &child->object);
        object->timer = object->period;
    }
    child = (EFFECT_PARTICLE *)base->child;
    if (child == 0)
    {
        object_remove_registered(base);
        return -1;
    }
    do
    {
        effect_particle_step(child);
        child = (EFFECT_PARTICLE *)child->object.next;
    } while (child != 0);
    return 0;
}

static sint32 particle_damage_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    PARTICLE_EMITTER *object = (PARTICLE_EMITTER *)base;
    OBJECT *owner;
    uint32 trig_phase;
    const MATRIX *matrix;
    EFFECT_PARTICLE *child;
    uint16 next;
    FUNCTION_MARKER(0x8002C210, "SLUS_005.10");
    if (mode == 0)
    {
        next = object->timer - 1;
        object->timer = next;
        if (next != 0xFFFF)
            return 0;
        child = (EFFECT_PARTICLE *)object_create_hierarchy(object->res, object->tpl, &effect_particle_type, 8);
        trig_phase = random_next() & 0xFFF;
        child->object.flags |= 0x4B4;
        child->vel.x = (sint32)((uint32)object->speed * ((sint16)rsin(trig_phase))) / 4096;
        child->vel.z = (sint32)((uint32)object->speed * ((sint16)rcos(trig_phase))) / 4096;
        child->vel.y = (uint32)object->vertical + ((sint32)(random_next() * object->vertical) >> 15);
        matrix = object_world_matrix(base);
        child->object.matrix.t[0] = matrix->t[0];
        child->object.matrix.t[1] = matrix->t[1];
        child->object.matrix.t[2] = matrix->t[2];
        child->object.handler = &effect_particle_handler;
        object_register(&child->object);
        object->timer = object->period;
        owner = object_hierarchy_root(base);
        vehicle_apply_damage((VEHICLE *)owner, -object->object.counter, base->matrix.t, 1);
        return 0;
    }
    if (mode == 2)
    {
        owner = object_hierarchy_root(base);
        owner->flags &= 0xFBFFFFFF;
        object_free_active_tree(object_detach(base));
        return -1;
    }
    return 0;
}

const OBJECT_HANDLER particle_emitter_handler = {particle_emitter_callback};
const OBJECT_HANDLER particle_damage_handler = {particle_damage_callback};
const VECTOR3 effect_origin = {
    {0, 0, 0}
};

PARTICLE_EMITTER *particle_emitter_create(RESOURCE *res, uint32 kind, const sint32 *pos)
{
    PARTICLE_EMITTER *object;
    FUNCTION_MARKER(0x80040A80, "SLUS_005.10");
    object = (PARTICLE_EMITTER *)object_allocate(&particle_emitter_type);
    object->object.flags |= 0xA4;
    object->object.pos.x = pos[0];
    object->object.pos.y = pos[1];
    object->object.pos.z = pos[2];
    object->object.handler = &particle_emitter_handler;
    object->object.extent = 65536;
    object_update_matrix(&object->object);
    object->period = 4;
    object->speed = 512;
    object->res = res;
    object->tpl = kind;
    object->vertical = -1536;
    return object;
}

typedef struct SPIRAL_EMITTER
{
    OBJECT object;
    uint16 timer, period;
    uint32 radial_step;
    sint32 vertical;
    uint16 phase_step, pitch_step, tpl;
    RESOURCE *res;
} SPIRAL_EMITTER;

typedef struct SPIRAL_PARTICLE
{
    OBJECT object;
    uint16 phase_step, pitch_step, orbit_phase;
    sint32 vertical_vel;
    uint32 radius, radial_step;
} SPIRAL_PARTICLE;

static const OBJECT_TYPE spiral_emitter_type = {sizeof(SPIRAL_EMITTER), NULL};
static const OBJECT_TYPE spiral_particle_type = {sizeof(SPIRAL_PARTICLE), NULL};

static sint32 spiral_emitter_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    SPIRAL_EMITTER *object = (SPIRAL_EMITTER *)base;
    uint32 update_matrix = event != NULL ? event->val.scalar : 0;
    OBJECT *parent;
    SPIRAL_PARTICLE *child;
    const MATRIX *matrix;
    uint32 phase;
    MATRIX *dst;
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
        dst = &base->matrix;
        TransposeMatrix(((MATRIX *)matrix), dst);
    }
    --object->timer;
    if (object->timer == 0xFFFF)
    {
        child = (SPIRAL_PARTICLE *)object_create_hierarchy(object->res, object->tpl, &spiral_particle_type, 8);
        child->object.flags |= 0x410;
        child->phase_step = object->phase_step;
        child->pitch_step = object->pitch_step;
        child->radial_step = object->radial_step;
        child->vertical_vel = (uint32)object->vertical + ((sint32)(random_next() * object->vertical) >> 15);
        child->object.pos.x = 0;
        child->object.pos.y = 0;
        child->object.pos.z = 0;
        child->object.handler = &object_anim_destroy_handler;
        if ((object->object.flags & 0x10000) != 0)
        {
            child->orbit_phase = random_next();
        }
        object_append_child(base, &child->object);
        object->timer = object->period;
    }
    child = (SPIRAL_PARTICLE *)base->child;
    if (child == 0)
    {
        if (object->object.back != 0)
            object_free_active_tree(object_detach(base));
        else
            object_remove_registered(base);
        return -1;
    }
    do
    {
        phase = child->orbit_phase;
        phase += child->phase_step;
        child->orbit_phase = phase;
        child->object.pos.y += child->vertical_vel;
        child->object.rot.z += child->pitch_step;
        child->object.pos.x = (sint32)(child->radius * ((sint16)rsin(phase & 0xFFF))) / 4096;
        child->object.pos.z = (sint32)(child->radius * ((sint16)rcos(child->orbit_phase & 0xFFF))) / 4096;
        child->radius += child->radial_step;
        if (update_matrix != 0)
            object_update_matrix(&child->object);
        child = (SPIRAL_PARTICLE *)child->object.next;
    } while (child != 0);
    return 0;
}

static const OBJECT_HANDLER spiral_handler = {spiral_emitter_callback};

OBJECT *spiral_emitter_create(RESOURCE *res, uint32 kind, const sint32 *pos)
{
    SPIRAL_EMITTER *object;
    FUNCTION_MARKER(0x800407B4, "SLUS_005.10");
    object = (SPIRAL_EMITTER *)object_allocate(&spiral_emitter_type);
    object->object.flags |= 0xA4;
    object->object.pos.x = pos[0];
    object->object.pos.y = pos[1];
    object->object.pos.z = pos[2];
    object->object.handler = &spiral_handler;
    object->object.extent = 65536;
    object_update_matrix(&object->object);
    object->period = 7;
    object->res = res;
    object->tpl = kind;
    object->radial_step = 256;
    object->vertical = -512;
    object->phase_step = 64;
    object->pitch_step = 32;
    return &object->object;
}

typedef struct SPLASH_EMITTER
{
    OBJECT object;
    uint16 timer, interval, child_template;
    RESOURCE *res;
} SPLASH_EMITTER;

static const OBJECT_TYPE splash_emitter_type = {sizeof(SPLASH_EMITTER), NULL};
static sint32 splash_emitter_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event);
static const OBJECT_HANDLER splash_emitter_handler = {splash_emitter_callback};

static OBJECT *splash_binding_create(RESOURCE *res, uint32 idx)
{
    level_objects.controller->res = res;
    return object_allocate(&object_base_type);
}

static sint32 splash_emitter_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    SPLASH_EMITTER *state = (SPLASH_EMITTER *)object;
    FUNCTION_MARKER(0x00001A90, "CASNOCTY.DLL");
    FUNCTION_MARKER(0x00000A18, "HOOVRDAM.DLL");
    if (mode == 2)
    {
        state->timer = 65535;
    }
    else if (mode == 5)
    {
        object->anim = (RESOURCE_DATA){0};
    }
    else if (mode == 0)
    {
        uint16 timer = state->timer - 1;
        state->timer = timer;
        if (timer == 65535)
        {
            RESOURCE *asset = state->res;
            uint32 kind = state->child_template;
            OBJECT *child = object_create_hierarchy(asset, kind, &object_base_type, 8);
            child->matrix.t[1] = 0;
            child->matrix.t[0] = ((sint32)((random_next() << 1) * object->extent) >> 15) - object->extent;
            child->handler = &object_anim_release_handler;
            child->matrix.t[2] = ((sint32)((random_next() << 1) * object->extent) >> 15) - object->extent;
            object_append_child(object, child);
            state->timer = state->interval;
        }
        if (object->child == 0)
        {
            object_remove_registered(object);
            return -1;
        }
    }
    return 0;
}

OBJECT *effect_splash_create(uint32 image, const sint32 *point, RESOURCE *asset, uint16 kind, uint16 child_kind, uint16 interval, uint32 lifetime)
{
    OBJECT *child;
    SPLASH_EMITTER *state;
    uint32 voice;
    const SOUND_BANK *table;
    if (image == 0)
    {
        FUNCTION_MARKER(0x00001BB8, "CASNOCTY.DLL");
    }
    else if (image == 1)
    {
        FUNCTION_MARKER(0x00000B40, "HOOVRDAM.DLL");
    }
    else
    {
        XASSERT(0);
    }
    child = object_create_hierarchy(asset, kind, &splash_emitter_type, 8);
    state = (SPLASH_EMITTER *)child;
    matrix_set_identity(&child->matrix);
    child->matrix.t[0] = point[0];
    child->matrix.t[1] = point[1];
    child->matrix.t[2] = point[2];
    child->handler = &splash_emitter_handler;
    child->extent = 0x8000;
    state->res = asset;
    state->child_template = child_kind;
    child->flags |= 0xA4;
    state->interval = interval;
    object_register(child);
    object_schedule(child, lifetime);
    voice = audio_find_voice();
    table = asset->sound_bank;
    audio_start_voice_at_point(voice, table, image == 0 ? 1 : 0, point);
    return child;
}

static sint32 splash_binding_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x00001CA8, "CASNOCTY.DLL");
    FUNCTION_MARKER(0x0000036C, "HOOVRDAM.DLL");
    if (mode == 1)
    {
        object_dispose(object);
        return -1;
    }
    return 0;
}

const OBJECT_FACTORY hoovrdam_splash_s_r_factory = {&object_base_type, splash_binding_create};
const OBJECT_HANDLER hoovrdam_splash_s_r_handler = {splash_binding_callback};
const OBJECT_FACTORY casnocty_splash_s_r_factory = {&object_base_type, splash_binding_create};
const OBJECT_HANDLER casnocty_splash_s_r_handler = {splash_binding_callback};
