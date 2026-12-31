#include <stdlib.h>
#include "game.h"
#include "object.h"
#include <stdio.h>
#include <string.h>
#include "text.h"
#include "psx.h"
#include "psx_gpu.h"
#include "dll/skiresrt.h"
#include "asset_stream.h"
#include "dll/shell.h"
#include "movie.h"
#include "video.h"
#include "xport.h"
#include "online_world.h"
#include "online_game.h"

OBJECT *object_create_factory(const OBJECT_FACTORY *factory, RESOURCE *res, uint32 idx, uint32 flags)
{
    OBJECT *object;
    const OBJECT_TYPE *type;
    FUNCTION_MARKER(0x80021B80, "SLUS_005.10");
    if (factory != NULL && factory->create != NULL)
    {
        object = factory->create(res, idx & 0xFFFF);
        if (object != NULL)
        {
            object->factory = factory;
            return object;
        }
    }
    type = factory != NULL ? factory->type : &object_base_type;
    XASSERT(type != NULL);

    if (res != NULL)
        object = object_create_hierarchy(res, idx & 0xFFFF, type, flags);
    else
        object = object_allocate(type);
    if (object != NULL)
        object->factory = factory;
    return object;
}

void object_ref_clear(OBJECT_REF *reference)
{
    OBJECT_REF *next;
    if (reference->target_back != NULL)
    {
        XASSERT(*reference->target_back == reference);
        next = reference->target_next;
        *reference->target_back = next;
        if (next != NULL)
            next->target_back = reference->target_back;
    }
    if (reference->owner_back != NULL)
    {
        XASSERT(*reference->owner_back == reference);
        next = reference->owner_next;
        *reference->owner_back = next;
        if (next != NULL)
            next->owner_back = reference->owner_back;
    }
    *reference = (OBJECT_REF){0};
}

void object_ref_set(OBJECT_REF *reference, OBJECT *owner, OBJECT *target)
{
    object_ref_clear(reference);
    if (target == NULL)
        return;
    reference->object = target;
    reference->owner = owner;
    reference->target_next = target->references;
    reference->target_back = &target->references;
    if (reference->target_next != NULL)
        reference->target_next->target_back = &reference->target_next;
    target->references = reference;
    if (owner != NULL)
    {
        reference->owner_next = owner->owned_references;
        reference->owner_back = &owner->owned_references;
        if (reference->owner_next != NULL)
            reference->owner_next->owner_back = &reference->owner_next;
        owner->owned_references = reference;
    }
}

static MATRIX composed_world_matrix;
const OBJECT_TYPE object_base_type = {sizeof(OBJECT), NULL};

MATRIX *object_update_matrix(OBJECT *node)
{
    SVECTOR rot;
    FUNCTION_MARKER(0x8001D708, "SLUS_005.10");
    node->matrix.t[0] = node->pos.x;
    node->matrix.t[1] = node->pos.y;
    node->matrix.t[2] = node->pos.z;
    rot.vx = node->rot.x;
    rot.vy = node->rot.y;
    rot.vz = node->rot.z;
    rot.pad = 0;
    RotMatrixYXZ(&rot, &node->matrix);
    return &node->matrix;
}

uint32 object_update_extent(OBJECT *node)
{
    MODEL *model;
    OBJECT *child;
    VECTOR3 pos;
    uint32 maximum, result, len;
    FUNCTION_MARKER(0x8001DC1C, "SLUS_005.10");
    model = node->model;
    maximum = 0;
    if (model != NULL)
    {
        maximum = (uint32)model->radius << (16 - (uint32)model->scale & 31);
    }
    child = node->child;
    while (child != NULL)
    {
        result = object_update_extent(child);
        pos.x = child->matrix.t[0];
        pos.y = child->matrix.t[1];
        pos.z = child->matrix.t[2];
        len = vector_len(&pos);
        result += len;
        if ((sint32)result < (sint32)maximum)
            result = maximum;
        child = child->next;
        maximum = result;
        if (child == NULL)
            break;
    }
    node->extent = maximum;
    return maximum;
}

const MATRIX *object_world_matrix(const OBJECT *object)
{
    const MATRIX *matrix;
    OBJECT *parent;
    FUNCTION_MARKER(0x8001D624u, "SLUS_005.10");
    matrix = &object->matrix;
    while ((parent = object_parent(object)) != NULL)
    {
        CompMatrixLV(&parent->matrix, (MATRIX *)matrix, &composed_world_matrix);
        object = parent;
        matrix = &composed_world_matrix;
    }
    return matrix;
}

OBJECT *object_create_hierarchy(RESOURCE *res, uint32 idx, const OBJECT_TYPE *type, uint32 flags)
{
    sint32 signed_kind;
    uint32 kind;
    uint32 val;
    OBJECT *node, *child;
    const OBJECT_TEMPLATE *desc;
    FUNCTION_MARKER(0x8001AC44u, "SLUS_005.10");
    idx &= 65535u;
    XASSERT(idx < res->template_count);
    desc = &res->templates[idx];
    signed_kind = (((sint16)desc->model));
    kind = desc->model;
    if (signed_kind < 0)
    {
        if (kind != 65535u || (flags & 4u) != 0u)
        {
            if ((flags & 1u) == 0u)
                return NULL;
            val = desc->next;
            if (val == 65535u)
                return NULL;
            return object_create_hierarchy(res, val, &object_base_type, flags);
        }
    }
    node = object_create_template(res, desc, type);
    node->tpl = idx;
    node->id = desc->id;
    if ((flags & 8u) != 0u)
        node->anim = res_anim_stream(res, idx);
    else
    {
        node->anim.data = NULL;
        node->anim.bytes = 0u;
    }
    node->anim_tick = game_clock.anim_tick;
    if ((flags & 1u) != 0u)
    {
        val = desc->next;
        if (val != 65535u)
        {
            val = desc->next;
            child = object_create_hierarchy(res, val, &object_base_type, flags);
            node->next = child;
            if (child != NULL)
                child->back = node;
        }
        else
            node->next = NULL;
    }
    else
        node->next = NULL;
    if ((flags & 2u) == 0u)
    {
        val = desc->child;
        if (val != 65535u)
        {
            val = desc->child;
            child = object_create_hierarchy(res, val, &object_base_type, flags | 1u);
            node->child = child;
            if (child != NULL)
                child->back = node;
        }
        else
            node->child = NULL;
    }
    else
        node->child = NULL;
    node->back = NULL;
    return node;
}

OBJECT *object_create_template(RESOURCE *res, const OBJECT_TEMPLATE *desc, const OBJECT_TYPE *type)
{
    OBJECT *node;
    sint32 signed_kind;
    uint32 kind;
    uint32 halfword;
    FUNCTION_MARKER(0x8001AAA8u, "SLUS_005.10");
    node = object_allocate(type);
    signed_kind = (((sint16)desc->model));
    kind = desc->model;
    node->flags = signed_kind < 0 ? 0u : ((kind & 2048u) != 0u ? 16u : 0u);
    node->rot = desc->rot;
    node->pos = desc->pos;
    node->res = res;
    signed_kind = (((sint16)desc->model));
    kind = desc->model;
    if (signed_kind >= 0)
        node->model = model_create(res, kind & 2047u);
    halfword = (desc->col_shape);
    if ((sint32)halfword >= 0)
    {
        XASSERT(halfword < res->col_shape_count);
        node->shape = res->col_shapes[halfword];
    }
    object_update_matrix(node);
    return node;
}

uint32 object_append_child(OBJECT *parent, OBJECT *child)
{
    OBJECT *node, *next;
    FUNCTION_MARKER(0x8001D4F0, "SLUS_005.10");
    hd_transform_reset(&child->hd_transform);
    node = parent->child;
    if (node == NULL)
    {
        parent->child = child;
        child->back = parent;
        return 0;
    }
    next = node->next;
    while (next != NULL)
    {
        node = node->next;
        next = node->next;
    }
    node->next = child;
    child->back = node;
    return 0;
}

uint32 object_attach_template(OBJECT *parent, const OBJECT_TEMPLATE *desc, OBJECT *node)
{
    FUNCTION_MARKER(0x8001B2FC, "SLUS_005.10");
    node->rot = desc->rot;
    node->pos = desc->pos;
    object_update_matrix(node);
    return object_append_child(parent, node);
}

OBJECT *object_allocate(const OBJECT_TYPE *type)
{
    OBJECT *object;
    FUNCTION_MARKER(0x8001D470u, "SLUS_005.10");
    XASSERT(type != NULL && type->size >= sizeof(*object));

    object = calloc(1, type->size);
    XASSERT(object != NULL);
    object->type = type;
#if USE_NET
    online_world_track(object);
#endif
    return object;
}

static uint32 object_borrow_depth;
static OBJECT *object_release_first, *object_release_last;

#if USE_NET
static uint32 object_callback_depth;

sint32 object_checkpoint_ready(void)
{
    return object_borrow_depth == 0 && object_callback_depth == 0 && object_release_first == NULL && object_release_last == NULL;
}
#endif

void object_borrow_begin(void)
{
    XASSERT(object_borrow_depth != 0xFFFFFFFFu);
    ++object_borrow_depth;
}

void object_borrow_end(void)
{
    OBJECT *object;
    XASSERT(object_borrow_depth != 0u);
    if (--object_borrow_depth != 0)
        return;
    while ((object = object_release_first) != NULL)
    {
        object_release_first = object->release_next;
        if (object_release_first == NULL)
            object_release_last = NULL;
        while (object->references != NULL)
        {
            object_ref_clear(object->references);
        }
        while (object->owned_references != NULL)
        {
            object_ref_clear(object->owned_references);
        }
        free(object);
    }
}

static void object_release_storage(OBJECT *object)
{
    XASSERT(object->release_queued == 0u);
    if (object_borrow_depth == 0)
    {
        free(object);
        return;
    }
    object->release_queued = 1;
    object->release_next = NULL;
    if (object_release_last != NULL)
        object_release_last->release_next = object;
    else
        object_release_first = object;
    object_release_last = object;
}

static void object_release_payload(OBJECT *object)
{
    const OBJECT_TYPE *type = object->type;
    XASSERT(object->release_queued == 0u);
    XASSERT(type != NULL && type->size >= sizeof(*object));

#if USE_NET
    online_world_release(object);
#endif

    while (object->references != NULL)
    {
        object_ref_clear(object->references);
    }
    if (object_borrow_depth == 0)
        while (object->owned_references != NULL)
        {
            object_ref_clear(object->owned_references);
        }
    if (type->release != NULL)
        type->release(object);
}

void object_dispose(OBJECT *object)
{
    object_release_payload(object);
    object_release_storage(object);
}

void object_destroy(OBJECT *object)
{
    MODEL *model;
    FUNCTION_MARKER(0x8001D490, "SLUS_005.10");
    model = object->lod_model;
    if (model != NULL)
        model_destroy(model);
    if ((object->flags & 8) != 0)
        ground_model_destroy(object->slot.ground);
    object_destroy_tree(object);
}

void object_destroy_tree(OBJECT *node)
{
    OBJECT *saved;
    FUNCTION_MARKER(0x8001AF48, "SLUS_005.10");
    while (node != NULL)
    {
        object_release_payload(node);
        model_destroy(node->model);
        saved = node;
        object_destroy_tree(node->child);
        node = node->next;
        object_release_storage(saved);
    }
}

void object_free_active_tree(OBJECT *object)
{
    OBJECT *cur;
    FUNCTION_MARKER(0x800204DC, "SLUS_005.10");
    while (object != NULL)
    {
        cur = object;
        object_deactivate(object);
        object_release_payload(object);
        model_destroy(object->model);
        object_free_active_tree(object->child);
        object = object->next;
        object_release_storage(cur);
    }
}

void object_free_active(OBJECT *object)
{
    MODEL *model;
    FUNCTION_MARKER(0x80020540, "SLUS_005.10");
    model = object->lod_model;
    if (model != NULL)
        model_destroy(model);
    if ((object->flags & 8) != 0)
        ground_model_destroy(object->slot.ground);
    object_free_active_tree(object);
}

void object_free_node(OBJECT_NODE *node)
{
    OBJECT *object;
    FUNCTION_MARKER(0x800205A0, "SLUS_005.10");
    if (node == NULL)
        return;
    object = node->object;
    object_node_recycle(node);
    object_free_active(object);
}

uint32 object_remove_registered(OBJECT *object)
{
    OBJECT_NODE *node;
    FUNCTION_MARKER(0x800205F8, "SLUS_005.10");
    node = object_find_registered_node(object);
    if (node == 0)
        return 0;
    object_free_node(node);
    return OBJECT_REMOVE_CONSUMED;
}

OBJECT *object_detach(OBJECT *object)
{
    OBJECT *parent, *sibling;
    FUNCTION_MARKER(0x8001D564, "SLUS_005.10");
    parent = object->back;
    XASSERT(parent != NULL);

    sibling = object->next;
    if (parent->child == object)
        parent->child = sibling;
    else
        parent->next = sibling;
    if (sibling != NULL)
        sibling->back = parent;
    object->next = NULL;
    object->back = NULL;
    hd_transform_reset(&object->hd_transform);
    return object;
}

OBJECT *object_parent(const OBJECT *object)
{
    FUNCTION_MARKER(0x8001D5A0, "SLUS_005.10");
    OBJECT *parent = object->back;
    while (parent != NULL && parent->child != object)
    {
        object = object->back;
        parent = object->back;
    }
    return parent;
}

OBJECT_NODE *object_register(OBJECT *object)
{
    FUNCTION_MARKER(0x800202F4, "SLUS_005.10");
    hd_transform_reset(&object->hd_transform);
    if ((object->flags & 4) != 0)
        object_list_add(&object_animated, object);
    if ((object->flags & 0x80) != 0)
        object_list_add(&object_updating, object);
    return object_list_add(&object_active, object);
}

