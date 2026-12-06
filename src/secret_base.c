#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "secret_base.h"
#include "projectile.h"

SECRET_BASE_STATE secret_base_state;

static uint32 secret_notify_gate(OBJECT_NODE *node, void *context)
{
    OBJECT *object;
    const OBJECT_HANDLER *callback;
    const OBJECT_EVENT *event = context;
    FUNCTION_MARKER(0x000001AC, "SCRTBASE.DLL");
    object = node->object;
    if (object->id != 118)
        return 0;
    callback = object->handler;
    return callback != NULL ? object_event(callback, object, 9, event) : 0;
}

static uint32 secret_controller_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x00000200, "SCRTBASE.DLL");
    if (mode == 1)
    {
        OBJECT *src;
        OBJECT *active;
        secret_base_state.rocket_active = 0;
        src = object_list_get_id_first(&object_srcs, 256);
        active = pickup_spawn_from_src(0x7F000000, src);
        game_flow.pickups.weapons = active != 0;
        object->state = 30;
    }
    if (mode == 1 || mode == 2)
    {
        uint32 tick = object->health;
        sint8 phase;
        object->health = tick + 1;
        if ((tick & 3) == 0)
            vehicle_schedule_ai();
        phase = object->state - 1;
        object->state = phase;
        if (phase == 0)
        {
            OBJECT_TREE *tree = object_tree;
            OBJECT_EVENT gate_event = {OBJECT_EVENT_SCALAR, {1}};
            object_tree_visit(tree, secret_notify_gate, &gate_event);
        }
        else if (phase < 0)
        {
            OBJECT_NODE *node = object_active.head.next;
            OBJECT_NODE *next = node->next;
            while (next != 0)
            {
                OBJECT *other = node->object;
                if (other->kind == 2 && other->health != 0 && other->pos.z <= 0x04B31FFF)
                {
                    OBJECT_EVENT target_event = {OBJECT_EVENT_OBJECT, {.object = other}};
                    object_list_send_event(&object_active, 9, &target_event, 0);
                }
                node = next;
                next = next->next;
            }
            if ((sint8)object->state == -4)
            {
                uint32 random = random_next();
                OBJECT_TREE *tree;
                OBJECT_EVENT gate_event = {OBJECT_EVENT_SCALAR, {0}};
                object->state = (random * 30 >> 15) + 30;
                tree = object_tree;
                object_tree_visit(tree, secret_notify_gate, &gate_event);
            }
        }
        object_schedule(object, 60);
    }
    else if (mode == 17)
    {
        pickup_handle_destroyed_object(object);
    }
    return 0;
}

const OBJECT_FACTORY scrtbase_scrt_base_factory = {&object_base_type, NULL};
const OBJECT_HANDLER scrtbase_scrt_base_handler = {secret_controller_callback};

static uint32 secret_update_loop_sound(OBJECT *object, uint32 sample)
{
    uint32 volume;
    sint32 channel;
    FUNCTION_MARKER(0x000003F4, "SCRTBASE.DLL");
    volume = audio_loop_volume(object->pos.v);
    if (volume != 0)
    {
        channel = object->voice;
        if (channel != 0)
            return audio_set_voice_volume(channel, volume, volume);
        {
            uint32 allocated = audio_find_voice();
            const RESOURCE *resource = object->resource;
            const SOUND_BANK *bank;
            object->voice = allocated;
            bank = resource->sound_bank;
            return audio_start_voice((sint8)allocated, bank, sample, volume, allocated << 24);
        }
    }
    channel = object->voice;
    if (channel != 0)
    {
        uint32 result = audio_stop_voice(channel, 0);
        object->voice = 0;
        return result;
    }
    return 0;
}

static uint32 secret_radar_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 target;
    uint32 val = event != NULL ? event->val.scalar : 0;
    static const uint8 dispatch[10] = {0, 255, 255, 3, 4, 255, 255, 255, 8, 9};
    FUNCTION_MARKER(0x000004A8, "SCRTBASE.DLL");
    if (mode >= 10)
        return 0;
    target = dispatch[mode];
    switch (target)
    {
        case 0:
        {
            OBJECT *child = object->child;
            uint32 heading = (uint16)child->rotation.y;
            child->rotation.y = heading + 17;
            if (val != 0)
            {
                child = object->child;
                object_update_matrix(child);
                if ((object->flags & 0x80) != 0)
                    secret_update_loop_sound(object, 1);
            }
            return 0;
        }
        case 9:
            if (val == 0)
            {
                uint32 carrier = object_disable_updates(object);
                sint32 channel = object->voice;
                audio_stop_voice(channel, carrier);
                object->voice = 0;
            }
            else if (val == 1)
            {
                if ((object->flags & 0x80) != 0)
                    game_fatal("?");
                if (object->child != 0)
                {
                    OBJECT *child;
                    MODEL *model;
                    uint32 flags;
                    object_enable_updates(object);
                    child = object->child;
                    model = child->model;
                    flags = model->flags;
                    model->flags = (flags & 0xFFFB) | 1;
                }
            }
            return 0;
        case 3:
        {
            OBJECT *other = event->contact->object;
            if (other->kind != 7)
                return 0;
            val = other->health;
        }
        case 8:
            if (object_apply_damage(object, val) != 0)
                object_disable_updates(object);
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

static uint32 secret_fill_navigation(const OBJECT *object, uint32 flags)
{
    PSX_RECT rect;
    const COLLISION_BOUNDS *bounds;
    uint32 pos;
    uint32 bound;
    sint32 left;
    sint32 top;
    sint32 end;
    FUNCTION_MARKER(0x00000624, "SCRTBASE.DLL");
    bounds = &((const COLLISION_BOX *)object->shape.recs)->bounds;
    pos = object->pos.x;
    bound = bounds->lower.x;
    left = (sint32)(pos + bound) / 65536;
    rect.x = left;
    pos = object->pos.z;
    bound = bounds->lower.z;
    top = (sint32)(pos + bound) / 65536;
    rect.y = top;
    pos = object->pos.x;
    bound = bounds->upper.x;
    end = (sint32)(pos + bound + 0xFFFF) / 65536;
    rect.w = end - left;
    pos = object->pos.z;
    bound = bounds->upper.z;
    end = (sint32)(pos + bound + 0xFFFF) / 65536;
    rect.h = end - top;
    return navigation_fill_area(&rect, flags);
}

static uint32 secret_fence_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 changed;
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x000006F4, "SCRTBASE.DLL");
    if (mode == 3)
        changed = object_apply_contact_damage(object, event->contact);
    else if (mode == 8)
        changed = object_apply_damage(object, val);
    else
        return 0;
    if (changed == 0)
        return 0;
    secret_fill_navigation(object, 0x8F80);
    return 0xFFFFFFFF;
}

