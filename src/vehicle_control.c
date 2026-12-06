#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "object_lifecycle.h"
#include "shell_resources.h"
#include "movie.h"
#include "bitmap.h"
#include "psx_gpu.h"
#include "asset_stream.h"
#include "vehicle.h"
#include "game_text.h"
#include "drive_controls.h"
#include "video_state.h"
#include "resource.h"
#include "ground_model.h"
#include "terrain.h"
#include "xport.h"
#include "xport_trace.h"
#include "game.h"
#include "psx_spu.h"
#include "game_diagnostics.h"
#include "psx.h"

static uint32 vehicle_cycle_weapon(VEHICLE *object, uint32 dir);
static OBJECT *vehicle_cycle_target(VEHICLE *object, OBJECT *prev);

static sint32 control_product(sint32 left, sint32 right)
{
    return (left * (uint32)right);
}

static void control_missing(const char *name)
{
    GAME_DEBUG_FPRINTF(stderr, "Missing vehicle control dependency %s\n", name);
    abort();
}

static uint32 vehicle_ai_fire_primary(VEHICLE *object)
{
    OBJECT_EVENT owner_event = {0};
    OBJECT *weapon;
    const OBJECT_HANDLER *callback;
    FUNCTION_MARKER(0x80022E38, "SLUS_005.10");
    owner_event.val_kind = OBJECT_EVENT_OBJECT;
    owner_event.val.object = &object->rigid.object;
    if ((sint32)game_clock.sim_tick >= 61)
        object->rigid.object.state = 1;
    weapon = object->nodes[VEHICLE_NODE_PRIMARY_WEAPON];
    object->controls.steering = 0;
    object->controls.throttle = 60;
    callback = weapon->handler;
    return callback != 0 ? object_event(callback, weapon, 11, &owner_event) : 0;
}

static uint32 vehicle_update_audio(VEHICLE *object)
{
    const PAD_INPUT *input;
    uint32 volume, voice, result, flags, base, coefficient, gear;
    uint32 sample, buttons, prev_pitch;
    const SOUND_BANK *samples;
    uint32 initial_voice;
    sint32 pitch, dir, delta, gain, dot, speed;
    int special;
    FUNCTION_MARKER(0x8002D054u, "SLUS_005.10");
    initial_voice = object->rigid.object.voice;
    flags = object->rigid.object.flags;
    base = 0x1F801BF0u + (initial_voice << 4);
    special = (flags & 0x08000000u) != 0u;
    if (special)
    {
        volume = audio_pos_volume(object->rigid.object.transform.t);
        audio_set_voice_volume(((sint32)(sint8)(uint8)object->rigid.object.voice), volume, volume);
    }
    else
    {
        if ((flags & 0x100000u) != 0u)
        {
            dir = object->controls.gear;
            XASSERT(dir >= -1 && dir <= 3);
            coefficient = vehicle_gear_pitch[dir + 1];
            speed = object->speed;
            gear = (uint8)object->controls.gear;
            pitch = control_product(speed, coefficient) / 4096;
            if (pitch < 768 && dir >= 2)
                object->controls.gear = gear - 1u;
            if (pitch >= 2049)
            {
                gear = (uint8)object->controls.gear;
                if (gear < 3u)
                    object->controls.gear = gear + 1u;
            }
            if (pitch < 768)
                pitch = 768;
        }
        else
            pitch = object->controls.throttle > 0 ? 2048 : 768;
        delta = (sint16)object->engine_pitch;
        prev_pitch = object->engine_pitch;
        delta = (pitch - (uint32)delta);
        if (delta < -128)
            delta = -128;
        if (delta > 128)
            delta = 128;
        pitch = (prev_pitch + delta);
        object->engine_pitch = pitch;
        (void)spu_mmio_write(NULL, base + 4u, 2u, (uint16)pitch, 3u);
        input = &pad_input[(uintptr) ~(uint32)(sint32)(sint16)(uint16)object->rigid.object.id];
        buttons = input->buttons;
        gain = object->engine_gain;
        if ((buttons & 0x100u) != 0u)
        {
            gain += 128;
            if (gain > 4096)
                gain = 4096;
        }
        else
        {
            gain -= 128;
            if (gain < 2048)
                gain = 2048;
        }
        object->engine_gain = gain;
        volume = audio_pos_volume(object->rigid.object.transform.t);
        gain = object->engine_gain;
        (void)spu_mmio_write(NULL, base, 2u, (uint16)(control_product(volume & 0xFFFFu, gain) / 4096), 3u);
        gain = object->engine_gain;
        (void)spu_mmio_write(NULL, base + 2u, 2u, (uint16)(control_product((sint32)volume >> 16, gain) / 4096), 3u);
    }
    if ((object->rigid.object.flags & 0x400000u) != 0u)
    {
        voice = audio_find_voice();
        dir = object->rigid.object.transform.m[1][1];
        samples = audio_playback.main_bank;
        audio_play_at_point(voice, samples, dir > 0 ? 29u : 30u, object->rigid.object.transform.t);
        (void)input_rumble_set_decay(~(uint32)(sint32)(sint16)(uint16)object->rigid.object.id, 192u, 0u, 64u);
    }
    flags = object->rigid.object.flags;
    if ((flags & 0x100000u) == 0u)
        goto clear_skid;
    speed = object->speed;
    if (speed < 3052)
        goto clear_skid;
    {
        sint32 velocity;
        sint32 axis;
        uint32 component;
        velocity = object->rigid.velocity.v[0];
        axis = object->rigid.object.transform.m[0][2];
        dot = control_product(velocity / 128, axis);
        velocity = object->rigid.velocity.v[1];
        axis = object->rigid.object.transform.m[1][2];
        component = control_product(velocity / 128, axis);
        dot = (dot + component);
        velocity = object->rigid.velocity.v[2];
        axis = object->rigid.object.transform.m[2][2];
        component = control_product(velocity / 128, axis);
        dot = (dot + component);
        if (dot < 0)
            dot = (0u - dot);
        if (dot < control_product(3072, speed))
        {
            if ((flags & 0x80000u) == 0u)
            {
                object->rigid.object.flags = flags | 0x80000u;
                voice = audio_find_voice();
                sample = (random_next() & 1u) != 0u ? 25u : 26u;
                samples = audio_playback.main_bank;
                audio_play_at_point(voice, samples, sample, object->rigid.object.transform.t);
            }
            goto update_auxiliary_voice;
        }
    }
clear_skid:
    object->rigid.object.flags = object->rigid.object.flags & ~0x80000u;
update_auxiliary_voice:
    voice = object->aux_voice;
    result = voice;
    if (voice != 0u)
    {
        base = 0x1F801BF0u + (voice << 4);
        pitch = (sint32)(uint32)object->speed / 2;
        result = pitch < 768;
        if (pitch < 768)
            (void)spu_mmio_write(NULL, base, 4u, 0u, 15u);
        else
        {
            result = pitch < 3072;
            if (pitch > 3072)
                pitch = 3072;
            (void)spu_mmio_write(NULL, base + 4u, 2u, (uint16)pitch, 3u);
            (void)spu_mmio_write(NULL, base, 4u, volume, 15u);
        }
    }
    return result;
}

static void vehicle_update_sel_weapon(VEHICLE *object, uint32 firing)
{
    uint32 slot;
    uint32 result;
    uint32 flags;
    uint32 delay;
    sint32 product;
    uint32 cooldown;
    OBJECT *weapon;
    const OBJECT_HANDLER *callback;
    OBJECT_EVENT owner_event = {0};
    sint32 difficulty;
    FUNCTION_MARKER(0x8002CE68, "SLUS_005.10");
    owner_event.val_kind = OBJECT_EVENT_OBJECT;
    owner_event.val.object = &object->rigid.object;
    slot = object->controls.sel_weapon;
    weapon = object->nodes[VEHICLE_NODE_WEAPON_0 + slot];
    if (weapon == 0)
        return;
    if (firing != 0 && weapon->health != 0 && weapon->id == 0)
    {
        callback = weapon->handler;
        result = callback != 0 ? object_event(callback, weapon, 11, &owner_event) : 0;
        weapon->id = result;
        if (object->rigid.object.id > 0 && (weapon->flags & 0x40000) == 0)
        {
            difficulty = (sint8)game_options.difficulty;
            flags = object->rigid.object.flags;
            delay = (uint32)(2 - difficulty) << ((flags & 0x40000) != 0 ? 5 : 6);
            product = random_next() * delay;
            cooldown = (uint16)weapon->id;
            weapon->id = cooldown + delay + (product >> 15);
        }
    }
    else
    {
        callback = weapon->handler;
        if (callback != 0)
            (void)object_event(callback, weapon, 0, &owner_event);
    }
}