OBJECT_NODE *object_activate(OBJECT *object)
{
    const OBJECT_HANDLER *callback;
    FUNCTION_MARKER(0x8002036C, "SLUS_005.10");
    object_update_matrix(object);
    object_update_extent(object);
    callback = object->handler;
    if ((sint32)object_event(callback, object, 1, NULL) < 0)
        return NULL;
    if ((object->flags & 8) != 0 && object->slot.ground == NULL)
        object_attach_standard_effect(object);
    return object_register(object);
}

OBJECT *object_deactivate(OBJECT *object)
{
    const OBJECT_HANDLER *callback = object->handler;
    FUNCTION_MARKER(0x800203FC, "SLUS_005.10");
    object_event(callback, object, 4, NULL);
    if ((object->flags & 0x80) != 0)
        object_list_remove(&object_updating, object);
    if ((object->flags & 4) != 0)
        object_list_remove(&object_animated, object);
    if ((object->flags & 1) != 0)
        object_list_remove(&object_scheduled, object);
    return object;
}

OBJECT_NODE *object_enable_updates(OBJECT *object)
{
    FUNCTION_MARKER(0x80020744, "SLUS_005.10");
    object->flags |= 0x80;
    return object_list_add(&object_updating, object);
}

OBJECT_NODE *object_enable_anim(OBJECT *object)
{
    FUNCTION_MARKER(0x800207C4, "SLUS_005.10");
    object->flags |= 4;
    return object_list_add(&object_animated, object);
}

uint32 object_disable_anim(OBJECT *object)
{
    FUNCTION_MARKER(0x800207F8, "SLUS_005.10");
    if ((object->flags & 4) == 0)
        return 0;
    object->flags &= ~4;
    return object_list_remove(&object_animated, object);
}

uint32 object_cancel_schedule(OBJECT *object)
{
    FUNCTION_MARKER(0x80020844, "SLUS_005.10");
    if ((object->flags & 1) == 0)
        return 0;
    object->flags &= ~1;
    return object_list_remove(&object_scheduled, object);
}

static sint32 object_release_on_anim_end(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x8003E80C, "SLUS_005.10");
    if (mode != 5)
        return 0;
    if (object->back != NULL)
        object_free_active_tree(object_detach(object));
    else
        object_remove_registered(object);
    return -1;
}

static sint32 object_destroy_on_anim_end(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x8004042C, "SLUS_005.10");
    if (mode != 5)
        return 0;
    object_detach(object);
    object_destroy_tree(object);
    return -1;
}

static sint32 object_stop_parent_anim_on_end(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x8003E868, "SLUS_005.10");
    if (mode != 5)
        return 0;
    object_disable_anim(object->back);
    return -1;
}

OBJECT *object_retarget_hierarchy(OBJECT *object, RESOURCE *res, uint32 idx, uint32 flags)
{
    const OBJECT_TEMPLATE *part;
    OBJECT *child;
    sint32 shape_idx;
    FUNCTION_MARKER(0x8001ADD0, "SLUS_005.10");
    idx &= 0xFFFF;
    XASSERT(idx < res->template_count);
    part = &res->templates[idx];
    if ((sint16)part->model >= 0)
        object->model = model_create(res, part->model & 0x7FF);
    else
        object->model = NULL;
    shape_idx = part->col_shape;
    object->shape = (COLLISION_VIEW){0};
    if (shape_idx >= 0)
    {
        XASSERT((uint32)shape_idx < res->col_shape_count);
        object->shape = res->col_shapes[shape_idx];
    }
    object->res = res;
    object->tpl = idx;
    if ((flags & 8) != 0)
        object->anim = res_anim_stream(res, idx);
    else
        object->anim = (RESOURCE_DATA){0};
    object->anim_tick = game_clock.anim_tick;
    if ((flags & 1) != 0 && part->next != 0xFFFF)
    {
        child = object_create_hierarchy(res, part->next, &object_base_type, flags);
        object->next = child;
        if (child != NULL)
            child->back = object;
    }
    else
        object->next = NULL;
    if ((flags & 2) == 0 && part->child != 0xFFFF)
    {
        child = object_create_hierarchy(res, part->child, &object_base_type, flags | 1);
        object->child = child;
        if (child != NULL)
            child->back = object;
    }
    else
        object->child = NULL;
    object->back = NULL;
    return object;
}

uint32 object_replace_geometry(OBJECT *object, RESOURCE *res, uint32 idx, OBJECT *effects)
{
    uint32 flags;
    uint32 stamped = 0;
    uint32 stamp;
    const OBJECT_TEMPLATE *desc;
    OBJECT *effect;
    sint32 shape_idx;
    FUNCTION_MARKER(0x8003F89C, "SLUS_005.10");
    idx &= 0xFFFF;
    XASSERT(idx < res->template_count);
    flags = object->flags;
    desc = &res->templates[idx];
    if ((flags & 4) != 0)
        object_disable_anim(object);
    model_destroy(object->model);
    object_free_active_tree(object->child);
    if (object->lod_model != NULL)
    {
        model_destroy(object->lod_model);
        object->lod_model = NULL;
        object->lod_distance = 0;
    }
    matrix_transform_long(&object->matrix, desc->pos.v, object->pos.v);
    object->matrix.t[0] = object->pos.x;
    object->matrix.t[1] = object->pos.y;
    object->matrix.t[2] = object->pos.z;
    if (desc->model <= 0xFFFD)
        object->model = model_create(res, desc->model & 0xFF);
    else
        object->model = NULL;
    object->anim = (RESOURCE_DATA){0};
    object->tpl = idx;
    object->child = effects;
    if (effects != NULL)
        effects->back = object;
    shape_idx = desc->col_shape;
    object->shape = (COLLISION_VIEW){0};
    if (shape_idx >= 0)
    {
        XASSERT((uint32)shape_idx < res->col_shape_count);
        object->shape = res->col_shapes[shape_idx];
    }
    if (object_update_col_flags(object) == 0)
        object->flags |= 0x20;
    effect = effects;
    if (effect != NULL)
    {
        stamp = game_clock.anim_tick;
        do
        {
            if (effect->anim.data != NULL)
            {
                effect->anim_tick = stamp;
                stamped = 1;
            }
            effect = effect->next;
        } while (effect != NULL);
    }
    if (stamped != 0)
        object_enable_anim(object);
    object->flags &= 0xFFFF7FFF;
    return object_update_extent(object);
}

void object_create_ground_model(OBJECT *object, MODEL *model)
{
    uint32 opcode, i, first_prim = 1;
    const COLLISION_SHAPE *rec;
    const COLLISION_BOUNDS *box;
    COLLISION_BOUNDS bounds = {{0}, {0}};
    sint32 b;
    sint32 c;
    sint32 d;
    sint32 val, bound;
    FUNCTION_MARKER(0x8003E598, "SLUS_005.10");
    rec = object->shape.recs;
    if (rec == NULL)
    {
        return;
    }
    opcode = rec->kind;
    while (opcode != 0)
    {
        opcode = rec->kind;
        if (opcode == 1)
        {
            box = &((const COLLISION_BOX *)rec)->bounds;
            if (first_prim != 0)
            {
                b = box->lower.y;
                c = box->lower.z;
                d = box->upper.x;
                bounds.lower.x = box->lower.x;
                bounds.lower.y = b;
                bounds.lower.z = c;
                bounds.upper.x = d;
                b = box->upper.z;
                bounds.upper.y = box->upper.y;
                bounds.upper.z = b;
                first_prim = 0;
            }
            else
            {
                for (i = 0; i < 6; ++i)
                {
                    sint32 *extent = i < 3 ? &bounds.lower.v[i] : &bounds.upper.v[i - 3];
                    val = i < 3 ? box->lower.v[i] : box->upper.v[i - 3];
                    bound = *extent;
                    if (i < 3 ? val < bound : bound < val)
                        *extent = val;
                }
            }
            rec = (const COLLISION_SHAPE *)((const COLLISION_BOX *)rec + 1);
            opcode = rec->kind;
        }
        else if (opcode == 2)
        {
            rec = (const COLLISION_SHAPE *)((const COLLISION_PLANE *)(rec + 1) + rec->count);
            opcode = rec->kind;
        }
    }
    object->slot.ground = ground_model_create(model, bounds.upper.x, bounds.upper.z);
}

void object_create_unit_ground_model(OBJECT *object, MODEL *model)
{
    FUNCTION_MARKER(0x8003E564, "SLUS_005.10");
    object->slot.ground = ground_model_create(model, 65536, 65536);
}

void object_attach_standard_effect(OBJECT *object)
{
    FUNCTION_MARKER(0x8003E730, "SLUS_005.10");
    object_create_ground_model(object, model_create_from_table(res_library[13], 13));
}

void object_attach_vehicle_effect(OBJECT *object)
{
    MODEL *model;
    FUNCTION_MARKER(0x8003E76C, "SLUS_005.10");
    model = model_create_from_table(res_library[13], 14);
    model->flags |= 8;
    object_create_ground_model(object, model);
}

MATRIX *object_compose_template_matrix(MATRIX *dst, const OBJECT *object, const OBJECT_TEMPLATE *desc, uint32 *template_word)
{
    const MATRIX *parent;
    FUNCTION_MARKER(0x8001D68C, "SLUS_005.10");
    parent = object_world_matrix(object);
    object_template_matrix(dst, desc);
    if (template_word != NULL)
        *template_word = (uint32)(uint16)dst->m[1][2] << 16;
    return CompMatrixLV((MATRIX *)parent, dst, dst);
}

uint32 object_look_at(OBJECT *object, uint32 x, uint32 y, uint32 z)
{
    sint32 dx, dy, dz, horizontal, angle;
    uint32 leading0, leading1, shift;
    FUNCTION_MARKER(0x8003D988, "SLUS_005.10");
    dx = x - object->pos.x;
    dy = y - object->pos.y;
    dz = z - object->pos.z;
    object->rot.y = ratan2(dx, dz);
    xport_gte_write_data(30, dx);
    leading0 = xport_gte_read_data(31);
    xport_gte_write_data(30, dz);
    leading1 = xport_gte_read_data(31);
    if (leading0 < leading1)
        leading1 = leading0;
    if (leading1 < 18)
    {
        shift = 18 - leading1;
        dx >>= shift;
        dy >>= shift;
        dz >>= shift;
    }
    horizontal = SquareRoot0(dx * (uint32)dx + dz * (uint32)dz);
    angle = ratan2(0u - dy, horizontal);
    object->rot.x = angle;
    return angle;
}

OBJECT *object_clone(const OBJECT *src)
{
    OBJECT *object, *child;
    uint32 health, attrib, flags;
    const OBJECT_FACTORY *factory;
    const OBJECT_HANDLER *callback;
    RESOURCE *asset;
    FUNCTION_MARKER(0x80021C6C, "SLUS_005.10");
    factory = src->factory;
    asset = src->res;
    object = object_create_factory(factory, asset, src->tpl, src->flags << 1 & 8);
    health = src->counter;
    attrib = src->attrib;
    callback = src->handler;
    flags = object->flags;
    object->handler = callback;
    flags |= src->flags;
    object->flags = flags;
    object->id = src->id;
    object->state = src->state;
    object->pos.x = src->pos.x;
    object->pos.y = src->pos.y;
    object->pos.z = src->pos.z;
    object->rot = src->rot;
    object->phase = src->phase;
    if (health != 0 || attrib != 0)
    {
        child = object->child;
        object->counter = health;
        object->attrib = attrib;
        while (child != NULL)
        {
            child->counter = health;
            child = child->next;
        }
    }
    object_update_extent(object);
    object_prepare_lod(object);
    return object;
}

uint32 object_prepare_lod(OBJECT *object)
{
    RESOURCE *asset = object->res;
    const OBJECT_TEMPLATE *desc;
    uint32 kind, idx, val, multiplier;
    FUNCTION_MARKER(0x8001B0C4, "SLUS_005.10");
    if (asset != NULL)
    {
        kind = object->tpl;
        XASSERT(kind < asset->template_count);
        idx = asset->templates[kind].child;
        while (idx != 65535)
        {
            XASSERT(idx < asset->template_count);
            desc = &asset->templates[idx];
            if (((uint32)desc->model & 0xF000) == 0xC000)
            {
                if (((uint32)desc->model & 0x800) != 0)
                    object->flags |= 0x1000;
                object->lod_model = model_create(asset, desc->model & 0x7FF);
                val = (uint16)desc->id;
                multiplier = video_state.lod_scale;
                if (val != 0)
                    val <<= 16;
                else
                {
                    val = object->extent * ((sint16)game_flow.level_parameters.model_scale);
                }
                val *= multiplier;
                object->lod_distance = (sint32)val / 256;
                return 1;
            }
            idx = desc->next;
        }
    }
    object->lod_model = NULL;
    object->lod_distance = 0;
    return 0;
}

uint32 object_disable_updates(OBJECT *object)
{
    FUNCTION_MARKER(0x80020778, "SLUS_005.10");
    if ((object->flags & 0x80) == 0)
        return 0;
    object->flags &= ~0x80;
    return object_list_remove(&object_updating, object);
}

const OBJECT_HANDLER object_anim_release_handler = {object_release_on_anim_end};

const OBJECT_TYPE damage_stage_timer_type = {sizeof(DAMAGE_STAGE_TIMER), NULL};

