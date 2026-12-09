#include "game.h"
#include "projectile.h"
#include "camera.h"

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
    VECTOR3 vel;
    SVECTOR spin;
    uint16 spin_scale;
    CANYON_CONTROLLER *controller;
    CANYON_ROCK *prev, *next;
};

static const VECTOR3 canyon_damage_point = {
    .v = {0, 0, 0}
};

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
        controller->rock_count -= 1;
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

static sint32 canyon_remove_rock(CANYON_ROCK *rock)
{
    CANYON_CONTROLLER *controller = rock->controller;
    XASSERT(controller != NULL);
    if (controller != NULL)
        canyon_unlink_rock(rock);
    object_remove_registered(&rock->object);
    if (controller != NULL)
        controller->rock_count -= 1;
    return -1;
}

static const OBJECT_TYPE canyon_controller_type = {sizeof(CANYON_CONTROLLER), canyon_controller_release};
static const OBJECT_TYPE canyon_rock_type = {sizeof(CANYON_ROCK), canyon_rock_release};

static OBJECT *canyon_boulder_src_create(RESOURCE *res, uint32 idx)
{
    OBJECT *object = object_allocate(&object_base_type);
    object->res = res;
    object->tpl = idx;
    return object;
}

static uint32 canyon_spin_rate(uint32 size)
{
    return (uint32)(16777216 / ((sint32)(size * 12867) / 4096));
}

static sint32 canyon_abs32(sint32 val)
{
    return val < 0 ? (sint32)(0u - val) : val;
}

static sint32 canyon_rock_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    CANYON_ROCK *rock = (CANYON_ROCK *)object;
    COLLISION_CONTACT *contact = event != NULL ? event->contact : NULL;
    COLLISION_RESULT *resolved;
    FUNCTION_MARKER(0x00000244, "CANYNLND.DLL");
    if (mode == 0)
    {
        VECTOR3 point;
        SVECTOR n;
        sint32 ground;
        point.x = object->matrix.t[0];
        point.y = object->matrix.t[1] + object->extent;
        point.z = object->matrix.t[2];
        ground = object_ground_height(object, point.v, &n.vx, NULL);
        if (ground < point.y + 2048)
        {
            sint32 impact = (rock->vel.x * n.vx + rock->vel.y * n.vy + rock->vel.z * n.vz) / 2048;
            uint32 stopped = 0;
            if (impact < 0)
            {
                rock->vel.x -= impact * n.vx / 4096;
                rock->vel.y -= impact * n.vy / 4096;
                rock->vel.z -= impact * n.vz / 4096;
                rock->vel.y /= 2;
                object->matrix.t[1] = ground - object->extent;
            }
            else
            {
                rock->vel.x += n.vx * 90 / 4096;
                rock->vel.z += n.vz * 90 / 4096;
            }
            rock->spin.vx = -rock->vel.z * rock->spin_scale / 4096;
            rock->spin.vz = rock->vel.x * rock->spin_scale / 4096;
            if (n.vy < -3686)
            {
                sint32 ay = canyon_abs32(rock->vel.y);
                sint32 ax = canyon_abs32(rock->vel.x);
                sint32 az;
                if (ay < ax)
                    ay = ax;
                az = canyon_abs32(rock->vel.z);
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
                const RESOURCE *desc = object->res;
                const SOUND_BANK *table = desc->sound_bank;
                audio_play_at_point(voice, table, 0, object->matrix.t);
            }
        }
        else
        {
            rock->vel.y += 90;
        }
        matrix_apply_small_rot(&object->matrix, &object->matrix, &rock->spin);
        {
            uint32 frame = game_clock.sim_tick;
            object->matrix.t[0] += rock->vel.x;
            object->matrix.t[1] += rock->vel.y;
            object->matrix.t[2] += rock->vel.z;
            if ((frame - object->phase & 15) == 0)
                MatrixNormal(&object->matrix, &object->matrix);
        }
    }
    else if (mode == 2)
    {
        return canyon_remove_rock(rock);
    }
    else if (mode == 3)
    {
        OBJECT *other = contact->object;
        if ((uint32)other->kind == 7)
        {
            sint32 radius;
            GROUND_MODEL *model;
            if (object_apply_damage(object, other->counter) == 0)
                return 0;
            radius = object->extent;
            if (radius == 0)
                return canyon_remove_rock(rock);
            model = object->slot.ground;
            model->scale_z = radius / 16;
            model->scale_x = radius / 16;
            object->extent = (sint32)(object->extent * 2364) / 4096;
            rock->spin_scale = canyon_spin_rate(object->extent);
            if ((object->flags & 0x80) == 0)
                object_enable_updates(object);
        }
        else if ((object->flags & 0x80) != 0)
        {
            if ((uint32)other->kind == 2)
            {
                VEHICLE *vehicle = (VEHICLE *)other;
                uint32 ratio = 65536 / (uint32)vehicle->rigid.mass;
                if ((sint64)vector_dot(&rock->vel, &vehicle->rigid.vel) <= 0)
                {
                    VECTOR3 force;
                    uint32 i;
                    for (i = 0; i < 3; ++i)
                    {
                        sint32 product = rock->vel.v[i] * ratio;
                        force.v[i] = product < -1048576 ? -1048576 : product > 1048576 ? 1048576 : product;
                    }
                    object_apply_force(&vehicle->rigid, force.v, object->matrix.t);
                    vehicle_apply_damage_if_vulnerable((VEHICLE *)contact->object, -100, canyon_damage_point.v, 1);
                }
            }
            else
            {
                sint32 impact;
                col_resolve_contact(object, contact);
                resolved = &contact->result;
                impact = (rock->vel.x * resolved->world_n.vx + rock->vel.y * resolved->world_n.vy + rock->vel.z * resolved->world_n.vz) / 2048;
                if (impact < 0)
                {
                    rock->vel.x -= impact * resolved->world_n.vx / 4096;
                    rock->vel.y -= impact * resolved->world_n.vy / 4096;
                    rock->vel.z -= impact * resolved->world_n.vz / 4096;
                }
            }
        }
    }
    return 0;
}