static uint32 secret_catwalk_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x000025EC, "SCRTBASE.DLL");
    if (mode == 3)
    {
        OBJECT *other = event->contact->object;
        if (other->kind != 7)
            return 0;
        val = other->health;
    }
    else if (mode != 8)
    {
        return 0;
    }
    if (object_apply_damage(object, val) != 0)
    {
        sint32 identity = object->id;
        object_tree_broadcast_event(9, &(OBJECT_EVENT){OBJECT_EVENT_SCALAR, {.scalar = identity}});
    }
    return 0;
}

const OBJECT_FACTORY scrtbase_radar_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER scrtbase_radar_1_handler = {secret_radar_callback};
const OBJECT_FACTORY scrtbase_fence_left_factory = {&object_base_type, NULL};
const OBJECT_HANDLER scrtbase_fence_left_handler = {secret_fence_callback};
const OBJECT_FACTORY scrtbase_catwalk_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER scrtbase_catwalk_1_handler = {secret_catwalk_callback};

typedef struct SECRET_TURRET
{
    OBJECT object;
    OBJECT_REF target;
} SECRET_TURRET;

static const OBJECT_TYPE secret_turret_type = {sizeof(SECRET_TURRET), NULL};
static uint32 secret_turret_bolt_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event);
static const OBJECT_HANDLER secret_turret_bolt_handler = {secret_turret_bolt_callback};

static uint32 secret_turret_bolt_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *bolt = (PROJECTILE *)object;
    FUNCTION_MARKER(0x0000076C, "SCRTBASE.DLL");
    if (mode == 0)
    {
        uint16 timer = bolt->timer[1] - 1;
        bolt->timer[1] = timer;
        if (timer == 0 && (sint16)bolt->timer[0] != 0)
        {
            OBJECT *child = object_create_hierarchy(object->resource, 481, &projectile_type, 8);
            PROJECTILE *created = (PROJECTILE *)child;
            const OBJECT_TEMPLATE *desc = object_find_template(object, 0x8000);
            uint32 identity = object->id;
            uint32 health;
            uint32 depth;
            uint32 a;
            uint32 b;
            uint32 c;
            child->kind = 7;
            child->flags = 132;
            child->id = identity;
            health = object->health;
            child->handler = &secret_turret_bolt_handler;
            child->health = health;
            object_activate(child);
            depth = bolt->timer[0];
            created->timer[1] = 4;
            created->timer[0] = depth - 1;
            a = bolt->velocity.v[0];
            b = bolt->velocity.v[1];
            c = bolt->velocity.v[2];
            created->velocity.v[0] = a;
            created->velocity.v[1] = b;
            created->velocity.v[2] = c;
            memmove(&child->transform.sdk, &object->transform.sdk, sizeof(MATRIX));
            matrix_transform_long(&object->transform.sdk, desc->pos.v, child->transform.t);
        }
    }
    else if (mode == 3)
    {
        uint32 flags;
        uint32 voice;
        const SOUND_BANK *table;
        OBJECT *other;
        effect_spawn_sparks(object->pos.v);
        flags = object->flags;
        object->flags = flags | 0x20;
        voice = audio_find_voice();
        table = audio_playback.main_bank;
        audio_play_at_point(voice, table, 65, object->transform.t);
        effect_flash_at(object->transform.t, 0x08C0C000);
        other = event->contact->object;
        if (other->kind == 2)
        {
            sint32 identity = other->id;
            if (identity < 0)
                input_rumble_set_frames(~(uint32)identity, 20);
        }
    }
    else if (mode == 5)
    {
        object_remove_registered(object);
        return 0xFFFFFFFF;
    }
    return 0;
}

static uint32 secret_turret_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    SECRET_TURRET *turret = (SECRET_TURRET *)object;
    uint32 val = event != NULL ? event->val.scalar : 0;
    uint32 target;
    static const uint8 dispatch[9] = {0, 1, 2, 3, 255, 255, 255, 255, 8};
    FUNCTION_MARKER(0x00000970, "SCRTBASE.DLL");
    if (mode >= 9)
        return 0;
    target = dispatch[mode];
    switch (target)
    {
        case 0:
        {
            OBJECT *child = object->child;
            OBJECT *other = turret->target.object;
            const MATRIX *matrix;
            if (other == NULL)
            {
                object_disable_updates(object);
                return 0;
            }
            matrix = object_world_matrix(child);
            VECTOR3 local;
            uint32 angle;
            sint32 yaw;
            sint32 pitch;
            uint32 heading;
            sint32 tilt;
            matrix_inverse_transform_long(matrix, other->pos.v, local.v);
            angle = ratan2(local.v[0], local.v[2]);
            yaw = (sint32)(angle << 20) >> 20;
            angle = ratan2(local.v[1], local.v[2]);
            pitch = (sint32)((-angle) << 20) >> 20;
            heading = (uint16)child->rotation.y;
            child->rotation.y = heading + yaw / 4;
            tilt = child->rotation.x + pitch / 4;
            if (tilt < -341)
                tilt = -341;
            else if (tilt > 341)
                tilt = 341;
            child->rotation.x = tilt;
            object_update_matrix(child);
            if (local.v[2] > 1024000 || other->health == 0)
            {
                object_ref_clear(&turret->target);
                object_disable_updates(object);
            }
            return 0;
        }
        case 2:
            if (turret->target.object != NULL)
            {
                OBJECT *flash = object_create_hierarchy(object->resource, 483, &object_base_type, 8);
                OBJECT *weapon = object->child;
                PROJECTILE *projectile = projectile_create(object, weapon, 481, flash);
                OBJECT *created = &projectile->owned.object;
                uint32 voice;
                const RESOURCE *resource;
                const SOUND_BANK *bank;
                created->flags = 132;
                created->health = 50;
                created->handler = &secret_turret_bolt_handler;
                projectile->timer[1] = 4;
                projectile->timer[0] = 8;
                object_register(created);
                flash->flags = 16;
                flash->handler = &object_animation_release_handler;
                object_enable_animation(flash);
                voice = audio_find_voice();
                resource = object->resource;
                bank = resource->sound_bank;
                audio_play_at_point(voice, bank, 0, created->transform.t);
            }
            else
            {
                OBJECT_NODE *node = object_active.head.next;
                OBJECT_NODE *next = node->next;
                while (next != 0)
                {
                    OBJECT *other = node->object;
                    if (other->kind == 2 && other->health != 0 && (sint32)vector_distance((const VECTOR3 *)object->pos.v, (const VECTOR3 *)other->pos.v) <= 819199)
                    {
                        uint32 voice;
                        const RESOURCE *resource;
                        const SOUND_BANK *bank;
                        object_ref_set(&turret->target, object, other);
                        object_enable_updates(object);
                        voice = audio_find_voice();
                        resource = object->resource;
                        bank = resource->sound_bank;
                        audio_start_voice_at_point(voice, bank, 2, object->pos.v);
                        break;
                    }
                    node = next;
                    next = next->next;
                }
            }
            object_schedule(object, 60);
            return 0;
        case 3:
        {
            OBJECT *other = event->contact->object;
            if (other->kind != 7)
                return 0;
            val = other->health;
        }
        case 8:
            if (object_apply_damage(object, val) != 0)
            {
                object_cancel_schedule(object);
                object_disable_updates(object);
            }
            return 0;
        case 1:
            object_schedule(object, object->phase + 30);
            return 0;
        case 255:
            return 0;
        default:
            abort();
    }
}