static sint32 object_complete_damage_stage(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    DAMAGE_STAGE_TIMER *timer = (DAMAGE_STAGE_TIMER *)object;
    OBJECT *owner, *effects;
    RESOURCE *res;
    uint32 idx;
    FUNCTION_MARKER(0x8003FA78, "SLUS_005.10");
    if (mode == 2)
    {
        owner = timer->owner.object;
        res = object->res;
        idx = object->tpl;
        effects = object->child;
        if (owner != NULL)
            object_replace_geometry(owner, res, idx, effects);
        else
            object_free_active_tree(effects);
        object->child = NULL;
        object_dispose(object);
    }
    return 0;
}

const OBJECT_HANDLER damage_stage_handler = {object_complete_damage_stage};

static void object_apply_damage_stage(OBJECT *object, RESOURCE *res, uint32 idx)
{
    MATRIX matrix = {0};
    OBJECT *effects;
    DAMAGE_STAGE_TIMER *timer;
    uint32 lifetime;
    const OBJECT_TEMPLATE *definition;
    FUNCTION_MARKER(0x8003FAC4, "SLUS_005.10");
    idx &= 0xFFFF;
    XASSERT(idx < res->template_count);
    definition = &res->templates[idx];
    object_compose_template_matrix(&matrix, object, definition, NULL);
    effects = effect_create_chain(res, definition->child, &matrix, 1);
    lifetime = (uint16)definition->id;
    if (lifetime == 0xAAAA || lifetime == 0)
    {
        object_replace_geometry(object, res, idx, effects);
        return;
    }
    timer = (DAMAGE_STAGE_TIMER *)object_allocate(&damage_stage_timer_type);
    timer->object.res = res;
    timer->object.tpl = idx;
    timer->object.handler = &damage_stage_handler;
    object_ref_set(&timer->owner, &timer->object, object);
    timer->object.child = effects;
    object->flags |= 0x8000;
    object_schedule(&timer->object, ((uint16)definition->id));
}

uint32 object_advance_damage_stage(OBJECT *object)
{
    uint32 part;
    FUNCTION_MARKER(0x8003FC50, "SLUS_005.10");
    part = object_find_effect_template(object);
    if (part == 0)
        return 0;
    object_apply_damage_stage(object, object->res, part);
    return 1;
}

uint32 object_update_col_flags(OBJECT *object)
{
    OBJECT *child;
    uint32 result = 0;
    FUNCTION_MARKER(0x8001EC48, "SLUS_005.10");
    child = object->child;
    while (child != NULL)
    {
        uint32 child_result = object_update_col_flags(child);
        child = child->next;
        result |= child_result;
    }
    if (result != 0)
        object->flags |= 0x800;
    return result | (object->shape.recs != NULL);
}

OBJECT *object_prepend_child(OBJECT *owner, OBJECT *inserted)
{
    OBJECT *prev;
    FUNCTION_MARKER(0x8001D544, "SLUS_005.10");
    prev = owner->child;
    owner->child = inserted;
    inserted->back = owner;
    inserted->next = prev;
    if (prev != NULL)
        prev->back = inserted;
    return prev;
}

OBJECT *object_hierarchy_root(OBJECT *object)
{
    FUNCTION_MARKER(0x8001D5E0, "SLUS_005.10");
    while (object->back != NULL)
    {
        object = object_parent(object);
    }
    return object;
}

const OBJECT_HANDLER object_anim_destroy_handler = {object_destroy_on_anim_end};

const OBJECT_HANDLER object_parent_anim_end_handler = {object_stop_parent_anim_on_end};

static sint32 object_forward_parent_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *parent;
    const OBJECT_HANDLER *callback;
    FUNCTION_MARKER(0x8003E7B4, "SLUS_005.10");
    parent = object_parent(object);
    XASSERT(parent != NULL);
    callback = parent->handler;
    return callback != NULL ? object_event(callback, parent, mode, event) : 0;
}

const OBJECT_HANDLER object_forward_parent_handler = {object_forward_parent_callback};

uint32 object_remove_with_level_event(OBJECT *object, uint32 val)
{
    const OBJECT_HANDLER *callback;
    const OBJECT_EVENT event = {OBJECT_EVENT_SCALAR, {val}};
    FUNCTION_MARKER(0x80020620, "SLUS_005.10");
    callback = level_objects.handler;
    object_event(callback, object, 17, &event);
    return object_remove_registered(object);
}

MATRIX *object_align_ground(const OBJECT *object, const sint32 *point, MATRIX *output)
{
    sint16 n[4];
    sint32 height;
    FUNCTION_MARKER(0x8001D840, "SLUS_005.10");
    height = object_ground_height(object, point, n, NULL);
    output->t[0] = point[0];
    output->t[1] = height;
    output->t[2] = point[2];
    return matrix_from_n(output, n);
}

OBJECT *object_clone_src(uint32 kind)
{
    OBJECT *src;
    FUNCTION_MARKER(0x80021D6C, "SLUS_005.10");
    src = object_list_get_id_first(&object_srcs, kind);
    return src != NULL ? object_clone(src) : NULL;
}

enum
{
    OBJECT_NODE_CAPACITY = 1023
};

OBJECT_LIST object_active, object_srcs, object_updating;
OBJECT_LIST object_animated, object_scheduled, object_persistent_effects;

static OBJECT_LIST free_nodes;
static OBJECT_NODE node_pool[OBJECT_NODE_CAPACITY];

#if USE_NET
uint32 object_nodes_available(void)
{
    return object_list_count(&free_nodes);
}
#endif

void object_list_init(OBJECT_LIST *list)
{
    list->head.next = &list->tail;
    list->head.prev = NULL;
    list->tail.next = NULL;
    list->tail.prev = &list->head;
}

void object_lists_reset(void)
{
    uint32 idx;
    OBJECT_NODE *node, *prev;
    object_list_init(&free_nodes);
    for (idx = 0; idx < OBJECT_NODE_CAPACITY; ++idx)
    {
        node = &node_pool[idx];
        prev = free_nodes.head.next;
        free_nodes.head.next = node;
        prev->prev = node;
        node->next = prev;
        node->prev = &free_nodes.head;
    }
    object_list_init(&object_srcs);
    object_list_init(&object_active);
    object_list_init(&object_animated);
    object_list_init(&object_updating);
    object_list_init(&object_scheduled);
    object_list_init(&object_persistent_effects);
}

OBJECT_NODE *object_node_take(OBJECT *object)
{
    OBJECT_NODE *node, *next;
    FUNCTION_MARKER(0x80022C54, "SLUS_005.10");
    node = free_nodes.head.next;
    XASSERT(node != &free_nodes.tail);

    next = node->next;
    next->prev = &free_nodes.head;
    free_nodes.head.next = next;
    node->object = object;
    return node;
}

void object_node_recycle(OBJECT_NODE *node)
{
    OBJECT_NODE *prev, *next, *tail;
    FUNCTION_MARKER(0x80022C78, "SLUS_005.10");
    prev = node->prev;
    next = node->next;
    next->prev = prev;
    prev->next = next;
    tail = free_nodes.tail.prev;
    free_nodes.tail.prev = node;
    tail->next = node;
    node->prev = tail;
    node->next = &free_nodes.tail;
    node->object = NULL;
}

OBJECT_NODE *object_list_add(OBJECT_LIST *list, OBJECT *object)
{
    OBJECT_NODE *node, *tail;
    FUNCTION_MARKER(0x8001FE50, "SLUS_005.10");
    node = object_node_take(object);
    tail = list->tail.prev;
    list->tail.prev = node;
    tail->next = node;
    node->prev = tail;
    node->next = &list->tail;
    return node;
}

uint32 object_list_remove(OBJECT_LIST *list, OBJECT *object)
{
    OBJECT_NODE *node = list->head.next, *next = node->next;
    FUNCTION_MARKER(0x8001FE8C, "SLUS_005.10");
    while (next != NULL)
    {
        if (node->object == object)
        {
            object_node_recycle(node);
            return 1;
        }
        node = next;
        next = node->next;
    }
    return 0;
}

OBJECT_NODE *object_list_clear(OBJECT_LIST *list)
{
    OBJECT_NODE *node;
    FUNCTION_MARKER(0x8001FDE8, "SLUS_005.10");
    while (list->tail.prev != &list->head)
    {
        node = list->head.next;
        object_node_recycle(node);
    }
    return &list->head;
}

OBJECT_NODE *object_list_release(OBJECT_LIST *list)
{
    OBJECT_NODE *node;
    FUNCTION_MARKER(0x80020658, "SLUS_005.10");
    while (list->tail.prev != &list->head)
    {
        node = list->head.next;
        object_free_active(node->object);
        object_node_recycle(node);
    }
    return &list->head;
}

OBJECT_NODE *object_list_find(const OBJECT_LIST *list, const OBJECT *object)
{
    OBJECT_NODE *node = list->head.next, *next = node->next;
    FUNCTION_MARKER(0x8001FF0C, "SLUS_005.10");
    while (next != NULL)
    {
        if (node->object == object)
            return node;
        node = next;
        next = node->next;
    }
    return NULL;
}

OBJECT_NODE *object_list_find_id(const OBJECT_LIST *list, uint32 kind, const OBJECT *excluded)
{
    OBJECT_NODE *node = list->head.next, *next = node->next;
    FUNCTION_MARKER(0x8001FF58, "SLUS_005.10");
    while (next != NULL)
    {
        if (node->object != excluded && node->object->id == kind)
            return node;
        node = next;
        next = node->next;
    }
    return NULL;
}

OBJECT *object_list_get_id(const OBJECT_LIST *list, sint32 kind, const OBJECT *excluded)
{
    OBJECT_NODE *node;
    FUNCTION_MARKER(0x80020000, "SLUS_005.10");
    node = object_list_find_id(list, kind, excluded);
    return node != NULL ? node->object : NULL;
}

OBJECT *object_list_get_id_first(const OBJECT_LIST *list, uint32 kind)
{
    OBJECT_NODE *node;
    FUNCTION_MARKER(0x8001FFD4, "SLUS_005.10");
    node = object_list_find_id(list, kind, NULL);
    return node != NULL ? node->object : NULL;
}

uint32 object_list_count_eligible(const OBJECT_LIST *list, uint32 mask)
{
    OBJECT_NODE *node = list->head.next, *next = node->next;
    OBJECT *object;
    uint32 count = 0, flags;
    FUNCTION_MARKER(0x80020120, "SLUS_005.10");
    while (next != NULL)
    {
        object = node->object;
        if (object->id >= 32)
        {
            flags = object->flags;
            if ((flags & mask) != 0 && (flags & 0x8002) == 0)
                ++count;
        }
        node = next;
        next = node->next;
    }
    return count;
}

OBJECT *object_list_nth_eligible(const OBJECT_LIST *list, uint32 mask, uint32 idx)
{
    OBJECT_NODE *node = list->head.next, *next = node->next;
    OBJECT *object;
    uint32 flags;
    FUNCTION_MARKER(0x80020190, "SLUS_005.10");
    while (next != NULL)
    {
        object = node->object;
        if (object->id >= 32)
        {
            flags = object->flags;
            if ((flags & mask) != 0 && (flags & 0x8002) == 0 && --idx == 0xFFFFFFFF)
                return object;
        }
        node = next;
        next = node->next;
    }
    return NULL;
}

uint32 object_list_count(const OBJECT_LIST *list)
{
    OBJECT_NODE *node = list->head.next;
    uint32 count = 0;
    while (node->next != NULL)
    {
        ++count;
        node = node->next;
    }
    return count;
}

OBJECT_NODE *object_schedule(OBJECT *object, uint32 delay)
{
    OBJECT_NODE *node, *next, *pos, *prev;
    uint32 deadline;
    FUNCTION_MARKER(0x80020890, "SLUS_005.10");
    if ((object->flags & 1) != 0)
        object_list_remove(&object_scheduled, object);
    node = object_node_take(object);
    deadline = delay + game_clock.sim_tick;
    object->flags |= 1;
    node->deadline = deadline;
    pos = object_scheduled.head.next;
    next = pos->next;
    while (next != NULL && pos->deadline < deadline)
    {
        pos = next;
        next = pos->next;
    }
    prev = pos->prev;
    prev->next = node;
    pos->prev = node;
    node->next = pos;
    node->prev = prev;
    return prev;
}

void object_run_scheduled(uint32 time)
{
    OBJECT_NODE *node;
    OBJECT *object;
    const OBJECT_HANDLER *callback;
    FUNCTION_MARKER(0x80021394, "SLUS_005.10");
    while (object_scheduled.tail.prev != &object_scheduled.head)
    {
        node = object_scheduled.head.next;
        if (time < node->deadline)
            return;
        object = node->object;
        object->flags &= ~1;
        object_node_recycle(node);
        callback = object->handler;
        if (callback != NULL)
        {
            OBJECT_EVENT event = {0};
            object_event(callback, object, 2, &event);
        }
    }
}

OBJECT_NODE *object_find_registered_node(const OBJECT *object)
{
    OBJECT_NODE *node;
    FUNCTION_MARKER(0x8002179C, "SLUS_005.10");
    node = object_list_find(&object_active, object);
    return node != 0 ? node : object_tree_find_node(object_tree, object);
}

void object_run_updates(uint32 ticks)
{
    OBJECT_NODE *node = object_updating.head.next, *next = node->next;
    OBJECT *object;
    const OBJECT_HANDLER *callback;
    OBJECT_EVENT event = {0};
    FUNCTION_MARKER(0x8002131C, "SLUS_005.10");
    event.val.scalar = ticks;
    while (next != NULL)
    {
        object = node->object;
        if (object == NULL)
            break;
        callback = object->handler;
        if (callback != NULL)
            object_event(callback, object, 0, &event);
        node = next;
        next = node->next;
    }
}

