#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "effect.h"
#include "hoovrdam.h"

static const VECTOR3 hoover_damage_point = {
    .v = {0, 0, 0}
};

static void hoover_water_release(HOOVER_CONTROLLER *state)
{
    free(state->water);
    state->water = NULL;
}

static void hoover_controller_release(OBJECT *object)
{
    hoover_water_release((HOOVER_CONTROLLER *)object);
}

const OBJECT_TYPE hoover_controller_type = {sizeof(HOOVER_CONTROLLER), hoover_controller_release};

static sint32 hoover_vehicle_return_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    VEHICLE *vehicle = (VEHICLE *)object;
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x000006CC, "HOOVRDAM.DLL");
    if (mode == 0)
    {
        object->matrix.t[0] += vehicle->rigid.vel.x / 128;
        object->matrix.t[1] += vehicle->rigid.vel.y / 128;
        object->matrix.t[2] += vehicle->rigid.vel.z / 128;
        if (val != 0)
        {
            uint32 volume = audio_pos_volume(object->matrix.t);
            audio_set_voice_volume(vehicle->aux_voice, volume, volume);
        }
    }
    else if (mode == 2)
    {
        sint32 state = (sint8)(uint32)object->state;
        object->state += 1;
        if (state == 0 || state == 8)
        {
            uint32 kind = vehicle->aux_kind;
            OBJECT *target = object_find_id(kind);
            uint32 shift = (sint8)object->state == 1 ? 8 : 7;
            const OBJECT_TEMPLATE *desc;
            MATRIX matrix = {0};
            OBJECT *node;
            MODEL *model;
            object->state = 1;
            desc = object_find_template(target, 0x8000);
            object_compose_template_matrix(&matrix, target, desc, NULL);
            memcpy(object->matrix.m, matrix.m, sizeof(matrix.m));
            node = object->child;
            object->flags |= 2;
            while (node != 0)
            {
                model = node->model;
                model->render_flags = 0;
                node = node->next;
            }
            model = object->lod_model;
            if (model != 0)
                model->render_flags = 0;
            vehicle->rigid.vel.x = ((matrix.t[0] - object->matrix.t[0]) * 128) >> shift;
            vehicle->rigid.vel.y = ((matrix.t[1] - object->matrix.t[1]) * 128) >> shift;
            vehicle->rigid.vel.z = ((matrix.t[2] - object->matrix.t[2]) * 128) >> shift;
            vehicle->rigid.angular_vel.x = 0;
            vehicle->rigid.angular_vel.y = 0;
            vehicle->rigid.angular_vel.z = 0;
            object_schedule(object, 1u << shift);
        }
        else if (state == 1)
        {
            const RESOURCE *res = res_library[18];
            const SOUND_BANK *bank = res->sound_bank;
            audio_start_voice_at_point(vehicle->aux_voice, bank, 5, object->matrix.t);
            vehicle->aux_voice = 0;
            object->flags &= 0xFEFFFFFD;
            vehicle->rigid.vel.x = object->matrix.m[0][2] * 9155 / 32;
            vehicle->rigid.vel.y = object->matrix.m[1][2] * 9155 / 32;
            vehicle->rigid.vel.z = object->matrix.m[2][2] * 9155 / 32;
            object_schedule(object, 30);
        }
        else if (state == 2)
        {
            object->state = 0;
            object->flags &= 0xFFFFFFDF;
            vehicle_restore_handler(vehicle);
        }
    }
    return 0;
}

const OBJECT_HANDLER hoover_vehicle_return_handler = {hoover_vehicle_return_callback};

