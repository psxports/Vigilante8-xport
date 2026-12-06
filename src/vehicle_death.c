#include "game.h"
#include "vehicle.h"

void vehicle_destroy(VEHICLE *object)
{
    MATRIX matrix = {0};
    uint32 idx, child, post_a3, lifetime, flags, carrier, count;
    RESOURCE *resource;
    VEHICLE *player;
    FOLLOW_CAMERA *camera;
    OBJECT *target;
    uint32 voice;
    const OBJECT_TEMPLATE *definition;
    FUNCTION_MARKER(0x8002BC18, "SLUS_005.10");
    idx = object_find_effect_template(&object->rigid.object);
    lifetime = 0;
    if (idx != 0)
    {
        resource = object->rigid.object.resource;
        definition = &resource->templates[idx];
        object_compose_template_matrix(&matrix, &object->rigid.object, definition, &post_a3);
        resource = object->rigid.object.resource;
        child = definition->child;
        effect_create_chain(resource, child, &matrix, post_a3);
        lifetime = (uint16)definition->id;
        if (lifetime == 0xAAAA)
            lifetime = 0;
    }
    object_schedule(&object->rigid.object, lifetime);
    voice = object->rigid.object.voice;
    flags = object->rigid.object.flags;
    object->rigid.object.handler = &vehicle_wreck_handler;
    object->rigid.object.health = 0;
    object->controls.throttle = 0;
    object->controls.death_timer = 0;
    object->rigid.object.flags = (flags | 0x8000) & 0xFFFFBFFF;
    carrier = audio_stop_voice(voice, 0xFFFFBFFF);
    audio_stop_voice(object->aux_voice, carrier);
    navigation_release_path(&object->navigation);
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
    uint32 flags;
    uint32 health;
    FUNCTION_MARKER(0x80031294, "SLUS_005.10");
    flags = object->rigid.object.flags;
    health = object->rigid.object.health;
    object->rigid.object.flags = flags & 0xFDFFFFFF;
    if (health == 0)
    {
        vehicle_destroy(object);
        return;
    }
    object->rigid.object.handler = object->variant == VEHICLE_VARIANT_SAUCER ? &main_saucer_1_handler : &vehicle_handler;
}

static uint32 vehicle_wreck_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    VEHICLE *object = (VEHICLE *)base;
    COLLISION_RESULT *resolved;
    COLLISION_VIEW shape;
    uint32 slot, idx, flags, voice;
    OBJECT *part, *detached;
    PARTICLE_EMITTER *effect;
    RESOURCE *asset;
    const SOUND_BANK *table;
    uint32 x, y, z, count;
    sint32 identifier;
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
        x = object->rigid.object.transform.t[0];
        y = object->rigid.object.transform.t[1];
        z = object->rigid.object.transform.t[2];
        object->rigid.object.pos.x = x;
        object->rigid.object.pos.y = y;
        object->rigid.object.pos.z = z;
        count = object->controls.death_timer;
        identifier = object->rigid.object.id;
        timer = count + 1;
        object->controls.death_timer = timer;
        if (identifier >= 0 && timer == 540)
        {
            voice = audio_find_voice();
            table = audio_playback.main_bank;
            audio_start_voice_at_point(voice, table, 57, object->rigid.object.transform.t);
            effect_spawn_at(object->rigid.object.transform.t, 0);
            object_remove_registered(base);
            return 0xFFFFFFFF;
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
                if (slot >= VEHICLE_NODE_WEAPON_0 && detached->health != 0 && (sint8)detached->state != 6)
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
            asset = object->rigid.object.resource;
            object_replace_geometry(base, asset, idx, 0);
        }
        flags = object->rigid.object.flags;
        object->rigid.object.shape = shape;
        object->rigid.object.flags = flags & 0xFFFF7FDF;
        asset = resource_library[14u];
        effect = particle_emitter_create(asset, 18, effect_origin.v);
        effect->object.flags |= 0x20000;
        object_prepend_child(base, &effect->object);
        object_enable_updates(&effect->object);
        object_enable_animation(&effect->object);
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

void vehicle_start_damage_smoke(VEHICLE *object)
{
    PARTICLE_EMITTER *effect;
    RESOURCE *asset;
    uint32 result, flags, voice, volume;
    const SOUND_BANK *table;
    FUNCTION_MARKER(0x8002C3AC, "SLUS_005.10");
    result = object->rigid.object.flags & 0x04000000;
    if (result != 0)
        return;
    result = object->timer[VEHICLE_TIMER_VULNERABILITY];
    if (result != 0)
        return;
    effect = (PARTICLE_EMITTER *)object_allocate(&particle_emitter_type);
    flags = effect->object.flags;
    effect->object.handler = &particle_damage_handler;
    effect->object.extent = 0x10000;
    effect->object.transform.t[2] = 0;
    effect->object.transform.t[1] = 0;
    effect->object.transform.t[0] = 0;
    effect->object.flags = flags | 0xA4;
    asset = resource_library[14u];
    effect->template_idx = 34;
    effect->period = 4;
    effect->object.health = 2;
    effect->speed = 512;
    effect->resource = asset;
    effect->vertical = 0xFFFFFA00;
    object_prepend_child(&object->rigid.object, &effect->object);
    object_enable_updates(&effect->object);
    object_schedule(&effect->object, 600);
    object->rigid.object.flags = object->rigid.object.flags | 0x04000000;
    voice = audio_find_voice();
    table = audio_playback.main_bank;
    volume = audio_pos_volume(object->rigid.object.transform.t);
    audio_play_voice(voice, table, 60, volume);
    return;
}
