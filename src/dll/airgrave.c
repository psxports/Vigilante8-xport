#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "airgrave.h"
#if USE_NET
    #include "online_game.h"
#endif

const OBJECT_TYPE bomber_type = {sizeof(AIRGRAVE_BOMBER), NULL};
const OBJECT_TYPE bomb_type = {sizeof(AIRGRAVE_BOMB), NULL};
const OBJECT_HANDLER bomb_handler, smoke_handler, bomber_flight_handler;

static sint32 airgrave_smoke_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x00000C18, "AIRGRAVE.DLL");
    if (mode == 0)
        object->matrix.t[1] -= 1525;
    else if (mode == 5)
    {
        object_remove_registered(object);
        return -1;
    }
    return 0;
}

static sint32 airgrave_bomb_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    AIRGRAVE_BOMB *object = (AIRGRAVE_BOMB *)base;
    FUNCTION_MARKER(0x0000059C, "AIRGRAVE.DLL");
    if (mode == 0)
    {
        sint32 ground;
        object->object.pos.x += object->vel.x;
        object->object.pos.y += object->vel.y;
        object->object.pos.z += object->vel.z;
        object->object.rot.x = 0 - ((uint32)ratan2(object->vel.y, 7629));
        object->vel.y += 56;
        ground = terrain_height_at(object->object.pos.x, object->object.pos.z);
        if (ground >= object->object.pos.y)
        {
            object_update_matrix(base);
            return 0;
        }
    }
    else if (mode == 3)
    {
        if (event->contact->object->kind == 7)
            return 0;
    }
    else
    {
        return 0;
    }
    object_advance_damage_stage(base);
    object_remove_registered(base);
    return -1;
}

static void airgrave_propellers(OBJECT *object, uint32 val)
{
    OBJECT *child;
    uint32 volume;
    if (val == 0)
        return;
    child = object->child;
    while (child != 0)
    {
        if (child->id == 0)
        {
            child->rot.z += val << 8;
            object_update_matrix(child);
        }
        child = child->next;
    }
    volume = audio_loop_volume(object->pos.v);
    audio_set_voice_volume(object->voice, volume << 1, volume);
}

static void airgrave_turn(AIRGRAVE_BOMBER *object, sint32 limit, uint32 next)
{
    object->rigid.object.rot.y -= 8;
    object_update_matrix(&object->rigid.object);
    object->rigid.vel.x = object->rigid.object.matrix.m[0][2] * 3051 / 4096;
    object->rigid.vel.z = object->rigid.object.matrix.m[2][2] * 3051 / 4096;
    if (object->rigid.object.rot.y < limit)
        object->rigid.object.state = next;
}

