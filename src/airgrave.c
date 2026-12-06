#include <stdlib.h>
#include <string.h>
#include "game.h"

typedef struct AIRGRAVE_BOMBER
{
    RIGID_OBJECT rigid;
    OBJECT_REF target;
} AIRGRAVE_BOMBER;

typedef struct AIRGRAVE_BOMB
{
    OBJECT object;
    VECTOR3 velocity;
} AIRGRAVE_BOMB;

static const OBJECT_TYPE bomber_type = {sizeof(AIRGRAVE_BOMBER), NULL};
static const OBJECT_TYPE bomb_type = {sizeof(AIRGRAVE_BOMB), NULL};
static const OBJECT_HANDLER bomb_handler, smoke_handler, bomber_flight_handler;

static uint32 airgrave_smoke_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x00000C18, "AIRGRAVE.DLL");
    if (mode == 0)
        object->transform.t[1] = object->transform.t[1] - 1525u;
    else if (mode == 5)
    {
        object_remove_registered(object);
        return 0xFFFFFFFF;
    }
    return 0;
}

static uint32 airgrave_bomb_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    AIRGRAVE_BOMB *object = (AIRGRAVE_BOMB *)base;
    FUNCTION_MARKER(0x0000059C, "AIRGRAVE.DLL");
    if (mode == 0)
    {
        uint32 x = object->object.pos.x;
        uint32 dx = object->velocity.v[0];
        uint32 y;
        uint32 dy;
        uint32 z;
        uint32 dz;
        uint32 angle;
        sint32 ground;
        sint32 height;
        object->object.pos.x = x + dx;
        y = object->object.pos.y;
        dy = object->velocity.v[1];
        z = object->object.pos.z;
        object->object.pos.y = y + dy;
        dz = object->velocity.v[2];
        object->object.pos.z = z + dz;
        angle = ratan2(object->velocity.v[1], 7629);
        x = object->object.pos.x;
        z = object->object.pos.z;
        dy = object->velocity.v[1];
        object->object.rotation.x = -angle;
        object->velocity.v[1] = dy + 56;
        ground = terrain_height_at(x, z);
        height = object->object.pos.y;
        if (ground >= height)
        {
            object_update_matrix(base);
            return 0;
        }
    }
    else if (mode == 3)
    {
        OBJECT *other = event->contact->object;
        if (other->kind == 7)
            return 0;
    }
    else
    {
        return 0;
    }
    object_advance_damage_stage(base);
    object_remove_registered(base);
    return 0xFFFFFFFF;
}

static void airgrave_propellers(OBJECT *object, uint32 val)
{
    OBJECT *child;
    uint32 step;
    uint32 volume;
    if (val == 0)
        return;
    child = object->child;
    step = val << 8;
    while (child != 0)
    {
        if (child->id == 0)
        {
            child->rotation.z = (uint16)child->rotation.z + step;
            object_update_matrix(child);
        }
        child = child->next;
    }
    volume = audio_loop_volume(object->pos.v);
    audio_set_voice_volume(object->voice, volume << 1, volume);
}

static void airgrave_turn(AIRGRAVE_BOMBER *object, sint32 limit, uint32 next)
{
    uint32 yaw = (uint16)object->rigid.object.rotation.y;
    sint32 x_speed;
    sint32 z_speed;
    sint32 cur_yaw;
    object->rigid.object.rotation.y = yaw - 8;
    object_update_matrix(&object->rigid.object);
    x_speed = object->rigid.object.transform.m[0][2] * 3051 / 4096;
    z_speed = object->rigid.object.transform.m[2][2] * 3051 / 4096;
    object->rigid.velocity.v[0] = x_speed;
    cur_yaw = object->rigid.object.rotation.y;
    object->rigid.velocity.v[2] = z_speed;
    if (cur_yaw < limit)
        object->rigid.object.state = next;
}

