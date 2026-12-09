#include <string.h>
#include "game.h"

static sint32 wildwest_controller_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x00000234, "WILDWEST.DLL");
    switch (mode)
    {
        case 11:
        {
            uint32 voice = audio_find_voice();
            const RESOURCE *res = res_library[18];
            audio_start_voice(voice, res->sound_bank, 5, 0, voice);
            return voice;
        }
        case 9:
            if (object->kind == 8)
            {
                VEHICLE *parent = (VEHICLE *)object_parent(object);
                sint32 identity = parent->rigid.object.id;
                if (identity < 0 && parent->speed >= 3052)
                    input_rumble_set_frames(~identity, 4);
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
        default:
            return 0;
    }
}

const OBJECT_FACTORY wildwest_wild_west_factory = {&object_base_type, NULL};
const OBJECT_HANDLER wildwest_wild_west_handler = {wildwest_controller_callback};

static sint32 wildwest_shack_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x0000035C, "WILDWEST.DLL");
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
        LEVEL_AREA *identity = level_area_find(object->id);
        if (identity != 0)
            navigation_fill_area(&identity->rect, 0x8F80);
        return -1;
    }
    return 0;
}

static sint32 wildwest_bridge_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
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

        curve->kind = 0xFFFF;
    }
    return 0;
}

static sint32 wildwest_bonfire_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x000004CC, "WILDWEST.DLL");
    if (mode == 1)
    {
        OBJECT *child = object_create_hierarchy(res_library[14], 38, &object_base_type, 8);
        uint32 random;
        RESOURCE *asset;
        uint32 frames;
        const OBJECT_TEMPLATE *desc;
        child->kind = 3;
        random = random_next();
        asset = res_library[14];
        XASSERT(asset->anim.data != NULL && asset->anim.bytes >= sizeof(frames));

        memcpy(&frames, asset->anim.data, sizeof(frames));
        child->anim_tick = (sint32)(random * frames) >> 15;
        desc = object_find_template(object, 0x8000);
        object_attach_template(object, desc, child);
        object->flags |= 4;
    }
    else if (mode == 3)
    {
        OBJECT *other = event->contact->object;
        if (other->kind == 2)
            vehicle_start_damage_smoke((VEHICLE *)other);
    }
    return object_default_callback(object, mode, event);
}

static sint32 wildwest_building_sound_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x000005E4, "WILDWEST.DLL");
    if (mode == 2)
    {
        const RESOURCE *res = object->res;
        audio_play_nearby(res->sound_bank, ((uint32)object->tpl == 1 ? 2 : 1), object->pos.v);
    }
    if (mode == 1 || mode == 2)
    {
        object_schedule(object, ((sint32)(random_next() * 120) >> 15) + 60);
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
    sint32 speed;
    uint32 forward, phase;
} WILDWEST_TRAIN;

static const OBJECT_TYPE wildwest_train_type = {sizeof(WILDWEST_TRAIN), NULL};
static sint32 wildwest_train_smoke_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event);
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
    train->rigid.angular_vel.x = 0;
    object->flags = flags | 0x180;
    train->rigid.angular_vel.y = 0;
    train->rigid.angular_vel.z = 0;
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
    uint32 phase;
    sint32 numerator;
    sint32 len;
    FUNCTION_MARKER(0x0000072C, "WILDWEST.DLL");
    if (train->curve == 0)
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
        road_curve_evaluate(train->curve, (sint32)train->phase / 65536, object->matrix.t, &dir);
    }
    dir.vy = 0;
    if (train->forward == 0)
    {
        dir.vx = 0u - dir.vx;
        dir.vz = 0u - dir.vz;
    }
    VectorNormalS(&dir, &n);
    object->matrix.m[2][2] = n.vz;
    object->matrix.m[0][0] = n.vz;
    object->matrix.m[0][2] = n.vx;
    object->matrix.m[2][0] = -n.vx;
    len = SquareRoot0Unsigned((uint32)dir.vx * dir.vx + (uint32)dir.vz * dir.vz);
    phase = train->phase;
    numerator = train->speed;
    if (train->forward == 0)
        numerator = 0 - ((uint32)numerator);
    numerator = (uint32)numerator << 16;
    phase += numerator / len;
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
            object->flags &= 0xFFFFFEFF;
            train->rigid.vel.x = (sint32)((uint32)object->matrix.m[0][2] * train->speed) / 32;
            train->rigid.vel.y = 0;
            train->rigid.vel.z = (sint32)((uint32)object->matrix.m[2][2] * train->speed) / 32;
            object_schedule(object, 120);
        }
        return 1;
    }
    return 0;
}

