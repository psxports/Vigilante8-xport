#include <stdlib.h>

#include "game.h"
#include "object_animation.h"
#include "object_lifecycle.h"
#include "game_diagnostics.h"

OBJECT *object_create_factory(const OBJECT_FACTORY *factory, RESOURCE *resource, uint32 idx, uint32 flags)
{
    OBJECT *object;
    const OBJECT_TYPE *type;
    FUNCTION_MARKER(0x80021B80u, "SLUS_005.10");
    if (factory != NULL && factory->create != NULL)
    {
        object = factory->create(resource, idx & 0xFFFFu);
        if (object != NULL)
        {
            object->factory = factory;
            return object;
        }
    }
    type = factory != NULL ? factory->type : &object_base_type;
    XASSERT(type != NULL);
    if (type == NULL)
        game_fatal("Missing native object factory type");
    if (resource != NULL)
        object = object_create_hierarchy(resource, idx & 0xFFFFu, type, flags);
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
    SVECTOR rotation;
    FUNCTION_MARKER(0x8001D708u, "SLUS_005.10");
    node->transform.t[0] = node->pos.x;
    node->transform.t[1] = node->pos.y;
    node->transform.t[2] = node->pos.z;
    rotation.vx = node->rotation.x;
    rotation.vy = node->rotation.y;
    rotation.vz = node->rotation.z;
    rotation.pad = 0;
    (void)RotMatrixYXZ(&rotation, &node->transform.sdk);
    return &node->transform.sdk;
}

