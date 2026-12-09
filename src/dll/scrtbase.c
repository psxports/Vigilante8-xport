#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "scrtbase.h"
#include "projectile.h"

SECRET_BASE_STATE secret_base_state;

static sint32 secret_notify_gate(OBJECT_NODE *node, void *context)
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

static sint32 secret_controller_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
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
        uint32 tick = object->counter;
        sint8 phase;
        object->counter = tick + 1;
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
                if (other->kind == 2 && other->counter != 0 && other->pos.z <= 0x04B31FFF)
                {
                    OBJECT_EVENT target_event = {OBJECT_EVENT_OBJECT, {.object = other}};
                    object_list_send_event(&object_active, 9, &target_event, 0);
                }
                node = next;
                next = next->next;
            }
            if (object->state == -4)
            {
                uint32 random = random_next();
                OBJECT_EVENT gate_event = {OBJECT_EVENT_SCALAR, {0}};
                object->state = ((random * 30) >> 15) + 30;
                object_tree_visit(object_tree, secret_notify_gate, &gate_event);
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
            const RESOURCE *res = object->res;
            const SOUND_BANK *bank;
            object->voice = allocated;
            bank = res->sound_bank;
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

static sint32 secret_radar_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x000004A8, "SCRTBASE.DLL");
    switch (mode)
    {
        case 0:
        {
            OBJECT *child = object->child;
            child->rot.y += 17;
            if (val != 0)
            {
                object_update_matrix(object->child);
                if ((object->flags & 0x80) != 0)
                    secret_update_loop_sound(object, 1);
            }
            return 0;
        }
        case 9:
            if (val == 0)
            {
                uint32 carrier = object_disable_updates(object);
                audio_stop_voice(object->voice, carrier);
                object->voice = 0;
            }
            else if (val == 1)
            {
                XASSERT((object->flags & 0x80) == 0);
                if (object->child != 0)
                {
                    MODEL *model;
                    object_enable_updates(object);
                    model = object->child->model;
                    model->flags = model->flags & 0xFFFB | 1;
                }
            }
            return 0;
        case 3:
        {
            OBJECT *other = event->contact->object;
            if (other->kind != 7)
                return 0;
            val = other->counter;
        }
        case 8:
            if (object_apply_damage(object, val) != 0)
                object_disable_updates(object);
            return 0;
        case 4:
            audio_stop_voice(object->voice, 0);
            return 0;
        default:
            return 0;
    }
}

static uint32 secret_fill_navigation(const OBJECT *object, uint32 flags)
{
    PSX_RECT rect;
    const COLLISION_BOUNDS *bounds;
    sint32 left;
    sint32 top;
    FUNCTION_MARKER(0x00000624, "SCRTBASE.DLL");
    bounds = &((const COLLISION_BOX *)object->shape.recs)->bounds;
    left = (object->pos.x + bounds->lower.x) / 65536;
    rect.x = left;
    top = (object->pos.z + bounds->lower.z) / 65536;
    rect.y = top;
    rect.w = (object->pos.x + bounds->upper.x + 65535) / 65536 - left;
    rect.h = (object->pos.z + bounds->upper.z + 65535) / 65536 - top;
    return navigation_fill_area(&rect, flags);
}

static sint32 secret_fence_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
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
    return -1;
}

static sint32 secret_catwalk_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x000025EC, "SCRTBASE.DLL");
    if (mode == 3)
    {
        OBJECT *other = event->contact->object;
        if (other->kind != 7)
            return 0;
        val = other->counter;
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
static sint32 secret_turret_bolt_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event);
static const OBJECT_HANDLER secret_turret_bolt_handler = {secret_turret_bolt_callback};