uint32 weapons_apply_controls(VEHICLE *object, PAD_INPUT *input)
{
    uint32 buttons, flags, reversed, phase, tick, charge;
    OBJECT *target;
    const OBJECT_HANDLER *callback;
    OBJECT_EVENT owner_event = {0}, charge_event = {0};
    FOLLOW_CAMERA *camera;
    sint32 timer;
    OBJECT *weapon;
    uint32 voice, counter, i, result;
    FUNCTION_MARKER(0x8002D494u, "SLUS_005.10");
    owner_event.val_kind = OBJECT_EVENT_OBJECT;
    owner_event.val.object = &object->rigid.object;
    charge_event.val_kind = OBJECT_EVENT_SCALAR;
    buttons = input->buttons;
    flags = object->rigid.object.flags;
    reversed = (buttons & 0x40u) != 0u ? 0x20000000u : 0u;
    if ((flags & 0x20000000u) != reversed)
    {
        object->rigid.object.flags = flags ^ 0x20000000u;
        target = object->nodes[VEHICLE_NODE_WEAPON_MOUNT];
        target->rotation.y = reversed != 0u ? 2048u : 0u;
        camera = object->camera;
        camera->yaw = reversed != 0u ? 2048u : 0u;
        camera = object->camera;
        camera->prev_range = 0u - camera->prev_range;
        (void)object_update_matrix(object->nodes[VEHICLE_NODE_WEAPON_MOUNT]);
    }
    if ((buttons & 0x180000u) != 0u)
    {
        result = vehicle_cycle_weapon(object, (buttons & 0x80000u) != 0u ? 1u : 0xFFFFFFFFu);
        object->rigid.object.flags = object->rigid.object.flags & ~0x10000000u;
        voice = audio_find_voice();
        (void)audio_start_effect(voice, audio_playback.main_bank, result != 0u ? 22u : 21u);
        if (result != 0u)
        {
            weapon = object->nodes[VEHICLE_NODE_WEAPON_0 + object->controls.sel_weapon];
            callback = weapon->handler;
            if (callback != 0u)
                (void)object_event(callback, weapon, 10u, &owner_event);
        }
    }
    if ((object->rigid.object.flags & 0x10000000u) == 0u)
    {
        phase = object->rigid.object.phase;
        tick = game_clock.sim_tick;
        if (((tick - phase) & 63u) == 0u)
            (void)vehicle_update_auto_target(object, 0u);
    }
    if ((buttons & 0x200000u) != 0u)
    {
        target = 0u;
        if ((object->rigid.object.flags & 0x10000000u) != 0u && (sint16)object->controls.target_lock_timer < 256)
            target = object->target.object;
        object_ref_set(&object->target, &object->rigid.object, vehicle_cycle_target(object, target));
        object->controls.target_lock_timer = 0u;
        object->rigid.object.flags = object->rigid.object.flags | 0x10000000u;
        voice = audio_find_voice();
        (void)audio_start_effect(voice, audio_playback.main_bank, 22u);
    }
    if ((buttons & 0x40000u) != 0u)
    {
        weapon = object->nodes[VEHICLE_NODE_WEAPON_0 + object->controls.sel_weapon];
        if (weapon == 0u || weapon->id != 0)
        {
            voice = audio_find_voice();
            (void)audio_start_effect(voice, audio_playback.main_bank, 21u);
        }
    }
    vehicle_update_sel_weapon(object, buttons & 4u);
    counter = object->controls.special_cooldown;
    if (counter != 0u)
        object->controls.special_cooldown = counter - 1u;
    else if ((buttons & 0x20000u) != 0u && (sint32)input->dir_history >= 257)
    {
        for (i = 0u; i < 3u; ++i)
        {
            weapon = object->nodes[VEHICLE_NODE_WEAPON_0 + i];
            if (weapon == 0u || weapon->health == 0u)
                continue;
            callback = weapon->handler;
            charge = input->dir_history;
            charge_event.val.scalar = charge;
            result = callback != 0u ? object_event(callback, weapon, 9u, &charge_event) : 0u;
            if (result == 0u)
                continue;
            voice = audio_find_voice();
            (void)audio_start_voice_at_point(voice, audio_playback.main_bank, (sint32)result < 0 ? 21u : 42u, object->rigid.object.transform.t);
            if ((sint32)result > 0)
                object->controls.special_cooldown = result;
            input->dir_history = 0u;
            break;
        }
    }
    target = object->nodes[VEHICLE_NODE_PRIMARY_WEAPON];
    callback = target->handler;
    if (callback != 0u)
        (void)object_event(callback, target, (buttons & 2u) != 0u ? 11u : 4u, &owner_event);
    timer = (sint16)object->controls.target_lock_timer;
    counter = object->controls.target_lock_timer;
    result = counter + 8;
    if (timer < 256)
        object->controls.target_lock_timer = result;
    return result;
}

static uint32 vehicle_update_burnout(VEHICLE *object, uint32 controls)
{
    uint32 voice, sample, counter;
    sint32 signed_counter;
    FUNCTION_MARKER(0x8002EE94u, "SLUS_005.10");
    if ((controls & 0xFFFFu) != 0u)
    {
        if ((controls & 0xFFFF0000u) != 0u && (object->rigid.object.flags & 0x100000u) != 0u)
        {
            if (object->controls.burnout_count > 0 && object->speed < 8392 && object->controls.gear > 0)
            {
                (void)col_apply_impulse(&object->rigid, vehicle_burnout_impulse.v, vehicle_burnout_point.v);
                object->controls.burnout_count = (uint8)-39;
                voice = audio_find_voice();
                sample = (random_next() & 1u) != 0u ? 28u : 27u;
                audio_play_at_point(voice, audio_playback.main_bank, sample, object->rigid.object.transform.t);
            }
            if (object->speed < 2288)
            {
                voice = audio_find_voice();
                sample = (random_next() & 1u) != 0u ? 28u : 27u;
                audio_play_at_point(voice, audio_playback.main_bank, sample, object->rigid.object.transform.t);
            }
        }
        signed_counter = object->controls.burnout_count;
        counter = (uint8)object->controls.burnout_count;
        counter = signed_counter < -1 ? counter + 1 : 15;
    }
    else
    {
        signed_counter = object->controls.burnout_count;
        counter = (uint8)object->controls.burnout_count - 1u;
        if (signed_counter <= 0)
            return counter;
    }
    object->controls.burnout_count = counter;
    return counter;
}

static uint32 vehicle_update_special_voice(VEHICLE *object, uint32 controls)
{
    uint32 counter, voice, val, flags;
    RESOURCE *resource;
    const SOUND_BANK *table;
    FUNCTION_MARKER(0x8002C59C, "SLUS_005.10");
    if ((controls & 0xFFFF) == 0)
        return audio_stop_voice(object->rigid.object.voice, 0);
    counter = (object->controls.ai_sound_timer - 1) & 0xFFFF;
    object->controls.throttle = 0;
    object->controls.ai_sound_timer = counter;
    if (counter == 0xFFFF)
    {
        flags = object->rigid.object.flags;
        voice = object->rigid.object.voice;
        object->rigid.object.flags = flags & ~0x08000000;
        if (voice == 0)
        {
            val = audio_find_voice();
            object->rigid.object.voice = val;
            voice = (sint8)val;
        }
        resource = resource_library[15u - (object->rigid.object.id)];
        table = resource->sound_bank;
        (void)audio_start_voice(voice, table, 0, 0, 0);
        voice = audio_find_voice();
        table = audio_playback.main_bank;
        return audio_start_voice_at_point(voice, table, 31, object->rigid.object.transform.t);
    }
    if ((controls & 0xFFFF0000) != 0)
    {
        val = random_next();
        object->controls.ai_sound_timer = ((sint32)(val * 5) >> 15) != 0 ? 300 : 19;
        voice = object->rigid.object.voice;
        if (voice == 0)
        {
            val = audio_find_voice();
            object->rigid.object.voice = val;
            val <<= 24;
            voice = (sint32)val >> 24;
        }
        table = audio_playback.main_bank;
        return audio_start_voice(voice, table, 33, 0, val);
    }
    return 0;
}