uint32 object_update_extent(OBJECT *node)
{
    MODEL *model;
    OBJECT *child;
    VECTOR3 pos;
    uint32 maximum, shift, extent, result, len;
    FUNCTION_MARKER(0x8001DC1Cu, "SLUS_005.10");
    model = node->model;
    maximum = 0u;
    if (model != NULL)
    {
        shift = model->scale;
        extent = model->radius;
        maximum = extent << ((16u - shift) & 31u);
    }
    child = node->child;
    while (child != NULL)
    {
        result = object_update_extent(child);
        pos.v[0] = child->transform.t[0];
        pos.v[1] = child->transform.t[1];
        pos.v[2] = child->transform.t[2];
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
    matrix = &object->transform.sdk;
    while ((parent = object_parent(object)) != NULL)
    {
        CompMatrixLV(&parent->transform.sdk, (MATRIX *)matrix, &composed_world_matrix);
        object = parent;
        matrix = &composed_world_matrix;
    }
    return matrix;
}

OBJECT *object_create_hierarchy(RESOURCE *resource, uint32 idx, const OBJECT_TYPE *type, uint32 flags)
{
    sint32 signed_kind;
    uint32 kind;
    uint32 val;
    OBJECT *node, *child;
    const OBJECT_TEMPLATE *desc;
    FUNCTION_MARKER(0x8001AC44u, "SLUS_005.10");
    idx &= 65535u;
    if (idx >= resource->template_count)
        game_fatal("Invalid object template index");
    desc = &resource->templates[idx];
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
            return object_create_hierarchy(resource, val, &object_base_type, flags);
        }
    }
    node = object_create_template(resource, desc, type);
    node->template_idx = idx;
    node->id = desc->id;
    if ((flags & 8u) != 0u)
        node->animation = resource_animation_stream(resource, idx);
    else
    {
        node->animation.data = NULL;
        node->animation.bytes = 0u;
    }
    node->anim_tick = game_clock.anim_tick;
    if ((flags & 1u) != 0u)
    {
        val = desc->next;
        if (val != 65535u)
        {
            val = desc->next;
            child = object_create_hierarchy(resource, val, &object_base_type, flags);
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
            child = object_create_hierarchy(resource, val, &object_base_type, flags | 1u);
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

OBJECT *object_create_template(RESOURCE *resource, const OBJECT_TEMPLATE *desc, const OBJECT_TYPE *type)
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
    node->rotation = desc->rotation;
    node->pos.x = desc->pos.v[0];
    node->pos.y = desc->pos.v[1];
    node->pos.z = desc->pos.v[2];
    node->resource = resource;
    signed_kind = (((sint16)desc->model));
    kind = desc->model;
    if (signed_kind >= 0)
        node->model = model_create(resource, kind & 2047u);
    halfword = (desc->col_shape);
    if ((sint32)halfword >= 0)
    {
        if (halfword >= resource->col_shape_count)
            game_fatal("Invalid object collision shape index");
        node->shape = resource->col_shapes[halfword];
    }
    (void)object_update_matrix(node);
    return node;
}

uint32 object_append_child(OBJECT *parent, OBJECT *child)
{
    OBJECT *node, *next;
    FUNCTION_MARKER(0x8001D4F0u, "SLUS_005.10");
    node = parent->child;
    if (node == NULL)
    {
        parent->child = child;
        child->back = parent;
        return 0u;
    }
    next = node->next;
    while (next != NULL)
    {
        node = node->next;
        next = node->next;
    }
    node->next = child;
    child->back = node;
    return 0u;
}

uint32 object_attach_template(OBJECT *parent, const OBJECT_TEMPLATE *desc, OBJECT *node)
{
    FUNCTION_MARKER(0x8001B2FCu, "SLUS_005.10");
    node->rotation = desc->rotation;
    node->pos.x = desc->pos.v[0];
    node->pos.y = desc->pos.v[1];
    node->pos.z = desc->pos.v[2];
    (void)object_update_matrix(node);
    return object_append_child(parent, node);
}

OBJECT *object_allocate(const OBJECT_TYPE *type)
{
    OBJECT *object;
    FUNCTION_MARKER(0x8001D470u, "SLUS_005.10");
    XASSERT(type != NULL && type->size >= sizeof(*object));
    if (type == NULL || type->size < sizeof(*object))
        game_fatal("Invalid native object type");
    object = calloc(1, type->size);
    if (object == NULL)
        game_fatal("Cannot allocate object");
    object->type = type;
    return object;
}

static uint32 object_borrow_depth;
static OBJECT *object_release_first, *object_release_last;

void object_borrow_begin(void)
{
    XASSERT(object_borrow_depth != 0xFFFFFFFFu);
    if (object_borrow_depth == 0xFFFFFFFFu)
        game_fatal("Object borrow depth overflow");
    ++object_borrow_depth;
}

void object_borrow_end(void)
{
    OBJECT *object;
    XASSERT(object_borrow_depth != 0u);
    if (object_borrow_depth == 0u)
        game_fatal("Unbalanced object borrow scope");
    if (--object_borrow_depth != 0u)
        return;
    while ((object = object_release_first) != NULL)
    {
        object_release_first = object->release_next;
        if (object_release_first == NULL)
            object_release_last = NULL;
        while (object->references != NULL)
            object_ref_clear(object->references);
        while (object->owned_references != NULL)
            object_ref_clear(object->owned_references);
        free(object);
    }
}

static void object_release_storage(OBJECT *object)
{
    XASSERT(object->release_queued == 0u);
    if (object->release_queued != 0u)
        game_fatal("Object storage already retired");
    if (object_borrow_depth == 0u)
    {
        free(object);
        return;
    }
    object->release_queued = 1u;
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
    if (object->release_queued != 0u)
        game_fatal("Object payload already released");
    XASSERT(type != NULL && type->size >= sizeof(*object));
    if (type == NULL || type->size < sizeof(*object))
        game_fatal("Missing object allocation type");
    while (object->references != NULL)
        object_ref_clear(object->references);
    if (object_borrow_depth == 0u)
        while (object->owned_references != NULL)
            object_ref_clear(object->owned_references);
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
    FUNCTION_MARKER(0x8001D490u, "SLUS_005.10");
    model = object->lod_model;
    if (model != NULL)
        model_destroy(model);
    if ((object->flags & 8u) != 0u)
        ground_model_destroy(object->attachment.ground);
    object_destroy_tree(object);
}

void object_destroy_tree(OBJECT *node)
{
    OBJECT *saved;
    MODEL *model;
    FUNCTION_MARKER(0x8001AF48u, "SLUS_005.10");
    while (node != NULL)
    {
        object_release_payload(node);
        model = node->model;
        model_destroy(model);
        saved = node;
        object_destroy_tree(node->child);
        node = node->next;
        object_release_storage(saved);
    }
}

void object_free_active_tree(OBJECT *object)
{
    OBJECT *cur;
    FUNCTION_MARKER(0x800204DCu, "SLUS_005.10");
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
    FUNCTION_MARKER(0x80020540u, "SLUS_005.10");
    model = object->lod_model;
    if (model != NULL)
        model_destroy(model);
    if ((object->flags & 8u) != 0u)
        ground_model_destroy(object->attachment.ground);
    object_free_active_tree(object);
}

void object_free_node(OBJECT_NODE *node)
{
    OBJECT *object;
    FUNCTION_MARKER(0x800205A0u, "SLUS_005.10");
    if (node == NULL)
        return;
    object = node->object;
    object_node_recycle(node);
    object_free_active(object);
}

uint32 object_remove_registered(OBJECT *object)
{
    OBJECT_NODE *node;
    FUNCTION_MARKER(0x800205F8u, "SLUS_005.10");
    node = object_find_registered_node(object);
    if (node == 0u)
        return 0u;
    object_free_node(node);
    return OBJECT_REMOVE_CONSUMED;
}

OBJECT *object_detach(OBJECT *object)
{
    OBJECT *parent, *sibling, *first_child;
    FUNCTION_MARKER(0x8001D564u, "SLUS_005.10");
    parent = object->back;
    XASSERT(parent != NULL);
    if (parent == NULL)
        game_fatal("Cannot detach unlinked object");
    first_child = parent->child;
    sibling = object->next;
    if (first_child == object)
        parent->child = sibling;
    else
        parent->next = sibling;
    if (sibling != NULL)
        sibling->back = parent;
    object->next = NULL;
    object->back = NULL;
    return object;
}

OBJECT *object_parent(const OBJECT *object)
{
    FUNCTION_MARKER(0x8001D5A0u, "SLUS_005.10");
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
    FUNCTION_MARKER(0x800202F4u, "SLUS_005.10");
    if ((object->flags & 4u) != 0u)
        (void)object_list_add(&object_animated, object);
    if ((object->flags & 0x80u) != 0u)
        (void)object_list_add(&object_updating, object);
    return object_list_add(&object_active, object);
}

OBJECT_NODE *object_activate(OBJECT *object)
{
    const OBJECT_HANDLER *callback;
    sint32 result;
    FUNCTION_MARKER(0x8002036Cu, "SLUS_005.10");
    (void)object_update_matrix(object);
    (void)object_update_extent(object);
    callback = object->handler;
    result = object_event(callback, object, 1u, NULL);
    if (result < 0)
        return NULL;
    if ((object->flags & 8u) != 0u && object->attachment.ground == NULL)
        object_attach_standard_effect(object);
    return object_register(object);
}

OBJECT *object_deactivate(OBJECT *object)
{
    const OBJECT_HANDLER *callback = object->handler;
    FUNCTION_MARKER(0x800203FCu, "SLUS_005.10");
    (void)object_event(callback, object, 4, NULL);
    if ((object->flags & 0x80) != 0)
        (void)object_list_remove(&object_updating, object);
    if ((object->flags & 4) != 0)
        (void)object_list_remove(&object_animated, object);
    if ((object->flags & 1) != 0)
        (void)object_list_remove(&object_scheduled, object);
    return object;
}

OBJECT_NODE *object_enable_updates(OBJECT *object)
{
    FUNCTION_MARKER(0x80020744u, "SLUS_005.10");
    object->flags |= 0x80u;
    return object_list_add(&object_updating, object);
}

OBJECT_NODE *object_enable_animation(OBJECT *object)
{
    FUNCTION_MARKER(0x800207C4u, "SLUS_005.10");
    object->flags |= 4u;
    return object_list_add(&object_animated, object);
}

uint32 object_disable_animation(OBJECT *object)
{
    uint32 flags;
    FUNCTION_MARKER(0x800207F8u, "SLUS_005.10");
    flags = object->flags;
    if ((flags & 4) == 0)
        return 0;
    object->flags = flags & ~4u;
    return object_list_remove(&object_animated, object);
}

uint32 object_cancel_schedule(OBJECT *object)
{
    uint32 flags;
    FUNCTION_MARKER(0x80020844u, "SLUS_005.10");
    flags = object->flags;
    if ((flags & 1) == 0)
        return 0;
    object->flags = flags & ~1u;
    return object_list_remove(&object_scheduled, object);
}

static uint32 object_release_on_animation_end(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x8003E80Cu, "SLUS_005.10");
    if (mode != 5)
        return 0;
    if (object->back != NULL)
        object_free_active_tree(object_detach(object));
    else
        object_remove_registered(object);
    return 0xFFFFFFFFu;
}

