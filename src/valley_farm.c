#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "valley_farm.h"

typedef struct VALLEY_CONTROLLER
{
    OBJECT object;
    uint32 water_timer, water_frame;
    TERRAIN_WATER_ANIMATION *water;
    uint32 contact_counter;
} VALLEY_CONTROLLER;

VALLEY_FARM_STATE valley_farm_state;

static void valley_water_release(VALLEY_CONTROLLER *state)
{
    free(state->water);
    state->water = NULL;
}

static void valley_controller_release(OBJECT *object)
{
    valley_water_release((VALLEY_CONTROLLER *)object);
}

static const OBJECT_TYPE valley_controller_type = {sizeof(VALLEY_CONTROLLER), valley_controller_release};

static OBJECT *valley_splash_create(RESOURCE *resource, uint32 idx)
{
    level_objects.controller->resource = resource;
    return object_allocate(&object_base_type);
}

static uint32 valley_splash_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x000002C4, "VALLYFRM.DLL");
    if (mode == 1)
    {
        object_dispose(object);
        return 0xFFFFFFFF;
    }
    return 0;
}

static uint32 valley_controller_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    VALLEY_CONTROLLER *controller = (VALLEY_CONTROLLER *)level_objects.controller;
    VALLEY_CONTROLLER *state = (VALLEY_CONTROLLER *)object;
    const TERRAIN_SURFACE *surface = event != NULL ? event->surface : NULL;
    const sint32 *point = event != NULL ? event->point : NULL;
    uint32 val = event != NULL ? event->val.scalar : 0;
    static const uint8 dispatch[18] = {0, 1, 2, 255, 4, 255, 255, 255, 255, 9, 255, 11, 255, 255, 255, 255, 255, 17};
    FUNCTION_MARKER(0x0000031C, "VALLYFRM.DLL");
    if (mode >= 18)
        return 0;
    mode = dispatch[mode];
    if (point != NULL && mode != 9)
    {
        XASSERT(mode == 9);
        abort();
    }
    switch (mode)
    {
        case 0:
            if (val != 0)
            {
                uint32 timer = state->water_timer - val;
                state->water_timer = timer;
                if ((sint32)timer < 0)
                {
                    do
                    {
                        uint32 frame = state->water_frame;
                        TERRAIN_WATER_ANIMATION *data = state->water;
                        uint32 cur = state->water_timer;
                        const TERRAIN_SURFACE *src = data->frame[frame & 7];
                        state->water_timer = cur + 6;
                        terrain_apply_water_frame(src);
                        state->water_frame = frame + 1;
                    } while ((sint32)state->water_timer < 0);
                }
            }
            controller->contact_counter = random_next();
            return 0;
        case 17:
            if (object->id == 97)
            {
                LEVEL_AREA *identity = level_area_find(97);
                if (identity != 0)
                    navigation_fill_area(&identity->rect, 0x8F80);
            }
            pickup_handle_destroyed_object(object);
            return 0;
        case 1:
        {
            TERRAIN_WATER_ANIMATION *data;
            OBJECT *src, *result;
            object->flags = 128;
            data = terrain_build_water_frames(50);
            state->water = data;
            src = object_list_get_id_first(&object_srcs, 256);
            result = pickup_spawn_from_src(0x7F000000, src);
            game_flow.pickups.weapons = result != 0;
            valley_farm_state.wave_count = 0;
        }
            /* fall through to the shared timer entry */
        case 2:
            vehicle_schedule_ai();
            object_schedule(object, 240);
            return 0;
        case 9:
            if (object->kind == 8)
            {
                uint32 counter = controller->contact_counter + 1;
                controller->contact_counter = counter;
                if ((counter & 15) == 0)
                {
                    XASSERT(surface != NULL || point != NULL);
                    VEHICLE *parent = (VEHICLE *)object_parent(object);
                    sint32 speed = parent->speed;
                    OBJECT *owner = level_objects.controller;
                    uint32 kind = 390;
                    OBJECT *spawned;
                    uint32 x;
                    uint32 y;
                    uint32 z;
                    if (speed >= 3814)
                        kind = (object->flags & 0x80000) != 0 ? 388 : 389;
                    spawned = object_create_hierarchy(owner->resource, kind, &object_base_type, 8);
                    spawned->kind = 1;
                    spawned->flags = 36;
                    x = (surface != NULL ? terrain_surface_corner_word(surface, 0) : point[0]);
                    y = (surface != NULL ? terrain_surface_corner_word(surface, 1) : point[1]);
                    z = (surface != NULL ? terrain_surface_corner_word(surface, 2) : point[2]);
                    spawned->pos.x = x;
                    spawned->pos.y = y;
                    spawned->pos.z = z;
                    spawned->rotation.y = matrix_get_yaw(&parent->rigid.object.transform.sdk);
                    spawned->handler = &object_animation_release_handler;
                    object_activate(spawned);
                }
            }
            return 0;
        case 11:
        {
            uint32 voice = audio_find_voice();
            OBJECT *owner = level_objects.controller;
            const RESOURCE *resource = owner->resource;
            const SOUND_BANK *bank = resource->sound_bank;
            audio_start_voice(voice, bank, 4, 0, voice);
            return voice;
        }
        case 4:
            valley_water_release(state);
            return 0;
        case 255:
            return 0;
        default:
            abort();
    }
}

