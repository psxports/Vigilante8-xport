#include <string.h>

#include "game.h"
#include "weapon.h"

typedef struct SWARM_PARTICLE
{
    OBJECT object;
    uint8 lifetime;
    VECTOR3 velocity;
} SWARM_PARTICLE;

static const OBJECT_TYPE swarm_particle_type = {sizeof(SWARM_PARTICLE), NULL};

static const struct
{
    COLLISION_BOX box;
    COLLISION_SHAPE end;
} swarm_col = {{{1, 0}, {{-16384, -16384, -16384}, {16384, 16384, 16384}}}, {0, 0}};

static uint32 swarm_particle_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    SWARM_PARTICLE *particle = (SWARM_PARTICLE *)object;
    uint32 pos, velocity, z, timer;
    FUNCTION_MARKER(0x800372B0, "SLUS_005.10");
    if (mode != 0)
        return 0;
    pos = object->transform.t[0];
    velocity = particle->velocity.v[0];
    object->transform.t[0] = pos + velocity;
    pos = object->transform.t[1];
    velocity = particle->velocity.v[1];
    z = object->transform.t[2];
    object->transform.t[1] = pos + velocity;
    velocity = particle->velocity.v[2];
    object->transform.t[2] = z + velocity;
    timer = particle->lifetime - 1;
    particle->lifetime = timer;
    if ((timer & 255) != 0)
        return 0;
    object_remove_registered(object);
    return 0xFFFFFFFF;
}

static const OBJECT_HANDLER swarm_particle_handler = {swarm_particle_callback};