static uint32 object_destroy_on_animation_end(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x8004042Cu, "SLUS_005.10");
    if (mode != 5u)
        return 0u;
    (void)object_detach(object);
    object_destroy_tree(object);
    return 0xFFFFFFFFu;
}

static uint32 object_stop_parent_animation_on_end(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x8003E868u, "SLUS_005.10");
    if (mode != 5)
        return 0;
    object_disable_animation(object->back);
    return 0xFFFFFFFFu;
}

OBJECT *object_retarget_hierarchy(OBJECT *object, RESOURCE *resource, uint32 idx, uint32 flags)
{
    const OBJECT_TEMPLATE *part;
    OBJECT *child;
    sint32 shape_idx;
    FUNCTION_MARKER(0x8001ADD0u, "SLUS_005.10");
    idx &= 0xFFFFu;
    if (idx >= resource->template_count)
        game_fatal("Invalid object retarget template");
    part = &resource->templates[idx];
    if ((sint16)part->model >= 0)
        object->model = model_create(resource, part->model & 0x7FFu);
    else
        object->model = NULL;
    shape_idx = part->col_shape;
    object->shape = (COLLISION_VIEW){0};
    if (shape_idx >= 0)
    {
        if ((uint32)shape_idx >= resource->col_shape_count)
            game_fatal("Invalid object retarget collision shape");
        object->shape = resource->col_shapes[shape_idx];
    }
    object->resource = resource;
    object->template_idx = idx;
    if ((flags & 8u) != 0)
        object->animation = resource_animation_stream(resource, idx);
    else
        object->animation = (RESOURCE_DATA){0};
    object->anim_tick = game_clock.anim_tick;
    if ((flags & 1u) != 0 && part->next != 0xFFFFu)
    {
        child = object_create_hierarchy(resource, part->next, &object_base_type, flags);
        object->next = child;
        if (child != NULL)
            child->back = object;
    }
    else
        object->next = NULL;
    if ((flags & 2u) == 0 && part->child != 0xFFFFu)
    {
        child = object_create_hierarchy(resource, part->child, &object_base_type, flags | 1u);
        object->child = child;
        if (child != NULL)
            child->back = object;
    }
    else
        object->child = NULL;
    object->back = NULL;
    return object;
}

