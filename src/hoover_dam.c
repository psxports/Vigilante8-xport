#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "effect_splash.h"
#include "hoover_dam.h"

typedef struct HOOVER_CONTROLLER
{
    OBJECT object;
    uint32 water_timer, water_frame;
    TERRAIN_WATER_ANIMATION *water;
    uint32 contact_counter;
} HOOVER_CONTROLLER;

static const VECTOR3 hoover_damage_point = {.v = {0, 0, 0}};

static void hoover_water_release(HOOVER_CONTROLLER *state)
{
    free(state->water);
    state->water = NULL;
}

static void hoover_controller_release(OBJECT *object)
{
    hoover_water_release((HOOVER_CONTROLLER *)object);
}

static const OBJECT_TYPE hoover_controller_type = {sizeof(HOOVER_CONTROLLER), hoover_controller_release};

static uint32 hoover_vehicle_return_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    VEHICLE *vehicle = (VEHICLE *)object;
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x000006CC, "HOOVRDAM.DLL");
    if (mode == 0)
    {
        sint32 vx = vehicle->rigid.velocity.v[0];
        uint32 x = object->transform.t[0];
        sint32 vy = vehicle->rigid.velocity.v[1];
        uint32 y;
        sint32 vz;
        uint32 z;
        object->transform.t[0] = x + (vx / 128);
        y = object->transform.t[1];
        vz = vehicle->rigid.velocity.v[2];
        object->transform.t[1] = y + (vy / 128);
        z = object->transform.t[2];
        object->transform.t[2] = z + (vz / 128);
        if (val != 0)
        {
            uint32 volume = audio_pos_volume(object->transform.t);
            uint32 voice = vehicle->aux_voice;
            audio_set_voice_volume(voice, volume, volume);
        }
    }
    else if (mode == 2)
    {
        uint32 old = object->state;
        sint32 state = (sint8)old;
        object->state = old + 1;
        if (state == 0 || state == 8)
        {
            uint32 kind = vehicle->aux_kind;
            OBJECT *target = object_find_id(kind);
            uint32 shift = (sint8)object->state == 1 ? 8 : 7;
            const OBJECT_TEMPLATE *desc;
            MATRIX matrix = {0};
            uint32 flags;
            OBJECT *node;
            MODEL *model;
            uint32 coord;
            uint32 delta;
            object->state = 1;
            desc = object_find_template(target, 0x8000);
            object_compose_template_matrix(&matrix, target, desc, NULL);
            memcpy(object->transform.m, matrix.m, sizeof(matrix.m));
            flags = object->flags;
            node = object->child;
            object->flags = flags | 2;
            while (node != 0)
            {
                model = node->model;
                model->render_flags = 0;
                node = node->next;
            }
            model = object->lod_model;
            if (model != 0)
                model->render_flags = 0;
            coord = object->transform.t[0];
            delta = matrix.t[0] - coord;
            vehicle->rigid.velocity.v[0] = (sint32)(delta << 7) >> shift;
            coord = object->transform.t[1];
            delta = matrix.t[1] - coord;
            vehicle->rigid.velocity.v[1] = (sint32)(delta << 7) >> shift;
            coord = object->transform.t[2];
            delta = matrix.t[2] - coord;
            vehicle->rigid.velocity.v[2] = (sint32)(delta << 7) >> shift;
            vehicle->rigid.angular_velocity.v[0] = 0;
            vehicle->rigid.angular_velocity.v[1] = 0;
            vehicle->rigid.angular_velocity.v[2] = 0;
            object_schedule(object, 1u << shift);
        }
        else if (state == 1)
        {
            const RESOURCE *resource = resource_library[18u];
            uint32 voice = vehicle->aux_voice;
            const SOUND_BANK *bank = resource->sound_bank;
            sint32 x;
            sint32 y;
            sint32 z;
            uint32 flags;
            audio_start_voice_at_point(voice, bank, 5, object->transform.t);
            x = object->transform.m[0][2];
            vehicle->aux_voice = 0;
            flags = object->flags;
            object->flags = flags & 0xFEFFFFFD;
            y = object->transform.m[1][2];
            vehicle->rigid.velocity.v[0] = x * 9155 / 32;
            vehicle->rigid.velocity.v[1] = y * 9155 / 32;
            z = object->transform.m[2][2];
            vehicle->rigid.velocity.v[2] = z * 9155 / 32;
            object_schedule(object, 30);
        }
        else if (state == 2)
        {
            uint32 flags = object->flags;
            object->state = 0;
            object->flags = flags & 0xFFFFFFDF;
            vehicle_restore_handler(vehicle);
        }
    }
    return 0;
}

