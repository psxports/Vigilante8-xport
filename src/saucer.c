#include "game.h"
#include "online_game.h"
#include "psx_spu.h"
#include "vehicle.h"

static sint32 saucer_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event);

static uint32 saucer_apply_controls(VEHICLE *object, const PAD_INPUT *input)
{
    sint32 analog;
    uint32 flags, raw, result, dir;
    FUNCTION_MARKER(0x80030A88, "SLUS_005.10");
    flags = input->buttons;
    if (input->type == 3)
    {
        object->controls.steering = (input->axes.val[0] - 128) * 5;
        result = (input->axes.val[1] - input->axes.val[2]) / 2;
        object->controls.throttle = result;
        return result;
    }
    if (input->type < 4)
    {
        if (input->type != 2)
            return 2;
        dir = flags >> 8 & 1;
        object->controls.throttle = ((flags & 512) != 0 ? (dir - 1) << 7 : dir << 7);
        if ((flags & 2048) != 0)
        {
            raw = (uint16)object->controls.steering;
            if (object->controls.steering >= -681)
            {
                result = raw - 16;
                object->controls.steering = result;
                return result;
            }
        }
        if ((flags & 4096) != 0)
        {
            raw = (uint16)object->controls.steering;
            if (object->controls.steering < 682)
            {
                result = raw + 16;
                object->controls.steering = result;
                return result;
            }
        }
        result = ((uint16)object->controls.steering) - object->controls.steering / 16;
        object->controls.steering = result;
        return result;
    }
    if (input->type >= 6)
        return 0;
    analog = input->axes.val[0] - 128;
    object->controls.steering = (analog < 0 ? -analog : analog) * analog / 24;
    result = 128;
    if ((flags & 256) == 0)
    {
        result = 128 - input->axes.val[1];
    }
    object->controls.throttle = result;
    return result;
}

/* event7 of original 30f34 creates the same native vehicle allocation */
static OBJECT *saucer_create(RESOURCE *res, uint32 idx)
{
    VEHICLE *created;
    OBJECT *child;
    const OBJECT_TEMPLATE *node;
    uint32 health;
    idx &= 65535;
    created = (VEHICLE *)object_create_hierarchy(res, idx, &vehicle_type, 0);
    created->rigid.object.id = 0;
    created->rigid.object.kind = 2;
    health = vehicle_tuning[VEHICLE_VARIANT_SAUCER].health;
    created->rigid.object.counter = health;
    created->rigid.object.attrib = health;
    created->rigid.object.hud_tex = object_acquire_hud_tex(&created->rigid.object);
    created->rigid.object.handler = &main_saucer_1_handler;
    child = object_allocate(&object_base_type);
    created->nodes[VEHICLE_NODE_WEAPON_MOUNT] = child;
    node = res_find_child_template(res, idx, 0x8100);
    if (node != NULL)
        object_attach_template(&created->rigid.object, node, child);
    else
    {
        child->pos.y = 0xFFFFAAAB;
        object_update_matrix(child);
        object_append_child(&created->rigid.object, child);
    }
    created->rigid.inverse_inertia = vehicle_tuning[VEHICLE_VARIANT_SAUCER].inverse_inertia;
    created->rigid.mass = vehicle_tuning[VEHICLE_VARIANT_SAUCER].mass;
    created->ground_offset = 20480;
    return &created->rigid.object;
}

const OBJECT_FACTORY main_saucer_1_factory = {&vehicle_type, saucer_create};
const OBJECT_HANDLER main_saucer_1_handler = {saucer_callback};

static sint32 saucer_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    VEHICLE *object = (VEHICLE *)base;
    uint32 update = mode == 0 && event != NULL ? event->val.scalar : 0;
    PAD_INPUT *input;
    const TERRAIN_SURFACE *surface;
    uint32 timer;
    uint32 channel_address, volume, pitch;
    uint32 val;
    sint32 speed;
    char message[64];
    FUNCTION_MARKER(0x80030F34, "SLUS_005.10");
    if (mode == 1)
    {
        object->variant = 12;
        object->rigid.object.flags |= 0x4088;
        object_attach_vehicle_effect(base);
        vehicle_give_initial_weapons(object, ((uint8)(object->rigid.object.flags >> 24)) | 1);
        object->rigid.object.flags = ((uint16)object->rigid.object.flags);
        return 0;
    }
    if (mode == 0)
    {
        if (object->rigid.object.id < 0)
        {
            surface = terrain_surface_at(object->rigid.object.matrix.t[0], object->rigid.object.matrix.t[2]);
            val = ~object->rigid.object.id;
            input = input_player(val);
            if ((sint16)surface->properties[3] == 7)
            {
                object->rigid.vel.x = -object->rigid.vel.x;
                object->rigid.vel.y = -object->rigid.vel.y;
                object->rigid.vel.z = -object->rigid.vel.z;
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
                        vehicle_message(message, object->controls.combo_count);
                        hud_message_player(object->rigid.object.id, message);
                        vehicle_play_voice(object);
                    }
                    object->controls.combo_total += object->controls.combo_count;
                    object->controls.combo_timer = 30;
                    object->controls.combo_count = 0;
                }
            }
            if (update != 0)
            {
                channel_address = 0x1F801BF0 + ((uint32)object->rigid.object.voice << 4);
                volume = audio_pos_volume(object->rigid.object.matrix.t);
#if USE_NET
                if (!online_game_replaying())
#endif
                    spu_mmio_write(NULL, channel_address, 4, volume, 15);
                speed = object->speed / 8;
                pitch = 768;
                if (speed >= 768)
                    pitch = speed <= 1536 ? speed : 1536;
#if USE_NET
                if (!online_game_replaying())
#endif
                    spu_mmio_write(NULL, channel_address + 4, 2, (uint16)pitch, 3);
            }
        }
        if (update != 0)
        {
            val = object->rigid.object.flags & 0xFFFE7FFF;
            if ((object->rigid.object.flags & 0x10000) != 0)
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