const OBJECT_FACTORY vallyfrm_vally_frm_factory = {&valley_controller_type, NULL};
const OBJECT_HANDLER vallyfrm_vally_frm_handler = {valley_controller_callback};
const OBJECT_FACTORY vallyfrm_splash_s_r_factory = {&object_base_type, valley_splash_create};
const OBJECT_HANDLER vallyfrm_splash_s_r_handler = {valley_splash_callback};

static void valley_silo_damage(OBJECT *object, uint32 damage)
{
    uint32 flags = object->flags;
    OBJECT_TEMPLATE *desc = object->target.definition;
    uint32 original = desc->model;
    if ((flags & 4) != 0)
        desc->model = 0;
    object_apply_damage(object, damage);
    desc->model = original;
}

static uint32 valley_silo_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 target;
    uint32 val = event != NULL ? event->val.scalar : 0;
    static const uint8 dispatch[8] = {1, 2, 3, 255, 5, 255, 255, 8};
    uint32 selector = mode - 1;
    FUNCTION_MARKER(0x00000C1C, "VALLYFRM.DLL");
    if (selector >= 8)
        return 0;
    target = dispatch[selector];
    switch (target)
    {
        case 3:
        {
            OBJECT *component = event->contact->object0;
            OBJECT *child = object->child;
            if (component == child)
            {
                if (object_apply_contact_damage(component, event->contact) != 0)
                {
                    object->state = 30;
                    object->anim_tick = game_clock.anim_tick;
                    object_enable_animation(object);
                    object_schedule(object, 120);
                }
            }
            else
            {
                OBJECT *other = event->contact->object;
                if (other->kind == 7)
                    valley_silo_damage(object, other->health);
            }
        }
            return 0;
        case 8:
            valley_silo_damage(object, val);
            return 0;
        case 2:
        {
            OBJECT_NODE *node = object_active.head.next;
            OBJECT_NODE *next = node->next;
            while (next != 0)
            {
                OBJECT *other = node->object;
                if (other->kind == 2 && other->health != 0 && (sint32)vector_distance(&(VECTOR3){{other->transform.t[0], other->transform.t[1], other->transform.t[2]}}, &(VECTOR3){{object->pos.x, object->pos.y, object->pos.z}}) <= 0x4AFFF)
                    break;
                node = next;
                next = next->next;
            }
            if (next == 0)
            {
                object_schedule(object, 15);
                return 0;
            }
            object->state = 1;
        }
            /* fall through to the original byte countdown */
        case 5:
        {
            uint8 remaining = object->state - 1;
            object->state = remaining;
            if (remaining == 0)
            {
                OBJECT_TEMPLATE *desc = object->target.definition;
                uint32 original = desc->model;
                desc->model = 0;
                object_advance_damage_stage(object);
                desc->model = original;
                return 0xFFFFFFFF;
            }
            {
                uint32 voice = audio_find_voice();
                RESOURCE *asset = object->resource;
                audio_play_at_point(voice, asset->sound_bank, 2, object->transform.t);
            }
        }
            return 0;
        case 1:
            object_disable_animation(object);
            object_enable_animation(object->child);
            {
                OBJECT *child = object->child;
                uint32 kind;
                RESOURCE *asset;
                uint32 x;
                uint32 z;
                child->health = 14;
                kind = object_find_effect_template(object);
                asset = object->resource;
                x = object->pos.x;
                z = object->pos.z;
                object_ref_clear(&object->target.link);
                object->target.definition = &asset->templates[kind];
                object->pos.y = terrain_height_at(x, z);
            }
            return 0;
        case 255:
            return 0;
        default:
            abort();
    }
}