sint32 object_list_send_event(const OBJECT_LIST *list, uint32 mode, const OBJECT_EVENT *event, sint32 initial_result)
{
    OBJECT_NODE *node, *next;
    OBJECT *object;
    const OBJECT_HANDLER *callback;
    sint32 result = initial_result;
    FUNCTION_MARKER(0x8002002C, "SLUS_005.10");
    node = list->head.next;
    next = node->next;
    while (next != 0)
    {
        object = node->object;
        callback = object->handler;
        result = callback != NULL ? object_event(callback, object, mode, event) : 0;
        if (result != 0)
            break;
        node = next;
        next = next->next;
    }
    return result;
}

sint32 object_list_visit(const OBJECT_LIST *list, OBJECT_NODE_VISITOR callback, void *context, sint32 initial_result)
{
    OBJECT_NODE *node = list->head.next, *next = node->next;
    sint32 result = initial_result;
    FUNCTION_MARKER(0x800200B8, "SLUS_005.10");
    while (next != NULL)
    {
        result = callback(node, context);
        if (result != 0)
            break;
        node = next;
        next = next->next;
    }
    return result;
}

OBJECT *object_find_static_id_except(sint32 kind, const OBJECT *excluded)
{
    FUNCTION_MARKER(0x80021830, "SLUS_005.10");
    return object_tree_find_id(object_tree, kind, excluded);
}

uint32 object_find_effect_template(const OBJECT *object)
{
    const RESOURCE *res;
    uint32 type;
    uint32 idx;
    const OBJECT_TEMPLATE *entry;
    FUNCTION_MARKER(0x8003FBC8, "SLUS_005.10");
    res = object->res;
    type = object->tpl;
    entry = &res->templates[type];
    idx = entry->child;
    while (idx != 0xFFFF)
    {
        entry = &res->templates[idx];
        if ((uint32)entry->model >> 8 == 255 && (uint32)entry->model != 0xFFFF)
            return idx;
        idx = entry->next;
    }
    return 0;
}

OBJECT_TREE *object_tree;

void object_tree_release(OBJECT_TREE *tree)
{
    FUNCTION_MARKER(0x80020968, "SLUS_005.10");
    if (tree == NULL)
        return;
    if (tree->kind == 0)
        object_list_release(&tree->objects);
    else
    {
        object_tree_release(tree->branch.child[0]);
        object_tree_release(tree->branch.child[1]);
    }
    free(tree);
}

OBJECT_NODE *object_tree_find_node(OBJECT_TREE *tree, const OBJECT *object)
{
    OBJECT_NODE *result;
    FUNCTION_MARKER(0x800210A4, "SLUS_005.10");
    for (;;)
    {
        if (tree->kind == 0)
            return object_list_find(&tree->objects, object);
        if (tree->kind >= 3)
            return NULL;
        result = object_tree_find_node(tree->branch.child[0], object);
        if (result != NULL)
            return result;
        tree = tree->branch.child[1];
    }
}

OBJECT *object_tree_find_id(OBJECT_TREE *tree, sint32 kind, const OBJECT *excluded)
{
    OBJECT *result;
    FUNCTION_MARKER(0x8002111C, "SLUS_005.10");
    for (;;)
    {
        if (tree->kind == 0)
            return object_list_get_id(&tree->objects, kind, excluded);
        if (tree->kind >= 3)
            return NULL;
        result = object_tree_find_id(tree->branch.child[0], kind, excluded);
        if (result != NULL)
            return result;
        tree = tree->branch.child[1];
    }
}

void object_tree_insert(OBJECT_TREE *tree, OBJECT_NODE *node)
{
    OBJECT_NODE *prev;
    FUNCTION_MARKER(0x000001EC, "LOAD.DLL");
    if (tree->kind == 0)
    {
        prev = tree->objects.tail.prev;
        tree->objects.tail.prev = node;
        prev->next = node;
        node->prev = prev;
        node->next = &tree->objects.tail;
    }
    else if (tree->kind == 1 || tree->kind == 2)
    {
        tree = tree->branch.child[(sint32)tree->branch.split < node->object->pos.v[tree->kind == 1 ? 0 : 2] ? 1 : 0];
        object_tree_insert(tree, node);
    }
}

static sint32 object_tree_send_event(const OBJECT_TREE *tree, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 kind;
    OBJECT_TREE *child;
    FUNCTION_MARKER(0x800211A4, "SLUS_005.10");
    kind = tree->kind;
    if (kind == 0)
        return object_list_send_event(&tree->objects, mode, event, kind);
    if (kind >= 3)
        return 0;
    child = tree->branch.child[0];
    if (object_tree_send_event(child, mode, event) != 0)
        return 1;
    child = tree->branch.child[1];
    return object_tree_send_event(child, mode, event) != 0;
}

sint32 object_tree_visit(const OBJECT_TREE *tree, OBJECT_NODE_VISITOR callback, void *context)
{
    sint32 result;
    FUNCTION_MARKER(0x8002123C, "SLUS_005.10");
    if (tree->kind == 0)
        return object_list_visit(&tree->objects, callback, context, 0);
    if (tree->kind >= 3)
        return 0;
    result = object_tree_visit(tree->branch.child[0], callback, context);
    if (result != 0)
        return result;
    return object_tree_visit(tree->branch.child[1], callback, context);
}

sint32 object_send_event_everywhere(uint32 mode, const OBJECT_EVENT *event, sint32 initial_result)
{
    sint32 result;
    FUNCTION_MARKER(0x80021924, "SLUS_005.10");
    result = object_list_send_event(&object_active, mode, event, initial_result);
    if (result != 0)
        return result;
    return object_tree_send_event(object_tree, mode, event);
}

sint32 object_tree_broadcast_event(uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x8002185C, "SLUS_005.10");
    return object_tree_send_event(object_tree, mode, event);
}

OBJECT *object_find_id(sint32 kind)
{
    OBJECT *result;
    FUNCTION_MARKER(0x80021888, "SLUS_005.10");
    result = object_list_get_id(&object_active, kind, 0);
    if (result == 0)
    {
        return object_tree_find_id(object_tree, kind, 0);
    }
    return result;
}

OBJECT *object_find_static_id(sint32 kind)
{
    FUNCTION_MARKER(0x80021808, "SLUS_005.10");
    return object_tree_find_id(object_tree, kind, 0);
}

OBJECT_NODE *object_find_static_node(const OBJECT *object)
{
    FUNCTION_MARKER(0x800217E0, "SLUS_005.10");
    return object_tree_find_node(object_tree, object);
}

void object_tree_draw_bounds(OBJECT_TREE *node, sint32 min_x, sint32 max_x, sint32 min_z, sint32 max_z)
{
    uint32 kind = node->kind;
    sint32 split;
    FUNCTION_MARKER(0x800209CC, "SLUS_005.10");
    if (kind == 0)
    {
        object_list_draw(&node->objects);
    }
    else if (kind == 1 || kind == 2)
    {
        split = node->branch.split;
        if ((kind == 1 ? min_x : min_z) < split)
            object_tree_draw_bounds(node->branch.child[0], min_x, max_x, min_z, max_z);
        if (split < (kind == 1 ? max_x : max_z))
            object_tree_draw_bounds(node->branch.child[1], min_x, max_x, min_z, max_z);
    }
}

uint8 *object_reset_anim(OBJECT *object)
{
    RESOURCE_DATA stream;
    FUNCTION_MARKER(0x8001ABD0, "SLUS_005.10");
    stream = res_anim_stream(object->res, object->tpl);
    object->anim = stream;
    object->anim_tick = 0;
    return stream.data;
}

uint8 *object_restart_anim(OBJECT *object)
{
    RESOURCE_DATA stream;
    FUNCTION_MARKER(0x8001AC08, "SLUS_005.10");
    stream = res_anim_stream(object->res, object->tpl);
    object->anim_tick = game_clock.anim_tick;
    object->anim = stream;
    return stream.data;
}

static sint32 object_animate_siblings(OBJECT *object, uint32 tick)
{
    OBJECT *next, *child;
    sint32 result;
    FUNCTION_MARKER(0x8001FC38, "SLUS_005.10");
    tick &= 0xFFFF;
    do
    {
        result = object->flags;
        next = object->next;
        result &= 4;
        if (result == 0)
        {
            result = object_animate(object, tick);
            if (result >= 0)
            {
                child = object->child;
                if (child != NULL)
                    result = object_animate_siblings(child, tick);
            }
        }
        object = next;
    } while (object != NULL);
    return result;
}

sint32 object_animate_tree(OBJECT *object, uint32 time)
{
    sint32 result;
    OBJECT *child;
    uint32 masked_time = time & 0xFFFF;
    FUNCTION_MARKER(0x8001FCB4, "SLUS_005.10");
    result = object_animate(object, masked_time);
    if (result >= 0)
    {
        child = object->child;
        if (child != NULL)
            result = object_animate_siblings(child, masked_time);
    }
    return result;
}

void object_animate_list(uint32 time)
{
    OBJECT_NODE *node, *next;
    FUNCTION_MARKER(0x800212C4, "SLUS_005.10");
    node = object_animated.head.next;
    next = node->next;
    while (next != NULL)
    {
        object_animate_tree(node->object, time & 0xFFFF);
        node = next;
        next = node->next;
    }
}

typedef struct ANIMATION_KEY
{
    uint16 time;
    sint16 flags;
} ANIMATION_KEY;

typedef struct ANIMATION_MATERIAL
{
    uint16 slot;
    uint16 tex;
} ANIMATION_MATERIAL;

typedef uint8 ANIMATION_LAYOUT_CHECK[sizeof(ANIMATION_KEY) == 4 && sizeof(ANIMATION_MATERIAL) == 4 && sizeof(SVECTOR) == 8 && sizeof(SVECTOR3) == 6 ? 1 : -1];

/* commands are aligned views of the resource-owned ANM buffer */
static uint8 *anim_take(RESOURCE_DATA *stream, uint32 bytes)
{
    uint8 *data = stream->data;
    XASSERT(((data != NULL) && (bytes <= stream->bytes)) && (((uintptr)data & 3u) == 0));
    stream->data += bytes;
    stream->bytes -= bytes;
    return data;
}

static const ANIMATION_KEY *anim_key(RESOURCE_DATA stream)
{
    return (const ANIMATION_KEY *)anim_take(&stream, sizeof(ANIMATION_KEY));
}

static RESOURCE_DATA anim_cycle(const OBJECT *object, sint16 displacement)
{
    RESOURCE_DATA owner = object->res->anim;
    uintptr base = (uintptr)owner.data;
    uintptr cursor = (uintptr)object->anim.data;
    uint32 offset, back = -displacement;
    XASSERT(((owner.data != NULL) && (cursor >= base)) && (cursor - base <= owner.bytes));
    offset = cursor - base;
    XASSERT((back <= offset) && (object->anim.bytes == owner.bytes - offset));
    offset -= back;
    return (RESOURCE_DATA){owner.data + offset, owner.bytes - offset};
}

sint32 object_animate(OBJECT *object, uint32 time)
{
    RESOURCE_DATA stream;
    const ANIMATION_KEY *key;
    const ANIMATION_MATERIAL *binding;
    const SVECTOR *auxiliary = NULL;
    const OBJECT_HANDLER *target;
    RESOURCE *res;
    MODEL *model;
    TEXTURE *tex;
    uint32 flags, modified = 0, val, other, material_base, word, count;
    FUNCTION_MARKER(0x8001F9CC, "SLUS_005.10");
    if (object->anim.data == NULL)
        return 0;
    val = object->anim_tick;
    key = anim_key(object->anim);
    other = key->time;
    if ((time - val & 0xFFFF) < other)
        return 0;
    do
    {
        stream = object->anim;
        key = (const ANIMATION_KEY *)anim_take(&stream, sizeof(*key));
        flags = key->flags;
        if ((sint32)flags < 0)
        {
            val = object->anim_tick;
            other = key->time;
            target = object->handler;
            val += other;
            RESOURCE_DATA cycle = anim_cycle(object, key->flags);
            object->anim_tick = val;
            object->anim = cycle;
            OBJECT_EVENT event = {0};
            event.anim = stream;
            if (object_event(target, object, 5, &event) < 0)
                return -1;
        }
        else
        {
            if ((flags & 1) != 0)
            {
                const uint8 *rot = anim_take(&stream, 8);
                memcpy(&object->rot, rot, sizeof(object->rot));
                modified = 1;
            }
            if ((flags & 2) != 0)
            {
                const uint8 *pos = anim_take(&stream, sizeof(object->pos.v));
                memcpy(object->pos.v, pos, sizeof(object->pos.v));
                modified = 1;
            }
            if ((flags & 8) != 0)
            {
                const SVECTOR *delta = (const SVECTOR *)anim_take(&stream, sizeof(*delta));
                other = delta->vx;
                val = object->pos.x;
                object->pos.x = val + other;
                other = delta->vy;
                val = object->pos.y;
                object->pos.y = val + other;
                other = delta->vz;
                val = object->pos.z;
                modified = 1;
                object->pos.z = val + other;
            }
            if ((flags & 16) != 0)
            {
                do
                {
                    res = object->res;
                    model = object->model;
                    binding = (const ANIMATION_MATERIAL *)anim_take(&stream, sizeof(*binding));
                    XASSERT(model != NULL);
                    other = binding->tex;
                    material_base = model->material_base;
                    word = binding->slot;
                    tex = res_get_tex(res, material_base + other & 0xFFFF);
                    model = object->model;
                    XASSERT((word & 0x7FFF) < model->material_count);
                    model->materials[word & 0x7FFF] = tex;
                } while ((word & 0x8000) == 0);
            }
            if ((flags & 32) != 0)
            {
                auxiliary = (const SVECTOR *)anim_take(&stream, sizeof(*auxiliary));
                modified = 1;
            }
            if ((flags & 64) != 0)
            {
                model = object->model;
                XASSERT(model != NULL);
                XASSERT(stream.bytes >= sizeof(count));
                model->vertices = (SVECTOR *)(stream.data + sizeof(count));
                memcpy(&count, anim_take(&stream, sizeof(count)), sizeof(count));
                XASSERT((count <= stream.bytes / sizeof(SVECTOR)) && (model->vertex_count <= count));
                anim_take(&stream, count * sizeof(SVECTOR));
            }
            object->anim = stream;
        }
        if (object->anim.data == NULL)
            break;
        key = anim_key(object->anim);
        val = object->anim_tick;
        other = key->time;
    } while ((time - val & 0xFFFF) >= other);
    if (modified != 0)
    {
        object_update_matrix(object);
        if (auxiliary != NULL)
        {
            matrix_scale(&object->matrix, auxiliary);
            val = (uint16)auxiliary->vx;
            matrix_set_scale_hint(&object->matrix, val);
        }
    }
    return 0;
}

