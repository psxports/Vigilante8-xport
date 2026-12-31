#include "game.h"
#include "vehicle.h"
#include "online_game.h"

void vehicle_destroy(VEHICLE *object)
{
    MATRIX matrix = {0};
    uint32 idx, post_a3, lifetime, flags, carrier, count;
    RESOURCE *res;
    VEHICLE *player;
    FOLLOW_CAMERA *camera;
    OBJECT *target;
    const OBJECT_TEMPLATE *definition;
    FUNCTION_MARKER(0x8002BC18, "SLUS_005.10");
    idx = object_find_effect_template(&object->rigid.object);
    lifetime = 0;
    if (idx != 0)
    {
        res = object->rigid.object.res;
        definition = &res->templates[idx];
        object_compose_template_matrix(&matrix, &object->rigid.object, definition, &post_a3);
        effect_create_chain(object->rigid.object.res, definition->child, &matrix, post_a3);
        lifetime = (uint16)definition->id;
        if (lifetime == 0xAAAA)
            lifetime = 0;
    }
    object_schedule(&object->rigid.object, lifetime);
    object->rigid.object.handler = &vehicle_wreck_handler;
    object->rigid.object.counter = 0;
    object->controls.throttle = 0;
    object->controls.death_timer = 0;
    object->rigid.object.flags = (object->rigid.object.flags | 0x8000) & 0xFFFFBFFF;
    carrier = audio_stop_voice(object->rigid.object.voice, 0xFFFFBFFF);
    audio_stop_voice(object->aux_voice, carrier);
    navigation_release_path(&object->navigation);
#if USE_NET
    if (online_game_active())
    {
        online_game_death(object);
        return;
    }
#endif
    if (object->rigid.object.id > 0)
    {
        count = match_result.event_count;
        player = level_objects.player[PLAYER_SLOT_0];
        object->rigid.object.id = 0;
        target = player->target.object;
        match_result.event_count = count + 1;
        if (target == &object->rigid.object)
            vehicle_update_auto_target(player, 1);
        player = level_objects.player[PLAYER_SLOT_1];
        if (player != NULL)
        {
            target = player->target.object;
            if (target == &object->rigid.object)
                vehicle_update_auto_target(player, 1);
        }
        return;
    }
    camera = object->camera;
    flags = camera != NULL ? camera->object.flags : 0;
    XASSERT(camera != NULL || object->rigid.object.id >= 0);
    match_result.ticks = 1;
    if (camera != NULL)
        camera->object.flags = flags | 0x20000;
    object_ref_clear(&object->target);
}

void vehicle_announce_destroyed(VEHICLE *object)
{
    uint8 message[64];
    const uint8 *name;
    FUNCTION_MARKER(0x8002BD84, "SLUS_005.10");
    name = object_disp_name(object);
    game_format_string(message, sizeof(message), RESULT_TEXT_DESTROYED, name);
    hud_message_center(0, (const char *)message);
    vehicle_destroy(object);
}

void vehicle_restore_handler(VEHICLE *object)
{
    FUNCTION_MARKER(0x80031294, "SLUS_005.10");
    object->rigid.object.flags &= 0xFDFFFFFF;
    if ((uint32)object->rigid.object.counter == 0)
    {
        vehicle_destroy(object);
        return;
    }
    object->rigid.object.handler = object->variant == VEHICLE_VARIANT_SAUCER ? &main_saucer_1_handler : &vehicle_handler;
}