static uint32 swarm_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object;
    SWARM_PARTICLE *particle;
    OBJECT *child, *target;
    VEHICLE *vehicle;
    RESOURCE *asset;
    const SOUND_BANK *table;
    COLLISION_CONTACT *contact = event != NULL ? event->contact : NULL;
    COLLISION_RESULT *resolved;
    uint32 pos_x;
    uint32 pos_y;
    uint32 pos_z;
    uint32 velocity;
    uint32 height_word;
    uint32 clearance;
    sint32 limit;
    uint32 yaw;
    uint32 pitch;
    uint32 volume;
    uint32 coord0;
    uint32 coord1;
    sint32 difference;
    sint32 sum;
    uint32 timer;
    uint32 flags;
    uint32 random;
    uint32 count, voice, component;
    VECTOR3 hit_point;
    sint32 bounded, cur_y;
    sint8 channel;
    static const uint8 dispatch[10] = {0, 1, 255, 3, 4, 255, 255, 255, 255, 9};
    FUNCTION_MARKER(0x8003733C, "SLUS_005.10");
    if (mode >= 10)
        return 0;
    mode = dispatch[mode];
    switch (mode)
    {
        case 0:
            pos_x = object->pos.x;
            velocity = projectile->velocity.v[0];
            object->pos.x = pos_x + velocity;
            pos_y = object->pos.y;
            velocity = projectile->velocity.v[1];
            pos_z = object->pos.z;
            object->pos.y = pos_y + velocity;
            velocity = projectile->velocity.v[2];
            object->pos.z = pos_z + velocity;
            pos_x = object->pos.x;
            pos_z = object->pos.z;
            height_word = terrain_height_at(pos_x, pos_z);
            clearance = object->extent;
            cur_y = object->pos.y;
            limit = height_word - clearance;
            if (limit < cur_y)
                object->pos.y = limit;
            yaw = (uint16)object->rotation.y;
            pitch = (uint16)object->rotation.x;
            object->rotation.y = yaw + 136;
            object->rotation.x = pitch + 91;
            if (event != NULL && event->val.scalar != 0)
            {
                (void)object_update_matrix(object);
                volume = audio_pos_volume(object->transform.t);
                channel = object->voice;
                (void)audio_set_voice_volume(channel, volume, volume);
            }
            target = projectile->target.object;
            if (target != NULL)
            {
                coord0 = target->pos.x;
                coord1 = object->pos.x;
                difference = coord0 - coord1;
                velocity = projectile->velocity.v[0];
                sum = velocity + difference / 256;
                bounded = sum;
                if (bounded < -5035)
                    bounded = -5035;
                else if (bounded > 5035)
                    bounded = 5035;
                target = projectile->target.object;
                projectile->velocity.v[0] = bounded;
                coord0 = target->pos.y;
                coord1 = object->pos.y;
                difference = coord0 - coord1;
                velocity = projectile->velocity.v[1];
                sum = velocity + difference / 256;
                bounded = sum;
                if (bounded < -5035)
                    bounded = -5035;
                else if (bounded > 5035)
                    bounded = 5035;
                target = projectile->target.object;
                projectile->velocity.v[1] = bounded;
                coord0 = target->pos.z;
                coord1 = object->pos.z;
                difference = coord0 - coord1;
                velocity = projectile->velocity.v[2];
                sum = velocity + difference / 256;
                bounded = sum;
                if (bounded < -5035)
                    bounded = -5035;
                else if (bounded > 5035)
                    bounded = 5035;
                projectile->velocity.v[2] = bounded;
            }
            timer = projectile->timer[1];
            timer -= 1;
            projectile->timer[1] = timer;
            if ((timer & 0xFFFF) != 0)
                return 0;
            child = object->child;
            particle = (SWARM_PARTICLE *)child;
            if (child != 0)
            {
                (void)object_detach(child);
                coord0 = child->pos.x;
                coord1 = object->pos.x;
                child->pos.x = coord0 + coord1;
                coord0 = child->pos.y;
                coord1 = object->pos.y;
                pos_z = child->pos.z;
                child->pos.y = coord0 + coord1;
                coord1 = object->pos.z;
                child->pos.z = pos_z + coord1;
                flags = child->flags;
                child->handler = &swarm_particle_handler;
                child->flags = flags | 0x84;
                random = random_next();
                particle->velocity.v[0] = (random >> 5) - 512;
                random = random_next();
                particle->velocity.v[1] = -((random >> 5) + 1024);
                random = random_next();
                particle->velocity.v[2] = (random >> 5) - 512;
                particle->lifetime = 240;
                (void)object_activate(child);
                projectile->timer[1] = 15;
                return 0;
            }
            channel = object->voice;
            (void)audio_stop_voice(channel, 0);
            (void)object_remove_registered(object);
            return 0xFFFFFFFF;
        case 1:
            XASSERT(object->child == NULL);
            for (count = 0; count < 16; ++count)
            {
                asset = object->resource;
                child = object_create_hierarchy(asset, 58, &swarm_particle_type, 8);
                particle = (SWARM_PARTICLE *)child;
                random = random_next();
                child->pos.x = random * 2 - 32768;
                random = random_next();
                child->pos.y = random * 2 - 32768;
                random = random_next();
                child->pos.z = random * 2 - 32768;
                pos_x = child->pos.x;
                pos_y = child->pos.y;
                pos_z = child->pos.z;
                child->transform.t[0] = pos_x;
                child->transform.t[1] = pos_y;
                child->transform.t[2] = pos_z;
                child->flags = 0x410;
                random = random_next();
                particle->lifetime = ((random * 8) >> 15) + 24;
                (void)object_append_child(object, child);
            }
            object->shape = (COLLISION_VIEW){&swarm_col.box.header, sizeof(swarm_col)};
            object->extent = 0x8000;
            channel = audio_find_voice();
            asset = object->resource;
            object->voice = channel;
            table = asset->sound_bank;
            (void)audio_start_voice_at_point(channel, table, 0, object->pos.v);
            count = game_flow.special_effect_count;
            game_flow.special_effect_count = count + 1;
            return 0;
        case 3:
            (void)col_resolve_contact(object, contact);
            resolved = &contact->result;
            matrix_transform_long(&object->transform.sdk, resolved->point.v, hit_point.v);
            (void)effect_spawn_at(hit_point.v, 23);
            component = (uint16)resolved->world_n.vx;
            velocity = projectile->velocity.v[0];
            projectile->velocity.v[0] = velocity + (sint16)component / 2;
            component = (uint16)resolved->world_n.vy;
            velocity = projectile->velocity.v[1];
            projectile->velocity.v[1] = velocity + (sint16)component / 2;
            component = (uint16)resolved->world_n.vz;
            velocity = projectile->velocity.v[2];
            projectile->velocity.v[2] = velocity + (sint16)component / 2;
            target = contact->object;
            if (target->kind != 2)
                return 0;
            vehicle = (VEHICLE *)target;
            vehicle->rigid.velocity.v[0] = vehicle->rigid.velocity.v[0] >> 2;
            height_word = object_ground_height(target, target->pos.v, NULL, NULL);
            cur_y = target->transform.t[1];
            limit = height_word - 61440;
            if (limit < cur_y)
                vehicle->rigid.velocity.v[1] = 0xFFFA0A80;
            vehicle->rigid.velocity.v[2] = vehicle->rigid.velocity.v[2] >> 2;
            voice = audio_find_voice();
            table = audio_playback.main_bank;
            (void)audio_start_voice_at_point(voice, table, 62, object->pos.v);
            cur_y = target->id;
            if (cur_y < 0)
                (void)input_rumble_set_frames(~cur_y, 8);
            flags = object->flags;
            if ((flags & 0x10000) != 0)
                return 0;
            object->flags = flags | 0x10000;
            projectile->timer[1] = 240;
            return 0;
        case 4:
            count = game_flow.special_effect_count;
            game_flow.special_effect_count = count - 1;
            return 0;
        case 9:
            target = projectile->target.object;
            if (target == (event != NULL ? event->val.object : NULL))
            {
                object_ref_set(&projectile->target, object, projectile->owned.owner.object);
            }
            return 0;
        case 255:
            return 0;
        default:
            game_fatal("Invalid swarm mode");
    }
}