static uint32 valley_foam_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x00000E70, "VALLYFRM.DLL");
    if (mode == 5)
    {
        object_detach(object);
        object_destroy_tree(object);
        return 0xFFFFFFFF;
    }
    return 0;
}

static const OBJECT_HANDLER valley_foam_handler = {valley_foam_callback};

static uint32 valley_wave_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x00000EB4, "VALLYFRM.DLL");
    if (mode == 1)
    {
        uint32 voice;
        const RESOURCE *resource;
        object->flags = 132;
        voice = audio_find_voice();
        resource = object->resource;
        object->voice = voice;
        audio_start_voice((sint8)voice, resource->sound_bank, 3, 0, voice << 24);
        return 0;
    }
    if (mode == 4)
    {
        audio_stop_voice(object->voice, 0);
        return 0;
    }
    if (mode == 3)
    {
        OBJECT *other = event->contact->object;
        VEHICLE *vehicle;
        sint8 state;
        uint32 voice;
        if (other->kind != 2)
            return 0;
        vehicle = (VEHICLE *)other;
        state = object->state;
        if (state == 0)
            vehicle->rigid.velocity.v[2] = vehicle->rigid.velocity.v[2] - 78080u;
        else if (state == 1)
            vehicle->rigid.velocity.v[0] = vehicle->rigid.velocity.v[0] - 78080u;
        else if (state == 2)
            vehicle->rigid.velocity.v[0] = vehicle->rigid.velocity.v[0] + 78080u;
        if ((random_next() & 31) == 0)
            vehicle_stun(vehicle);
        voice = audio_find_voice();
        audio_play_at_point(voice, object->resource->sound_bank, 5, object->transform.t);
        return 0;
    }
    if (mode == 0)
    {
        sint8 state = object->state;
        if (state == 0)
        {
            uint32 prev = object->transform.t[2];
            sint32 cur = prev - 7629;
            object->transform.t[2] = cur;
            if ((cur <= 0x4D3FFFF && (sint32)prev > 0x4D40000) || (cur <= 0x4B4FFFF && (sint32)prev > 0x4B50000))
            {
                uint32 x = object->transform.t[0];
                uint32 y = object->transform.t[1];
                uint32 z = object->transform.t[2];
                OBJECT *copy;
                object->pos.x = x;
                object->pos.y = y;
                object->pos.z = z;
                copy = object_clone(object);
                copy->state = 1;
                copy->rotation.y = 1024;
                object_activate(copy);
                copy = object_clone(object);
                copy->state = 2;
                copy->rotation.y = -1024;
                object_activate(copy);
            }
            else if (object->transform.t[2] <= 0x4A8FFFF)
            {
                valley_farm_state.wave_count -= 1u;
                object_remove_registered(object);
                return 0xFFFFFFFF;
            }
        }
        else if (state == 1)
        {
            sint32 x = object->transform.t[0] - 7629u;
            object->transform.t[0] = x;
            if (x <= 0x33DFFFF)
            {
                object_remove_registered(object);
                return 0xFFFFFFFF;
            }
        }
        else if (state == 2)
        {
            sint32 x = object->transform.t[0] + 7629u;
            object->transform.t[0] = x;
            if (x > 0x3920000)
            {
                object_remove_registered(object);
                return 0xFFFFFFFF;
            }
        }
        {
            uint32 phase = object->phase;
            uint32 tick = game_clock.sim_tick;
            if (((tick - phase) & 3) == 0)
            {
                OBJECT *child = object_create_hierarchy(resource_library[14u], 31, &object_base_type, 8);
                uint32 random;
                child->flags = 16;
                random = random_next();
                child->transform.t[0] = ((random & 255) - 128) << 10;
                child->transform.t[1] = 0;
                child->transform.t[2] = -81920;
                child->handler = &valley_foam_handler;
                object_append_child(object, child);
            }
        }
        if (val != 0)
        {
            uint32 volume = audio_pos_volume(object->transform.t);
            audio_set_voice_volume(object->voice, volume, volume);
        }
    }
    return 0;
}