const OBJECT_HANDLER hoover_vehicle_return_handler = {hoover_vehicle_return_callback};

static uint32 hoover_controller_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    HOOVER_CONTROLLER *state = (HOOVER_CONTROLLER *)object;
    HOOVER_CONTROLLER *controller = (HOOVER_CONTROLLER *)level_objects.controller;
    const TERRAIN_SURFACE *surface = event != NULL ? event->surface : NULL;
    const sint32 *point = event != NULL ? event->point : NULL;
    uint32 val = event != NULL ? event->val.scalar : 0;
    static const uint8 dispatch[18] = {0, 1, 2, 255, 4, 255, 255, 255, 255, 9, 255, 11, 255, 255, 255, 255, 255, 17};
    FUNCTION_MARKER(0x00000C30, "HOOVRDAM.DLL");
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
            {
                uint32 random = random_next();
                controller->contact_counter = random;
            }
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
        }
            /* fall through to the timer */
        case 2:
            vehicle_schedule_ai();
            object_schedule(object, 240);
            return 0;
        case 11:
        {
            uint32 voice = audio_find_voice();
            OBJECT *owner = level_objects.controller;
            RESOURCE *asset = owner->resource;
            const SOUND_BANK *table = asset->sound_bank;
            audio_start_voice(voice, table, 1, 0, voice);
            return voice;
        }
        case 17:
            pickup_handle_destroyed_object(object);
            return 0;
        case 9:
        {
            XASSERT(surface != NULL || point != NULL);
            uint32 z = (surface != NULL ? terrain_surface_corner_word(surface, 2) : point[2]);
            if (z - 82575360 > 0x540000)
            {
                OBJECT *root = object_hierarchy_root(object);
                VEHICLE *vehicle = (VEHICLE *)root;
                uint32 flags = root->flags;
                OBJECT *owner;
                RESOURCE *asset;
                OBJECT *node;
                MODEL *model;
                uint32 voice;
                const SOUND_BANK *table;
                uint32 carrier;
                uint32 random;
                FOLLOW_CAMERA *camera;
                if ((flags & 0x2000000) != 0)
                    return 0;
                vehicle_apply_damage_if_vulnerable(vehicle, -150, hoover_damage_point.v, 0);
                owner = level_objects.controller;
                asset = owner->resource;
                effect_splash_create(1, root->transform.t, asset, 0x24D, 0x24C, 4, 60);
                node = root->child;
                while (node != 0)
                {
                    model = node->model;
                    model->render_flags = 64;
                    node = node->next;
                }
                model = root->lod_model;
                if (model != 0)
                    model->render_flags = 64;
                voice = vehicle->aux_voice;
                if (voice == 0)
                {
                    voice = audio_find_voice();
                    vehicle->aux_voice = voice;
                    voice &= 255;
                }
                asset = resource_library[18u];
                table = asset->sound_bank;
                carrier = audio_start_voice(voice, table, 3, 0, 0);
                audio_set_voice_volume(root->voice, 0, carrier);
                flags = root->flags;
                root->handler = &hoover_vehicle_return_handler;
                root->state = 0;
                root->flags = (flags | 0x3000020) & 0xFFFFFFFD;
                random = random_next();
                vehicle->aux_kind = ((random << 2) >> 15) + 60;
                vehicle->rigid.velocity.v[0] = 0;
                vehicle->rigid.velocity.v[1] = 117120;
                vehicle->rigid.velocity.v[2] = 0;
                object_schedule(root, 60);
                camera = vehicle->camera;
                if (camera != 0)
                {
                    TIMED_PATH_POINT *points = malloc(3u * sizeof(*points));
                    if (points == NULL)
                        game_fatal("Cannot allocate camera path");
                    uint32 kind = vehicle->aux_kind;
                    OBJECT *dst = object_find_id(kind);
                    uint32 x = camera->object.pos.x;
                    uint32 y = camera->object.pos.y;
                    uint32 z = camera->object.pos.z;
                    uint32 coord;
                    points[0].pos.x = x;
                    points[0].pos.y = y;
                    points[0].pos.z = z;
                    points[0].time = 120;
                    points[1].pos.x = 0x039F0000;
                    points[1].pos.z = 0x05470000;
                    points[1].pos.y = 0x0020F800;
                    points[1].time = 360;
                    coord = dst->pos.x;
                    points[2].pos.x = coord;
                    coord = dst->pos.y;
                    points[2].pos.y = coord - 73728;
                    coord = dst->pos.z;
                    points[2].pos.z = coord + 327680;
                    points[2].time = 0;
                    follow_camera_start_path(camera, points);
                }
            }
            else if (object->kind == 8)
            {
                uint32 counter = controller->contact_counter + 1;
                controller->contact_counter = counter;
                if ((counter & 15) == 0)
                {
                    VEHICLE *parent = (VEHICLE *)object_parent(object);
                    sint32 velocity = parent->speed;
                    OBJECT *owner;
                    RESOURCE *asset;
                    OBJECT *child;
                    uint32 x;
                    uint32 y;
                    uint32 z;
                    if (velocity < 3814)
                    {
                        owner = level_objects.controller;
                        asset = owner->resource;
                        child = object_create_hierarchy(asset, 0x24B, &object_base_type, 8);
                    }
                    else
                    {
                        uint32 flags = object->flags;
                        uint32 kind;
                        owner = level_objects.controller;
                        kind = (flags & 0x80000) != 0 ? 0x249 : 0x24A;
                        asset = owner->resource;
                        child = object_create_hierarchy(asset, kind, &object_base_type, 8);
                        child->rotation.y = matrix_get_yaw(&parent->rigid.object.transform.sdk);
                    }
                    child->kind = 1;
                    child->flags = 36;
                    x = (surface != NULL ? terrain_surface_corner_word(surface, 0) : point[0]);
                    y = (surface != NULL ? terrain_surface_corner_word(surface, 1) : point[1]);
                    z = (surface != NULL ? terrain_surface_corner_word(surface, 2) : point[2]);
                    child->pos.x = x;
                    child->pos.y = y;
                    child->pos.z = z;
                    child->handler = &object_animation_release_handler;
                    object_activate(child);
                }
            }
        }
            return 0;
        case 4:
            hoover_water_release(state);
            return 0;
        case 255:
            return 0;
        default:
            abort();
    }
}

