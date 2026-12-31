#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "object.h"
#include "dll/shell.h"
#include "movie.h"
#include "video.h"
#include "psx_gpu.h"
#include "asset_stream.h"
#include "vehicle.h"
#include "text.h"
#include "input.h"
#include "resource.h"
#include "model.h"
#include "terrain.h"
#include "xport.h"
#include "xport_trace.h"
#include "game.h"
#include "psx_spu.h"
#include "psx.h"
#include "online_game.h"

static uint32 vehicle_cycle_weapon(VEHICLE *object, uint32 dir);
static OBJECT *vehicle_cycle_target(VEHICLE *object, OBJECT *prev);

static sint32 control_product(sint32 left, sint32 right)
{
    return left * (uint32)right;
}

static sint32 vehicle_ai_fire_primary(VEHICLE *object)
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
    uint32 volume, voice, result, flags, base, gear;
    const SOUND_BANK *samples;
    sint32 pitch, dir, delta, gain, dot, speed;
    FUNCTION_MARKER(0x8002D054, "SLUS_005.10");
    flags = object->rigid.object.flags;
    base = 0x1F801BF0 + ((uint32)object->rigid.object.voice << 4);
    if ((flags & 0x08000000) != 0)
    {
        volume = audio_pos_volume(object->rigid.object.matrix.t);
        audio_set_voice_volume(((sint8)(uint8)object->rigid.object.voice), volume, volume);
    }
    else
    {
        if ((flags & 0x100000) != 0)
        {
            dir = object->controls.gear;
            XASSERT(dir >= -1 && dir <= 3);
            gear = (uint8)object->controls.gear;
            pitch = control_product(object->speed, vehicle_gear_pitch[dir + 1]) / 4096;
            if (pitch < 768 && dir >= 2)
                object->controls.gear = gear - 1;
            if (pitch >= 2049)
            {
                gear = (uint8)object->controls.gear;
                if (gear < 3)
                    object->controls.gear = gear + 1;
            }
            if (pitch < 768)
                pitch = 768;
        }
        else
            pitch = object->controls.throttle > 0 ? 2048 : 768;
        delta = (sint16)object->engine_pitch;
        delta = pitch - (uint32)delta;
        if (delta < -128)
            delta = -128;
        if (delta > 128)
            delta = 128;
        pitch = (uint32)object->engine_pitch + delta;
        object->engine_pitch = pitch;
#if USE_NET
        if (!online_game_replaying())
#endif
            spu_mmio_write(NULL, base + 4, 2, (uint16)pitch, 3);
        input = input_player(~(uint32)object->rigid.object.id);
        gain = object->engine_gain;
        if ((input->buttons & 0x100) != 0)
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
        volume = audio_pos_volume(object->rigid.object.matrix.t);
        gain = object->engine_gain;
#if USE_NET
        if (!online_game_replaying())
#endif
            spu_mmio_write(NULL, base, 2, (uint16)(control_product(volume & 0xFFFF, gain) / 4096), 3);
        gain = object->engine_gain;
#if USE_NET
        if (!online_game_replaying())
#endif
            spu_mmio_write(NULL, base + 2, 2, (uint16)(control_product((sint32)volume >> 16, gain) / 4096), 3);
    }
    if ((object->rigid.object.flags & 0x400000) != 0)
    {
        voice = audio_find_voice();
        dir = object->rigid.object.matrix.m[1][1];
        samples = audio_playback.main_bank;
        audio_play_at_point(voice, samples, dir > 0 ? 29 : 30, object->rigid.object.matrix.t);
        input_rumble_set_decay(~((sint16)(uint16)object->rigid.object.id), 192, 0, 64);
    }
    flags = object->rigid.object.flags;
    if ((flags & 0x100000) == 0)
        goto clear_skid;
    speed = object->speed;
    if (speed < 3052)
        goto clear_skid;
    {
        dot = control_product(object->rigid.vel.x / 128, object->rigid.object.matrix.m[0][2]);
        dot = dot + (uint32)control_product(object->rigid.vel.y / 128, object->rigid.object.matrix.m[1][2]);
        dot = dot + (uint32)control_product(object->rigid.vel.z / 128, object->rigid.object.matrix.m[2][2]);
        if (dot < 0)
            dot = 0u - dot;
        if (dot < control_product(3072, speed))
        {
            if ((flags & 0x80000) == 0)
            {
                object->rigid.object.flags = flags | 0x80000;
                voice = audio_find_voice();
                samples = audio_playback.main_bank;
                audio_play_at_point(voice, samples, ((random_sound() & 1) != 0 ? 25 : 26), object->rigid.object.matrix.t);
            }
            goto update_auxiliary_voice;
        }
    }
clear_skid:
    object->rigid.object.flags &= ~0x80000;
update_auxiliary_voice:
    voice = object->aux_voice;
    result = voice;
    if (voice != 0)
    {
        base = 0x1F801BF0 + (voice << 4);
        pitch = (sint32)(uint32)object->speed / 2;
        result = pitch < 768;
        if (pitch < 768)
        {
#if USE_NET
            if (!online_game_replaying())
#endif
                spu_mmio_write(NULL, base, 4, 0, 15);
        }
        else
        {
            result = pitch < 3072;
            if (pitch > 3072)
                pitch = 3072;
#if USE_NET
            if (!online_game_replaying())
#endif
                spu_mmio_write(NULL, base + 4, 2, (uint16)pitch, 3);
#if USE_NET
            if (!online_game_replaying())
#endif
                spu_mmio_write(NULL, base, 4, volume, 15);
        }
    }
    return result;
}

static void vehicle_update_sel_weapon(VEHICLE *object, uint32 firing)
{
    uint32 result;
    uint32 delay;
    OBJECT *weapon;
    const OBJECT_HANDLER *callback;
    OBJECT_EVENT owner_event = {0};
    FUNCTION_MARKER(0x8002CE68, "SLUS_005.10");
    owner_event.val_kind = OBJECT_EVENT_OBJECT;
    owner_event.val.object = &object->rigid.object;
    weapon = object->nodes[VEHICLE_NODE_WEAPON_0 + (uint32)object->controls.sel_weapon];
    if (weapon == 0)
        return;
    if (firing != 0 && weapon->counter != 0 && weapon->id == 0)
    {
        callback = weapon->handler;
        result = callback != 0 ? object_event(callback, weapon, 11, &owner_event) : 0;
        weapon->id = result;
        if (object->rigid.object.id > 0 && (weapon->flags & 0x40000) == 0)
        {
            delay = (uint32)(2 - ((sint8)game_difficulty())) << ((object->rigid.object.flags & 0x40000) != 0 ? 5 : 6);
            weapon->id = weapon->id + delay + ((sint32)(random_next() * delay) >> 15);
        }
    }
    else
    {
        callback = weapon->handler;
        if (callback != 0)
            object_event(callback, weapon, 0, &owner_event);
    }
}

