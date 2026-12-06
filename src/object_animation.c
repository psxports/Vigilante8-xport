#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ski_resort.h"
#include "object_lifecycle.h"
#include "asset_stream.h"
#include "shell_resources.h"
#include "movie.h"
#include "bitmap.h"
#include "psx.h"
#include "xport.h"
#include "game.h"
#include "game_diagnostics.h"
#include "object_animation.h"

uint8 *object_reset_animation(OBJECT *object)
{
    RESOURCE_DATA stream;
    FUNCTION_MARKER(0x8001ABD0u, "SLUS_005.10");
    stream = resource_animation_stream(object->resource, object->template_idx);
    object->animation = stream;
    object->anim_tick = 0;
    return stream.data;
}

uint8 *object_restart_animation(OBJECT *object)
{
    RESOURCE_DATA stream;
    uint32 tick;
    FUNCTION_MARKER(0x8001AC08u, "SLUS_005.10");
    stream = resource_animation_stream(object->resource, object->template_idx);
    tick = game_clock.anim_tick;
    object->animation = stream;
    object->anim_tick = tick;
    return stream.data;
}

static uint32 object_animate_siblings(OBJECT *object, uint32 tick)
{
    OBJECT *next, *child;
    uint32 result;
    FUNCTION_MARKER(0x8001FC38u, "SLUS_005.10");
    tick &= 0xFFFFu;
    do
    {
        result = object->flags;
        next = object->next;
        result &= 4u;
        if (result == 0u)
        {
            result = object_animate(object, tick);
            if ((sint32)result >= 0)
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

uint32 object_animate_tree(OBJECT *object, uint32 time)
{
    uint32 result;
    OBJECT *child;
    uint32 masked_time = time & 0xFFFFu;
    FUNCTION_MARKER(0x8001FCB4u, "SLUS_005.10");
    result = object_animate(object, masked_time);
    if ((sint32)result >= 0)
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
    FUNCTION_MARKER(0x800212C4u, "SLUS_005.10");
    node = object_animated.head.next;
    next = node->next;
    while (next != NULL)
    {
        (void)object_animate_tree(node->object, time & 0xFFFFu);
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

typedef uint8 ANIMATION_LAYOUT_CHECK[sizeof(ANIMATION_KEY) == 4 && sizeof(ANIMATION_MATERIAL) == 4 && sizeof(SVECTOR) == 8 && sizeof(TEMPLATE_ROTATION) == 6 ? 1 : -1];

/* commands are aligned views of the resource-owned ANM buffer */
static uint8 *animation_take(RESOURCE_DATA *stream, uint32 bytes)
{
    uint8 *data = stream->data;
    if (data == NULL || bytes > stream->bytes || ((uintptr)data & 3u) != 0)
        game_fatal("Invalid animation command span");
    stream->data += bytes;
    stream->bytes -= bytes;
    return data;
}

static const ANIMATION_KEY *animation_key(RESOURCE_DATA stream)
{
    return (const ANIMATION_KEY *)animation_take(&stream, sizeof(ANIMATION_KEY));
}

static RESOURCE_DATA animation_cycle(const OBJECT *object, sint16 displacement)
{
    RESOURCE_DATA owner = object->resource->animation;
    uintptr base = (uintptr)owner.data;
    uintptr cursor = (uintptr)object->animation.data;
    uint32 offset, back = -displacement;
    if (owner.data == NULL || cursor < base || cursor - base > owner.bytes)
        game_fatal("Animation cursor does not belong to its resource");
    offset = cursor - base;
    if (back > offset || object->animation.bytes != owner.bytes - offset)
        game_fatal("Invalid animation cycle target");
    offset -= back;
    return (RESOURCE_DATA){owner.data + offset, owner.bytes - offset};
}

uint32 object_animate(OBJECT *object, uint32 time)
{
    RESOURCE_DATA stream;
    const ANIMATION_KEY *key;
    const ANIMATION_MATERIAL *binding;
    const SVECTOR *auxiliary = NULL;
    const OBJECT_HANDLER *target;
    RESOURCE *resource;
    MODEL *model;
    TEXTURE *tex;
    uint32 flags, modified = 0u, val, other, material_base, word, count;
    FUNCTION_MARKER(0x8001F9CCu, "SLUS_005.10");
    if (object->animation.data == NULL)
        return 0u;
    val = object->anim_tick;
    key = animation_key(object->animation);
    other = key->time;
    if (((time - val) & 0xFFFFu) < other)
        return 0u;
    do
    {
        stream = object->animation;
        key = (const ANIMATION_KEY *)animation_take(&stream, sizeof(*key));
        flags = (key->flags);
        if ((sint32)flags < 0)
        {
            val = object->anim_tick;
            other = key->time;
            target = object->handler;
            val += other;
            RESOURCE_DATA cycle = animation_cycle(object, key->flags);
            object->anim_tick = val;
            object->animation = cycle;
            OBJECT_EVENT event = {0};
            event.animation = stream;
            val = object_event(target, object, 5u, &event);
            if ((sint32)val < 0)
                return 0xFFFFFFFFu;
        }
        else
        {
            if ((flags & 1u) != 0u)
            {
                const uint8 *rotation = animation_take(&stream, 8u);
                memcpy(&object->rotation, rotation, sizeof(object->rotation));
                modified = 1u;
            }
            if ((flags & 2u) != 0u)
            {
                const uint8 *pos = animation_take(&stream, sizeof(object->pos.v));
                memcpy(object->pos.v, pos, sizeof(object->pos.v));
                modified = 1u;
            }
            if ((flags & 8u) != 0u)
            {
                const SVECTOR *delta = (const SVECTOR *)animation_take(&stream, sizeof(*delta));
                other = (delta->vx);
                val = object->pos.x;
                object->pos.x = val + other;
                other = (delta->vy);
                val = object->pos.y;
                object->pos.y = val + other;
                other = (delta->vz);
                val = object->pos.z;
                modified = 1u;
                object->pos.z = val + other;
            }
            if ((flags & 16u) != 0u)
            {
                do
                {
                    resource = object->resource;
                    model = object->model;
                    binding = (const ANIMATION_MATERIAL *)animation_take(&stream, sizeof(*binding));
                    if (model == NULL)
                        game_fatal("Animation material command requires a model");
                    other = binding->tex;
                    material_base = model->material_base;
                    word = binding->slot;
                    tex = resource_get_tex(resource, (material_base + other) & 0xFFFFu);
                    model = object->model;
                    if ((word & 0x7FFFu) >= model->material_count)
                        game_fatal("Invalid animation material slot");
                    model->materials[word & 0x7FFFu] = tex;
                } while ((word & 0x8000u) == 0u);
            }
            if ((flags & 32u) != 0u)
            {
                auxiliary = (const SVECTOR *)animation_take(&stream, sizeof(*auxiliary));
                modified = 1u;
            }
            if ((flags & 64u) != 0u)
            {
                model = object->model;
                if (model == NULL)
                    game_fatal("Animation vertex command requires a model");
                if (stream.bytes < sizeof(count))
                    game_fatal("Truncated animation vertex header");
                model->vertices = (SVECTOR *)(stream.data + sizeof(count));
                memcpy(&count, animation_take(&stream, sizeof(count)), sizeof(count));
                if (count > stream.bytes / sizeof(SVECTOR) || model->vertex_count > count)
                    game_fatal("Invalid animation vertex span");
                (void)animation_take(&stream, count * sizeof(SVECTOR));
            }
            object->animation = stream;
        }
        key = animation_key(object->animation);
        val = object->anim_tick;
        other = key->time;
    } while (((time - val) & 0xFFFFu) >= other);
    if (modified != 0u)
    {
        (void)object_update_matrix(object);
        if (auxiliary != NULL)
        {
            matrix_scale(&object->transform.sdk, auxiliary);
            val = (uint16)auxiliary->vx;
            object->transform.scale_hint = val;
        }
    }
    return 0u;
}

MATRIX *object_template_matrix(MATRIX *dst, const OBJECT_TEMPLATE *desc)
{
    VECTOR translation;
    SVECTOR rotation;
    FUNCTION_MARKER(0x8001B07Cu, "SLUS_005.10");
    rotation.vx = desc->rotation.x;
    rotation.vy = desc->rotation.y;
    rotation.vz = desc->rotation.z;
    rotation.pad = 0;
    (void)RotMatrixYXZ(&rotation, dst);
    translation.vx = desc->pos.v[0];
    translation.vy = desc->pos.v[1];
    translation.vz = desc->pos.v[2];
    (void)TransMatrix(dst, &translation);
    return dst;
}