static uint32 drive_apply_controls(VEHICLE *object, const PAD_INPUT *input)
{
    sint32 basis_x, basis_z;
    sint32 type, steer, dir, speed, amount, factor, delta, val, coefficient, base_gain;
    sint32 axis_now, axis_prev;
    uint32 buttons, forward, reverse, controls, passed_controls, flags, flipped = 0, raw, result;
    FOLLOW_CAMERA *camera;
    FUNCTION_MARKER(0x8002EFE0, "SLUS_005.10");
    type = input->type;
    buttons = input->buttons;
    if (type != 2 && type != 3 && type != 4 && type != 5)
        return type < 4 ? 2 : 0;
    if (type == 2)
    {
        dir = object->controls.gear;
        forward = dir < 0 ? 512 : 256;
        reverse = dir < 0 ? 256 : 512;
        if ((buttons & reverse) != 0)
        {
            if (object->speed < 474)
            {
                dir = object->controls.gear;
                object->controls.gear = dir < 0 ? 1 : -1;
            }
            else
            {
                object->controls.throttle = 0u - object->controls.throttle_limit;
            }
        }
        else
        {
            flags = object->rigid.object.flags;
            controls = buttons & (forward | (forward << 16));
            if ((flags & 0x08000000) != 0)
            {
                vehicle_update_special_voice(object, controls);
            }
            else
            {
                passed_controls = controls;
                if ((input->raw_buttons & 0xF0000000) != 0)
                    passed_controls &= 0xFFFF;
                vehicle_update_burnout(object, passed_controls);
                if ((controls & 0xFFFF) != 0)
                {
                    object->controls.throttle = object->controls.throttle_limit;
                }
                else
                {
                    amount = object->controls.throttle;
                    raw = (uint16)object->controls.throttle;
                    object->controls.throttle = amount < 0 ? 0 : raw - 2;
                }
            }
        }
        if ((buttons & 0x1800) == 0)
        {
            steer = object->controls.steering;
            speed = object->speed;
            raw = (uint16)object->controls.steering;
            amount = control_product(steer, speed) / 32768;
            object->controls.steering = raw - amount;
            if ((buttons & 0x400) == 0)
                return 0;
            result = 0u - 2 * object->controls.throttle_limit;
            object->controls.throttle = result;
            return result;
        }
        if (object->rigid.object.transform.m[1][1] <= 0)
        {
            if ((buttons & 0x08000000) != 0)
            {
                result = object->rigid.angular_velocity.v[2] - 0x4000u;
                object->rigid.angular_velocity.v[2] = result;
                return result;
            }
            if ((buttons & 0x10000000) == 0)
                return 0;
            result = object->rigid.angular_velocity.v[2] + 0x4000u;
            object->rigid.angular_velocity.v[2] = result;
            return result;
        }
        dir = object->controls.gear;
        if (dir > 0)
        {
            flags = object->rigid.object.flags;
            object->rigid.object.flags = flags & ~0x40000000;
        }
        else
        {
            if ((buttons & 0x18000000) != 0)
            {
                flags = object->rigid.object.flags & ~0x40000000;
                if (dir < 0)
                {
                    if ((buttons & forward) != 0)
                    {
                        flags |= 0x40000000;
                    }
                    else
                    {
                        speed = object->rigid.velocity.v[0];
                        basis_x = object->rigid.object.transform.m[0][2];
                        amount = control_product(basis_x, speed / 128);
                        speed = object->rigid.velocity.v[2];
                        basis_z = object->rigid.object.transform.m[2][2];
                        amount = (amount + (uint32)control_product(basis_z, speed / 128));
                        if (amount < -4997120)
                            flags |= 0x40000000;
                    }
                }
                object->rigid.object.flags = flags;
            }
            flipped = (object->rigid.object.flags >> 30) & 1;
        }
        steer = object->controls.steering;
        if ((buttons & 0x400) != 0)
        {
            if ((buttons & 0x800) != 0)
            {
                steer -= 32;
                if (steer < -682)
                    steer = -682;
                delta = flipped != 0 ? 1280 : -1280;
            }
            else
            {
                steer += 32;
                if (steer > 682)
                    steer = 682;
                delta = flipped == 0 ? 1280 : -1280;
            }
            object->controls.steering = steer;
            result = object->rigid.angular_velocity.v[1] + (uint32)delta;
            object->rigid.angular_velocity.v[1] = result;
            return result;
        }
        if ((buttons & 0x800) != 0)
        {
            steer = steer - 16 - (steer < 0 ? steer / 64 : 0);
            if (steer < -682)
                steer = -682;
        }
        else
        {
            steer = steer + 16 - (steer > 0 ? steer / 64 : 0);
            if (steer > 682)
                steer = 682;
        }
        result = (uint32)steer << 16;
        object->controls.steering = steer;
        steer = (sint16)steer;
        if (((buttons & 0x800) != 0 && steer >= 0) || ((buttons & 0x800) == 0 && steer <= 0))
            return result;
        coefficient = object->controls.steering_speed;
        speed = object->speed;
        base_gain = object->controls.steering_base;
        factor = base_gain + control_product(speed, coefficient) / 4096;
        if (factor < 0)
            factor = 0;
        delta = control_product(control_product((2 * flipped - 1), steer), factor) / 16;
        result = object->rigid.angular_velocity.v[1] - (uint32)delta;
        object->rigid.angular_velocity.v[1] = result;
        return result;
    }
    if (type == 3)
    {
        val = input->axes.val[0] - 128;
        object->controls.steering = 5 * val;
        val = input->axes.val[1];
        dir = (sint8)input->prev_axes.val[1];
        controls = val >= 129;
        if (dir >= 0)
            controls |= 0x10000;
        if ((object->rigid.object.flags & 0x08000000) != 0)
        {
            vehicle_update_special_voice(object, controls);
        }
        else
        {
            dir = object->controls.gear;
            if (dir < 0 && val >= 17)
                object->controls.gear = 1;
            else if ((buttons & 0x100) != 0)
                object->controls.gear = -1;
            dir = object->controls.gear;
            amount = object->controls.throttle_limit;
            if (dir >= 0)
            {
                raw = input->axes.val[2];
                val = input->axes.val[1];
                if (raw < 241)
                {
                    val -= input->axes.val[2];
                }
                else
                {
                    steer = object->controls.steering;
                    if (steer < 0)
                        steer = -steer;
                    if (steer < 170)
                        val -= input->axes.val[2];
                }
                amount = control_product(val, amount) / 256;
            }
            else if ((buttons & 0x100) == 0)
            {
                amount = 0;
            }
            object->controls.throttle = amount;
            vehicle_update_burnout(object, controls);
        }
    }
    else
    {
        val = input->axes.val[2] - 128;
        if (val >= 33 || val <= -33)
        {
            camera = object->camera;
            raw = (uint16)camera->yaw;
            camera->yaw = raw - (val / 4);
        }
        val = input->axes.val[3] - 128;
        if (val >= 33 || val <= -33)
        {
            camera = object->camera;
            delta = (camera->range + (uint32)(3051 * val / 128));
            amount = (object->rigid.object.extent * 2);
            if (delta >= amount)
                amount = delta > 1310720 ? 1310720 : delta;
            camera->range = amount;
        }
        val = input->axes.val[0] - 128;
        object->controls.steering = val * (val < 0 ? -val : val) / 24;
        val = input->axes.val[1];
        raw = 0;
        if (val <= 64)
            raw = input->prev_axes.val[1] >= 65;
        controls = (buttons & 0x01000100) | (raw << 16);
        if (val < 64)
            controls |= 1;
        if ((object->rigid.object.flags & 0x08000000) != 0)
        {
            vehicle_update_special_voice(object, controls);
        }
        else
        {
            dir = object->controls.gear < 0 ? -1 : 1;
            if ((buttons & 0x100) != 0)
            {
                amount = object->controls.throttle_limit;
            }
            else
            {
                val = input->axes.val[1];
                amount = object->controls.throttle_limit;
                amount = control_product(128 - val, amount) / 128;
            }
            object->controls.throttle = control_product(dir, amount);
            if (object->speed < 474 && object->controls.throttle < -16)
            {
                dir = object->controls.gear;
                object->controls.gear = dir < 0 ? 1 : -1;
            }
            vehicle_update_burnout(object, controls);
        }
    }
    if (object->rigid.object.transform.m[1][1] < 0)
    {
        axis_now = input->axes.val[0];
        axis_prev = input->prev_axes.val[0];
        raw = object->rigid.angular_velocity.v[2];
        result = (uint32)(axis_now - axis_prev) << 8;
        object->rigid.angular_velocity.v[2] = raw + result;
        return result;
    }
    raw = 0;
    if (type == 3)
        raw = input->axes.val[2] >= 241;
    if (raw != 0 || (buttons & 0x400) != 0)
    {
        steer = object->controls.steering;
        amount = steer < 0 ? -steer : steer;
        if (amount < 170)
            object->controls.throttle = 0u - 2 * object->controls.throttle_limit;
        steer = object->controls.steering;
        dir = object->controls.gear;
        raw = object->rigid.angular_velocity.v[1];
        delta = steer * 2;
        result = dir < 0 ? raw - delta : raw + delta;
    }
    else
    {
        coefficient = object->controls.steering_speed;
        speed = object->speed;
        steer = object->controls.steering;
        base_gain = object->controls.steering_base;
        factor = base_gain + control_product(speed, coefficient) / 4096;
        if (factor < 0)
            factor = 0;
        dir = object->controls.gear;
        raw = object->rigid.angular_velocity.v[1];
        if (dir < 0)
            factor = -factor;
        delta = control_product(steer, factor) / 16;
        result = raw + delta;
    }
    object->rigid.angular_velocity.v[1] = result;
    return result;
}