static uint32 airgrave_bomber_flight_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    AIRGRAVE_BOMBER *object = (AIRGRAVE_BOMBER *)base;
    uint32 val = mode == 0 && event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x0000068C, "AIRGRAVE.DLL");
    if (mode == 0)
    {
        if ((sint8)object->rigid.object.state != 0 && object->target.object == NULL)
        {
            object->rigid.object.state = 0;
            object_schedule(base, 600);
        }
        if ((sint8)object->rigid.object.state != 0)
        {
            OBJECT *target = object->target.object;
            uint32 x = object->rigid.object.pos.x;
            uint32 z = object->rigid.object.pos.z;
            uint32 target_x = target->pos.x;
            uint32 target_z = target->pos.z;
            sint32 dx = (target_x - x);
            sint32 dz = (target_z - z);
            uint32 angle = ratan2(dx, dz);
            uint32 yaw = (uint16)object->rigid.object.rotation.y;
            sint32 delta = (sint32)((angle - yaw) << 20) >> 16;
            sint32 desired = delta < -512 ? -512 : delta > 512 ? 512 : delta;
            sint32 old_roll = object->rigid.object.rotation.z;
            sint32 turn = (desired - old_roll) >> 4;
            uint32 roll;
            sint32 abs_dx;
            sint32 abs_dz;
            if (turn < -16)
                turn = -16;
            else if (turn > 16)
                turn = 16;
            roll = (uint16)object->rigid.object.rotation.z;
            yaw = (uint16)object->rigid.object.rotation.y;
            roll += turn;
            object->rigid.object.rotation.z = roll;
            object->rigid.object.rotation.y = yaw + ((sint32)(roll << 16) >> 22);
            abs_dx = dx < 0 ? (sint32)(0u - dx) : dx;
            abs_dz = dz < 0 ? (sint32)(0u - dz) : dz;
            if (abs_dx <= 0x1F3FFF && abs_dz <= 0x1F3FFF)
            {
                if ((game_clock.sim_tick & 31) == 0)
                {
                    AIRGRAVE_BOMB *bomb = (AIRGRAVE_BOMB *)object_create_hierarchy(base->resource, 219, &bomb_type, 0);
                    uint32 flags = bomb->object.flags;
                    uint32 kind, y, child_x, child_z;
                    bomb->object.kind = 7;
                    bomb->object.flags = flags | 0x80;
                    kind = (uint16)base->id;
                    bomb->object.handler = &bomb_handler;
                    bomb->object.health = 100;
                    bomb->object.id = kind;
                    child_x = base->pos.x;
                    y = base->pos.y;
                    child_z = base->pos.z;
                    bomb->object.pos.x = child_x;
                    bomb->object.pos.y = y;
                    bomb->object.pos.z = child_z;
                    bomb->object.rotation.y = (uint16)base->rotation.y;
                    bomb->velocity.v[0] = base->transform.m[0][2] * 7629 / 4096;
                    bomb->velocity.v[2] = base->transform.m[2][2] * 7629 / 4096;
                    bomb->velocity.v[1] = 0;
                    object_activate(&bomb->object);
                }
                {
                    uint32 target_y = target->pos.y;
                    uint32 y = object->rigid.object.pos.y;
                    if ((sint32)y < (sint32)(target_y - 143360))
                        object->rigid.object.pos.y = y + 1525;
                }
            }
            else
            {
                uint32 target_y = target->pos.y;
                uint32 y = object->rigid.object.pos.y;
                if ((sint32)(target_y - 409600) < (sint32)y)
                    object->rigid.object.pos.y = y - 3051;
            }
            if (target->health == 0 || (delta < 0 ? -delta : delta) > 16384)
            {
                object->rigid.object.state = 0;
                object_schedule(base, 600);
            }
        }
        else
        {
            sint32 old_roll = object->rigid.object.rotation.z;
            sint32 turn = -old_roll >> 4;
            uint32 roll;
            uint32 yaw;
            uint32 y;
            if (turn < -16)
                turn = -16;
            else if (turn > 16)
                turn = 16;
            roll = (uint16)object->rigid.object.rotation.z;
            yaw = (uint16)object->rigid.object.rotation.y;
            y = object->rigid.object.pos.y;
            roll += turn;
            object->rigid.object.rotation.z = roll;
            object->rigid.object.rotation.y = yaw + ((sint32)(roll << 16) >> 22);
            object->rigid.object.pos.y = y - 3051;
        }
        {
            sint32 x_speed = object->rigid.object.transform.m[0][2] * 7629 / 4096;
            sint32 z_speed = object->rigid.object.transform.m[2][2] * 7629 / 4096;
            uint32 x = object->rigid.object.pos.x;
            object->rigid.object.pos.x = x + x_speed;
            object->rigid.object.pos.z = (uint32)object->rigid.object.pos.z + z_speed;
        }
        object_update_matrix(base);
        if (val != 0)
        {
            OBJECT *child = object->rigid.object.child;
            uint32 step = val << 8;
            while (child != 0)
            {
                if (child->id == 0)
                {
                    child->rotation.z = (uint16)child->rotation.z + step;
                    object_update_matrix(child);
                }
                child = child->next;
            }
            {
                uint32 volume = audio_loop_volume(base->pos.v);
                audio_set_voice_volume(object->rigid.object.voice, volume << 1, volume);
            }
        }
    }
    else if (mode == 2)
    {
        OBJECT *target;
        LEVEL_AREA *node;
        uint32 x;
        uint32 z;
        if ((object->rigid.object.flags & 0x80) != 0)
        {
            uint32 result = object_disable_updates(base);
            uint32 flags;
            uint32 yaw;
            audio_stop_voice(object->rigid.object.voice, result);
            x = object->rigid.object.pos.x;
            z = object->rigid.object.pos.z;
            flags = object->rigid.object.flags;
            yaw = (uint16)object->rigid.object.rotation.y;
            object->rigid.object.voice = 0;
            object->rigid.object.flags = flags | 0x22;
            object->rigid.object.rotation.y = yaw ^ 0x800;
            object->rigid.object.pos.y = terrain_height_at(x, z) - 409600;
        }
        target = level_objects.player[PLAYER_SLOT_0] != NULL ? &level_objects.player[PLAYER_SLOT_0]->rigid.object : NULL;
        node = NULL;
        if (target != NULL)
        {
            x = target->transform.t[0];
            z = target->transform.t[2];
            node = level_area_at(x, z);
        }
        if (node == 0 || node->id != 0)
        {
            target = level_objects.player[PLAYER_SLOT_1] != NULL ? &level_objects.player[PLAYER_SLOT_1]->rigid.object : NULL;
            if (target == 0)
            {
                object->rigid.object.state = 0;
                object_schedule(base, 60);
                return 0;
            }
            x = target->transform.t[0];
            z = target->transform.t[2];
            node = level_area_at(x, z);
            if (node == 0 || node->id != 0)
            {
                object->rigid.object.state = 0;
                object_schedule(base, 60);
                return 0;
            }
        }
        {
            uint32 count = object->rigid.object.state + 1;
            object->rigid.object.state = count;
            if ((count & 255) == 1)
            {
                object_schedule(base, 120);
            }
            else
            {
                uint32 flags = object->rigid.object.flags;
                uint32 voice;
                const RESOURCE *desc;
                const SOUND_BANK *table;
                object_ref_set(&object->target, base, target);
                object->rigid.object.flags = flags & ~0x22;
                voice = audio_find_voice();
                desc = object->rigid.object.resource;
                object->rigid.object.voice = voice;
                table = desc->sound_bank;
                audio_start_voice((sint8)voice, table, 1, 0, voice << 24);
                object_enable_updates(base);
            }
        }
    }
    return 0;
}