static sint32 hoover_controller_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    HOOVER_CONTROLLER *state = (HOOVER_CONTROLLER *)object;
    HOOVER_CONTROLLER *controller = (HOOVER_CONTROLLER *)level_objects.controller;
    const TERRAIN_SURFACE *surface = event != NULL ? event->surface : NULL;
    const sint32 *point = event != NULL ? event->point : NULL;
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x00000C30, "HOOVRDAM.DLL");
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
            {
                controller->contact_counter = random_next();
            }
            return 0;
        case 1:
        {
            OBJECT *src, *result;
            object->flags = 128;
            state->water = terrain_build_water_frames(50);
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
            RESOURCE *asset = owner->res;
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
            if ((surface != NULL ? terrain_surface_corner_word(surface, 2) : point[2]) - 82575360 > 0x540000)
            {
                OBJECT *root = object_hierarchy_root(object);
                VEHICLE *vehicle = (VEHICLE *)root;
                OBJECT *node;
                MODEL *model;
                uint32 voice;
                const SOUND_BANK *table;
                uint32 carrier;
                FOLLOW_CAMERA *camera;
                if ((root->flags & 0x2000000) != 0)
                    return 0;
                vehicle_apply_damage_if_vulnerable(vehicle, -150, hoover_damage_point.v, 0);
                effect_splash_create(1, root->matrix.t, level_objects.controller->res, 0x24D, 0x24C, 4, 60);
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
                table = res_library[18]->sound_bank;
                carrier = audio_start_voice(voice, table, 3, 0, 0);
                audio_set_voice_volume(root->voice, 0, carrier);
                root->handler = &hoover_vehicle_return_handler;
                root->state = 0;
                root->flags = (root->flags | 0x3000020) & 0xFFFFFFFD;
                vehicle->aux_kind = ((random_next() << 2) >> 15) + 60;
                vehicle->rigid.vel.x = 0;
                vehicle->rigid.vel.y = 117120;
                vehicle->rigid.vel.z = 0;
                object_schedule(root, 60);
                camera = vehicle->camera;
                if (camera != 0)
                {
                    TIMED_PATH_POINT *points = malloc(3 * sizeof(*points));
                    XASSERT(points != NULL);
                    uint32 kind = vehicle->aux_kind;
                    OBJECT *dst = object_find_id(kind);
                    sint32 x = camera->object.pos.x;
                    sint32 y = camera->object.pos.y;
                    sint32 z = camera->object.pos.z;
                    sint32 coord;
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
                    OBJECT *owner;
                    OBJECT *child;
                    if (parent->speed < 3814)
                    {
                        child = object_create_hierarchy(level_objects.controller->res, 0x24B, &object_base_type, 8);
                    }
                    else
                    {
                        owner = level_objects.controller;
                        child = object_create_hierarchy(owner->res, ((object->flags & 0x80000) != 0 ? 0x249 : 0x24A), &object_base_type, 8);
                        child->rot.y = matrix_get_yaw(&parent->rigid.object.matrix);
                    }
                    child->kind = 1;
                    child->flags = 36;
                    child->pos.x = (surface != NULL ? terrain_surface_corner_word(surface, 0) : point[0]);
                    child->pos.y = (surface != NULL ? terrain_surface_corner_word(surface, 1) : point[1]);
                    child->pos.z = (surface != NULL ? terrain_surface_corner_word(surface, 2) : point[2]);
                    child->handler = &object_anim_release_handler;
                    object_activate(child);
                }
            }
        }
            return 0;
        case 4:
            hoover_water_release(state);
            return 0;
        default:
            return 0;
    }
}

const OBJECT_FACTORY hoovrdam_hoovr_dam_factory = {&hoover_controller_type, NULL};
const OBJECT_HANDLER hoovrdam_hoovr_dam_handler = {hoover_controller_callback};

static OBJECT *hoover_rain_create(RESOURCE *res, uint32 idx)
{
    OBJECT *object = object_allocate(&object_base_type);
    object->res = res;
    object->tpl = idx;
    return object;
}

static sint32 hoover_rain_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x000003C4, "HOOVRDAM.DLL");
    if (mode == 1)
    {
        uint32 i;
        if ((sint8)match_state.mode >= 3)
        {
            object_dispose(object);
            return -1;
        }
        object->flags |= 0xA0;
        for (i = 0; i < 64; ++i)
        {
            RESOURCE *asset = object->res;
            uint32 kind = object->tpl;
            OBJECT *child = object_create_hierarchy(asset, kind, &object_base_type, 0);
            MODEL *model;
            child->flags |= 0x410;
            child->pos.x = (sint32)(random_next() << 17) >> 13;
            child->pos.y = (sint32)(random_next() << 17) >> 13;
            model = child->model;
            child->pos.z = (sint32)(random_next() << 17) >> 13;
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
        uint32 x = object->matrix.t[0];
        uint32 camera_y;
        uint32 camera_z;
        uint32 dx;
        uint32 dy;
        uint32 dz;
        VECTOR3 vector;
        SVECTOR angles;
        MATRIX matrix;
        OBJECT *node;
        camera_x += component << 6;
        dx = x - camera_x + val * 1525;
        vector.x = (sint32)dx / (sint32)val;
        camera_y = camera_view.pose.t[1];
        camera_y += (uint32)camera_view.pose.m[1][2] << 6;
        dy = object->matrix.t[1] - camera_y + val * 7629;
        vector.y = (sint32)dy / (sint32)val;
        camera_z = camera_view.pose.t[2];
        camera_z += (uint32)camera_view.pose.m[2][2] << 6;
        dz = object->matrix.t[2] - camera_z;
        vector.z = (sint32)dz / (sint32)val;
        matrix_rotate_long(&camera_view.view, vector.v, vector.v);
        object->matrix.t[0] = camera_x;
        object->matrix.t[1] = camera_y;
        object->matrix.t[2] = camera_z;
        angles.vx = ratan2(vector.z, vector.y);
        angles.vy = 0;
        angles.vz = 0u - ratan2(vector.x, vector.y);
        RotMatrixYXZ(&angles, &matrix);
        node = object->child;
        while (node != 0)
        {
            memcpy(node->matrix.m, matrix.m, sizeof(matrix.m));
            node->matrix.t[0] = (node->matrix.t[0] + dx + 0x20000 & 0x3FFFF) - 0x20000;
            node->matrix.t[1] = (node->matrix.t[1] + dy + 0x20000 & 0x3FFFF) - 0x20000;
            node->matrix.t[2] = (node->matrix.t[2] + dz + 0x20000 & 0x3FFFF) - 0x20000;
            node = node->next;
        }
    }
    return 0;
}

