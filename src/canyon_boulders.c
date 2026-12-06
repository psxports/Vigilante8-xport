#include "game.h"
#include "projectile.h"
#include "follow_camera.h"

typedef struct CANYON_ROCK CANYON_ROCK;

typedef struct CANYON_CONTROLLER
{
    OBJECT object;
    CANYON_ROCK *first, *last;
    uint32 rock_count;
} CANYON_CONTROLLER;

struct CANYON_ROCK
{
    OBJECT object;
    VECTOR3 velocity;
    SVECTOR spin;
    uint16 spin_scale;
    CANYON_CONTROLLER *controller;
    CANYON_ROCK *prev, *next;
};

static const VECTOR3 canyon_damage_point = {.v = {0, 0, 0}};

static void canyon_clear_rocks(CANYON_CONTROLLER *controller)
{
    CANYON_ROCK *rock = controller->first, *next;
    while (rock != NULL)
    {
        next = rock->next;
        rock->controller = NULL;
        rock->prev = NULL;
        rock->next = NULL;
        rock = next;
    }
    controller->first = NULL;
    controller->last = NULL;
    controller->rock_count = 0;
}

static void canyon_controller_release(OBJECT *object)
{
    canyon_clear_rocks((CANYON_CONTROLLER *)object);
}

static void canyon_unlink_rock(CANYON_ROCK *rock)
{
    CANYON_CONTROLLER *controller = rock->controller;
    if (rock->prev != NULL)
        rock->prev->next = rock->next;
    else
        controller->first = rock->next;
    if (rock->next != NULL)
        rock->next->prev = rock->prev;
    else
        controller->last = rock->prev;
    rock->controller = NULL;
    rock->prev = NULL;
    rock->next = NULL;
}

static void canyon_rock_release(OBJECT *object)
{
    CANYON_ROCK *rock = (CANYON_ROCK *)object;
    CANYON_CONTROLLER *controller = rock->controller;
    if (controller != NULL)
    {
        canyon_unlink_rock(rock);
        controller->rock_count -= 1u;
    }
}

static void canyon_link_rock(CANYON_CONTROLLER *controller, CANYON_ROCK *rock)
{
    rock->controller = controller;
    rock->prev = controller->last;
    if (controller->last != NULL)
        controller->last->next = rock;
    else
        controller->first = rock;
    controller->last = rock;
}

static uint32 canyon_remove_rock(CANYON_ROCK *rock)
{
    CANYON_CONTROLLER *controller = rock->controller;
    XASSERT(controller != NULL);
    if (controller != NULL)
        canyon_unlink_rock(rock);
    object_remove_registered(&rock->object);
    if (controller != NULL)
        controller->rock_count -= 1u;
    return 0xFFFFFFFF;
}

static const OBJECT_TYPE canyon_controller_type = {sizeof(CANYON_CONTROLLER), canyon_controller_release};
static const OBJECT_TYPE canyon_rock_type = {sizeof(CANYON_ROCK), canyon_rock_release};

static OBJECT *canyon_boulder_src_create(RESOURCE *resource, uint32 idx)
{
    OBJECT *object = object_allocate(&object_base_type);
    object->resource = resource;
    object->template_idx = idx;
    return object;
}

static uint32 canyon_spin_rate(uint32 size)
{
    sint32 denominator = (sint32)(size * 12867) / 4096;
    return denominator != 0 ? 16777216 / denominator : 0xFFFFFFFF;
}

static sint32 canyon_abs32(sint32 val)
{
    return val < 0 ? (sint32)(0u - val) : val;
}

