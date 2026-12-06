#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "effect_splash.h"
#include "effect_particle.h"

typedef struct CASINO_WATER_ENTRY
{
    struct CASINO_WATER_ENTRY *next, *prev;
    OBJECT_REF target;
    uint32 deadline;
} CASINO_WATER_ENTRY;

typedef struct CASINO_WATER
{
    OBJECT object;
    CASINO_WATER_ENTRY *first, *last;
} CASINO_WATER;

static const VECTOR3 casino_water_damage_point = {.v = {0, 0, 0}};

static CASINO_WATER_ENTRY *casino_water_add(CASINO_WATER *water, OBJECT *other)
{
    CASINO_WATER_ENTRY *node = calloc(1, sizeof(*node));
    if (node == NULL)
        game_fatal("Cannot allocate water entry");
    node->prev = water->last;
    if (water->last != NULL)
        water->last->next = node;
    else
        water->first = node;
    water->last = node;
    object_ref_set(&node->target, &water->object, other);
    return node;
}

static CASINO_WATER_ENTRY *casino_water_find(const CASINO_WATER *water, const OBJECT *other)
{
    CASINO_WATER_ENTRY *node = water->first;
    while (node != NULL)
    {
        if (node->target.object == other)
            return node;
        node = node->next;
    }
    return NULL;
}

static void casino_water_remove(CASINO_WATER *water, CASINO_WATER_ENTRY *node)
{
    if (node->prev != NULL)
        node->prev->next = node->next;
    else
        water->first = node->next;
    if (node->next != NULL)
        node->next->prev = node->prev;
    else
        water->last = node->prev;
    object_ref_clear(&node->target);
    free(node);
}

static void casino_water_release(OBJECT *object)
{
    CASINO_WATER *water = (CASINO_WATER *)object;
    while (water->first != NULL)
        casino_water_remove(water, water->first);
}

static const OBJECT_TYPE casino_water_type = {sizeof(CASINO_WATER), casino_water_release};

static uint32 casino_water_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    CASINO_WATER *water = (CASINO_WATER *)object;
    FUNCTION_MARKER(0x00001D00, "CASNOCTY.DLL");
    if (mode == 1)
    {
        object->kind = 3;
        water->first = water->last = NULL;
    }
    else if (mode == 3)
    {
        OBJECT *other = event->contact->object;
        if (other->kind == 2)
        {
            uint32 flags = other->flags;
            if ((flags & 0x4000) != 0)
            {
                CASINO_WATER_ENTRY *node = casino_water_add(water, other);
                uint32 frame = game_clock.sim_tick;
                OBJECT *owner;
                RESOURCE *asset;
                node->deadline = (frame + 300) | 1;
                flags = object->flags;
                if ((flags & 1) == 0)
                    object_schedule(object, 60);
                owner = level_objects.controller;
                asset = owner->resource;
                effect_splash_create(0, other->transform.t, asset, 0x58B, 0x58A, 4, 60);
                flags = other->flags;
                other->flags = flags & 0xFFFFBFFF;
                object_list_send_event(&object_active, 9, &(OBJECT_EVENT){OBJECT_EVENT_OBJECT, {.object = other}}, 0xFFFFBFFF);
            }
            else
            {
                CASINO_WATER_ENTRY *node = casino_water_find(water, other);
                XASSERT(node != NULL);
                if (node != NULL)
                    node->deadline |= 1;
            }
        }
    }
    else if (mode == 2)
    {
        CASINO_WATER_ENTRY *node = water->first;
        uint32 active = 0;
        uint32 carrier = 0;
        sint32 voice;
        while (node != NULL)
        {
            CASINO_WATER_ENTRY *next = node->next;
            uint32 deadline = node->deadline;
            if ((deadline & 1) != 0)
            {
                OBJECT *other = node->target.object;
                uint32 health = other != NULL ? other->health : 0;
                if (health != 0)
                {
                    uint32 frame = game_clock.sim_tick;
                    uint32 cleared = deadline & 0xFFFFFFFE;
                    node->deadline = cleared;
                    carrier = cleared < frame;
                    if (carrier != 0)
                    {
                        other = node->target.object;
                        vehicle_apply_damage((VEHICLE *)other, -20, casino_water_damage_point.v, 1);
                        voice = object->voice;
                        carrier = voice;
                        active = 1;
                        if (voice == 0)
                        {
                            uint32 allocated = audio_find_voice();
                            RESOURCE *asset = object->resource;
                            const SOUND_BANK *table;
                            object->voice = allocated;
                            table = asset->sound_bank;
                            carrier = audio_start_voice((sint8)allocated, table, 2, 0, allocated << 24);
                        }
                    }
                    other = node->target.object;
                    if (other != NULL)
                        carrier = (uint32)object_list_send_event(&object_active, 9, &(OBJECT_EVENT){OBJECT_EVENT_OBJECT, {.object = other}}, carrier);
                    node = next;
                    continue;
                }
            }
            {
                OBJECT *other = node->target.object;
                if (other != NULL)
                    other->flags |= 0x4000;
                casino_water_remove(water, node);
            }
            node = next;
        }
        if (active == 0)
        {
            voice = object->voice;
            if (voice == 0)
                goto timer;
            audio_stop_voice(voice, carrier);
            object->voice = 0;
        }
        voice = object->voice;
        if (voice != 0)
        {
            uint32 volume = audio_pos_volume(object->pos.v);
            voice = object->voice;
            audio_set_voice_volume(voice, volume, volume);
        }
    timer:
        if (water->last != NULL)
            object_schedule(object, 60);
    }
    return 0;
}