static sint32 wildwest_train_smoke_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x00000950, "WILDWEST.DLL");
    if (mode == 0)
        object->matrix.t[1] -= 1525;
    else if (mode == 5)
    {
        object_remove_registered(object);
        return -1;
    }
    return 0;
}

static sint32 wildwest_train_engine_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    WILDWEST_TRAIN *train = (WILDWEST_TRAIN *)object;
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x000009A8, "WILDWEST.DLL");
    switch (mode)
    {
        case 0:
            if (wildwest_train_step(object) != 0)
            {
                if (train->curve != 0 && (train->curve->flags & 0x100) != 0)
                {
                    uint32 voice = audio_find_voice();
                    const RESOURCE *res = object->res;
                    audio_start_voice_at_point(voice, res->sound_bank, 6, object->matrix.t);
                }
            }
            if (object->state < 0)
            {
                uint32 tick = game_clock.sim_tick;
                if ((tick - object->phase & 3) == 0)
                {
                    OBJECT *particle = object_create_hierarchy(res_library[14], 33, &object_base_type, 8);
                    tick = game_clock.sim_tick;
                    particle->flags |= 0x4B4;
                    particle->pos.x = object->matrix.t[0];
                    particle->pos.y = object->matrix.t[1];
                    particle->pos.z = object->matrix.t[2];
                    particle->rot.z = tick * 96;
                    particle->handler = &wildwest_train_smoke_handler;
                    object_activate(particle);
                }
            }
            else if (val != 0)
            {
                uint32 volume = audio_loop_volume(object->matrix.t);
                audio_set_voice_volume(object->voice, volume, volume);
            }
            return 0;
        case 3:
        {
            OBJECT *other = event->contact->object;
            if ((uint32)other->kind == 7)
            {
                if (object->state < 0 || object_apply_damage(object, other->counter) == 0)
                    return 0;
                train->curve = 0;
                object->state = -1;
                object->flags &= 0xFFFFFEFF;
                train->rigid.vel.x = object->matrix.m[0][2] * train->speed / 32;
                train->rigid.vel.y = 0;
                train->rigid.vel.z = object->matrix.m[2][2] * train->speed / 32;
                object_schedule(object, 300);
                train->rigid.angular_vel.y = 30000;
                audio_stop_voice(object->voice, 30000);
                object->voice = 0;
                object_schedule(object, 300);
                object_list_send_event(&object_active, 9, &(OBJECT_EVENT){OBJECT_EVENT_OBJECT, {.object = object}}, 0);
            }
            else if ((uint32)other->kind == 2)
            {
                VEHICLE *vehicle = (VEHICLE *)other;
                COLLISION_CONTACT contact = {0};
                SVECTOR3 rotated;
                VECTOR3 relative;
                VECTOR3 impulse;
                VECTOR3 world;
                sint32 impact;
                sint64 scale;
                uint32 voice;
                col_reverse_contact(object, event->contact, &contact);
                rotated.x = contact.result.world_n.vx;
                rotated.y = contact.result.world_n.vy;
                rotated.z = contact.result.world_n.vz;
                matrix_inverse_rotate_short(&object->matrix, rotated.v);
                if (rotated.z < 2049)
                    return 0;
                relative.x = vehicle->rigid.vel.x - object->matrix.m[0][2] * train->speed / 32;
                relative.y = vehicle->rigid.vel.y;
                relative.z = vehicle->rigid.vel.z - object->matrix.m[2][2] * train->speed / 32;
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
            if (object->state < 0)
            {
                object_advance_damage_stage(object);
                object_remove_registered(object);
            }
            else
            {
                uint32 result;
                object->state = -1;
                result = object_advance_damage_stage(object);
                audio_stop_voice(object->voice, result);
                object->voice = 0;
                object_schedule(object, 300);
            }
            return -1;
        case 6:
            return 0;
        case 1:
        {
            const OBJECT_TEMPLATE *desc;
            OBJECT *effect;
            uint32 voice;
            const RESOURCE *res;
            wildwest_train_init(object);
            desc = object_find_template(object, 0x8000);
            if (desc == 0)
                return 0;
            effect = spiral_emitter_create(res_library[14], 6, effect_origin.v);
            object_attach_template(object, desc, effect);
            object_enable_updates(effect);
            if ((object->flags & 4) == 0)
                object_enable_anim(effect);
            voice = audio_find_voice();
            res = object->res;
            object->voice = voice;
            audio_start_voice((sint8)voice, res->sound_bank, 0, 0, voice << 24);
        }
            return 0;
        case 4:
            audio_stop_voice(object->voice, 0);
            return 0;
        default:
            return 0;
    }
}

static sint32 wildwest_train_coal_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 val = event != NULL ? event->val.scalar : 0;
    uint32 changed;
    FUNCTION_MARKER(0x00000FA4, "WILDWEST.DLL");
    switch (mode)
    {
        case 0:
            if (object->model == 0)
            {
                object_remove_registered(object);
                return -1;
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
                object->flags |= 0x10000;
            return 0;
        case 6:
            return 0;
        case 1:
            wildwest_train_init(object);
            return 0;
        default:
            return 0;
    }
    if (changed != 0)
        object_list_send_event(&object_active, 9, &(OBJECT_EVENT){OBJECT_EVENT_OBJECT, {.object = object}}, changed);
    return 0;
}

static sint32 wildwest_train_flatbed_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    WILDWEST_TRAIN *train = (WILDWEST_TRAIN *)object;
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x000010A8, "WILDWEST.DLL");
    switch (mode)
    {
        case 0:
            if (object->model == 0)
            {
                object_remove_registered(object);
                return -1;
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
                    if (((uint32)object->counter & 127) < (uint32)other->counter)
                    {
                        OBJECT *part = object_detach_to_debris(child);
                        uint32 voice;
                        part->counter = 0;
                        part->debris.vel.x = 0;
                        part->debris.vel.y = -3051;
                        part->debris.vel.z = 0;
                        voice = audio_find_voice();
                        audio_play_at_point(voice, audio_playback.main_bank, 41, part->matrix.t);
                        part->handler = &weapon_pickup_handler;
                    }
                }
                object_apply_damage(object, event->contact->object->counter);
            }
            else if ((object->flags & 1) == 0 && event->contact->object0 != object)
            {
                OBJECT *part = object_detach_to_debris(object->child);
                part->handler = &weapon_pickup_handler;
                part->counter = 0;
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
                object->flags |= 0x10000;
            return 0;
        case 6:
            return 0;
        case 1:
            wildwest_train_init(object);
            return 0;
        default:
            return 0;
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
    VECTOR3 vel;
    SVECTOR spin;
    uint16 spin_scale;
} WILDWEST_TUMBLEWEED;

