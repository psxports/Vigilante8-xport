#include <string.h>

#include "game.h"

static uint32 wildwest_controller_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    static const uint8 dispatch[17] = {1, 2, 255, 255, 255, 255, 255, 255, 9, 255, 11, 255, 255, 255, 255, 255, 17};
    uint32 selector = mode - 1;
    FUNCTION_MARKER(0x00000234, "WILDWEST.DLL");
    if (selector >= 17)
        return 0;
    mode = dispatch[selector];
    switch (mode)
    {
        case 11:
        {
            uint32 voice = audio_find_voice();
            const RESOURCE *resource = resource_library[18u];
            audio_start_voice(voice, resource->sound_bank, 5, 0, voice);
            return voice;
        }
        case 9:
            if (object->kind == 8)
            {
                VEHICLE *parent = (VEHICLE *)object_parent(object);
                sint32 identity = parent->rigid.object.id;
                if (identity < 0 && parent->speed >= 3052)
                    input_rumble_set_frames(~(uint32)identity, 4);
            }
            return 0;
        case 17:
            pickup_handle_destroyed_object(object);
            return 0;
        case 1:
        {
            OBJECT *src = object_list_get_id_first(&object_srcs, 256);
            OBJECT *result = pickup_spawn_from_src(0x7F000000, src);
            game_flow.pickups.weapons = result != 0;
        }
            /* fall through to the original shared timer entry */
        case 2:
            vehicle_schedule_ai();
            object_schedule(object, 240);
            return 0;
        case 255:
            return 0;
        default:
            abort();
    }
}

const OBJECT_FACTORY wildwest_wild_west_factory = {&object_base_type, NULL};
const OBJECT_HANDLER wildwest_wild_west_handler = {wildwest_controller_callback};

static uint32 wildwest_shack_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x0000035C, "WILDWEST.DLL");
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
        LEVEL_AREA *identity = level_area_find(object->id);
        if (identity != 0)
            navigation_fill_area(&identity->rect, 0x8F80);
        return 0xFFFFFFFF;
    }
    return 0;
}

static uint32 wildwest_bridge_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 changed;
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x000003EC, "WILDWEST.DLL");
    if (mode == 1)
    {
        object->model->render_flags = 20;
        return 0;
    }
    if (mode == 3)
        changed = object_apply_contact_damage(object, event->contact);
    else if (mode == 8)
        changed = object_apply_damage(object, val);
    else
        return 0;
    if (changed != 0)
    {
        ROAD_CURVE *curve = road_curve_nearest(object->pos.v, 0);
        XASSERT(curve != NULL);
        if (curve == NULL)
            game_fatal("Missing road curve to disable");
        curve->kind = 0xFFFF;
    }
    return 0;
}

static uint32 wildwest_bonfire_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x000004CC, "WILDWEST.DLL");
    if (mode == 1)
    {
        OBJECT *child = object_create_hierarchy(resource_library[14u], 38, &object_base_type, 8);
        uint32 random;
        RESOURCE *asset;
        uint32 frames;
        sint32 product;
        const OBJECT_TEMPLATE *desc;
        child->kind = 3;
        random = random_next();
        asset = resource_library[14u];
        XASSERT(asset->animation.data != NULL && asset->animation.bytes >= sizeof(frames));
        if (asset->animation.data == NULL || asset->animation.bytes < sizeof(frames))
            game_fatal("Missing bonfire animation data");
        memcpy(&frames, asset->animation.data, sizeof(frames));
        product = random * frames;
        child->anim_tick = product >> 15;
        desc = object_find_template(object, 0x8000);
        object_attach_template(object, desc, child);
        object->flags = object->flags | 4;
    }
    else if (mode == 3)
    {
        OBJECT *other = event->contact->object;
        if (other->kind == 2)
            vehicle_start_damage_smoke((VEHICLE *)other);
    }
    return object_default_callback(object, mode, event);
}

static uint32 wildwest_building_sound_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x000005E4, "WILDWEST.DLL");
    if (mode == 2)
    {
        uint32 kind = object->template_idx;
        const RESOURCE *resource = object->resource;
        uint32 sample = kind == 1 ? 2 : 1;
        audio_play_nearby(resource->sound_bank, sample, object->pos.v);
    }
    if (mode == 1 || mode == 2)
    {
        sint32 product = random_next() * 120;
        object_schedule(object, (product >> 15) + 60);
    }
    return object_default_callback(object, mode, event);
}