static const OBJECT_HANDLER swarm_handler = {swarm_callback};

static uint32 weapon_swarm_callback(OBJECT *weapon, uint32 mode, const OBJECT_EVENT *event)
{
    VEHICLE *owner;
    PROJECTILE *projectile;
    OBJECT *effect, *shot, *tracked, *child;
    RESOURCE *asset;
    const OBJECT_HANDLER *callback;
    const SOUND_BANK *table;
    VECTOR3 src_pos, dst_pos;
    uint32 velocity;
    uint32 flags, voice, count;
    sint32 distance;
    static const uint8 dispatch[15] = {0, 1, 255, 255, 255, 5, 255, 255, 255, 255, 255, 11, 12, 13, 14};
    FUNCTION_MARKER(0x800378D0, "SLUS_005.10");
    if (mode >= 15)
        return 0;
    mode = dispatch[mode];
    switch (mode)
    {
        case 0:
            (void)weapon_update_mount(weapon, event == NULL || (event->val_kind == OBJECT_EVENT_OBJECT ? event->val.object == NULL : event->val.scalar <= 0x80000000u));
            return 0;
        case 13:
            return 6;
        case 11:
            owner = (VEHICLE *)event->val.object;
            effect = object_create_hierarchy(resource_library[14u], 2, &object_base_type, 8);
            projectile = projectile_create(&owner->rigid.object, weapon, 0xFFFFFFFF, effect);
            shot = &projectile->owned.object;
            shot->flags = 0x01800084;
            asset = weapon->resource;
            shot->handler = &swarm_handler;
            shot->health = 5;
            shot->resource = asset;
            velocity = (uint32)owner->rigid.velocity.v[0] << 5;
            projectile->velocity.v[0] = (sint32)velocity >> 12;
            velocity = (uint32)owner->rigid.velocity.v[1] << 5;
            projectile->velocity.v[1] = (sint32)velocity >> 12;
            velocity = (uint32)owner->rigid.velocity.v[2] << 5;
            projectile->velocity.v[2] = (sint32)velocity >> 12;
            velocity = projectile->velocity.v[1];
            projectile->velocity.v[1] = velocity - 128;
            tracked = owner->target.object;
            if (tracked == 0)
                tracked = &owner->rigid.object;
            object_ref_set(&projectile->target, shot, tracked);
            projectile->timer[1] = 600;
            (void)object_register(shot);
            callback = shot->handler;
            if (callback != NULL)
                (void)object_event(callback, shot, 1, NULL);
            flags = effect->flags;
            effect->handler = &object_animation_release_handler;
            effect->flags = flags | 0x10;
            (void)effect_flash_at(shot->pos.v, 0x08008080);
            voice = audio_find_voice();
            asset = weapon->resource;
            table = asset->sound_bank;
            (void)audio_start_effect(voice, table, 1);
            voice = audio_find_voice();
            table = audio_playback.main_bank;
            audio_play_at_point(voice, table, 20, shot->pos.v);
            child = weapon->child;
            (void)object_restart_animation(child);
            if ((owner->rigid.object.flags & 4) == 0)
                (void)object_enable_animation(weapon);
            count = weapon->health - 1;
            weapon->health = count;
            if ((count & 0xFFFF) == 0)
                (void)vehicle_remove_equipped_weapon(weapon);
            return 600;
        case 5:
            child = weapon->child;
            child->animation = (RESOURCE_DATA){0};
            (void)object_disable_animation(weapon);
            return 0;
        case 12:
            owner = (VEHICLE *)event->val.object;
            if (game_flow.special_effect_count != 0)
                return 0;
            tracked = owner->target.object;
            XASSERT(tracked != NULL);
            src_pos = owner->rigid.object.pos;
            dst_pos = tracked->pos;
            distance = vector_distance(&src_pos, &dst_pos);
            return distance > 0x96000 && distance <= 0x1F3FFF;
        case 14:
            return 0x801F;
        case 1:
            child = weapon->child;
            child->handler = &object_forward_parent_handler;
            flags = weapon->flags;
            weapon->health = 3;
            weapon->state = 6;
            weapon->flags = flags | 0x4000;
            return 0;
        case 255:
            return 0;
        default:
            game_fatal("Invalid swarm weapon mode");
    }
}

const OBJECT_HANDLER weapon_special_9_handler = {weapon_swarm_callback};