static sint32 secret_turret_bolt_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *bolt = (PROJECTILE *)object;
    FUNCTION_MARKER(0x0000076C, "SCRTBASE.DLL");
    if (mode == 0)
    {
        uint16 timer = bolt->timer[1] - 1;
        bolt->timer[1] = timer;
        if (timer == 0 && bolt->timer[0] != 0)
        {
            OBJECT *child = object_create_hierarchy(object->res, 481, &projectile_type, 8);
            PROJECTILE *created = (PROJECTILE *)child;
            const OBJECT_TEMPLATE *desc = object_find_template(object, 0x8000);
            sint32 b;
            sint32 c;
            child->kind = 7;
            child->flags = 132;
            child->id = object->id;
            child->handler = &secret_turret_bolt_handler;
            child->counter = object->counter;
            object_activate(child);
            created->timer[0] = bolt->timer[0] - 1;
            created->timer[1] = 4;
            b = bolt->vel.y;
            c = bolt->vel.z;
            created->vel.x = bolt->vel.x;
            created->vel.y = b;
            created->vel.z = c;
            memmove(&child->matrix, &object->matrix, sizeof(MATRIX));
            matrix_transform_long(&object->matrix, desc->pos.v, child->matrix.t);
        }
    }
    else if (mode == 3)
    {
        uint32 voice;
        const SOUND_BANK *table;
        OBJECT *other;
        effect_spawn_sparks(object->pos.v);
        object->flags |= 0x20;
        voice = audio_find_voice();
        table = audio_playback.main_bank;
        audio_play_at_point(voice, table, 65, object->matrix.t);
        effect_flash_at(object->matrix.t, 0x08C0C000);
        other = event->contact->object;
        if (other->kind == 2)
        {
            sint32 identity = other->id;
            if (identity < 0)
                input_rumble_set_frames(~identity, 20);
        }
    }
    else if (mode == 5)
    {
        object_remove_registered(object);
        return -1;
    }
    return 0;
}

static sint32 secret_turret_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    SECRET_TURRET *turret = (SECRET_TURRET *)object;
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x00000970, "SCRTBASE.DLL");
    switch (mode)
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
            sint32 yaw;
            sint32 pitch;
            sint32 tilt;
            matrix_inverse_transform_long(matrix, other->pos.v, local.v);
            yaw = (sint32)((uint32)ratan2(local.x, local.z) << 20) >> 20;
            pitch = (sint32)(-(uint32)ratan2(local.y, local.z) << 20) >> 20;
            child->rot.y += yaw / 4;
            tilt = child->rot.x + pitch / 4;
            if (tilt < -341)
                tilt = -341;
            else if (tilt > 341)
                tilt = 341;
            child->rot.x = tilt;
            object_update_matrix(child);
            if (local.z > 1024000 || other->counter == 0)
            {
                object_ref_clear(&turret->target);
                object_disable_updates(object);
            }
            return 0;
        }
        case 2:
            if (turret->target.object != NULL)
            {
                OBJECT *flash = object_create_hierarchy(object->res, 483, &object_base_type, 8);
                OBJECT *weapon = object->child;
                PROJECTILE *projectile = projectile_create(object, weapon, 481, flash);
                OBJECT *created = &projectile->owned.object;
                uint32 voice;
                const RESOURCE *res;
                const SOUND_BANK *bank;
                created->flags = 132;
                created->counter = 50;
                created->handler = &secret_turret_bolt_handler;
                projectile->timer[1] = 4;
                projectile->timer[0] = 8;
                object_register(created);
                flash->flags = 16;
                flash->handler = &object_anim_release_handler;
                object_enable_anim(flash);
                voice = audio_find_voice();
                res = object->res;
                bank = res->sound_bank;
                audio_play_at_point(voice, bank, 0, created->matrix.t);
            }
            else
            {
                OBJECT_NODE *node = object_active.head.next;
                OBJECT_NODE *next = node->next;
                while (next != 0)
                {
                    OBJECT *other = node->object;
                    if (other->kind == 2 && other->counter != 0 && (sint32)vector_distance((const VECTOR3 *)object->pos.v, (const VECTOR3 *)other->pos.v) <= 819199)
                    {
                        uint32 voice;
                        const RESOURCE *res;
                        const SOUND_BANK *bank;
                        object_ref_set(&turret->target, object, other);
                        object_enable_updates(object);
                        voice = audio_find_voice();
                        res = object->res;
                        bank = res->sound_bank;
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
            val = other->counter;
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
        default:
            return 0;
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
    VECTOR3 vel;
    uint16 spin;
} SECRET_ROCKET_SMOKE;

typedef struct SECRET_HOMING_ROCKET
{
    OBJECT object;
    OBJECT_REF target;
    VECTOR3 vel;
    uint16 timer;
} SECRET_HOMING_ROCKET;

static const OBJECT_TYPE secret_ground_wave_type = {sizeof(SECRET_GROUND_WAVE), NULL};
static const OBJECT_TYPE secret_rocket_smoke_type = {sizeof(SECRET_ROCKET_SMOKE), NULL};
static const OBJECT_TYPE secret_homing_rocket_type = {sizeof(SECRET_HOMING_ROCKET), NULL};
static sint32 secret_ground_wave_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event);
static sint32 secret_rocket_smoke_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event);
static sint32 secret_homing_rocket_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event);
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
    point[0] = output.x;
    point[1] = output.y;
    point[2] = output.z;
}