static uint32 airgrave_bomber_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    AIRGRAVE_BOMBER *object = (AIRGRAVE_BOMBER *)base;
    COLLISION_RESULT *resolved;
    uint32 val = (mode == 0 || mode == 8) && event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x00000C70, "AIRGRAVE.DLL");
    if (mode >= 9)
        return 0;
    switch (mode)
    {
        case 0:
        {
            sint32 state;
            if ((sint8)object->rigid.object.state >= 0)
            {
                uint32 x = object->rigid.object.pos.x;
                uint32 vx = object->rigid.velocity.v[0];
                uint32 y;
                uint32 vy;
                uint32 z;
                uint32 vz;
                object->rigid.object.pos.x = x + vx;
                y = object->rigid.object.pos.y;
                vy = object->rigid.velocity.v[1];
                z = object->rigid.object.pos.z;
                object->rigid.object.pos.y = y + vy;
                vz = object->rigid.velocity.v[2];
                object->rigid.object.pos.z = z + vz;
                x = object->rigid.object.pos.x;
                y = object->rigid.object.pos.y;
                z = object->rigid.object.pos.z;
                object->rigid.object.transform.t[0] = x;
                object->rigid.object.transform.t[1] = y;
                object->rigid.object.transform.t[2] = z;
            }
            state = (sint8)(object->rigid.object.state + 1);
            if ((uint32)state < 10)
            {
                switch (state)
                {
                    case 0:
                    {
                        uint32 phase;
                        uint32 frame;
                        object_step_corner_physics(&object->rigid, &((const COLLISION_BOX *)base->shape.recs)->bounds);
                        phase = object->rigid.object.phase;
                        frame = game_clock.sim_tick;
                        if (((frame - phase) & 3) == 0)
                        {
                            OBJECT *child = object_create_hierarchy(resource_library[14u], 33, &object_base_type, 8);
                            uint32 flags = child->flags;
                            uint32 x;
                            uint32 y;
                            uint32 z;
                            frame = game_clock.sim_tick;
                            child->flags = flags | 0x4B4;
                            x = object->rigid.object.transform.t[0];
                            y = object->rigid.object.transform.t[1];
                            z = object->rigid.object.transform.t[2];
                            child->pos.x = x;
                            child->pos.y = y;
                            child->pos.z = z;
                            child->rotation.z = frame * 96;
                            child->handler = &smoke_handler;
                            object_activate(child);
                        }
                    }
                        return 0;
                    case 1:
                    {
                        sint32 speed = object->rigid.velocity.v[0] + 32u;
                        object->rigid.velocity.v[0] = speed;
                        if (speed >= 15259)
                            object->rigid.object.state = 1;
                    }
                    break;
                    case 2:
                    {
                        uint32 roll = (uint16)object->rigid.object.rotation.z;
                        uint32 yaw = (uint16)object->rigid.object.rotation.y;
                        sint32 velocity;
                        sint32 x_speed;
                        sint32 z_speed;
                        sint32 cur_roll;
                        object->rigid.object.rotation.z = roll + 1;
                        object->rigid.object.rotation.y = yaw + 1;
                        object_update_matrix(base);
                        velocity = object->rigid.velocity.v[1];
                        if (velocity >= -1982)
                            object->rigid.velocity.v[1] = velocity - 6u;
                        x_speed = object->rigid.object.transform.m[0][2] * 15258 / 4096;
                        z_speed = object->rigid.object.transform.m[2][2] * 15258 / 4096;
                        object->rigid.velocity.v[0] = x_speed;
                        cur_roll = object->rigid.object.rotation.z;
                        object->rigid.velocity.v[2] = z_speed;
                        if (cur_roll >= 342)
                            object->rigid.object.state = 2;
                    }
                    break;
                    case 3:
                    {
                        uint32 edge = game_flow.level_bounds.x_max;
                        uint32 x = object->rigid.object.pos.x;
                        if (edge + 0x400000 < x)
                        {
                            uint32 ground;
                            uint32 vy;
                            object->rigid.object.rotation.x = 0;
                            object->rigid.object.rotation.y = 0xFC00;
                            object->rigid.object.rotation.z = 0;
                            object->rigid.velocity.v[0] = 0xFFFFC466;
                            object->rigid.velocity.v[1] = 1983;
                            object->rigid.velocity.v[2] = 0;
                            object->rigid.object.pos.x = 80939368;
                            ground = terrain_height_at(0x4018000, 0x3C50000);
                            vy = object->rigid.velocity.v[1];
                            object->rigid.object.pos.z = 0x3C50000;
                            object->rigid.object.pos.y = ground - vy * 900;
                            object->rigid.object.state = 3;
                            object_update_matrix(base);
                        }
                    }
                    break;
                    case 4:
                    {
                        uint32 x = object->rigid.object.pos.x;
                        uint32 z = object->rigid.object.pos.z;
                        sint32 ground = terrain_height_at(x, z);
                        sint32 y = object->rigid.object.pos.y;
                        if (y >= ground)
                        {
                            object->rigid.velocity.v[1] = 0;
                            object->rigid.object.state = 4;
                        }
                    }
                    break;
                    case 5:
                    {
                        sint32 speed = object->rigid.velocity.v[0] + 24u;
                        object->rigid.velocity.v[0] = speed;
                        if (speed >= -3051)
                            object->rigid.object.state = 5;
                    }
                    break;
                    case 6:
                        if (object->rigid.object.pos.x <= 0x3A44B28)
                            object->rigid.object.state = 6;
                        break;
                    case 7:
                        airgrave_turn(object, -2047, 7);
                        break;
                    case 8:
                        if (object->rigid.object.pos.z <= 0x39ACB28)
                            object->rigid.object.state = 8;
                        break;
                    case 9:
                        airgrave_turn(object, -3071, 0);
                        break;
                    default:
                        abort();
                }
            }
            airgrave_propellers(base, val);
        }
            return 0;
        case 1:
            object->rigid.inverse_inertia.x = 64;
            object->rigid.inverse_inertia.y = 64;
            object->rigid.inverse_inertia.z = 64;
            if ((sint8)object->rigid.object.state != 0)
            {
                uint32 flags = object->rigid.object.flags;
                object->rigid.object.handler = &bomber_flight_handler;
                object->rigid.object.state = 0;
                object->rigid.object.flags = flags | 0x12A;
                object_schedule(base, 60);
            }
            else
            {
                uint32 flags = object->rigid.object.flags;
                uint32 voice;
                const RESOURCE *desc;
                const SOUND_BANK *table;
                object->rigid.object.flags = flags | 0x188;
                voice = audio_find_voice();
                desc = object->rigid.object.resource;
                object->rigid.object.voice = voice;
                table = desc->sound_bank;
                audio_start_voice((sint8)voice, table, 1, 0, voice << 24);
            }
            {
                MODEL *model = model_create_from_table(base->resource, 224);
                object_create_unit_ground_model(base, model);
            }
            return 0;
        case 2:
            object_advance_damage_stage(base);
            object_remove_registered(base);
            return 0xFFFFFFFF;
        case 3:
        {
            COLLISION_CONTACT *contact = event->contact;
            uint32 enabled = contact->shape0->count;
            OBJECT *other = contact->object;
            uint32 kind = other->kind;
            if (enabled != 0 && kind == 2)
            {
                VECTOR3 force;
                uint32 voice;
                const RESOURCE *desc;
                const SOUND_BANK *table;
                col_resolve_contact(base, contact);
                resolved = &contact->result;
                force.v[0] = resolved->point.x < 0 ? -524288 : 524288;
                force.v[1] = -262144;
                force.v[2] = 262144;
                matrix_rotate_long(&base->transform.sdk, force.v, force.v);
                matrix_transform_long(&base->transform.sdk, resolved->point.v, resolved->point.v);
                object_apply_force(&((VEHICLE *)other)->rigid, force.v, resolved->point.v);
                matrix_inverse_transform_long(&other->transform.sdk, resolved->point.v, resolved->point.v);
                voice = audio_find_voice();
                desc = object->rigid.object.resource;
                table = desc->sound_bank;
                audio_start_voice_at_point(voice, table, 3, resolved->point.v);
                effect_spawn_sparks(resolved->point.v);
                vehicle_apply_damage((VEHICLE *)other, -100, resolved->point.v, 1);
                return 0;
            }
            if (kind != 7)
                return 0;
            val = other->health;
        }
            /* continue with the damage path */
        case 8:
            if (object_apply_damage(base, val) != 0)
            {
                uint32 vx = object->rigid.velocity.v[0];
                uint32 vy = object->rigid.velocity.v[1];
                uint32 vz = object->rigid.velocity.v[2];
                uint32 i;
                object->rigid.object.state = 255;
                object->rigid.velocity.v[0] = vx << 7;
                object->rigid.velocity.v[1] = vy << 7;
                object->rigid.velocity.v[2] = vz << 7;
                object_schedule(base, 300);
                for (i = 0; i < 3; ++i)
                {
                    VECTOR3 velocity;
                    uint32 random = random_next();
                    velocity.v[0] = ((sint32)(random * 3051) >> 15) - 1525;
                    velocity.v[1] = -4577;
                    random = random_next();
                    velocity.v[2] = ((sint32)(random * 3051) >> 15) - 1525;
                    pickup_spawn_falling(0x7F780000, base->pos.v, velocity.v);
                }
                audio_stop_voice(object->rigid.object.voice, 0);
                object->rigid.object.voice = 0;
            }
            return 0;
        case 4:
            audio_stop_voice(object->rigid.object.voice, 0);
            return 0;
        default:
            return 0;
    }
}

