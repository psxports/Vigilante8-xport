#include <string.h>

#include "game.h"
#include "weapon.h"

static sint32 pinball_visual_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object;
    uint16 next;
    FUNCTION_MARKER(0x8003BDE0, "SLUS_005.10");
    if (mode == 0)
    {
        if (projectile->timer[1] != 0)
        {
            next = projectile->timer[1] - 1;
            projectile->timer[1] = next;
            if (next == 0)
            {
                object->flags &= 0xFFFFFFFD;
                object_enable_anim(object);
            }
            return 0;
        }
        object->matrix.t[0] += projectile->vel.x;
        object->matrix.t[1] += projectile->vel.y;
        object->matrix.t[2] += projectile->vel.z;
        return 0;
    }
    if (mode == 5)
    {
        object_remove_registered(object);
        return -1;
    }
    return 0;
}

const OBJECT_HANDLER pinball_visual_handler = {pinball_visual_callback};

static sint32 pinball_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    PROJECTILE *projectile = (PROJECTILE *)object;
    OBJECT *other;
    COLLISION_CONTACT *contact = event != NULL ? event->contact : NULL;
    COLLISION_RESULT *resolved;
    VECTOR3 src_pos, dst_pos;
    uint32 timer, vel, raw;
    uint32 voice;
    const RESOURCE *res;
    const SOUND_BANK *bank;
    uint32 volume;
    sint32 product;
    uint32 dot;
    uint32 i;
    SVECTOR3 n;
    sint32 desired;
    sint32 vertical;
    sint32 height;
    sint32 correction;
    sint32 impact;
    VECTOR3 impulse;
    sint32 kind;
    FUNCTION_MARKER(0x8003B8D4, "SLUS_005.10");
    switch (mode)
    {
        case 0:
            timer = projectile->timer[1] - 1;
            projectile->timer[1] = timer;
            if (projectile->timer[1] < 0)
            {
                if ((sint16)timer < -120)
                {
                    object_remove_registered(object);
                    game_flow.special_effect_count -= 1;
                    return -1;
                }
                n.x = 0;
                n.y = -4096;
                n.z = 0;
            }
            else
            {
                other = projectile->target.object;
                if (other != NULL)
                {
                    src_pos = object->pos;
                    dst_pos = other->pos;
                    vector_dir(&n, &src_pos, &dst_pos);
                }
                else
                {
                    n.x = 0;
                    n.y = 0;
                    n.z = 0;
                }
            }
            desired = projectile->vel.x + n.x / 16 - projectile->vel.x / 128;
            if (desired < -15258)
                desired = -15258;
            else if (desired > 18310)
                desired = 18310;
            projectile->vel.x = desired;
            vertical = projectile->vel.y + n.y / 16 - projectile->vel.y / 128;
            height = object_ground_height(object, object->pos.v, NULL, NULL);
            correction = (height - (object->pos.y + 10240)) / 16;
            if (correction >= 0)
                correction = 0;
            desired = vertical + correction;
            if (desired < -3051)
                desired = -3051;
            else if (desired > 18310)
                desired = 18310;
            projectile->vel.y = desired;
            desired = projectile->vel.z + n.z / 16 - projectile->vel.z / 128;
            if (desired < -15258)
                desired = -15258;
            else if (desired > 18310)
                desired = 18310;
            projectile->vel.z = desired;
            object->pos.x += projectile->vel.x;
            object->pos.y += projectile->vel.y;
            object->pos.z += projectile->vel.z;
            object->rot.y += 136;
            if (event != NULL && event->val.scalar != 0)
            {
                object_update_matrix(object);
                volume = audio_loop_volume(object->matrix.t);
                audio_set_voice_volume(object->voice, volume, volume);
                raw = object->flags & 0xFFFE7FFF;
                if ((object->flags & 0x10000) != 0)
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
            vel = projectile->vel.x;
            dot = vel * resolved->world_n.vx;
            dot += projectile->vel.y * (uint32)resolved->world_n.vy;
            dot += projectile->vel.z * (uint32)resolved->world_n.vz;
            impact = (sint32)dot / 2048;
            if (impact >= 0)
                return 0;
            if (other->kind == 2)
            {
                impulse.x = vel << 4;
                impulse.y = projectile->vel.y * 16;
                impulse.z = projectile->vel.z * 16;
                object_apply_force(&((VEHICLE *)other)->rigid, impulse.v, object->pos.v);
                if ((object->flags & 0x8000) == 0)
                {
                    voice = audio_find_voice();
                    bank = audio_playback.main_bank;
                    audio_play_at_point(voice, bank, 5, object->pos.v);
                    effect_spawn_at(object->pos.v, 45);
                    effect_flash_at(object->pos.v, 0x08404040);
                    kind = other->id;
                    if (kind < 0)
                        input_rumble_set_decay(~kind, 192, 0, 64);
                }
                object->flags |= 0x18000;
            }
            for (i = 0; i < 3; ++i)
            {
                product = impact * (uint32)(i == 0 ? resolved->world_n.vx : (i == 1 ? resolved->world_n.vy : resolved->world_n.vz));
                vel = projectile->vel.v[i];
                projectile->vel.v[i] = vel - product / 4096;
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
            res = object->res;
            object->voice = voice;
            bank = res->sound_bank;
            audio_start_voice(((sint8)voice), bank, 0, 0, voice << 24);
            return 0;
        case 4:
            audio_stop_voice(object->voice, 0x8003BDB0);
            return 0;
        default:
            return 0;
    }
}

const OBJECT_HANDLER pinball_handler = {pinball_callback};

static sint32 weapon_pinball_callback(OBJECT *weapon, uint32 mode, const OBJECT_EVENT *event)
{
    VEHICLE *owner;
    PROJECTILE *projectile;
    OBJECT *child, *followed, *effect;
    const OBJECT_TEMPLATE *desc;
    const SOUND_BANK *table;
    VECTOR3 src_pos, dst_pos;
    uint32 damage;
    uint32 i;
    uint32 timer;
    uint32 voice;
    uint32 count;
    uint32 trig_phase;
    uint32 dir;
    MATRIX world;
    FUNCTION_MARKER(0x8003BEA8, "SLUS_005.10");
    switch (mode)
    {
        case 0:
            if (weapon_update_mount(weapon, event == NULL || (event->val_kind == OBJECT_EVENT_OBJECT ? event->val.object == NULL : event->val.scalar <= 0x80000000)) != 0)
            {
                child = weapon->child;
                child->rot.y += 34;
                object_update_matrix(weapon->child);
            }
            return 0;
        case 13:
            return 6;
        case 11:
            owner = (VEHICLE *)event->val.object;
            followed = owner->target.object;
            if (followed == 0)
                followed = &owner->rigid.object;
            desc = object_find_template(weapon->child, 0x8000);
            damage = followed->id < 0 ? 7 : 4;
            child = weapon->child;
            memset(&world, 0, sizeof(world));
            object_compose_template_matrix(&world, child, desc, NULL);
            timer = 1;
            for (i = 0; i < 4; ++i)
            {
                effect = object_create_hierarchy(weapon->res, 61, &projectile_type, 8);
                projectile = (PROJECTILE *)effect;
                effect->kind = 4;
                effect->id = i;
                effect->flags = 0xA2;
                memmove(&effect->matrix, &world, sizeof(effect->matrix));
                child = effect->child;
                effect->handler = &pinball_visual_handler;
                child->handler = &object_forward_parent_handler;
                projectile->timer[1] = timer;
                projectile->vel.x = owner->rigid.vel.x / 128 + world.m[0][2];
                projectile->vel.y = owner->rigid.vel.y / 128 + world.m[1][2];
                timer += 8;
                projectile->vel.z = owner->rigid.vel.z / 128 + world.m[2][2];
                object_update_extent(effect);
                object_register(effect);
            }
            timer = 360;
            for (i = 0; i < 3; ++i)
            {
                effect = object_create_hierarchy(weapon->res, 60, &projectile_type, 8);
                projectile = (PROJECTILE *)effect;
                effect->kind = 7;
                effect->flags = 0x01800080;
                effect->pos.x = followed->pos.x;
                effect->pos.y = followed->pos.y - 786432;
                count = game_flow.special_effect_count;
                effect->handler = &pinball_handler;
                effect->counter = damage;
                effect->pos.z = followed->pos.z;
                trig_phase = (i << 12) / 3 & 0xFFF;
                projectile->vel.y = 0;
                projectile->vel.x = ((sint16)rcos(trig_phase));
                dir = (sint16)rsin(trig_phase);
                game_flow.special_effect_count = count + 1;
                projectile->timer[1] = timer;
                timer += 60;
                object_ref_set(&projectile->owned.owner, effect, &owner->rigid.object);
#if USE_NET
                object_inherit_credit(effect, &owner->rigid.object);
#endif
                object_ref_set(&projectile->target, effect, followed);
                projectile->vel.z = dir;
                object_activate(effect);
            }
            voice = audio_find_voice();
            table = weapon->res->sound_bank;
            audio_vehicle_effect(owner, voice, table, 2);
            voice = audio_find_voice();
            table = weapon->res->sound_bank;
            audio_start_voice_at_point(voice, table, 1, world.t);
            weapon->counter -= 1;
            if (weapon->counter == 0)
                vehicle_remove_equipped_weapon(weapon);
            return 720;
        case 12:
            owner = (VEHICLE *)event->val.object;
            if (game_flow.special_effect_count != 0 || (weapon->flags & 1) != 0)
                return 0;
            followed = owner->target.object;
            XASSERT(followed != NULL);
            src_pos = owner->rigid.object.pos;
            dst_pos = followed->pos;
            return (sint32)vector_distance(&src_pos, &dst_pos) > 409600;
        case 14:
            return 0x801F;
        case 1:
            weapon->counter = 3;
            weapon->state = 6;
            return 0;
        default:
            return 0;
    }
}

const OBJECT_HANDLER weapon_special_4_handler = {weapon_pinball_callback};