static sint32 secret_ground_wave_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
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
                uint32 phase = (radius - wave) << 7;
                uint32 shape = 0;
                sint32 prev;
                sint32 delta;
                if ((sint32)((sint32)phase < 0 ? (0 - phase) : phase) < 4096)
                {
                    uint32 trig_phase = phase & 0xFFF;
                    shape = ((sint16)rsin(trig_phase)) * (distance * distance) / 1048576 | (0u - ((sint16)rcos(trig_phase)) / 512) << 11;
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
            return -1;
        }
    }
    return 0;
}

static sint32 secret_rocket_smoke_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    SECRET_ROCKET_SMOKE *smoke = (SECRET_ROCKET_SMOKE *)object;
    FUNCTION_MARKER(0x0000100C, "SCRTBASE.DLL");
    if (mode == 0)
    {
        object->pos.x += smoke->vel.x;
        object->pos.y += smoke->vel.y;
        object->pos.z += smoke->vel.z;
        smoke->vel.x = (smoke->vel.x * 3968) >> 12;
        smoke->vel.y = (smoke->vel.y * 3968) >> 12;
        smoke->vel.z = (smoke->vel.z * 3968) >> 12;
        object->rot.z += smoke->spin;
        object_update_matrix(object);
    }
    else if (mode == 5)
    {
        object_remove_registered(object);
        return -1;
    }
    return 0;
}

