#include <stdlib.h>

#include "game.h"
#include "effect_splash.h"

typedef struct SPLASH_EMITTER
{
    OBJECT object;
    uint16 timer, interval, child_template;
    RESOURCE *resource;
} SPLASH_EMITTER;

static const OBJECT_TYPE splash_emitter_type = {sizeof(SPLASH_EMITTER), NULL};
static uint32 splash_emitter_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event);
static const OBJECT_HANDLER splash_emitter_handler = {splash_emitter_callback};

static OBJECT *splash_binding_create(RESOURCE *resource, uint32 idx)
{
    level_objects.controller->resource = resource;
    return object_allocate(&object_base_type);
}

static uint32 splash_emitter_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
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
        object->animation = (RESOURCE_DATA){0};
    }
    else if (mode == 0)
    {
        uint16 timer = state->timer - 1;
        state->timer = timer;
        if (timer == 65535)
        {
            RESOURCE *asset = state->resource;
            uint32 kind = state->child_template;
            OBJECT *child = object_create_hierarchy(asset, kind, &object_base_type, 8);
            uint32 random = random_next();
            uint32 size = object->extent;
            sint32 product = (random << 1) * size;
            child->transform.t[1] = 0;
            child->transform.t[0] = (product >> 15) - size;
            random = random_next();
            size = object->extent;
            product = (random << 1) * size;
            child->handler = &object_animation_release_handler;
            child->transform.t[2] = (product >> 15) - size;
            object_append_child(object, child);
            timer = state->interval;
            state->timer = timer;
        }
        if (object->child == 0)
        {
            object_remove_registered(object);
            return 0xFFFFFFFF;
        }
    }
    return 0;
}

OBJECT *effect_splash_create(uint32 image, const sint32 *point, RESOURCE *asset, uint16 kind, uint16 child_kind, uint16 interval, uint32 lifetime)
{
    OBJECT *child;
    SPLASH_EMITTER *state;
    uint32 x;
    uint32 y;
    uint32 z;
    uint32 flags;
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
        abort();
    }
    child = object_create_hierarchy(asset, kind, &splash_emitter_type, 8);
    state = (SPLASH_EMITTER *)child;
    matrix_set_identity(&child->transform.sdk);
    x = point[0];
    y = point[1];
    z = point[2];
    child->transform.t[0] = x;
    child->transform.t[1] = y;
    child->transform.t[2] = z;
    flags = child->flags;
    child->handler = &splash_emitter_handler;
    child->extent = 0x8000;
    state->resource = asset;
    state->child_template = child_kind;
    child->flags = flags | 0xA4;
    state->interval = interval;
    object_register(child);
    object_schedule(child, lifetime);
    voice = audio_find_voice();
    table = asset->sound_bank;
    audio_start_voice_at_point(voice, table, image == 0 ? 1 : 0, point);
    return child;
}

static uint32 splash_binding_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x00001CA8, "CASNOCTY.DLL");
    FUNCTION_MARKER(0x0000036C, "HOOVRDAM.DLL");
    if (mode == 1)
    {
        object_dispose(object);
        return 0xFFFFFFFF;
    }
    return 0;
}

const OBJECT_FACTORY hoovrdam_splash_s_r_factory = {&object_base_type, splash_binding_create};
const OBJECT_HANDLER hoovrdam_splash_s_r_handler = {splash_binding_callback};
const OBJECT_FACTORY casnocty_splash_s_r_factory = {&object_base_type, splash_binding_create};
const OBJECT_HANDLER casnocty_splash_s_r_handler = {splash_binding_callback};
