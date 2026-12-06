#include "game.h"
#include "vehicle.h"

static uint32 vehicle_wreck_countdown_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event);
static uint32 vehicle_shield_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event);
static void vehicle_start_wreck_countdown(VEHICLE *object);
static const OBJECT_HANDLER wreck_countdown_handler = {vehicle_wreck_countdown_callback};
static const OBJECT_HANDLER shield_handler = {vehicle_shield_callback};

uint32 vehicle_apply_damage(VEHICLE *object, sint32 damage, const sint32 *point, uint32 mode)
{
    const COLLISION_BOUNDS *shape;
    uint32 idx;
    uint32 health;
    uint32 part_health;
    sint32 before;
    sint32 after;
    OBJECT *part;
    sint32 remaining;
    uint32 multiplier;
    sint32 upper;
    sint32 z;
    FUNCTION_MARKER(0x8002C6FC, "SLUS_005.10");
    shape = &((const COLLISION_BOX *)object->rigid.object.shape.recs)->bounds;
    upper = shape->upper.z;
    z = point[2];
    if (upper / 2 < z)
        idx = 0;
    else
        idx = z < shape->lower.z / 2 ? 2 : 1;
    health = object->rigid.object.health;
    if (damage >= 0 || health == 0)
        return 0;
    if ((match_state.cheats & 8) != 0 && object->rigid.object.id < 0)
        return 0;
    remaining = health + damage;
    if (object->variant == 12)
    {
        if (remaining > 0 || mode == 0)
        {
            object->rigid.object.health = remaining > 0 ? remaining : 1;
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
            part_health = part->health;
            multiplier = (sint8)part->state;
            before = part_health * multiplier + (health >> 1);
            remaining = part_health + damage;
            after = remaining * multiplier + (health >> 1);
            if (before / (sint32)health != after / (sint32)health)
                object_advance_damage_stage(part);
            if (remaining >= 0)
            {
                part->health = remaining;
                return 0;
            }
            part->health = 0;
            damage = remaining;
            idx = idx == 1 ? ((object->nodes[0] != NULL ? object->nodes[0]->health : 0) == 0 ? 2 : 0) : 1;
            if ((object->nodes[0] != NULL ? object->nodes[0]->health : 0) == 0 && (object->nodes[1] != NULL ? object->nodes[1]->health : 0) == 0 && (object->nodes[2] != NULL ? object->nodes[2]->health : 0) == 0)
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

uint32 vehicle_apply_damage_if_vulnerable(VEHICLE *object, sint32 damage, const sint32 *point, uint32 mode)
{
    FUNCTION_MARKER(0x8002C958u, "SLUS_005.10");
    if (object->timer[VEHICLE_TIMER_VULNERABILITY] == 0u)
        return vehicle_apply_damage(object, damage, point, mode);
    vehicle_show_shield(object);
    return 0u;
}

static uint32 vehicle_wreck_countdown_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    VEHICLE *object = (VEHICLE *)base;
    uint32 volume;
    uint32 voice;
    FUNCTION_MARKER(0x8002BDD0, "SLUS_005.10");
    if (mode == 0)
    {
        if (object->variant == 12)
            saucer_step_physics(object);
        else
            vehicle_update_physics(object);
        volume = audio_pos_volume(base->transform.t);
        voice = base->voice;
        audio_set_voice_volume(voice, volume, volume);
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
    uint32 voice, player;
    OBJECT *base = &object->rigid.object, *effect;
    const OBJECT_TEMPLATE *desc;
    const SOUND_BANK *bank;
    const uint8 *name;
    sint32 channel, kind;
    FUNCTION_MARKER(0x8002BE84, "SLUS_005.10");
    object_schedule(base, 300);
    voice = object->aux_voice;
    base->handler = &wreck_countdown_handler;
    base->health = 0;
    object->controls.throttle = 0;
    object->controls.gear = 0;
    audio_stop_voice(voice, 0);
    channel = base->voice;
    if (channel == 0)
    {
        voice = audio_find_voice();
        base->voice = voice;
        channel = (sint8)(uint8)voice;
    }
    bank = audio_playback.main_bank;
    audio_play_at_point(channel, bank, 34, base->transform.t);
    kind = base->id;
    if (kind > 0 || (sint8)match_state.mode == 3)
    {
        name = object_disp_name(object);
        game_format_string(message, sizeof(message), RESULT_TEXT_WRECKED, name);
        kind = base->id;
        player = kind > 0 ? 0 : (uint32)(kind + 3);
        hud_message_center(player, (const char *)message);
    }
    effect = spiral_emitter_create(resource_library[14u], 6, effect_origin.v);
    effect->flags |= 0x20000;
    desc = object_find_template(base, 0x8101);
    XASSERT(desc != NULL);
    object_attach_template(base, desc, effect);
    object_enable_updates(effect);
    object_enable_animation(effect);
}

void vehicle_show_shield(VEHICLE *object)
{
    OBJECT *base = &object->rigid.object, *child;
    const COLLISION_BOUNDS *box;
    RESOURCE *asset;
    const SOUND_BANK *table;
    uint32 lower;
    uint32 upper;
    sint32 sum;
    sint32 difference;
    uint32 flags;
    uint32 voice;
    uint32 volume;
    FUNCTION_MARKER(0x8002C018, "SLUS_005.10");
    if ((base->flags & 0x20000) != 0)
    {
        child = base->child;
        while (child != NULL)
        {
            if (child->template_idx == 38)
            {
                asset = child->resource;
                if (asset == resource_library[15u])
                {
                    object_restart_animation(child);
                    return;
                }
            }
            child = child->next;
        }
        return;
    }
    asset = resource_library[15u];
    box = &((const COLLISION_BOX *)base->shape.recs)->bounds;
    child = object_create_hierarchy(asset, 38, &object_base_type, 8);
    child->handler = &shield_handler;
    lower = box->lower.x;
    upper = box->upper.x;
    sum = lower + upper;
    child->transform.t[0] = sum / 2;
    child->transform.t[1] = box->upper.y;
    lower = box->lower.z;
    upper = box->upper.z;
    child->transform.m[2][1] = 0;
    child->transform.m[2][0] = 0;
    child->transform.m[1][2] = 0;
    child->transform.m[1][0] = 0;
    child->transform.m[0][2] = 0;
    child->transform.m[0][1] = 0;
    sum = lower + upper;
    child->transform.t[2] = sum / 2;
    upper = box->upper.x;
    lower = box->lower.x;
    difference = upper - lower;
    child->transform.m[0][0] = difference / 8;
    upper = box->upper.y;
    lower = box->lower.y;
    difference = upper - lower;
    child->transform.m[1][1] = difference / 4;
    upper = box->upper.z;
    lower = box->lower.z;
    difference = upper - lower;
    child->transform.m[2][2] = difference / 8;
    object_prepend_child(base, child);
    flags = base->flags | 0x20000;
    base->flags = flags;
    if ((flags & 4) == 0)
        object_enable_animation(child);
    voice = audio_find_voice();
    table = audio_playback.main_bank;
    volume = audio_pos_volume(base->transform.t);
    audio_play_voice(voice, table, 45, volume);
}

static uint32 vehicle_shield_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *parent;
    uint32 flags;
    FUNCTION_MARKER(0x8002BFB8, "SLUS_005.10");
    if (mode != 5)
        return 0;
    parent = object_parent(object);
    XASSERT(parent != NULL);
    flags = parent->flags;
    parent->flags = flags & 0xFFFDFFFF;
    object_detach(object);
    object_free_active_tree(object);
    return 0xFFFFFFFF;
}

uint32 vehicle_stun(VEHICLE *object)
{
    uint32 flags, random, allocated;
    const SOUND_BANK *table;
    sint32 voice, identifier;
    FUNCTION_MARKER(0x8002C4BC, "SLUS_005.10");
    flags = object->rigid.object.flags;
    if ((flags & 0x08000000) != 0)
        return 12;
    if (object->variant == 12)
        return flags | 0x08000000;
    object->rigid.object.flags = flags | 0x08000000;
    random = random_next();
    voice = object->rigid.object.voice;
    object->controls.ai_sound_timer = ((random * 180) >> 15) + 180;
    object->controls.throttle = 0xFF88;
    if (voice == 0)
        voice = audio_find_voice();
    table = audio_playback.main_bank;
    audio_play_at_point(voice, table, 32, object->rigid.object.transform.t);
    identifier = object->rigid.object.id;
    if (identifier < 0)
    {
        object->rigid.object.voice = 0;
        return identifier;
    }
    allocated = audio_find_voice();
    object->rigid.object.voice = allocated;
    table = audio_playback.main_bank;
    voice = (sint8)allocated;
    return audio_start_voice(voice, table, 33, 0, allocated << 24);
}