static uint32 canyon_rock_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    CANYON_ROCK *rock = (CANYON_ROCK *)object;
    COLLISION_CONTACT *contact = event != NULL ? event->contact : NULL;
    COLLISION_RESULT *resolved;
    FUNCTION_MARKER(0x00000244, "CANYNLND.DLL");
    if (mode == 0)
    {
        VECTOR3 point;
        SVECTOR n;
        uint32 y;
        uint32 radius;
        sint32 ground;
        point.v[0] = object->transform.t[0];
        y = object->transform.t[1];
        radius = object->extent;
        point.v[1] = y + radius;
        point.v[2] = object->transform.t[2];
        ground = object_ground_height(object, point.v, &n.vx, NULL);
        if (ground < (sint32)(point.v[1] + 2048u))
        {
            sint32 nx = n.vx;
            uint32 vx = rock->velocity.v[0];
            uint32 ny = n.vy;
            uint32 vy = rock->velocity.v[1];
            sint32 nz = n.vz;
            uint32 vz = rock->velocity.v[2];
            sint32 impact = (sint32)(vx * nx + vy * ny + vz * nz) / 2048;
            uint32 scale;
            sint32 spin_x;
            sint32 spin_z;
            uint32 stopped = 0;
            if (impact < 0)
            {
                sint32 correction = (sint32)(impact * (uint32)nx) / 4096;
                rock->velocity.v[0] = vx - correction;
                correction = (sint32)(impact * (uint32)n.vy) / 4096;
                vy = rock->velocity.v[1];
                rock->velocity.v[1] = vy - correction;
                correction = (sint32)(impact * (uint32)n.vz) / 4096;
                vz = rock->velocity.v[2];
                vy = rock->velocity.v[1];
                radius = object->extent;
                rock->velocity.v[2] = vz - correction;
                rock->velocity.v[1] = (sint32)vy / 2;
                object->transform.t[1] = ground - radius;
            }
            else
            {
                rock->velocity.v[0] = vx + nx * 90 / 4096;
                nz = n.vz;
                vz = rock->velocity.v[2];
                rock->velocity.v[2] = vz + nz * 90 / 4096;
            }
            vz = rock->velocity.v[2];
            scale = rock->spin_scale;
            spin_x = (sint32)((-vz) * scale) / 4096;
            vx = rock->velocity.v[0];
            spin_z = (sint32)(vx * scale) / 4096;
            rock->spin.vx = spin_x;
            rock->spin.vz = spin_z;
            if (n.vy < -3686)
            {
                sint32 ay = canyon_abs32(rock->velocity.v[1]);
                sint32 ax = canyon_abs32(rock->velocity.v[0]);
                sint32 az;
                if (ay < ax)
                    ay = ax;
                az = canyon_abs32(rock->velocity.v[2]);
                if (az < ay)
                    az = ay;
                if (az < 1068)
                {
                    object_disable_updates(object);
                    stopped = 1;
                }
            }
            if (stopped == 0 && impact < -457)
            {
                uint32 voice = audio_find_voice();
                const RESOURCE *desc = object->resource;
                const SOUND_BANK *table = desc->sound_bank;
                audio_play_at_point(voice, table, 0, object->transform.t);
            }
        }
        else
        {
            rock->velocity.v[1] = rock->velocity.v[1] + 90u;
        }
        matrix_apply_small_rotation(&object->transform.sdk, &object->transform.sdk, &rock->spin);
        {
            uint32 x = object->transform.t[0];
            uint32 vx = rock->velocity.v[0];
            uint32 py = object->transform.t[1];
            uint32 vy = rock->velocity.v[1];
            uint32 z = object->transform.t[2];
            uint32 vz = rock->velocity.v[2];
            uint32 phase = object->phase;
            uint32 frame = game_clock.sim_tick;
            object->transform.t[0] = x + vx;
            object->transform.t[1] = py + vy;
            object->transform.t[2] = z + vz;
            if (((frame - phase) & 15) == 0)
                MatrixNormal(&object->transform.sdk, &object->transform.sdk);
        }
    }
    else if (mode == 2)
    {
        return canyon_remove_rock(rock);
    }
    else if (mode == 3)
    {
        OBJECT *other = contact->object;
        uint32 kind = other->kind;
        if (kind == 7)
        {
            uint32 radius;
            GROUND_MODEL *model;
            uint32 size;
            uint32 flags;
            if (object_apply_damage(object, other->health) == 0)
                return 0;
            radius = object->extent;
            if (radius == 0)
                return canyon_remove_rock(rock);
            model = object->attachment.ground;
            model->scale_z = (sint32)radius / 16;
            model->scale_x = (sint32)radius / 16;
            size = (sint32)(object->extent * 2364) / 4096;
            object->extent = size;
            radius = canyon_spin_rate(size);
            flags = object->flags;
            rock->spin_scale = radius;
            if ((flags & 0x80) == 0)
                object_enable_updates(object);
        }
        else if ((object->flags & 0x80) != 0)
        {
            if (kind == 2)
            {
                VEHICLE *vehicle = (VEHICLE *)other;
                uint32 divisor = vehicle->rigid.mass;
                uint32 ratio = divisor != 0 ? 65536 / divisor : 0xFFFFFFFF;
                uint64 dot = vector_dot(&rock->velocity, &vehicle->rigid.velocity);
                if ((sint64)dot <= 0)
                {
                    VECTOR3 force;
                    uint32 i;
                    for (i = 0; i < 3; ++i)
                    {
                        sint32 product = (rock->velocity.v[i] * ratio);
                        force.v[i] = product < -1048576 ? -1048576 : product > 1048576 ? 1048576 : product;
                    }
                    object_apply_force(&vehicle->rigid, force.v, object->transform.t);
                    vehicle_apply_damage_if_vulnerable((VEHICLE *)contact->object, -100, canyon_damage_point.v, 1);
                }
            }
            else
            {
                uint32 nx;
                uint32 ny;
                uint32 nz;
                uint32 vx;
                uint32 vy;
                uint32 vz;
                sint32 impact;
                col_resolve_contact(object, contact);
                resolved = &contact->result;
                nx = resolved->world_n.vx;
                vx = rock->velocity.v[0];
                ny = resolved->world_n.vy;
                vy = rock->velocity.v[1];
                nz = resolved->world_n.vz;
                vz = rock->velocity.v[2];
                impact = (sint32)(vx * nx + vy * ny + vz * nz) / 2048;
                if (impact < 0)
                {
                    sint32 correction = (sint32)(impact * nx) / 4096;
                    rock->velocity.v[0] = vx - correction;
                    correction = (sint32)(impact * (uint32)resolved->world_n.vy) / 4096;
                    vy = rock->velocity.v[1];
                    rock->velocity.v[1] = vy - correction;
                    correction = (sint32)(impact * (uint32)resolved->world_n.vz) / 4096;
                    vz = rock->velocity.v[2];
                    rock->velocity.v[2] = vz - correction;
                }
            }
        }
    }
    return 0;
}