static sint32 secret_homing_rocket_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    sint32 impact_y;
    SECRET_HOMING_ROCKET *rocket = (SECRET_HOMING_ROCKET *)object;
    uint32 val = event != NULL ? event->val.scalar : 0;
    VECTOR3 local;
    VECTOR3 impact;
    FUNCTION_MARKER(0x000010F4, "SCRTBASE.DLL");
    switch (mode)
    {
        case 0:
        {
            uint32 timer;
            object->pos.x += rocket->vel.x;
            object->pos.y += rocket->vel.y;
            object->pos.z += rocket->vel.z;
            object->matrix.t[0] = object->pos.x;
            object->matrix.t[1] = object->pos.y;
            object->matrix.t[2] = object->pos.z;
            if (val != 0)
            {
                uint32 volume = audio_pos_volume(object->pos.v);
                audio_set_voice_volume(object->voice, volume, volume);
            }
            timer = rocket->timer + 1;
            rocket->timer = timer;
            if ((timer & 3) == 0)
            {
                OBJECT *particle = object_create_hierarchy(res_library[14], 19, &secret_rocket_smoke_type, 8);
                SECRET_ROCKET_SMOKE *smoke = (SECRET_ROCKET_SMOKE *)particle;
                particle->kind = 4;
                particle->flags = 0x4B4;
                particle->pos = object->pos;
                particle->handler = &secret_rocket_smoke_handler;
                particle->rot.z = rocket->timer * 96;
                smoke->vel.x = -object->matrix.m[0][2];
                smoke->vel.y = -object->matrix.m[1][2];
                smoke->vel.z = -object->matrix.m[2][2];
                object_activate(particle);
            }
            if ((sint16)rocket->timer < 240)
            {
                rocket->vel.x += object->matrix.m[0][2] * 28 / 4096;
                rocket->vel.y += object->matrix.m[1][2] * 28 / 4096;
                rocket->vel.z += object->matrix.m[2][2] * 28 / 4096;
                return 0;
            }
            {
                const COLLISION_BOUNDS *bounds = &((const COLLISION_BOX *)object->shape.recs)->bounds;
                OBJECT *other = rocket->target.object;
                sint32 pitch;
                sint32 yaw;
                sint32 correction;
                sint32 counter;
                sint32 height;
                if (other == 0)
                {
                    local.x = 0;
                    local.y = 4096;
                    local.z = 0;
                }
                else
                {
                    if (other->counter == 0)
                    {
                        object_ref_clear(&rocket->target);
                    }
                    if (object->state != 0)
                    {
                        matrix_inverse_transform_long(&object->matrix, other->pos.v, local.v);
                    }
                    else
                    {
                        local.x = other->pos.x - object->pos.x;
                        local.y = 0;
                        local.z = other->pos.z - object->pos.z;
                        matrix_inverse_rotate_long(&object->matrix, local.v, local.v);
                    }
                }
                pitch = secret_limit(ratan2(-local.y, local.z), 64);
                yaw = secret_limit(ratan2(local.x, local.z), 64);
                matrix_rotate_axes(&object->matrix, pitch, yaw, 0);
                if ((game_clock.sim_tick - object->phase & 31) == 0)
                    MatrixNormal(&object->matrix, &object->matrix);
                correction = secret_limit((object->matrix.m[0][2] * 15258 / 4096 - rocket->vel.x) / 16, 256);
                rocket->vel.x += correction;
                correction = secret_limit((object->matrix.m[1][2] * 15258 / 4096 - rocket->vel.y) / 16, 256);
                rocket->vel.y += correction;
                correction = secret_limit((object->matrix.m[2][2] * 15258 / 4096 - rocket->vel.z) / 16, 256);
                counter = (sint16)rocket->timer;
                rocket->vel.z += correction;
                if (counter >= 601)
                {
                    object->state = 1;
                }
                else if (counter >= 61)
                {
                    sint32 az = local.z < 0 ? -local.z : local.z;
                    sint32 ax = local.x < 0 ? -local.x : local.x;
                    if (az < ax)
                        az = ax;
                    if (az <= 1023999)
                        object->state = 1;
                }
                local.x = (bounds->lower.x + bounds->upper.x) / 2;
                local.y = (bounds->lower.y + bounds->upper.y) / 2;
                local.z = bounds->upper.z;
                secret_transform_point(&object->matrix, local.v);
                height = terrain_height_at(local.x, local.z);
                if (local.y < height)
                    return 0;
            }
        }
        case 3:
        {
            const COLLISION_BOUNDS *bounds = &((const COLLISION_BOX *)object->shape.recs)->bounds;
            OBJECT *effect;
            sint32 flags;
            uint32 voice;
            const SOUND_BANK *bank;
            OBJECT *wave;
            impact.x = (bounds->lower.x + bounds->upper.x) / 2;
            impact.y = (bounds->lower.y + bounds->upper.y) / 2;
            impact.z = bounds->upper.z;
            secret_transform_point(&object->matrix, impact.v);
            impact.y = terrain_height_at(impact.x, impact.z);
            effect = effect_ground_at(impact.v, 41, 300);
            effect->flags |= 0x10;
            effect_spawn_at(impact.v, 0);
            voice = audio_find_voice();
            bank = audio_playback.main_bank;
            audio_play_at_point(voice, bank, 56, impact.v);
            object->flags |= 0x22;
            object_schedule(object, 15);
            object_disable_updates(object);
            wave = object_allocate(&secret_ground_wave_type);
            wave->handler = &secret_ground_wave_handler;
            impact_y = impact.y;
            flags = impact.z;
            wave->pos.x = impact.x;
            wave->pos.y = impact_y;
            wave->pos.z = flags;
            wave->flags = 0xA0;
            object_activate(wave);
            return -1;
        }
        case 2:
        {
            uint32 voice = audio_find_voice();
            const SOUND_BANK *bank = audio_playback.main_bank;
            audio_play_at_point(voice, bank, 57, object->matrix.t);
            object_remove_registered(object);
            return -1;
        }
        case 1:
        {
            uint32 voice = audio_find_voice();
            const RESOURCE *res = object->res;
            const SOUND_BANK *bank;
            object->voice = voice;
            bank = res->sound_bank;
            audio_start_voice((sint8)voice, bank, 3, 0, voice << 24);
            return 0;
        }
        case 4:
            audio_stop_voice(object->voice, 0);
            return 0;
        default:
            return 0;
    }
}