const OBJECT_FACTORY wildwest_shack_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER wildwest_shack_1_handler = {wildwest_shack_callback};
const OBJECT_FACTORY wildwest_t_bridge_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER wildwest_t_bridge_1_handler = {wildwest_bridge_callback};
const OBJECT_FACTORY wildwest_bonfire_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER wildwest_bonfire_1_handler = {wildwest_bonfire_callback};
const OBJECT_FACTORY wildwest_gallow_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER wildwest_gallow_1_handler = {wildwest_building_sound_callback};

typedef struct WILDWEST_TRAIN
{
    RIGID_OBJECT rigid;
    ROAD_CURVE *curve;
    uint32 speed, forward, phase;
} WILDWEST_TRAIN;

static const OBJECT_TYPE wildwest_train_type = {sizeof(WILDWEST_TRAIN), NULL};
static uint32 wildwest_train_smoke_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event);
static const OBJECT_HANDLER wildwest_train_smoke_handler = {wildwest_train_smoke_callback};

static uint32 wildwest_train_init(OBJECT *object)
{
    WILDWEST_TRAIN *train = (WILDWEST_TRAIN *)object;
    sint32 subcurve[8];
    ROAD_CURVE *curve;
    uint32 parameter;
    uint32 flags;
    FUNCTION_MARKER(0x00000688, "WILDWEST.DLL");
    curve = road_curve_nearest(object->pos.v, -1);
    train->curve = curve;
    train->forward = 1;
    parameter = road_curve_nearest_parameter(curve, object->pos.v, subcurve);
    flags = object->flags;
    train->phase = parameter << 16;
    train->speed = 3814;
    object_ref_clear(&object->target.link);
    object_ref_clear(&object->support);
    train->rigid.angular_velocity.v[0] = 0;
    object->flags = flags | 0x180;
    train->rigid.angular_velocity.v[1] = 0;
    train->rigid.angular_velocity.v[2] = 0;
    train->rigid.inverse_inertia.x = 16;
    train->rigid.inverse_inertia.y = 32;
    train->rigid.inverse_inertia.z = 64;
    return 64;
}

static uint32 wildwest_train_step(OBJECT *object)
{
    WILDWEST_TRAIN *train = (WILDWEST_TRAIN *)object;
    VECTOR dir = {0};
    SVECTOR n;
    ROAD_CURVE *curve;
    uint32 forward;
    uint32 phase;
    uint32 numerator;
    uint32 len;
    uint32 sq;
    FUNCTION_MARKER(0x0000072C, "WILDWEST.DLL");
    curve = train->curve;
    if (curve == 0)
    {
        object_step_corner_physics(&train->rigid, &((const COLLISION_BOX *)object->shape.recs)->bounds);
        return 0;
    }
    if ((object->flags & 0x10000) != 0)
    {
        sint32 speed = train->speed - 14;
        train->speed = speed > 0 ? speed : 0;
    }
    {
        sint32 parameter = (sint32)train->phase / 65536;
        curve = train->curve;
        road_curve_evaluate(curve, parameter, object->transform.t, &dir);
    }
    dir.vy = 0;
    if (train->forward == 0)
    {
        dir.vx = 0u - dir.vx;
        dir.vz = 0u - dir.vz;
    }
    VectorNormalS(&dir, &n);
    object->transform.m[2][2] = n.vz;
    object->transform.m[0][0] = n.vz;
    object->transform.m[0][2] = n.vx;
    object->transform.m[2][0] = 0 - ((uint16)n.vx);
    sq = (uint32)dir.vx * dir.vx + (uint32)dir.vz * dir.vz;
    len = SquareRoot0Unsigned(sq);
    forward = train->forward;
    phase = train->phase;
    numerator = train->speed;
    if (forward == 0)
        numerator = -numerator;
    numerator <<= 16;
    phase += math_divide(numerator, len);
    train->phase = phase;
    if (phase > 0x10000000)
    {
        ROAD_CURVE *next = road_curve_next(train->curve, &train->forward);
        train->curve = next;
        if (next != 0)
        {
            train->phase = train->forward == 0 ? 0x10000000 : 0;
        }
        else
        {
            uint32 dir_x = object->transform.m[0][2];
            uint32 speed = train->speed;
            sint32 product = dir_x * speed;
            uint32 flags = object->flags;
            object->flags = flags & 0xFFFFFEFF;
            train->rigid.velocity.v[0] = product / 32;
            train->rigid.velocity.v[1] = 0;
            dir_x = object->transform.m[2][2];
            speed = train->speed;
            product = dir_x * speed;
            train->rigid.velocity.v[2] = product / 32;
            object_schedule(object, 120);
        }
        return 1;
    }
    return 0;
}