static void wildwest_dust_release(OBJECT *object)
{
    navigation_release_path(&((WILDWEST_DUST *)object)->path);
}

static const OBJECT_TYPE wildwest_dust_type = {sizeof(WILDWEST_DUST), wildwest_dust_release};
static const OBJECT_TYPE wildwest_tumbleweed_type = {sizeof(WILDWEST_TUMBLEWEED), NULL};

static sint32 wildwest_dust_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    WILDWEST_DUST *dust = (WILDWEST_DUST *)object;
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x0000129C, "WILDWEST.DLL");
    switch (mode)
    {
        case 0:
        {
            uint32 trig_phase;
            OBJECT *child;
            if (dust->path.status < 0)
            {
                sint32 scaled = random_next() * 3;
                OBJECT *other = object_list_get_id_first(&object_srcs, (scaled >> 15) - 25);
                navigation_repath(&dust->path, object->pos.v, other->pos.v);
            }
            trig_phase = navigation_world_heading(object, &dust->path, 0x10000) & 4095;
            object->pos.x = (uint32)(object->pos.x + (sint32)((sint16)rsin(trig_phase)) * 1525 / 4096);
            object->pos.z = (uint32)(object->pos.z + (sint32)((sint16)rcos(trig_phase)) * 1525 / 4096);
            object->pos.y = terrain_height_at(object->pos.x, object->pos.z);
            child = object->child;
            object->rot.y += 68;
            child->rot.y += 68;
            if ((game_clock.sim_tick - object->phase & 15) == 0)
            {
                OBJECT *particle = object_create_hierarchy(object->res, 698, &object_base_type, 8);
                particle->kind = 1;
                particle->flags = 52;
                particle->pos.x = object->pos.x + ((sint32)(random_next() * 20480) >> 15) - 10240;
                particle->pos.y = object->pos.y;
                particle->pos.z = object->pos.z + ((sint32)(random_next() * 20480) >> 15) - 10240;
                particle->handler = &object_anim_release_handler;
                object_activate(particle);
            }
            else if ((random_next() & 31) == 0)
            {
                uint32 kind = (random_next() & 1) != 0 ? 696 : 697;
                OBJECT *particle = object_create_hierarchy(object->res, kind, &debris_type, 0);
                uint32 particle_phase;
                particle->debris.vel.y = -((sint16)rsin(((sint32)(random_next() << 8) >> 15) + 256 & 4095)) * 4577 / 4096;
                particle_phase = random_next() & 4095;
                particle->debris.vel.x = ((sint16)rsin(particle_phase)) * 4577 / 4096;
                particle->debris.vel.z = ((sint16)rcos(particle_phase)) * 4577 / 4096;
                particle->debris.spin.x = random_next() & 255;
                particle->debris.spin.y = random_next() & 255;
                particle->debris.spin.z = random_next() & 255;
                particle->kind = 1;
                particle->flags = 128;
                particle->handler = &debris_handler;
                particle->id = object->id;
                memmove(&particle->matrix, &object->matrix, sizeof(MATRIX));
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
                        const RESOURCE *res = object->res;
                        object->voice = allocated;
                        audio_start_voice((sint8)allocated, res->sound_bank, 4, volume, allocated << 24);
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
                vehicle->rigid.vel.y = -195200;
                vehicle->rigid.angular_vel.y += 4000;
            }
        }
            return 0;
        case 6:
            return 0;
        case 1:
        {
            object->kind = 3;
            dust->path.status = 0xFFFF;
            object->flags |= 0x80;
        }
            return 0;
        case 4:
            navigation_release_path(&dust->path);
            return 0;
        default:
            return 0;
    }
}