const OBJECT_FACTORY hoovrdam_hoovr_dam_factory = {&hoover_controller_type, NULL};
const OBJECT_HANDLER hoovrdam_hoovr_dam_handler = {hoover_controller_callback};

static sint32 hoover_divide_nonzero(sint32 val, sint32 divisor)
{
    if (val == (-2147483647 - 1) && divisor == -1)
        return val;
    return val / divisor;
}

static OBJECT *hoover_rain_create(RESOURCE *resource, uint32 idx)
{
    OBJECT *object = object_allocate(&object_base_type);
    object->resource = resource;
    object->template_idx = idx;
    return object;
}

static uint32 hoover_rain_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x000003C4, "HOOVRDAM.DLL");
    if (mode == 1)
    {
        uint32 flags;
        uint32 i;
        if ((sint8)match_state.mode >= 3)
        {
            object_dispose(object);
            return 0xFFFFFFFF;
        }
        flags = object->flags;
        object->flags = flags | 0xA0;
        for (i = 0; i < 64; ++i)
        {
            RESOURCE *asset = object->resource;
            uint32 kind = object->template_idx;
            OBJECT *child = object_create_hierarchy(asset, kind, &object_base_type, 0);
            uint32 random;
            MODEL *model;
            flags = child->flags;
            child->flags = flags | 0x410;
            random = random_next();
            child->pos.x = (sint32)(random << 17) >> 13;
            random = random_next();
            child->pos.y = (sint32)(random << 17) >> 13;
            random = random_next();
            model = child->model;
            child->pos.z = (sint32)(random << 17) >> 13;
            model->render_flags = 64;
            object_update_matrix(child);
            object_append_child(object, child);
        }
        return 0;
    }
    if (mode == 0 && val != 0)
    {
        uint32 component = camera_view.pose.m[0][2];
        uint32 camera_x = camera_view.pose.t[0];
        uint32 x = object->transform.t[0];
        uint32 camera_y;
        uint32 camera_z;
        uint32 y;
        uint32 z;
        uint32 dx;
        uint32 dy;
        uint32 dz;
        VECTOR3 vector;
        SVECTOR angles;
        MATRIX matrix;
        OBJECT *node;
        camera_x += component << 6;
        dx = x - camera_x + val * 1525;
        vector.v[0] = hoover_divide_nonzero(dx, val);
        camera_y = camera_view.pose.t[1];
        component = camera_view.pose.m[1][2];
        y = object->transform.t[1];
        camera_y += component << 6;
        dy = y - camera_y + val * 7629;
        vector.v[1] = hoover_divide_nonzero(dy, val);
        camera_z = camera_view.pose.t[2];
        component = camera_view.pose.m[2][2];
        z = object->transform.t[2];
        camera_z += component << 6;
        dz = z - camera_z;
        vector.v[2] = hoover_divide_nonzero(dz, val);
        matrix_rotate_long(&camera_view.view, vector.v, vector.v);
        object->transform.t[0] = camera_x;
        object->transform.t[1] = camera_y;
        object->transform.t[2] = camera_z;
        angles.vx = ratan2(vector.v[2], vector.v[1]);
        angles.vy = 0;
        angles.vz = 0u - ratan2(vector.v[0], vector.v[1]);
        RotMatrixYXZ(&angles, &matrix);
        node = object->child;
        while (node != 0)
        {
            uint32 nx;
            uint32 ny;
            uint32 nz;
            memcpy(node->transform.m, matrix.m, sizeof(matrix.m));
            nx = node->transform.t[0];
            ny = node->transform.t[1];
            nz = node->transform.t[2];
            node->transform.t[0] = ((nx + dx + 0x20000) & 0x3FFFF) - 0x20000;
            node->transform.t[1] = ((ny + dy + 0x20000) & 0x3FFFF) - 0x20000;
            node->transform.t[2] = ((nz + dz + 0x20000) & 0x3FFFF) - 0x20000;
            node = node->next;
        }
    }
    return 0;
}