static const OBJECT_HANDLER canyon_rock_handler = {canyon_rock_callback};

static sint32 canyon_boulder_src_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x00000940, "CANYNLND.DLL");
    if (mode == 1)
    {
        object->flags |= 0x22;
    }
    else if (mode == 9 && (object->flags & 1) == 0)
    {
        RESOURCE *desc = object->res;
        uint32 kind = object->tpl;
        OBJECT *child = object_create_hierarchy(desc, kind, &canyon_rock_type, 0);
        CANYON_ROCK *rock = (CANYON_ROCK *)child;
        CANYON_CONTROLLER *controller = (CANYON_CONTROLLER *)level_objects.controller;
        uint32 angle = object->rot.y + ((sint32)(random_next() << 8) >> 15) - 128;
        uint32 trig_phase;
        uint32 voice;
        object_update_extent(child);
        child->extent = (sint32)(child->extent * 2364) / 4096;
        child->id = 1000;
        child->phase = random_next();
        child->flags |= 0x488;
        child->attrib = object->attrib;
        child->counter = object->attrib;
        child->pos = object->pos;
        child->handler = &canyon_rock_handler;
        rock->vel.y = 0xFFFFF415;
        trig_phase = angle & 4095;
        rock->vel.x = ((sint16)rsin(trig_phase)) * 3051 / 4096;
        rock->vel.z = ((sint16)rcos(trig_phase)) * 3051 / 4096;
        rock->spin_scale = canyon_spin_rate(child->extent);
        object_attach_vehicle_effect(child);
        object_update_matrix(child);
        object_register(child);
        object_prepare_lod(child);
        voice = audio_find_voice();
        audio_play_at_point(voice, audio_playback.main_bank, 9, child->matrix.t);
        object_schedule(object, 300);
        canyon_link_rock(controller, rock);
        controller->rock_count += 1;
    }
    return 0;
}

static sint32 canyon_controller_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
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
            OBJECT *sel;
            bounds[0] = object->matrix.t[0] - 1024000;
            bounds[1] = object->matrix.t[0] + 1024000;
            bounds[2] = object->matrix.t[2] - 1024000;
            bounds[3] = object->matrix.t[2] + 1024000;
            sel = object_tree_find_in_area(object_tree, 49, 49, bounds);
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
static sint32 canyon_beacon_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event);
static sint32 canyon_beam_ride_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event);
static const OBJECT_HANDLER canyon_beacon_handler = {canyon_beacon_callback};
static const OBJECT_HANDLER canyon_beam_ride_handler = {canyon_beam_ride_callback};

static sint32 canyon_beacon_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x00000BE8, "CANYNLND.DLL");
    if (mode == 0)
    {
        object->rot.x += 91;
        object->rot.y += 68;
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

static sint32 canyon_beam_ride_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    VEHICLE *vehicle = (VEHICLE *)object;
    FUNCTION_MARKER(0x00000C50, "CANYNLND.DLL");
    if (mode == 0)
    {
        rigid_advance(&vehicle->rigid);
        if ((object->flags & 2) == 0)
            vehicle->rigid.vel.y -= 5760;
        object->pos.x = object->matrix.t[0];
        object->pos.y = object->matrix.t[1];
        object->pos.z = object->matrix.t[2];
    }
    return 0;
}