static uint32 valley_pump_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint8 remaining;
    uint32 val = event != NULL ? event->val.scalar : 0;
    sint32 count;
    FUNCTION_MARKER(0x00001220, "VALLYFRM.DLL");
    if (mode == 1)
    {
        object->state = object_count_damage_stages(object);
        return 0;
    }
    if (mode == 3)
    {
        if (object_apply_contact_damage(object, event->contact) == 0)
            return 0;
    }
    else if (mode != 8 || object_apply_damage(object, val) == 0)
    {
        return 0;
    }
    remaining = object->state - 1;
    object->state = remaining;
    count = valley_farm_state.wave_count;
    if (remaining == 0 && count < 2)
    {
        OBJECT *spawned;
        valley_farm_state.wave_count = count + 1u;
        spawned = object_clone_src(1000);
        object_activate(spawned);
    }
    return 0;
}

const OBJECT_FACTORY vallyfrm_silo_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER vallyfrm_silo_1_handler = {valley_silo_callback};
const OBJECT_FACTORY vallyfrm_w_wave_factory = {&object_base_type, NULL};
const OBJECT_HANDLER vallyfrm_w_wave_handler = {valley_wave_callback};
const OBJECT_FACTORY vallyfrm_pump_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER vallyfrm_pump_1_handler = {valley_pump_callback};

static sint32 valley_divide_nonzero(sint32 numerator, sint32 denominator)
{
    if (numerator == (-2147483647 - 1) && denominator == -1)
        return numerator;
    return numerator / denominator;
}

static uint32 valley_blade_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x000005E8, "VALLYFRM.DLL");
    if (mode == 0)
    {
        uint32 roll = (uint16)object->rotation.z;
        uint32 flags = object->flags;
        object->rotation.z = roll + 136;
        if ((flags & 1) == 0)
        {
            uint32 x = object->pos.x;
            uint32 vx = object->debris.velocity.v[0];
            uint32 y;
            uint32 vy;
            uint32 z;
            uint32 vz;
            OBJECT *other;
            object->pos.x = x + vx;
            y = object->pos.y;
            vy = object->debris.velocity.v[1];
            z = object->pos.z;
            object->pos.y = y + vy;
            vz = object->debris.velocity.v[2];
            object->pos.z = z + vz;
            vy = object->debris.velocity.v[1];
            other = object->debris.target.object;
            object->debris.velocity.v[1] = vy + 56;
            if (other != 0)
            {
                sint32 dx = other->pos.x - (uint32)object->pos.x;
                uint32 dy = other->pos.y - (uint32)object->pos.y;
                sint32 dz = other->pos.z - (uint32)object->pos.z;
                uint64 sq = ((sint64)dx * dx) + (uint64)((sint64)dz * dz);
                sint32 vertical;
                sint32 adjust;
                sint32 divisor;
                uint32 root;
                math_sqrt64_approx(sq);
                vertical = object->debris.velocity.v[1];
                adjust = dy * 112;
                sq = ((sint64)vertical * vertical) + (uint64)(sint64)adjust;
                root = math_sqrt64_approx(sq);
                divisor = root - object->debris.velocity.v[1];
                if ((sint64)sq >= 0 && divisor != 0)
                {
                    uint32 desired = valley_divide_nonzero(dx * 56u, divisor);
                    uint32 cur = object->debris.velocity.v[0];
                    sint32 delta = desired - cur;
                    object->debris.velocity.v[0] = cur + delta / 16;
                    desired = valley_divide_nonzero(dz * 56u, divisor);
                    cur = object->debris.velocity.v[2];
                    delta = desired - cur;
                    object->debris.velocity.v[2] = cur + delta / 16;
                }
            }
        }
        object_update_matrix(object);
        {
            sint32 ground = terrain_height_at(object->transform.t[0], object->transform.t[2]);
            if (object->transform.t[1] < ground)
                return 0;
        }
    }
    else if (mode == 3)
    {
        OBJECT *other = event->contact->object;
        if (other->kind == 1)
            return 0;
        audio_stop_voice(object->voice, 0);
        other = event->contact->object;
        if (other->kind == 2)
        {
            uint32 numerator = object->health << 11;
            VEHICLE *vehicle = (VEHICLE *)other;
            uint32 denominator = vehicle->rigid.mass;
            uint32 ratio = denominator != 0 ? numerator / denominator : 0xFFFFFFFF;
            VECTOR3 velocity;
            uint32 i;
            for (i = 0; i < 3; ++i)
                velocity.v[i] = object->debris.velocity.v[i] * ratio;
            object_apply_force(&vehicle->rigid, velocity.v, object->transform.t);
        }
        {
            uint32 voice = audio_find_voice();
            const RESOURCE *resource = object->resource;
            audio_play_at_point(voice, resource->sound_bank, 0, object->transform.t);
        }
        effect_flash_at(object->transform.t, 0x08000040);
        object->flags = object->flags | 0x20;
        object_schedule(object, 30);
        return 0;
    }
    else if (mode != 2)
    {
        return 0;
    }
    effect_spawn_at(object->transform.t, 17);
    audio_play_at_point(object->voice, audio_playback.main_bank, 12, object->transform.t);
    object_remove_registered(object);
    return 0xFFFFFFFF;
}

