#include <string.h>

#include "game.h"
#include "weapon.h"

static uint32 pinball_visual_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object;
    sint32 signed_count;
    uint32 count, x, y, z, dx, dy, dz;
    uint16 next;
    FUNCTION_MARKER(0x8003BDE0, "SLUS_005.10");
    if (mode == 0)
    {
        signed_count = (sint16)projectile->timer[1];
        count = projectile->timer[1];
        if (signed_count != 0)
        {
            next = count - 1;
            projectile->timer[1] = next;
            if (next == 0)
            {
                object->flags = object->flags & 0xFFFFFFFD;
                object_enable_animation(object);
            }
            return 0;
        }
        x = object->transform.t[0];
        dx = projectile->velocity.v[0];
        object->transform.t[0] = x + dx;
        y = object->transform.t[1];
        dy = projectile->velocity.v[1];
        z = object->transform.t[2];
        object->transform.t[1] = y + dy;
        dz = projectile->velocity.v[2];
        object->transform.t[2] = z + dz;
        return 0;
    }
    if (mode == 5)
    {
        object_remove_registered(object);
        return 0xFFFFFFFF;
    }
    return 0;
}

static const OBJECT_HANDLER pinball_visual_handler = {pinball_visual_callback};

static uint32 pinball_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object;
    OBJECT *other;
    VEHICLE *vehicle;
    COLLISION_CONTACT *contact = event != NULL ? event->contact : NULL;
    COLLISION_RESULT *resolved;
    VECTOR3 src_pos, dst_pos;
    uint32 timer, velocity, raw, x, y, z, count, flags;
    uint32 voice;
    const RESOURCE *resource;
    const SOUND_BANK *bank;
    uint32 volume;
    uint32 n_word;
    sint32 product;
    uint32 dot;
    uint32 i;
    VECTOR3_SHORT n;
    sint32 desired;
    sint32 vertical;
    sint32 height;
    sint32 correction;
    sint32 impact;
    VECTOR3 impulse;
    sint32 kind;
    static const uint8 dispatch[10] = {0, 1, 255, 3, 4, 255, 255, 255, 255, 9};
    FUNCTION_MARKER(0x8003B8D4, "SLUS_005.10");
    if (mode >= 10)
        return 0;
    mode = dispatch[mode];
    switch (mode)
    {
        case 0:
            timer = projectile->timer[1] - 1;
            projectile->timer[1] = timer;
            if ((sint16)timer < 0)
            {
                if ((sint16)timer < -120)
                {
                    object_remove_registered(object);
                    count = game_flow.special_effect_count;
                    game_flow.special_effect_count = count - 1;
                    return 0xFFFFFFFF;
                }
                n.v[0] = 0;
                n.v[1] = -4096;
                n.v[2] = 0;
            }
            else
            {
                other = projectile->target.object;
                if (other != NULL)
                {
                    src_pos = object->pos;
                    dst_pos = other->pos;
                    vector_dir(n.v, &src_pos, &dst_pos);
                }
                else
                {
                    n.v[0] = 0;
                    n.v[1] = 0;
                    n.v[2] = 0;
                }
            }
            velocity = projectile->velocity.v[0];
            desired = (velocity + (n.v[0] / 16) - ((sint32)velocity / 128));
            if (desired < -15258)
                desired = -15258;
            else if (desired > 18310)
                desired = 18310;
            projectile->velocity.v[0] = desired;
            velocity = projectile->velocity.v[1];
            vertical = (velocity + (n.v[1] / 16) - ((sint32)velocity / 128));
            height = object_ground_height(object, object->pos.v, NULL, NULL);
            y = object->pos.y;
            correction = (sint32)(height - (y + 10240)) / 16;
            if (correction >= 0)
                correction = 0;
            desired = (vertical + (uint32)correction);
            if (desired < -3051)
                desired = -3051;
            else if (desired > 18310)
                desired = 18310;
            projectile->velocity.v[1] = desired;
            velocity = projectile->velocity.v[2];
            desired = (velocity + (n.v[2] / 16) - ((sint32)velocity / 128));
            if (desired < -15258)
                desired = -15258;
            else if (desired > 18310)
                desired = 18310;
            x = object->pos.x;
            velocity = projectile->velocity.v[0];
            projectile->velocity.v[2] = desired;
            object->pos.x = x + velocity;
            y = object->pos.y;
            velocity = projectile->velocity.v[1];
            z = object->pos.z;
            object->pos.y = y + velocity;
            velocity = projectile->velocity.v[2];
            object->pos.z = z + velocity;
            raw = (uint16)object->rotation.y;
            object->rotation.y = raw + 136;
            if (event != NULL && event->val.scalar != 0)
            {
                object_update_matrix(object);
                volume = audio_loop_volume(object->transform.t);
                voice = (object->voice);
                audio_set_voice_volume(voice, volume, volume);
                flags = object->flags;
                raw = flags & 0xFFFE7FFF;
                if ((flags & 0x10000) != 0)
                    raw |= 0x8000;
                object->flags = raw;
            }
            return 0;
        case 3:
            other = contact->object;
            if (other->kind == 3)
                return 0;
            col_resolve_contact(object, contact);
            resolved = &contact->result;
            n_word = resolved->world_n.vx;
            velocity = projectile->velocity.v[0];
            dot = velocity * n_word;
            n_word = resolved->world_n.vy;
            raw = projectile->velocity.v[1];
            dot += raw * n_word;
            n_word = resolved->world_n.vz;
            raw = projectile->velocity.v[2];
            dot += raw * n_word;
            impact = (sint32)dot / 2048;
            if (impact >= 0)
                return 0;
            if (other->kind == 2)
            {
                impulse.v[0] = (velocity << 4);
                raw = projectile->velocity.v[1];
                impulse.v[1] = (raw << 4);
                raw = projectile->velocity.v[2];
                impulse.v[2] = (raw << 4);
                vehicle = (VEHICLE *)other;
                object_apply_force(&vehicle->rigid, impulse.v, object->pos.v);
                if ((object->flags & 0x8000) == 0)
                {
                    voice = audio_find_voice();
                    bank = audio_playback.main_bank;
                    audio_play_at_point(voice, bank, 5, object->pos.v);
                    effect_spawn_at(object->pos.v, 45);
                    effect_flash_at(object->pos.v, 0x08404040);
                    kind = other->id;
                    if (kind < 0)
                        input_rumble_set_decay(~(uint32)kind, 192, 0, 64);
                }
                flags = object->flags;
                object->flags = flags | 0x18000;
            }
            for (i = 0; i < 3; ++i)
            {
                n_word = (i == 0 ? resolved->world_n.vx : (i == 1 ? resolved->world_n.vy : resolved->world_n.vz));
                product = impact * n_word;
                velocity = projectile->velocity.v[i];
                projectile->velocity.v[i] = velocity - (product / 4096);
            }
            return 0;
        case 9:
            if (projectile->target.object == (event != NULL ? event->val.object : NULL))
            {
                object_ref_set(&projectile->target, object, projectile->owned.owner.object);
            }
            return 0;
        case 1:
            voice = audio_find_voice();
            resource = object->resource;
            object->voice = voice;
            bank = resource->sound_bank;
            audio_start_voice(((sint32)(sint8)voice), bank, 0, 0, voice << 24);
            return 0;
        case 4:
            voice = (object->voice);
            audio_stop_voice(voice, 0x8003BDB0);
            return 0;
        case 255:
            return 0;
        default:
            game_fatal("Invalid pinball mode");
    }
}

