#include <string.h>

#include "game.h"
#include "weapon.h"

typedef struct SWARM_PARTICLE
{
    OBJECT object;
    uint8 lifetime;
    VECTOR3 vel;
} SWARM_PARTICLE;

static const OBJECT_TYPE swarm_particle_type = {sizeof(SWARM_PARTICLE), NULL};

static const struct
{
    COLLISION_BOX box;
    COLLISION_SHAPE end;
} swarm_col = {
    {{1, 0}, {{-16384, -16384, -16384}, {16384, 16384, 16384}}},
    {0,      0                                                }
};

static sint32 swarm_particle_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    SWARM_PARTICLE *particle = (SWARM_PARTICLE *)object;
    FUNCTION_MARKER(0x800372B0, "SLUS_005.10");
    if (mode != 0)
        return 0;
    object->matrix.t[0] += particle->vel.x;
    object->matrix.t[1] += particle->vel.y;
    object->matrix.t[2] += particle->vel.z;
    --particle->lifetime;
    if (particle->lifetime != 0)
        return 0;
    object_remove_registered(object);
    return -1;
}

static const OBJECT_HANDLER swarm_particle_handler = {swarm_particle_callback};

static sint32 swarm_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object;
    SWARM_PARTICLE *particle;
    OBJECT *child, *target;
    VEHICLE *vehicle;
    const SOUND_BANK *table;
    COLLISION_CONTACT *contact = event != NULL ? event->contact : NULL;
    COLLISION_RESULT *resolved;
    uint32 height_word;
    sint32 limit;
    uint32 volume;
    uint32 timer;
    uint32 count, voice;
    VECTOR3 hit_point;
    sint32 bounded, cur_y;
    sint8 channel;
    FUNCTION_MARKER(0x8003733C, "SLUS_005.10");
    switch (mode)
    {
        case 0:
            object->pos.x += projectile->vel.x;
            object->pos.y += projectile->vel.y;
            object->pos.z += projectile->vel.z;
            height_word = terrain_height_at(object->pos.x, object->pos.z);
            limit = height_word - object->extent;
            if (limit < object->pos.y)
                object->pos.y = limit;
            object->rot.y += 136;
            object->rot.x += 91;
            if (event != NULL && event->val.scalar != 0)
            {
                object_update_matrix(object);
                volume = audio_pos_volume(object->matrix.t);
                audio_set_voice_volume(object->voice, volume, volume);
            }
            target = projectile->target.object;
            if (target != NULL)
            {
                bounded = projectile->vel.x + (target->pos.x - object->pos.x) / 256;
                if (bounded < -5035)
                    bounded = -5035;
                else if (bounded > 5035)
                    bounded = 5035;
                projectile->vel.x = bounded;
                bounded = projectile->vel.y + (projectile->target.object->pos.y - object->pos.y) / 256;
                if (bounded < -5035)
                    bounded = -5035;
                else if (bounded > 5035)
                    bounded = 5035;
                projectile->vel.y = bounded;
                bounded = projectile->vel.z + (projectile->target.object->pos.z - object->pos.z) / 256;
                if (bounded < -5035)
                    bounded = -5035;
                else if (bounded > 5035)
                    bounded = 5035;
                projectile->vel.z = bounded;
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
                object_detach(child);
                child->pos.x += object->pos.x;
                child->pos.y += object->pos.y;
                child->pos.z += object->pos.z;
                child->handler = &swarm_particle_handler;
                child->flags |= 0x84;
                particle->vel.x = (random_next() >> 5) - 512;
                particle->vel.y = 0 - ((random_next() >> 5) + 1024);
                particle->vel.z = (random_next() >> 5) - 512;
                particle->lifetime = 240;
                object_activate(child);
                projectile->timer[1] = 15;
                return 0;
            }
            audio_stop_voice(object->voice, 0);
            object_remove_registered(object);
            return -1;
        case 1:
            XASSERT(object->child == NULL);
            for (count = 0; count < 16; ++count)
            {
                child = object_create_hierarchy(object->res, 58, &swarm_particle_type, 8);
                particle = (SWARM_PARTICLE *)child;
                child->pos.x = random_next() * 2 - 32768;
                child->pos.y = random_next() * 2 - 32768;
                child->pos.z = random_next() * 2 - 32768;
                child->matrix.t[0] = child->pos.x;
                child->matrix.t[1] = child->pos.y;
                child->matrix.t[2] = child->pos.z;
                child->flags = 0x410;
                particle->lifetime = ((random_next() * 8) >> 15) + 24;
                object_append_child(object, child);
            }
            object->shape = (COLLISION_VIEW){&swarm_col.box.header, sizeof(swarm_col)};
            object->extent = 0x8000;
            channel = audio_find_voice();
            object->voice = channel;
            table = object->res->sound_bank;
            audio_start_voice_at_point(channel, table, 0, object->pos.v);
            game_flow.special_effect_count += 1;
            return 0;
        case 3:
            col_resolve_contact(object, contact);
            resolved = &contact->result;
            matrix_transform_long(&object->matrix, resolved->point.v, hit_point.v);
            effect_spawn_at(hit_point.v, 23);
            projectile->vel.x += (sint16)((uint16)resolved->world_n.vx) / 2;
            projectile->vel.y += (sint16)((uint16)resolved->world_n.vy) / 2;
            projectile->vel.z += (sint16)((uint16)resolved->world_n.vz) / 2;
            target = contact->object;
            if (target->kind != 2)
                return 0;
            vehicle = (VEHICLE *)target;
            vehicle->rigid.vel.x >>= 2;
            height_word = object_ground_height(target, target->pos.v, NULL, NULL);
            if ((sint32)(height_word - 61440) < target->matrix.t[1])
                vehicle->rigid.vel.y = 0xFFFA0A80;
            vehicle->rigid.vel.z >>= 2;
            voice = audio_find_voice();
            table = audio_playback.main_bank;
            audio_start_voice_at_point(voice, table, 62, object->pos.v);
            cur_y = target->id;
            if (cur_y < 0)
                input_rumble_set_frames(~cur_y, 8);
            if ((object->flags & 0x10000) != 0)
                return 0;
            object->flags |= 0x10000;
            projectile->timer[1] = 240;
            return 0;
        case 4:
            game_flow.special_effect_count -= 1;
            return 0;
        case 9:
            target = projectile->target.object;
            if (target == (event != NULL ? event->val.object : NULL))
            {
                object_ref_set(&projectile->target, object, projectile->owned.owner.object);
            }
            return 0;
        default:
            return 0;
    }
}

