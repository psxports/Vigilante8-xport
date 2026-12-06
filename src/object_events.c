#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "ski_resort.h"
#include "object_lifecycle.h"
#include "asset_stream.h"
#include "shell_resources.h"
#include "movie.h"
#include "bitmap.h"
#include "psx.h"
#include "xport.h"
#include "game.h"
#include "object_callback.h"
#include "game_diagnostics.h"

uint32 object_event(const OBJECT_HANDLER *handler, OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    if (handler == NULL)
        return 0;
    XASSERT(handler->event != NULL);
    if (handler->event == NULL)
        game_fatal("Missing native object event method");
    return handler->event(object, mode, event);
}

uint32 object_apply_damage(OBJECT *object, uint32 damage)
{
    uint32 health;
    FUNCTION_MARKER(0x80022320u, "SLUS_005.10");
    if ((object->flags & 0x8000u) != 0u)
        return 0u;
    health = object->health;
    if (health >= damage)
    {
        object->health = health - damage;
        return 0u;
    }
    object->health = object->attributes;
    if (object_advance_damage_stage(object) == 0u)
        return 0u;
    (void)object_event(level_objects.handler, object, 17u, NULL);
    return 1u;
}

uint32 object_count_damage_stages(const OBJECT *object)
{
    const RESOURCE *resource = object->resource;
    const OBJECT_TEMPLATE *entry;
    uint32 idx, kind, count = 0;
    FUNCTION_MARKER(0x8003FC94u, "SLUS_005.10");
    if (resource == NULL || object->template_idx >= resource->template_count)
        game_fatal("Invalid damage stage root");
    entry = &resource->templates[object->template_idx];
    idx = entry->child;
    while (idx != 0xFFFFu)
    {
        if (idx >= resource->template_count)
            game_fatal("Invalid damage stage template");
        entry = &resource->templates[idx];
        kind = entry->model;
        if ((kind >> 8) == 255u && kind != 0xFFFFu)
        {
            idx = entry->child;
            ++count;
        }
        else
            idx = entry->next;
    }
    return count;
}

uint32 object_default_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 result = 0u, health, total;
    FUNCTION_MARKER(0x800223DCu, "SLUS_005.10");
    if (mode == 3u)
    {
        XASSERT(event != NULL && event->contact != NULL);
        result = object_apply_contact_damage(object, event->contact);
    }
    else if (mode == 8u)
    {
        XASSERT(event == NULL || event->val_kind == OBJECT_EVENT_SCALAR);
        result = object_apply_damage(object, event != NULL ? event->val.scalar : 0u);
    }
    else if (mode == 1u)
    {
        result = object_count_damage_stages(object);
        health = object->health;
        total = level_objects.destruction_capacity;
        level_objects.destruction_capacity = total + health * result;
        return 0u;
    }
    if (result != 0u)
    {
        health = object->attributes;
        total = level_objects.destruction_progress;
        level_objects.destruction_progress = total + health;
    }
    return 0u;
}

static uint32 level_default_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *src;
    OBJECT *active;
    FUNCTION_MARKER(0x800222A8u, "SLUS_005.10");
    if (mode == 1)
    {
        src = object_list_get_id_first(&object_srcs, 256);
        active = pickup_spawn_from_src(0x7F000000u, src);
        game_flow.pickups.weapons = active != 0;
    }
    else if (mode != 2)
        return 0;
    vehicle_schedule_ai();
    object_schedule(object, 240);
    return 0;
}

static uint32 sun_lens_flare_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x80022CB0u, "SLUS_005.10");
    if (mode != 1)
        return 0;
    level_objects.sun_lens_flare = object;
    return 0xFFFFFFFFu;
}

const OBJECT_HANDLER object_default_handler = {object_default_callback};
const OBJECT_HANDLER level_default_handler = {level_default_callback};
const OBJECT_HANDLER main_sun_lens_flare_handler = {sun_lens_flare_callback};
const OBJECT_FACTORY main_sun_lens_flare_factory = {&object_base_type, NULL};

uint32 level_point_callback(const OBJECT_HANDLER *callback, OBJECT *object, const sint32 *point)
{
    OBJECT_EVENT event = {0};
    if (point == NULL)
        abort();
    event.val.scalar = 1;
    event.point = point;
    return object_event(callback, object, 9, &event);
}

uint32 level_surface_callback(const OBJECT_HANDLER *callback, OBJECT *object, const TERRAIN_SURFACE *surface)
{
    uint32 val = terrain_surface_callback_word(surface);
    OBJECT_EVENT event = {0};
    event.val.scalar = val;
    event.surface = surface;
    return object_event(callback, object, 11, &event);
}

uint32 object_apply_col_damage(OBJECT *object, const OBJECT *other)
{
    if (other->kind != 7u)
        return 0u;
    return object_apply_damage(object, other->health) != 0u;
}

uint32 object_apply_contact_damage(OBJECT *object, const COLLISION_CONTACT *contact)
{
    FUNCTION_MARKER(0x8002239Cu, "SLUS_005.10");
    return object_apply_col_damage(object, contact->object);
}
