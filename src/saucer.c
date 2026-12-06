#include "game.h"
#include "psx_spu.h"
#include "vehicle.h"

static uint32 saucer_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event);

static uint32 saucer_apply_controls(VEHICLE *object, const PAD_INPUT *input)
{
    sint16 kind;
    sint32 analog, other, absolute, steering;
    uint32 flags, raw, result, dir;
    FUNCTION_MARKER(0x80030A88, "SLUS_005.10");
    kind = input->type;
    flags = input->buttons;
    if (kind == 3)
    {
        analog = input->axes.val[0] - 128;
        object->controls.steering = analog * 5;
        analog = input->axes.val[1];
        other = input->axes.val[2];
        result = (analog - other) / 2;
        object->controls.throttle = result;
        return result;
    }
    if (kind < 4)
    {
        if (kind != 2)
            return 2;
        dir = (flags >> 8) & 1;
        result = (flags & 512) != 0 ? (dir - 1) << 7 : dir << 7;
        object->controls.throttle = result;
        if ((flags & 2048) != 0)
        {
            steering = object->controls.steering;
            raw = (uint16)object->controls.steering;
            if (steering >= -681)
            {
                result = raw - 16;
                object->controls.steering = result;
                return result;
            }
        }
        if ((flags & 4096) != 0)
        {
            steering = object->controls.steering;
            raw = (uint16)object->controls.steering;
            if (steering < 682)
            {
                result = raw + 16;
                object->controls.steering = result;
                return result;
            }
        }
        steering = object->controls.steering;
        raw = (uint16)object->controls.steering;
        result = raw - steering / 16;
        object->controls.steering = result;
        return result;
    }
    if (kind >= 6)
        return 0;
    analog = input->axes.val[0] - 128;
    absolute = analog < 0 ? -analog : analog;
    object->controls.steering = absolute * analog / 24;
    result = 128;
    if ((flags & 256) == 0)
    {
        analog = input->axes.val[1];
        result = 128 - analog;
    }
    object->controls.throttle = result;
    return result;
}

/* event7 of original 30f34 creates the same native vehicle allocation */
static OBJECT *saucer_create(RESOURCE *resource, uint32 idx)
{
    VEHICLE *created;
    OBJECT *child;
    const OBJECT_TEMPLATE *node;
    uint32 health;
    idx &= 65535;
    created = (VEHICLE *)object_create_hierarchy(resource, idx, &vehicle_type, 0);
    created->rigid.object.id = 0;
    created->rigid.object.kind = 2;
    health = vehicle_tuning[VEHICLE_VARIANT_SAUCER].health;
    created->rigid.object.health = health;
    created->rigid.object.attributes = health;
    created->rigid.object.hud_tex = object_acquire_hud_tex(&created->rigid.object);
    created->rigid.object.handler = &main_saucer_1_handler;
    child = object_allocate(&object_base_type);
    created->nodes[VEHICLE_NODE_WEAPON_MOUNT] = child;
    node = resource_find_child_template(resource, idx, 0x8100);
    if (node != NULL)
        object_attach_template(&created->rigid.object, node, child);
    else
    {
        child->pos.y = 0xFFFFAAABu;
        object_update_matrix(child);
        object_append_child(&created->rigid.object, child);
    }
    created->rigid.inverse_inertia = vehicle_tuning[VEHICLE_VARIANT_SAUCER].inverse_inertia;
    health = vehicle_tuning[VEHICLE_VARIANT_SAUCER].mass;
    created->ground_offset = 20480;
    created->rigid.mass = health;
    return &created->rigid.object;
}

const OBJECT_FACTORY main_saucer_1_factory = {&vehicle_type, saucer_create};
const OBJECT_HANDLER main_saucer_1_handler = {saucer_callback};

static uint32 saucer_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 vx_bits, vy_bits;
    VEHICLE *object = (VEHICLE *)base;
    uint32 update = mode == 0 && event != NULL ? event->val.scalar : 0;
    PAD_INPUT *input;
    const TERRAIN_SURFACE *surface;
    uint32 surface_x, surface_z, vz_bits, timer, count, prev, player;
    uint32 channel, channel_address, volume, pitch, flags;
    uint32 val;
    sint32 speed;
    char message[64];
    FUNCTION_MARKER(0x80030F34, "SLUS_005.10");
    if (mode == 1)
    {
        flags = object->rigid.object.flags;
        object->variant = 12;
        object->rigid.object.flags = flags | 0x4088;
        object_attach_vehicle_effect(base);
        flags = (uint8)(object->rigid.object.flags >> 24);
        vehicle_give_initial_weapons(object, flags | 1);
        val = (uint16)object->rigid.object.flags;
        object->rigid.object.flags = val;
        return 0;
    }
    if (mode == 0)
    {
        if (object->rigid.object.id < 0)
        {
            surface_x = object->rigid.object.transform.t[0];
            surface_z = object->rigid.object.transform.t[2];
            surface = terrain_surface_at(surface_x, surface_z);
            val = ~(object->rigid.object.id);
            input = &pad_input[val];
            if ((sint16)surface->properties[3] == 7)
            {
                vx_bits = object->rigid.velocity.v[0];
                vy_bits = object->rigid.velocity.v[1];
                vz_bits = object->rigid.velocity.v[2];
                object->rigid.velocity.v[0] = -vx_bits;
                object->rigid.velocity.v[1] = -vy_bits;
                object->rigid.velocity.v[2] = -vz_bits;
            }
            saucer_apply_controls(object, input);
            weapons_apply_controls(object, input);
            timer = object->controls.combo_timer;
            if (timer != 0)
            {
                --timer;
                object->controls.combo_timer = timer;
                if ((timer & 255) == 0 && object->controls.combo_count != 0)
                {
                    if (object->rigid.object.id < 0)
                    {
                        count = object->controls.combo_count;
                        vehicle_message(message, count);
                        player = 0;
                        if (video_state.split_layout != 0)
                            player = 0 - (object->rigid.object.id);
                        hud_message_center(player, message);
                        vehicle_play_voice(object);
                    }
                    prev = object->controls.combo_total;
                    count = object->controls.combo_count;
                    object->controls.combo_timer = 30;
                    object->controls.combo_count = 0;
                    object->controls.combo_total = prev + count;
                }
            }
            if (update != 0)
            {
                channel = object->rigid.object.voice;
                channel_address = 0x1F801BF0 + (channel << 4);
                volume = audio_pos_volume(object->rigid.object.transform.t);
                (void)spu_mmio_write(NULL, channel_address, 4u, volume, 15u);
                speed = object->speed / 8;
                pitch = 768;
                if (speed >= 768)
                    pitch = speed <= 1536 ? speed : 1536;
                (void)spu_mmio_write(NULL, channel_address + 4, 2u, (uint16)pitch, 3u);
            }
        }
        if (update != 0)
        {
            flags = object->rigid.object.flags;
            val = flags & 0xFFFE7FFF;
            if ((flags & 0x10000) != 0)
                val |= 0x8000;
            object->rigid.object.flags = val;
        }
        saucer_step_physics(object);
        return 0;
    }
    if (mode == 3)
    {
        vehicle_handle_col(object, event->contact);
        return 0;
    }
    return 0;
}