static sint32 airgrave_bomber_flight_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    AIRGRAVE_BOMBER *object = (AIRGRAVE_BOMBER *)base;
    uint32 val = mode == 0 && event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x0000068C, "AIRGRAVE.DLL");
    if (mode == 0)
    {
        if (object->rigid.object.state != 0 && object->target.object == NULL)
        {
            object->rigid.object.state = 0;
            object_schedule(base, 600);
        }
        if (object->rigid.object.state != 0)
        {
            OBJECT *target = object->target.object;
            sint32 dx = target->pos.x - object->rigid.object.pos.x;
            sint32 dz = target->pos.z - object->rigid.object.pos.z;
            sint32 angle = ratan2(dx, dz);
            sint32 delta = (sint32)((angle - (uint32)((uint16)object->rigid.object.rot.y)) << 20) >> 16;
            sint32 turn = ((delta < -512 ? -512 : delta > 512 ? 512 : delta) - object->rigid.object.rot.z) >> 4;
            uint32 roll;
            if (turn < -16)
                turn = -16;
            else if (turn > 16)
                turn = 16;
            roll = (uint16)object->rigid.object.rot.z;
            roll += turn;
            object->rigid.object.rot.z = roll;
            object->rigid.object.rot.y += (sint32)(roll << 16) >> 22;
            if ((dx < 0 ? -dx : dx) <= 0x1F3FFF && (dz < 0 ? -dz : dz) <= 0x1F3FFF)
            {
                if ((game_clock.sim_tick & 31) == 0)
                {
                    AIRGRAVE_BOMB *bomb = (AIRGRAVE_BOMB *)object_create_hierarchy(base->res, 219, &bomb_type, 0);
                    bomb->object.kind = 7;
                    bomb->object.flags |= 0x80;
                    bomb->object.handler = &bomb_handler;
                    bomb->object.counter = 100;
                    bomb->object.id = base->id;
                    bomb->object.pos = base->pos;
                    bomb->object.rot.y = base->rot.y;
                    bomb->vel.x = base->matrix.m[0][2] * 7629 / 4096;
                    bomb->vel.z = base->matrix.m[2][2] * 7629 / 4096;
                    bomb->vel.y = 0;
                    object_activate(&bomb->object);
                }
                {
                    if (object->rigid.object.pos.y < target->pos.y - 143360)
                        object->rigid.object.pos.y += 1525;
                }
            }
            else
            {
                if (target->pos.y - 409600 < object->rigid.object.pos.y)
                    object->rigid.object.pos.y -= 3051;
            }
            if (target->counter == 0 || (delta < 0 ? -delta : delta) > 16384)
            {
                object->rigid.object.state = 0;
                object_schedule(base, 600);
            }
        }
        else
        {
            sint32 turn = -object->rigid.object.rot.z >> 4;
            uint32 roll;
            if (turn < -16)
                turn = -16;
            else if (turn > 16)
                turn = 16;
            roll = (uint16)object->rigid.object.rot.z;
            roll += turn;
            object->rigid.object.rot.z = roll;
            object->rigid.object.rot.y += (sint32)(roll << 16) >> 22;
            object->rigid.object.pos.y -= 3051;
        }
        {
            object->rigid.object.pos.x += object->rigid.object.matrix.m[0][2] * 7629 / 4096;
            object->rigid.object.pos.z += object->rigid.object.matrix.m[2][2] * 7629 / 4096;
        }
        object_update_matrix(base);
        if (val != 0)
        {
            OBJECT *child = object->rigid.object.child;
            while (child != 0)
            {
                if (child->id == 0)
                {
                    child->rot.z += val << 8;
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
        if ((object->rigid.object.flags & 0x80) != 0)
        {
            uint32 result = object_disable_updates(base);
            audio_stop_voice(object->rigid.object.voice, result);
            object->rigid.object.voice = 0;
            object->rigid.object.flags |= 0x22;
            object->rigid.object.rot.y ^= 0x800;
            object->rigid.object.pos.y = terrain_height_at(object->rigid.object.pos.x, object->rigid.object.pos.z) - 409600;
        }
#if USE_NET
        if (online_game_active())
        {
            uint32 slot;
            target = NULL;
            for (slot = 0; slot < NET_SESSION_CAPACITY; ++slot)
            {
                VEHICLE *actor = online_game_actor(slot);
                if (actor == NULL || !actor->rigid.object.counter || !(actor->rigid.object.flags & 0x4000))
                    continue;
                node = level_area_at(actor->rigid.object.matrix.t[0], actor->rigid.object.matrix.t[2]);
                if (node != NULL && node->id == 0)
                {
                    target = &actor->rigid.object;
                    break;
                }
            }
            if (target == NULL)
            {
                object->rigid.object.state = 0;
                object_schedule(base, 60);
                return 0;
            }
        }
        else
#endif
        {
            target = level_objects.player[PLAYER_SLOT_0] != NULL ? &level_objects.player[PLAYER_SLOT_0]->rigid.object : NULL;
            node = NULL;
            if (target != NULL)
            {
                node = level_area_at(target->matrix.t[0], target->matrix.t[2]);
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
                node = level_area_at(target->matrix.t[0], target->matrix.t[2]);
                if (node == 0 || node->id != 0)
                {
                    object->rigid.object.state = 0;
                    object_schedule(base, 60);
                    return 0;
                }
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
                desc = object->rigid.object.res;
                object->rigid.object.voice = voice;
                table = desc->sound_bank;
                audio_start_voice((sint8)voice, table, 1, 0, voice << 24);
                object_enable_updates(base);
            }
        }
    }
    return 0;
}

static sint32 airgrave_bomber_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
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
            if (object->rigid.object.state >= 0)
            {
                object->rigid.object.pos.x += object->rigid.vel.x;
                object->rigid.object.pos.y += object->rigid.vel.y;
                object->rigid.object.pos.z += object->rigid.vel.z;
                object->rigid.object.matrix.t[0] = object->rigid.object.pos.x;
                object->rigid.object.matrix.t[1] = object->rigid.object.pos.y;
                object->rigid.object.matrix.t[2] = object->rigid.object.pos.z;
            }
            state = (sint8)(object->rigid.object.state + 1);
            if ((uint32)state < 10)
            {
                switch (state)
                {
                    case 0:
                    {
                        uint32 frame;
                        object_step_corner_physics(&object->rigid, &((const COLLISION_BOX *)base->shape.recs)->bounds);
                        frame = game_clock.sim_tick;
                        if ((frame - object->rigid.object.phase & 3) == 0)
                        {
                            OBJECT *child = object_create_hierarchy(res_library[14], 33, &object_base_type, 8);
                            frame = game_clock.sim_tick;
                            child->flags |= 0x4B4;
                            child->pos.x = object->rigid.object.matrix.t[0];
                            child->pos.y = object->rigid.object.matrix.t[1];
                            child->pos.z = object->rigid.object.matrix.t[2];
                            child->rot.z = frame * 96;
                            child->handler = &smoke_handler;
                            object_activate(child);
                        }
                    }
                        return 0;
                    case 1:
                    {
                        sint32 speed = object->rigid.vel.x + 32;
                        object->rigid.vel.x = speed;
                        if (speed >= 15259)
                            object->rigid.object.state = 1;
                    }
                    break;
                    case 2:
                    {
                        object->rigid.object.rot.z += 1;
                        object->rigid.object.rot.y += 1;
                        object_update_matrix(base);
                        if (object->rigid.vel.y >= -1982)
                            object->rigid.vel.y -= 6;
                        object->rigid.vel.x = object->rigid.object.matrix.m[0][2] * 15258 / 4096;
                        object->rigid.vel.z = object->rigid.object.matrix.m[2][2] * 15258 / 4096;
                        if (object->rigid.object.rot.z >= 342)
                            object->rigid.object.state = 2;
                    }
                    break;
                    case 3:
                    {
                        if (game_flow.level_bounds.x_max + 0x400000 < (uint32)object->rigid.object.pos.x)
                        {
                            uint32 ground;
                            object->rigid.object.rot.x = 0;
                            object->rigid.object.rot.y = 0xFC00;
                            object->rigid.object.rot.z = 0;
                            object->rigid.vel.x = 0xFFFFC466;
                            object->rigid.vel.y = 1983;
                            object->rigid.vel.z = 0;
                            object->rigid.object.pos.x = 80939368;
                            ground = terrain_height_at(0x4018000, 0x3C50000);
                            object->rigid.object.pos.z = 0x3C50000;
                            object->rigid.object.pos.y = ground - (uint32)object->rigid.vel.y * 900;
                            object->rigid.object.state = 3;
                            object_update_matrix(base);
                        }
                    }
                    break;
                    case 4:
                    {
                        sint32 ground = terrain_height_at(object->rigid.object.pos.x, object->rigid.object.pos.z);
                        if (object->rigid.object.pos.y >= ground)
                        {
                            object->rigid.vel.y = 0;
                            object->rigid.object.state = 4;
                        }
                    }
                    break;
                    case 5:
                    {
                        sint32 speed = object->rigid.vel.x + 24;
                        object->rigid.vel.x = speed;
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
                        XASSERT(0);
                }
            }
            airgrave_propellers(base, val);
        }
            return 0;
        case 1:
            object->rigid.inverse_inertia.x = 64;
            object->rigid.inverse_inertia.y = 64;
            object->rigid.inverse_inertia.z = 64;
            if (object->rigid.object.state != 0)
            {
                object->rigid.object.handler = &bomber_flight_handler;
                object->rigid.object.state = 0;
                object->rigid.object.flags |= 0x12A;
                object_schedule(base, 60);
            }
            else
            {
                uint32 voice;
                const RESOURCE *desc;
                const SOUND_BANK *table;
                object->rigid.object.flags |= 0x188;
                voice = audio_find_voice();
                desc = object->rigid.object.res;
                object->rigid.object.voice = voice;
                table = desc->sound_bank;
                audio_start_voice((sint8)voice, table, 1, 0, voice << 24);
            }
            {
                object_create_unit_ground_model(base, model_create_from_table(base->res, 224));
            }
            return 0;
        case 2:
            object_advance_damage_stage(base);
            object_remove_registered(base);
            return -1;
        case 3:
        {
            COLLISION_CONTACT *contact = event->contact;
            OBJECT *other = contact->object;
            if ((uint32)contact->shape0->count != 0 && (uint32)other->kind == 2)
            {
                VECTOR3 force;
                uint32 voice;
                const RESOURCE *desc;
                const SOUND_BANK *table;
                col_resolve_contact(base, contact);
                resolved = &contact->result;
                force.x = resolved->point.x < 0 ? -524288 : 524288;
                force.y = -262144;
                force.z = 262144;
                matrix_rotate_long(&base->matrix, force.v, force.v);
                matrix_transform_long(&base->matrix, resolved->point.v, resolved->point.v);
                object_apply_force(&((VEHICLE *)other)->rigid, force.v, resolved->point.v);
                matrix_inverse_transform_long(&other->matrix, resolved->point.v, resolved->point.v);
                voice = audio_find_voice();
                desc = object->rigid.object.res;
                table = desc->sound_bank;
                audio_start_voice_at_point(voice, table, 3, resolved->point.v);
                effect_spawn_sparks(resolved->point.v);
                vehicle_apply_damage((VEHICLE *)other, -100, resolved->point.v, 1);
                return 0;
            }
            if ((uint32)other->kind != 7)
                return 0;
            val = other->counter;
        }
            /* continue with the damage path */
        case 8:
            if (object_apply_damage(base, val) != 0)
            {
                uint32 i;
                object->rigid.object.state = -1;
                object->rigid.vel.x *= 128;
                object->rigid.vel.y *= 128;
                object->rigid.vel.z *= 128;
                object_schedule(base, 300);
                for (i = 0; i < 3; ++i)
                {
                    VECTOR3 vel;
                    vel.x = ((sint32)(random_next() * 3051) >> 15) - 1525;
                    vel.y = -4577;
                    vel.z = ((sint32)(random_next() * 3051) >> 15) - 1525;
                    pickup_spawn_falling(0x7F780000, base->pos.v, vel.v);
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

static OBJECT *airgrave_bomber_create(RESOURCE *res, uint32 idx)
{
    return object_create_hierarchy(res, idx & 0xFFFF, &bomber_type, 0);
}

const OBJECT_FACTORY airgrave_b17_1_factory = {&bomber_type, airgrave_bomber_create};
const OBJECT_HANDLER airgrave_b17_1_handler = {airgrave_bomber_callback};
const OBJECT_HANDLER bomber_flight_handler = {airgrave_bomber_flight_callback};
const OBJECT_HANDLER bomb_handler = {airgrave_bomb_callback};
const OBJECT_HANDLER smoke_handler = {airgrave_smoke_callback};

static const VECTOR3 crane_impulse = {
    {0, 65536, 0}
};
static const VECTOR3 crane_damage_point = {
    {0, 0, 0}
};

static sint32 airgrave_crane_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 val = mode == 8 && event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x00000228, "AIRGRAVE.DLL");
    if (mode == 0)
    {
        OBJECT *child = object->child;
        OBJECT *part = child->child;
        sint32 pos = part->matrix.t[1];
        pos += part->pos.x;
        part->matrix.t[1] = pos;
        if (part->state == 0)
        {
            part->pos.x += 270;
            if (part->pos.z < part->matrix.t[1])
            {
                uint32 health;
                const MATRIX *matrix;
                uint32 voice;
                const RESOURCE *desc;
                const SOUND_BANK *sound;
                part->matrix.t[1] = part->pos.z;
                health = object->counter;
                health += object->attrib * (child->state - 1);
                part->pos.x = (sint32)(0 - health * 6103) / (sint32)((uint32)object->attrib * (((sint8)object->state) - 1));
                part->state = 1;
                matrix = object_world_matrix(part);
                voice = audio_find_voice();
                desc = object->res;
                sound = desc->sound_bank;
                audio_play_at_point(voice, sound, 0, matrix->t);
                effect_spawn_at(matrix->t, 23);
            }
        }
        else
        {
            if (pos < part->pos.y)
            {
                part->matrix.t[1] = part->pos.y;
                part->pos.x = 0;
                part->state = 0;
            }
        }
        if (object->counter != 0 && (object->flags & 0x4000) != 0)
        {
            VEHICLE *target;
#if USE_NET
            if (online_game_active())
                target = online_game_target(object);
            else
#endif
                target = level_objects.player[PLAYER_SLOT_0];
            if (target == NULL)
                return 0;
            sint32 angle = ratan2(target->rigid.object.pos.x - object->pos.x, target->rigid.object.pos.z - object->pos.z);
            uint32 child_yaw = (uint16)child->rot.y;
            child->rot.y = child_yaw + ((sint32)((angle - (uint32)((uint16)object->rot.y) - (child_yaw - 2048)) << 20) >> 24);
            object_update_matrix(child);
        }
    }
    else if (mode == 1)
    {
        OBJECT *child = object->child;
        OBJECT *part = child->child;
        const MATRIX *matrix = object_world_matrix(part);
        uint32 ground = terrain_height_at(matrix->t[0], matrix->t[2]);
        uint32 count;
        part->pos.z = ground - matrix->t[1] + part->pos.y;
        count = object_count_damage_stages(child);
        child->state = count;
        object->state = count + 1;
        object->flags = object->flags & ~4 | 0x80;
    }
    else if (mode == 3 || mode == 8)
    {
        uint32 damage = val;
        if (mode == 3)
        {
            OBJECT *other = event->contact->object;
            if ((uint32)other->kind == 2)
            {
                OBJECT *hit = event->contact->object0;
                if (hit == object->child->child)
                {
                    const MATRIX *matrix = object_world_matrix(hit);
                    object_apply_force(&((VEHICLE *)other)->rigid, crane_impulse.v, matrix->t);
                    vehicle_apply_damage_if_vulnerable((VEHICLE *)other, -12, crane_damage_point.v, 1);
                }
                return 0;
            }
            if ((uint32)other->kind != 7)
                return 0;
            damage = other->counter;
        }
        {
            if (object->counter >= (sint32)damage)
            {
                object->counter -= damage;
            }
            else
            {
                OBJECT *child = object->child;
                OBJECT *part = child->child;
                if (child->state != 0)
                {
                    sint32 part_state = part->state;
                    sint32 pos = part->matrix.t[1];
                    sint32 vel = part->pos.x;
                    sint32 limit = part->pos.z;
                    object_advance_damage_stage(child);
                    part = child->child;
                    if (part != 0)
                    {
                        uint32 count = child->state - 1;
                        child->state = count;
                        if ((count & 255) != 0)
                        {
                            part->state = part_state;
                            part->matrix.t[1] = pos;
                            part->pos.x = vel;
                            part->pos.z = limit;
                            object->counter = object->attrib;
                            return 0;
                        }
                    }
                    object_disable_updates(object);
                    object->counter = 0;
                }
            }
        }
    }
    return 0;
}

static sint32 airgrave_controller_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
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

static sint32 airgrave_tower_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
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
            child->rot.y += 34;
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
            object_restart_anim(object);
            object_animate(object, (sint16)game_clock.anim_tick);
        }
            return 0;
        case 2:
            if ((object->flags & 0x80) != 0)
            {
                OBJECT *child = object->child;
                OBJECT *sibling = child->next;
                sibling->flags |= 0x20;
                object->state = 0;
                object_disable_updates(object);
                object_restart_anim(object);
                object_animate(object, (sint16)game_clock.anim_tick);
            }
            else
            {
                OBJECT *child = object->child;
                OBJECT *sibling = child->next;
                sibling->flags &= ~0x20;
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
                if (event->contact->object->kind == 2 && (object->flags & 0x80) != 0)
                {
                    uint16 clock_word;
                    uint32 phase;
                    uint32 voice;
                    const RESOURCE *desc;
                    const SOUND_BANK *table;
                    AIRGRAVE_BOMBER *aircraft;
                    hit->flags |= 0x20;
                    XASSERT(object->anim.bytes >= sizeof(clock_word));

                    phase = object->anim_tick;
                    memcpy(&clock_word, object->anim.data, sizeof(clock_word));
                    object_animate(object, phase + clock_word);
                    voice = audio_find_voice();
                    desc = object->res;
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

                        aircraft->rigid.object.state = 2;
                        XASSERT(src_base->type == &vehicle_type);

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
                            desc = aircraft->rigid.object.res;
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