static OBJECT *airgrave_bomber_create(RESOURCE *resource, uint32 idx)
{
    return object_create_hierarchy(resource, idx & 0xFFFFu, &bomber_type, 0);
}

const OBJECT_FACTORY airgrave_b17_1_factory = {&bomber_type, airgrave_bomber_create};
const OBJECT_HANDLER airgrave_b17_1_handler = {airgrave_bomber_callback};
static const OBJECT_HANDLER bomber_flight_handler = {airgrave_bomber_flight_callback};
static const OBJECT_HANDLER bomb_handler = {airgrave_bomb_callback};
static const OBJECT_HANDLER smoke_handler = {airgrave_smoke_callback};

static const VECTOR3 crane_impulse = {{0, 65536, 0}};
static const VECTOR3 crane_damage_point = {{0, 0, 0}};

static uint32 airgrave_crane_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 val = mode == 8 && event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x00000228, "AIRGRAVE.DLL");
    if (mode == 0)
    {
        OBJECT *child = object->child;
        OBJECT *part = child->child;
        uint32 pos = part->transform.t[1];
        uint32 velocity = part->pos.x;
        sint32 state = (sint8)part->state;
        pos += velocity;
        part->transform.t[1] = pos;
        if (state == 0)
        {
            sint32 cur = part->transform.t[1];
            sint32 limit = part->pos.z;
            part->pos.x = velocity + 270;
            if (limit < cur)
            {
                sint32 child_state;
                uint32 full;
                sint32 root_state;
                uint32 health;
                sint32 numerator;
                sint32 denominator;
                sint32 quotient;
                const MATRIX *matrix;
                uint32 voice;
                const RESOURCE *desc;
                const SOUND_BANK *sound;
                part->transform.t[1] = limit;
                child_state = (sint8)child->state;
                full = object->attributes;
                root_state = (sint8)object->state;
                health = object->health;
                health += full * (child_state - 1);
                numerator = (-(health * 6103));
                denominator = (full * (root_state - 1));
                if (denominator == 0)
                    quotient = numerator < 0 ? 1 : -1;
                else if (numerator == (sint32)0x80000000 && denominator == -1)
                    quotient = numerator;
                else
                    quotient = numerator / denominator;
                part->state = 1;
                part->pos.x = quotient;
                matrix = object_world_matrix(part);
                voice = audio_find_voice();
                desc = object->resource;
                sound = desc->sound_bank;
                audio_play_at_point(voice, sound, 0, matrix->t);
                effect_spawn_at(matrix->t, 23);
            }
        }
        else
        {
            sint32 limit = part->pos.y;
            if ((sint32)pos < limit)
            {
                part->transform.t[1] = limit;
                part->pos.x = 0;
                part->state = 0;
            }
        }
        if (object->health != 0 && (object->flags & 0x4000) != 0)
        {
            VEHICLE *target = level_objects.player[PLAYER_SLOT_0];
            uint32 x = object->pos.x;
            uint32 z = object->pos.z;
            uint32 target_x = target->rigid.object.pos.x;
            uint32 target_z = target->rigid.object.pos.z;
            uint32 angle = ratan2((target_x - x), (target_z - z));
            uint32 root_yaw = (uint16)object->rotation.y;
            uint32 child_yaw = (uint16)child->rotation.y;
            sint32 turn = (sint32)((angle - root_yaw - (child_yaw - 2048)) << 20) >> 24;
            child->rotation.y = child_yaw + turn;
            object_update_matrix(child);
        }
    }
    else if (mode == 1)
    {
        OBJECT *child = object->child;
        OBJECT *part = child->child;
        const MATRIX *matrix = object_world_matrix(part);
        uint32 x = matrix->t[0];
        uint32 z = matrix->t[2];
        uint32 ground = terrain_height_at(x, z);
        uint32 matrix_y = matrix->t[1];
        uint32 bottom = part->pos.y;
        uint32 count;
        uint32 flags;
        part->pos.z = ground - matrix_y + bottom;
        count = object_count_damage_stages(child);
        child->state = count;
        flags = object->flags;
        object->state = count + 1;
        object->flags = (flags & ~4) | 0x80;
    }
    else if (mode == 3 || mode == 8)
    {
        uint32 damage = val;
        if (mode == 3)
        {
            OBJECT *other = event->contact->object;
            uint32 kind = other->kind;
            if (kind == 2)
            {
                OBJECT *child = object->child;
                OBJECT *hit = event->contact->object0;
                OBJECT *part = child->child;
                if (hit == part)
                {
                    const MATRIX *matrix = object_world_matrix(hit);
                    object_apply_force(&((VEHICLE *)other)->rigid, crane_impulse.v, matrix->t);
                    vehicle_apply_damage_if_vulnerable((VEHICLE *)other, -12, crane_damage_point.v, 1);
                }
                return 0;
            }
            if (kind != 7)
                return 0;
            damage = other->health;
        }
        {
            uint32 health = object->health;
            if ((sint32)health >= (sint32)damage)
            {
                object->health = health - damage;
            }
            else
            {
                OBJECT *child = object->child;
                sint32 state = (sint8)child->state;
                OBJECT *part = child->child;
                if (state != 0)
                {
                    sint32 part_state = (sint8)part->state;
                    uint32 pos = part->transform.t[1];
                    uint32 velocity = part->pos.x;
                    uint32 limit = part->pos.z;
                    object_advance_damage_stage(child);
                    part = child->child;
                    if (part != 0)
                    {
                        uint32 count = child->state - 1;
                        child->state = count;
                        if ((count & 255) != 0)
                        {
                            part->state = part_state;
                            part->transform.t[1] = pos;
                            part->pos.x = velocity;
                            part->pos.z = limit;
                            object->health = object->attributes;
                            return 0;
                        }
                    }
                    object_disable_updates(object);
                    object->health = 0;
                }
            }
        }
    }
    return 0;
}