uint32 weapons_apply_controls(VEHICLE *object, PAD_INPUT *input)
{
    uint32 buttons, reversed;
    OBJECT *target;
    const OBJECT_HANDLER *callback;
    OBJECT_EVENT owner_event = {0}, charge_event = {0};
    FOLLOW_CAMERA *camera;
    OBJECT *weapon;
    uint32 voice, i, result;
    sint32 status;
    FUNCTION_MARKER(0x8002D494, "SLUS_005.10");
    owner_event.val_kind = OBJECT_EVENT_OBJECT;
    owner_event.val.object = &object->rigid.object;
    charge_event.val_kind = OBJECT_EVENT_SCALAR;
    sint32 feedback = 1;
#if USE_NET
    feedback = !input_players_active() || input_local_port(~(uint32)object->rigid.object.id) == 0;
#endif
    buttons = input->buttons;
    reversed = (buttons & 0x40) != 0 ? 0x20000000 : 0;
    if ((object->rigid.object.flags & 0x20000000) != reversed)
    {
        object->rigid.object.flags ^= 0x20000000;
        target = object->nodes[VEHICLE_NODE_WEAPON_MOUNT];
        target->rot.y = reversed != 0 ? 2048 : 0;
        camera = object->camera;
#if USE_NET
        if (!input_players_active() || (input_local_port(~(uint32)object->rigid.object.id) == 0 && camera != NULL))
#endif
        {
            camera->yaw = reversed != 0 ? 2048 : 0;
            camera->prev_range = 0u - camera->prev_range;
        }
        object_update_matrix(object->nodes[VEHICLE_NODE_WEAPON_MOUNT]);
    }
    if ((buttons & 0x180000) != 0)
    {
        result = vehicle_cycle_weapon(object, (buttons & 0x80000) != 0 ? 1 : 0xFFFFFFFF);
        object->rigid.object.flags &= ~0x10000000;
        if (feedback)
        {
            voice = audio_find_voice();
            audio_start_effect(voice, audio_playback.main_bank, result != 0 ? 22 : 21);
        }
        if (result != 0)
        {
            weapon = object->nodes[VEHICLE_NODE_WEAPON_0 + object->controls.sel_weapon];
            callback = weapon->handler;
            if (callback != 0)
                object_event(callback, weapon, 10, &owner_event);
        }
    }
    if ((object->rigid.object.flags & 0x10000000) == 0)
    {
        if ((game_clock.sim_tick - object->rigid.object.phase & 63) == 0)
            vehicle_update_auto_target(object, 0);
    }
    if ((buttons & 0x200000) != 0)
    {
        target = 0;
        if ((object->rigid.object.flags & 0x10000000) != 0 && (sint16)object->controls.target_lock_timer < 256)
            target = object->target.object;
        object_ref_set(&object->target, &object->rigid.object, vehicle_cycle_target(object, target));
        object->controls.target_lock_timer = 0;
        object->rigid.object.flags |= 0x10000000;
        if (feedback)
        {
            voice = audio_find_voice();
            audio_start_effect(voice, audio_playback.main_bank, 22);
        }
    }
    if (feedback && (buttons & 0x40000) != 0)
    {
        weapon = object->nodes[VEHICLE_NODE_WEAPON_0 + object->controls.sel_weapon];
        if (weapon == 0 || weapon->id != 0)
        {
            voice = audio_find_voice();
            audio_start_effect(voice, audio_playback.main_bank, 21);
        }
    }
    vehicle_update_sel_weapon(object, buttons & 4);
    if ((uint32)object->controls.special_cooldown != 0)
        object->controls.special_cooldown -= 1;
    else if ((buttons & 0x20000) != 0 && (sint32)input->dir_history >= 257)
    {
        for (i = 0; i < 3; ++i)
        {
            weapon = object->nodes[VEHICLE_NODE_WEAPON_0 + i];
            if (weapon == 0 || weapon->counter == 0)
                continue;
            callback = weapon->handler;
            charge_event.val.scalar = input->dir_history;
            status = callback != 0 ? object_event(callback, weapon, 9, &charge_event) : 0;
            if (status == 0)
                continue;
            if (status > 0 || feedback)
            {
                voice = audio_find_voice();
                audio_start_voice_at_point(voice, audio_playback.main_bank, status < 0 ? 21 : 42, object->rigid.object.matrix.t);
            }
            if (status > 0)
                object->controls.special_cooldown = status;
            input->dir_history = 0;
            break;
        }
    }
    target = object->nodes[VEHICLE_NODE_PRIMARY_WEAPON];
    callback = target->handler;
    if (callback != 0)
        object_event(callback, target, (buttons & 2) != 0 ? 11 : 4, &owner_event);
    result = object->controls.target_lock_timer + 8;
    if (((sint16)object->controls.target_lock_timer) < 256)
        object->controls.target_lock_timer = result;
    return result;
}

static uint32 vehicle_update_burnout(VEHICLE *object, uint32 controls)
{
    uint32 voice, counter;
    FUNCTION_MARKER(0x8002EE94, "SLUS_005.10");
    if ((controls & 0xFFFF) != 0)
    {
        if ((controls & 0xFFFF0000) != 0 && (object->rigid.object.flags & 0x100000) != 0)
        {
            if (object->controls.burnout_count > 0 && object->speed < 8392 && object->controls.gear > 0)
            {
                col_apply_impulse(&object->rigid, vehicle_burnout_impulse.v, vehicle_burnout_point.v);
                object->controls.burnout_count = (uint8)-39;
                voice = audio_find_voice();
                audio_play_at_point(voice, audio_playback.main_bank, ((random_sound() & 1) != 0 ? 28 : 27), object->rigid.object.matrix.t);
            }
            if (object->speed < 2288)
            {
                voice = audio_find_voice();
                audio_play_at_point(voice, audio_playback.main_bank, ((random_sound() & 1) != 0 ? 28 : 27), object->rigid.object.matrix.t);
            }
        }
        counter = (uint8)object->controls.burnout_count;
        counter = object->controls.burnout_count < -1 ? counter + 1 : 15;
    }
    else
    {
        counter = (uint8)object->controls.burnout_count - 1;
        if (object->controls.burnout_count <= 0)
            return counter;
    }
    object->controls.burnout_count = counter;
    return counter;
}