const OBJECT_FACTORY scrtbase_turret_1_factory = {&secret_turret_type, NULL};
const OBJECT_HANDLER scrtbase_turret_1_handler = {secret_turret_callback};

typedef struct SECRET_GROUND_WAVE
{
    OBJECT object;
    uint32 counter;
    uint16 cur[32][32];
    sint16 prev[32][32];
    uint8 radius[32][32];
} SECRET_GROUND_WAVE;

typedef struct SECRET_ROCKET_SMOKE
{
    OBJECT object;
    VECTOR3 velocity;
    uint16 spin;
} SECRET_ROCKET_SMOKE;

typedef struct SECRET_HOMING_ROCKET
{
    OBJECT object;
    OBJECT_REF target;
    VECTOR3 velocity;
    uint16 timer;
} SECRET_HOMING_ROCKET;

static const OBJECT_TYPE secret_ground_wave_type = {sizeof(SECRET_GROUND_WAVE), NULL};
static const OBJECT_TYPE secret_rocket_smoke_type = {sizeof(SECRET_ROCKET_SMOKE), NULL};
static const OBJECT_TYPE secret_homing_rocket_type = {sizeof(SECRET_HOMING_ROCKET), NULL};
static uint32 secret_ground_wave_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event);
static uint32 secret_rocket_smoke_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event);
static uint32 secret_homing_rocket_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event);
static const OBJECT_HANDLER secret_ground_wave_handler = {secret_ground_wave_callback};
static const OBJECT_HANDLER secret_rocket_smoke_handler = {secret_rocket_smoke_callback};
static const OBJECT_HANDLER secret_homing_rocket_handler = {secret_homing_rocket_callback};

static sint32 secret_limit(sint32 val, sint32 limit)
{
    if (val < -limit)
        return -limit;
    return val > limit ? limit : val;
}

static void secret_transform_point(const MATRIX *matrix, sint32 *point)
{
    VECTOR3 output;
    matrix_transform_long(matrix, point, output.v);
    point[0] = output.v[0];
    point[1] = output.v[1];
    point[2] = output.v[2];
}

static uint32 secret_ground_wave_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    SECRET_GROUND_WAVE *state = (SECRET_GROUND_WAVE *)object;
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x00000CA0, "SCRTBASE.DLL");
    if (mode == 1)
    {
        sint32 row;
        for (row = -16; row < 16; ++row)
        {
            sint32 column;
            sint32 row_sq = row * row;
            for (column = -16; column < 16; ++column)
            {
                uint32 radius = SquareRoot0((row_sq + column * column) << 6);
                state->radius[row + 16][column + 16] = radius;
            }
        }
        return 0;
    }
    if (mode != 0)
        return 0;
    if (val != 0)
    {
        uint32 start_x = object->pos.x / 65536 - 16;
        uint32 start_z = object->pos.z / 65536 - 16;
        uint32 wave = (sint32)state->counter / 2 + 48;
        uint32 row;
        for (row = 0; row < 32; ++row)
        {
            uint32 x = start_x + row;
            uint32 column;
            for (column = 0; column < 32; ++column)
            {
                uint32 radius = state->radius[row][column];
                sint32 distance = 128 - radius;
                sint32 sq = distance * distance;
                uint32 phase = (radius - wave) << 7;
                sint32 mag = (sint32)phase < 0 ? -phase : phase;
                uint32 shape = 0;
                sint32 prev;
                sint32 delta;
                if (mag < 4096)
                {
                    uint32 trig_phase = phase & 0xFFF;
                    sint32 s = (sint16)rsin(trig_phase);
                    uint32 height = s * sq / 1048576;
                    sint32 c = (sint16)rcos(trig_phase);
                    shape = height | ((0u - (c / 512)) << 11);
                }
                prev = state->prev[row][column];
                state->cur[row][column] = shape;
                delta = (sint16)shape - prev;
                if (delta != 0)
                {
                    uint32 z = start_z + column;
                    uint16 *cell = terrain_height_cell(x, z);
                    uint32 height = *cell;
                    *cell = height + delta;
                }
            }
        }
        memcpy(state->prev, state->cur, sizeof(state->prev));
    }
    {
        uint32 counter = state->counter + 1;
        state->counter = counter;
        if (counter == 257)
        {
            uint32 start_x = object->pos.x / 65536 - 16;
            uint32 start_z = object->pos.z / 65536 - 16;
            uint32 row;
            for (row = 0; row < 32; ++row)
            {
                uint32 x = start_x + row;
                uint32 column;
                for (column = 0; column < 32; ++column)
                {
                    sint32 prev = state->prev[row][column];
                    if (prev != 0)
                    {
                        uint32 z = start_z + column;
                        uint16 *cell = terrain_height_cell(x, z);
                        uint32 height = *cell;
                        *cell = height - prev;
                    }
                }
            }
            object_remove_registered(object);
            return 0xFFFFFFFF;
        }
    }
    return 0;
}