static void control_transform_pos(const sint32 *pos, sint32 *output)
{
    uint32 vals[3], high[3], low[3], i;
    FUNCTION_MARKER(0x800432D0, "SLUS_005.10");
    for (i = 0u; i < 3u; ++i)
        vals[i] = pos[i];
    for (i = 0u; i < 3u; ++i)
        xport_gte_write_data(9u + i, ((sint32)vals[i] >> 15));
    xport_gte_execute(0x41E012u);
    for (i = 0u; i < 3u; ++i)
        high[i] = xport_gte_read_data(25u + i) << 3;
    for (i = 0u; i < 3u; ++i)
        xport_gte_write_data(9u + i, vals[i] & 0x7FFFu);
    xport_gte_execute(0x498012u);
    for (i = 0u; i < 3u; ++i)
        low[i] = xport_gte_read_data(25u + i);
    for (i = 0u; i < 3u; ++i)
        output[i] = (high[i] + low[i]);
}

void vehicle_update_auto_target(VEHICLE *object, uint32 clear)
{
    const MATRIX *matrix;
    uint32 i;
    OBJECT_NODE *node, *next;
    OBJECT *candidate, *nearest = NULL, *sel = NULL, *prev;
    uint32 minimum = 0xFFFFFFFFu, distance, gte_word0, gte_word1, gte_word2;
    OBJECT *weapon;
    const OBJECT_HANDLER *callback;
    OBJECT_EVENT event = {0};
    VECTOR3 src_pos, dst_pos;
    sint32 sel_depth = 0;
    sint32 sel_span = 0;
    VECTOR3 t;
    FUNCTION_MARKER(0x8002EA94u, "SLUS_005.10");
    matrix = video_state.split_layout != 0u && object->rigid.object.id == -1 ? &camera_view.saved_view[0] : &camera_view.view;
    memcpy(&gte_word0, (const uint8 *)matrix + 0u, sizeof(gte_word0));
    memcpy(&gte_word1, (const uint8 *)matrix + 4u, sizeof(gte_word1));
    xport_gte_write_control(0u, gte_word0);
    xport_gte_write_control(1u, gte_word1);
    memcpy(&gte_word0, (const uint8 *)matrix + 8u, sizeof(gte_word0));
    memcpy(&gte_word1, (const uint8 *)matrix + 12u, sizeof(gte_word1));
    memcpy(&gte_word2, (const uint8 *)matrix + 16u, sizeof(gte_word2));
    xport_gte_write_control(2u, gte_word0);
    xport_gte_write_control(3u, gte_word1);
    xport_gte_write_control(4u, gte_word2);
    memcpy(&gte_word0, (const uint8 *)matrix + 20u, sizeof(gte_word0));
    memcpy(&gte_word1, (const uint8 *)matrix + 24u, sizeof(gte_word1));
    xport_gte_write_control(5u, gte_word0);
    memcpy(&gte_word2, (const uint8 *)matrix + 28u, sizeof(gte_word2));
    xport_gte_write_control(6u, gte_word1);
    xport_gte_write_control(7u, gte_word2);
    event.val_kind = OBJECT_EVENT_OBJECT;
    event.val.object = NULL;
    node = object_active.head.next;
    next = node->next;
    while (next != 0u)
    {
        sint32 span, horizontal, depth;
        candidate = node->object;
        if (candidate != &object->rigid.object && candidate->kind != 3u && (candidate->flags & 0x4000u) != 0u && (candidate->id > 0 || (sint8)match_state.mode == 3))
        {
            control_transform_pos(candidate->pos.v, t.v);
            span = t.v[1] >> 10;
            if (span < 0)
                span = (0u - span);
            horizontal = t.v[0] >> 10;
            if (horizontal < 0)
                horizontal = (0u - horizontal);
            if (span < horizontal)
                span = horizontal;
            depth = t.v[2] >> 10;
            if (span < depth && (sel == 0u || control_product(sel_depth, span) < control_product(depth, sel_span)))
            {
                sel = candidate;
                sel_span = span;
                sel_depth = depth;
            }
            else if (sel == 0u)
            {
                memcpy(src_pos.v, object->rigid.object.transform.t, sizeof(src_pos.v));
                dst_pos = candidate->pos;
                distance = vector_distance(&src_pos, &dst_pos);
                if (distance < minimum)
                {
                    minimum = distance;
                    nearest = candidate;
                }
            }
        }
        node = next;
        next = next->next;
    }
    if (sel == 0u)
        sel = nearest;
    prev = object->target.object;
    if (sel != prev && (sel != 0u || clear != 0u))
    {
        object_ref_set(&object->target, &object->rigid.object, sel);
        i = object->controls.sel_weapon;
        object->controls.target_lock_timer = 0u;
        weapon = object->nodes[VEHICLE_NODE_WEAPON_0 + i];
        if (weapon != 0u)
        {
            callback = weapon->handler;
            if (callback != 0u)
                (void)object_event(callback, weapon, 10u, &event);
        }
    }
}

static OBJECT *object_list_find_nearest_masked(const OBJECT_LIST *list, uint32 mask, const sint32 *pos)
{
    OBJECT_NODE *link = list->head.next, *next = link->next;
    OBJECT *sel = NULL, *object;
    VECTOR3 src_pos, dst_pos;
    uint32 minimum = 0xFFFFFFFFu, distance, flags;
    FUNCTION_MARKER(0x80023394u, "SLUS_005.10");
    while (next != 0u)
    {
        object = link->object;
        link = next;
        if (object->id >= 32)
        {
            flags = object->flags;
            if ((flags & 0x4000u) != 0u && (flags & mask) != 0u)
            {
                memcpy(src_pos.v, pos, sizeof(src_pos.v));
                dst_pos = object->pos;
                distance = vector_distance(&src_pos, &dst_pos);
                if (distance < minimum)
                {
                    minimum = distance;
                    sel = object;
                }
            }
        }
        next = next->next;
    }
    return sel;
}

static OBJECT *control_area_leaf(const OBJECT_LIST *list, sint32 minimum, sint32 maximum, const sint32 *bounds)
{
    OBJECT_NODE *link = list->head.next, *next = link->next;
    OBJECT *object;
    sint32 kind, x, z;
    FUNCTION_MARKER(0x80021978u, "SLUS_005.10");
    while (next != 0u)
    {
        object = link->object;
        link = next;
        kind = object->id;
        if (kind >= minimum && kind <= maximum)
        {
            x = object->pos.x;
            if (bounds[0] < x && x < bounds[1])
            {
                z = object->pos.z;
                if (bounds[2] < z && z < bounds[3])
                    return object;
            }
        }
        next = next->next;
    }
    return NULL;
}