MATRIX *object_template_matrix(MATRIX *dst, const OBJECT_TEMPLATE *desc)
{
    VECTOR translation;
    SVECTOR rot;
    FUNCTION_MARKER(0x8001B07C, "SLUS_005.10");
    rot.vx = desc->rot.x;
    rot.vy = desc->rot.y;
    rot.vz = desc->rot.z;
    rot.pad = 0;
    RotMatrixYXZ(&rot, dst);
    translation.vx = desc->pos.x;
    translation.vy = desc->pos.y;
    translation.vz = desc->pos.z;
    TransMatrix(dst, &translation);
    return dst;
}

sint32 object_event(const OBJECT_HANDLER *handler, OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    if (handler == NULL)
        return 0;
    XASSERT(handler->event != NULL);

#if USE_NET
    {
        sint32 result;
        XASSERT(object_callback_depth != 0xFFFFFFFFu);
        ++object_callback_depth;
        result = handler->event(object, mode, event);
        --object_callback_depth;
        return result;
    }
#else
    return handler->event(object, mode, event);
#endif
}

uint32 object_apply_damage(OBJECT *object, uint32 damage)
{
    FUNCTION_MARKER(0x80022320, "SLUS_005.10");
    if ((object->flags & 0x8000) != 0)
        return 0;
    if ((uint32)object->counter >= damage)
    {
        object->counter -= damage;
        return 0;
    }
    object->counter = object->attrib;
    if (object_advance_damage_stage(object) == 0)
        return 0;
    object_event(level_objects.handler, object, 17, NULL);
    return 1;
}

uint32 object_count_damage_stages(const OBJECT *object)
{
    const RESOURCE *res = object->res;
    const OBJECT_TEMPLATE *entry;
    uint32 idx, kind, count = 0;
    FUNCTION_MARKER(0x8003FC94, "SLUS_005.10");
    XASSERT((res != NULL) && (object->tpl < res->template_count));
    entry = &res->templates[object->tpl];
    idx = entry->child;
    while (idx != 0xFFFF)
    {
        XASSERT(idx < res->template_count);
        entry = &res->templates[idx];
        kind = entry->model;
        if (kind >> 8 == 255 && kind != 0xFFFF)
        {
            idx = entry->child;
            ++count;
        }
        else
            idx = entry->next;
    }
    return count;
}

sint32 object_default_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 result = 0, health, total;
    FUNCTION_MARKER(0x800223DC, "SLUS_005.10");
    if (mode == 3)
    {
        XASSERT(event != NULL && event->contact != NULL);
        result = object_apply_contact_damage(object, event->contact);
    }
    else if (mode == 8)
    {
        XASSERT(event == NULL || event->val_kind == OBJECT_EVENT_SCALAR);
        result = object_apply_damage(object, event != NULL ? event->val.scalar : 0);
    }
    else if (mode == 1)
    {
        result = object_count_damage_stages(object);
        health = object->counter;
        total = level_objects.destruction_capacity;
        level_objects.destruction_capacity = total + health * result;
        return 0;
    }
    if (result != 0)
    {
        health = object->attrib;
        total = level_objects.destruction_progress;
        level_objects.destruction_progress = total + health;
    }
    return 0;
}

static sint32 level_default_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *src;
    OBJECT *active;
    FUNCTION_MARKER(0x800222A8, "SLUS_005.10");
    if (mode == 1)
    {
        src = object_list_get_id_first(&object_srcs, 256);
        active = pickup_spawn_from_src(0x7F000000, src);
        game_flow.pickups.weapons = active != 0;
    }
    else if (mode != 2)
        return 0;
    vehicle_schedule_ai();
    object_schedule(object, 240);
    return 0;
}

static sint32 sun_lens_flare_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x80022CB0, "SLUS_005.10");
    if (mode != 1)
        return 0;
    level_objects.sun_lens_flare = object;
    return -1;
}

const OBJECT_HANDLER object_default_handler = {object_default_callback};
const OBJECT_HANDLER level_default_handler = {level_default_callback};
const OBJECT_HANDLER main_sun_lens_flare_handler = {sun_lens_flare_callback};
const OBJECT_FACTORY main_sun_lens_flare_factory = {&object_base_type, NULL};

sint32 level_point_callback(const OBJECT_HANDLER *callback, OBJECT *object, const sint32 *point)
{
    OBJECT_EVENT event = {0};
    XASSERT(point != NULL);
    event.val.scalar = 1;
    event.point = point;
    return object_event(callback, object, 9, &event);
}

sint32 level_surface_callback(const OBJECT_HANDLER *callback, OBJECT *object, const TERRAIN_SURFACE *surface)
{
    uint32 val = terrain_surface_callback_word(surface);
    OBJECT_EVENT event = {0};
    event.val.scalar = val;
    event.surface = surface;
    return object_event(callback, object, 11, &event);
}

uint32 object_apply_col_damage(OBJECT *object, const OBJECT *other)
{
    if (other->kind != 7)
        return 0;
    return object_apply_damage(object, other->counter) != 0;
}

uint32 object_apply_contact_damage(OBJECT *object, const COLLISION_CONTACT *contact)
{
    FUNCTION_MARKER(0x8002239C, "SLUS_005.10");
    return object_apply_col_damage(object, contact->object);
}

static void object_update_ground_model(OBJECT *object);

#if USE_NET
static MATRIX *object_draw_matrix(OBJECT *object, MATRIX *corrected)
{
    float offset[3] = {0};
    uint32 slot = (object->net_id & NET_SESSION_ENTITY_SLOTS) - 1;
    if (slot >= NET_SESSION_CAPACITY || !online_game_active() || hd_game_active())
        return &object->matrix;
    online_game_smooth(object, offset);
    if (!offset[0] && !offset[1] && !offset[2])
        return &object->matrix;
    *corrected = object->matrix;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        sint64 value = (sint64)corrected->t[axis] + (sint64)offset[axis];
        if (value < -2147483647 - 1 || value > 2147483647)
            return &object->matrix;
        corrected->t[axis] = (sint32)value;
    }
    return corrected;
}
#endif

void render_object(OBJECT *object)
{
    MATRIX composed, alternate_matrix = {0};
    MATRIX *sel;
    uint32 result;
    sint32 camera_depth;
    uint32 x;
    uint32 z;
    sint32 brightness;
    MODEL *model;
    OBJECT *child;
    TERRAIN_ZONE *page;
    FUNCTION_MARKER(0x8001DE08, "SLUS_005.10");
    if (object->flags & 2)
        return;
#if USE_NET
    MATRIX corrected;
    MATRIX *draw = object_draw_matrix(object, &corrected);
#else
    MATRIX *draw = &object->matrix;
#endif
    if (visibility_test(draw->t, object->extent) == 0)
        return;
    sel = &composed;
    CompMatrixLV(&camera_view.view, draw, &composed);
    camera_depth = composed.t[2];
    if (camera_depth > 0x3FFFFF)
        return;
    if ((object->flags & 0x10) != 0)
    {
        if ((object->flags & 0x400) != 0)
        {
            memcpy(alternate_matrix.m, object->matrix.m, sizeof(alternate_matrix.m));
            alternate_matrix.t[0] = composed.t[0];
            alternate_matrix.t[1] = composed.t[1];
            alternate_matrix.t[2] = composed.t[2];
            sel = &alternate_matrix;
        }
        else
        {
            if (matrix_get_scale_hint(&object->matrix) != 0)
                matrix_remove_yaw(&composed);
            else
                memcpy(composed.m, camera_view.flat_view.m, sizeof(composed.m));
        }
    }
    brightness = 64;
    if ((object->flags & 0x2000) != 0)
    {
        x = object->pos.x;
        if ((sint32)x < 0)
            x += 0xFFFF;
        z = object->pos.z;
        x = (sint32)x >> 16;
        if ((sint32)z < 0)
            z += 0xFFFF;
        z = (sint32)z >> 16;
        page = terrain_zone_at(x, z);
        brightness = (page->height_light[x & 63][z & 63] & 0xF800u) >> 8;
    }
    SetBackColor(brightness, brightness, brightness);
    if ((sint32)object->lod_distance != 0)
        camera_depth = composed.t[2];
    if ((sint32)object->lod_distance != 0 && (sint32)object->lod_distance < camera_depth)
    {
        model = object->lod_model;
        if (model != NULL)
        {
            if ((object->flags & 0x1010) == 0x1000)
            {
                if ((object->flags & 0x400) != 0)
                    memcpy(composed.m, psx_identity_matrix.m, sizeof(composed.m));
                else if (matrix_get_scale_hint(&object->matrix) != 0)
                    matrix_remove_yaw(&composed);
                else
                    memcpy(composed.m, camera_view.flat_view.m, sizeof(composed.m));
            }
            model_draw(object->lod_model, sel, video_state.ordering);
        }
    }
    else
    {
        model = object->model;
        if (model != NULL)
            model_draw(model, sel, video_state.ordering);
        child = object->child;
        if (child != NULL)
            render_node_tree(child, &composed);
    }
    result = object->flags & 0x200;
    if ((object->flags & 8) != 0)
    {
        if (result == 0)
            object_update_ground_model(object);
        ground_model_draw(object->slot.ground);
    }
}

void render_node_tree(OBJECT *object, const MATRIX *parent_matrix)
{
    MATRIX composed, alternate_matrix = {0};
    MATRIX *matrix = &composed;
    uint32 result;
    OBJECT *child;
    MODEL *model;
    FUNCTION_MARKER(0x8001DCC8, "SLUS_005.10");
    do
    {
        CompMatrixLV((MATRIX *)parent_matrix, &object->matrix, &composed);
        result = object->flags & 0x400;
        if ((object->flags & 16) != 0)
        {
            if (result != 0)
            {
                memcpy(alternate_matrix.m, object->matrix.m, sizeof(alternate_matrix.m));
                alternate_matrix.t[0] = composed.t[0];
                alternate_matrix.t[1] = composed.t[1];
                alternate_matrix.t[2] = composed.t[2];
                matrix = &alternate_matrix;
            }
            else
            {
                if (matrix_get_scale_hint(&object->matrix) != 0)
                    matrix_remove_yaw(matrix);
                else
                    memcpy(composed.m, camera_view.flat_view.m, sizeof(composed.m));
            }
        }
        model = object->model;
        if (model != NULL)
            model_draw(model, matrix, video_state.ordering);
        child = object->child;
        if (child != NULL)
            render_node_tree(child, &composed);
        object = object->next;
        matrix = &composed;
    } while (object != NULL);
}

void object_list_draw(const OBJECT_LIST *list)
{
    OBJECT_NODE *node, *next;
    FUNCTION_MARKER(0x800206F0, "SLUS_005.10");
    node = list->head.next;
    next = node->next;
    while (next != NULL)
    {
        render_object(node->object);
        node = next;
        next = next->next;
    }
}

static void object_scale_ground_matrix(const MATRIX *matrix, const sint32 *scale, MATRIX *output)
{
    uint32 packed;
    uint32 next;
    uint32 i;
    static const uint8 columns[9] = {0, 1, 2, 0, 1, 2, 0, 1, 2};
    memcpy(&packed, matrix, sizeof(packed));
    for (i = 0; i < 4; ++i)
    {
        memcpy(&next, (const uint8 *)matrix + 4 * (i + 1), sizeof(next));
        packed = (sint32)(((sint16)packed) * (uint32)scale[columns[2 * i]]) >> 12 & 0xFFFF | (uint32)((sint32)(((sint32)packed >> 16) * (uint32)scale[columns[2 * i + 1]]) >> 12) << 16;
        memcpy((uint8 *)output + i * 4, &packed, sizeof(packed));
        packed = next;
    }
    packed = (sint32)(((sint16)packed) * (uint32)scale[2]) >> 12;
    memcpy((uint8 *)output + 16, &packed, sizeof(packed));
}