static uint32 wildwest_train_smoke_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x00000950, "WILDWEST.DLL");
    if (mode == 0)
        object->transform.t[1] = object->transform.t[1] - 1525u;
    else if (mode == 5)
    {
        object_remove_registered(object);
        return 0xFFFFFFFF;
    }
    return 0;
}

static uint32 wildwest_train_engine_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    WILDWEST_TRAIN *train = (WILDWEST_TRAIN *)object;
    uint32 val = event != NULL ? event->val.scalar : 0;
    uint32 target;
    static const uint8 dispatch[7] = {0, 1, 2, 3, 4, 255, 6};
    FUNCTION_MARKER(0x000009A8, "WILDWEST.DLL");
    if (mode >= 7)
        return 0;
    target = dispatch[mode];
    switch (target)
    {
        case 0:
            if (wildwest_train_step(object) != 0)
            {
                ROAD_CURVE *curve = train->curve;
                if (curve != 0 && (curve->flags & 0x100) != 0)
                {
                    uint32 voice = audio_find_voice();
                    const RESOURCE *resource = object->resource;
                    audio_start_voice_at_point(voice, resource->sound_bank, 6, object->transform.t);
                }
            }
            if ((sint8)object->state < 0)
            {
                uint32 phase = object->phase;
                uint32 tick = game_clock.sim_tick;
                if (((tick - phase) & 3) == 0)
                {
                    OBJECT *particle = object_create_hierarchy(resource_library[14u], 33, &object_base_type, 8);
                    uint32 flags = particle->flags;
                    uint32 x;
                    uint32 y;
                    uint32 z;
                    tick = game_clock.sim_tick;
                    particle->flags = flags | 0x4B4;
                    x = object->transform.t[0];
                    y = object->transform.t[1];
                    z = object->transform.t[2];
                    particle->pos.x = x;
                    particle->pos.y = y;
                    particle->pos.z = z;
                    particle->rotation.z = tick * 96;
                    particle->handler = &wildwest_train_smoke_handler;
                    object_activate(particle);
                }
            }
            else if (val != 0)
            {
                uint32 volume = audio_loop_volume(object->transform.t);
                audio_set_voice_volume(object->voice, volume, volume);
            }
            return 0;
        case 3:
        {
            OBJECT *other = event->contact->object;
            uint32 kind = other->kind;
            if (kind == 7)
            {
                sint32 product;
                sint16 dir;
                uint32 speed;
                uint32 flags;
                sint32 voice;
                if ((sint8)object->state < 0)
                    return 0;
                if (object_apply_damage(object, other->health) == 0)
                    return 0;
                dir = object->transform.m[0][2];
                speed = train->speed;
                product = dir * speed;
                flags = object->flags;
                train->curve = 0;
                object->state = 0xFF;
                object->flags = flags & 0xFFFFFEFF;
                train->rigid.velocity.v[0] = product / 32;
                train->rigid.velocity.v[1] = 0;
                dir = object->transform.m[2][2];
                speed = train->speed;
                product = dir * speed;
                train->rigid.velocity.v[2] = product / 32;
                object_schedule(object, 300);
                voice = object->voice;
                train->rigid.angular_velocity.v[1] = 30000;
                audio_stop_voice(voice, 30000);
                object->voice = 0;
                object_schedule(object, 300);
                object_list_send_event(&object_active, 9, &(OBJECT_EVENT){OBJECT_EVENT_OBJECT, {.object = object}}, 0);
            }
            else if (kind == 2)
            {
                VEHICLE *vehicle = (VEHICLE *)other;
                COLLISION_CONTACT contact = {0};
                VECTOR3_SHORT rotated;
                VECTOR3 relative;
                VECTOR3 impulse;
                VECTOR3 world;
                sint32 product;
                sint16 dir;
                uint32 speed;
                sint32 impact;
                sint32 combined;
                sint64 scale;
                uint32 voice;
                col_reverse_contact(object, event->contact, &contact);
                rotated.v[0] = contact.result.world_n.vx;
                rotated.v[1] = contact.result.world_n.vy;
                rotated.v[2] = contact.result.world_n.vz;
                matrix_inverse_rotate_short(&object->transform.sdk, rotated.v);
                if (rotated.v[2] < 2049)
                    return 0;
                dir = object->transform.m[0][2];
                speed = train->speed;
                product = dir * speed;
                relative.v[0] = (uint32)vehicle->rigid.velocity.v[0] - product / 32;
                relative.v[1] = vehicle->rigid.velocity.v[1];
                dir = object->transform.m[2][2];
                speed = train->speed;
                product = dir * speed;
                relative.v[2] = (uint32)vehicle->rigid.velocity.v[2] - product / 32;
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
            else
            {
                const OBJECT_HANDLER *callback = other->handler;
                if (callback != NULL)
                {
                    OBJECT_EVENT damage = {OBJECT_EVENT_SCALAR, {1000}};
                    damage.contact = event->contact;
                    object_event(callback, other, 8, &damage);
                }
            }
        }
            return 0;
        case 2:
            if ((sint8)object->state < 0)
            {
                object_advance_damage_stage(object);
                object_remove_registered(object);
            }
            else
            {
                uint32 result;
                object->state = 0xFF;
                result = object_advance_damage_stage(object);
                audio_stop_voice(object->voice, result);
                object->voice = 0;
                object_schedule(object, 300);
            }
            return 0xFFFFFFFF;
        case 6:
            return 0;
        case 1:
        {
            const OBJECT_TEMPLATE *desc;
            OBJECT *effect;
            uint32 voice;
            const RESOURCE *resource;
            wildwest_train_init(object);
            desc = object_find_template(object, 0x8000);
            if (desc == 0)
                return 0;
            effect = spiral_emitter_create(resource_library[14u], 6, effect_origin.v);
            object_attach_template(object, desc, effect);
            object_enable_updates(effect);
            if ((object->flags & 4) == 0)
                object_enable_animation(effect);
            voice = audio_find_voice();
            resource = object->resource;
            object->voice = voice;
            audio_start_voice((sint8)voice, resource->sound_bank, 0, 0, voice << 24);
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

static uint32 wildwest_train_coal_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 val = event != NULL ? event->val.scalar : 0;
    uint32 target;
    static const uint8 dispatch[10] = {0, 1, 2, 3, 255, 255, 6, 255, 8, 9};
    uint32 changed;
    FUNCTION_MARKER(0x00000FA4, "WILDWEST.DLL");
    if (mode >= 10)
        return 0;
    target = dispatch[mode];
    switch (target)
    {
        case 0:
            if (object->model == 0)
            {
                object_remove_registered(object);
                return 0xFFFFFFFF;
            }
            wildwest_train_step(object);
            return 0;
        case 3:
            changed = object_apply_contact_damage(object, event->contact);
            break;
        case 8:
            changed = object_apply_damage(object, val);
            break;
        case 2:
            object_advance_damage_stage(object);
            return 0;
        case 9:
            if (event->val.object->id == object->id)
                object->flags = object->flags | 0x10000;
            return 0;
        case 6:
            return 0;
        case 1:
            wildwest_train_init(object);
            return 0;
        case 255:
            return 0;
        default:
            abort();
    }
    if (changed != 0)
        object_list_send_event(&object_active, 9, &(OBJECT_EVENT){OBJECT_EVENT_OBJECT, {.object = object}}, changed);
    return 0;
}

static uint32 wildwest_train_flatbed_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    WILDWEST_TRAIN *train = (WILDWEST_TRAIN *)object;
    uint32 val = event != NULL ? event->val.scalar : 0;
    uint32 target;
    static const uint8 dispatch[10] = {0, 1, 2, 3, 255, 255, 6, 255, 8, 9};
    FUNCTION_MARKER(0x000010A8, "WILDWEST.DLL");
    if (mode >= 10)
        return 0;
    target = dispatch[mode];
    switch (target)
    {
        case 0:
            if (object->model == 0)
            {
                object_remove_registered(object);
                return 0xFFFFFFFF;
            }
            wildwest_train_step(object);
            return 0;
        case 3:
        {
            OBJECT *other = event->contact->object;
            if (other->kind == 7)
            {
                OBJECT *child = object->child;
                if (child != 0)
                {
                    uint32 health = object->health;
                    uint32 damage = other->health;
                    if ((health & 127) < damage)
                    {
                        OBJECT *part = object_detach_to_debris(child);
                        uint32 voice;
                        part->health = 0;
                        part->debris.velocity.v[0] = 0;
                        part->debris.velocity.v[1] = -3051;
                        part->debris.velocity.v[2] = 0;
                        voice = audio_find_voice();
                        audio_play_at_point(voice, audio_playback.main_bank, 41, part->transform.t);
                        part->handler = &weapon_pickup_handler;
                    }
                }
                other = event->contact->object;
                object_apply_damage(object, other->health);
            }
            else if ((object->flags & 1) == 0 && event->contact->object0 != object)
            {
                OBJECT *part = object_detach_to_debris(object->child);
                part->handler = &weapon_pickup_handler;
                part->health = 0;
                object_schedule(object, 300);
            }
        }
            return 0;
        case 8:
            object_apply_damage(object, val);
            return 0;
        case 2:
            if (train->curve == 0)
                object_advance_damage_stage(object);
            return 0;
        case 9:
            if (event->val.object->id == object->id)
                object->flags = object->flags | 0x10000;
            return 0;
        case 6:
            return 0;
        case 1:
            wildwest_train_init(object);
            return 0;
        case 255:
            return 0;
        default:
            abort();
    }
}

const OBJECT_FACTORY wildwest_m1train_engine_1_factory = {&wildwest_train_type, NULL};
const OBJECT_HANDLER wildwest_m1train_engine_1_handler = {wildwest_train_engine_callback};
const OBJECT_FACTORY wildwest_m1train_coalcar_1_factory = {&wildwest_train_type, NULL};
const OBJECT_HANDLER wildwest_m1train_coalcar_1_handler = {wildwest_train_coal_callback};
const OBJECT_FACTORY wildwest_m1train_flatbed_1_factory = {&wildwest_train_type, NULL};
const OBJECT_HANDLER wildwest_m1train_flatbed_1_handler = {wildwest_train_flatbed_callback};

typedef struct WILDWEST_DUST
{
    OBJECT object;
    NAV_PATH_STATE path;
} WILDWEST_DUST;

typedef struct WILDWEST_TUMBLEWEED
{
    OBJECT object;
    VECTOR3 velocity;
    SVECTOR spin;
    uint16 spin_scale;
} WILDWEST_TUMBLEWEED;

static void wildwest_dust_release(OBJECT *object)
{
    WILDWEST_DUST *dust = (WILDWEST_DUST *)object;
    navigation_release_path(&dust->path);
}

static const OBJECT_TYPE wildwest_dust_type = {sizeof(WILDWEST_DUST), wildwest_dust_release};
static const OBJECT_TYPE wildwest_tumbleweed_type = {sizeof(WILDWEST_TUMBLEWEED), NULL};

static uint32 wildwest_dust_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    WILDWEST_DUST *dust = (WILDWEST_DUST *)object;
    uint32 val = event != NULL ? event->val.scalar : 0;
    uint32 target;
    static const uint8 dispatch[7] = {0, 1, 255, 3, 4, 255, 6};
    FUNCTION_MARKER(0x0000129C, "WILDWEST.DLL");
    if (mode >= 7)
        return 0;
    target = dispatch[mode];
    switch (target)
    {
        case 0:
        {
            uint32 angle;
            uint32 trig_phase;
            sint32 component;
            uint32 x;
            uint32 z;
            sint32 height;
            uint32 yaw;
            OBJECT *child;
            uint32 phase;
            uint32 tick;
            if (dust->path.status < 0)
            {
                uint32 random = random_next();
                sint32 scaled = random * 3;
                OBJECT *other = object_list_get_id_first(&object_srcs, (scaled >> 15) - 25);
                navigation_repath(&dust->path, object->pos.v, other->pos.v, -1, 0);
            }
            angle = navigation_world_heading(object, &dust->path, 0x10000);
            trig_phase = angle & 4095;
            component = (sint16)rsin(trig_phase);
            x = (uint32)object->pos.x + component * 1525 / 4096;
            object->pos.x = x;
            component = (sint16)rcos(trig_phase);
            z = (uint32)object->pos.z + component * 1525 / 4096;
            object->pos.z = z;
            height = terrain_height_at(x, z);
            yaw = (uint16)object->rotation.y;
            child = object->child;
            object->pos.y = height;
            object->rotation.y = yaw + 68;
            child->rotation.y = (uint16)child->rotation.y + 68;
            phase = object->phase;
            tick = game_clock.sim_tick;
            if (((tick - phase) & 15) == 0)
            {
                OBJECT *particle = object_create_hierarchy(object->resource, 698, &object_base_type, 8);
                uint32 random;
                sint32 offset;
                uint32 pos;
                particle->kind = 1;
                particle->flags = 52;
                random = random_next();
                pos = object->pos.x;
                offset = (sint32)(random * 20480) >> 15;
                particle->pos.x = pos + offset - 10240;
                pos = object->pos.y;
                particle->pos.y = pos;
                random = random_next();
                pos = object->pos.z;
                offset = (sint32)(random * 20480) >> 15;
                particle->pos.z = pos + offset - 10240;
                particle->handler = &object_animation_release_handler;
                object_activate(particle);
            }
            else if ((random_next() & 31) == 0)
            {
                uint32 random = random_next();
                uint32 kind = (random & 1) != 0 ? 696 : 697;
                OBJECT *particle = object_create_hierarchy(object->resource, kind, &debris_type, 0);
                uint32 elevation;
                uint32 particle_phase;
                uint32 identity;
                random = random_next();
                elevation = ((sint32)(random << 8) >> 15) + 256;
                random = random_next();
                particle_phase = random & 4095;
                component = (sint16)rsin(particle_phase);
                particle->debris.velocity.v[0] = component * 4577 / 4096;
                component = (sint16)rsin(elevation & 4095);
                particle->debris.velocity.v[1] = -component * 4577 / 4096;
                component = (sint16)rcos(particle_phase);
                particle->debris.velocity.v[2] = component * 4577 / 4096;
                random = random_next();
                particle->debris.spin.x = random & 255;
                random = random_next();
                particle->debris.spin.y = random & 255;
                random = random_next();
                particle->debris.spin.z = random & 255;
                identity = object->id;
                particle->kind = 1;
                particle->flags = 128;
                particle->handler = &debris_handler;
                particle->id = identity;
                memmove(&particle->transform.sdk, &object->transform.sdk, sizeof(MATRIX));
                particle->debris.bounces = 2;
                object_update_extent(particle);
                object_register(particle);
            }
            if (val != 0)
            {
                uint32 volume = audio_loop_volume(object->pos.v);
                sint32 voice;
                if (volume != 0)
                {
                    voice = object->voice;
                    if (voice != 0)
                    {
                        audio_set_voice_volume(voice, volume, volume);
                    }
                    else
                    {
                        uint32 allocated = audio_find_voice();
                        const RESOURCE *resource = object->resource;
                        object->voice = allocated;
                        audio_start_voice((sint8)allocated, resource->sound_bank, 4, volume, allocated << 24);
                    }
                }
                else
                {
                    voice = object->voice;
                    if (voice != 0)
                    {
                        audio_stop_voice(voice, volume);
                        object->voice = 0;
                    }
                }
                object_update_matrix(object);
                object_update_matrix(object->child);
            }
        }
            return 0;
        case 3:
        {
            OBJECT *other = event->contact->object;
            if (other->kind == 2)
            {
                VEHICLE *vehicle = (VEHICLE *)other;
                uint32 angular = vehicle->rigid.angular_velocity.v[1];
                vehicle->rigid.velocity.v[1] = -195200;
                vehicle->rigid.angular_velocity.v[1] = angular + 4000;
            }
        }
            return 0;
        case 6:
            return 0;
        case 1:
        {
            uint32 flags = object->flags;
            object->kind = 3;
            dust->path.status = 0xFFFF;
            object->flags = flags | 0x80;
        }
            return 0;
        case 4:
            navigation_release_path(&dust->path);
            return 0;
        case 255:
            return 0;
        default:
            abort();
    }
}