OBJECT *object_tree_find_in_area(OBJECT_TREE *tree, sint32 minimum, sint32 maximum, const sint32 *bounds)
{
    uint32 kind = tree->kind, axis;
    OBJECT *result;
    sint32 split;
    FUNCTION_MARKER(0x80021A30u, "SLUS_005.10");
    if (kind == 0u)
        return control_area_leaf(&tree->objects, minimum, maximum, bounds);
    XASSERT(kind == 1u || kind == 2u);
    if (kind != 1u && kind != 2u)
        game_fatal("Invalid Object tree kind");
    axis = kind == 1u ? 0u : 2u;
    split = tree->branch.split;
    if (bounds[axis] < split)
    {
        result = object_tree_find_in_area(tree->branch.child[0], minimum, maximum, bounds);
        if (result != 0u)
            return result;
    }
    if (split < bounds[axis + 1u])
        return object_tree_find_in_area(tree->branch.child[1], minimum, maximum, bounds);
    return NULL;
}

static uint32 vehicle_ai_fire_campaign_target(VEHICLE *object)
{
    OBJECT_EVENT owner_event = {0};
    OBJECT *weapon, *candidate, *original;
    OBJECT_REF saved_target = {0};
    const OBJECT_HANDLER *callback;
    OBJECT_TREE *tree;
    uint32 idx, delta, result;
    sint32 bounds[4], minimum, maximum;
    FUNCTION_MARKER(0x80022E90, "SLUS_005.10");
    owner_event.val_kind = OBJECT_EVENT_OBJECT;
    owner_event.val.object = &object->rigid.object;
    if ((sint8)match_state.mode != 0 || object->variant < 6)
        return 0;
    weapon = object->nodes[VEHICLE_NODE_WEAPON_0 + object->controls.sel_weapon];
    if (weapon == 0 || (sint8)weapon->state != 4)
        return 0;
    bounds[0] = object->rigid.object.transform.t[0] - 1024000u;
    bounds[1] = object->rigid.object.transform.t[0] + 1024000u;
    tree = object_tree;
    bounds[2] = object->rigid.object.transform.t[2] - 1024000u;
    minimum = campaign_target_range.min;
    bounds[3] = object->rigid.object.transform.t[2] + 1024000u;
    maximum = campaign_target_range.max;
    candidate = object_tree_find_in_area(tree, minimum, maximum, bounds);
    if (candidate == 0)
        return 0;
    original = object->target.object;
    for (idx = 0; idx < 3; ++idx)
    {
        delta = candidate->transform.t[idx] - (uint32)original->transform.t[idx];
        if ((sint32)delta < 0)
            delta = -delta;
        if ((sint32)delta > 1023999)
            return 0;
    }
    object_ref_set(&saved_target, NULL, original);
    object_ref_set(&object->target, &object->rigid.object, candidate);
    callback = weapon->handler;
    result = callback != 0 ? object_event(callback, weapon, 11, &owner_event) : 0;
    delta = random_next() << 7;
    delta *= 2u - ((sint8)game_options.difficulty);
    weapon->id = result + ((sint32)delta >> 15);
    object_ref_set(&object->target, &object->rigid.object, saved_target.object);
    object_ref_clear(&saved_target);
    return 1;
}

static uint32 vehicle_cycle_weapon(VEHICLE *object, uint32 dir)
{
    uint32 step = dir + 3u, attempts = 0u, slot;
    uint32 remainder;
    FUNCTION_MARKER(0x8002CF90u, "SLUS_005.10");
    remainder = (sint32)(object->controls.sel_weapon + step) % 3;
    object->controls.sel_weapon = remainder;
    slot = object->controls.sel_weapon;
    if (object->nodes[VEHICLE_NODE_WEAPON_0 + slot] == 0u)
    {
        attempts = 1u;
        while (attempts < 3u)
        {
            remainder = (sint32)(object->controls.sel_weapon + step) % 3;
            object->controls.sel_weapon = remainder;
            slot = object->controls.sel_weapon;
            ++attempts;
            if (object->nodes[VEHICLE_NODE_WEAPON_0 + slot] != 0u)
            {
                --attempts;
                break;
            }
        }
    }
    return attempts < 2u;
}

static uint32 vehicle_ai_seek_resource(VEHICLE *object)
{
    OBJECT_EVENT owner_event = {0};
    OBJECT *sel, *weapon, *primary;
    const OBJECT_HANDLER *callback;
    uint32 mask, random, count, firing, mode = 4u;
    uint32 delta, idx;
    OBJECT *target;
    sint32 angle, steering, gain, speed, throttle, limit;
    FUNCTION_MARKER(0x8002346Cu, "SLUS_005.10");
    owner_event.val_kind = OBJECT_EVENT_OBJECT;
    owner_event.val.object = &object->rigid.object;
    if (((game_clock.sim_tick - object->rigid.object.phase) & 0x7Fu) == 0u && (object->navigation.status <= 0 || (object->rigid.object.flags & 0x200000u) != 0u))
    {
        sel = 0u;
        if ((uint16)object->target_id != 0u)
            sel = object_list_get_id_first(&object_active, (object->target_id));
        if (sel == 0u)
        {
            count = object->nodes[VEHICLE_NODE_BODY_0]->health + object->nodes[VEHICLE_NODE_BODY_1]->health + object->nodes[VEHICLE_NODE_BODY_2]->health;
            if (count < object->rigid.object.health)
            {
                sel = object_list_find_nearest_masked(&object_active, 0x100000u, object->rigid.object.transform.t);
                mask = 0x400000u;
                if (sel == 0u)
                    sel = object_list_find_nearest_masked(&object_active, mask, object->rigid.object.transform.t);
            }
            else if (object->nodes[VEHICLE_NODE_WEAPON_1] == 0u)
            {
                sel = object_list_find_nearest_masked(&object_active, 0x7F000000u, object->rigid.object.transform.t);
            }
            if (sel == 0u)
                sel = object_list_find_nearest_masked(&object_active, 0x7F780000u, object->rigid.object.transform.t);
            if (sel != 0u)
            {
                object->target_id = (uint16)sel->id;
            }
            else
            {
                random = random_next();
                count = object_list_count_eligible(&object_srcs, 0x7F780000u);
                sel = object_list_nth_eligible(&object_srcs, 0x7F780000u, ((sint32)(random * count) >> 15));
            }
            if (sel == 0u)
                (void)game_fatal("Nowhere to run!");
        }
        (void)navigation_repath(&object->navigation, object->rigid.object.transform.t, sel->pos.v, 141120u, 0u);
    }
    object->controls.gear = 1u;
    angle = (sint16)navigation_local_heading(&object->rigid.object, &object->navigation, ((uint32)object->speed << 5) + 65536u);
    steering = angle > -682 ? angle : -682;
    if (steering >= 682)
        steering = 682;
    object->controls.steering = steering;
    gain = ((object->controls.steering_base) + (uint32)(control_product(((uint32)object->speed), object->controls.steering_speed) / 4096));
    if (gain <= 0)
        gain = 0;
    object->rigid.angular_velocity.v[1] = object->rigid.angular_velocity.v[1] + (uint32)(control_product(steering, gain) / 16);
    if (angle < 0)
        angle = -angle;
    speed = (object->speed);
    throttle = object->controls.throttle;
    limit = object->controls.throttle_limit;
    if (angle >= 342 && speed >= 3052)
    {
        throttle = (throttle < 0 ? throttle : 0) - 1;
        if (throttle < -limit)
            throttle = -limit;
    }
    else if (speed >= 6867)
    {
        --throttle;
        if (throttle < -limit)
            throttle = -limit;
    }
    else
    {
        throttle = (throttle > 0 ? throttle : 0) + 1;
        if (throttle >= limit)
            throttle = limit;
    }
    object->controls.throttle = throttle;
    weapon = object->nodes[VEHICLE_NODE_WEAPON_0 + object->controls.sel_weapon];
    primary = object->nodes[VEHICLE_NODE_PRIMARY_WEAPON];
    if (weapon != 0u && (uint16)weapon->id == 0u && vehicle_ai_fire_campaign_target(object) == 0u)
    {
        target = object->target.object;
        for (idx = 0u; idx < 3u; ++idx)
        {
            delta = object->rigid.object.transform.t[idx] - (uint32)target->transform.t[idx];
            if ((sint32)delta < 0)
                delta = -delta;
            if ((sint32)delta > 1228799)
                break;
        }
        if (idx == 3u)
        {
            callback = weapon->handler;
            firing = callback != 0u ? object_event(callback, weapon, 12u, &owner_event) : 0u;
            vehicle_update_sel_weapon(object, firing);
            if (firing == 0u || (random_next() & 7u) == 0u)
                (void)vehicle_cycle_weapon(object, 1u);
            if ((sint8)primary->state != 0)
            {
                mode = 11u;
            }
            else if (firing == 0u)
            {
                callback = primary->handler;
                if (callback != 0u && object_event(callback, primary, 12u, &owner_event) != 0u)
                    mode = 11u;
            }
        }
    }
    callback = primary->handler;
    return callback != 0u ? object_event(callback, primary, mode, &owner_event) : 0u;
}