static uint32 hoover_meter_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 val = event != NULL ? event->val.scalar : 0;
    uint32 damage = val;
    FUNCTION_MARKER(0x00001118, "HOOVRDAM.DLL");
    if (mode == 3)
    {
        OBJECT *other = event->contact->object;
        if (other->kind != 7)
            return 0;
        damage = other->health;
    }
    else if (mode != 8)
    {
        return 0;
    }
    if (object_apply_damage(object, damage) != 0)
    {
        uint32 voice = audio_find_voice();
        const RESOURCE *resource = object->resource;
        const SOUND_BANK *bank = resource->sound_bank;
        audio_play_at_point(voice, bank, 6, object->transform.t);
    }
    return 0;
}

static uint32 hoover_arch_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x000011B0, "HOOVRDAM.DLL");
    if (mode == 0 && val != 0)
    {
        uint32 phase = object->phase;
        uint32 frame = game_clock.sim_tick;
        sint32 s = (sint16)rsin((((frame + phase) << 7) & 0x3F80) >> 2);
        uint32 y = object->pos.y;
        uint32 flags = object->flags;
        uint32 volume;
        object->transform.t[1] = y + s * 10;
        if ((flags & 0x20000) == 0)
            object->flags = flags & 0xFFFEFFFF;
        flags = object->flags;
        object->flags = flags & 0xFFFDFFFF;
        volume = audio_loop_volume(object->transform.t);
        audio_set_voice_volume(object->voice, volume, volume);
    }
    else if (mode == 3)
    {
        uint32 flags = object->flags;
        if ((flags & 0x10000) == 0)
        {
            OBJECT *other = event->contact->object;
            uint32 voice;
            const SOUND_BANK *bank;
            effect_spawn_sparks(other->transform.t);
            voice = audio_find_voice();
            other = event->contact->object;
            bank = audio_playback.main_bank;
            audio_play_at_point(voice, bank, 65, other->transform.t);
        }
        flags = object->flags;
        object->flags = flags | 0x30000;
    }
    else if (mode == 1)
    {
        uint32 flags = object->flags;
        uint32 y = object->pos.y;
        uint32 voice;
        const RESOURCE *resource;
        const SOUND_BANK *bank;
        object->kind = 7;
        object->health = 10;
        object->flags = flags | 0x80;
        object->pos.y = y - 40960;
        voice = audio_find_voice();
        resource = object->resource;
        object->voice = voice;
        bank = resource->sound_bank;
        audio_start_voice((sint8)voice, bank, 2, 0, voice << 24);
    }
    else if (mode == 4)
    {
        audio_stop_voice(object->voice, 4);
    }
    return 0;
}