static const OBJECT_HANDLER swarm_handler = {swarm_callback};

static sint32 weapon_swarm_callback(OBJECT *weapon, uint32 mode, const OBJECT_EVENT *event)
{
    VEHICLE *owner;
    PROJECTILE *projectile;
    OBJECT *effect, *shot, *tracked, *child;
    const OBJECT_HANDLER *callback;
    const SOUND_BANK *table;
    VECTOR3 src_pos, dst_pos;
    uint32 voice;
    sint32 distance;
    FUNCTION_MARKER(0x800378D0, "SLUS_005.10");
    switch (mode)
    {
        case 0:
            weapon_update_mount(weapon, event == NULL || (event->val_kind == OBJECT_EVENT_OBJECT ? event->val.object == NULL : event->val.scalar <= 0x80000000));
            return 0;
        case 13:
            return 6;
        case 11:
            owner = (VEHICLE *)event->val.object;
            effect = object_create_hierarchy(res_library[14], 2, &object_base_type, 8);
            projectile = projectile_create(&owner->rigid.object, weapon, 0xFFFFFFFF, effect);
            shot = &projectile->owned.object;
            shot->flags = 0x01800084;
            shot->handler = &swarm_handler;
            shot->counter = 5;
            shot->res = weapon->res;
            projectile->vel.x = (owner->rigid.vel.x * 32) >> 12;
            projectile->vel.y = (owner->rigid.vel.y * 32) >> 12;
            projectile->vel.z = (owner->rigid.vel.z * 32) >> 12;
            projectile->vel.y -= 128;
            tracked = owner->target.object;
            if (tracked == 0)
                tracked = &owner->rigid.object;
            object_ref_set(&projectile->target, shot, tracked);
            projectile->timer[1] = 600;
            object_register(shot);
            callback = shot->handler;
            if (callback != NULL)
                object_event(callback, shot, 1, NULL);
            effect->handler = &object_anim_release_handler;
            effect->flags |= 0x10;
            effect_flash_at(shot->pos.v, 0x08008080);
            voice = audio_find_voice();
            table = weapon->res->sound_bank;
            audio_start_effect(voice, table, 1);
            voice = audio_find_voice();
            table = audio_playback.main_bank;
            audio_play_at_point(voice, table, 20, shot->pos.v);
            object_restart_anim(weapon->child);
            if ((owner->rigid.object.flags & 4) == 0)
                object_enable_anim(weapon);
            --weapon->counter;
            if (weapon->counter == 0)
                vehicle_remove_equipped_weapon(weapon);
            return 600;
        case 5:
            child = weapon->child;
            child->anim = (RESOURCE_DATA){0};
            object_disable_anim(weapon);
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
            weapon->counter = 3;
            weapon->state = 6;
            weapon->flags |= 0x4000;
            return 0;
        default:
            return 0;
    }
}

const OBJECT_HANDLER weapon_special_9_handler = {weapon_swarm_callback};