static uint32 secret_rocket_smoke_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    SECRET_ROCKET_SMOKE *smoke = (SECRET_ROCKET_SMOKE *)object;
    FUNCTION_MARKER(0x0000100C, "SCRTBASE.DLL");
    if (mode == 0)
    {
        uint32 x = object->pos.x;
        uint32 vx = smoke->velocity.v[0];
        uint32 y;
        uint32 vy;
        uint32 z;
        uint32 vz;
        sint32 product;
        uint32 roll;
        uint32 spin;
        object->pos.x = x + vx;
        y = object->pos.y;
        vy = smoke->velocity.v[1];
        z = object->pos.z;
        object->pos.y = y + vy;
        vz = smoke->velocity.v[2];
        object->pos.z = z + vz;
        vx = smoke->velocity.v[0];
        smoke->velocity.v[0] = (sint32)(vx * 3968) >> 12;
        vy = smoke->velocity.v[1];
        vz = smoke->velocity.v[2];
        product = vy * 3968;
        smoke->velocity.v[1] = product >> 12;
        product = vz * 3968;
        smoke->velocity.v[2] = product >> 12;
        roll = (uint16)object->rotation.z;
        spin = smoke->spin;
        object->rotation.z = roll + spin;
        object_update_matrix(object);
    }
    else if (mode == 5)
    {
        object_remove_registered(object);
        return 0xFFFFFFFF;
    }
    return 0;
}

static uint32 secret_homing_rocket_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 bounds_lower_y, bounds_upper_y, impact_lower_y, impact_upper_y, impact_x, impact_y, object_x, object_z, other_x, other_z;
    SECRET_HOMING_ROCKET *rocket = (SECRET_HOMING_ROCKET *)object;
    uint32 val = event != NULL ? event->val.scalar : 0;
    uint32 target;
    static const uint8 dispatch[5] = {0, 1, 2, 3, 4};
    VECTOR3 local;
    VECTOR3 impact;
    FUNCTION_MARKER(0x000010F4, "SCRTBASE.DLL");
    if (mode >= 5)
        return 0;
    target = dispatch[mode];
    switch (target)
    {
        case 0:
        {
            uint32 x = object->pos.x;
            uint32 vx = rocket->velocity.v[0];
            uint32 y;
            uint32 vy;
            uint32 z;
            uint32 vz;
            uint32 timer;
            object->pos.x = x + vx;
            y = object->pos.y;
            vy = rocket->velocity.v[1];
            z = object->pos.z;
            object->pos.y = y + vy;
            vz = rocket->velocity.v[2];
            object->pos.z = z + vz;
            x = object->pos.x;
            y = object->pos.y;
            z = object->pos.z;
            object->transform.t[0] = x;
            object->transform.t[1] = y;
            object->transform.t[2] = z;
            if (val != 0)
            {
                uint32 volume = audio_pos_volume(object->pos.v);
                sint32 channel = object->voice;
                audio_set_voice_volume(channel, volume, volume);
            }
            timer = rocket->timer + 1;
            rocket->timer = timer;
            if ((timer & 3) == 0)
            {
                OBJECT *particle = object_create_hierarchy(resource_library[14u], 19, &secret_rocket_smoke_type, 8);
                SECRET_ROCKET_SMOKE *smoke = (SECRET_ROCKET_SMOKE *)particle;
                sint32 phase;
                uint32 dir;
                particle->kind = 4;
                particle->flags = 0x4B4;
                x = object->pos.x;
                y = object->pos.y;
                z = object->pos.z;
                particle->pos.x = x;
                particle->pos.y = y;
                particle->pos.z = z;
                particle->handler = &secret_rocket_smoke_handler;
                phase = (sint16)rocket->timer;
                particle->rotation.z = phase * 96;
                dir = object->transform.m[0][2];
                smoke->velocity.v[0] = -dir;
                dir = object->transform.m[1][2];
                smoke->velocity.v[1] = -dir;
                dir = object->transform.m[2][2];
                smoke->velocity.v[2] = -dir;
                object_activate(particle);
            }
            if ((sint16)rocket->timer < 240)
            {
                sint32 ax = object->transform.m[0][2] * 28 / 4096;
                sint32 ay = object->transform.m[1][2] * 28 / 4096;
                sint32 az;
                vx = rocket->velocity.v[0];
                rocket->velocity.v[0] = vx + ax;
                az = object->transform.m[2][2] * 28 / 4096;
                vy = rocket->velocity.v[1];
                rocket->velocity.v[1] = vy + ay;
                vz = rocket->velocity.v[2];
                rocket->velocity.v[2] = vz + az;
                return 0;
            }
            {
                const COLLISION_BOUNDS *bounds = &((const COLLISION_BOX *)object->shape.recs)->bounds;
                OBJECT *other = rocket->target.object;
                sint32 pitch;
                sint32 yaw;
                uint32 phase;
                uint32 clock;
                uint32 desired;
                sint32 correction;
                sint32 dir;
                sint32 counter;
                uint32 bounds_lower_x;
                uint32 bounds_upper_x;
                sint32 height;
                if (other == 0)
                {
                    local.v[0] = 0;
                    local.v[1] = 4096;
                    local.v[2] = 0;
                }
                else
                {
                    if (other->health == 0)
                    {
                        object_ref_clear(&rocket->target);
                    }
                    if ((sint8)object->state != 0)
                    {
                        matrix_inverse_transform_long(&object->transform.sdk, other->pos.v, local.v);
                    }
                    else
                    {
                        other_x = other->pos.x;
                        object_x = object->pos.x;
                        local.v[0] = other_x - object_x;
                        local.v[1] = 0;
                        other_z = other->pos.z;
                        object_z = object->pos.z;
                        local.v[2] = other_z - object_z;
                        matrix_inverse_rotate_long(&object->transform.sdk, local.v, local.v);
                    }
                }
                pitch = secret_limit(ratan2((0u - local.v[1]), local.v[2]), 64);
                yaw = secret_limit(ratan2(local.v[0], local.v[2]), 64);
                matrix_rotate_axes(&object->transform.sdk, pitch, yaw, 0);
                phase = object->phase;
                clock = game_clock.sim_tick;
                if (((clock - phase) & 31) == 0)
                    MatrixNormal(&object->transform.sdk, &object->transform.sdk);
                dir = object->transform.m[0][2];
                vx = rocket->velocity.v[0];
                desired = dir * 15258 / 4096;
                correction = secret_limit((sint32)(desired - vx) / 16, 256);
                dir = object->transform.m[1][2];
                vx = rocket->velocity.v[0];
                rocket->velocity.v[0] = vx + correction;
                desired = dir * 15258 / 4096;
                vy = rocket->velocity.v[1];
                correction = secret_limit((sint32)(desired - vy) / 16, 256);
                dir = object->transform.m[2][2];
                vy = rocket->velocity.v[1];
                rocket->velocity.v[1] = vy + correction;
                desired = dir * 15258 / 4096;
                vz = rocket->velocity.v[2];
                correction = secret_limit((sint32)(desired - vz) / 16, 256);
                vz = rocket->velocity.v[2];
                counter = (sint16)rocket->timer;
                rocket->velocity.v[2] = vz + correction;
                if (counter >= 601)
                {
                    object->state = 1;
                }
                else if (counter >= 61)
                {
                    sint32 az = local.v[2] < 0 ? (sint32)(0u - local.v[2]) : local.v[2];
                    sint32 ax = local.v[0] < 0 ? (sint32)(0u - local.v[0]) : local.v[0];
                    if (az < ax)
                        az = ax;
                    if (az <= 1023999)
                        object->state = 1;
                }
                bounds_lower_x = bounds->lower.x;
                bounds_upper_x = bounds->upper.x;
                local.v[0] = (sint32)(bounds_lower_x + bounds_upper_x) / 2;
                bounds_lower_y = bounds->lower.y;
                bounds_upper_y = bounds->upper.y;
                local.v[1] = (sint32)(bounds_lower_y + bounds_upper_y) / 2;
                local.v[2] = bounds->upper.z;
                secret_transform_point(&object->transform.sdk, local.v);
                height = terrain_height_at(local.v[0], local.v[2]);
                if (local.v[1] < height)
                    return 0;
            }
        }
        case 3:
        {
            const COLLISION_BOUNDS *bounds = &((const COLLISION_BOX *)object->shape.recs)->bounds;
            uint32 impact_lower_x = bounds->lower.x;
            uint32 impact_upper_x = bounds->upper.x;
            OBJECT *effect;
            uint32 flags;
            uint32 voice;
            const SOUND_BANK *bank;
            OBJECT *wave;
            impact.v[0] = (sint32)(impact_lower_x + impact_upper_x) / 2;
            impact_lower_y = bounds->lower.y;
            impact_upper_y = bounds->upper.y;
            impact.v[1] = (sint32)(impact_lower_y + impact_upper_y) / 2;
            impact.v[2] = bounds->upper.z;
            secret_transform_point(&object->transform.sdk, impact.v);
            impact.v[1] = terrain_height_at(impact.v[0], impact.v[2]);
            effect = effect_ground_at(impact.v, 41, 300);
            flags = effect->flags;
            effect->flags = flags | 0x10;
            effect_spawn_at(impact.v, 0);
            voice = audio_find_voice();
            bank = audio_playback.main_bank;
            audio_play_at_point(voice, bank, 56, impact.v);
            flags = object->flags;
            object->flags = flags | 0x22;
            object_schedule(object, 15);
            object_disable_updates(object);
            wave = object_allocate(&secret_ground_wave_type);
            wave->handler = &secret_ground_wave_handler;
            impact_x = impact.v[0];
            impact_y = impact.v[1];
            flags = impact.v[2];
            wave->pos.x = impact_x;
            wave->pos.y = impact_y;
            wave->pos.z = flags;
            wave->flags = 0xA0;
            object_activate(wave);
            return 0xFFFFFFFF;
        }
        case 2:
        {
            uint32 voice = audio_find_voice();
            const SOUND_BANK *bank = audio_playback.main_bank;
            audio_play_at_point(voice, bank, 57, object->transform.t);
            object_remove_registered(object);
            return 0xFFFFFFFF;
        }
        case 1:
        {
            uint32 voice = audio_find_voice();
            const RESOURCE *resource = object->resource;
            const SOUND_BANK *bank;
            object->voice = voice;
            bank = resource->sound_bank;
            audio_start_voice((sint8)voice, bank, 3, 0, voice << 24);
            return 0;
        }
        case 4:
            audio_stop_voice(object->voice, 0);
            return 0;
        case 0x181C:
            return 0;
        default:
            abort();
    }
}