static void object_update_ground_model(OBJECT *object)
{
    GROUND_MODEL *ground;
    uint32 x, z, height, result = 0;
    OBJECT *overlay;
    uint32 slope_x;
    sint32 scale_x;
    MATRIX scaled = {0};
    sint32 n_x;
    sint32 n_y;
    sint32 n_z;
    VECTOR3 scale;
    SVECTOR n;
    MATRIX slope = {0};
    FUNCTION_MARKER(0x8003E2FC, "SLUS_005.10");
    x = object->matrix.t[0];
    z = object->matrix.t[2];
    ground = object->slot.ground;
    height = terrain_height_at(x, z);
    x = object->matrix.t[0];
    ground->matrix.t[0] = x;
    z = object->matrix.t[2];
    ground->matrix.t[2] = z;
    overlay = object->support.object;
    if (overlay != 0)
    {
        result = object_col_height(overlay, height, object->matrix.t, &n.vx);
        if (result == 0)
        {
            overlay = object->target.link.object;
            if (overlay != 0)
                result = object_col_height(overlay, height, object->matrix.t, &n.vx);
        }
    }
    if (result != 0)
        ground->matrix.t[1] = result;
    else
    {
        ground->matrix.t[1] = height;
        x = object->matrix.t[0];
        z = object->matrix.t[2];
        terrain_smooth_n(x, z, &n.vx);
    }
    if ((ground->model->flags & 8) != 0)
    {
        scale.x = ground->scale_x;
        scale.y = 0;
        scale.z = ground->scale_z;
        ground->matrix.m[0][0] = 4096;
        ground->matrix.m[2][2] = 4096;
        ground->matrix.m[2][1] = 0;
        ground->matrix.m[2][0] = 0;
        ground->matrix.m[1][1] = 0;
        ground->matrix.m[0][2] = 0;
        ground->matrix.m[0][1] = 0;
        result = (sint32)((0u - n.vx) << 12) / n.vy;
        ground->matrix.m[1][0] = result;
        result = (sint32)((0u - n.vz) << 12) / n.vy;
        ground->matrix.m[1][2] = result;
        return;
    }
    n_x = n.vx;
    n_y = n.vy;
    slope.m[0][0] = 4096;
    slope.m[2][2] = 4096;
    slope_x = n_y != 0 ? ((sint32)((0u - n_x) << 12) / n_y) : (0u - n_x) << 4;
    n_z = n.vz;
    n_y = n.vy;
    slope.m[1][0] = (sint16)slope_x;
    slope.m[1][2] = (sint16)(n_y != 0 ? ((sint32)((0u - n_z) << 12) / n_y) : (0u - n_z) << 4);
    scale_x = ground->scale_x;
    if (object->matrix.m[1][1] <= 0)
        scale_x = 0 - ((uint32)scale_x);
    scale.x = scale_x;
    scale.y = 0;
    scale.z = ground->scale_z;
    object_scale_ground_matrix(&object->matrix, scale.v, &scaled);
    MulMatrix0(&slope, &scaled, &ground->matrix);
}

sint32 object_ground_snapshot(const OBJECT *object, MATRIX *output)
{
    OBJECT sample;
    GROUND_MODEL ground;
    PsxGteContext context;
    if (object == NULL || output == NULL || (object->flags & 8) == 0 || object->slot.ground == NULL || object->slot.ground->model == NULL)
        return 0;
    if ((object->flags & 0x200) != 0)
    {
        *output = object->slot.ground->matrix;
        return 1;
    }
    sample = *object;
    ground = *object->slot.ground;
    ground.matrix = (MATRIX){0};
    sample.slot.ground = &ground;
    psx_gte_save_context(&context);
    object_update_ground_model(&sample);
    psx_gte_restore_context(&context);
    *output = ground.matrix;
    return 1;
}

void scene_draw_directional_model(const OBJECT *object, const SVECTOR *light, uint32 *ordering)
{
    MATRIX sun_model_matrix;
    uint32 idx, word;
    FUNCTION_MARKER(0x80022CD0, "SLUS_005.10");
    for (idx = 0; idx < 5; ++idx)
    {
        memcpy(&word, (const uint8 *)&camera_view.view + idx * 4, sizeof(word));
        xport_gte_write_control(idx, word);
    }
    xport_gte_write_data(0, (uint16)light->vx | (uint32)(uint16)light->vy << 16);
    xport_gte_write_data(1, (uint16)light->vz | (uint32)(uint16)light->pad << 16);
    xport_gte_execute(0x00486012);
    memcpy(&sun_model_matrix, &psx_identity_matrix, sizeof(sun_model_matrix));
    for (idx = 0; idx < 3; ++idx)
    {
        sun_model_matrix.t[idx] = xport_gte_read_data(25 + idx) << 6;
    }
    model_draw(object->model, &sun_model_matrix, ordering);
}

void scene_draw_point_model(ROAD_JUNCTION *object)
{
    MATRIX matrix;
    VECTOR3 point;
    FUNCTION_MARKER(0x80041C5C, "SLUS_005.10");
    if (visibility_test(object->pos.v, (uint32)object->model->radius << (16 - (uint32)object->model->scale & 31)) == 0)
        return;
    matrix_transform_long(&camera_view.view, object->pos.v, point.v);
    if (point.z > 0x1FFFFF)
        return;
    memcpy(&matrix, &camera_view.view, sizeof(matrix));
    matrix.t[0] = point.x;
    matrix.t[1] = point.y;
    matrix.t[2] = point.z;
    model_draw(object->model, &matrix, video_state.ordering);
}

extern const OBJECT_HANDLER airgrave_air_grave_handler;
extern const OBJECT_HANDLER airgrave_b17_1_handler;
extern const OBJECT_HANDLER airgrave_control_tower_1_handler;
extern const OBJECT_HANDLER airgrave_crane_1_handler;
extern const OBJECT_HANDLER canynlnd_beam_up_handler;
extern const OBJECT_HANDLER canynlnd_boulder_l_handler;
extern const OBJECT_HANDLER canynlnd_canyn_lnd_handler;
extern const OBJECT_HANDLER canynlnd_overpass_1_handler;
extern const OBJECT_HANDLER casnocty_blimp_1_handler;
extern const OBJECT_HANDLER casnocty_burger_s_1_handler;
extern const OBJECT_HANDLER casnocty_burger_sign_1_handler;
extern const OBJECT_HANDLER casnocty_manhole_1_handler;
extern const OBJECT_HANDLER casnocty_palm1_1_handler;
extern const OBJECT_HANDLER casnocty_pelicana_1_handler;
extern const OBJECT_HANDLER casnocty_splash_s_r_handler;
extern const OBJECT_HANDLER casnocty_water_1_handler;
extern const OBJECT_HANDLER hoovrdam_arch_transf_handler;
extern const OBJECT_HANDLER hoovrdam_barracade_lg_1_handler;
extern const OBJECT_HANDLER hoovrdam_catwalk_1_handler;
extern const OBJECT_HANDLER hoovrdam_dam_lever_handler;
extern const OBJECT_HANDLER hoovrdam_hoovr_dam_handler;
extern const OBJECT_HANDLER hoovrdam_parking_meter_1_handler;
extern const OBJECT_HANDLER hoovrdam_pipe_out_1_handler;
extern const OBJECT_HANDLER hoovrdam_powe_plant_l_handler;
extern const OBJECT_HANDLER hoovrdam_rain_handler;
extern const OBJECT_HANDLER hoovrdam_splash_s_r_handler;
extern const OBJECT_HANDLER hoovrdam_transformer_1_handler;
extern const OBJECT_HANDLER level_default_handler;
extern const OBJECT_HANDLER main_pu_weapon_upgrade_handler;
extern const OBJECT_HANDLER main_saucer_1_handler;
extern const OBJECT_HANDLER main_sun_lens_flare_handler;
extern const OBJECT_HANDLER object_default_handler;
extern const OBJECT_HANDLER oilfield_oil_field_handler;
extern const OBJECT_HANDLER oilfield_oil_pump_1_handler;
extern const OBJECT_HANDLER oilfield_pipe_end_1_handler;
extern const OBJECT_HANDLER oilfield_pipe_gate_gate_1_handler;
extern const OBJECT_HANDLER oilfield_rig_1_handler;
extern const OBJECT_HANDLER oilfield_sphere_1_handler;
extern const OBJECT_HANDLER sandfact_factory_1_handler;
extern const OBJECT_HANDLER sandfact_factory_door_handler;
extern const OBJECT_HANDLER sandfact_m2_conveyor_handler;
extern const OBJECT_HANDLER sandfact_m2_elevator_1_handler;
extern const OBJECT_HANDLER sandfact_sand_fact_handler;
extern const OBJECT_HANDLER scrtbase_aurora_1_handler;
extern const OBJECT_HANDLER scrtbase_catwalk_1_handler;
extern const OBJECT_HANDLER scrtbase_fence_left_handler;
extern const OBJECT_HANDLER scrtbase_hq_1_handler;
extern const OBJECT_HANDLER scrtbase_m_silo_handler;
extern const OBJECT_HANDLER scrtbase_proto_saucer_handler;
extern const OBJECT_HANDLER scrtbase_radar_1_handler;
extern const OBJECT_HANDLER scrtbase_scrt_base_handler;
extern const OBJECT_HANDLER scrtbase_turret_1_handler;
extern const OBJECT_HANDLER ski_snow_handler;
extern const OBJECT_HANDLER skiresrt_ball_1_handler;
extern const OBJECT_HANDLER skiresrt_gondola_1_handler;
extern const OBJECT_HANDLER skiresrt_liftpole_1_handler;
extern const OBJECT_HANDLER skiresrt_liftstation_1_handler;
extern const OBJECT_HANDLER skiresrt_pine3_1_handler;
extern const OBJECT_HANDLER skiresrt_ski_resrt_handler;
extern const OBJECT_HANDLER skiresrt_snow_mach_1_handler;
extern const OBJECT_HANDLER skiresrt_stairs_1_handler;
extern const OBJECT_HANDLER vallyfrm_pump_1_handler;
extern const OBJECT_HANDLER vallyfrm_silo_1_handler;
extern const OBJECT_HANDLER vallyfrm_splash_s_r_handler;
extern const OBJECT_HANDLER vallyfrm_vally_frm_handler;
extern const OBJECT_HANDLER vallyfrm_w_wave_handler;
extern const OBJECT_HANDLER vallyfrm_windmill_1_handler;
extern const OBJECT_HANDLER wildwest_bonfire_1_handler;
extern const OBJECT_HANDLER wildwest_dust_devil_handler;
extern const OBJECT_HANDLER wildwest_gallow_1_handler;
extern const OBJECT_HANDLER wildwest_m1_warehouse_1_handler;
extern const OBJECT_HANDLER wildwest_m1train_coalcar_1_handler;
extern const OBJECT_HANDLER wildwest_m1train_engine_1_handler;
extern const OBJECT_HANDLER wildwest_m1train_flatbed_1_handler;
extern const OBJECT_HANDLER wildwest_shack_1_handler;
extern const OBJECT_HANDLER wildwest_t_bridge_1_handler;
extern const OBJECT_HANDLER wildwest_tumbleweed_1_handler;
extern const OBJECT_HANDLER wildwest_wild_west_handler;

extern const OBJECT_FACTORY airgrave_air_grave_factory;
extern const OBJECT_FACTORY airgrave_b17_1_factory;
extern const OBJECT_FACTORY airgrave_control_tower_1_factory;
extern const OBJECT_FACTORY airgrave_crane_1_factory;
extern const OBJECT_FACTORY canynlnd_beam_up_factory;
extern const OBJECT_FACTORY canynlnd_boulder_l_factory;
extern const OBJECT_FACTORY canynlnd_canyn_lnd_factory;
extern const OBJECT_FACTORY canynlnd_overpass_1_factory;
extern const OBJECT_FACTORY casnocty_blimp_1_factory;
extern const OBJECT_FACTORY casnocty_burger_s_1_factory;
extern const OBJECT_FACTORY casnocty_burger_sign_1_factory;
extern const OBJECT_FACTORY casnocty_manhole_1_factory;
extern const OBJECT_FACTORY casnocty_palm1_1_factory;
extern const OBJECT_FACTORY casnocty_pelicana_1_factory;
extern const OBJECT_FACTORY casnocty_splash_s_r_factory;
extern const OBJECT_FACTORY casnocty_water_1_factory;
extern const OBJECT_FACTORY hoovrdam_arch_transf_factory;
extern const OBJECT_FACTORY hoovrdam_barracade_lg_1_factory;
extern const OBJECT_FACTORY hoovrdam_catwalk_1_factory;
extern const OBJECT_FACTORY hoovrdam_dam_lever_factory;
extern const OBJECT_FACTORY hoovrdam_hoovr_dam_factory;
extern const OBJECT_FACTORY hoovrdam_parking_meter_1_factory;
extern const OBJECT_FACTORY hoovrdam_pipe_out_1_factory;
extern const OBJECT_FACTORY hoovrdam_powe_plant_l_factory;
extern const OBJECT_FACTORY hoovrdam_rain_factory;
extern const OBJECT_FACTORY hoovrdam_splash_s_r_factory;
extern const OBJECT_FACTORY hoovrdam_transformer_1_factory;
extern const OBJECT_FACTORY main_pu_weapon_upgrade_factory;
extern const OBJECT_FACTORY main_saucer_1_factory;
extern const OBJECT_FACTORY main_sun_lens_flare_factory;
extern const OBJECT_FACTORY oilfield_oil_field_factory;
extern const OBJECT_FACTORY oilfield_oil_pump_1_factory;
extern const OBJECT_FACTORY oilfield_pipe_end_1_factory;
extern const OBJECT_FACTORY oilfield_pipe_gate_gate_1_factory;
extern const OBJECT_FACTORY oilfield_rig_1_factory;
extern const OBJECT_FACTORY oilfield_sphere_1_factory;
extern const OBJECT_FACTORY sandfact_factory_1_factory;
extern const OBJECT_FACTORY sandfact_factory_door_factory;
extern const OBJECT_FACTORY sandfact_m2_conveyor_factory;
extern const OBJECT_FACTORY sandfact_m2_elevator_1_factory;
extern const OBJECT_FACTORY sandfact_sand_fact_factory;
extern const OBJECT_FACTORY scrtbase_aurora_1_factory;
extern const OBJECT_FACTORY scrtbase_catwalk_1_factory;
extern const OBJECT_FACTORY scrtbase_fence_left_factory;
extern const OBJECT_FACTORY scrtbase_hq_1_factory;
extern const OBJECT_FACTORY scrtbase_m_silo_factory;
extern const OBJECT_FACTORY scrtbase_proto_saucer_factory;
extern const OBJECT_FACTORY scrtbase_radar_1_factory;
extern const OBJECT_FACTORY scrtbase_scrt_base_factory;
extern const OBJECT_FACTORY scrtbase_turret_1_factory;
extern const OBJECT_FACTORY skiresrt_ball_1_factory;
extern const OBJECT_FACTORY skiresrt_gondola_1_factory;
extern const OBJECT_FACTORY skiresrt_liftpole_1_factory;
extern const OBJECT_FACTORY skiresrt_liftstation_1_factory;
extern const OBJECT_FACTORY skiresrt_pine3_1_factory;
extern const OBJECT_FACTORY skiresrt_ski_resrt_factory;
extern const OBJECT_FACTORY skiresrt_snow_mach_1_factory;
extern const OBJECT_FACTORY skiresrt_stairs_1_factory;
extern const OBJECT_FACTORY vallyfrm_pump_1_factory;
extern const OBJECT_FACTORY vallyfrm_silo_1_factory;
extern const OBJECT_FACTORY vallyfrm_splash_s_r_factory;
extern const OBJECT_FACTORY vallyfrm_vally_frm_factory;
extern const OBJECT_FACTORY vallyfrm_w_wave_factory;
extern const OBJECT_FACTORY vallyfrm_windmill_1_factory;
extern const OBJECT_FACTORY wildwest_bonfire_1_factory;
extern const OBJECT_FACTORY wildwest_dust_devil_factory;
extern const OBJECT_FACTORY wildwest_gallow_1_factory;
extern const OBJECT_FACTORY wildwest_m1_warehouse_1_factory;
extern const OBJECT_FACTORY wildwest_m1train_coalcar_1_factory;
extern const OBJECT_FACTORY wildwest_m1train_engine_1_factory;
extern const OBJECT_FACTORY wildwest_m1train_flatbed_1_factory;
extern const OBJECT_FACTORY wildwest_shack_1_factory;
extern const OBJECT_FACTORY wildwest_t_bridge_1_factory;
extern const OBJECT_FACTORY wildwest_tumbleweed_1_factory;
extern const OBJECT_FACTORY wildwest_wild_west_factory;