static uint32 vehicle_ai_drive_straight(VEHICLE *object)
{
    OBJECT_EVENT owner_event = {0};
    OBJECT *weapon;
    const OBJECT_HANDLER *callback;
    uint32 mode = 11, result, x, z, flags;
    FUNCTION_MARKER(0x80022D54, "SLUS_005.10");
    owner_event.val_kind = OBJECT_EVENT_OBJECT;
    owner_event.val.object = &object->rigid.object;
    x = object->rigid.object.transform.t[0];
    z = object->rigid.object.transform.t[2];
    if (navigation_cell_flags(x, z) != 0)
    {
        (void)navigation_repath(&object->navigation, object->rigid.object.transform.t, object->target.object->transform.t, 141120, 0);
        flags = object->rigid.object.flags;
        object->rigid.object.state = 3;
        object->rigid.object.flags = flags & 0xFFFFFFDF;
    }
    weapon = object->nodes[VEHICLE_NODE_PRIMARY_WEAPON];
    object->controls.steering = 0;
    object->controls.throttle = 60;
    if ((sint8)weapon->state == 0)
    {
        callback = weapon->handler;
        result = callback != 0 ? object_event(callback, weapon, 12, &owner_event) : 0;
        if (result == 0)
            mode = 4;
    }
    callback = weapon->handler;
    return callback != 0 ? object_event(callback, weapon, mode, &owner_event) : 0;
}

static uint32 vehicle_ai_pursue_target(VEHICLE *object)
{
    OBJECT_EVENT owner_event = {0};
    OBJECT *weapon, *primary;
    const OBJECT_HANDLER *callback;
    uint32 firing = 0u, mode = 4u, result;
    sint32 angle, steering, gain, throttle, limit, speed;
    int ready;
    uint32 phase, tick;
    sint32 coefficient, base_gain;
    FUNCTION_MARKER(0x8002305Cu, "SLUS_005.10");
    owner_event.val_kind = OBJECT_EVENT_OBJECT;
    owner_event.val.object = &object->rigid.object;
    phase = object->rigid.object.phase;
    tick = game_clock.sim_tick;
    if (((tick - phase) & 0x7Fu) == 0u && (object->navigation.status <= 0 || (object->rigid.object.flags & 0x200000u) != 0u))
    {
        (void)navigation_repath(&object->navigation, object->rigid.object.transform.t, object->target.object->transform.t, 141120u, 0u);
    }
    object->controls.gear = 1u;
    angle = (sint16)navigation_local_heading(&object->rigid.object, &object->navigation, ((uint32)object->speed << 5) + 65536u);
    steering = angle < -682 ? -682 : (angle > 682 ? 682 : angle);
    coefficient = object->controls.steering_speed;
    object->controls.steering = steering;
    speed = object->speed;
    base_gain = object->controls.steering_base;
    gain = base_gain + control_product(speed, coefficient) / 4096;
    if (gain <= 0)
        gain = 0;
    object->rigid.angular_velocity.v[1] = object->rigid.angular_velocity.v[1] + (uint32)(control_product(steering, gain) / 16);
    if (angle < 0)
        angle = -angle;
    if (angle >= 342)
    {
        speed = object->speed;
        if (speed >= 3052)
        {
            throttle = object->controls.throttle;
            limit = object->controls.throttle_limit;
            throttle = (throttle < 0 ? throttle : 0) - 1;
            if (throttle < -limit)
                throttle = -limit;
            goto store_throttle;
        }
    }
    speed = object->speed;
    if (speed >= 6867)
    {
        limit = object->controls.throttle_limit;
        throttle = object->controls.throttle - 1;
        if (throttle < -limit)
            throttle = -limit;
    }
    else
    {
        throttle = object->controls.throttle;
        limit = object->controls.throttle_limit;
        throttle = (throttle > 0 ? throttle : 0) + 1;
        if (throttle > limit)
            throttle = limit;
    }
store_throttle:
    object->controls.throttle = throttle;
    weapon = object->nodes[VEHICLE_NODE_WEAPON_0 + object->controls.sel_weapon];
    ready = weapon != 0u && weapon->id == 0;
    if (ready && vehicle_ai_fire_campaign_target(object) == 0u)
    {
        callback = weapon->handler;
        if (callback != 0u && object_event(callback, weapon, 12u, &owner_event) != 0u)
            firing = 1u;
    }
    vehicle_update_sel_weapon(object, firing);
    primary = object->nodes[VEHICLE_NODE_PRIMARY_WEAPON];
    if ((sint8)primary->state != 0)
    {
        mode = 11u;
    }
    else if (firing == 0u)
    {
        callback = primary->handler;
        if (callback != 0u && object_event(callback, primary, 12u, &owner_event) != 0u)
            mode = 11u;
    }
    callback = primary->handler;
    result = callback != 0u ? object_event(callback, primary, mode, &owner_event) : 0u;
    if (ready)
    {
        if (firing == 0u)
            return vehicle_cycle_weapon(object, 1u);
        result = random_next() & 7u;
        if (result == 0u)
            return vehicle_cycle_weapon(object, 1u);
    }
    return result;
}

static OBJECT *vehicle_cycle_target(VEHICLE *object, OBJECT *prev)
{
    OBJECT_NODE *node, *next;
    OBJECT *candidate;
    uint32 distance, threshold;
    VECTOR3 src_pos, dst_pos;
    OBJECT *nearest = NULL, *farther = NULL;
    uint32 nearest_distance = 0xFFFFFFFFu, farther_distance = 0xFFFFFFFFu;
    FUNCTION_MARKER(0x8002ED34u, "SLUS_005.10");
    threshold = 0u;
    if (prev != NULL)
    {
        memcpy(src_pos.v, object->rigid.object.transform.t, sizeof(src_pos.v));
        dst_pos = prev->pos;
        threshold = vector_distance(&src_pos, &dst_pos);
    }
    node = object_active.head.next;
    next = node->next;
    while (next != 0u)
    {
        candidate = node->object;
        if (candidate != &object->rigid.object && candidate->kind != 3u && (candidate->flags & 0x4000u) != 0u && (candidate->id > 0 || (sint8)match_state.mode == 3))
        {
            memcpy(src_pos.v, object->rigid.object.transform.t, sizeof(src_pos.v));
            dst_pos = candidate->pos;
            distance = vector_distance(&src_pos, &dst_pos);
            if (threshold < distance && distance < farther_distance)
            {
                farther = candidate;
                farther_distance = distance;
            }
            else if (distance < nearest_distance)
            {
                nearest = candidate;
                nearest_distance = distance;
            }
        }
        node = next;
        next = node->next;
    }
    return farther != 0u ? farther : nearest;
}

