#include "game.h"
#include "vehicle.h"
#include "online_game.h"

static sint32 vehicle_wreck_countdown_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event);
static sint32 vehicle_shield_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event);
static void vehicle_start_wreck_countdown(VEHICLE *object);
const OBJECT_HANDLER wreck_countdown_handler = {vehicle_wreck_countdown_callback};
const OBJECT_HANDLER shield_handler = {vehicle_shield_callback};

uint32 vehicle_apply_damage(VEHICLE *object, sint32 damage, const sint32 *point, uint32 mode)
{
    const COLLISION_BOUNDS *shape;
    uint32 idx;
    uint32 health;
    OBJECT *part;
    sint32 remaining;
    FUNCTION_MARKER(0x8002C6FC, "SLUS_005.10");
    shape = &((const COLLISION_BOX *)object->rigid.object.shape.recs)->bounds;
    if (shape->upper.z / 2 < point[2])
        idx = 0;
    else
        idx = point[2] < shape->lower.z / 2 ? 2 : 1;
    health = object->rigid.object.counter;
    if (damage >= 0 || health == 0 || (match_state.cheats & 8) != 0 && object->rigid.object.id < 0)
        return 0;
    remaining = health + damage;
    if (object->variant == 12)
    {
        if (remaining > 0 || mode == 0)
        {
            object->rigid.object.counter = remaining > 0 ? remaining : 1;
            return 0;
        }
    }
    else
    {
        if (object->nodes[idx] == 0)
            return 0;
        for (;;)
        {
            part = object->nodes[idx];
            remaining = (uint32)part->counter + damage;
            if ((sint32)((uint32)part->counter * (uint32)part->state + (health >> 1)) / (sint32)health != (sint32)(remaining * (uint32)part->state + (health >> 1)) / (sint32)health)
                object_advance_damage_stage(part);
            if (remaining >= 0)
            {
                part->counter = remaining;
                return 0;
            }
            part->counter = 0;
            damage = remaining;
            idx = idx == 1 ? ((object->nodes[0] != NULL ? object->nodes[0]->counter : 0) == 0 ? 2 : 0) : 1;
            if ((object->nodes[0] != NULL ? object->nodes[0]->counter : 0) == 0 && (object->nodes[1] != NULL ? object->nodes[1]->counter : 0) == 0 && (object->nodes[2] != NULL ? object->nodes[2]->counter : 0) == 0)
            {
                if (mode == 0)
                    return 0;
                break;
            }
            if (object->nodes[idx] == 0)
                return 0;
        }
    }
    if (remaining < -20)
    {
        vehicle_announce_destroyed(object);
        return 1;
    }
    vehicle_start_wreck_countdown(object);
    return 0;
}

uint32 vehicle_damage_from(VEHICLE *object, sint32 damage, const sint32 *point, uint32 mode, const OBJECT *source)
{
#if USE_NET
    uint32 health = object->rigid.object.counter;
#endif
    uint32 result = vehicle_apply_damage(object, damage, point, mode);
#if USE_NET
    if (online_game_active() && health && !object->rigid.object.counter)
        online_game_hit(object, source);
#endif
    return result;
}

uint32 vehicle_hit_from(VEHICLE *object, sint32 damage, const sint32 *point, uint32 mode, const OBJECT *source)
{
    if (object->timer[VEHICLE_TIMER_VULNERABILITY] == 0)
        return vehicle_damage_from(object, damage, point, mode, source);
    vehicle_show_shield(object);
    return 0;
}

uint32 vehicle_apply_damage_if_vulnerable(VEHICLE *object, sint32 damage, const sint32 *point, uint32 mode)
{
    FUNCTION_MARKER(0x8002C958, "SLUS_005.10");
    if (object->timer[VEHICLE_TIMER_VULNERABILITY] == 0)
        return vehicle_apply_damage(object, damage, point, mode);
    vehicle_show_shield(object);
    return 0;
}

static sint32 vehicle_wreck_countdown_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    VEHICLE *object = (VEHICLE *)base;
    uint32 volume;
    FUNCTION_MARKER(0x8002BDD0, "SLUS_005.10");
    if (mode == 0)
    {
        if (object->variant == 12)
            saucer_step_physics(object);
        else
            vehicle_update_physics(object);
        volume = audio_pos_volume(base->matrix.t);
        audio_set_voice_volume(base->voice, volume, volume);
    }
    else if (mode == 2)
        vehicle_announce_destroyed(object);
    else if (mode == 3)
        return vehicle_handle_col(object, event->contact);
    return 0;
}