const OBJECT_CLASS object_default_class = {NULL, &object_default_handler};
const OBJECT_CLASS level_default_class = {NULL, &level_default_handler};

static const OBJECT_CLASS main_sun_lens_flare_class = {&main_sun_lens_flare_factory, &main_sun_lens_flare_handler};
static const OBJECT_CLASS main_saucer_1_class = {&main_saucer_1_factory, &main_saucer_1_handler};
static const OBJECT_CLASS main_pu_weapon_upgrade_class = {&main_pu_weapon_upgrade_factory, &main_pu_weapon_upgrade_handler};
static const OBJECT_CLASS airgrave_air_grave_class = {&airgrave_air_grave_factory, &airgrave_air_grave_handler};
static const OBJECT_CLASS airgrave_crane_1_class = {&airgrave_crane_1_factory, &airgrave_crane_1_handler};
static const OBJECT_CLASS airgrave_b17_1_class = {&airgrave_b17_1_factory, &airgrave_b17_1_handler};
static const OBJECT_CLASS airgrave_control_tower_1_class = {&airgrave_control_tower_1_factory, &airgrave_control_tower_1_handler};
static const OBJECT_CLASS canynlnd_canyn_lnd_class = {&canynlnd_canyn_lnd_factory, &canynlnd_canyn_lnd_handler};
static const OBJECT_CLASS canynlnd_boulder_l_class = {&canynlnd_boulder_l_factory, &canynlnd_boulder_l_handler};
static const OBJECT_CLASS canynlnd_beam_up_class = {&canynlnd_beam_up_factory, &canynlnd_beam_up_handler};
static const OBJECT_CLASS canynlnd_overpass_1_class = {&canynlnd_overpass_1_factory, &canynlnd_overpass_1_handler};
static const OBJECT_CLASS casnocty_burger_s_1_class = {&casnocty_burger_s_1_factory, &casnocty_burger_s_1_handler};
static const OBJECT_CLASS casnocty_palm1_1_class = {&casnocty_palm1_1_factory, &casnocty_palm1_1_handler};
static const OBJECT_CLASS casnocty_burger_sign_1_class = {&casnocty_burger_sign_1_factory, &casnocty_burger_sign_1_handler};
static const OBJECT_CLASS casnocty_manhole_1_class = {&casnocty_manhole_1_factory, &casnocty_manhole_1_handler};
static const OBJECT_CLASS casnocty_blimp_1_class = {&casnocty_blimp_1_factory, &casnocty_blimp_1_handler};
static const OBJECT_CLASS casnocty_splash_s_r_class = {&casnocty_splash_s_r_factory, &casnocty_splash_s_r_handler};
static const OBJECT_CLASS casnocty_water_1_class = {&casnocty_water_1_factory, &casnocty_water_1_handler};
static const OBJECT_CLASS casnocty_pelicana_1_class = {&casnocty_pelicana_1_factory, &casnocty_pelicana_1_handler};
static const OBJECT_CLASS hoovrdam_splash_s_r_class = {&hoovrdam_splash_s_r_factory, &hoovrdam_splash_s_r_handler};
static const OBJECT_CLASS hoovrdam_rain_class = {&hoovrdam_rain_factory, &hoovrdam_rain_handler};
static const OBJECT_CLASS hoovrdam_hoovr_dam_class = {&hoovrdam_hoovr_dam_factory, &hoovrdam_hoovr_dam_handler};
static const OBJECT_CLASS hoovrdam_parking_meter_1_class = {&hoovrdam_parking_meter_1_factory, &hoovrdam_parking_meter_1_handler};
static const OBJECT_CLASS hoovrdam_arch_transf_class = {&hoovrdam_arch_transf_factory, &hoovrdam_arch_transf_handler};
static const OBJECT_CLASS hoovrdam_transformer_1_class = {&hoovrdam_transformer_1_factory, &hoovrdam_transformer_1_handler};
static const OBJECT_CLASS hoovrdam_powe_plant_l_class = {&hoovrdam_powe_plant_l_factory, &hoovrdam_powe_plant_l_handler};
static const OBJECT_CLASS hoovrdam_dam_lever_class = {&hoovrdam_dam_lever_factory, &hoovrdam_dam_lever_handler};
static const OBJECT_CLASS hoovrdam_pipe_out_1_class = {&hoovrdam_pipe_out_1_factory, &hoovrdam_pipe_out_1_handler};
static const OBJECT_CLASS hoovrdam_barracade_lg_1_class = {&hoovrdam_barracade_lg_1_factory, &hoovrdam_barracade_lg_1_handler};
static const OBJECT_CLASS hoovrdam_catwalk_1_class = {&hoovrdam_catwalk_1_factory, &hoovrdam_catwalk_1_handler};
static const OBJECT_CLASS oilfield_oil_field_class = {&oilfield_oil_field_factory, &oilfield_oil_field_handler};
static const OBJECT_CLASS oilfield_rig_1_class = {&oilfield_rig_1_factory, &oilfield_rig_1_handler};
static const OBJECT_CLASS oilfield_pipe_end_1_class = {&oilfield_pipe_end_1_factory, &oilfield_pipe_end_1_handler};
static const OBJECT_CLASS oilfield_oil_pump_1_class = {&oilfield_oil_pump_1_factory, &oilfield_oil_pump_1_handler};
static const OBJECT_CLASS oilfield_sphere_1_class = {&oilfield_sphere_1_factory, &oilfield_sphere_1_handler};
static const OBJECT_CLASS oilfield_pipe_gate_gate_1_class = {&oilfield_pipe_gate_gate_1_factory, &oilfield_pipe_gate_gate_1_handler};
static const OBJECT_CLASS sandfact_sand_fact_class = {&sandfact_sand_fact_factory, &sandfact_sand_fact_handler};
static const OBJECT_CLASS sandfact_m2_elevator_1_class = {&sandfact_m2_elevator_1_factory, &sandfact_m2_elevator_1_handler};
static const OBJECT_CLASS sandfact_m2_conveyor_class = {&sandfact_m2_conveyor_factory, &sandfact_m2_conveyor_handler};
static const OBJECT_CLASS sandfact_factory_1_class = {&sandfact_factory_1_factory, &sandfact_factory_1_handler};
static const OBJECT_CLASS sandfact_factory_door_class = {&sandfact_factory_door_factory, &sandfact_factory_door_handler};
static const OBJECT_CLASS scrtbase_scrt_base_class = {&scrtbase_scrt_base_factory, &scrtbase_scrt_base_handler};
static const OBJECT_CLASS scrtbase_radar_1_class = {&scrtbase_radar_1_factory, &scrtbase_radar_1_handler};
static const OBJECT_CLASS scrtbase_fence_left_class = {&scrtbase_fence_left_factory, &scrtbase_fence_left_handler};
static const OBJECT_CLASS scrtbase_turret_1_class = {&scrtbase_turret_1_factory, &scrtbase_turret_1_handler};
static const OBJECT_CLASS scrtbase_m_silo_class = {&scrtbase_m_silo_factory, &scrtbase_m_silo_handler};
static const OBJECT_CLASS scrtbase_hq_1_class = {&scrtbase_hq_1_factory, &scrtbase_hq_1_handler};
static const OBJECT_CLASS scrtbase_aurora_1_class = {&scrtbase_aurora_1_factory, &scrtbase_aurora_1_handler};
static const OBJECT_CLASS scrtbase_catwalk_1_class = {&scrtbase_catwalk_1_factory, &scrtbase_catwalk_1_handler};
static const OBJECT_CLASS scrtbase_proto_saucer_class = {&scrtbase_proto_saucer_factory, &scrtbase_proto_saucer_handler};
static const OBJECT_CLASS skiresrt_snow_flake_class = {&ski_snow_factory, &ski_snow_handler};
static const OBJECT_CLASS skiresrt_ski_resrt_class = {&skiresrt_ski_resrt_factory, &skiresrt_ski_resrt_handler};
static const OBJECT_CLASS skiresrt_gondola_1_class = {&skiresrt_gondola_1_factory, &skiresrt_gondola_1_handler};
static const OBJECT_CLASS skiresrt_liftpole_1_class = {&skiresrt_liftpole_1_factory, &skiresrt_liftpole_1_handler};
static const OBJECT_CLASS skiresrt_liftstation_1_class = {&skiresrt_liftstation_1_factory, &skiresrt_liftstation_1_handler};
static const OBJECT_CLASS skiresrt_snow_mach_1_class = {&skiresrt_snow_mach_1_factory, &skiresrt_snow_mach_1_handler};
static const OBJECT_CLASS skiresrt_stairs_1_class = {&skiresrt_stairs_1_factory, &skiresrt_stairs_1_handler};
static const OBJECT_CLASS skiresrt_ball_1_class = {&skiresrt_ball_1_factory, &skiresrt_ball_1_handler};
static const OBJECT_CLASS skiresrt_pine3_1_class = {&skiresrt_pine3_1_factory, &skiresrt_pine3_1_handler};
static const OBJECT_CLASS vallyfrm_splash_s_r_class = {&vallyfrm_splash_s_r_factory, &vallyfrm_splash_s_r_handler};
static const OBJECT_CLASS vallyfrm_vally_frm_class = {&vallyfrm_vally_frm_factory, &vallyfrm_vally_frm_handler};
static const OBJECT_CLASS vallyfrm_windmill_1_class = {&vallyfrm_windmill_1_factory, &vallyfrm_windmill_1_handler};
static const OBJECT_CLASS vallyfrm_silo_1_class = {&vallyfrm_silo_1_factory, &vallyfrm_silo_1_handler};
static const OBJECT_CLASS vallyfrm_w_wave_class = {&vallyfrm_w_wave_factory, &vallyfrm_w_wave_handler};
static const OBJECT_CLASS vallyfrm_pump_1_class = {&vallyfrm_pump_1_factory, &vallyfrm_pump_1_handler};
static const OBJECT_CLASS wildwest_wild_west_class = {&wildwest_wild_west_factory, &wildwest_wild_west_handler};
static const OBJECT_CLASS wildwest_shack_1_class = {&wildwest_shack_1_factory, &wildwest_shack_1_handler};
static const OBJECT_CLASS wildwest_t_bridge_1_class = {&wildwest_t_bridge_1_factory, &wildwest_t_bridge_1_handler};
static const OBJECT_CLASS wildwest_m1_warehouse_1_class = {&wildwest_m1_warehouse_1_factory, &wildwest_m1_warehouse_1_handler};
static const OBJECT_CLASS wildwest_bonfire_1_class = {&wildwest_bonfire_1_factory, &wildwest_bonfire_1_handler};
static const OBJECT_CLASS wildwest_gallow_1_class = {&wildwest_gallow_1_factory, &wildwest_gallow_1_handler};
static const OBJECT_CLASS wildwest_m1train_engine_1_class = {&wildwest_m1train_engine_1_factory, &wildwest_m1train_engine_1_handler};
static const OBJECT_CLASS wildwest_m1train_coalcar_1_class = {&wildwest_m1train_coalcar_1_factory, &wildwest_m1train_coalcar_1_handler};
static const OBJECT_CLASS wildwest_m1train_flatbed_1_class = {&wildwest_m1train_flatbed_1_factory, &wildwest_m1train_flatbed_1_handler};
static const OBJECT_CLASS wildwest_dust_devil_class = {&wildwest_dust_devil_factory, &wildwest_dust_devil_handler};
static const OBJECT_CLASS wildwest_tumbleweed_1_class = {&wildwest_tumbleweed_1_factory, &wildwest_tumbleweed_1_handler};