static void vehicle_update_ai(VEHICLE *object)
{
    FUNCTION_MARKER(0x80023940u, "SLUS_005.10");
    switch (object->rigid.object.state)
    {
        case VEHICLE_AI_DRIVE_STRAIGHT:
            (void)vehicle_ai_drive_straight(object);
            break;
        case VEHICLE_AI_PURSUE_TARGET:
            (void)vehicle_ai_pursue_target(object);
            break;
        case VEHICLE_AI_SEEK_RESOURCE:
            (void)vehicle_ai_seek_resource(object);
            break;
        case VEHICLE_AI_FIRE_PRIMARY:
            (void)vehicle_ai_fire_primary(object);
            break;
        default:
            break;
    }
}

static sint32 vehicle_message_argument(void *context, PsxFormatArgumentKind kind, PsxFormatArgument *argument)
{
    uint32 *state = context;
    if (state[1] != 0 || kind != PSX_FORMAT_SIGNED_WORD)
        return 0;
    state[1] = 1;
    argument->value = state[0];
    return 1;
}

void vehicle_message(char *message, uint32 count)
{
    static const char expected[] = "%i x WHAMMY!";
    uint32 arguments[2] = {count, 0};
    (void)psx_format_arguments(xport_host_ref(message), xport_host_ref((void *)expected), xport_host_ref((void *)text_format_defaults), vehicle_message_argument, arguments);
}