static uint32 wildwest_tumbleweed_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    WILDWEST_TUMBLEWEED *tumble = (WILDWEST_TUMBLEWEED *)object;
    COLLISION_CONTACT *contact = event != NULL ? event->contact : NULL;
    COLLISION_RESULT *resolved;
    static const uint8 dispatch[7] = {0, 1, 2, 3, 255, 255, 6};
    uint32 target;
    FUNCTION_MARKER(0x0000178C, "WILDWEST.DLL");
    if (mode >= 7)
        return 0;
    target = dispatch[mode];
    switch (target)
    {
        case 0:
            if (object->back == 0)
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
                    uint32 vx = tumble->velocity.v[0];
                    uint32 ny = n.vy;
                    uint32 vy = tumble->velocity.v[1];
                    sint32 nz = n.vz;
                    uint32 vz = tumble->velocity.v[2];
                    sint32 impact = (sint32)(vx * nx + vy * ny + vz * nz) / 2048;
                    uint32 scale;
                    sint32 spin_x;
                    sint32 spin_z;
                    sint32 drag;
                    if (impact < 0)
                    {
                        sint32 correction = (sint32)(impact * (uint32)nx) / 4096;
                        uint32 adjusted;
                        tumble->velocity.v[0] = vx - correction;
                        correction = (sint32)(impact * (uint32)n.vy) / 4096;
                        vy = tumble->velocity.v[1];
                        adjusted = vy - correction;
                        tumble->velocity.v[1] = (sint32)(adjusted * 3) / 4;
                        correction = (sint32)(impact * (uint32)n.vz) / 4096;
                        vz = tumble->velocity.v[2];
                        radius = object->extent;
                        tumble->velocity.v[2] = vz - correction;
                        object->transform.t[1] = ground - radius;
                        if (impact < -457)
                        {
                            const RESOURCE *resource = object->resource;
                            audio_play_nearby(resource->sound_bank, 3, object->transform.t);
                        }
                    }
                    else
                    {
                        tumble->velocity.v[0] = vx + nx * 90 / 4096;
                        nz = n.vz;
                        vz = tumble->velocity.v[2];
                        tumble->velocity.v[2] = vz + nz * 90 / 4096;
                    }
                    vz = tumble->velocity.v[2];
                    scale = tumble->spin_scale;
                    spin_x = (sint32)((-vz) * scale) / 4096;
                    vx = tumble->velocity.v[0];
                    spin_z = (sint32)(vx * scale) / 4096;
                    tumble->spin.vx = spin_x;
                    vx = tumble->velocity.v[0];
                    tumble->spin.vz = spin_z;
                    drag = (sint32)(vx * 15) / 16;
                    vy = tumble->velocity.v[1];
                    tumble->velocity.v[0] = drag;
                    drag = (sint32)(vy * 15) / 16;
                    vz = tumble->velocity.v[2];
                    tumble->velocity.v[1] = drag;
                    tumble->velocity.v[2] = (sint32)(vz * 15) / 16;
                }
                else
                {
                    uint32 vx = tumble->velocity.v[0];
                    uint32 vy = tumble->velocity.v[1];
                    sint32 drag = (sint32)(vx * 31) / 32;
                    tumble->velocity.v[1] = vy + 90;
                    vy = tumble->velocity.v[1];
                    tumble->velocity.v[0] = drag;
                    drag = (sint32)(vy * 31) / 32;
                    {
                        uint32 vz = tumble->velocity.v[2];
                        tumble->velocity.v[1] = drag;
                        tumble->velocity.v[2] = (sint32)(vz * 31) / 32;
                    }
                }
                matrix_apply_small_rotation(&object->transform.sdk, &object->transform.sdk, &tumble->spin);
                {
                    uint32 x = object->transform.t[0];
                    uint32 vx = tumble->velocity.v[0];
                    uint32 py = object->transform.t[1];
                    uint32 vy = tumble->velocity.v[1];
                    uint32 z = object->transform.t[2];
                    uint32 vz = tumble->velocity.v[2];
                    uint32 phase = object->phase;
                    uint32 clock = game_clock.sim_tick;
                    object->transform.t[0] = x + vx;
                    object->transform.t[1] = py + vy;
                    object->transform.t[2] = z + vz;
                    tumble->velocity.v[2] = vz - 128;
                    if (((clock - phase) & 15) == 0)
                        MatrixNormal(&object->transform.sdk, &object->transform.sdk);
                }
                {
                    uint32 z = object->transform.t[2];
                    uint32 limit = game_flow.level_bounds.z_min;
                    if (z < limit)
                    {
                        object_update_matrix(object);
                        tumble->velocity.v[0] = 0;
                        tumble->velocity.v[1] = 0;
                        tumble->velocity.v[2] = 0;
                        tumble->spin.vx = 0;
                        tumble->spin.vy = 0;
                        tumble->spin.vz = 0;
                    }
                }
            }
            return 0;
        case 3:
        {
            OBJECT *other = contact->object;
            uint32 kind = other->kind;
            if (kind == 2 && (object->flags & 1) == 0)
            {
                VECTOR3 delta;
                uint32 a = object->transform.t[0];
                uint32 b = other->transform.t[0];
                uint32 random;
                delta.v[0] = a - b;
                a = object->transform.t[1];
                b = other->transform.t[1];
                delta.v[1] = a - b;
                a = object->transform.t[2];
                b = other->transform.t[2];
                delta.v[2] = a - b;
                matrix_load_transpose(&other->transform.sdk);
                matrix_rotate_loaded_long(delta.v, object->transform.t);
                MulRotMatrix0(&object->transform.sdk, &object->transform.sdk);
                object_list_remove(&object_active, object);
                object_append_child(other, object);
                ((VEHICLE *)other)->air_drag = (uint32)((VEHICLE *)other)->air_drag << 2;
                random = random_next();
                object_schedule(object, ((sint32)(random * 360) >> 15) + 360);
                return 1;
            }
            else
            {
                uint32 nx;
                uint32 vx;
                uint32 ny;
                uint32 vy;
                uint32 nz;
                uint32 vz;
                sint32 impact;
                col_resolve_contact(object, contact);
                resolved = &contact->result;
                nx = resolved->world_n.vx;
                vx = tumble->velocity.v[0];
                ny = resolved->world_n.vy;
                vy = tumble->velocity.v[1];
                nz = resolved->world_n.vz;
                vz = tumble->velocity.v[2];
                impact = (sint32)(vx * nx + vy * ny + vz * nz) / 2048;
                if (impact < 0)
                {
                    uint32 random = random_next();
                    sint32 correction;
                    nx = resolved->world_n.vx + (random & 255);
                    correction = (sint32)(impact * nx) / 4096;
                    vx = tumble->velocity.v[0];
                    tumble->velocity.v[0] = vx - correction;
                    ny = resolved->world_n.vy;
                    correction = (sint32)(impact * ny) / 4096;
                    vy = tumble->velocity.v[1];
                    tumble->velocity.v[1] = vy - correction;
                    nz = resolved->world_n.vz;
                    correction = (sint32)(impact * nz) / 4096;
                    vz = tumble->velocity.v[2];
                    tumble->velocity.v[2] = vz - correction;
                }
            }
        }
            /* fall through to the original shared detach entry */
        case 2:
            if (object->back != 0)
            {
                VEHICLE *parent = (VEHICLE *)object_parent(object);
                sint32 state = parent->air_drag;
                const MATRIX *matrix;
                OBJECT *detached;
                parent->air_drag = state / 4;
                matrix = object_world_matrix(object);
                memmove(&object->transform.sdk, matrix, sizeof(MATRIX));
                detached = object_detach(object);
                object_list_add(&object_active, detached);
                object_schedule(object, 120);
            }
            return 0;
        case 6:
            return 0;
        case 1:
        {
            uint32 radius = object->extent;
            uint32 flags = object->flags;
            uint32 size = (sint32)(radius * 2364) / 4096;
            sint32 denominator;
            object->flags = flags | 0x80;
            object->extent = size;
            denominator = (sint32)(size * 12867) / 4096;
            tumble->spin_scale = denominator != 0 ? 16777216 / denominator : -1;
        }
            return 0;
        case 255:
            return 0;
        default:
            abort();
    }
}

const OBJECT_FACTORY wildwest_dust_devil_factory = {&wildwest_dust_type, NULL};
const OBJECT_HANDLER wildwest_dust_devil_handler = {wildwest_dust_callback};
const OBJECT_FACTORY wildwest_tumbleweed_1_factory = {&wildwest_tumbleweed_type, NULL};
const OBJECT_HANDLER wildwest_tumbleweed_1_handler = {wildwest_tumbleweed_callback};
