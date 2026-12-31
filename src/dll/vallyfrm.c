#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "vallyfrm.h"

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

const OBJECT_TYPE valley_controller_type = {sizeof(VALLEY_CONTROLLER), valley_controller_release};

static OBJECT *valley_splash_create(RESOURCE *res, uint32 idx)
{
    level_objects.controller->res = res;
    return object_allocate(&object_base_type);
}

static sint32 valley_splash_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x000002C4, "VALLYFRM.DLL");
    if (mode == 1)
    {
        object_dispose(object);
        return -1;
    }
    return 0;
}

static sint32 valley_controller_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    VALLEY_CONTROLLER *controller = (VALLEY_CONTROLLER *)level_objects.controller;
    VALLEY_CONTROLLER *state = (VALLEY_CONTROLLER *)object;
    const TERRAIN_SURFACE *surface = event != NULL ? event->surface : NULL;
    const sint32 *point = event != NULL ? event->point : NULL;
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x0000031C, "VALLYFRM.DLL");
    if (mode >= 18)
        return 0;
    if (point != NULL && mode != 9)
    {
        XASSERT(mode == 9);
        XASSERT(0);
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
                        const TERRAIN_SURFACE *src = data->frame[frame & 7];
                        state->water_timer += 6;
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
            OBJECT *src, *result;
            object->flags = 128;
            state->water = terrain_build_water_frames(50);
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
                    OBJECT *owner = level_objects.controller;
                    uint32 kind = 390;
                    OBJECT *spawned;
                    if (parent->speed >= 3814)
                        kind = (object->flags & 0x80000) != 0 ? 388 : 389;
                    spawned = object_create_hierarchy(owner->res, kind, &object_base_type, 8);
                    spawned->kind = 1;
                    spawned->flags = 36;
                    spawned->pos.x = (surface != NULL ? terrain_surface_corner_word(surface, 0) : point[0]);
                    spawned->pos.y = (surface != NULL ? terrain_surface_corner_word(surface, 1) : point[1]);
                    spawned->pos.z = (surface != NULL ? terrain_surface_corner_word(surface, 2) : point[2]);
                    spawned->rot.y = matrix_get_yaw(&parent->rigid.object.matrix);
                    spawned->handler = &object_anim_release_handler;
                    object_activate(spawned);
                }
            }
            return 0;
        case 11:
        {
            uint32 voice = audio_find_voice();
            OBJECT *owner = level_objects.controller;
            const RESOURCE *res = owner->res;
            const SOUND_BANK *bank = res->sound_bank;
            audio_start_voice(voice, bank, 4, 0, voice);
            return voice;
        }
        case 4:
            valley_water_release(state);
            return 0;
        default:
            return 0;
    }
}

const OBJECT_FACTORY vallyfrm_vally_frm_factory = {&valley_controller_type, NULL};
const OBJECT_HANDLER vallyfrm_vally_frm_handler = {valley_controller_callback};
const OBJECT_FACTORY vallyfrm_splash_s_r_factory = {&object_base_type, valley_splash_create};
const OBJECT_HANDLER vallyfrm_splash_s_r_handler = {valley_splash_callback};

static void valley_silo_damage(OBJECT *object, uint32 damage)
{
    OBJECT_TEMPLATE *desc = object->target.definition;
    uint32 original = desc->model;
    if ((object->flags & 4) != 0)
        desc->model = 0;
    object_apply_damage(object, damage);
    desc->model = original;
}

static sint32 valley_silo_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x00000C1C, "VALLYFRM.DLL");
    switch (mode)
    {
        case 3:
        {
            OBJECT *component = event->contact->object0;
            if (component == object->child)
            {
                if (object_apply_contact_damage(component, event->contact) != 0)
                {
                    object->state = 30;
                    object->anim_tick = game_clock.anim_tick;
                    object_enable_anim(object);
                    object_schedule(object, 120);
                }
            }
            else
            {
                OBJECT *other = event->contact->object;
                if (other->kind == 7)
                    valley_silo_damage(object, other->counter);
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
                if (other->kind == 2 && other->counter != 0 &&
                    (sint32)vector_distance(
                        &(VECTOR3){
                            {other->matrix.t[0], other->matrix.t[1], other->matrix.t[2]}
                },
                        &(VECTOR3){{object->pos.x, object->pos.y, object->pos.z}}) <= 0x4AFFF)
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
                return -1;
            }
            {
                uint32 voice = audio_find_voice();
                audio_play_at_point(voice, object->res->sound_bank, 2, object->matrix.t);
            }
        }
            return 0;
        case 1:
            object_disable_anim(object);
            object_enable_anim(object->child);
            {
                OBJECT *child = object->child;
                uint32 kind;
                RESOURCE *asset;
                uint32 x;
                uint32 z;
                child->counter = 14;
                kind = object_find_effect_template(object);
                asset = object->res;
                x = object->pos.x;
                z = object->pos.z;
                object_ref_clear(&object->target.link);
                object->target.definition = &asset->templates[kind];
                object->pos.y = terrain_height_at(x, z);
            }
            return 0;
        default:
            return 0;
    }
}