static OBJECT *secret_rocket_create(OBJECT *object, VEHICLE *target)
{
    OBJECT *child;
    SECRET_HOMING_ROCKET *rocket;
    const OBJECT_TEMPLATE *desc;
    uint32 x;
    uint32 y;
    uint32 z;
    uint32 identity;
    OBJECT *owner;
    FUNCTION_MARKER(0x0000183C, "SCRTBASE.DLL");
    child = object_create_hierarchy(object->resource, 439, &secret_homing_rocket_type, 8);
    rocket = (SECRET_HOMING_ROCKET *)child;
    desc = object_find_template(object, 0x8000);
    object_compose_template_matrix(&child->transform.sdk, object, desc, NULL);
    x = child->transform.t[0];
    y = child->transform.t[1];
    z = child->transform.t[2];
    child->pos.x = x;
    child->pos.y = y;
    child->pos.z = z;
    child->flags = 132;
    child->kind = 7;
    identity = object->id;
    child->health = 0;
    child->handler = &secret_homing_rocket_handler;
    child->id = identity;
    owner = target->target.object;
    object_ref_set(&rocket->target, child, owner != NULL ? owner : &target->rigid.object);
    object_activate(child);
    return child;
}

typedef struct SECRET_MISSILE_SILO
{
    OBJECT object;
    OBJECT *door;
} SECRET_MISSILE_SILO;

static const OBJECT_TYPE secret_missile_silo_type = {sizeof(SECRET_MISSILE_SILO), NULL};

static uint16 secret_animation_time(const OBJECT *object)
{
    RESOURCE_DATA animation = object->animation;
    XASSERT(animation.data != NULL && animation.bytes >= 2);
    if (animation.data == NULL || animation.bytes < 2)
        game_fatal("Missing secret gate animation key");
    return animation.data[0] | ((uint16)animation.data[1] << 8);
}

static uint32 secret_missile_silo_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    SECRET_MISSILE_SILO *silo = (SECRET_MISSILE_SILO *)object;
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x00001904, "SCRTBASE.DLL");
    if (mode == 1)
    {
        OBJECT *child = object->child;
        while (child != 0)
        {
            if (child->id == 0)
            {
                silo->door = child;
                child->kind = 3;
                break;
            }
            child = child->next;
        }
        object_reset_animation(object);
        object_animate(object, 0);
    }
    else if (mode == 2)
    {
        OBJECT *child = silo->door;
        uint32 flags = child->flags;
        child->flags = flags & 0xFFFFFFDF;
        object->state = 0;
        object_reset_animation(object);
        object_animate(object, 0);
    }
    else if (mode == 3)
    {
        OBJECT *component = event->contact->object0;
        if (component->kind == 3)
        {
            OBJECT *other = event->contact->object;
            if (other->kind == 2)
            {
                uint32 flags = component->flags;
                component->flags = flags | 0x20;
                if ((sint8)object->state == 1)
                {
                    uint32 time;
                    uint16 animation_time;
                    uint32 voice;
                    const SOUND_BANK *table;
                    other = event->contact->object;
                    secret_rocket_create(object, (VEHICLE *)other);
                    time = object->anim_tick;
                    animation_time = secret_animation_time(object);
                    object->state = 2;
                    time += animation_time;
                    object_animate(object, time);
                    voice = audio_find_voice();
                    other = event->contact->object;
                    table = audio_playback.main_bank;
                    audio_start_voice_at_point(voice, table, 20, other->transform.t);
                }
                return 0;
            }
        }
        if (object_apply_contact_damage(object, event->contact) != 0)
            object_cancel_schedule(object);
    }
    else if (mode == 8)
    {
        if (object_apply_damage(object, val) != 0)
            object_cancel_schedule(object);
    }
    return 0;
}

