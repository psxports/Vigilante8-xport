#include <stdlib.h>
#include "game.h"
#include "follow_camera.h"

typedef struct SAND_FACTORY
{
    OBJECT object;
    uint16 *heights;
    sint32 max_height;
} SAND_FACTORY;

static const OBJECT_TYPE sand_factory_type = {sizeof(SAND_FACTORY), NULL};

static uint32 sand_factory_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    SAND_FACTORY *state = (SAND_FACTORY *)object;
    uint32 val = mode == 17 && event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x000000F4, "SANDFACT.DLL");
    if (mode - 1 >= 17)
        return 0;
    switch (mode)
    {
        case 1:
        {
            LEVEL_AREA *bounds = level_area_find(1);
            uint32 width = bounds->rect.w;
            uint32 height = bounds->rect.h;
            uint16 *saved;
            XASSERT((sint32)width > 0 && (sint32)height > 0);
            if ((sint32)width <= 0 || (sint32)height <= 0 || width * height > (size_t)-1 / sizeof(*saved))
                game_fatal("Invalid sand factory height extent");
            saved = malloc(width * height * sizeof(*saved));
            if (saved == NULL)
                game_fatal("Cannot allocate sand factory heights");
            sint32 maximum = 0;
            uint32 row = 0;
            sint32 limit = bounds->rect.h;
            if (limit > 0)
            {
                do
                {
                    uint32 column = 0;
                    limit = bounds->rect.w;
                    if (limit > 0)
                    {
                        do
                        {
                            uint32 left = bounds->rect.x;
                            uint32 top = bounds->rect.y;
                            const TERRAIN_SURFACE *material = terrain_cell_surface(left + column, top + row);
                            uint32 height_val = 0;
                            if ((sint16)material->properties[3] != 0)
                            {
                                left = bounds->rect.x;
                                top = bounds->rect.y;
                                height_val = *terrain_height_cell(left + column, top + row) & 0x7FF;
                                if (maximum < (sint32)height_val)
                                    maximum = height_val;
                            }
                            width = bounds->rect.w;
                            saved[column + row * width] = height_val;
                            limit = bounds->rect.w;
                            ++column;
                        } while ((sint32)column < limit);
                    }
                    limit = bounds->rect.h;
                    ++row;
                } while ((sint32)row < limit);
            }
            row = 0;
            limit = bounds->rect.h;
            if (limit > 0)
            {
                do
                {
                    uint32 column = 0;
                    sint32 column_limit = bounds->rect.w;
                    uint32 width_bits = (uint16)bounds->rect.w;
                    if (column_limit > 0)
                    {
                        do
                        {
                            width = (sint16)width_bits;
                            if (saved[column + row * width] != 0)
                            {
                                uint32 left = bounds->rect.x;
                                uint32 top = bounds->rect.y;
                                uint16 *cell = terrain_height_cell(left + column, top + row);
                                uint32 old_height = *cell;
                                sint32 difference = maximum - (sint32)(old_height & 0x7FF);
                                uint32 adjusted = maximum - difference / 5;
                                *cell = adjusted | (old_height & 0xF800);
                            }
                            column_limit = bounds->rect.w;
                            ++column;
                            width_bits = (uint16)bounds->rect.w;
                        } while ((sint32)column < column_limit);
                    }
                    limit = bounds->rect.h;
                    ++row;
                } while ((sint32)row < limit);
            }
            state->heights = saved;
            state->max_height = maximum;
            {
                OBJECT *src = object_list_get_id_first(&object_srcs, 256);
                OBJECT *active = pickup_spawn_from_src(0x7F000000, src);
                game_flow.pickups.weapons = active != 0;
            }
        }
        case 2:
        {
            LEVEL_AREA *bounds = level_area_find(1);
            sint32 limit = bounds->rect.h;
            uint16 *saved = state->heights;
            uint32 row = 0;
            if (limit > 0)
            {
                do
                {
                    uint32 column = 0;
                    sint32 column_limit = bounds->rect.w;
                    uint32 width_bits = (uint16)bounds->rect.w;
                    if (column_limit > 0)
                    {
                        do
                        {
                            uint32 width = (sint16)width_bits;
                            uint32 height = saved[column + row * width];
                            if (height != 0)
                            {
                                uint32 left = bounds->rect.x;
                                uint32 top = bounds->rect.y;
                                uint16 *cell = terrain_height_cell(left + column, top + row);
                                uint32 cur = *cell;
                                if (height < (cur & 0x7FF))
                                    *cell = cur - 1;
                            }
                            column_limit = bounds->rect.w;
                            ++column;
                            width_bits = (uint16)bounds->rect.w;
                        } while ((sint32)column < column_limit);
                    }
                    limit = bounds->rect.h;
                    ++row;
                } while ((sint32)row < limit);
            }
            {
                uint32 flags = object->flags;
                uint32 phase = object->state;
                object->flags = flags | 0x10000;
                object->state = phase - 1;
                if ((phase & 3) == 0)
                    vehicle_schedule_ai();
            }
            object_schedule(object, 60);
            return 0;
        }
        case 17:
        {
            if (val != 0 && object->kind == 7)
            {
                OBJECT *controller = level_objects.controller;
                if ((controller->flags & 0x10000) != 0)
                {
                    uint32 x = object->transform.t[0];
                    uint32 z = object->transform.t[2];
                    LEVEL_AREA *zone = level_area_at(x, z);
                    const TERRAIN_SURFACE *material;
                    OBJECT *child;
                    uint32 random;
                    uint32 voice;
                    const RESOURCE *resource;
                    const SOUND_BANK *bank;
                    uint32 flags;
                    sint32 maximum = 0;
                    uint32 row;
                    uint32 end;
                    uint32 changed = 0;
                    if (zone == 0)
                        return 0;
                    material = terrain_surface_at(x, z);
                    if ((sint16)material->properties[3] == 0)
                        return 0;
                    child = object_create_hierarchy(resource_library[18u], 146, &object_base_type, 8);
                    child->kind = 1;
                    child->flags = 52;
                    random = random_next();
                    child->pos.x = x + ((sint32)(random << 16) >> 15) - 0x8000;
                    random = random_next();
                    x = child->pos.x;
                    z += ((sint32)(random << 16) >> 15) - 0x8000;
                    child->pos.z = z;
                    child->pos.y = terrain_height_at(x, z);
                    child->handler = &object_animation_release_handler;
                    object_activate(child);
                    voice = audio_find_voice();
                    resource = child->resource;
                    bank = resource->sound_bank;
                    audio_play_at_point(voice, bank, 3, child->pos.v);
                    flags = object->flags;
                    object->flags = flags & 0xFFFEFFFF;
                    row = zone->rect.y;
                    end = row + zone->rect.h;
                    if (row < end)
                    {
                        do
                        {
                            uint32 column = zone->rect.x;
                            end = column + zone->rect.w;
                            if (column < end)
                            {
                                do
                                {
                                    uint32 left;
                                    uint32 width;
                                    sint32 height = terrain_height_val(column, row);
                                    if (height < maximum)
                                        height = maximum;
                                    left = zone->rect.x;
                                    width = zone->rect.w;
                                    ++column;
                                    end = left + width;
                                    maximum = height;
                                } while (column < end);
                            }
                            {
                                uint32 top = zone->rect.y;
                                uint32 height = zone->rect.h;
                                ++row;
                                end = top + height;
                            }
                        } while (row < end);
                        row = zone->rect.y;
                    }
                    end = row + zone->rect.h;
                    if (row < end)
                    {
                        do
                        {
                            uint32 column = zone->rect.x;
                            end = column + zone->rect.w;
                            if (column < end)
                            {
                                do
                                {
                                    const TERRAIN_SURFACE *material = terrain_cell_surface(column, row);
                                    if ((sint16)material->properties[3] != 0)
                                    {
                                        uint16 *cell = terrain_height_cell(column, row);
                                        uint32 height = *cell;
                                        if (((height + 5) & 0x7FF) < (uint32)maximum)
                                        {
                                            changed = 1;
                                            *cell = height + 5;
                                        }
                                    }
                                    {
                                        uint32 left = zone->rect.x;
                                        uint32 width = zone->rect.w;
                                        ++column;
                                        end = left + width;
                                    }
                                } while (column < end);
                            }
                            {
                                uint32 top = zone->rect.y;
                                uint32 height = zone->rect.h;
                                ++row;
                                end = top + height;
                            }
                        } while (row < end);
                    }
                    if (changed == 0 && zone->id == 0)
                    {
                        LEVEL_AREA *prev, *next;
                        navigation_fill_area(&zone->rect, 0x8F80);
                        prev = zone->prev;
                        next = zone->next;
                        next->prev = prev;
                        prev->next = next;
                        free(zone);
                    }
                    return 0;
                }
            }
            if (object->kind == 0)
            {
                uint32 kind = (uint16)object->id;
                if (kind - 114 < 2)
                {
                    LEVEL_AREA *zone = level_area_find(kind);
                    if (zone != 0)
                        navigation_fill_area(&zone->rect, 0);
                }
            }
            pickup_handle_destroyed_object(object);
            return 0;
        }
        case 4:
            free(state->heights);
            return 0;
        default:
            return 0;
    }
}