static uint32 vehicle_update_special_voice(VEHICLE *object, uint32 controls)
{
    uint32 counter, voice, val;
    const SOUND_BANK *table;
    FUNCTION_MARKER(0x8002C59C, "SLUS_005.10");
    if ((controls & 0xFFFF) == 0)
        return audio_stop_voice(object->rigid.object.voice, 0);
    counter = object->controls.ai_sound_timer - 1 & 0xFFFF;
    object->controls.throttle = 0;
    object->controls.ai_sound_timer = counter;
    if (counter == 0xFFFF)
    {
        voice = object->rigid.object.voice;
        object->rigid.object.flags &= ~0x08000000;
        if (voice == 0)
        {
            object->rigid.object.voice = audio_find_voice();
            voice = object->rigid.object.voice;
        }
#if USE_NET
        if (input_players_active())
            table = object->rigid.object.res->engine_bank;
        else
#endif
            table = res_library[15u - object->rigid.object.id]->sound_bank;
        audio_start_voice(voice, table, 0, 0, 0);
        voice = audio_find_voice();
        table = audio_playback.main_bank;
        return audio_start_voice_at_point(voice, table, 31, object->rigid.object.matrix.t);
    }
    if ((controls & 0xFFFF0000) != 0)
    {
        val = random_next();
        object->controls.ai_sound_timer = (sint32)(val * 5) >> 15 != 0 ? 300 : 19;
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
    sint32 type, steer, dir, amount, factor, delta, val, base_gain;
    uint32 buttons, forward, reverse, controls, passed_controls, flags, flipped = 0, raw, result;
    FOLLOW_CAMERA *camera;
    FUNCTION_MARKER(0x8002EFE0, "SLUS_005.10");
    type = input->type;
    buttons = input->buttons;
    if (type != 2 && type != 3 && type != 4 && type != 5)
        return type < 4 ? 2 : 0;
    if (type == 2)
    {
        forward = object->controls.gear < 0 ? 512 : 256;
        reverse = object->controls.gear < 0 ? 256 : 512;
        if ((buttons & reverse) != 0)
        {
            if (object->speed < 474)
            {
                object->controls.gear = object->controls.gear < 0 ? 1 : -1;
            }
            else
            {
                object->controls.throttle = -object->controls.throttle_limit;
            }
        }
        else
        {
            flags = object->rigid.object.flags;
            controls = buttons & (forward | forward << 16);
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
                    raw = (uint16)object->controls.throttle;
                    object->controls.throttle = object->controls.throttle < 0 ? 0 : raw - 2;
                }
            }
        }
        if ((buttons & 0x1800) == 0)
        {
            raw = (uint16)object->controls.steering;
            amount = control_product(object->controls.steering, object->speed) / 32768;
            object->controls.steering = raw - amount;
            if ((buttons & 0x400) == 0)
                return 0;
            result = -(2 * object->controls.throttle_limit);
            object->controls.throttle = result;
            return result;
        }
        if (object->rigid.object.matrix.m[1][1] <= 0)
        {
            if ((buttons & 0x08000000) != 0)
            {
                result = object->rigid.angular_vel.z - 16384;
                object->rigid.angular_vel.z = result;
                return result;
            }
            if ((buttons & 0x10000000) == 0)
                return 0;
            result = object->rigid.angular_vel.z + 16384;
            object->rigid.angular_vel.z = result;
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
                        amount = control_product(object->rigid.object.matrix.m[0][2], object->rigid.vel.x / 128);
                        amount = amount + (uint32)control_product(object->rigid.object.matrix.m[2][2], object->rigid.vel.z / 128);
                        if (amount < -4997120)
                            flags |= 0x40000000;
                    }
                }
                object->rigid.object.flags = flags;
            }
            flipped = object->rigid.object.flags >> 30 & 1;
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
            result = object->rigid.angular_vel.y + delta;
            object->rigid.angular_vel.y = result;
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
        steer = object->controls.steering;
        if ((buttons & 0x800) != 0 && steer >= 0 || (buttons & 0x800) == 0 && steer <= 0)
            return result;
        base_gain = object->controls.steering_base;
        factor = base_gain + control_product(object->speed, object->controls.steering_speed) / 4096;
        if (factor < 0)
            factor = 0;
        delta = control_product(control_product(2 * flipped - 1, steer), factor) / 16;
        result = object->rigid.angular_vel.y - delta;
        object->rigid.angular_vel.y = result;
        return result;
    }
    if (type == 3)
    {
        object->controls.steering = 5 * (input->axes.val[0] - 128);
        val = input->axes.val[1];
        controls = val >= 129;
        if (((sint8)input->prev_axes.val[1]) >= 0)
            controls |= 0x10000;
        if ((object->rigid.object.flags & 0x08000000) != 0)
        {
            vehicle_update_special_voice(object, controls);
        }
        else
        {
            if (object->controls.gear < 0 && val >= 17)
                object->controls.gear = 1;
            else if ((buttons & 0x100) != 0)
                object->controls.gear = -1;
            amount = object->controls.throttle_limit;
            if (object->controls.gear >= 0)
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
        if ((val >= 33 || val <= -33) && object->camera != NULL
#if USE_NET
            && (!input_players_active() || input_local_port(~(uint32)object->rigid.object.id) < 2)
#endif
        )
        {
            camera = object->camera;
            raw = (uint16)camera->yaw;
            camera->yaw = raw - val / 4;
        }
        val = input->axes.val[3] - 128;
        if ((val >= 33 || val <= -33) && object->camera != NULL
#if USE_NET
            && (!input_players_active() || input_local_port(~(uint32)object->rigid.object.id) < 2)
#endif
        )
        {
            camera = object->camera;
            delta = camera->range + (uint32)(3051 * val / 128);
            amount = object->rigid.object.extent * 2;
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
        controls = buttons & 0x01000100 | raw << 16;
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
                amount = object->controls.throttle_limit;
                amount = control_product(128 - input->axes.val[1], amount) / 128;
            }
            object->controls.throttle = control_product(dir, amount);
            if (object->speed < 474 && object->controls.throttle < -16)
            {
                object->controls.gear = object->controls.gear < 0 ? 1 : -1;
            }
            vehicle_update_burnout(object, controls);
        }
    }
    if (object->rigid.object.matrix.m[1][1] < 0)
    {
        raw = object->rigid.angular_vel.z;
        result = (uint32)(input->axes.val[0] - input->prev_axes.val[0]) << 8;
        object->rigid.angular_vel.z = raw + result;
        return result;
    }
    raw = 0;
    if (type == 3)
        raw = input->axes.val[2] >= 241;
    if (raw != 0 || (buttons & 0x400) != 0)
    {
        if ((object->controls.steering < 0 ? -object->controls.steering : (sint32)object->controls.steering) < 170)
            object->controls.throttle = -(2 * object->controls.throttle_limit);
        raw = object->rigid.angular_vel.y;
        delta = object->controls.steering * 2;
        result = object->controls.gear < 0 ? raw - delta : raw + delta;
    }
    else
    {
        steer = object->controls.steering;
        base_gain = object->controls.steering_base;
        factor = base_gain + control_product(object->speed, object->controls.steering_speed) / 4096;
        if (factor < 0)
            factor = 0;
        raw = object->rigid.angular_vel.y;
        if (object->controls.gear < 0)
            factor = -factor;
        delta = control_product(steer, factor) / 16;
        result = raw + delta;
    }
    object->rigid.angular_vel.y = result;
    return result;
}