uint32 object_replace_geometry(OBJECT *object, RESOURCE *resource, uint32 idx, OBJECT *effects)
{
    uint32 flags, x, y, z, stamped = 0, stamp;
    const OBJECT_TEMPLATE *desc;
    OBJECT *effect;
    sint32 shape_idx;
    FUNCTION_MARKER(0x8003F89Cu, "SLUS_005.10");
    idx &= 0xFFFFu;
    if (idx >= resource->template_count)
        game_fatal("Invalid geometry template");
    flags = object->flags;
    desc = &resource->templates[idx];
    if ((flags & 4) != 0)
        object_disable_animation(object);
    model_destroy(object->model);
    object_free_active_tree(object->child);
    if (object->lod_model != NULL)
    {
        model_destroy(object->lod_model);
        object->lod_model = NULL;
        object->lod_distance = 0;
    }
    matrix_transform_long(&object->transform.sdk, desc->pos.v, object->pos.v);
    x = object->pos.x;
    y = object->pos.y;
    z = object->pos.z;
    object->transform.t[0] = x;
    object->transform.t[1] = y;
    object->transform.t[2] = z;
    if (desc->model <= 0xFFFDu)
        object->model = model_create(resource, desc->model & 0xFFu);
    else
        object->model = NULL;
    object->animation = (RESOURCE_DATA){0};
    object->template_idx = idx;
    object->child = effects;
    if (effects != NULL)
        effects->back = object;
    shape_idx = desc->col_shape;
    object->shape = (COLLISION_VIEW){0};
    if (shape_idx >= 0)
    {
        if ((uint32)shape_idx >= resource->col_shape_count)
            game_fatal("Invalid geometry collision shape");
        object->shape = resource->col_shapes[shape_idx];
    }
    if (object_update_col_flags(object) == 0)
        object->flags |= 0x20u;
    effect = effects;
    if (effect != NULL)
    {
        stamp = game_clock.anim_tick;
        do
        {
            if (effect->animation.data != NULL)
            {
                effect->anim_tick = stamp;
                stamped = 1;
            }
            effect = effect->next;
        } while (effect != NULL);
    }
    if (stamped != 0)
        object_enable_animation(object);
    object->flags &= 0xFFFF7FFFu;
    return object_update_extent(object);
}