static uint32 hoover_transformer_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 result;
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x0000135C, "HOOVRDAM.DLL");
    if (mode == 3)
        result = object_apply_contact_damage(object, event->contact);
    else if (mode == 8)
        result = object_apply_damage(object, val);
    else
        return 0;
    if (result != 0)
    {
        sint32 kind = object->id;
        OBJECT *target = object_find_id(kind + 1000);
        if (target != 0)
            return object_remove_registered(target);
    }
    return 0;
}

static uint32 hoover_plant_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 result;
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x000013E0, "HOOVRDAM.DLL");
    if (mode == 3)
        result = object_apply_contact_damage(object, event->contact);
    else if (mode == 8)
        result = object_apply_damage(object, val);
    else
        return 0;
    if (result != 0)
    {
        sint32 kind = object->id;
        LEVEL_AREA *area = level_area_find(kind + 1000);
        if (area != 0)
            navigation_fill_area(&area->rect, 0);
        return 0xFFFFFFFF;
    }
    return 0;
}

static uint32 hoover_shock_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 target;
    static const uint8 dispatch[5] = {0, 1, 2, 3, 4};
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x00001464, "HOOVRDAM.DLL");
    if (mode >= 5)
        return 0;
    target = dispatch[mode];
    switch (target)
    {
        case 0:
        {
            uint32 z = object->transform.t[2];
            object->transform.t[2] = z - 15258;
            if (val != 0)
            {
                uint32 volume = audio_loop_volume(object->transform.t);
                audio_set_voice_volume(object->voice, volume, volume);
            }
        }
        break;
        case 3:
        {
            OBJECT *other = event->contact->object;
            if (other->kind == 2)
            {
                VEHICLE *vehicle = (VEHICLE *)other;
                const sint32 *point = other->transform.t;
                uint32 voice;
                const SOUND_BANK *bank;
                vehicle->rigid.velocity.v[1] = 0xFFF70F80;
                effect_spawn_sparks(point);
                voice = audio_find_voice();
                bank = audio_playback.main_bank;
                audio_play_at_point(voice, bank, 65, point);
            }
        }
        break;
        case 2:
            object_remove_registered(object);
            break;
        case 1:
        {
            uint32 voice = audio_find_voice();
            const RESOURCE *resource = object->resource;
            const SOUND_BANK *bank;
            object->voice = voice;
            bank = resource->sound_bank;
            audio_start_voice((sint8)voice, bank, 2, 0, voice << 24);
        }
        break;
        case 4:
            audio_stop_voice(object->voice, 0);
            break;
        case 255:
            break;
        default:
            abort();
    }
    return 0;
}

static const OBJECT_HANDLER hoover_shock_handler = {hoover_shock_callback};