static sint32 hoover_meter_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 damage = (event != NULL ? event->val.scalar : 0);
    FUNCTION_MARKER(0x00001118, "HOOVRDAM.DLL");
    if (mode == 3)
    {
        OBJECT *other = event->contact->object;
        if (other->kind != 7)
            return 0;
        damage = other->counter;
    }
    else if (mode != 8)
    {
        return 0;
    }
    if (object_apply_damage(object, damage) != 0)
    {
        uint32 voice = audio_find_voice();
        const RESOURCE *res = object->res;
        const SOUND_BANK *bank = res->sound_bank;
        audio_play_at_point(voice, bank, 6, object->matrix.t);
    }
    return 0;
}

static sint32 hoover_arch_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x000011B0, "HOOVRDAM.DLL");
    if (mode == 0 && val != 0)
    {
        uint32 volume;
        object->matrix.t[1] = object->pos.y + (sint32)((sint16)rsin(((game_clock.sim_tick + object->phase) << 7 & 0x3F80) >> 2)) * 10;
        if ((object->flags & 0x20000) == 0)
            object->flags &= 0xFFFEFFFF;
        object->flags &= 0xFFFDFFFF;
        volume = audio_loop_volume(object->matrix.t);
        audio_set_voice_volume(object->voice, volume, volume);
    }
    else if (mode == 3)
    {
        if ((object->flags & 0x10000) == 0)
        {
            uint32 voice;
            const SOUND_BANK *bank;
            effect_spawn_sparks(event->contact->object->matrix.t);
            voice = audio_find_voice();
            bank = audio_playback.main_bank;
            audio_play_at_point(voice, bank, 65, event->contact->object->matrix.t);
        }
        object->flags |= 0x30000;
    }
    else if (mode == 1)
    {
        uint32 voice;
        const RESOURCE *res;
        const SOUND_BANK *bank;
        object->kind = 7;
        object->counter = 10;
        object->flags |= 0x80;
        object->pos.y -= 40960;
        voice = audio_find_voice();
        res = object->res;
        object->voice = voice;
        bank = res->sound_bank;
        audio_start_voice((sint8)voice, bank, 2, 0, voice << 24);
    }
    else if (mode == 4)
    {
        audio_stop_voice(object->voice, 4);
    }
    return 0;
}

static sint32 hoover_transformer_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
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

static sint32 hoover_plant_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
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
        return -1;
    }
    return 0;
}

static sint32 hoover_shock_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x00001464, "HOOVRDAM.DLL");
    switch (mode)
    {
        case 0:
        {
            object->matrix.t[2] -= 15258;
            if (val != 0)
            {
                uint32 volume = audio_loop_volume(object->matrix.t);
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
                const sint32 *point = other->matrix.t;
                uint32 voice;
                const SOUND_BANK *bank;
                vehicle->rigid.vel.y = 0xFFF70F80;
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
            const RESOURCE *res = object->res;
            const SOUND_BANK *bank;
            object->voice = voice;
            bank = res->sound_bank;
            audio_start_voice((sint8)voice, bank, 2, 0, voice << 24);
        }
        break;
        case 4:
            audio_stop_voice(object->voice, 0);
            break;
        default:
            return 0;
    }
    return 0;
}