void object_create_ground_model(OBJECT *object, MODEL *model)
{
    uint32 opcode, i, first_prim = 1u;
    GROUND_MODEL *result;
    const COLLISION_SHAPE *rec;
    const COLLISION_BOUNDS *box;
    COLLISION_BOUNDS bounds = {{0}, {0}};
    uint32 a, b, c, d;
    sint32 val, bound, x, z;
    FUNCTION_MARKER(0x8003E598u, "SLUS_005.10");
    rec = object->shape.recs;
    if (rec == NULL)
    {
        return;
    }
    opcode = rec->kind;
    while (opcode != 0u)
    {
        opcode = rec->kind;
        if (opcode == 1u)
        {
            box = &((const COLLISION_BOX *)rec)->bounds;
            if (first_prim != 0u)
            {
                a = box->lower.x;
                b = box->lower.y;
                c = box->lower.z;
                d = box->upper.x;
                bounds.lower.x = a;
                bounds.lower.y = b;
                bounds.lower.z = c;
                bounds.upper.x = d;
                a = box->upper.y;
                b = box->upper.z;
                bounds.upper.y = a;
                bounds.upper.z = b;
                first_prim = 0u;
            }
            else
            {
                for (i = 0u; i < 6u; ++i)
                {
                    sint32 *extent = i < 3u ? &bounds.lower.v[i] : &bounds.upper.v[i - 3u];
                    val = i < 3u ? box->lower.v[i] : box->upper.v[i - 3u];
                    bound = *extent;
                    if (i < 3u ? val < bound : bound < val)
                        *extent = val;
                }
            }
            rec = (const COLLISION_SHAPE *)((const COLLISION_BOX *)rec + 1);
            opcode = rec->kind;
        }
        else if (opcode == 2u)
        {
            rec = (const COLLISION_SHAPE *)((const COLLISION_PLANE *)(rec + 1) + rec->count);
            opcode = rec->kind;
        }
    }
    x = bounds.upper.x;
    z = bounds.upper.z;
    result = ground_model_create(model, x, z);
    object->attachment.ground = result;
}

void object_create_unit_ground_model(OBJECT *object, MODEL *model)
{
    GROUND_MODEL *result;
    FUNCTION_MARKER(0x8003E564, "SLUS_005.10");
    result = ground_model_create(model, 65536, 65536);
    object->attachment.ground = result;
}

void object_attach_standard_effect(OBJECT *object)
{
    MODEL *model;
    FUNCTION_MARKER(0x8003E730u, "SLUS_005.10");
    model = model_create_from_table(resource_library[13u], 13u);
    object_create_ground_model(object, model);
}