static sint32 canyon_beam_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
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
        if (object->state == 0)
        {
            OBJECT *child = object_create_hierarchy(object->res, 703, &object_base_type, 8);
            uint32 flags;
            child->handler = &canyon_beacon_handler;
            child->pos.x = object->pos.x;
            child->pos.y = object->pos.y - 81920;
            child->pos.z = object->pos.z;
            object_activate(child);
            flags = object->flags;
            object_ref_set(&beam->anchor, object, child);
            object->flags = flags & ~0x20;
            object_schedule(object, 900);
            object->state = 1;
        }
        else if (object->state == 1)
        {
            if (beam->anchor.object != NULL)
                object_remove_registered(beam->anchor.object);
            object_schedule(object, 1800);
            object->state = 0;
            object->flags |= 0x20;
        }
        else if (object->state == 2)
        {
            RESOURCE *desc = object->res;
            uint32 kind = object->tpl;
            OBJECT *mover = beam->passenger.object;
            VEHICLE *vehicle = (VEHICLE *)mover;
            OBJECT *child = object_create_hierarchy(desc, kind, &object_base_type, 8);
            OBJECT *src;
            sint32 y;
            sint32 z;
            uint32 voice;
            const SOUND_BANK *table;
            child->flags = 36;
            src = beam->anchor.object;
            y = src->pos.y;
            z = src->pos.z;
            child->pos.x = src->pos.x;
            child->pos.y = y;
            child->pos.z = z;
            child->handler = &object_anim_release_handler;
            object_activate(child);
            effect_flash_at(child->pos.v, 0x0800FF00);
            voice = audio_find_voice();
            table = object->res->sound_bank;
            audio_start_voice_at_point(voice, table, 1, child->pos.v);
            if (mover != NULL)
            {
                mover->matrix.t[0] = child->pos.x;
                mover->matrix.t[1] = child->pos.y - 409600;
                mover->matrix.t[2] = child->pos.z;
                vehicle->rigid.vel.x = 0;
                vehicle->rigid.vel.y = 0;
                vehicle->rigid.vel.z = 0;
                mover->flags &= 0xFCFFFFDD;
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
            uint32 voice;
            const SOUND_BANK *table;
            uint32 result;
            if (child != NULL)
                object_remove_registered(child);
            object->flags |= 0x20;
            object_ref_set(&beam->passenger, object, event->contact->object);
            voice = audio_find_voice();
            table = object->res->sound_bank;
            result = audio_start_voice_at_point(voice, table, 1, object->pos.v);
            audio_set_voice_volume(mover->voice, 0, result);
            mover->handler = &canyon_beam_ride_handler;
            mover->flags = (mover->flags | 0x03000000) & ~2;
            vehicle->rigid.vel.x = (object->pos.x - mover->matrix.t[0]) * 128 / 120;
            vehicle->rigid.vel.y = (object->pos.y - mover->matrix.t[1]) * 128 / 120;
            vehicle->rigid.vel.z = (object->pos.z - mover->matrix.t[2]) * 128 / 120;
            vehicle->rigid.angular_vel.x = 0;
            vehicle->rigid.angular_vel.y = 0x8000;
            vehicle->rigid.angular_vel.z = 0;
            if (follower != 0)
            {
                follower->object.flags |= 0xC0000;
                follower->vel.x = -follower->object.matrix.m[0][2] * 1525 / 4096;
                follower->vel.y = -3051;
                follower->vel.z = -follower->object.matrix.m[2][2] * 1525 / 4096;
            }
            object->flags &= ~2;
            object_cancel_schedule(object);
            object_restart_anim(object);
            object_enable_anim(object);
            return -1;
        }
    }
    else if (mode == 5)
    {
        OBJECT *mover = beam->passenger.object;
        VEHICLE *vehicle = (VEHICLE *)mover;
        uint32 flags = object->flags;
        FOLLOW_CAMERA *follower = mover != NULL ? vehicle->camera : NULL;
        uint32 voice;
        OBJECT *target;
        object->flags = flags | 2;
        object_disable_anim(object);
        voice = audio_find_voice();
        audio_start_voice_at_point(voice, audio_playback.main_bank, 37, object->pos.v);
        effect_flash_at(object->pos.v, 0x0800FF00);
        if (mover != NULL)
            mover->flags |= 0x22;
        target = object_list_get_id_first(&object_srcs, ((sint32)(random_next() * 3) >> 15) - 25);
        object_ref_set(&beam->anchor, object, target);
        if (mover != NULL)
        {
            vehicle->rigid.vel.x = (target->pos.x - mover->matrix.t[0]) * 128 / 300;
            vehicle->rigid.vel.y = (beam->anchor.object->pos.y - (mover->matrix.t[1] + 409600)) * 128 / 300;
            vehicle->rigid.vel.z = (beam->anchor.object->pos.z - mover->matrix.t[2]) * 128 / 300;
            vehicle->rigid.angular_vel.y = 0;
        }
        if (follower != 0)
            follower->object.flags &= ~0x40000;
        object->state = 2;
        object_schedule(object, 300);
    }
    return 0;
}

const OBJECT_FACTORY canynlnd_beam_up_factory = {&canyon_beam_type, NULL};
const OBJECT_HANDLER canynlnd_beam_up_handler = {canyon_beam_callback};