static const OBJECT_HANDLER canyon_rock_handler = {canyon_rock_callback};

static uint32 canyon_boulder_src_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x00000940, "CANYNLND.DLL");
    if (mode == 1)
    {
        object->flags = object->flags | 0x22;
    }
    else if (mode == 9 && (object->flags & 1) == 0)
    {
        RESOURCE *desc = object->resource;
        uint32 kind = object->template_idx;
        OBJECT *child = object_create_hierarchy(desc, kind, &canyon_rock_type, 0);
        CANYON_ROCK *rock = (CANYON_ROCK *)child;
        CANYON_CONTROLLER *controller = (CANYON_CONTROLLER *)level_objects.controller;
        uint32 random = random_next();
        uint32 angle = object->rotation.y + ((sint32)(random << 8) >> 15) - 128;
        uint32 size;
        uint32 flags;
        uint32 health;
        uint32 x;
        uint32 y;
        uint32 z;
        uint32 trig_phase;
        sint32 s;
        sint32 c;
        uint32 voice;
        uint32 count;
        object_update_extent(child);
        size = (sint32)(child->extent * 2364) / 4096;
        child->extent = size;
        child->id = 1000;
        random = random_next();
        child->phase = random;
        flags = child->flags;
        health = object->attributes;
        child->flags = flags | 0x488;
        child->attributes = health;
        child->health = health;
        x = object->pos.x;
        y = object->pos.y;
        z = object->pos.z;
        child->pos.x = x;
        child->pos.y = y;
        child->pos.z = z;
        child->handler = &canyon_rock_handler;
        rock->velocity.v[1] = 0xFFFFF415;
        trig_phase = angle & 4095;
        s = (sint16)rsin(trig_phase);
        rock->velocity.v[0] = s * 3051 / 4096;
        c = (sint16)rcos(trig_phase);
        size = child->extent;
        rock->velocity.v[2] = c * 3051 / 4096;
        rock->spin_scale = canyon_spin_rate(size);
        object_attach_vehicle_effect(child);
        object_update_matrix(child);
        object_register(child);
        object_prepare_lod(child);
        voice = audio_find_voice();
        audio_play_at_point(voice, audio_playback.main_bank, 9, child->transform.t);
        object_schedule(object, 300);
        canyon_link_rock(controller, rock);
        count = controller->rock_count;
        controller->rock_count = count + 1;
    }
    return 0;
}