void object_attach_vehicle_effect(OBJECT *object)
{
    MODEL *model;
    uint32 flags;
    FUNCTION_MARKER(0x8003E76C, "SLUS_005.10");
    model = model_create_from_table(resource_library[13u], 14);
    flags = model->flags;
    model->flags = flags | 8;
    object_create_ground_model(object, model);
}

MATRIX *object_compose_template_matrix(MATRIX *dst, const OBJECT *object, const OBJECT_TEMPLATE *desc, uint32 *template_word)
{
    const MATRIX *parent;
    FUNCTION_MARKER(0x8001D68Cu, "SLUS_005.10");
    parent = object_world_matrix(object);
    object_template_matrix(dst, desc);
    if (template_word != NULL)
        *template_word = (uint32)(uint16)dst->m[1][2] << 16;
    return CompMatrixLV((MATRIX *)parent, dst, dst);
}

uint32 object_look_at(OBJECT *object, uint32 x, uint32 y, uint32 z)
{
    sint32 dx, dy, dz, horizontal, vertical, angle;
    uint32 leading0, leading1, shift, sq;
    FUNCTION_MARKER(0x8003D988, "SLUS_005.10");
    dx = x - object->pos.x;
    dy = y - object->pos.y;
    dz = z - object->pos.z;
    object->rotation.y = ratan2(dx, dz);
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
    sq = dx * (uint32)dx + dz * (uint32)dz;
    horizontal = SquareRoot0(sq);
    vertical = 0u - dy;
    angle = ratan2(vertical, horizontal);
    object->rotation.x = angle;
    return angle;
}

OBJECT *object_clone(const OBJECT *src)
{
    OBJECT *object, *child;
    uint32 health, attributes, flags;
    const OBJECT_FACTORY *factory;
    const OBJECT_HANDLER *callback;
    RESOURCE *asset;
    uint32 kind;
    FUNCTION_MARKER(0x80021C6C, "SLUS_005.10");
    factory = src->factory;
    flags = src->flags;
    asset = src->resource;
    kind = src->template_idx;
    object = object_create_factory(factory, asset, kind, (flags << 1) & 8);
    health = src->health;
    attributes = src->attributes;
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
    object->rotation = src->rotation;
    object->phase = src->phase;
    if (health != 0 || attributes != 0)
    {
        child = object->child;
        object->health = health;
        object->attributes = attributes;
        while (child != NULL)
        {
            child->health = health;
            child = child->next;
        }
    }
    object_update_extent(object);
    object_prepare_lod(object);
    return object;
}