const OBJECT_HANDLER hoover_shock_handler = {hoover_shock_callback};

static sint32 hoover_lever_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x00001580, "HOOVRDAM.DLL");
    if (mode == 0)
    {
        uint32 raw = (uint16)object->rot.z;
        sint16 angle = object->state != 0 ? raw + 16 : raw - 16;
        object->rot.z = angle;
        if (object->state != 0 && angle >= 513 || object->state == 0 && angle < -512)
        {
            RESOURCE *asset = object->res;
            OBJECT *child = object_create_hierarchy(asset, 607, &object_base_type, 8);
            uint32 voice;
            const SOUND_BANK *table;
            child->kind = 7;
            child->counter = 25;
            child->flags |= 0x184;
            child->pos.x = object->pos.x;
            child->pos.y = object->pos.y + 86016;
            child->handler = &hoover_shock_handler;
            child->pos.z = object->pos.z;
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
        object->state ^= 1;
        object->flags |= 0x20;
        object_schedule(object, 240);
        object_enable_updates(object);
    }
    else if (mode == 1)
    {
        object->kind = 3;
    }
    else if (mode == 2)
    {
        object->flags &= 0xFFFFFFDF;
    }
    return 0;
}

static sint32 hoover_barricade_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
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
        rect.x = object->pos.x / 65536;
        rect.y = object->pos.z / 65536;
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
    return (sint32)val < 0 ? (sint32)(0 - val) : (sint32)val;
}

static sint32 hoover_pipe_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x00001734, "HOOVRDAM.DLL");
    if (mode == 3)
    {
        OBJECT *other = event->contact->object;
        if (other->kind == 2 && (object->flags & 0x10000) != 0)
        {
            VEHICLE *vehicle = (VEHICLE *)other;
            uint32 voice;
            const SOUND_BANK *table;
            uint32 carrier;
            FOLLOW_CAMERA *camera;
            sint32 dst_kind;
            if ((other->flags & 0x2000000) != 0)
                return 0;
            voice = vehicle->aux_voice;
            if (voice == 0)
            {
                voice = audio_find_voice();
                vehicle->aux_voice = voice;
                voice &= 255;
            }
            table = object->res->sound_bank;
            audio_start_voice(voice, table, 3, 0, 0);
            voice = audio_find_voice();
            table = object->res->sound_bank;
            carrier = audio_start_voice_at_point(voice, table, 4, other->matrix.t);
            audio_set_voice_volume(other->voice, 0, carrier);
            other->handler = &hoover_vehicle_return_handler;
            other->state = 8;
            other->flags = (other->flags | 0x3000020) & 0xFFFFFFFD;
            do
            {
                uint32 kind = ((random_next() << 2) >> 15) + 60;
                vehicle->aux_kind = kind;
                dst_kind = kind & 255;
            } while (dst_kind == object->id);
            object_schedule(other, 60);
            camera = vehicle->camera;
            if (camera != 0)
            {
                TIMED_PATH_POINT *points = malloc(3 * sizeof(*points));
                XASSERT(points != NULL);
                uint32 kind = vehicle->aux_kind;
                OBJECT *dst = object_find_id(kind);
                sint32 x = camera->object.pos.x;
                sint32 y = camera->object.pos.y;
                sint32 z = camera->object.pos.z;
                sint32 coord;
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
                points[2].pos.z = (uint32)coord + (coord > 0x0520FFFF ? -327680 : 327680);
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

        OBJECT *attacker = event->contact->object0;
        if (attacker->kind == 2)
        {
            sint32 vel = ((VEHICLE *)attacker)->rigid.vel.x;
            if ((object->rot.y != 0 ? -vel : vel) > 390528)
            {
                if (hoover_wrapped_abs((uint32)attacker->matrix.t[1] + 73728 - object->pos.y) <= 65535)
                {
                    if (hoover_wrapped_abs(attacker->matrix.t[2] - (uint32)object->pos.z) <= 40959)
                    {
                        object->flags |= 0x10000;
                        object_schedule(object, 0);
                        return 1;
                    }
                }
            }
        }
        {
            object->flags &= 0xFFFEFFFF;
            object_apply_damage(object, val);
        }
    }
    else if (mode == 2)
    {
        object->flags &= 0xFFFEFFFF;
    }
    return 0;
}

const OBJECT_FACTORY hoovrdam_pipe_out_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER hoovrdam_pipe_out_1_handler = {hoover_pipe_callback};