static uint32 canyon_controller_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    CANYON_CONTROLLER *controller = (CANYON_CONTROLLER *)level_objects.controller;
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x0000007C, "CANYNLND.DLL");
    if (mode == 1)
    {
        OBJECT *src = object_list_get_id_first(&object_srcs, 256);
        OBJECT *result = pickup_spawn_from_src(0x7F000000, src);
        game_flow.pickups.weapons = result != 0;
        canyon_clear_rocks(controller);
    }
    if (mode == 1 || mode == 2)
    {
        vehicle_schedule_ai();
        object_schedule(object, 240);
    }
    else if (mode == 17)
    {
        if (val != 0 && object->kind == 7 && (object->flags & 0x800000) != 0 && ((OWNED_PROJECTILE *)object)->owner.object != NULL && ((OWNED_PROJECTILE *)object)->owner.object->id < 0)
        {
            sint32 bounds[4];
            OBJECT_TREE *tree;
            OBJECT *sel;
            bounds[0] = object->transform.t[0] - 1024000u;
            bounds[1] = object->transform.t[0] + 1024000u;
            bounds[2] = object->transform.t[2] - 1024000u;
            bounds[3] = object->transform.t[2] + 1024000u;
            tree = object_tree;
            sel = object_tree_find_in_area(tree, 49, 49, bounds);
            if (sel != 0)
            {
                const OBJECT_HANDLER *callback;
                if ((sint32)controller->rock_count >= 6)
                {
                    OBJECT *oldest = &controller->first->object;
                    callback = oldest->handler;
                    if (callback != 0)
                        object_event(callback, oldest, 2, NULL);
                }
                callback = sel->handler;
                if (callback != 0)
                    object_event(callback, sel, 9, NULL);
            }
        }
        else
        {
            pickup_handle_destroyed_object(object);
        }
    }
    return 0;
}

const OBJECT_FACTORY canynlnd_canyn_lnd_factory = {&canyon_controller_type, NULL};
const OBJECT_HANDLER canynlnd_canyn_lnd_handler = {canyon_controller_callback};
const OBJECT_FACTORY canynlnd_boulder_l_factory = {&object_base_type, canyon_boulder_src_create};
const OBJECT_HANDLER canynlnd_boulder_l_handler = {canyon_boulder_src_callback};

typedef struct CANYON_BEAM
{
    OBJECT object;
    OBJECT_REF anchor, passenger;
} CANYON_BEAM;

static const OBJECT_TYPE canyon_beam_type = {sizeof(CANYON_BEAM), NULL};
static uint32 canyon_beacon_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event);
static uint32 canyon_beam_ride_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event);
static const OBJECT_HANDLER canyon_beacon_handler = {canyon_beacon_callback};
static const OBJECT_HANDLER canyon_beam_ride_handler = {canyon_beam_ride_callback};

static uint32 canyon_beacon_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x00000BE8, "CANYNLND.DLL");
    if (mode == 0)
    {
        uint32 pitch = (uint16)object->rotation.x;
        uint32 yaw = (uint16)object->rotation.y;
        object->rotation.x = pitch + 91;
        object->rotation.y = yaw + 68;
        if (val != 0)
            object_update_matrix(object);
    }
    else if (mode == 1)
    {
        object->kind = 3;
        object->flags = 132;
    }
    return 0;
}