static sint32 valley_foam_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x00000E70, "VALLYFRM.DLL");
    if (mode == 5)
    {
        object_detach(object);
        object_destroy_tree(object);
        return -1;
    }
    return 0;
}

const OBJECT_HANDLER valley_foam_handler = {valley_foam_callback};

static sint32 valley_wave_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x00000EB4, "VALLYFRM.DLL");
    if (mode == 1)
    {
        uint32 voice;
        const RESOURCE *res;
        object->flags = 132;
        voice = audio_find_voice();
        res = object->res;
        object->voice = voice;
        audio_start_voice((sint8)voice, res->sound_bank, 3, 0, voice << 24);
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
        uint32 voice;
        if (other->kind != 2)
            return 0;
        vehicle = (VEHICLE *)other;
        if (object->state == 0)
            vehicle->rigid.vel.z -= 78080;
        else if (object->state == 1)
            vehicle->rigid.vel.x -= 78080;
        else if (object->state == 2)
            vehicle->rigid.vel.x += 78080;
        if ((random_next() & 31) == 0)
            vehicle_stun(vehicle);
        voice = audio_find_voice();
        audio_play_at_point(voice, object->res->sound_bank, 5, object->matrix.t);
        return 0;
    }
    if (mode == 0)
    {
        if (object->state == 0)
        {
            sint32 prev = object->matrix.t[2];
            sint32 cur = prev - 7629;
            object->matrix.t[2] = cur;
            if (cur <= 0x4D3FFFF && prev > 0x4D40000 || cur <= 0x4B4FFFF && prev > 0x4B50000)
            {
                OBJECT *copy;
                object->pos.x = object->matrix.t[0];
                object->pos.y = object->matrix.t[1];
                object->pos.z = object->matrix.t[2];
                copy = object_clone(object);
                copy->state = 1;
                copy->rot.y = 1024;
                object_activate(copy);
                copy = object_clone(object);
                copy->state = 2;
                copy->rot.y = -1024;
                object_activate(copy);
            }
            else if (object->matrix.t[2] <= 0x4A8FFFF)
            {
                valley_farm_state.wave_count -= 1;
                object_remove_registered(object);
                return -1;
            }
        }
        else if (object->state == 1)
        {
            sint32 x = object->matrix.t[0] - 7629;
            object->matrix.t[0] = x;
            if (x <= 0x33DFFFF)
            {
                object_remove_registered(object);
                return -1;
            }
        }
        else if (object->state == 2)
        {
            sint32 x = object->matrix.t[0] + 7629;
            object->matrix.t[0] = x;
            if (x > 0x3920000)
            {
                object_remove_registered(object);
                return -1;
            }
        }
        {
            if ((game_clock.sim_tick - object->phase & 3) == 0)
            {
                OBJECT *child = object_create_hierarchy(res_library[14], 31, &object_base_type, 8);
                child->flags = 16;
                child->matrix.t[0] = ((random_next() & 255) - 128) << 10;
                child->matrix.t[1] = 0;
                child->matrix.t[2] = -81920;
                child->handler = &valley_foam_handler;
                object_append_child(object, child);
            }
        }
        if (val != 0)
        {
            uint32 volume = audio_pos_volume(object->matrix.t);
            audio_set_voice_volume(object->voice, volume, volume);
        }
    }
    return 0;
}

static sint32 valley_pump_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint8 remaining;
    uint32 val = event != NULL ? event->val.scalar : 0;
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
    if (remaining == 0 && (sint32)valley_farm_state.wave_count < 2)
    {
        valley_farm_state.wave_count += 1;
        object_activate(object_clone_src(1000));
    }
    return 0;
}

const OBJECT_FACTORY vallyfrm_silo_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER vallyfrm_silo_1_handler = {valley_silo_callback};
const OBJECT_FACTORY vallyfrm_w_wave_factory = {&object_base_type, NULL};
const OBJECT_HANDLER vallyfrm_w_wave_handler = {valley_wave_callback};
const OBJECT_FACTORY vallyfrm_pump_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER vallyfrm_pump_1_handler = {valley_pump_callback};