static const OBJECT_CLASS_NAME main_names[] = {
    {"SunLensFlare",     &main_sun_lens_flare_class   },
    {"saucer_1",         &main_saucer_1_class         },
    {"PU_WeaponUpgrade", &main_pu_weapon_upgrade_class},
    {"PU_RadarJammer",   &main_pu_weapon_upgrade_class},
    {"PU_Shield",        &main_pu_weapon_upgrade_class},
    {"PU_Health",        &main_pu_weapon_upgrade_class},
    {"I_RocktL",         &main_pu_weapon_upgrade_class},
    {"I_MisslL",         &main_pu_weapon_upgrade_class},
    {"I_Cannon",         &main_pu_weapon_upgrade_class},
    {"I_Mortar",         &main_pu_weapon_upgrade_class},
    {"I_MineDr",         &main_pu_weapon_upgrade_class},
    {"I_Special",        &main_pu_weapon_upgrade_class},
    {"I_Surprise",       &main_pu_weapon_upgrade_class},
};

const OBJECT_CLASS_TABLE object_main_classes = {main_names, sizeof(main_names) / sizeof(*main_names)};

static const OBJECT_CLASS_NAME airgrave_names[] = {
    {"AirGrave",        &airgrave_air_grave_class      },
    {"Crane_1",         &airgrave_crane_1_class        },
    {"b17_1",           &airgrave_b17_1_class          },
    {"control_tower_1", &airgrave_control_tower_1_class},
};

static const OBJECT_CLASS_TABLE airgrave_classes = {airgrave_names, sizeof(airgrave_names) / sizeof(*airgrave_names)};

static const OBJECT_CLASS_NAME canynlnd_names[] = {
    {"CanynLnd",   &canynlnd_canyn_lnd_class },
    {"boulder_L",  &canynlnd_boulder_l_class },
    {"BeamUp",     &canynlnd_beam_up_class   },
    {"overpass_1", &canynlnd_overpass_1_class},
    {"bridge_1",   &canynlnd_overpass_1_class},
};

static const OBJECT_CLASS_TABLE canynlnd_classes = {canynlnd_names, sizeof(canynlnd_names) / sizeof(*canynlnd_names)};

static const OBJECT_CLASS_NAME casnocty_names[] = {
    {"BurgerS_1",     &casnocty_burger_s_1_class   },
    {"palm1_1",       &casnocty_palm1_1_class      },
    {"Burger_sign_1", &casnocty_burger_sign_1_class},
    {"manhole_1",     &casnocty_manhole_1_class    },
    {"blimp_1",       &casnocty_blimp_1_class      },
    {"SplashS_R",     &casnocty_splash_s_r_class   },
    {"water_1",       &casnocty_water_1_class      },
    {"pelicana_1",    &casnocty_pelicana_1_class   },
    {"saharan_1",     &casnocty_pelicana_1_class   },
};

static const OBJECT_CLASS_TABLE casnocty_classes = {casnocty_names, sizeof(casnocty_names) / sizeof(*casnocty_names)};

static const OBJECT_CLASS_NAME hoovrdam_names[] = {
    {"SplashS_R",           &hoovrdam_splash_s_r_class     },
    {"Rain",                &hoovrdam_rain_class           },
    {"HoovrDam",            &hoovrdam_hoovr_dam_class      },
    {"parking_meter_1",     &hoovrdam_parking_meter_1_class},
    {"ArchTransf",          &hoovrdam_arch_transf_class    },
    {"transformer_1",       &hoovrdam_transformer_1_class  },
    {"tranformer_casing_1", &hoovrdam_transformer_1_class  },
    {"PowePlant_L",         &hoovrdam_powe_plant_l_class   },
    {"PowePlant_R",         &hoovrdam_powe_plant_l_class   },
    {"Dam_Lever",           &hoovrdam_dam_lever_class      },
    {"PipeOut_1",           &hoovrdam_pipe_out_1_class     },
    {"barracade_lg_1",      &hoovrdam_barracade_lg_1_class },
    {"Catwalk_1",           &hoovrdam_catwalk_1_class      },
};

static const OBJECT_CLASS_TABLE hoovrdam_classes = {hoovrdam_names, sizeof(hoovrdam_names) / sizeof(*hoovrdam_names)};

static const OBJECT_CLASS_NAME oilfield_names[] = {
    {"OilField",        &oilfield_oil_field_class       },
    {"rig_1",           &oilfield_rig_1_class           },
    {"pipe_end_1",      &oilfield_pipe_end_1_class      },
    {"OilPump_1",       &oilfield_oil_pump_1_class      },
    {"sphere_1",        &oilfield_sphere_1_class        },
    {"pipe_gateGATE_1", &oilfield_pipe_gate_gate_1_class},
};

static const OBJECT_CLASS_TABLE oilfield_classes = {oilfield_names, sizeof(oilfield_names) / sizeof(*oilfield_names)};

static const OBJECT_CLASS_NAME sandfact_names[] = {
    {"SandFact",      &sandfact_sand_fact_class    },
    {"M2_elevator_1", &sandfact_m2_elevator_1_class},
    {"M2_Conveyor",   &sandfact_m2_conveyor_class  },
    {"factory_1",     &sandfact_factory_1_class    },
    {"factory_door",  &sandfact_factory_door_class },
};

static const OBJECT_CLASS_TABLE sandfact_classes = {sandfact_names, sizeof(sandfact_names) / sizeof(*sandfact_names)};

static const OBJECT_CLASS_NAME scrtbase_names[] = {
    {"ScrtBase",    &scrtbase_scrt_base_class   },
    {"radar_1",     &scrtbase_radar_1_class     },
    {"fence_left",  &scrtbase_fence_left_class  },
    {"fence_right", &scrtbase_fence_left_class  },
    {"turret_1",    &scrtbase_turret_1_class    },
    {"MSilo",       &scrtbase_m_silo_class      },
    {"hq_1",        &scrtbase_hq_1_class        },
    {"aurora_1",    &scrtbase_aurora_1_class    },
    {"catwalk_1",   &scrtbase_catwalk_1_class   },
    {"protoSaucer", &scrtbase_proto_saucer_class},
};

static const OBJECT_CLASS_TABLE scrtbase_classes = {scrtbase_names, sizeof(scrtbase_names) / sizeof(*scrtbase_names)};

static const OBJECT_CLASS_NAME skiresrt_names[] = {
    {"SnowFlake",     &skiresrt_snow_flake_class   },
    {"SkiResrt",      &skiresrt_ski_resrt_class    },
    {"gondola_1",     &skiresrt_gondola_1_class    },
    {"liftpole_1",    &skiresrt_liftpole_1_class   },
    {"liftstation_1", &skiresrt_liftstation_1_class},
    {"snow_mach_1",   &skiresrt_snow_mach_1_class  },
    {"stairs_1",      &skiresrt_stairs_1_class     },
    {"Ball_1",        &skiresrt_ball_1_class       },
    {"Ball_2",        &skiresrt_ball_1_class       },
    {"pine3_1",       &skiresrt_pine3_1_class      },
};

static const OBJECT_CLASS_TABLE skiresrt_classes = {skiresrt_names, sizeof(skiresrt_names) / sizeof(*skiresrt_names)};

static const OBJECT_CLASS_NAME vallyfrm_names[] = {
    {"SplashS_R",  &vallyfrm_splash_s_r_class},
    {"VallyFrm",   &vallyfrm_vally_frm_class },
    {"Windmill_1", &vallyfrm_windmill_1_class},
    {"silo_1",     &vallyfrm_silo_1_class    },
    {"WWave",      &vallyfrm_w_wave_class    },
    {"pump_1",     &vallyfrm_pump_1_class    },
};

static const OBJECT_CLASS_TABLE vallyfrm_classes = {vallyfrm_names, sizeof(vallyfrm_names) / sizeof(*vallyfrm_names)};

static const OBJECT_CLASS_NAME wildwest_names[] = {
    {"WildWest",          &wildwest_wild_west_class        },
    {"Shack_1",           &wildwest_shack_1_class          },
    {"TBridge_1",         &wildwest_t_bridge_1_class       },
    {"M1_warehouse_1",    &wildwest_m1_warehouse_1_class   },
    {"bonfire_1",         &wildwest_bonfire_1_class        },
    {"Gallow_1",          &wildwest_gallow_1_class         },
    {"hotel_1",           &wildwest_gallow_1_class         },
    {"M1depot_1",         &wildwest_gallow_1_class         },
    {"M1train_engine_1",  &wildwest_m1train_engine_1_class },
    {"M1train_coalcar_1", &wildwest_m1train_coalcar_1_class},
    {"M1train_flatbed_1", &wildwest_m1train_flatbed_1_class},
    {"dustDevil",         &wildwest_dust_devil_class       },
    {"tumbleweed_1",      &wildwest_tumbleweed_1_class     },
};

static const OBJECT_CLASS_TABLE wildwest_classes = {wildwest_names, sizeof(wildwest_names) / sizeof(*wildwest_names)};

const OBJECT_CLASS *object_class_find(const OBJECT_CLASS_TABLE *table, const char *name)
{
    uint32 idx;
    if (table == NULL)
        return NULL;
    for (idx = 0; idx < table->count; ++idx)
    {
        if (strcmp(table->entries[idx].name, name) == 0)
            return table->entries[idx].object_class;
    }
    return NULL;
}

static uint32 object_class_file_equal(const char *actual, const char *expected)
{
    uint8 ch;
    do
    {
        ch = *actual++;
        if (ch >= 'A' && ch <= 'Z')
            ch += 'a' - 'A';
        if (ch != (uint8)*expected++)
            return 0;
    } while (ch != 0);
    return 1;
}

const OBJECT_CLASS_TABLE *object_class_table_for_level(const char *path)
{
    const char *name = path, *cursor;
    uint32 idx;

    static const struct
    {
        const char *name;
        const OBJECT_CLASS_TABLE *table;
    } levels[] = {
        {"airgrave.dll", &airgrave_classes},
        {"canynlnd.dll", &canynlnd_classes},
        {"casnocty.dll", &casnocty_classes},
        {"hoovrdam.dll", &hoovrdam_classes},
        {"oilfield.dll", &oilfield_classes},
        {"sandfact.dll", &sandfact_classes},
        {"scrtbase.dll", &scrtbase_classes},
        {"skiresrt.dll", &skiresrt_classes},
        {"vallyfrm.dll", &vallyfrm_classes},
        {"wildwest.dll", &wildwest_classes},
    };

    if (path == NULL)
        return NULL;
    for (cursor = path; *cursor != 0; ++cursor)
    {
        if (*cursor == '/' || *cursor == '\\')
            name = cursor + 1;
    }
    for (idx = 0; idx < sizeof(levels) / sizeof(*levels); ++idx)
    {
        if (object_class_file_equal(name, levels[idx].name))
            return levels[idx].table;
    }
    return NULL;
}

static sint32 object_model_flags_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    if (object->factory == &canynlnd_overpass_1_factory)
    {
        FUNCTION_MARKER(0x00001274, "CANYNLND.DLL");
    }
    else if (object->factory == &casnocty_burger_s_1_factory)
    {
        FUNCTION_MARKER(0x0000013C, "CASNOCTY.DLL");
    }
    else if (object->factory == &hoovrdam_catwalk_1_factory)
    {
        FUNCTION_MARKER(0x00001B5C, "HOOVRDAM.DLL");
    }
    else if (object->factory == &wildwest_m1_warehouse_1_factory)
    {
        FUNCTION_MARKER(0x000004A0, "WILDWEST.DLL");
    }
    if (mode == 1)
    {
        XASSERT(object->model != NULL);
        object->model->render_flags = 20;
        object->handler = &object_default_handler;
    }
    return 0;
}

const OBJECT_FACTORY canynlnd_overpass_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER canynlnd_overpass_1_handler = {object_model_flags_callback};
const OBJECT_FACTORY casnocty_burger_s_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER casnocty_burger_s_1_handler = {object_model_flags_callback};
const OBJECT_FACTORY hoovrdam_catwalk_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER hoovrdam_catwalk_1_handler = {object_model_flags_callback};
const OBJECT_FACTORY wildwest_m1_warehouse_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER wildwest_m1_warehouse_1_handler = {object_model_flags_callback};

uint32 object_apply_force(RIGID_OBJECT *object, const sint32 *vel, const sint32 *point)
{
    FUNCTION_MARKER(0x800176F8, "SLUS_005.10");
    SVECTOR3 torque;
    uint32 result;
    object->vel.x += vel[0];
    object->vel.y += vel[1];
    object->vel.z += vel[2];
    xport_gte_write_control(0, (point[0] - object->object.pos.x) >> 3);
    xport_gte_write_control(2, (point[1] - object->object.pos.y) >> 3);
    xport_gte_write_control(4, (point[2] - object->object.pos.z) >> 3);
    xport_gte_write_data(9, vel[0] >> 3);
    xport_gte_write_data(10, vel[1] >> 3);
    xport_gte_write_data(11, vel[2] >> 3);
    xport_gte_execute(0x0178000C);
    torque.x = xport_gte_read_data(25);
    torque.y = xport_gte_read_data(26);
    torque.z = xport_gte_read_data(27);
    matrix_inverse_rotate_short(&object->object.matrix, torque.v);
    object->angular_vel.x += torque.x * object->inverse_inertia.x / 128;
    object->angular_vel.y += torque.y * object->inverse_inertia.y / 128;
    result = object->angular_vel.z;
    result += torque.z * object->inverse_inertia.z / 128;
    object->angular_vel.z = result;
    return result;
}

#if USE_NET
void object_inherit_credit(OBJECT *object, const OBJECT *source)
{
    object->net_owner = source != NULL ? source->net_owner : 0;
    object->net_token = source != NULL ? source->net_token : 0;
}
#endif