static void control_transform_pos(const sint32 *pos, sint32 *output)
{
    uint32 vals[3], high[3], low[3], i;
    FUNCTION_MARKER(0x800432D0, "SLUS_005.10");
    for (i = 0; i < 3; ++i)
    {
        vals[i] = pos[i];
    }
    for (i = 0; i < 3; ++i)
    {
        xport_gte_write_data(9 + i, (sint32)vals[i] >> 15);
    }
    xport_gte_execute(0x41E012);
    for (i = 0; i < 3; ++i)
    {
        high[i] = xport_gte_read_data(25 + i) << 3;
    }
    for (i = 0; i < 3; ++i)
    {
        xport_gte_write_data(9 + i, vals[i] & 0x7FFF);
    }
    xport_gte_execute(0x498012);
    for (i = 0; i < 3; ++i)
    {
        low[i] = xport_gte_read_data(25 + i);
    }
    for (i = 0; i < 3; ++i)
    {
        output[i] = high[i] + low[i];
    }
}

void vehicle_update_auto_target(VEHICLE *object, uint32 clear)
{
    const MATRIX *matrix;
#if USE_NET
    MATRIX aim;
    uint32 axis;
#endif
    OBJECT_NODE *node, *next;
    OBJECT *candidate, *nearest = NULL, *sel = NULL, *prev;
    uint32 minimum = 0xFFFFFFFF, distance, gte_word0, gte_word1, gte_word2;
    OBJECT *weapon;
    const OBJECT_HANDLER *callback;
    OBJECT_EVENT event = {0};
    VECTOR3 src_pos, dst_pos;
    sint32 sel_depth = 0;
    sint32 sel_span = 0;
    VECTOR3 t;
    FUNCTION_MARKER(0x8002EA94, "SLUS_005.10");
    matrix = video_state.split_layout != 0 && object->rigid.object.id == -1 ? &camera_view.saved_view[0] : &camera_view.view;
#if USE_NET
    if (input_players_active())
    {
        matrix_inverse(&object->rigid.object.matrix, &aim);
        if (object->rigid.object.flags & 0x20000000)
        {
            for (axis = 0; axis < 3; ++axis)
            {
                aim.m[0][axis] = -aim.m[0][axis];
                aim.m[2][axis] = -aim.m[2][axis];
            }
            aim.t[0] = 0u - aim.t[0];
            aim.t[2] = 0u - aim.t[2];
        }
        matrix = &aim;
    }
#endif
    memcpy(&gte_word0, ((const uint8 *)matrix), sizeof(gte_word0));
    memcpy(&gte_word1, (const uint8 *)matrix + 4, sizeof(gte_word1));
    xport_gte_write_control(0, gte_word0);
    xport_gte_write_control(1, gte_word1);
    memcpy(&gte_word0, (const uint8 *)matrix + 8, sizeof(gte_word0));
    memcpy(&gte_word1, (const uint8 *)matrix + 12, sizeof(gte_word1));
    memcpy(&gte_word2, (const uint8 *)matrix + 16, sizeof(gte_word2));
    xport_gte_write_control(2, gte_word0);
    xport_gte_write_control(3, gte_word1);
    xport_gte_write_control(4, gte_word2);
    memcpy(&gte_word0, (const uint8 *)matrix + 20, sizeof(gte_word0));
    memcpy(&gte_word1, (const uint8 *)matrix + 24, sizeof(gte_word1));
    xport_gte_write_control(5, gte_word0);
    memcpy(&gte_word2, (const uint8 *)matrix + 28, sizeof(gte_word2));
    xport_gte_write_control(6, gte_word1);
    xport_gte_write_control(7, gte_word2);
    event.val_kind = OBJECT_EVENT_OBJECT;
    event.val.object = NULL;
    node = object_active.head.next;
    next = node->next;
    while (next != 0)
    {
        sint32 span, horizontal, depth;
        candidate = node->object;
        if (candidate != &object->rigid.object && candidate->kind != 3 && (candidate->flags & 0x4000) != 0 &&
#if USE_NET
            (!input_players_active() || candidate->kind != 2 || candidate->counter) &&
#endif
            (candidate->id > 0 || (sint8)match_state.mode == 3
#if USE_NET
             || input_players_active()
#endif
                 ))
        {
            control_transform_pos(candidate->pos.v, t.v);
            span = t.y >> 10;
            if (span < 0)
                span = -span;
            horizontal = t.x >> 10;
            if (horizontal < 0)
                horizontal = -horizontal;
            if (span < horizontal)
                span = horizontal;
            depth = t.z >> 10;
            if (span < depth && (sel == 0 || control_product(sel_depth, span) < control_product(depth, sel_span)))
            {
                sel = candidate;
                sel_span = span;
                sel_depth = depth;
            }
            else if (sel == 0)
            {
                src_pos.x = object->rigid.object.matrix.t[0];
                src_pos.y = object->rigid.object.matrix.t[1];
                src_pos.z = object->rigid.object.matrix.t[2];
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
    if (sel == 0)
        sel = nearest;
    prev = object->target.object;
    if (sel != prev && (sel != 0 || clear != 0))
    {
        object_ref_set(&object->target, &object->rigid.object, sel);
        object->controls.target_lock_timer = 0;
        weapon = object->nodes[VEHICLE_NODE_WEAPON_0 + (uint32)object->controls.sel_weapon];
        if (weapon != 0)
        {
            callback = weapon->handler;
            if (callback != 0)
                object_event(callback, weapon, 10, &event);
        }
    }
}

static OBJECT *object_list_find_nearest_masked(const OBJECT_LIST *list, uint32 mask, const sint32 *pos)
{
    OBJECT_NODE *link = list->head.next, *next = link->next;
    OBJECT *sel = NULL, *object;
    VECTOR3 src_pos, dst_pos;
    uint32 minimum = 0xFFFFFFFF, distance, flags;
    FUNCTION_MARKER(0x80023394, "SLUS_005.10");
    while (next != 0)
    {
        object = link->object;
        link = next;
        if (object->id >= 32)
        {
            flags = object->flags;
            if ((flags & 0x4000) != 0 && (flags & mask) != 0)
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
    FUNCTION_MARKER(0x80021978, "SLUS_005.10");
    while (next != 0)
    {
        object = link->object;
        link = next;
        if (object->id >= minimum && object->id <= maximum)
        {
            if (bounds[0] < object->pos.x && object->pos.x < bounds[1])
            {
                if (bounds[2] < object->pos.z && object->pos.z < bounds[3])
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
    FUNCTION_MARKER(0x80021A30, "SLUS_005.10");
    if (kind == 0)
        return control_area_leaf(&tree->objects, minimum, maximum, bounds);
    XASSERT(kind == 1u || kind == 2u);
    axis = kind == 1 ? 0 : 2;
    split = tree->branch.split;
    if (bounds[axis] < split)
    {
        result = object_tree_find_in_area(tree->branch.child[0], minimum, maximum, bounds);
        if (result != 0)
            return result;
    }
    if (split < bounds[axis + 1])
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
    sint32 bounds[4], minimum;
    FUNCTION_MARKER(0x80022E90, "SLUS_005.10");
    owner_event.val_kind = OBJECT_EVENT_OBJECT;
    owner_event.val.object = &object->rigid.object;
    if ((sint8)match_state.mode != 0 || object->variant < 6)
        return 0;
    weapon = object->nodes[VEHICLE_NODE_WEAPON_0 + object->controls.sel_weapon];
    if (weapon == 0 || weapon->state != 4)
        return 0;
    bounds[0] = object->rigid.object.matrix.t[0] - 1024000;
    bounds[1] = object->rigid.object.matrix.t[0] + 1024000;
    tree = object_tree;
    bounds[2] = object->rigid.object.matrix.t[2] - 1024000;
    minimum = campaign_target_range.min;
    bounds[3] = object->rigid.object.matrix.t[2] + 1024000;
    candidate = object_tree_find_in_area(tree, minimum, campaign_target_range.max, bounds);
    if (candidate == 0)
        return 0;
    original = object->target.object;
    for (idx = 0; idx < 3; ++idx)
    {
        delta = candidate->matrix.t[idx] - original->matrix.t[idx];
        if ((sint32)delta < 0)
            delta = 0 - delta;
        if ((sint32)delta > 1023999)
            return 0;
    }
    object_ref_set(&saved_target, NULL, original);
    object_ref_set(&object->target, &object->rigid.object, candidate);
    callback = weapon->handler;
    result = callback != 0 ? object_event(callback, weapon, 11, &owner_event) : 0;
    delta = random_next() << 7;
    delta *= 2 - ((sint8)game_difficulty());
    weapon->id = result + ((sint32)delta >> 15);
    object_ref_set(&object->target, &object->rigid.object, saved_target.object);
    object_ref_clear(&saved_target);
    return 1;
}

static uint32 vehicle_cycle_weapon(VEHICLE *object, uint32 dir)
{
    uint32 step = dir + 3, attempts = 0, slot;
    FUNCTION_MARKER(0x8002CF90, "SLUS_005.10");
    object->controls.sel_weapon = (sint32)(object->controls.sel_weapon + step) % 3;
    slot = object->controls.sel_weapon;
    if (object->nodes[VEHICLE_NODE_WEAPON_0 + slot] == 0)
    {
        attempts = 1;
        while (attempts < 3)
        {
            object->controls.sel_weapon = (sint32)(object->controls.sel_weapon + step) % 3;
            slot = object->controls.sel_weapon;
            ++attempts;
            if (object->nodes[VEHICLE_NODE_WEAPON_0 + slot] != 0)
            {
                --attempts;
                break;
            }
        }
    }
    return attempts < 2;
}

static sint32 vehicle_ai_seek_res(VEHICLE *object)
{
    OBJECT_EVENT owner_event = {0};
    OBJECT *sel, *weapon, *primary;
    const OBJECT_HANDLER *callback;
    uint32 mask, random, count, firing, mode = 4;
    sint32 delta;
    uint32 idx;
    OBJECT *target;
    sint32 angle, steering, gain, throttle, limit;
    FUNCTION_MARKER(0x8002346C, "SLUS_005.10");
    owner_event.val_kind = OBJECT_EVENT_OBJECT;
    owner_event.val.object = &object->rigid.object;
    if ((game_clock.sim_tick - object->rigid.object.phase & 0x7F) == 0 && (object->navigation.status <= 0 || (object->rigid.object.flags & 0x200000) != 0))
    {
        sel = 0;
        if ((uint16)object->target_id != 0)
            sel = object_list_get_id_first(&object_active, object->target_id);
        if (sel == 0)
        {
            count = object->nodes[VEHICLE_NODE_BODY_0]->counter + object->nodes[VEHICLE_NODE_BODY_1]->counter + object->nodes[VEHICLE_NODE_BODY_2]->counter;
            if (count < object->rigid.object.counter)
            {
                sel = object_list_find_nearest_masked(&object_active, 0x100000, object->rigid.object.matrix.t);
                mask = 0x400000;
                if (sel == 0)
                    sel = object_list_find_nearest_masked(&object_active, mask, object->rigid.object.matrix.t);
            }
            else if (object->nodes[VEHICLE_NODE_WEAPON_1] == 0)
            {
                sel = object_list_find_nearest_masked(&object_active, 0x7F000000, object->rigid.object.matrix.t);
            }
            if (sel == 0)
                sel = object_list_find_nearest_masked(&object_active, 0x7F780000, object->rigid.object.matrix.t);
            if (sel != 0)
            {
                object->target_id = sel->id;
            }
            else
            {
                random = random_next();
                count = object_list_count_eligible(&object_srcs, 0x7F780000);
                sel = object_list_nth_eligible(&object_srcs, 0x7F780000, (sint32)(random * count) >> 15);
            }
            XASSERT(sel != 0u);
        }
        navigation_repath(&object->navigation, object->rigid.object.matrix.t, sel->pos.v);
    }
    object->controls.gear = 1;
    angle = (sint16)navigation_local_heading(&object->rigid.object, &object->navigation, ((uint32)object->speed << 5) + 65536);
    steering = angle > -682 ? angle : -682;
    if (steering >= 682)
        steering = 682;
    object->controls.steering = steering;
    gain = object->controls.steering_base + control_product(object->speed, object->controls.steering_speed) / 4096;
    if (gain <= 0)
        gain = 0;
    object->rigid.angular_vel.y = object->rigid.angular_vel.y + (uint32)(control_product(steering, gain) / 16);
    if (angle < 0)
        angle = -angle;
    throttle = object->controls.throttle;
    limit = object->controls.throttle_limit;
    if (angle >= 342 && object->speed >= 3052)
    {
        throttle = (throttle < 0 ? throttle : 0) - 1;
        if (throttle < -limit)
            throttle = -limit;
    }
    else if (object->speed >= 6867)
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
    if (weapon != 0 && (uint16)weapon->id == 0 && vehicle_ai_fire_campaign_target(object) == 0)
    {
        target = object->target.object;
        for (idx = 0; idx < 3; ++idx)
        {
            delta = object->rigid.object.matrix.t[idx] - target->matrix.t[idx];
            if (delta < 0)
                delta = -delta;
            if (delta > 1228799)
                break;
        }
        if (idx == 3)
        {
            callback = weapon->handler;
            firing = callback != 0 ? object_event(callback, weapon, 12, &owner_event) : 0;
            vehicle_update_sel_weapon(object, firing);
            if (firing == 0 || (random_next() & 7) == 0)
                vehicle_cycle_weapon(object, 1);
            if (primary->state != 0)
            {
                mode = 11;
            }
            else if (firing == 0)
            {
                callback = primary->handler;
                if (callback != 0 && object_event(callback, primary, 12, &owner_event) != 0)
                    mode = 11;
            }
        }
    }
    callback = primary->handler;
    return callback != 0 ? object_event(callback, primary, mode, &owner_event) : 0;
}

static sint32 vehicle_ai_drive_straight(VEHICLE *object)
{
    OBJECT_EVENT owner_event = {0};
    OBJECT *weapon;
    const OBJECT_HANDLER *callback;
    uint32 mode = 11, result, x, z, flags;
    FUNCTION_MARKER(0x80022D54, "SLUS_005.10");
    owner_event.val_kind = OBJECT_EVENT_OBJECT;
    owner_event.val.object = &object->rigid.object;
    x = object->rigid.object.matrix.t[0];
    z = object->rigid.object.matrix.t[2];
    if (navigation_cell_flags(x, z) != 0)
    {
        navigation_repath(&object->navigation, object->rigid.object.matrix.t, object->target.object->matrix.t);
        flags = object->rigid.object.flags;
        object->rigid.object.state = 3;
        object->rigid.object.flags = flags & 0xFFFFFFDF;
    }
    weapon = object->nodes[VEHICLE_NODE_PRIMARY_WEAPON];
    object->controls.steering = 0;
    object->controls.throttle = 60;
    if (weapon->state == 0)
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
    uint32 firing = 0, mode = 4, result;
    sint32 angle, steering, gain, throttle;
    int ready;
    sint32 base_gain;
    FUNCTION_MARKER(0x8002305C, "SLUS_005.10");
    owner_event.val_kind = OBJECT_EVENT_OBJECT;
    owner_event.val.object = &object->rigid.object;
    if ((game_clock.sim_tick - object->rigid.object.phase & 0x7F) == 0 && (object->navigation.status <= 0 || (object->rigid.object.flags & 0x200000) != 0))
    {
        navigation_repath(&object->navigation, object->rigid.object.matrix.t, object->target.object->matrix.t);
    }
    object->controls.gear = 1;
    angle = (sint16)navigation_local_heading(&object->rigid.object, &object->navigation, ((uint32)object->speed << 5) + 65536);
    steering = angle < -682 ? -682 : (angle > 682 ? 682 : angle);
    object->controls.steering = steering;
    base_gain = object->controls.steering_base;
    gain = base_gain + control_product(object->speed, object->controls.steering_speed) / 4096;
    if (gain <= 0)
        gain = 0;
    object->rigid.angular_vel.y = object->rigid.angular_vel.y + (uint32)(control_product(steering, gain) / 16);
    if (angle < 0)
        angle = -angle;
    if (angle >= 342)
    {
        if (object->speed >= 3052)
        {
            throttle = object->controls.throttle;
            throttle = (throttle < 0 ? throttle : 0) - 1;
            if (throttle < -object->controls.throttle_limit)
                throttle = -object->controls.throttle_limit;
            goto store_throttle;
        }
    }
    if (object->speed >= 6867)
    {
        throttle = object->controls.throttle - 1;
        if (throttle < -object->controls.throttle_limit)
            throttle = -object->controls.throttle_limit;
    }
    else
    {
        throttle = object->controls.throttle;
        throttle = (throttle > 0 ? throttle : 0) + 1;
        if (throttle > object->controls.throttle_limit)
            throttle = object->controls.throttle_limit;
    }
store_throttle:
    object->controls.throttle = throttle;
    weapon = object->nodes[VEHICLE_NODE_WEAPON_0 + object->controls.sel_weapon];
    ready = weapon != 0 && weapon->id == 0;
    if (ready && vehicle_ai_fire_campaign_target(object) == 0)
    {
        callback = weapon->handler;
        if (callback != 0 && object_event(callback, weapon, 12, &owner_event) != 0)
            firing = 1;
    }
    vehicle_update_sel_weapon(object, firing);
    primary = object->nodes[VEHICLE_NODE_PRIMARY_WEAPON];
    if (primary->state != 0)
    {
        mode = 11;
    }
    else if (firing == 0)
    {
        callback = primary->handler;
        if (callback != 0 && object_event(callback, primary, 12, &owner_event) != 0)
            mode = 11;
    }
    callback = primary->handler;
    result = callback != 0 ? object_event(callback, primary, mode, &owner_event) : 0;
    if (ready)
    {
        if (firing == 0)
            return vehicle_cycle_weapon(object, 1);
        result = random_next() & 7;
        if (result == 0)
            return vehicle_cycle_weapon(object, 1);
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
    uint32 nearest_distance = 0xFFFFFFFF, farther_distance = 0xFFFFFFFF;
    FUNCTION_MARKER(0x8002ED34, "SLUS_005.10");
    threshold = 0;
    if (prev != NULL)
    {
        src_pos.x = object->rigid.object.matrix.t[0];
        src_pos.y = object->rigid.object.matrix.t[1];
        src_pos.z = object->rigid.object.matrix.t[2];
        dst_pos = prev->pos;
        threshold = vector_distance(&src_pos, &dst_pos);
    }
    node = object_active.head.next;
    next = node->next;
    while (next != 0)
    {
        candidate = node->object;
        if (candidate != &object->rigid.object && candidate->kind != 3 && (candidate->flags & 0x4000) != 0 &&
#if USE_NET
            (!input_players_active() || candidate->kind != 2 || candidate->counter) &&
#endif
            (candidate->id > 0 || (sint8)match_state.mode == 3
#if USE_NET
             || input_players_active()
#endif
                 ))
        {
            src_pos.x = object->rigid.object.matrix.t[0];
            src_pos.y = object->rigid.object.matrix.t[1];
            src_pos.z = object->rigid.object.matrix.t[2];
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
    return farther != 0 ? farther : nearest;
}

static void vehicle_update_ai(VEHICLE *object)
{
    FUNCTION_MARKER(0x80023940, "SLUS_005.10");
#if USE_NET
    if (input_players_active() && object->rigid.object.state >= VEHICLE_AI_DRIVE_STRAIGHT && object->rigid.object.state <= VEHICLE_AI_SEEK_RESOURCE && object->target.object == NULL)
    {
        vehicle_update_auto_target(object, 1);
        if (object->target.object == NULL)
        {
            object->controls.steering = 0;
            object->controls.throttle = 0;
            return;
        }
    }
#endif
    switch (object->rigid.object.state)
    {
        case VEHICLE_AI_DRIVE_STRAIGHT:
            vehicle_ai_drive_straight(object);
            break;
        case VEHICLE_AI_PURSUE_TARGET:
            vehicle_ai_pursue_target(object);
            break;
        case VEHICLE_AI_SEEK_RESOURCE:
            vehicle_ai_seek_res(object);
            break;
        case VEHICLE_AI_FIRE_PRIMARY:
            vehicle_ai_fire_primary(object);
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
    psx_format_arguments(xport_host_ref(message), xport_host_ref((void *)expected), xport_host_ref((void *)text_format_defaults), vehicle_message_argument, arguments);
}

static sint32 vehicle_update_callback(OBJECT *base, uint32 reason, const OBJECT_EVENT *event)
{
    VEHICLE *object = (VEHICLE *)base;
    uint32 update = reason == 0 && event != NULL ? event->val.scalar : 0;
    const uint32 gp = 0x80065304;
    PAD_INPUT *player_state;
    const TERRAIN_SURFACE *surface;
    uint32 channel, kind;
    uint32 count, timer, val, cur;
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
        return vehicle_handle_col(object, event->contact);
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
        surface = terrain_surface_at(object->rigid.object.matrix.t[0], object->rigid.object.matrix.t[2]);
        player_state = input_player(~(uint32)object->rigid.object.id);
        if ((sint16)surface->properties[3] == 7)
        {
            object->rigid.vel.x = -object->rigid.vel.x;
            object->rigid.vel.y = -object->rigid.vel.y;
            object->rigid.vel.z = -object->rigid.vel.z;
        }
        if ((object->rigid.object.flags & 0x200000) == 0)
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
                audio_stop_voice(object->aux_voice, cur);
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
            vehicle_update_audio(object);
    }
    else
    {
        count = object->controls.ai_sound_timer;
        if (count == 0)
            vehicle_update_ai(object);
        else
        {
            count = count - 1 & 0xFFFF;
            object->controls.ai_sound_timer = count;
            if (count == 0)
            {
                audio_start_voice_at_point(object->rigid.object.voice, audio_playback.main_bank, 31, object->rigid.object.matrix.t);
                object->rigid.object.voice = 0;
                object->rigid.object.flags &= 0xF7FFFFFF;
            }
            else if (update != 0)
            {
                val = audio_pos_volume(object->rigid.object.matrix.t);
                audio_set_voice_volume(object->rigid.object.voice, val, val);
            }
        }
    }
    timer = object->controls.combo_timer;
    if (timer != 0)
    {
        timer = timer - 1 & 0xFF;
        object->controls.combo_timer = timer;
        if (timer == 0 && object->controls.combo_count != 0)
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
        val = object->rigid.object.flags & 0xFFFE7FFF;
        if ((object->rigid.object.flags & 0x10000) != 0)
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
    uint32 voice, character;
    const RESOURCE *res;
    const SOUND_BANK *bank;
    FUNCTION_MARKER(0x8002D44C, "SLUS_005.10");
    voice = audio_find_voice();
    res = object->rigid.object.res;
    character = object->variant;
    bank = res->sound_bank;
    XASSERT(character < VEHICLE_VARIANT_COUNT);

    return audio_vehicle_effect(object, voice, bank, samples[character]);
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
    limit = (match_state.cheats & 0x1000) != 0 ? 3 : ((sint8)game_difficulty() != 0 ? 2 : 1);
#if USE_NET
    if (online_game_active())
        limit = NET_SESSION_CAPACITY;
#endif
    state = ((sint8)match_state.mode);
    game_flow.npc_ticks += 1;
    if (state == 1 || state == 4)
        vehicle_spawn_opponents();
    capacity = object_list_count(&object_active);
    XASSERT(capacity <= (size_t)-1 / sizeof(*candidates));
    candidates = capacity != 0 ? malloc(capacity * sizeof(*candidates)) : NULL;
    XASSERT((capacity == 0) || (candidates != NULL));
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
                    if (weapon->counter >= 2 * (uint32)weapon->attrib)
                        mask &= ~(0x01000000u << (((sint8)weapon->state) & 31u));
                }
            }
            goto advance;
        }
        if (object->rigid.object.counter == 0)
            goto count_alive;
        flags = object->rigid.object.flags;
        if ((flags & 0x02000000) != 0)
            goto count_alive;
        if ((sint16)(uint16)object->rigid.object.matrix.m[1][1] < 0)
        {
            object->rigid.angular_vel.z += 65536;
            goto count_alive;
        }
        if ((flags & 0x200000) != 0)
        {
            uint32 outside;
            x = object->rigid.object.matrix.t[0];
            outside = x < game_flow.level_bounds.x_min || game_flow.level_bounds.x_max < x;
            if (outside == 0)
            {
                z = object->rigid.object.matrix.t[2];
                outside = z < game_flow.level_bounds.z_min || game_flow.level_bounds.z_max < z || (sint16)terrain_surface_at(x, z)->properties[3] == 7;
            }
            if (outside != 0)
            {
                if (object->rigid.object.state != 1 || (game_flow.npc_ticks & 3) == 0)
                {
                    OBJECT *src = object_src_find_nearest(object->rigid.object.matrix.t);
                    uint32 dir;
                    memmove(&object->rigid.object.matrix, &src->matrix, sizeof(object->rigid.object.matrix));
                    dir = object->rigid.object.matrix.m[0][2];
                    object->rigid.object.state = 1;
                    object->rigid.object.flags |= 0x20;
                    object->rigid.object.matrix.t[1] -= 32768;
                    object->rigid.vel.x = (sint32)(dir * 4577) / 32;
                    object->rigid.vel.y = 0;
                    object->rigid.vel.z = (sint32)((uint32)object->rigid.object.matrix.m[2][2] * 4577) / 32;
                    object->rigid.angular_vel.x = 0;
                    object->rigid.angular_vel.y = 0;
                    object->rigid.angular_vel.z = 0;
                    goto count_alive;
                }
            }
        }
        if ((uint32)object->rigid.object.state == 1 || (uint32)object->rigid.object.state == 4)
            goto count_alive;
#if USE_NET
        if (online_game_active())
        {
            target = online_game_target(&object->rigid.object);
            if (target == NULL)
            {
                object_ref_clear(&object->target);
                goto count_alive;
            }
        }
        else
#endif
            target = level_objects.player[PLAYER_SLOT_0];
        target_pos.x = target->rigid.object.matrix.t[0];
        target_pos.y = target->rigid.object.matrix.t[1];
        target_pos.z = target->rigid.object.matrix.t[2];
        object_pos.x = object->rigid.object.matrix.t[0];
        object_pos.y = object->rigid.object.matrix.t[1];
        object_pos.z = object->rigid.object.matrix.t[2];
        distance = vector_distance(&target_pos, &object_pos);
        if ((sint8)match_state.mode == 4)
        {
            memcpy(target_pos.v, level_objects.player[PLAYER_SLOT_1]->rigid.object.matrix.t, sizeof(target_pos.v));
            object_pos.x = object->rigid.object.matrix.t[0];
            object_pos.y = object->rigid.object.matrix.t[1];
            object_pos.z = object->rigid.object.matrix.t[2];
            other = vector_distance(&target_pos, &object_pos);
            if (other < distance)
            {
                distance = other;
                target = level_objects.player[PLAYER_SLOT_1];
            }
            else
                target = level_objects.player[PLAYER_SLOT_0];
        }
        object_ref_set(&object->target, &object->rigid.object, target != NULL ? &target->rigid.object : NULL);
        if (object->controls.throttle_limit * 3 / 4 < (sint32)(uint32)object->controls.throttle && (sint32)(uint32)object->speed < 457)
        {
            object->controls.gear = -1;
            object->controls.steering = 0;
            object->rigid.object.state = 0;
            object->controls.throttle = (uint32)object->controls.throttle_limit >> 2;
            goto check_pickup;
        }
        state = object->rigid.object.state;
        if (state == 0 || state == 2 && distance > 0x1F4000)
        {
            object->rigid.object.state = 3;
            object->target_id = 0;
            goto enqueue;
        }
        if (object->nodes[VEHICLE_NODE_WEAPON_1] != 0)
        {
            OBJECT *left = object->nodes[VEHICLE_NODE_BODY_0];
            OBJECT *right = object->nodes[VEHICLE_NODE_BODY_2], *middle;
            sum = left != NULL ? left->counter : 0;
            middle = object->nodes[VEHICLE_NODE_BODY_1];
            sum += middle != NULL ? middle->counter : 0;
            sum += (uint32)(right != NULL ? right->counter : 0);
            if (object->rigid.object.counter < (sint32)sum)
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
        candidates[count].vehicle = object;
        candidates[count].distance = distance;
        ++count;
    check_pickup:
        if (object->nodes[VEHICLE_NODE_WEAPON_0] == 0)
            needed = 1;
    count_alive:
        if ((object->rigid.object.flags & 0x4000) != 0 || object->rigid.object.counter != 0)
            ++alive;
    advance:
        node = next;
        next = node->next;
    }
    if (needed != 0)
        pickup_fill_weapons(mask != 0 ? mask : 0x7F000000);
    pickup_fill_supplies();
    result = (sint32)active < limit;
    if (match_state.mode - 2u < 2)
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
#if USE_NET
    if (online_game_active())
        return result;
#endif
    if (alive == 0)
    {
        result = match_result.ticks;
        if (result == 0)
        {
            queued = 0;
            queued_raw = 0;
            if ((sint8)match_state.mode == 0)
            {
                queued_raw = (uint8)campaign_pending_spawn.kind;
                queued = (sint32)(uint32)campaign_pending_spawn.kind < 0;
            }
            if (queued != 0)
            {
                uint32 difficulty, health;
                OBJECT *part;
                const uint8 *name;
                char message[72];
                campaign_pending_spawn.kind = queued_raw & 127;
                target = vehicle_spawn_campaign(&campaign_pending_spawn);
                object_activate(&target->rigid.object);
                target->rigid.object.state = 1;
                difficulty = ((sint8)game_difficulty());
                target->rigid.object.flags |= 0x40000;
                if (difficulty != 0)
                {
                    health = target->rigid.object.counter;
                    health = difficulty == 2 ? health << 1 : (health * 3) >> 1;
                    vehicle_set_health(target, health);
                }
                for (i = 0; i < 3; ++i)
                {
                    part = target->nodes[VEHICLE_NODE_WEAPON_0 + i];
                    if (part != NULL && part->state == 6)
                        part->counter <<= 1;
                }
                state = campaign_pending_spawn.kind;
                XASSERT(state < GAME_CHARACTER_COUNT);

                name = game_characters[state].driver;
                game_format_string((uint8 *)message, 72, RESULT_TEXT_APPROACHING, name);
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