static uint32 hoover_lever_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x00001580, "HOOVRDAM.DLL");
    if (mode == 0)
    {
        sint32 state = (sint8)object->state;
        uint32 raw = (uint16)object->rotation.z;
        sint16 angle = state != 0 ? raw + 16 : raw - 16;
        object->rotation.z = angle;
        if ((state != 0 && angle >= 513) || (state == 0 && angle < -512))
        {
            RESOURCE *asset = object->resource;
            OBJECT *child = object_create_hierarchy(asset, 607, &object_base_type, 8);
            uint32 flags = child->flags;
            uint32 coord;
            uint32 voice;
            const SOUND_BANK *table;
            child->kind = 7;
            child->health = 25;
            child->flags = flags | 0x184;
            coord = object->pos.x;
            child->pos.x = coord;
            coord = object->pos.y;
            child->pos.y = coord + 86016;
            coord = object->pos.z;
            child->handler = &hoover_shock_handler;
            child->pos.z = coord;
            object_disable_updates(object);
            object_activate(child);
            object_schedule(child, 512);
            voice = audio_find_voice();
            table = audio_playback.main_bank;
            audio_play_at_point(voice, table, 65, child->pos.v);
        }
        object_update_matrix(object);
    }
    else if (mode == 3)
    {
        uint32 state = object->state;
        uint32 flags = object->flags;
        object->state = state ^ 1;
        object->flags = flags | 0x20;
        object_schedule(object, 240);
        object_enable_updates(object);
    }
    else if (mode == 1)
    {
        object->kind = 3;
    }
    else if (mode == 2)
    {
        uint32 flags = object->flags;
        object->flags = flags & 0xFFFFFFDF;
    }
    return 0;
}

static uint32 hoover_barricade_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 result;
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x00001A98, "HOOVRDAM.DLL");
    if (mode == 3)
        result = object_apply_contact_damage(object, event->contact);
    else if (mode == 8)
        result = object_apply_damage(object, val);
    else
        return 0;
    if (result != 0)
    {
        PSX_RECT rect;
        sint32 x = object->pos.x;
        rect.x = x / 65536;
        x = object->pos.z;
        rect.y = x / 65536;
        rect.w = 1;
        rect.h = 1;
        navigation_fill_area(&rect, 0x8F80);
    }
    return 0;
}

const OBJECT_FACTORY hoovrdam_rain_factory = {&object_base_type, hoover_rain_create};
const OBJECT_HANDLER hoovrdam_rain_handler = {hoover_rain_callback};
const OBJECT_FACTORY hoovrdam_parking_meter_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER hoovrdam_parking_meter_1_handler = {hoover_meter_callback};
const OBJECT_FACTORY hoovrdam_arch_transf_factory = {&object_base_type, NULL};
const OBJECT_HANDLER hoovrdam_arch_transf_handler = {hoover_arch_callback};
const OBJECT_FACTORY hoovrdam_transformer_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER hoovrdam_transformer_1_handler = {hoover_transformer_callback};
const OBJECT_FACTORY hoovrdam_powe_plant_l_factory = {&object_base_type, NULL};
const OBJECT_HANDLER hoovrdam_powe_plant_l_handler = {hoover_plant_callback};
const OBJECT_FACTORY hoovrdam_dam_lever_factory = {&object_base_type, NULL};
const OBJECT_HANDLER hoovrdam_dam_lever_handler = {hoover_lever_callback};
const OBJECT_FACTORY hoovrdam_barracade_lg_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER hoovrdam_barracade_lg_1_handler = {hoover_barricade_callback};

static sint32 hoover_wrapped_abs(uint32 val)
{
    return (sint32)val < 0 ? (sint32)(-val) : (sint32)val;
}