static sint32 valley_blade_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x000005E8, "VALLYFRM.DLL");
    if (mode == 0)
    {
        object->rot.z += 136;
        if ((object->flags & 1) == 0)
        {
            OBJECT *other;
            object->pos.x += object->debris.vel.x;
            object->pos.y += object->debris.vel.y;
            object->pos.z += object->debris.vel.z;
            other = object->debris.target.object;
            object->debris.vel.y += 56;
            if (other != 0)
            {
                sint32 dx = other->pos.x - object->pos.x;
                uint32 dy = other->pos.y - (uint32)object->pos.y;
                sint32 dz = other->pos.z - object->pos.z;
                uint64 sq;
                sint32 divisor;
                uint32 root;
                math_sqrt64_approx((sint64)dx * dx + (uint64)((sint64)dz * dz));
                sq = (sint64)object->debris.vel.y * object->debris.vel.y + ((sint32)(dy * 112));
                root = math_sqrt64_approx(sq);
                divisor = root - object->debris.vel.y;
                if ((sint64)sq >= 0 && divisor != 0)
                {
                    object->debris.vel.x += (dx * 56 / divisor - object->debris.vel.x) / 16;
                    object->debris.vel.z += (dz * 56 / divisor - object->debris.vel.z) / 16;
                }
            }
        }
        object_update_matrix(object);
        {
            sint32 ground = terrain_height_at(object->matrix.t[0], object->matrix.t[2]);
            if (object->matrix.t[1] < ground)
                return 0;
        }
    }
    else if (mode == 3)
    {
        OBJECT *other;
        if (event->contact->object->kind == 1)
            return 0;
        audio_stop_voice(object->voice, 0);
        other = event->contact->object;
        if (other->kind == 2)
        {
            VEHICLE *vehicle = (VEHICLE *)other;
            uint32 ratio = (uint32)(object->counter << 11) / (uint32)vehicle->rigid.mass;
            VECTOR3 vel;
            vel.x = object->debris.vel.x * ratio;
            vel.y = object->debris.vel.y * ratio;
            vel.z = object->debris.vel.z * ratio;
            object_apply_force(&vehicle->rigid, vel.v, object->matrix.t);
        }
        {
            uint32 voice = audio_find_voice();
            const RESOURCE *res = object->res;
            audio_play_at_point(voice, res->sound_bank, 0, object->matrix.t);
        }
        effect_flash_at(object->matrix.t, 0x08000040);
        object->flags |= 0x20;
        object_schedule(object, 30);
        return 0;
    }
    else if (mode != 2)
    {
        return 0;
    }
    effect_spawn_at(object->matrix.t, 17);
    audio_play_at_point(object->voice, audio_playback.main_bank, 12, object->matrix.t);
    object_remove_registered(object);
    return -1;
}

const OBJECT_HANDLER valley_blade_handler = {valley_blade_callback};

static sint32 valley_windmill_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    const MATRIX *matrix;
    OBJECT_NODE *node;
    OBJECT_NODE *next;
    OBJECT *preferred = NULL;
    OBJECT *fallback = NULL;
    uint32 preferred_distance = 0xFFFFFFFF;
    uint32 fallback_distance = 0xFFFFFFFF;
    OBJECT *projectile;
    uint32 voice;
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x00000964, "VALLYFRM.DLL");
    if (mode == 1)
    {
        uint32 random = random_next();
        object->child->rot.z = random;
        return 0;
    }
    if (mode == 0)
    {
        OBJECT *child = object->child;
        if (child == NULL)
            return 0;
        child->rot.z += 68;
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
    if (object->child == NULL)
        return 0;
    matrix = object_world_matrix(object->child);
    node = object_active.head.next;
    next = node->next;
    while (next != 0)
    {
        OBJECT *other = node->object;
        if (other->kind == 2 && other->counter != 0)
        {
            uint32 distance = vector_distance(
                &(VECTOR3){
                    {object->pos.x, object->pos.y, object->pos.z}
            },
                &(VECTOR3){{other->pos.x, other->pos.y, other->pos.z}});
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
    memmove(&projectile->matrix, matrix, sizeof(*matrix));
    projectile->pos.x = matrix->t[0];
    projectile->pos.y = matrix->t[1];
    projectile->pos.z = matrix->t[2];
    projectile->kind = 7;
    projectile->flags = 128;
    projectile->counter = 100;
    projectile->handler = &valley_blade_handler;
    object_register(projectile);
    projectile->debris.vel.x = projectile->matrix.m[0][2] * 2;
    projectile->debris.vel.y = projectile->matrix.m[1][2] * 2;
    projectile->debris.vel.z = projectile->matrix.m[2][2] * 2;
    voice = audio_find_voice();
    projectile->voice = voice;
    audio_play_at_point((sint8)voice, object->res->sound_bank, 1, projectile->matrix.t);
    return 0;
}

const OBJECT_FACTORY vallyfrm_windmill_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER vallyfrm_windmill_1_handler = {valley_windmill_callback};