uint32 object_prepare_lod(OBJECT *object)
{
    RESOURCE *asset = object->resource;
    const OBJECT_TEMPLATE *desc;
    uint32 kind, idx, type, val, multiplier;
    FUNCTION_MARKER(0x8001B0C4, "SLUS_005.10");
    if (asset != NULL)
    {
        kind = object->template_idx;
        XASSERT(kind < asset->template_count);
        if (kind >= asset->template_count)
            game_fatal("Invalid LOD parent template");
        idx = asset->templates[kind].child;
        while (idx != 65535)
        {
            XASSERT(idx < asset->template_count);
            if (idx >= asset->template_count)
                game_fatal("Invalid LOD template");
            desc = &asset->templates[idx];
            type = desc->model;
            if ((type & 0xF000) == 0xC000)
            {
                type = desc->model;
                if ((type & 0x800) != 0)
                    object->flags |= 0x1000;
                type = desc->model;
                object->lod_model = model_create(asset, type & 0x7FF);
                val = (uint16)desc->id;
                multiplier = video_state.lod_scale;
                if (val != 0)
                    val <<= 16;
                else
                {
                    uint32 factor = (sint16)game_flow.level_parameters.model_scale;
                    val = object->extent * factor;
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
    uint32 flags;
    FUNCTION_MARKER(0x80020778, "SLUS_005.10");
    flags = object->flags;
    if ((flags & 0x80) == 0)
        return 0;
    object->flags = flags & ~0x80u;
    return object_list_remove(&object_updating, object);
}

const OBJECT_HANDLER object_animation_release_handler = {object_release_on_animation_end};

typedef struct DAMAGE_STAGE_TIMER
{
    OBJECT object;
    OBJECT_REF owner;
} DAMAGE_STAGE_TIMER;

static const OBJECT_TYPE damage_stage_timer_type = {sizeof(DAMAGE_STAGE_TIMER), NULL};

static uint32 object_complete_damage_stage(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    DAMAGE_STAGE_TIMER *timer = (DAMAGE_STAGE_TIMER *)object;
    OBJECT *owner, *effects;
    RESOURCE *resource;
    uint32 idx;
    FUNCTION_MARKER(0x8003FA78, "SLUS_005.10");
    if (mode == 2)
    {
        owner = timer->owner.object;
        resource = object->resource;
        idx = object->template_idx;
        effects = object->child;
        if (owner != NULL)
            object_replace_geometry(owner, resource, idx, effects);
        else
            object_free_active_tree(effects);
        object->child = NULL;
        object_dispose(object);
    }
    return 0;
}

static const OBJECT_HANDLER damage_stage_handler = {object_complete_damage_stage};

static void object_apply_damage_stage(OBJECT *object, RESOURCE *resource, uint32 idx)
{
    MATRIX matrix = {0};
    OBJECT *effects;
    DAMAGE_STAGE_TIMER *timer;
    uint32 lifetime;
    const OBJECT_TEMPLATE *definition;
    FUNCTION_MARKER(0x8003FAC4, "SLUS_005.10");
    idx &= 0xFFFF;
    XASSERT(idx < resource->template_count);
    if (idx >= resource->template_count)
        game_fatal("Invalid damage stage template");
    definition = &resource->templates[idx];
    object_compose_template_matrix(&matrix, object, definition, NULL);
    effects = effect_create_chain(resource, definition->child, &matrix, 1);
    lifetime = (uint16)definition->id;
    if (lifetime == 0xAAAA || lifetime == 0)
    {
        (void)object_replace_geometry(object, resource, idx, effects);
        return;
    }
    timer = (DAMAGE_STAGE_TIMER *)object_allocate(&damage_stage_timer_type);
    timer->object.resource = resource;
    timer->object.template_idx = idx;
    timer->object.handler = &damage_stage_handler;
    object_ref_set(&timer->owner, &timer->object, object);
    timer->object.child = effects;
    object->flags |= 0x8000;
    lifetime = (uint16)definition->id;
    (void)object_schedule(&timer->object, lifetime);
}

uint32 object_advance_damage_stage(OBJECT *object)
{
    uint32 part;
    FUNCTION_MARKER(0x8003FC50, "SLUS_005.10");
    part = object_find_effect_template(object);
    if (part == 0)
        return 0;
    object_apply_damage_stage(object, object->resource, part);
    return 1;
}

uint32 object_update_col_flags(OBJECT *object)
{
    OBJECT *child;
    uint32 result = 0u;
    FUNCTION_MARKER(0x8001EC48, "SLUS_005.10");
    child = object->child;
    while (child != NULL)
    {
        uint32 child_result = object_update_col_flags(child);
        child = child->next;
        result |= child_result;
    }
    if (result != 0u)
        object->flags |= 0x800u;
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
        object = object_parent(object);
    return object;
}

const OBJECT_HANDLER object_animation_destroy_handler = {object_destroy_on_animation_end};

const OBJECT_HANDLER object_parent_animation_end_handler = {object_stop_parent_animation_on_end};

static uint32 object_forward_parent_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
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
    uint32 x, z;
    FUNCTION_MARKER(0x8001D840, "SLUS_005.10");
    height = object_ground_height(object, point, n, NULL);
    x = point[0];
    output->t[1] = height;
    output->t[0] = x;
    z = point[2];
    output->t[2] = z;
    return matrix_from_n(output, n);
}

OBJECT *object_clone_src(uint32 kind)
{
    OBJECT *src;
    FUNCTION_MARKER(0x80021D6C, "SLUS_005.10");
    src = object_list_get_id_first(&object_srcs, kind);
    return src != NULL ? object_clone(src) : NULL;
}