static uint32 secret_headquarters_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x00001ACC, "SCRTBASE.DLL");
    if (mode == 1)
    {
        OBJECT *child = object->child;
        child->kind = 3;
    }
    else if (mode == 2)
    {
        OBJECT *child = object->child;
        uint32 flags = child->flags;
        child->flags = flags & 0xFFFFFFDF;
    }
    else if (mode == 3)
    {
        OBJECT *component = event->contact->object0;
        if (component->kind == 3)
        {
            OBJECT *other = event->contact->object;
            if (other->kind == 2)
            {
                VEHICLE *vehicle = (VEHICLE *)other;
                OBJECT *sel = object_find_static_id(vehicle->rigid.velocity.v[0] < 0 ? 117 : 116);
                uint32 time = secret_animation_time(sel);
                uint32 flags;
                uint32 voice;
                const SOUND_BANK *table;
                object_animate(sel, time);
                sel->state = 1;
                object_schedule(sel, 600);
                object_schedule(object, 600);
                flags = component->flags;
                component->flags = flags | 0x20;
                voice = audio_find_voice();
                table = audio_playback.main_bank;
                audio_start_voice_at_point(voice, table, 20, other->transform.t);
                return 0;
            }
        }
        if (object_apply_contact_damage(object, event->contact) != 0)
            object_cancel_schedule(object);
    }
    else if (mode == 8)
    {
        if (object_apply_damage(object, val) != 0)
            object_cancel_schedule(object);
    }
    return 0;
}

const OBJECT_FACTORY scrtbase_m_silo_factory = {&secret_missile_silo_type, NULL};
const OBJECT_HANDLER scrtbase_m_silo_handler = {secret_missile_silo_callback};
const OBJECT_FACTORY scrtbase_hq_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER scrtbase_hq_1_handler = {secret_headquarters_callback};

static const OBJECT_TYPE secret_proto_saucer_type = {sizeof(RIGID_OBJECT), NULL};
static const uint32 secret_proto_pickup_masks[4] = {0x40000000, 0x3F000000, 0x780000, 0x780000};

static uint32 secret_proto_saucer_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    RIGID_OBJECT *rigid = (RIGID_OBJECT *)object;
    uint32 val = event != NULL ? event->val.scalar : 0;
    COLLISION_CONTACT *contact = event != NULL ? event->contact : NULL;
    COLLISION_RESULT *resolved;
    static const uint8 dispatch[9] = {0, 1, 255, 3, 255, 255, 6, 255, 8};
    uint32 target;
    FUNCTION_MARKER(0x0000266C, "SCRTBASE.DLL");
    if (mode >= 9)
        return 0;
    target = dispatch[mode];
    switch (target)
    {
        case 0:
            if ((object->flags & 0x10000) != 0)
            {
                object_step_corner_physics(rigid, &((const COLLISION_BOX *)object->shape.recs)->bounds);
            }
            else
            {
                uint32 height = object_ground_height(object, object->transform.t, NULL, NULL);
                sint32 error = (sint32)(height - object->transform.t[1]) / 256;
                sint16 tilt = object->transform.m[1][2];
                uint32 angular_x = rigid->angular_velocity.v[0];
                uint32 angular_z;
                uint32 velocity_y;
                uint32 absolute = error;
                sint32 denominator;
                uint32 velocity_x;
                uint32 velocity_z;
                sint32 product;
                if (tilt > 0)
                    angular_x += 512;
                else
                    angular_x -= 512;
                tilt = object->transform.m[1][0];
                rigid->angular_velocity.v[0] = angular_x;
                angular_z = rigid->angular_velocity.v[2];
                if (tilt < 0)
                    angular_z += 512;
                else
                    angular_z -= 512;
                if (error < 0)
                    absolute = -absolute;
                product = error * absolute;
                velocity_y = rigid->velocity.v[1] + 0x1C00u;
                denominator = product > 2048 ? product : 2048;
                rigid->angular_velocity.v[2] = angular_z;
                rigid->velocity.v[1] = velocity_y - 0x11800000 / denominator;
                rigid_advance(rigid);
                product = rigid->angular_velocity.v[0] * 3968u;
                rigid->angular_velocity.v[0] = product >> 12;
                angular_x = rigid->angular_velocity.v[1];
                angular_z = rigid->angular_velocity.v[2];
                product = angular_x * 3968;
                rigid->angular_velocity.v[1] = product >> 12;
                product = angular_z * 3968;
                rigid->angular_velocity.v[2] = product >> 12;
                velocity_x = rigid->velocity.v[0];
                velocity_y = rigid->velocity.v[1];
                rigid->velocity.v[0] = velocity_x - (sint32)velocity_x / 64;
                velocity_z = rigid->velocity.v[2];
                rigid->velocity.v[1] = velocity_y - (sint32)velocity_y / 64;
                rigid->velocity.v[2] = velocity_z - (sint32)velocity_z / 64;
            }
            return 0;
        case 3:
        {
            OBJECT *other = contact->object;
            if (other->kind == 2)
            {
                VEHICLE *vehicle = (VEHICLE *)other;
                uint32 numerator = vehicle->rigid.mass << 8;
                uint32 denominator = rigid->mass;
                uint32 ratio = denominator != 0 ? numerator / denominator : 0xFFFFFFFF;
                VECTOR3 velocity;
                VECTOR3 impulse;
                VECTOR3_SHORT n;
                sint32 impact;
                uint32 i;
                col_resolve_contact(object, contact);
                resolved = &contact->result;
                for (i = 0; i < 3; ++i)
                {
                    sint32 scaled = vehicle->rigid.velocity.v[i] * ratio;
                    velocity.v[i] = (uint32)rigid->velocity.v[i] - scaled / 256;
                }
                impact = vector_dot_n(velocity.v, &resolved->world_n) >> 13;
                if (impact < 0)
                {
                    sint32 scale;
                    n.v[0] = resolved->world_n.vx;
                    n.v[1] = resolved->world_n.vy;
                    n.v[2] = resolved->world_n.vz;
                    matrix_inverse_rotate_short(&object->transform.sdk, n.v);
                    scale = -(resolved->depth * 2u + impact);
                    for (i = 0; i < 3; ++i)
                        impulse.v[i] = ((sint64)n.v[i] * scale) >> 12;
                    col_apply_impulse(rigid, impulse.v, resolved->point.v);
                }
                return 0;
            }
            col_resolve_contact(object, contact);
            resolved = &contact->result;
            col_apply_contact_impulse(rigid, resolved);
            other = contact->object;
            if (other->kind != 7)
                return 0;
            val = other->health;
        }
            /* fall through to the original shared damage entry */
        case 8:
            if ((object->flags & 0x10000) == 0 && object_apply_damage(object, val) != 0)
            {
                uint32 i;
                VECTOR3 velocity;
                object->flags = object->flags | 0x10000;
                for (i = 0; i < 4; ++i)
                {
                    uint32 random = random_next();
                    uint32 mask;
                    velocity.v[0] = ((sint32)(random * 3051) >> 15) - 1525;
                    velocity.v[1] = -4577;
                    random = random_next();
                    velocity.v[2] = ((sint32)(random * 3051) >> 15) - 1525;
                    mask = secret_proto_pickup_masks[i];
                    pickup_spawn_falling(mask, object->pos.v, velocity.v);
                }
            }
            return 0;
        case 6:
            return 0;
        case 1:
            object->flags = object->flags | 0x88;
            object_attach_vehicle_effect(object);
            rigid->inverse_inertia.x = 64;
            rigid->inverse_inertia.y = 64;
            rigid->inverse_inertia.z = 64;
            rigid->mass = 4096;
            return 0;
        case 255:
            return 0;
        default:
            abort();
    }
}