static uint32 casino_ambient_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x00001FE0, "CASNOCTY.DLL");
    if (mode == 1)
    {
        uint32 phase = object->phase;
        object_schedule(object, phase + 120);
    }
    else if (mode == 0)
    {
        uint32 volume = audio_loop_volume(object->pos.v);
        sint32 voice;
        if (volume != 0)
        {
            voice = object->voice;
            audio_set_voice_volume(voice, volume, volume);
        }
        else
        {
            object_disable_updates(object);
            object_schedule(object, 120);
            voice = object->voice;
            audio_stop_voice(voice, 0);
            object->voice = 0;
        }
    }
    else if (mode == 2)
    {
        uint32 volume = audio_loop_volume(object->pos.v);
        if (volume != 0)
        {
            uint32 voice;
            const RESOURCE *resource;
            const SOUND_BANK *bank;
            if (object->voice != 0)
                game_fatal("PROB!");
            voice = audio_find_voice();
            resource = object->resource;
            object->voice = voice;
            bank = resource->sound_bank;
            audio_start_voice((sint8)voice, bank, 3, volume, voice << 24);
            object_enable_updates(object);
        }
        else
        {
            object_schedule(object, 120);
        }
    }
    else
    {
        return object_default_callback(object, mode, event);
    }
    return 0;
}

const OBJECT_FACTORY casnocty_water_1_factory = {&casino_water_type, NULL};
const OBJECT_HANDLER casnocty_water_1_handler = {casino_water_callback};
const OBJECT_FACTORY casnocty_pelicana_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER casnocty_pelicana_1_handler = {casino_ambient_callback};

typedef struct CASINO_STEAM
{
    OBJECT object;
    uint16 timer, period;
    uint32 speed, vertical;
} CASINO_STEAM;

static const OBJECT_TYPE casino_steam_type = {sizeof(CASINO_STEAM), NULL};
static uint32 casino_steam_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event);
static const OBJECT_HANDLER casino_steam_handler = {casino_steam_callback};
static const VECTOR3 casino_steam_force = {.v = {0, -8192, 0}};

static const struct
{
    COLLISION_BOX box;
    COLLISION_SHAPE end;
} casino_steam_shape = {{{1, 0}, {{-10240, -262144, -10240}, {10240, 0, 10240}}}, {0, 0}};

static uint32 casino_palm_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x00000168, "CASNOCTY.DLL");
    if (mode == 1)
    {
        if ((sint8)object->state != 0)
        {
            MODEL *model = object->model;
            RESOURCE *asset;
            uint32 flags;
            model_destroy(model);
            object->model = NULL;
            asset = resource_library[14u];
            object_retarget_hierarchy(object, asset, 36, 8);
            flags = object->flags;
            object->flags = flags | 0x34;
        }
        else
        {
            object->handler = &object_default_handler;
        }
    }
    else if (mode == 5)
    {
        const SOUND_BANK *table = audio_playback.main_bank;
        audio_play_nearby(table, 59, object->pos.v);
    }
    return 0;
}

static uint32 casino_sign_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x0000020C, "CASNOCTY.DLL");
    if (mode == 0)
    {
        OBJECT *node = object->child;
        uint32 yaw = (uint16)node->rotation.y;
        node->rotation.y = yaw + 17;
        if (val != 0)
        {
            node = object->child;
            object_update_matrix(node);
        }
        return 0;
    }
    if (mode == 1)
    {
        uint32 flags = object->flags;
        uint32 random;
        OBJECT *node;
        object->flags = flags | 0x80;
        random = random_next();
        node = object->child;
        node->rotation.y = random;
    }
    return object_default_callback(object, mode, event);
}