static uint32 vehicle_update_callback(OBJECT *base, uint32 reason, const OBJECT_EVENT *event)
{
    uint32 vx_bits, vy_bits;
    VEHICLE *object = (VEHICLE *)base;
    uint32 update = reason == 0 && event != NULL ? event->val.scalar : 0;
    const uint32 gp = 0x80065304;
    PAD_INPUT *player_state;
    const TERRAIN_SURFACE *surface;
    uint32 flags, surface_x, surface_z, vz_bits, channel, kind;
    uint32 count, timer, val, prev, cur, player;
    const OBJECT_HANDLER *target;
    char message[64];
    FUNCTION_MARKER(0x8002E2BC, "SLUS_005.10");
    if (reason == 2)
    {
        vehicle_update_physics(object);
        return 0;
    }
    if (reason == 3)
    {
        val = vehicle_handle_col(object, event->contact);
        return val;
    }
    if (reason == 4)
    {
        navigation_release_path(&object->navigation);
        return 0;
    }
    if (reason != 0)
    {
        return 0;
    }
    if (object->rigid.object.id < 0)
    {
        surface_x = object->rigid.object.transform.t[0];
        surface_z = object->rigid.object.transform.t[2];
        surface = terrain_surface_at(surface_x, surface_z);
        player_state = &pad_input[(uintptr) ~(uint32)object->rigid.object.id];
        if ((sint16)surface->properties[3] == 7)
        {
            vx_bits = object->rigid.velocity.v[0];
            vy_bits = object->rigid.velocity.v[1];
            vz_bits = object->rigid.velocity.v[2];
            object->rigid.velocity.v[0] = -vx_bits;
            object->rigid.velocity.v[1] = -vy_bits;
            object->rigid.velocity.v[2] = -vz_bits;
        }
        flags = object->rigid.object.flags;
        if ((flags & 0x200000) == 0)
        {
            channel = object->aux_voice;
            if (channel != 0)
            {
                audio_stop_voice(channel, channel);
                object->aux_kind = 0;
                object->aux_voice = 0;
            }
        }
        else
        {
            kind = (sint16)surface->properties[4];
            cur = object->aux_kind;
            if (kind != cur)
            {
                channel = object->aux_voice;
                audio_stop_voice(channel, cur);
                kind = (uint8)surface->properties[4];
                object->aux_kind = kind;
                if (kind != 0)
                {
                    target = level_objects.handler;
                    val = level_surface_callback(target, base, surface);
                }
                else
                    val = 0;
                object->aux_voice = val;
            }
        }
        drive_apply_controls(object, player_state);
        weapons_apply_controls(object, player_state);
        if (update != 0)
            (void)vehicle_update_audio(object);
    }
    else
    {
        count = object->controls.ai_sound_timer;
        if (count == 0)
            vehicle_update_ai(object);
        else
        {
            count = (count - 1) & 0xFFFF;
            object->controls.ai_sound_timer = count;
            if (count == 0)
            {
                channel = object->rigid.object.voice;
                SOUND_BANK *bank = audio_playback.main_bank;
                audio_start_voice_at_point(channel, bank, 31, object->rigid.object.transform.t);
                flags = object->rigid.object.flags;
                object->rigid.object.voice = 0;
                object->rigid.object.flags = flags & 0xF7FFFFFF;
            }
            else if (update != 0)
            {
                val = audio_pos_volume(object->rigid.object.transform.t);
                channel = object->rigid.object.voice;
                audio_set_voice_volume(channel, val, val);
            }
        }
    }
    timer = object->controls.combo_timer;
    if (timer != 0)
    {
        timer = (timer - 1) & 0xFF;
        object->controls.combo_timer = timer;
        if (timer == 0 && object->controls.combo_count != 0)
        {
            if (object->rigid.object.id < 0)
            {
                count = object->controls.combo_count;
                vehicle_message(message, count);
                if (video_state.split_layout != 0)
                    player = 0 - (object->rigid.object.id);
                else
                    player = 0;
                hud_message_center(player, message);
                vehicle_play_voice(object);
            }
            prev = object->controls.combo_total;
            cur = object->controls.combo_count;
            object->controls.combo_timer = 30;
            object->controls.combo_count = 0;
            object->controls.combo_total = prev + cur;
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
    if (object->rigid.object.id != 0)
        object_schedule(base, 0);
    else
        vehicle_update_physics(object);
    return 0;
}

const OBJECT_HANDLER vehicle_handler = {vehicle_update_callback};

uint32 vehicle_play_voice(const VEHICLE *object)
{
    static const uint8 samples[VEHICLE_VARIANT_COUNT] = {1, 2, 2, 3, 3, 2, 1, 2, 2, 2, 1, 1, 1};
    uint32 voice, character, sample;
    const RESOURCE *resource;
    const SOUND_BANK *bank;
    FUNCTION_MARKER(0x8002D44Cu, "SLUS_005.10");
    voice = audio_find_voice();
    resource = object->rigid.object.resource;
    character = object->variant;
    bank = resource->sound_bank;
    XASSERT(character < VEHICLE_VARIANT_COUNT);
    if (character >= VEHICLE_VARIANT_COUNT)
        abort();
    sample = samples[character];
    return audio_start_effect(voice, bank, sample);
}

uint32 vehicle_schedule_ai(void)
{
    struct NPC_CANDIDATE
    {
        VEHICLE *vehicle;
        uint32 distance;
    } *candidates;

    uint32 count = 0, active = 0, alive = 0, capacity;
    uint32 mask = 0x7E000000;
    uint32 needed = 0;
    sint32 limit;
    uint32 i;
    uint32 result;
    OBJECT_NODE *node, *next;
    VEHICLE *object;
    uint32 flags, distance, other, state, sum, x, z, queued, queued_raw;
    VEHICLE *target;
    FOLLOW_CAMERA *victory_camera;
    VECTOR3 target_pos, object_pos;
    FUNCTION_MARKER(0x80023D00, "SLUS_005.10");
    limit = (match_state.cheats & 0x1000) != 0 ? 3 : ((sint8)game_options.difficulty != 0 ? 2 : 1);
    result = game_flow.npc_ticks;
    state = (((sint8)match_state.mode));
    game_flow.npc_ticks = result + 1;
    if (state == 1 || state == 4)
        (void)vehicle_spawn_opponents();
    capacity = object_list_count(&object_active);
    if (capacity > (size_t)-1 / sizeof(*candidates))
        abort();
    candidates = capacity != 0 ? malloc(capacity * sizeof(*candidates)) : NULL;
    if (capacity != 0 && candidates == NULL)
        abort();
    node = object_active.head.next;
    next = node->next;
    while (next != 0)
    {
        if (node->object->kind != 2)
            goto advance;
        object = (VEHICLE *)node->object;
        if ((sint16)(uint16)object->rigid.object.id < 0)
        {
            if (object->nodes[VEHICLE_NODE_WEAPON_2] == 0)
                needed = 1;
            for (i = 0; i < 3; ++i)
            {
                OBJECT *weapon = object->nodes[VEHICLE_NODE_WEAPON_0 + i];
                if (weapon != NULL)
                {
                    uint32 maximum = weapon->attributes;
                    if (weapon->health >= 2 * maximum)
                        mask &= ~(0x01000000u << ((((sint8)weapon->state)) & 31u));
                }
            }
            goto advance;
        }
        if (object->rigid.object.health == 0)
            goto count_alive;
        flags = object->rigid.object.flags;
        if ((flags & 0x02000000) != 0)
            goto count_alive;
        if ((sint16)(uint16)object->rigid.object.transform.m[1][1] < 0)
        {
            object->rigid.angular_velocity.v[2] = object->rigid.angular_velocity.v[2] + 0x10000u;
            goto count_alive;
        }
        if ((flags & 0x200000) != 0)
        {
            uint32 outside;
            x = object->rigid.object.transform.t[0];
            outside = x < game_flow.level_bounds.x_min || game_flow.level_bounds.x_max < x;
            if (outside == 0)
            {
                z = object->rigid.object.transform.t[2];
                outside = z < game_flow.level_bounds.z_min || game_flow.level_bounds.z_max < z || (sint16)terrain_surface_at(x, z)->properties[3] == 7;
            }
            if (outside != 0)
            {
                if ((sint8)object->rigid.object.state != 1 || (game_flow.npc_ticks & 3) == 0)
                {
                    OBJECT *src = object_src_find_nearest(object->rigid.object.transform.t);
                    uint32 y, dir;
                    object->rigid.object.transform = src->transform;
                    y = object->rigid.object.transform.t[1];
                    dir = ((object->rigid.object.transform.m[0][2]));
                    object->rigid.object.state = 1;
                    flags = object->rigid.object.flags;
                    object->rigid.object.flags = flags | 0x20;
                    object->rigid.object.transform.t[1] = y - 0x8000;
                    object->rigid.velocity.v[0] = (uint32)((sint32)(dir * 4577) / 32);
                    object->rigid.velocity.v[1] = 0;
                    dir = ((object->rigid.object.transform.m[2][2]));
                    object->rigid.velocity.v[2] = (uint32)((sint32)(dir * 4577) / 32);
                    object->rigid.angular_velocity.v[0] = 0;
                    object->rigid.angular_velocity.v[1] = 0;
                    object->rigid.angular_velocity.v[2] = 0;
                    goto count_alive;
                }
            }
        }
        state = (((sint8)object->rigid.object.state));
        if (state == 1 || state == 4)
            goto count_alive;
        target = level_objects.player[PLAYER_SLOT_0];
        memcpy(target_pos.v, target->rigid.object.transform.t, sizeof(target_pos.v));
        memcpy(object_pos.v, object->rigid.object.transform.t, sizeof(object_pos.v));
        distance = vector_distance(&target_pos, &object_pos);
        if ((sint8)match_state.mode == 4)
        {
            memcpy(target_pos.v, level_objects.player[PLAYER_SLOT_1]->rigid.object.transform.t, sizeof(target_pos.v));
            memcpy(object_pos.v, object->rigid.object.transform.t, sizeof(object_pos.v));
            other = vector_distance(&target_pos, &object_pos);
            if (other < distance)
            {
                distance = other;
                target = level_objects.player[PLAYER_SLOT_1];
            }
            else
                target = level_objects.player[PLAYER_SLOT_0];
        }
        else
            target = level_objects.player[PLAYER_SLOT_0];
        object_ref_set(&object->target, &object->rigid.object, target != NULL ? &target->rigid.object : NULL);
        sum = object->controls.throttle_limit * 3 / 4;
        other = ((object->controls.throttle));
        if ((sint32)sum < (sint32)other && (sint32)(uint32)object->speed < 457)
        {
            result = object->controls.throttle_limit;
            object->controls.gear = -1;
            object->controls.steering = 0;
            object->rigid.object.state = 0;
            object->controls.throttle = result >> 2;
            goto check_pickup;
        }
        state = (((sint8)object->rigid.object.state));
        if (state == 0 || (state == 2 && distance > 0x1F4000))
        {
            object->rigid.object.state = 3;
            object->target_id = 0;
            goto enqueue;
        }
        if (object->nodes[VEHICLE_NODE_WEAPON_1] != 0)
        {
            OBJECT *left = object->nodes[VEHICLE_NODE_BODY_0];
            OBJECT *right = object->nodes[VEHICLE_NODE_BODY_2], *middle;
            sum = left != NULL ? left->health : 0;
            middle = object->nodes[VEHICLE_NODE_BODY_1];
            other = right != NULL ? right->health : 0;
            sum += middle != NULL ? middle->health : 0;
            sum += other;
            if ((object->rigid.object.health) < (sint32)sum)
            {
                if (state == 2)
                    ++active;
                else
                    goto enqueue;
                goto check_pickup;
            }
        }
        if (state == 2)
        {
            object->rigid.object.state = 3;
            object->target_id = 0;
        }
        goto check_pickup;
    enqueue:
        XASSERT(count < capacity);
        if (count >= capacity)
            abort();
        candidates[count].vehicle = object;
        candidates[count].distance = distance;
        ++count;
    check_pickup:
        if (object->nodes[VEHICLE_NODE_WEAPON_0] == 0)
            needed = 1;
    count_alive:
        if ((object->rigid.object.flags & 0x4000) != 0 || object->rigid.object.health != 0)
            ++alive;
    advance:
        node = next;
        next = node->next;
    }
    if (needed != 0)
        (void)pickup_fill_weapons(mask != 0 ? mask : 0x7F000000);
    (void)pickup_fill_supplies();
    result = (sint32)active < limit;
    if ((match_state.mode - 2u) < 2)
    {
        free(candidates);
        return result;
    }
    if ((sint32)active < limit)
    {
        uint32 swapped;
        do
        {
            swapped = 0;
            for (i = 0; i + 1 < count; ++i)
            {
                if (candidates[i + 1].distance < candidates[i].distance)
                {
                    struct NPC_CANDIDATE candidate = candidates[i];
                    candidates[i] = candidates[i + 1];
                    candidates[i + 1] = candidate;
                    swapped = 1;
                    break;
                }
            }
        } while (swapped != 0);
        for (i = 0; (sint32)active < limit; ++i)
        {
            result = i < count;
            if (i >= count)
                break;
            ++active;
            candidates[i].vehicle->rigid.object.state = 2;
            result = (sint32)active < limit;
        }
    }
    free(candidates);
    if (alive == 0)
    {
        result = match_result.ticks;
        if (result == 0)
        {
            queued = 0;
            queued_raw = 0;
            if ((sint8)match_state.mode == 0)
            {
                state = (campaign_pending_spawn.kind);
                queued_raw = (uint8)campaign_pending_spawn.kind;
                queued = (sint32)state < 0;
            }
            if (queued != 0)
            {
                uint32 spawn_flags, difficulty, health;
                OBJECT *part;
                const uint8 *name;
                char message[72];
                campaign_pending_spawn.kind = queued_raw & 127;
                target = vehicle_spawn_campaign(&campaign_pending_spawn);
                (void)object_activate(&target->rigid.object);
                spawn_flags = target->rigid.object.flags;
                target->rigid.object.state = 1;
                difficulty = (((sint8)game_options.difficulty));
                target->rigid.object.flags = spawn_flags | 0x40000;
                if (difficulty != 0)
                {
                    health = target->rigid.object.health;
                    health = difficulty == 2 ? health << 1 : (health * 3) >> 1;
                    (void)vehicle_set_health(target, health);
                }
                for (i = 0; i < 3; ++i)
                {
                    part = target->nodes[VEHICLE_NODE_WEAPON_0 + i];
                    if (part != NULL && (sint8)part->state == 6)
                        part->health = part->health << 1;
                }
                state = (campaign_pending_spawn.kind);
                XASSERT(state < GAME_CHARACTER_COUNT);
                if (state >= GAME_CHARACTER_COUNT)
                    abort();
                name = game_characters[state].driver;
                (void)game_format_string((uint8 *)message, 72u, RESULT_TEXT_APPROACHING, name);
                vehicle_play_voice(target);
                return hud_message_center(0, message);
            }
            victory_camera = level_objects.player[PLAYER_SLOT_0]->camera;
            flags = victory_camera->object.flags;
            match_result.win = 1;
            match_result.ticks = 1;
            result = 0x20000;
            victory_camera->object.flags = flags | result;
        }
    }
    return result;
}