const OBJECT_FACTORY scrtbase_proto_saucer_factory = {&secret_proto_saucer_type, NULL};
const OBJECT_HANDLER scrtbase_proto_saucer_handler = {secret_proto_saucer_callback};

typedef struct SECRET_AURORA
{
    RIGID_OBJECT rigid;
    sint32 speed;
} SECRET_AURORA;

static const OBJECT_TYPE secret_aurora_type = {sizeof(SECRET_AURORA), NULL};

static sint32 secret_aurora_turn_velocity(OBJECT *object)
{
    SECRET_AURORA *aurora = (SECRET_AURORA *)object;
    sint32 x = object->transform.m[0][2] * 3051 / 4096;
    sint32 z = object->transform.m[2][2] * 3051 / 4096;
    sint32 yaw;
    aurora->rigid.velocity.v[0] = x;
    yaw = object->rotation.y;
    aurora->rigid.velocity.v[2] = z;
    return yaw;
}

static uint32 secret_aurora_route(OBJECT *object)
{
    SECRET_AURORA *aurora = (SECRET_AURORA *)object;
    static const uint8 states[10] = {1, 2, 3, 4, 5, 6, 7, 255, 9, 10};
    sint8 selector = object->state - 1;
    uint32 target;
    if ((uint32)selector >= 10)
        return 0;
    target = states[(uint32)selector];
    switch (target)
    {
        case 1:
        {
            sint32 ground = terrain_height_at(object->pos.x, object->pos.z);
            uint32 speed_bits = aurora->speed;
            sint32 speed;
            sint32 x;
            sint32 z;
            sint16 dir;
            uint32 cur_speed;
            sint32 pos_x;
            object->pos.y = ground;
            speed = speed_bits + 101;
            if (speed >= 3051)
                speed = 3051;
            x = object->transform.m[0][2] * (uint32)speed;
            aurora->speed = speed;
            dir = object->transform.m[2][2];
            cur_speed = aurora->speed;
            z = dir * cur_speed;
            aurora->rigid.velocity.v[0] = x / 4096;
            pos_x = object->pos.x;
            aurora->rigid.velocity.v[2] = z / 4096;
            if (pos_x <= 0x480FFFF)
                object->state = 2;
        }
            return 0;
        case 2:
            object->rotation.y = (uint16)object->rotation.y - 8;
            object_update_matrix(object);
            if (secret_aurora_turn_velocity(object) < 2049)
                object->state = 3;
            return 0;
        case 3:
            if (object->pos.z <= 0x4F5CB28)
                object->state = 4;
            return 0;
        case 4:
            object->rotation.y = (uint16)object->rotation.y + 8;
            object_update_matrix(object);
            if (secret_aurora_turn_velocity(object) >= 3072)
                object->state = 5;
            return 0;
        case 5:
            if (object->pos.x <= 0x435FFFF)
                object->state = 6;
            return 0;
        case 6:
        {
            uint32 speed = aurora->speed;
            sint16 dir = object->transform.m[0][2];
            sint32 product;
            sint32 cur;
            speed -= 101;
            product = dir * speed;
            aurora->speed = speed;
            cur = aurora->speed;
            aurora->rigid.velocity.v[0] = product / 4096;
            if (cur < 0)
                object->state = 7;
        }
            return 0;
        case 7:
            object->rotation.y = (uint16)object->rotation.y - 8;
            object_update_matrix(object);
            if (object->rotation.y < 1025)
            {
                object_schedule(object, 180);
                object->state = 8;
            }
            return 0;
        case 9:
        {
            uint32 velocity = aurora->rigid.velocity.v[0];
            if ((sint32)velocity < 22888)
                aurora->rigid.velocity.v[0] = velocity + 64;
            if (object->pos.x > 0x46A0000)
                object->state = 10;
        }
            return 0;
        case 10:
        {
            uint32 roll = (uint16)object->rotation.z;
            uint32 yaw = (uint16)object->rotation.y;
            sint16 pitch = object->rotation.x;
            uint32 next_pitch;
            sint32 x;
            sint32 y;
            sint32 z;
            sint16 dir;
            sint16 cur_roll;
            object->rotation.z = roll + 1;
            object->rotation.y = yaw + 1;
            next_pitch = (uint16)object->rotation.x + 1;
            if (pitch < 227)
                object->rotation.x = next_pitch;
            object_update_matrix(object);
            x = object->transform.m[0][2] * 22888 / 4096;
            dir = object->transform.m[1][2];
            aurora->rigid.velocity.v[0] = x;
            y = dir * 22888 / 4096;
            dir = object->transform.m[2][2];
            aurora->rigid.velocity.v[1] = y;
            z = dir * 22888 / 4096;
            cur_roll = object->rotation.z;
            aurora->rigid.velocity.v[2] = z;
            if (cur_roll >= 342)
            {
                audio_start_effect(object->voice, audio_playback.main_bank, 55);
                object_remove_registered(object);
                secret_base_state.rocket_active = 0;
                object_tree_broadcast_event(9, &(OBJECT_EVENT){OBJECT_EVENT_SCALAR, {.scalar = 1000}});
                return 1;
            }
        }
            return 0;
        case 255:
            return 0;
        default:
            abort();
    }
}