static uint32 casino_steam_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    CASINO_STEAM *steam = (CASINO_STEAM *)object;
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x000002BC, "CASNOCTY.DLL");
    if (mode == 2)
    {
        steam->timer = 65535;
        return 0;
    }
    if (mode == 3)
    {
        OBJECT *other = event->contact->object;
        if (other->kind == 2)
            object_apply_force(&((VEHICLE *)other)->rigid, casino_steam_force.v, object->pos.v);
        return 0;
    }
    if (mode == 0)
    {
        uint16 timer = steam->timer - 1;
        OBJECT *node;
        steam->timer = timer;
        if (timer == 65535)
        {
            RESOURCE *asset = resource_library[14u];
            OBJECT *child = object_create_hierarchy(asset, 32, &effect_particle_type, 8);
            if (child != 0)
            {
                EFFECT_PARTICLE *particle = (EFFECT_PARTICLE *)child;
                uint32 random = random_next();
                uint32 flags = child->flags;
                uint32 trig_phase = random & 4095;
                uint32 s;
                uint32 c;
                uint32 speed;
                sint32 product;
                uint32 vertical;
                child->flags = flags | 0x410;
                s = (sint16)rsin(trig_phase);
                speed = steam->speed;
                product = speed * s;
                particle->velocity.v[0] = product / 4096;
                c = (sint16)rcos(trig_phase);
                speed = steam->speed;
                product = speed * c;
                particle->velocity.v[2] = product / 4096;
                random = random_next();
                vertical = steam->vertical;
                product = random * vertical;
                child->pos.x = 0;
                particle->velocity.v[1] = vertical + (product >> 15);
                child->pos.y = 0;
                child->pos.z = 0;
                child->handler = &object_animation_destroy_handler;
                object_append_child(object, child);
            }
            timer = steam->period;
            steam->timer = timer;
        }
        node = object->child;
        if (node == 0)
        {
            object_remove_registered(object);
            return 0xFFFFFFFF;
        }
        do
        {
            EFFECT_PARTICLE *particle = (EFFECT_PARTICLE *)node;
            uint32 yaw = (uint16)node->rotation.z;
            uint32 x = node->pos.x;
            uint32 vx = particle->velocity.v[0];
            uint32 y = node->pos.y;
            uint32 vy = particle->velocity.v[1];
            uint32 z = node->pos.z;
            uint32 vz = particle->velocity.v[2];
            node->rotation.z = yaw + 32;
            node->pos.x = x + vx;
            node->pos.y = y + vy;
            node->pos.z = z + vz;
            if (val != 0)
                object_update_matrix(node);
            node = node->next;
        } while (node != 0);
    }
    return 0;
}

static uint32 casino_manhole_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x000004E8, "CASNOCTY.DLL");
    if (mode == 1)
    {
        object->flags = 256;
        object->kind = 3;
    }
    else if (mode == 2)
    {
        OBJECT *child = object_allocate(&casino_steam_type);
        CASINO_STEAM *steam = (CASINO_STEAM *)child;
        uint32 x, z, height, flags, voice;
        const SOUND_BANK *table;
        memmove(&child->transform.sdk, &object->transform.sdk, sizeof(MATRIX));
        x = child->transform.t[0];
        z = child->transform.t[2];
        height = terrain_height_at(x, z);
        flags = child->flags;
        child->transform.t[1] = height;
        child->handler = &casino_steam_handler;
        child->extent = 0x40000;
        child->kind = 7;
        child->shape = (COLLISION_VIEW){&casino_steam_shape.box.header, sizeof(casino_steam_shape)};
        steam->period = 4;
        steam->speed = 512;
        child->health = mode;
        child->flags = flags | 0x184;
        steam->vertical = 0xFFFFF800;
        object_register(child);
        object_schedule(child, 60);
        object_restart_animation(object);
        object_enable_animation(object);
        voice = audio_find_voice();
        table = audio_playback.main_bank;
        audio_play_at_point(voice, table, 59, object->pos.v);
    }
    else if (mode == 3)
    {
        OBJECT *other = event->contact->object;
        if (other->kind == 2)
        {
            uint32 flags = object->flags;
            object->flags = flags | 0x20;
            object_schedule(object, 15);
        }
    }
    else if (mode == 5)
    {
        uint32 flags;
        object_update_matrix(object);
        flags = object->flags;
        object->flags = flags & 0xFFFFFFDF;
        object_disable_animation(object);
        return 0xFFFFFFFF;
    }
    return 0;
}

const OBJECT_FACTORY casnocty_palm1_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER casnocty_palm1_1_handler = {casino_palm_callback};
const OBJECT_FACTORY casnocty_burger_sign_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER casnocty_burger_sign_1_handler = {casino_sign_callback};
const OBJECT_FACTORY casnocty_manhole_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER casnocty_manhole_1_handler = {casino_manhole_callback};