static const OBJECT_HANDLER pinball_handler = {pinball_callback};

static uint32 weapon_pinball_callback(OBJECT *weapon, uint32 mode, const OBJECT_EVENT *event)
{
    VEHICLE *owner;
    PROJECTILE *projectile;
    OBJECT *child, *followed, *effect;
    const OBJECT_TEMPLATE *desc;
    RESOURCE *asset;
    const SOUND_BANK *table;
    VECTOR3 src_pos, dst_pos;
    uint32 angle, damage;
    uint32 i;
    uint32 timer;
    sint32 velocity;
    uint32 voice;
    uint32 x, y, z, count, ammo, phase, trig_phase;
    uint32 dir;
    sint32 distance;
    MATRIX world;
    static const uint8 dispatch[15] = {0, 1, 255, 255, 255, 255, 255, 255, 255, 255, 255, 11, 12, 13, 14};
    FUNCTION_MARKER(0x8003BEA8, "SLUS_005.10");
    if (mode >= 15)
        return 0;
    mode = dispatch[mode];
    switch (mode)
    {
        case 0:
            if (weapon_update_mount(weapon, event == NULL || (event->val_kind == OBJECT_EVENT_OBJECT ? event->val.object == NULL : event->val.scalar <= 0x80000000u)) != 0)
            {
                child = weapon->child;
                angle = (uint16)child->rotation.y;
                child->rotation.y = angle + 34;
                child = weapon->child;
                object_update_matrix(child);
            }
            return 0;
        case 13:
            return 6;
        case 11:
            owner = (VEHICLE *)event->val.object;
            followed = owner->target.object;
            if (followed == 0)
                followed = &owner->rigid.object;
            child = weapon->child;
            desc = object_find_template(child, 0x8000);
            damage = followed->id < 0 ? 7 : 4;
            child = weapon->child;
            memset(&world, 0, sizeof(world));
            object_compose_template_matrix(&world, child, desc, NULL);
            timer = 1;
            for (i = 0; i < 4; ++i)
            {
                asset = weapon->resource;
                effect = object_create_hierarchy(asset, 61, &projectile_type, 8);
                projectile = (PROJECTILE *)effect;
                effect->kind = 4;
                effect->id = i;
                effect->flags = 0xA2;
                effect->transform.sdk = world;
                child = effect->child;
                effect->handler = &pinball_visual_handler;
                child->handler = &object_forward_parent_handler;
                projectile->timer[1] = timer;
                velocity = owner->rigid.velocity.v[0];
                projectile->velocity.v[0] = (velocity / 128) + (uint32)(sint32)world.m[0][2];
                velocity = owner->rigid.velocity.v[1];
                projectile->velocity.v[1] = (velocity / 128) + (uint32)(sint32)world.m[1][2];
                velocity = owner->rigid.velocity.v[2];
                timer += 8;
                projectile->velocity.v[2] = (velocity / 128) + (uint32)(sint32)world.m[2][2];
                object_update_extent(effect);
                object_register(effect);
            }
            timer = 360;
            for (i = 0; i < 3; ++i)
            {
                asset = weapon->resource;
                effect = object_create_hierarchy(asset, 60, &projectile_type, 8);
                projectile = (PROJECTILE *)effect;
                effect->kind = 7;
                effect->flags = 0x01800080;
                x = followed->pos.x;
                effect->pos.x = x;
                y = followed->pos.y;
                effect->pos.y = y - 786432;
                z = followed->pos.z;
                count = game_flow.special_effect_count;
                effect->handler = &pinball_handler;
                effect->health = damage;
                effect->pos.z = z;
                phase = ((i << 12) / 3) & 0xFFF;
                trig_phase = phase;
                dir = (sint16)rcos(trig_phase);
                projectile->velocity.v[1] = 0;
                projectile->velocity.v[0] = dir;
                dir = (sint16)rsin(trig_phase);
                game_flow.special_effect_count = count + 1;
                projectile->timer[1] = timer;
                timer += 60;
                object_ref_set(&projectile->owned.owner, effect, &owner->rigid.object);
                object_ref_set(&projectile->target, effect, followed);
                projectile->velocity.v[2] = dir;
                object_activate(effect);
            }
            voice = audio_find_voice();
            asset = weapon->resource;
            table = asset->sound_bank;
            audio_start_effect(voice, table, 2);
            voice = audio_find_voice();
            asset = weapon->resource;
            table = asset->sound_bank;
            audio_start_voice_at_point(voice, table, 1, world.t);
            ammo = weapon->health - 1;
            weapon->health = ammo;
            if ((uint16)ammo == 0)
                vehicle_remove_equipped_weapon(weapon);
            return 720;
        case 12:
            owner = (VEHICLE *)event->val.object;
            if (game_flow.special_effect_count != 0)
                return 0;
            if ((weapon->flags & 1) != 0)
                return 0;
            followed = owner->target.object;
            XASSERT(followed != NULL);
            src_pos = owner->rigid.object.pos;
            dst_pos = followed->pos;
            distance = vector_distance(&src_pos, &dst_pos);
            return distance > 409600;
        case 14:
            return 0x801F;
        case 1:
            weapon->health = 3;
            weapon->state = 6;
            return 0;
        case 255:
            return 0;
        default:
            game_fatal("Invalid pinball weapon mode");
    }
}

const OBJECT_HANDLER weapon_special_4_handler = {weapon_pinball_callback};