static OBJECT *secret_rocket_create(OBJECT *object, VEHICLE *target)
{
    OBJECT *child;
    SECRET_HOMING_ROCKET *rocket;
    const OBJECT_TEMPLATE *desc;
    OBJECT *owner;
    FUNCTION_MARKER(0x0000183C, "SCRTBASE.DLL");
    child = object_create_hierarchy(object->res, 439, &secret_homing_rocket_type, 8);
    rocket = (SECRET_HOMING_ROCKET *)child;
    desc = object_find_template(object, 0x8000);
    object_compose_template_matrix(&child->matrix, object, desc, NULL);
    child->pos.x = child->matrix.t[0];
    child->pos.y = child->matrix.t[1];
    child->pos.z = child->matrix.t[2];
    child->flags = 132;
    child->kind = 7;
    child->counter = 0;
    child->handler = &secret_homing_rocket_handler;
    child->id = object->id;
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

static uint16 secret_anim_time(const OBJECT *object)
{
    RESOURCE_DATA anim = object->anim;
    XASSERT(anim.data != NULL && anim.bytes >= 2);

    return anim.data[0] | anim.data[1] << 8;
}

static sint32 secret_missile_silo_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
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
        object_reset_anim(object);
        object_animate(object, 0);
    }
    else if (mode == 2)
    {
        OBJECT *child = silo->door;
        child->flags &= 0xFFFFFFDF;
        object->state = 0;
        object_reset_anim(object);
        object_animate(object, 0);
    }
    else if (mode == 3)
    {
        OBJECT *component = event->contact->object0;
        if (component->kind == 3)
        {
            if (event->contact->object->kind == 2)
            {
                component->flags |= 0x20;
                if (object->state == 1)
                {
                    uint32 time;
                    uint16 anim_time;
                    uint32 voice;
                    const SOUND_BANK *table;
                    secret_rocket_create(object, (VEHICLE *)event->contact->object);
                    time = object->anim_tick;
                    anim_time = secret_anim_time(object);
                    object->state = 2;
                    time += anim_time;
                    object_animate(object, time);
                    voice = audio_find_voice();
                    table = audio_playback.main_bank;
                    audio_start_voice_at_point(voice, table, 20, event->contact->object->matrix.t);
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

static sint32 secret_headquarters_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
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
        child->flags &= 0xFFFFFFDF;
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
                OBJECT *sel = object_find_static_id(vehicle->rigid.vel.x < 0 ? 117 : 116);
                uint32 time = secret_anim_time(sel);
                uint32 voice;
                const SOUND_BANK *table;
                object_animate(sel, time);
                sel->state = 1;
                object_schedule(sel, 600);
                object_schedule(object, 600);
                component->flags |= 0x20;
                voice = audio_find_voice();
                table = audio_playback.main_bank;
                audio_start_voice_at_point(voice, table, 20, other->matrix.t);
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

static sint32 secret_proto_saucer_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    RIGID_OBJECT *rigid = (RIGID_OBJECT *)object;
    uint32 val = event != NULL ? event->val.scalar : 0;
    COLLISION_CONTACT *contact = event != NULL ? event->contact : NULL;
    COLLISION_RESULT *resolved;
    FUNCTION_MARKER(0x0000266C, "SCRTBASE.DLL");
    switch (mode)
    {
        case 0:
            if ((object->flags & 0x10000) != 0)
            {
                object_step_corner_physics(rigid, &((const COLLISION_BOX *)object->shape.recs)->bounds);
            }
            else
            {
                sint32 height = object_ground_height(object, object->matrix.t, NULL, NULL);
                sint32 error = (height - object->matrix.t[1]) / 256;
                sint32 angular_x = rigid->angular_vel.x;
                sint32 angular_z;
                sint32 absolute = error;
                sint32 product;
                if (object->matrix.m[1][2] > 0)
                    angular_x += 512;
                else
                    angular_x -= 512;
                rigid->angular_vel.x = angular_x;
                angular_z = rigid->angular_vel.z;
                if (object->matrix.m[1][0] < 0)
                    angular_z += 512;
                else
                    angular_z -= 512;
                if (error < 0)
                    absolute = -absolute;
                product = error * absolute;
                rigid->angular_vel.z = angular_z;
                rigid->vel.y = rigid->vel.y + 7168 - 0x11800000 / (product > 2048 ? product : 2048);
                rigid_advance(rigid);
                rigid->angular_vel.x = (rigid->angular_vel.x * 3968) >> 12;
                rigid->angular_vel.y = (rigid->angular_vel.y * 3968) >> 12;
                rigid->angular_vel.z = (rigid->angular_vel.z * 3968) >> 12;
                rigid->vel.x -= rigid->vel.x / 64;
                rigid->vel.y -= rigid->vel.y / 64;
                rigid->vel.z -= rigid->vel.z / 64;
            }
            return 0;
        case 3:
        {
            OBJECT *other = contact->object;
            if (other->kind == 2)
            {
                VEHICLE *vehicle = (VEHICLE *)other;
                uint32 ratio = (uint32)rigid->mass != 0 ? (uint32)(vehicle->rigid.mass << 8) / (uint32)rigid->mass : 0xFFFFFFFF;
                VECTOR3 vel;
                VECTOR3 impulse;
                SVECTOR3 n;
                sint32 impact;
                uint32 i;
                col_resolve_contact(object, contact);
                resolved = &contact->result;
                for (i = 0; i < 3; ++i)
                {
                    sint32 scaled = vehicle->rigid.vel.v[i] * ratio;
                    vel.v[i] = (uint32)rigid->vel.v[i] - scaled / 256;
                }
                impact = vector_dot_n(&vel, &resolved->world_n) >> 13;
                if (impact < 0)
                {
                    sint32 scale;
                    n.x = resolved->world_n.vx;
                    n.y = resolved->world_n.vy;
                    n.z = resolved->world_n.vz;
                    matrix_inverse_rotate_short(&object->matrix, n.v);
                    scale = 0 - (resolved->depth * 2u + impact);
                    impulse.x = ((sint64)n.x * scale) >> 12;
                    impulse.y = ((sint64)n.y * scale) >> 12;
                    impulse.z = ((sint64)n.z * scale) >> 12;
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
            val = other->counter;
        }
            /* fall through to the original shared damage entry */
        case 8:
            if ((object->flags & 0x10000) == 0 && object_apply_damage(object, val) != 0)
            {
                uint32 i;
                VECTOR3 vel;
                object->flags |= 0x10000;
                for (i = 0; i < 4; ++i)
                {
                    vel.x = ((sint32)(random_next() * 3051) >> 15) - 1525;
                    vel.y = -4577;
                    vel.z = ((sint32)(random_next() * 3051) >> 15) - 1525;
                    pickup_spawn_falling(secret_proto_pickup_masks[i], object->pos.v, vel.v);
                }
            }
            return 0;
        case 6:
            return 0;
        case 1:
            object->flags |= 0x88;
            object_attach_vehicle_effect(object);
            rigid->inverse_inertia.x = 64;
            rigid->inverse_inertia.y = 64;
            rigid->inverse_inertia.z = 64;
            rigid->mass = 4096;
            return 0;
        default:
            return 0;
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

static sint32 secret_aurora_turn_vel(OBJECT *object)
{
    SECRET_AURORA *aurora = (SECRET_AURORA *)object;
    aurora->rigid.vel.x = object->matrix.m[0][2] * 3051 / 4096;
    aurora->rigid.vel.z = object->matrix.m[2][2] * 3051 / 4096;
    return object->rot.y;
}

static uint32 secret_aurora_route(OBJECT *object)
{
    SECRET_AURORA *aurora = (SECRET_AURORA *)object;
    sint8 selector = object->state - 1;
    if ((uint32)selector >= 10)
        return 0;
    switch (selector + 1)
    {
        case 1:
        {
            sint32 ground = terrain_height_at(object->pos.x, object->pos.z);
            sint32 speed;
            object->pos.y = ground;
            speed = (uint32)aurora->speed + 101;
            if (speed >= 3051)
                speed = 3051;
            aurora->speed = speed;
            aurora->rigid.vel.x = (sint32)(object->matrix.m[0][2] * (uint32)speed) / 4096;
            aurora->rigid.vel.z = (sint32)(object->matrix.m[2][2] * (uint32)aurora->speed) / 4096;
            if (object->pos.x <= 0x480FFFF)
                object->state = 2;
        }
            return 0;
        case 2:
            object->rot.y -= 8;
            object_update_matrix(object);
            if (secret_aurora_turn_vel(object) < 2049)
                object->state = 3;
            return 0;
        case 3:
            if (object->pos.z <= 0x4F5CB28)
                object->state = 4;
            return 0;
        case 4:
            object->rot.y += 8;
            object_update_matrix(object);
            if (secret_aurora_turn_vel(object) >= 3072)
                object->state = 5;
            return 0;
        case 5:
            if (object->pos.x <= 0x435FFFF)
                object->state = 6;
            return 0;
        case 6:
        {
            sint32 speed = aurora->speed;
            speed = (uint32)speed - 101;
            aurora->speed = speed;
            aurora->rigid.vel.x = (sint32)(object->matrix.m[0][2] * (uint32)speed) / 4096;
            if (aurora->speed < 0)
                object->state = 7;
        }
            return 0;
        case 7:
            object->rot.y -= 8;
            object_update_matrix(object);
            if (object->rot.y < 1025)
            {
                object_schedule(object, 180);
                object->state = 8;
            }
            return 0;
        case 9:
        {
            if (aurora->rigid.vel.x < 22888)
                aurora->rigid.vel.x += 64;
            if (object->pos.x > 0x46A0000)
                object->state = 10;
        }
            return 0;
        case 10:
        {
            uint32 next_pitch;
            object->rot.z += 1;
            object->rot.y += 1;
            next_pitch = (uint16)object->rot.x + 1;
            if (object->rot.x < 227)
                object->rot.x = next_pitch;
            object_update_matrix(object);
            aurora->rigid.vel.x = object->matrix.m[0][2] * 22888 / 4096;
            aurora->rigid.vel.y = object->matrix.m[1][2] * 22888 / 4096;
            aurora->rigid.vel.z = object->matrix.m[2][2] * 22888 / 4096;
            if (object->rot.z >= 342)
            {
                audio_start_effect(object->voice, audio_playback.main_bank, 55);
                object_remove_registered(object);
                secret_base_state.rocket_active = 0;
                object_tree_broadcast_event(9, &(OBJECT_EVENT){OBJECT_EVENT_SCALAR, {.scalar = 1000}});
                return 1;
            }
        }
            return 0;
        default:
            return 0;
    }
}

static sint32 secret_aurora_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    SECRET_AURORA *aurora = (SECRET_AURORA *)object;
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x00001C58, "SCRTBASE.DLL");
    switch (mode)
    {
        case 0:
        {
            object->pos.x += aurora->rigid.vel.x;
            object->pos.y += aurora->rigid.vel.y;
            object->pos.z += aurora->rigid.vel.z;
            object->matrix.t[0] = object->pos.x;
            object->matrix.t[1] = object->pos.y;
            object->matrix.t[2] = object->pos.z;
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
            if (object->state == 8)
            {
                uint32 voice = audio_find_voice();
                const OBJECT_TEMPLATE *desc;
                audio_start_effect(voice, audio_playback.main_bank, 55);
                effect_flash_at(object->pos.v, 0x08FF0000);
                object_free_active_tree(object_detach(object->child));
                desc = object_find_template(object, 0x8000);
                object_attach_template(object, desc, object_create_hierarchy(object->res, 104, &object_base_type, 8));
                object->state = 9;
            }
            return 0;
        case 3:
        {
            OBJECT *other = event->contact->object;
            VEHICLE *vehicle = (VEHICLE *)other;
            COLLISION_CONTACT contact = {0};
            SVECTOR3 rotated;
            VECTOR3 relative;
            VECTOR3 impulse;
            VECTOR3 world;
            sint32 impact;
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
            rotated.x = contact.result.world_n.vx;
            rotated.y = contact.result.world_n.vy;
            rotated.z = contact.result.world_n.vz;
            matrix_inverse_rotate_short(&object->matrix, rotated.v);
            if (rotated.z < 2049)
                return 0;
            for (i = 0; i < 3; ++i)
            {
                sint32 vel = aurora->rigid.vel.v[i];
                relative.v[i] = vehicle->rigid.vel.v[i] - ((uint32)vel << 7);
            }
            impact = vector_dot_n(&relative, &contact.result.world_n) >> 11;
            if (impact >= 0)
                return 0;
            scale = -(sint64)(sint32)(impact + (uint32)contact.result.depth);
            impulse.x = (contact.result.local_n.vx * scale) >> 12;
            impulse.y = (contact.result.local_n.vy * scale) >> 12;
            impulse.z = (contact.result.local_n.vz * scale) >> 12;
            col_apply_impulse(&vehicle->rigid, impulse.v, contact.result.point.v);
            vehicle_apply_damage_if_vulnerable(vehicle, (impact + 0x1FFF) >> 13, contact.result.point.v, 1);
            matrix_transform_long(&other->matrix, contact.result.point.v, world.v);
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
            LEVEL_AREA *identity;
            const OBJECT_TEMPLATE *desc;
            if (val != object->id && (val != 1000 || (object->flags & 0x10000) == 0))
                return 0;
            if (secret_base_state.rocket_active != 0)
            {
                object->flags |= 0x10000;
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
            object->voice = voice;
            audio_start_voice((sint8)voice, object->res->sound_bank, 4, 0, voice << 24);
            identity = level_area_find(object->id);
            navigation_fill_area(&identity->rect, 0x8F80);
            object->state = 1;
            object->flags |= 0x100;
            desc = object_find_template(object, 0x8000);
            object_attach_template(object, desc, object_create_hierarchy(object->res, 102, &object_base_type, 8));
            object->flags |= 0x800;
            object_enable_updates(object);
            object_enable_anim(object);
            secret_base_state.rocket_active = 1;
        }
            return 0;
        case 6:
            return 0;
        case 1:
        {
            aurora->rigid.inverse_inertia.x = 64;
            aurora->rigid.inverse_inertia.y = 64;
            aurora->rigid.inverse_inertia.z = 64;
            object->flags |= 8;
            object_create_unit_ground_model(object, model_create_from_table(object->res, 65));
        }
            return 0;
        case 4:
            audio_stop_voice(object->voice, 0);
            return 0;
        default:
            return 0;
    }
}

const OBJECT_FACTORY scrtbase_aurora_1_factory = {&secret_aurora_type, NULL};
const OBJECT_HANDLER scrtbase_aurora_1_handler = {secret_aurora_callback};