const OBJECT_FACTORY sandfact_sand_fact_factory = {&sand_factory_type, NULL};
const OBJECT_HANDLER sandfact_sand_fact_handler = {sand_factory_callback};

static uint32 sand_vehicle_launch_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event);
static const OBJECT_HANDLER sand_vehicle_launch_handler = {sand_vehicle_launch_callback};

static uint32 sand_elevator_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 target;
    uint32 val = event != NULL ? event->val.scalar : 0;
    static const uint8 dispatch[9] = {0, 255, 2, 3, 4, 255, 255, 255, 8};
    FUNCTION_MARKER(0x00000854, "SANDFACT.DLL");
    if (mode >= 9)
        return 0;
    target = dispatch[mode];
    switch (target)
    {
        case 0:
        {
            OBJECT *child = object->child;
            const MATRIX *matrix;
            const RESOURCE *resource;
            sint32 channel;
            const SOUND_BANK *bank;
            uint32 phase;
            if (val != 0)
            {
                uint32 volume;
                matrix = object_world_matrix(child);
                volume = audio_loop_volume(matrix->t);
                channel = object->voice;
                audio_set_voice_volume(channel, volume, volume);
            }
            if ((sint8)object->state != 0)
            {
                uint32 y = child->transform.t[1];
                sint32 limit = child->pos.y;
                y -= 915;
                child->transform.t[1] = y;
                if ((sint32)y >= limit)
                    return 0;
            }
            else
            {
                sint32 y = child->transform.t[1] + 915u;
                child->transform.t[1] = y;
                if (y < -32767)
                    return 0;
            }
            matrix = object_world_matrix(child);
            resource = object->resource;
            channel = object->voice;
            bank = resource->sound_bank;
            audio_start_voice_at_point(channel, bank, 1, matrix->t);
            object->voice = 0;
            object_disable_updates(object);
            phase = 1 - object->state;
            object->state = phase;
            if ((phase << 24) != 0)
                object_schedule(object, 300);
            return 0;
        }
        case 3:
        {
            OBJECT *other = event->contact->object;
            uint32 type = other->kind;
            if (type == 2)
            {
                OBJECT *child = event->contact->object0;
                OBJECT *cur = object->child;
                if (child == cur && (sint8)object->state == 0 && (object->flags & 0x80) != 0)
                {
                    const MATRIX *matrix = object_world_matrix(child);
                    const RESOURCE *resource = object->resource;
                    sint32 channel = object->voice;
                    const SOUND_BANK *bank = resource->sound_bank;
                    audio_start_voice_at_point(channel, bank, 1, matrix->t);
                    object->voice = 0;
                    object_disable_updates(object);
                    object->state = 1;
                    object_schedule(object, 30);
                    type = other->kind;
                }
            }
            if (type != 7)
                return 0;
            val = other->health;
        }
        case 8:
            if (object_apply_damage(object, val) != 0)
            {
                uint32 flags = object->flags & 0x80;
                uint32 carrier = flags;
                sint32 channel;
                object->state = 0xFF;
                if (flags != 0)
                    carrier = object_disable_updates(object);
                channel = object->voice;
                audio_stop_voice(channel, carrier);
                object->voice = 0;
            }
            if ((sint8)object->state != 0)
                return 0;
            {
                uint8 accumulated = object->phase + val;
                object->phase = accumulated;
                if (accumulated < 50)
                    return 0;
                object->phase = 0;
            }
        case 2:
            if (object->child != 0 && (object->flags & 0x80) == 0)
            {
                uint32 channel;
                OBJECT *child;
                const MATRIX *matrix;
                const RESOURCE *resource;
                const SOUND_BANK *bank;
                uint32 voice;
                object_enable_updates(object);
                channel = audio_find_voice();
                child = object->child;
                matrix = object_world_matrix(child);
                resource = object->resource;
                bank = resource->sound_bank;
                audio_start_voice_at_point(channel, bank, 1, matrix->t);
                voice = audio_find_voice();
                resource = object->resource;
                object->voice = voice;
                bank = resource->sound_bank;
                audio_start_voice((sint8)voice, bank, 2, 0, voice << 24);
            }
            return 0;
        case 4:
            audio_stop_voice(object->voice, 0);
            return 0;
        case 255:
            return 0;
        default:
            abort();
    }
}