static sint32 vehicle_wreck_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    VEHICLE *object = (VEHICLE *)base;
    COLLISION_RESULT *resolved;
    COLLISION_VIEW shape;
    uint32 slot, idx, voice;
    OBJECT *part, *detached;
    PARTICLE_EMITTER *effect;
    const SOUND_BANK *table;
    uint16 timer;
    FUNCTION_MARKER(0x8002B98C, "SLUS_005.10");
    if (mode == 0)
    {
        if ((object->rigid.object.flags & 0x8000) != 0)
        {
            if (object->variant == 12)
                saucer_step_physics(object);
            else
                vehicle_update_physics(object);
            return 0;
        }
        shape = object->rigid.object.shape;
        object_step_corner_physics(&object->rigid, &((const COLLISION_BOX *)shape.recs)->bounds);
        object->rigid.object.pos.x = object->rigid.object.matrix.t[0];
        object->rigid.object.pos.y = object->rigid.object.matrix.t[1];
        object->rigid.object.pos.z = object->rigid.object.matrix.t[2];
        timer = object->controls.death_timer + 1;
        object->controls.death_timer = timer;
        if (object->rigid.object.id >= 0 && timer == 540)
        {
            voice = audio_find_voice();
            table = audio_playback.main_bank;
            audio_start_voice_at_point(voice, table, 57, object->rigid.object.matrix.t);
            effect_spawn_at(object->rigid.object.matrix.t, 0);
            object_remove_registered(base);
            return -1;
        }
        return 0;
    }
    if (mode == 2)
    {
        shape = object->rigid.object.shape;
        for (slot = VEHICLE_NODE_WHEEL_0; slot < VEHICLE_NODE_COUNT; ++slot)
        {
            part = object->nodes[slot];
            if (part != 0)
            {
                detached = object_detach_to_debris(part);
                if (slot >= VEHICLE_NODE_WEAPON_0 && detached->counter != 0 && detached->state != 6)
                    detached->handler = &weapon_pickup_handler;
            }
        }
        for (slot = VEHICLE_NODE_COUNT; slot != 0;)
        {
            --slot;
            object->nodes[slot] = NULL;
        }
        idx = object_find_effect_template(base);
        if (idx != 0)
        {
            object_replace_geometry(base, object->rigid.object.res, idx, 0);
        }
        object->rigid.object.shape = shape;
        object->rigid.object.flags &= 0xFFFF7FDF;
        effect = particle_emitter_create(res_library[14], 18, effect_origin.v);
        effect->object.flags |= 0x20000;
        object_prepend_child(base, &effect->object);
        object_enable_updates(&effect->object);
        object_enable_anim(&effect->object);
        object_schedule(&effect->object, 480);
        return 0;
    }
    if (mode == 3)
    {
        col_resolve_contact(base, event->contact);
        resolved = &event->contact->result;
        col_apply_contact_impulse(&object->rigid, resolved);
    }
    return 0;
}

const OBJECT_HANDLER vehicle_wreck_handler = {vehicle_wreck_callback};

void vehicle_start_damage_smoke(VEHICLE *object, const OBJECT *source)
{
    PARTICLE_EMITTER *effect;
    RESOURCE *asset;
    uint32 voice;
    const SOUND_BANK *table;
    FUNCTION_MARKER(0x8002C3AC, "SLUS_005.10");
    if (object->rigid.object.flags & 0x04000000)
        return;
    if (object->timer[VEHICLE_TIMER_VULNERABILITY])
        return;
    effect = (PARTICLE_EMITTER *)object_allocate(&particle_emitter_type);
    effect->object.handler = &particle_damage_handler;
#if USE_NET
    object_inherit_credit(&effect->object, source);
#endif
    effect->object.extent = 0x10000;
    effect->object.matrix.t[2] = 0;
    effect->object.matrix.t[1] = 0;
    effect->object.matrix.t[0] = 0;
    effect->object.flags |= 0xA4;
    asset = res_library[14];
    effect->tpl = 34;
    effect->period = 4;
    effect->object.counter = 2;
    effect->speed = 512;
    effect->res = asset;
    effect->vertical = 0xFFFFFA00;
    object_prepend_child(&object->rigid.object, &effect->object);
    object_enable_updates(&effect->object);
    object_schedule(&effect->object, 600);
    object->rigid.object.flags |= 0x04000000;
    voice = audio_find_voice();
    table = audio_playback.main_bank;
    audio_play_voice(voice, table, 60, audio_pos_volume(object->rigid.object.matrix.t));
    return;
}