static sint32 wildwest_tumbleweed_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    WILDWEST_TUMBLEWEED *tumble = (WILDWEST_TUMBLEWEED *)object;
    COLLISION_CONTACT *contact = event != NULL ? event->contact : NULL;
    COLLISION_RESULT *resolved;
    FUNCTION_MARKER(0x0000178C, "WILDWEST.DLL");
    switch (mode)
    {
        case 0:
            if (object->back == 0)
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
                    sint32 impact = (tumble->vel.x * n.vx + tumble->vel.y * n.vy + tumble->vel.z * n.vz) / 2048;
                    if (impact < 0)
                    {
                        tumble->vel.x -= impact * n.vx / 4096;
                        tumble->vel.y = (tumble->vel.y - impact * n.vy / 4096) * 3 / 4;
                        tumble->vel.z -= impact * n.vz / 4096;
                        object->matrix.t[1] = ground - object->extent;
                        if (impact < -457)
                        {
                            const RESOURCE *res = object->res;
                            audio_play_nearby(res->sound_bank, 3, object->matrix.t);
                        }
                    }
                    else
                    {
                        tumble->vel.x += n.vx * 90 / 4096;
                        tumble->vel.z += n.vz * 90 / 4096;
                    }
                    tumble->spin.vx = -tumble->vel.z * tumble->spin_scale / 4096;
                    tumble->spin.vz = tumble->vel.x * tumble->spin_scale / 4096;
                    tumble->vel.x = tumble->vel.x * 15 / 16;
                    tumble->vel.y = tumble->vel.y * 15 / 16;
                    tumble->vel.z = tumble->vel.z * 15 / 16;
                }
                else
                {
                    sint32 drag;
                    tumble->vel.y += 90;
                    tumble->vel.x = tumble->vel.x * 31 / 32;
                    drag = tumble->vel.y * 31 / 32;
                    {
                        tumble->vel.y = drag;
                        tumble->vel.z = tumble->vel.z * 31 / 32;
                    }
                }
                matrix_apply_small_rot(&object->matrix, &object->matrix, &tumble->spin);
                {
                    uint32 clock = game_clock.sim_tick;
                    object->matrix.t[0] += tumble->vel.x;
                    object->matrix.t[1] += tumble->vel.y;
                    object->matrix.t[2] += tumble->vel.z;
                    tumble->vel.z -= 128;
                    if ((clock - object->phase & 15) == 0)
                        MatrixNormal(&object->matrix, &object->matrix);
                }
                {
                    if ((uint32)object->matrix.t[2] < game_flow.level_bounds.z_min)
                    {
                        object_update_matrix(object);
                        tumble->vel.x = 0;
                        tumble->vel.y = 0;
                        tumble->vel.z = 0;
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
            if ((uint32)other->kind == 2 && (object->flags & 1) == 0)
            {
                VECTOR3 delta;
                delta.x = object->matrix.t[0] - other->matrix.t[0];
                delta.y = object->matrix.t[1] - other->matrix.t[1];
                delta.z = object->matrix.t[2] - other->matrix.t[2];
                matrix_load_transpose(&other->matrix);
                matrix_rotate_loaded_long(delta.v, object->matrix.t);
                MulRotMatrix0(&object->matrix, &object->matrix);
                object_list_remove(&object_active, object);
                object_append_child(other, object);
                ((VEHICLE *)other)->air_drag = (uint32)((VEHICLE *)other)->air_drag << 2;
                object_schedule(object, ((sint32)(random_next() * 360) >> 15) + 360);
                return 1;
            }
            else
            {
                sint32 impact;
                col_resolve_contact(object, contact);
                resolved = &contact->result;
                impact = (tumble->vel.x * resolved->world_n.vx + tumble->vel.y * resolved->world_n.vy + tumble->vel.z * resolved->world_n.vz) / 2048;
                if (impact < 0)
                {
                    tumble->vel.x = tumble->vel.x - (sint32)(impact * (resolved->world_n.vx + (random_next() & 255))) / 4096;
                    tumble->vel.y -= impact * resolved->world_n.vy / 4096;
                    tumble->vel.z -= impact * resolved->world_n.vz / 4096;
                }
            }
        }
            /* fall through to the original shared detach entry */
        case 2:
            if (object->back != 0)
            {
                VEHICLE *parent = (VEHICLE *)object_parent(object);
                const MATRIX *matrix;
                OBJECT *detached;
                parent->air_drag /= 4;
                matrix = object_world_matrix(object);
                memmove(&object->matrix, matrix, sizeof(MATRIX));
                detached = object_detach(object);
                object_list_add(&object_active, detached);
                object_schedule(object, 120);
            }
            return 0;
        case 6:
            return 0;
        case 1:
        {
            uint32 size = (sint32)(object->extent * 2364) / 4096;
            object->flags |= 0x80;
            object->extent = size;
            tumble->spin_scale = 16777216 / ((sint32)(size * 12867) / 4096);
        }
            return 0;
        default:
            return 0;
    }
}

const OBJECT_FACTORY wildwest_dust_devil_factory = {&wildwest_dust_type, NULL};
const OBJECT_HANDLER wildwest_dust_devil_handler = {wildwest_dust_callback};
const OBJECT_FACTORY wildwest_tumbleweed_1_factory = {&wildwest_tumbleweed_type, NULL};
const OBJECT_HANDLER wildwest_tumbleweed_1_handler = {wildwest_tumbleweed_callback};