static void vehicle_start_wreck_countdown(VEHICLE *object)
{
    uint8 message[64];
    uint32 voice;
    OBJECT *base = &object->rigid.object, *effect;
    const OBJECT_TEMPLATE *desc;
    const SOUND_BANK *bank;
    const uint8 *name;
    sint32 channel;
    FUNCTION_MARKER(0x8002BE84, "SLUS_005.10");
    object_schedule(base, 300);
    base->handler = &wreck_countdown_handler;
    base->counter = 0;
#if USE_NET
    if (online_game_active())
        online_game_untarget(object);
#endif
    object->controls.throttle = 0;
    object->controls.gear = 0;
    audio_stop_voice(object->aux_voice, 0);
    channel = base->voice;
    if (channel == 0)
    {
        voice = audio_find_voice();
        base->voice = voice;
        channel = (sint8)(uint8)voice;
    }
    bank = audio_playback.main_bank;
    audio_play_at_point(channel, bank, 34, base->matrix.t);
    if (base->id > 0 || (sint8)match_state.mode == 3)
    {
        name = object_disp_name(object);
        game_format_string(message, sizeof(message), RESULT_TEXT_WRECKED, name);
        hud_message_center((base->id > 0 ? 0 : (uint32)(base->id + 3)), (const char *)message);
    }
    effect = spiral_emitter_create(res_library[14], 6, effect_origin.v);
    effect->flags |= 0x20000;
    desc = object_find_template(base, 0x8101);
    XASSERT(desc != NULL);
    object_attach_template(base, desc, effect);
    object_enable_updates(effect);
    object_enable_anim(effect);
}

void vehicle_show_shield(VEHICLE *object)
{
    OBJECT *base = &object->rigid.object, *child;
    const COLLISION_BOUNDS *box;
    RESOURCE *asset;
    const SOUND_BANK *table;
    sint32 lower;
    sint32 upper;
    uint32 flags;
    uint32 voice;
    FUNCTION_MARKER(0x8002C018, "SLUS_005.10");
    if ((base->flags & 0x20000) != 0)
    {
        child = base->child;
        while (child != NULL)
        {
            if (child->tpl == 38)
            {
                if (child->res == res_library[15])
                {
                    object_restart_anim(child);
                    return;
                }
            }
            child = child->next;
        }
        return;
    }
    asset = res_library[15];
    box = &((const COLLISION_BOX *)base->shape.recs)->bounds;
    child = object_create_hierarchy(asset, 38, &object_base_type, 8);
    child->handler = &shield_handler;
    child->matrix.t[0] = (box->lower.x + box->upper.x) / 2;
    child->matrix.t[1] = box->upper.y;
    lower = box->lower.z;
    upper = box->upper.z;
    child->matrix.m[2][1] = 0;
    child->matrix.m[2][0] = 0;
    child->matrix.m[1][2] = 0;
    child->matrix.m[1][0] = 0;
    child->matrix.m[0][2] = 0;
    child->matrix.m[0][1] = 0;
    child->matrix.t[2] = (lower + upper) / 2;
    child->matrix.m[0][0] = (box->upper.x - box->lower.x) / 8;
    child->matrix.m[1][1] = (box->upper.y - box->lower.y) / 4;
    child->matrix.m[2][2] = (box->upper.z - box->lower.z) / 8;
    object_prepend_child(base, child);
    flags = base->flags | 0x20000;
    base->flags = flags;
    if ((flags & 4) == 0)
        object_enable_anim(child);
    voice = audio_find_voice();
    table = audio_playback.main_bank;
    audio_play_voice(voice, table, 45, audio_pos_volume(base->matrix.t));
}

static sint32 vehicle_shield_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *parent;
    FUNCTION_MARKER(0x8002BFB8, "SLUS_005.10");
    if (mode != 5)
        return 0;
    parent = object_parent(object);
    XASSERT(parent != NULL);
    parent->flags &= 0xFFFDFFFF;
    object_detach(object);
    object_free_active_tree(object);
    return -1;
}

uint32 vehicle_stun(VEHICLE *object)
{
    uint32 flags, allocated;
    const SOUND_BANK *table;
    sint32 voice, identifier;
    FUNCTION_MARKER(0x8002C4BC, "SLUS_005.10");
    flags = object->rigid.object.flags;
    if ((flags & 0x08000000) != 0)
        return 12;
    if (object->variant == 12)
        return flags | 0x08000000;
    object->rigid.object.flags = flags | 0x08000000;
    voice = object->rigid.object.voice;
    object->controls.ai_sound_timer = ((random_next() * 180) >> 15) + 180;
    object->controls.throttle = 0xFF88;
    if (voice == 0)
        voice = audio_find_voice();
    table = audio_playback.main_bank;
    audio_play_at_point(voice, table, 32, object->rigid.object.matrix.t);
    identifier = object->rigid.object.id;
    if (identifier < 0)
    {
        object->rigid.object.voice = 0;
        return identifier;
    }
    allocated = audio_find_voice();
    object->rigid.object.voice = allocated;
    table = audio_playback.main_bank;
    return audio_start_voice(((sint8)allocated), table, 33, 0, allocated << 24);
}