static uint32 sand_conveyor_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x00000B34, "SANDFACT.DLL");
    if (mode == 0)
    {
        uint32 volume = audio_loop_volume(object->pos.v);
        sint32 channel;
        if (volume != 0)
        {
            channel = object->voice;
            audio_set_voice_volume(channel, volume, volume);
        }
        else
        {
            object_disable_updates(object);
            object_schedule(object, 120);
            channel = object->voice;
            audio_stop_voice(channel, 0);
            object->voice = 0;
        }
        return 0;
    }
    if (mode == 1)
    {
        object_schedule(object, object->phase + 120);
        return 0;
    }
    if (mode == 2)
    {
        uint32 volume = audio_loop_volume(object->pos.v);
        if (volume != 0)
        {
            uint32 channel;
            const RESOURCE *resource;
            const SOUND_BANK *bank;
            if (object->voice != 0)
                game_fatal("PROB!");
            channel = audio_find_voice();
            resource = object->resource;
            object->voice = channel;
            bank = resource->sound_bank;
            audio_start_voice((sint8)channel, bank, 0, volume, channel << 24);
            object_enable_updates(object);
        }
        else
        {
            object_schedule(object, 120);
        }
        return 0;
    }
    return object_default_callback(object, mode, event);
}

static uint32 sand_vehicle_launch_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    VEHICLE *vehicle = (VEHICLE *)object;
    FUNCTION_MARKER(0x00000C6C, "SANDFACT.DLL");
    if (mode == 0)
    {
        sint32 vx = vehicle->rigid.velocity.v[0];
        uint32 x = object->transform.t[0];
        sint32 vy = vehicle->rigid.velocity.v[1];
        uint32 y;
        sint32 vz;
        uint32 z;
        object->transform.t[0] = x + vx / 128;
        y = object->transform.t[1];
        vz = vehicle->rigid.velocity.v[2];
        object->transform.t[1] = y + vy / 128;
        z = object->transform.t[2];
        object->transform.t[2] = z + vz / 128;
    }
    else if (mode == 2)
    {
        uint32 flags = object->flags;
        if ((flags & 2) != 0)
        {
            sint32 nx;
            sint32 ny;
            sint32 nz;
            FOLLOW_CAMERA *attachment;
            uint32 voice;
            const RESOURCE *resource;
            const SOUND_BANK *bank;
            object->flags = flags & 0xFEFFFFFD;
            object_update_matrix(object);
            nx = object->transform.m[0][2];
            ny = object->transform.m[1][2];
            vehicle->rigid.velocity.v[0] = nx * 18310 / 32;
            vehicle->rigid.velocity.v[1] = ny * 18310 / 32;
            nz = object->transform.m[2][2];
            vehicle->rigid.velocity.v[2] = nz * 18310 / 32;
            attachment = vehicle->camera;
            if (attachment != 0)
                object_schedule(&attachment->object, 60);
            object_schedule(object, 30);
            voice = audio_find_voice();
            resource = resource_library[18u];
            bank = resource->sound_bank;
            audio_start_voice_at_point(voice, bank, 4, object->transform.t);
        }
        else
        {
            object->flags = flags & 0xFFFFFFDF;
            vehicle_restore_handler(vehicle);
        }
    }
    return 0;
}