static uint32 hoover_pipe_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x00001734, "HOOVRDAM.DLL");
    if (mode == 3)
    {
        OBJECT *other = event->contact->object;
        if (other->kind == 2 && (object->flags & 0x10000) != 0)
        {
            VEHICLE *vehicle = (VEHICLE *)other;
            uint32 flags = other->flags;
            uint32 voice;
            RESOURCE *asset;
            const SOUND_BANK *table;
            uint32 carrier;
            FOLLOW_CAMERA *camera;
            sint32 dst_kind;
            sint32 src_kind;
            if ((flags & 0x2000000) != 0)
                return 0;
            voice = vehicle->aux_voice;
            if (voice == 0)
            {
                voice = audio_find_voice();
                vehicle->aux_voice = voice;
                voice &= 255;
            }
            asset = object->resource;
            table = asset->sound_bank;
            audio_start_voice(voice, table, 3, 0, 0);
            voice = audio_find_voice();
            asset = object->resource;
            table = asset->sound_bank;
            carrier = audio_start_voice_at_point(voice, table, 4, other->transform.t);
            audio_set_voice_volume(other->voice, 0, carrier);
            flags = other->flags;
            other->handler = &hoover_vehicle_return_handler;
            other->state = 8;
            other->flags = (flags | 0x3000020) & 0xFFFFFFFD;
            do
            {
                uint32 random = random_next();
                uint32 kind = ((random << 2) >> 15) + 60;
                vehicle->aux_kind = kind;
                dst_kind = kind & 255;
                src_kind = object->id;
            } while (dst_kind == src_kind);
            object_schedule(other, 60);
            camera = vehicle->camera;
            if (camera != 0)
            {
                TIMED_PATH_POINT *points = malloc(3u * sizeof(*points));
                if (points == NULL)
                    game_fatal("Cannot allocate camera path");
                uint32 kind = vehicle->aux_kind;
                OBJECT *dst = object_find_id(kind);
                uint32 x = camera->object.pos.x;
                uint32 y = camera->object.pos.y;
                uint32 z = camera->object.pos.z;
                uint32 coord;
                points[0].pos.x = x;
                points[0].pos.y = y;
                points[0].pos.z = z;
                points[0].time = 120;
                points[1].pos.x = 0x039F0000;
                points[1].pos.z = 0x05210000;
                points[1].pos.y = 0x0025F800;
                points[1].time = 240;
                coord = dst->pos.x;
                points[2].pos.x = coord;
                coord = dst->pos.y;
                points[2].pos.y = coord - 73728;
                coord = dst->pos.z;
                points[2].pos.z = coord + ((sint32)coord > 0x0520FFFF ? -327680 : 327680);
                points[2].time = 0;
                follow_camera_start_path(camera, points);
            }
        }
        else
        {
            object_apply_contact_damage(object, event->contact);
        }
    }
    else if (mode == 8)
    {
        XASSERT(event != NULL && event->contact != NULL && event->contact->object0 != NULL);
        if (event == NULL || event->contact == NULL || event->contact->object0 == NULL)
            game_fatal("Pipe outlet damage requires collision contact");
        OBJECT *attacker = event->contact->object0;
        if (attacker->kind == 2)
        {
            VEHICLE *vehicle = (VEHICLE *)attacker;
            sint32 yaw = object->rotation.y;
            uint32 velocity = vehicle->rigid.velocity.v[0];
            sint32 speed = yaw != 0 ? (sint32)(-velocity) : (sint32)velocity;
            if (speed > 390528)
            {
                uint32 y = attacker->transform.t[1];
                uint32 own_y = object->pos.y;
                if (hoover_wrapped_abs(y + 73728 - own_y) <= 65535)
                {
                    uint32 z = attacker->transform.t[2];
                    uint32 own_z = object->pos.z;
                    if (hoover_wrapped_abs(z - own_z) <= 40959)
                    {
                        uint32 flags = object->flags;
                        object->flags = flags | 0x10000;
                        object_schedule(object, 0);
                        return 1;
                    }
                }
            }
        }
        {
            uint32 flags = object->flags;
            object->flags = flags & 0xFFFEFFFF;
            object_apply_damage(object, val);
        }
    }
    else if (mode == 2)
    {
        uint32 flags = object->flags;
        object->flags = flags & 0xFFFEFFFF;
    }
    return 0;
}

const OBJECT_FACTORY hoovrdam_pipe_out_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER hoovrdam_pipe_out_1_handler = {hoover_pipe_callback};