static const OBJECT_HANDLER valley_blade_handler = {valley_blade_callback};

static uint32 valley_windmill_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    const MATRIX *matrix;
    OBJECT_NODE *node;
    OBJECT_NODE *next;
    OBJECT *preferred = NULL;
    OBJECT *fallback = NULL;
    uint32 preferred_distance = 0xFFFFFFFF;
    uint32 fallback_distance = 0xFFFFFFFF;
    OBJECT *projectile;
    uint32 x;
    uint32 y;
    uint32 z;
    uint32 voice;
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x00000964, "VALLYFRM.DLL");
    if (mode == 1)
    {
        uint32 random = random_next();
        object->child->rotation.z = random;
        return 0;
    }
    if (mode == 0)
    {
        OBJECT *child = object->child;
        child->rotation.z = (uint16)child->rotation.z + 68;
        if (val != 0)
            object_update_matrix(object->child);
        return 0;
    }
    if (mode == 3)
    {
        if (object_apply_contact_damage(object, event->contact) == 0)
            return 0;
    }
    else if (mode != 8 || object_apply_damage(object, val) == 0)
    {
        return 0;
    }
    matrix = object_world_matrix(object->child);
    node = object_active.head.next;
    next = node->next;
    while (next != 0)
    {
        OBJECT *other = node->object;
        if (other->kind == 2 && other->health != 0)
        {
            uint32 distance = vector_distance(&(VECTOR3){{object->pos.x, object->pos.y, object->pos.z}}, &(VECTOR3){{other->pos.x, other->pos.y, other->pos.z}});
            if (other->id > 0 && distance < preferred_distance)
            {
                preferred = other;
                preferred_distance = distance;
            }
            else if (distance < fallback_distance)
            {
                fallback = other;
                fallback_distance = distance;
            }
        }
        node = next;
        next = next->next;
    }
    if (preferred == 0)
        preferred = fallback;
    projectile = object_detach(object->child);
    object_ref_set(&projectile->debris.target, projectile, preferred);
    projectile->id = object->id;
    memmove(&projectile->transform.sdk, matrix, sizeof(*matrix));
    x = matrix->t[0];
    y = matrix->t[1];
    z = matrix->t[2];
    projectile->pos.x = x;
    projectile->pos.y = y;
    projectile->pos.z = z;
    projectile->kind = 7;
    projectile->flags = 128;
    projectile->health = 100;
    projectile->handler = &valley_blade_handler;
    object_register(projectile);
    x = projectile->transform.m[0][2];
    y = projectile->transform.m[1][2];
    projectile->debris.velocity.v[0] = x << 1;
    projectile->debris.velocity.v[1] = y << 1;
    z = projectile->transform.m[2][2];
    projectile->debris.velocity.v[2] = z << 1;
    voice = audio_find_voice();
    projectile->voice = voice;
    audio_play_at_point((sint8)voice, object->resource->sound_bank, 1, projectile->transform.t);
    return 0;
}

const OBJECT_FACTORY vallyfrm_windmill_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER vallyfrm_windmill_1_handler = {valley_windmill_callback};