static uint32 secret_aurora_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    SECRET_AURORA *aurora = (SECRET_AURORA *)object;
    uint32 val = event != NULL ? event->val.scalar : 0;
    uint32 target;
    static const uint8 dispatch[10] = {0, 1, 2, 3, 4, 255, 6, 255, 255, 9};
    FUNCTION_MARKER(0x00001C58, "SCRTBASE.DLL");
    if (mode >= 10)
        return 0;
    target = dispatch[mode];
    switch (target)
    {
        case 0:
        {
            uint32 x = object->pos.x;
            uint32 vx = aurora->rigid.velocity.v[0];
            uint32 y;
            uint32 vy;
            uint32 z;
            uint32 vz;
            object->pos.x = x + vx;
            y = object->pos.y;
            vy = aurora->rigid.velocity.v[1];
            z = object->pos.z;
            object->pos.y = y + vy;
            vz = aurora->rigid.velocity.v[2];
            object->pos.z = z + vz;
            x = object->pos.x;
            y = object->pos.y;
            z = object->pos.z;
            object->transform.t[0] = x;
            object->transform.t[1] = y;
            object->transform.t[2] = z;
            if (secret_aurora_route(object) != 0)
                return 0;
            if (val != 0)
            {
                uint32 volume = audio_pos_volume(object->pos.v);
                audio_set_voice_volume(object->voice, volume, volume);
            }
        }
            return 0;
        case 2:
            if ((sint8)object->state == 8)
            {
                uint32 voice = audio_find_voice();
                const OBJECT_TEMPLATE *desc;
                OBJECT *model;
                audio_start_effect(voice, audio_playback.main_bank, 55);
                effect_flash_at(object->pos.v, 0x08FF0000);
                object_free_active_tree(object_detach(object->child));
                desc = object_find_template(object, 0x8000);
                model = object_create_hierarchy(object->resource, 104, &object_base_type, 8);
                object_attach_template(object, desc, model);
                object->state = 9;
            }
            return 0;
        case 3:
        {
            OBJECT *other = event->contact->object;
            VEHICLE *vehicle = (VEHICLE *)other;
            COLLISION_CONTACT contact = {0};
            VECTOR3_SHORT rotated;
            VECTOR3 relative;
            VECTOR3 impulse;
            VECTOR3 world;
            sint32 impact;
            sint32 combined;
            sint64 scale;
            uint32 i;
            uint32 voice;
            if (other->kind != 2)
                return 0;
            if (event->contact->object0 != object)
            {
                vehicle_start_damage_smoke(vehicle);
                return 0;
            }
            col_reverse_contact(object, event->contact, &contact);
            rotated.v[0] = contact.result.world_n.vx;
            rotated.v[1] = contact.result.world_n.vy;
            rotated.v[2] = contact.result.world_n.vz;
            matrix_inverse_rotate_short(&object->transform.sdk, rotated.v);
            if (rotated.v[2] < 2049)
                return 0;
            for (i = 0; i < 3; ++i)
            {
                uint32 velocity = aurora->rigid.velocity.v[i];
                relative.v[i] = vehicle->rigid.velocity.v[i] - (velocity << 7);
            }
            impact = vector_dot_n(relative.v, &contact.result.world_n) >> 11;
            if (impact >= 0)
                return 0;
            combined = impact + (uint32)contact.result.depth;
            scale = -(sint64)combined;
            impulse.v[0] = (contact.result.local_n.vx * scale) >> 12;
            impulse.v[1] = (contact.result.local_n.vy * scale) >> 12;
            impulse.v[2] = (contact.result.local_n.vz * scale) >> 12;
            col_apply_impulse(&vehicle->rigid, impulse.v, contact.result.point.v);
            vehicle_apply_damage_if_vulnerable(vehicle, (impact + 0x1FFF) >> 13, contact.result.point.v, 1);
            matrix_transform_long(&other->transform.sdk, contact.result.point.v, world.v);
            voice = audio_find_voice();
            audio_start_voice_at_point(voice, audio_playback.main_bank, 5, world.v);
            effect_spawn_sparks(world.v);
        }
            return 0;
        case 9:
        {
            OBJECT_NODE *node;
            OBJECT_NODE *prev;
            OBJECT_NODE *next;
            OBJECT_NODE *tail;
            uint32 voice;
            RESOURCE *asset;
            LEVEL_AREA *identity;
            const OBJECT_TEMPLATE *desc;
            OBJECT *model;
            uint32 flags;
            if (val != (uint32)object->id && (val != 1000 || (object->flags & 0x10000) == 0))
                return 0;
            if (secret_base_state.rocket_active != 0)
            {
                object->flags = object->flags | 0x10000;
                return 0;
            }
            node = object_find_static_node(object);
            prev = node->prev;
            next = node->next;
            next->prev = prev;
            prev->next = next;
            tail = object_active.tail.prev;
            object_active.tail.prev = node;
            tail->next = node;
            node->prev = tail;
            node->next = &object_active.tail;
            voice = audio_find_voice();
            asset = object->resource;
            object->voice = voice;
            audio_start_voice((sint8)voice, asset->sound_bank, 4, 0, voice << 24);
            identity = level_area_find(object->id);
            navigation_fill_area(&identity->rect, 0x8F80);
            flags = object->flags;
            object->state = 1;
            object->flags = flags | 0x100;
            desc = object_find_template(object, 0x8000);
            model = object_create_hierarchy(object->resource, 102, &object_base_type, 8);
            object_attach_template(object, desc, model);
            object->flags = object->flags | 0x800;
            object_enable_updates(object);
            object_enable_animation(object);
            secret_base_state.rocket_active = 1;
        }
            return 0;
        case 6:
            return 0;
        case 1:
        {
            uint32 flags;
            RESOURCE *asset;
            MODEL *model;
            aurora->rigid.inverse_inertia.x = 64;
            aurora->rigid.inverse_inertia.y = 64;
            aurora->rigid.inverse_inertia.z = 64;
            flags = object->flags;
            asset = object->resource;
            object->flags = flags | 8;
            model = model_create_from_table(asset, 65);
            object_create_unit_ground_model(object, model);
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

const OBJECT_FACTORY scrtbase_aurora_1_factory = {&secret_aurora_type, NULL};
const OBJECT_HANDLER scrtbase_aurora_1_handler = {secret_aurora_callback};