static uint32 airgrave_controller_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x000000EC, "AIRGRAVE.DLL");
    if (mode == 1)
    {
        OBJECT *src = object_list_get_id_first(&object_srcs, 0x100);
        OBJECT *result = pickup_spawn_from_src(0x7F000000, src);
        game_flow.pickups.weapons = result != 0;
    }
    if (mode == 1 || mode == 2)
    {
        vehicle_schedule_ai();
        object_schedule(object, 240);
    }
    else if (mode == 17)
    {
        uint32 kind = (uint16)object->id;
        if (kind - 104 < 3 && (object->flags & 0x4000) != 0)
        {
            object = object_find_static_id_except(kind, object);
            if (object != 0)
            {
                LEVEL_AREA *rec = level_area_find(object->id);
                const OBJECT_HANDLER *callback = object->handler;
                if (callback != NULL)
                {
                    OBJECT_EVENT damage = {0};
                    damage.val.scalar = 0xFFFFFFFF;
                    object_event(callback, object, 8, &damage);
                }
                if (rec != 0)
                    navigation_fill_area(&rec->rect, 0x8F80);
            }
        }
        pickup_handle_destroyed_object(object);
    }
    return 0;
}

static uint32 airgrave_tower_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 val = (mode == 0 || mode == 8) && event != NULL ? event->val.scalar : 0;
    uint32 result;
    FUNCTION_MARKER(0x000014D0, "AIRGRAVE.DLL");
    if (mode >= 9)
        return 0;
    switch (mode)
    {
        case 0:
        {
            OBJECT *child = object->child;
            child->rotation.y = (uint16)child->rotation.y + 34;
            if (val != 0)
                object_update_matrix(object->child);
        }
            return 0;
        case 1:
        {
            OBJECT *child = object->child;
            OBJECT *sibling = child->next;
            sibling->kind = 3;
            object_schedule(object, 1800);
            object_restart_animation(object);
            object_animate(object, (sint16)game_clock.anim_tick);
        }
            return 0;
        case 2:
            if ((object->flags & 0x80) != 0)
            {
                OBJECT *child = object->child;
                OBJECT *sibling = child->next;
                sibling->flags = sibling->flags | 0x20;
                object->state = 0;
                object_disable_updates(object);
                object_restart_animation(object);
                object_animate(object, (sint16)game_clock.anim_tick);
            }
            else
            {
                OBJECT *child = object->child;
                OBJECT *sibling = child->next;
                sibling->flags = sibling->flags & ~0x20;
                object_enable_updates(object);
            }
            {
                OBJECT *child = object->child;
                MODEL *model = child->model;
                model->flags ^= 5;
                object_schedule(object, 1800);
            }
            return 0;
        case 3:
        {
            OBJECT *hit = event->contact->object0;
            if (hit->kind == 3)
            {
                OBJECT *other = event->contact->object;
                if (other->kind == 2 && (object->flags & 0x80) != 0)
                {
                    uint16 clock_word;
                    uint32 phase;
                    uint32 tick;
                    uint32 voice;
                    const RESOURCE *desc;
                    const SOUND_BANK *table;
                    AIRGRAVE_BOMBER *aircraft;
                    hit->flags = hit->flags | 0x20;
                    XASSERT(object->animation.bytes >= sizeof(clock_word));
                    if (object->animation.bytes < sizeof(clock_word))
                        game_fatal("Invalid AIRGRAVE tower animation extent");
                    phase = object->anim_tick;
                    memcpy(&clock_word, object->animation.data, sizeof(clock_word));
                    tick = clock_word;
                    object_animate(object, phase + tick);
                    voice = audio_find_voice();
                    desc = object->resource;
                    table = desc->sound_bank;
                    audio_start_voice_at_point(voice, table, 2, object->pos.v);
                    aircraft = (AIRGRAVE_BOMBER *)object_list_get_id_first(&object_active, 113);
                    if (aircraft != 0)
                    {
                        OBJECT *src_base = event->contact->object;
                        VEHICLE *src;
                        OBJECT *owner;
                        uint32 flags;
                        XASSERT(aircraft->rigid.object.type == &bomber_type);
                        if (aircraft->rigid.object.type != &bomber_type)
                            game_fatal("Invalid AIRGRAVE bomber identity");
                        aircraft->rigid.object.state = 2;
                        XASSERT(src_base->type == &vehicle_type);
                        if (src_base->type != &vehicle_type)
                            game_fatal("Invalid AIRGRAVE contacting vehicle");
                        src = (VEHICLE *)src_base;
                        owner = src->target.object;
                        if (owner == 0)
                            owner = &src->rigid.object;
                        flags = aircraft->rigid.object.flags;
                        object_ref_set(&aircraft->target, &aircraft->rigid.object, owner);
                        aircraft->rigid.object.flags = flags & ~0x22;
                        object_cancel_schedule(&aircraft->rigid.object);
                        if ((aircraft->rigid.object.flags & 0x80) == 0)
                        {
                            voice = audio_find_voice();
                            desc = aircraft->rigid.object.resource;
                            aircraft->rigid.object.voice = voice;
                            table = desc->sound_bank;
                            audio_start_voice((sint8)voice, table, 1, 0, voice << 24);
                            object_enable_updates(&aircraft->rigid.object);
                        }
                    }
                    object->state = 1;
                    return 0;
                }
            }
            result = object_apply_contact_damage(object, event->contact);
        }
        break;
        case 8:
            result = object_apply_damage(object, val);
            break;
        default:
            return 0;
    }
    if (result != 0)
    {
        object_disable_updates(object);
        object_cancel_schedule(object);
    }
    return 0;
}

const OBJECT_FACTORY airgrave_air_grave_factory = {&object_base_type, NULL};
const OBJECT_HANDLER airgrave_air_grave_handler = {airgrave_controller_callback};
const OBJECT_FACTORY airgrave_crane_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER airgrave_crane_1_handler = {airgrave_crane_callback};
const OBJECT_FACTORY airgrave_control_tower_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER airgrave_control_tower_1_handler = {airgrave_tower_callback};