static uint32 sand_launch_pad_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 matrix_tx, object_coord, upper_coord;
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x00000E54, "SANDFACT.DLL");
    if (mode == 3)
    {
        const COLLISION_SHAPE *contact = event->contact->shape0;
        OBJECT *other;
        if (contact->kind == 1 && contact->count != 0 && (other = event->contact->object, other->kind == 2))
        {
            VEHICLE *vehicle = (VEHICLE *)other;
            FOLLOW_CAMERA *attachment = vehicle->camera;
            const COLLISION_BOUNDS *bounds = &((const COLLISION_BOX *)contact)->bounds;
            const OBJECT_TEMPLATE *desc = object_find_template(object, 0x8000);
            uint32 voice = audio_find_voice();
            const RESOURCE *resource = object->resource;
            const SOUND_BANK *bank = resource->sound_bank;
            uint32 carrier;
            uint32 flags;
            VECTOR3 point;
            VECTOR3 t;
            MATRIX matrix = {0};
            uint32 lower_coord;
            uint32 matrix_ty;
            carrier = audio_start_voice_at_point(voice, bank, 5, other->transform.t);
            voice = other->voice;
            audio_set_voice_volume(voice, 0, carrier);
            flags = other->flags;
            other->handler = &sand_vehicle_launch_handler;
            vehicle->rigid.velocity.v[0] = 0;
            other->flags = flags | 0x3000022;
            vehicle->rigid.velocity.v[1] = 0x1C980;
            vehicle->rigid.velocity.v[2] = 0;
            if (attachment != 0)
            {
                flags = attachment->object.flags;
                attachment->velocity.x = 0;
                attachment->object.flags = flags | 0xC0000;
                attachment->velocity.y = 0xFE37;
                attachment->velocity.z = 0xF415;
            }
            lower_coord = bounds->lower.x;
            upper_coord = bounds->upper.x;
            point.v[0] = (sint32)(lower_coord + upper_coord) / 2;
            point.v[1] = bounds->upper.y;
            lower_coord = bounds->lower.z;
            upper_coord = bounds->upper.z;
            point.v[2] = (sint32)(lower_coord + upper_coord) / 2;
            matrix_transform_long(&object->transform.sdk, point.v, t.v);
            object_coord = other->transform.t[0];
            vehicle->rigid.velocity.v[0] = (t.v[0] - object_coord) << 1;
            object_coord = other->transform.t[1];
            vehicle->rigid.velocity.v[1] = (t.v[1] - object_coord) << 1;
            object_coord = other->transform.t[2];
            vehicle->rigid.velocity.v[2] = (t.v[2] - object_coord) << 1;
            object_compose_template_matrix(&matrix, object, desc, NULL);
            matrix_tx = matrix.t[0];
            matrix_ty = matrix.t[1];
            carrier = matrix.t[2];
            other->pos.x = matrix_tx;
            other->pos.y = matrix_ty;
            other->pos.z = carrier;
            other->rotation = desc->rotation;
            object_schedule(other, 64);
            return 0;
        }
        other = event->contact->object;
        if (other->kind != 7)
            return 0;
        val = other->health;
    }
    else if (mode != 8)
    {
        return 0;
    }
    object_apply_damage(object, val);
    return 0;
}

static uint32 sand_door_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x000010C4, "SANDFACT.DLL");
    return mode == 3 ? object_apply_contact_damage(object, event->contact) : 0;
}

const OBJECT_FACTORY sandfact_m2_elevator_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER sandfact_m2_elevator_1_handler = {sand_elevator_callback};
const OBJECT_FACTORY sandfact_m2_conveyor_factory = {&object_base_type, NULL};
const OBJECT_HANDLER sandfact_m2_conveyor_handler = {sand_conveyor_callback};
const OBJECT_FACTORY sandfact_factory_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER sandfact_factory_1_handler = {sand_launch_pad_callback};
const OBJECT_FACTORY sandfact_factory_door_factory = {&object_base_type, NULL};
const OBJECT_HANDLER sandfact_factory_door_handler = {sand_door_callback};