static uint32 canyon_beam_ride_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    VEHICLE *vehicle = (VEHICLE *)object;
    FUNCTION_MARKER(0x00000C50, "CANYNLND.DLL");
    if (mode == 0)
    {
        uint32 x;
        uint32 y;
        uint32 z;
        rigid_advance(&vehicle->rigid);
        if ((object->flags & 2) == 0)
            vehicle->rigid.velocity.v[1] = vehicle->rigid.velocity.v[1] - 5760u;
        x = object->transform.t[0];
        y = object->transform.t[1];
        z = object->transform.t[2];
        object->pos.x = x;
        object->pos.y = y;
        object->pos.z = z;
    }
    return 0;
}

static uint32 canyon_beam_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    CANYON_BEAM *beam = (CANYON_BEAM *)object;
    FUNCTION_MARKER(0x00000CBC, "CANYNLND.DLL");
    if (mode == 1)
    {
        object->kind = 3;
        object->flags = 34;
        object_schedule(object, 1800);
    }
    else if (mode == 2)
    {
        sint32 state = (sint8)object->state;
        if (state == 0)
        {
            OBJECT *child = object_create_hierarchy(object->resource, 703, &object_base_type, 8);
            uint32 x;
            uint32 y;
            uint32 z;
            uint32 flags;
            child->handler = &canyon_beacon_handler;
            x = object->pos.x;
            child->pos.x = x;
            y = object->pos.y;
            child->pos.y = y - 81920;
            z = object->pos.z;
            child->pos.z = z;
            object_activate(child);
            flags = object->flags;
            object_ref_set(&beam->anchor, object, child);
            object->flags = flags & ~0x20;
            object_schedule(object, 900);
            object->state = 1;
        }
        else if (state == 1)
        {
            uint32 flags;
            if (beam->anchor.object != NULL)
                object_remove_registered(beam->anchor.object);
            object_schedule(object, 1800);
            flags = object->flags;
            object->state = 0;
            object->flags = flags | 0x20;
        }
        else if (state == 2)
        {
            RESOURCE *desc = object->resource;
            uint32 kind = object->template_idx;
            OBJECT *mover = beam->passenger.object;
            VEHICLE *vehicle = (VEHICLE *)mover;
            OBJECT *child = object_create_hierarchy(desc, kind, &object_base_type, 8);
            OBJECT *src;
            uint32 x;
            uint32 y;
            uint32 z;
            uint32 voice;
            const SOUND_BANK *table;
            uint32 flags;
            child->flags = 36;
            src = beam->anchor.object;
            x = src->pos.x;
            y = src->pos.y;
            z = src->pos.z;
            child->pos.x = x;
            child->pos.y = y;
            child->pos.z = z;
            child->handler = &object_animation_release_handler;
            object_activate(child);
            effect_flash_at(child->pos.v, 0x0800FF00);
            voice = audio_find_voice();
            desc = object->resource;
            table = desc->sound_bank;
            audio_start_voice_at_point(voice, table, 1, child->pos.v);
            if (mover != NULL)
            {
                x = child->pos.x;
                mover->transform.t[0] = x;
                y = child->pos.y;
                mover->transform.t[1] = y - 409600;
                z = child->pos.z;
                vehicle->rigid.velocity.v[0] = 0;
                mover->transform.t[2] = z;
                vehicle->rigid.velocity.v[1] = 0;
                vehicle->rigid.velocity.v[2] = 0;
                flags = mover->flags;
                mover->flags = flags & 0xFCFFFFDD;
                vehicle_restore_handler(vehicle);
            }
            object->state = 0;
            object_schedule(object, 1800);
        }
    }
    else if (mode == 3)
    {
        OBJECT *mover = event->contact->object;
        if (mover->kind == 2)
        {
            VEHICLE *vehicle = (VEHICLE *)mover;
            OBJECT *child = beam->anchor.object;
            FOLLOW_CAMERA *follower = vehicle->camera;
            uint32 flags;
            uint32 voice;
            RESOURCE *desc;
            const SOUND_BANK *table;
            uint32 result;
            uint32 dst;
            uint32 pos;
            if (child != NULL)
                object_remove_registered(child);
            object->flags = object->flags | 0x20;
            object_ref_set(&beam->passenger, object, event->contact->object);
            voice = audio_find_voice();
            desc = object->resource;
            table = desc->sound_bank;
            result = audio_start_voice_at_point(voice, table, 1, object->pos.v);
            audio_set_voice_volume(mover->voice, 0, result);
            flags = mover->flags;
            mover->handler = &canyon_beam_ride_handler;
            mover->flags = (flags | 0x03000000) & ~2;
            dst = object->pos.x;
            pos = mover->transform.t[0];
            vehicle->rigid.velocity.v[0] = (sint32)((dst - pos) << 7) / 120;
            dst = object->pos.y;
            pos = mover->transform.t[1];
            vehicle->rigid.velocity.v[1] = (sint32)((dst - pos) << 7) / 120;
            dst = object->pos.z;
            pos = mover->transform.t[2];
            vehicle->rigid.velocity.v[2] = (sint32)((dst - pos) << 7) / 120;
            vehicle->rigid.angular_velocity.v[0] = 0;
            vehicle->rigid.angular_velocity.v[1] = 0x8000;
            vehicle->rigid.angular_velocity.v[2] = 0;
            if (follower != 0)
            {
                sint32 x = follower->object.transform.m[0][2];
                flags = follower->object.flags;
                follower->object.flags = flags | 0xC0000;
                follower->velocity.x = -x * 1525 / 4096;
                follower->velocity.y = -3051;
                follower->velocity.z = -follower->object.transform.m[2][2] * 1525 / 4096;
            }
            object->flags = object->flags & ~2;
            object_cancel_schedule(object);
            object_restart_animation(object);
            object_enable_animation(object);
            return 0xFFFFFFFF;
        }
    }
    else if (mode == 5)
    {
        OBJECT *mover = beam->passenger.object;
        VEHICLE *vehicle = (VEHICLE *)mover;
        uint32 flags = object->flags;
        FOLLOW_CAMERA *follower = mover != NULL ? vehicle->camera : NULL;
        uint32 voice;
        uint32 random;
        sint32 kind;
        uint32 dst;
        OBJECT *target;
        uint32 pos;
        object->flags = flags | 2;
        object_disable_animation(object);
        voice = audio_find_voice();
        audio_start_voice_at_point(voice, audio_playback.main_bank, 37, object->pos.v);
        effect_flash_at(object->pos.v, 0x0800FF00);
        if (mover != NULL)
            mover->flags = mover->flags | 0x22;
        random = random_next();
        kind = ((sint32)(random * 3) >> 15) - 25;
        target = object_list_get_id_first(&object_srcs, kind);
        object_ref_set(&beam->anchor, object, target);
        if (mover != NULL)
        {
            dst = target->pos.x;
            pos = mover->transform.t[0];
            vehicle->rigid.velocity.v[0] = (sint32)((dst - pos) << 7) / 300;
            target = beam->anchor.object;
            pos = mover->transform.t[1];
            dst = target->pos.y;
            vehicle->rigid.velocity.v[1] = (sint32)((dst - (pos + 409600)) << 7) / 300;
            target = beam->anchor.object;
            pos = mover->transform.t[2];
            dst = target->pos.z;
            vehicle->rigid.velocity.v[2] = (sint32)((dst - pos) << 7) / 300;
            vehicle->rigid.angular_velocity.v[1] = 0;
        }
        if (follower != 0)
            follower->object.flags = follower->object.flags & ~0x40000;
        object->state = 2;
        object_schedule(object, 300);
    }
    return 0;
}

const OBJECT_FACTORY canynlnd_beam_up_factory = {&canyon_beam_type, NULL};
const OBJECT_HANDLER canynlnd_beam_up_handler = {canyon_beam_callback};
