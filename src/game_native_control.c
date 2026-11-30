#include "batch.h"
#include "game_diagnostics.h"
#include "psx.h"
#include <stdio.h>
#include <stdlib.h>

void sub_80045088(uint32 allocation);
uint32 sub_800116F4(uint32 bytes);
uint32 sub_8001FFD4(uint32 list, uint32 kind);
uint32 sub_80020120(uint32 list, uint32 mask);
uint32 sub_80020190(uint32 list, uint32 mask, uint32 index);
uint32 sub_80015368(uint32 text);
uint32 sub_80016AAC(uint32 first, uint32 second);
uint32 sub_8002EA94(uint32 object, uint32 clear);
uint32 sub_8004410C(void);
uint32 sub_80017160(void);
void sub_8004483C(uint32 voice, uint32 table, uint32 sample, uint32 position);
uint32 sub_8004445C(uint32 voice, uint32 table, uint32 sample);
uint32 sub_800447E8(uint32 voice, uint32 table, uint32 sample, uint32 position);
uint32 sub_8001D708(uint32 object);
uint32 sub_800446DC(uint32 position);
uint32 sub_80044574(uint32 voice, uint32 volume, uint32 incoming_v0);
uint32 v8_native_terrain_call3(uint32 callback, uint32 object, uint32 mode, uint32 value);
void inverse_rotate_host_vector(uint32 matrix, const sint32 *source, sint32 *destination);
uint32 v8_native_17594(uint32 object, const sint32 *impulse, uint32 point);
uint32 sub_800441C8(uint32 voice, uint32 incoming_v0);
uint32 sub_800443C8(uint32 voice, uint32 table, uint32 sample, uint32 volume, uint32 incoming_v0);

static sint32 control_product(sint32 first, sint32 second)
{
    return (sint32)((uint32)first * (uint32)second);
}

static void control_missing(const char *name)
{
    V8_DEBUG_FPRINTF(stderr, "Missing vehicle control dependency %s\n", name);
    abort();
}

uint32 sub_80012068(uint32 lane, uint32 strength, uint32 secondary, uint32 duration)
{
    uint32 base = 0x80065940u + (lane << 3);
    FUNCTION_MARKER(0x80012068u, "SLUS_005.10");
    w_u8(base + 5u, strength);
    w_u8(base + 6u, secondary);
    w_u8(base + 7u, duration);
    return 0x80065940u;
}

uint32 sub_80022E38(uint32 object)
{
    uint32 weapon, callback;
    FUNCTION_MARKER(0x80022E38, "SLUS_005.10");
    if (r_s32(0x80065310) >= 61)
        w_u8(object + 8, 1);
    weapon = r_u32(object + 268);
    w_u16(object + 164, 0);
    w_u16(object + 166, 60);
    callback = r_u32(weapon + 100);
    return callback != 0 ? v8_native_terrain_call3(callback, weapon, 11, object) : 0;
}

uint32 sub_8002D054(uint32 object, uint32 incoming_s1)
{
    uint32 volume = incoming_s1, voice, input, result, flags, base, coefficient, gear;
    uint32 sample, samples, buttons, previous_pitch;
    sint32 initial_voice;
    sint32 pitch, direction, delta, gain, dot, speed;
    int special;
    FUNCTION_MARKER(0x8002D054u, "SLUS_005.10");
    initial_voice = r_s8(object + 5u);
    flags = r_u32(object);
    base = 0x1F801BF0u + ((uint32)initial_voice << 4);
    special = (flags & 0x08000000u) != 0u;
    if (special)
    {
        uint32 spatial_volume = sub_800446DC(object + 36u);
        sub_80044574((uint32)(sint32)(sint8)r_u8(object + 5u), spatial_volume, spatial_volume);
    }
    else
    {
        if ((flags & 0x100000u) != 0u)
        {
            direction = r_s8(object + 178u);
            coefficient = r_u16(0x8005EC68u + 2u * (uint32)(direction + 1));
            speed = r_s32(object + 140u);
            gear = r_u8(object + 178u);
            pitch = control_product(speed, coefficient) / 4096;
            if (pitch < 768 && direction >= 2)
                w_u8(object + 178u, gear - 1u);
            if (pitch >= 2049)
            {
                gear = r_u8(object + 178u);
                if (gear < 3u)
                    w_u8(object + 178u, gear + 1u);
            }
            if (pitch < 768)
                pitch = 768;
        }
        else
            pitch = r_s16(object + 166u) > 0 ? 2048 : 768;
        delta = r_s16(object + 212u);
        previous_pitch = r_u16(object + 212u);
        delta = (sint32)((uint32)pitch - (uint32)delta);
        if (delta < -128)
            delta = -128;
        if (delta > 128)
            delta = 128;
        pitch = (sint32)(previous_pitch + (uint32)delta);
        w_u16(object + 212u, pitch);
        w_u16(base + 4u, pitch);
        input = 0x80065C28u + 24u * ~(uint32)(sint32)(sint16)r_u16(object + 6u);
        buttons = r_u32(input + 8u);
        gain = r_s16(object + 214u);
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
        w_u16(object + 214u, gain);
        volume = sub_800446DC(object + 36u);
        gain = r_s16(object + 214u);
        w_u16(base, control_product(volume & 0xFFFFu, gain) / 4096);
        gain = r_s16(object + 214u);
        w_u16(base + 2u, control_product((sint32)volume >> 16, gain) / 4096);
    }
    if ((r_u32(object) & 0x400000u) != 0u)
    {
        voice = sub_8004410C();
        direction = r_s16(object + 24u);
        samples = r_u32(0x800658FCu);
        sub_8004483C(voice, samples, direction > 0 ? 29u : 30u, object + 36u);
        (void)sub_80012068(~(uint32)(sint32)(sint16)r_u16(object + 6u), 192u, 0u, 64u);
    }
    flags = r_u32(object);
    if ((flags & 0x100000u) == 0u)
        goto clear_skid;
    speed = r_s32(object + 140u);
    if (speed < 3052)
        goto clear_skid;
    {
        sint32 velocity, axis, component;
        velocity = r_s32(object + 128u);
        axis = r_s16(object + 20u);
        dot = control_product(velocity / 128, axis);
        velocity = r_s32(object + 132u);
        axis = r_s16(object + 26u);
        component = control_product(velocity / 128, axis);
        dot = (sint32)((uint32)dot + (uint32)component);
        velocity = r_s32(object + 136u);
        axis = r_s16(object + 32u);
        component = control_product(velocity / 128, axis);
        dot = (sint32)((uint32)dot + (uint32)component);
        if (dot < 0)
            dot = (sint32)(0u - (uint32)dot);
        if (dot < control_product(3072, speed))
        {
            if ((flags & 0x80000u) == 0u)
            {
                w_u32(object, flags | 0x80000u);
                voice = sub_8004410C();
                sample = (sub_80017160() & 1u) != 0u ? 25u : 26u;
                samples = r_u32(0x800658FCu);
                sub_8004483C(voice, samples, sample, object + 36u);
            }
            goto update_auxiliary_voice;
        }
    }
clear_skid:
    w_u32(object, r_u32(object) & ~0x80000u);
update_auxiliary_voice:
    voice = r_u8(object + 211u);
    result = voice;
    if (voice != 0u)
    {
        base = 0x1F801BF0u + (voice << 4);
        pitch = (sint32)r_u32(object + 140u) / 2;
        result = pitch < 768;
        if (pitch < 768)
            w_u32(base, 0u);
        else
        {
            result = pitch < 3072;
            if (pitch > 3072)
                pitch = 3072;
            w_u16(base + 4u, pitch);
            w_u32(base, volume);
        }
    }
    return result;
}

void sub_8002CE68(uint32 object, uint32 firing)
{
    uint32 slot, weapon, callback, result, flags, delay, product, cooldown;
    sint32 difficulty;
    FUNCTION_MARKER(0x8002CE68, "SLUS_005.10");
    slot = r_u8(object + 179);
    weapon = r_u32(object + 272 + 4 * slot);
    if (weapon == 0)
        return;
    if (firing != 0 && r_u16(weapon + 12) != 0 && r_s16(weapon + 6) == 0)
    {
        callback = r_u32(weapon + 100);
        result = callback != 0 ? v8_native_terrain_call3(callback, weapon, 11, object) : 0;
        w_u16(weapon + 6, result);
        if (r_s16(object + 6) > 0 && (r_u32(weapon) & 0x40000) == 0)
        {
            difficulty = r_s8(0x8006531A);
            flags = r_u32(object);
            delay = (uint32)(2 - difficulty) << ((flags & 0x40000) != 0 ? 5 : 6);
            product = sub_80017160() * delay;
            cooldown = r_u16(weapon + 6);
            w_u16(weapon + 6, cooldown + delay + (uint32)((sint32)product >> 15));
        }
    }
    else
    {
        callback = r_u32(weapon + 100);
        if (callback != 0)
            (void)v8_native_terrain_call3(callback, weapon, 0, object);
    }
}

uint32 sub_8002CF90(uint32 object, uint32 direction);
uint32 sub_8002ED34(uint32 object, uint32 previous);

uint32 sub_8002D494(uint32 object, uint32 input)
{
    uint32 buttons, flags, reversed, target, camera, callback, phase, tick, charge;
    sint32 timer;
    uint32 weapon, voice, counter, i, result;
    FUNCTION_MARKER(0x8002D494u, "SLUS_005.10");
    buttons = r_u32(input + 8u);
    flags = r_u32(object);
    reversed = (buttons & 0x40u) != 0u ? 0x20000000u : 0u;
    if ((flags & 0x20000000u) != reversed)
    {
        w_u32(object, flags ^ 0x20000000u);
        target = r_u32(object + 248u);
        w_u16(target + 66u, reversed != 0u ? 2048u : 0u);
        camera = r_u32(object + 224u);
        w_u16(camera + 142u, reversed != 0u ? 2048u : 0u);
        camera = r_u32(object + 224u);
        w_u32(camera + 152u, 0u - r_u32(camera + 152u));
        (void)sub_8001D708(r_u32(object + 248u));
    }
    if ((buttons & 0x180000u) != 0u)
    {
        result = sub_8002CF90(object, (buttons & 0x80000u) != 0u ? 1u : 0xFFFFFFFFu);
        w_u32(object, r_u32(object) & ~0x10000000u);
        voice = sub_8004410C();
        (void)sub_8004445C(voice, r_u32(0x800658FCu), result != 0u ? 22u : 21u);
        if (result != 0u)
        {
            weapon = r_u32(object + 272u + r_u8(object + 179u) * 4u);
            callback = r_u32(weapon + 100u);
            if (callback != 0u)
                (void)v8_native_terrain_call3(callback, weapon, 10u, object);
        }
    }
    if ((r_u32(object) & 0x10000000u) == 0u)
    {
        phase = r_u8(object + 9u);
        tick = r_u32(0x80065310u);
        if (((tick - phase) & 63u) == 0u)
            (void)sub_8002EA94(object, 0u);
    }
    if ((buttons & 0x200000u) != 0u)
    {
        target = 0u;
        if ((r_u32(object) & 0x10000000u) != 0u && r_s16(object + 188u) < 256)
            target = r_u32(object + 228u);
        w_u32(object + 228u, sub_8002ED34(object, target));
        w_u16(object + 188u, 0u);
        w_u32(object, r_u32(object) | 0x10000000u);
        voice = sub_8004410C();
        (void)sub_8004445C(voice, r_u32(0x800658FCu), 22u);
    }
    if ((buttons & 0x40000u) != 0u)
    {
        weapon = r_u32(object + 272u + r_u8(object + 179u) * 4u);
        if (weapon == 0u || r_s16(weapon + 6u) != 0)
        {
            voice = sub_8004410C();
            (void)sub_8004445C(voice, r_u32(0x800658FCu), 21u);
        }
    }
    sub_8002CE68(object, buttons & 4u);
    counter = r_u16(object + 174u);
    if (counter != 0u)
        w_u16(object + 174u, counter - 1u);
    else if ((buttons & 0x20000u) != 0u && r_s32(input + 4u) >= 257)
    {
        for (i = 0u; i < 3u; ++i)
        {
            weapon = r_u32(object + 272u + i * 4u);
            if (weapon == 0u || r_u16(weapon + 12u) == 0u)
                continue;
            callback = r_u32(weapon + 100u);
            charge = r_u32(input + 4u);
            result = callback != 0u ? v8_native_terrain_call3(callback, weapon, 9u, charge) : 0u;
            if (result == 0u)
                continue;
            voice = sub_8004410C();
            (void)sub_800447E8(voice, r_u32(0x800658FCu), (sint32)result < 0 ? 21u : 42u, object + 36u);
            if ((sint32)result > 0)
                w_u16(object + 174u, result);
            w_u32(input + 4u, 0u);
            break;
        }
    }
    target = r_u32(object + 268u);
    callback = r_u32(target + 100u);
    if (callback != 0u)
        (void)v8_native_terrain_call3(callback, target, (buttons & 2u) != 0u ? 11u : 4u, object);
    timer = r_s16(object + 188u);
    counter = r_u16(object + 188u);
    result = counter + 8;
    if (timer < 256)
        w_u16(object + 188u, result);
    return result;
}

uint32 sub_8002EE94(uint32 object, uint32 controls)
{
    uint32 voice, sample, counter;
    sint32 signed_counter;
    FUNCTION_MARKER(0x8002EE94u, "SLUS_005.10");
    if ((controls & 0xFFFFu) != 0u)
    {
        if ((controls & 0xFFFF0000u) != 0u && (r_u32(object) & 0x100000u) != 0u)
        {
            if (r_s8(object + 181u) > 0 && r_s32(object + 140u) < 8392 && r_s8(object + 178u) > 0)
            {
                (void)v8_native_17594(object, (const sint32 *)psx_addr(0x80065748u, 12u), 0x80065754u);
                w_u8(object + 181u, (uint8)-39);
                voice = sub_8004410C();
                sample = (sub_80017160() & 1u) != 0u ? 28u : 27u;
                sub_8004483C(voice, r_u32(0x800658FCu), sample, object + 36u);
            }
            if (r_s32(object + 140u) < 2288)
            {
                voice = sub_8004410C();
                sample = (sub_80017160() & 1u) != 0u ? 28u : 27u;
                sub_8004483C(voice, r_u32(0x800658FCu), sample, object + 36u);
            }
        }
        signed_counter = r_s8(object + 181u);
        counter = r_u8(object + 181u);
        counter = signed_counter < -1 ? counter + 1 : 15;
    }
    else
    {
        signed_counter = r_s8(object + 181u);
        counter = r_u8(object + 181u) - 1u;
        if (signed_counter <= 0)
            return counter;
    }
    w_u8(object + 181u, counter);
    return counter;
}

uint32 sub_8002C59C(uint32 object, uint32 controls)
{
    uint32 counter, voice, value, table, flags;
    FUNCTION_MARKER(0x8002C59C, "SLUS_005.10");
    if ((controls & 0xFFFF) == 0)
        return sub_800441C8(r_s8(object + 5), 0);
    counter = (r_u16(object + 176) - 1) & 0xFFFF;
    w_u16(object + 166, 0);
    w_u16(object + 176, counter);
    if (counter == 0xFFFF)
    {
        flags = r_u32(object);
        voice = r_s8(object + 5);
        w_u32(object, flags & ~0x08000000);
        if (voice == 0)
        {
            value = sub_8004410C();
            w_u8(object + 5, value);
            voice = (sint8)value;
        }
        value = r_u32(0x800737A0 + ((15 - (uint32)r_s16(object + 6)) << 2));
        table = r_u32(value + 8);
        sub_800443C8(voice, table, 0, 0, value);
        voice = sub_8004410C();
        table = r_u32(0x800658FC);
        return sub_800447E8(voice, table, 31, object + 36);
    }
    if ((controls & 0xFFFF0000) != 0)
    {
        value = sub_80017160();
        w_u16(object + 176, ((sint32)(value * 5) >> 15) != 0 ? 300 : 19);
        voice = r_s8(object + 5);
        if (voice == 0)
        {
            value = sub_8004410C();
            w_u8(object + 5, value);
            value <<= 24;
            voice = (sint32)value >> 24;
        }
        table = r_u32(0x800658FC);
        return sub_800443C8(voice, table, 33, 0, value);
    }
    return 0;
}

uint32 sub_8002EFE0(uint32 object, uint32 input)
{
    sint32 type, steer, direction, speed, amount, factor, delta, value, coefficient, base_gain;
    sint32 first, second;
    uint32 buttons, forward, reverse, controls, passed_controls, flags, flipped = 0, camera, raw, result;
    FUNCTION_MARKER(0x8002EFE0, "SLUS_005.10");
    type = r_s16(input);
    buttons = r_u32(input + 8);
    if (type != 2 && type != 3 && type != 4 && type != 5)
        return type < 4 ? 2 : 0;
    if (type == 2)
    {
        direction = r_s8(object + 178);
        forward = direction < 0 ? 512 : 256;
        reverse = direction < 0 ? 256 : 512;
        if ((buttons & reverse) != 0)
        {
            if (r_s32(object + 140) < 474)
            {
                direction = r_s8(object + 178);
                w_u8(object + 178, direction < 0 ? 1 : 255);
            }
            else
            {
                w_u16(object + 166, 0u - r_u16(object + 172));
            }
        }
        else
        {
            flags = r_u32(object);
            controls = buttons & (forward | (forward << 16));
            if ((flags & 0x08000000) != 0)
            {
                sub_8002C59C(object, controls);
            }
            else
            {
                passed_controls = controls;
                if ((r_u32(input + 12) & 0xF0000000) != 0)
                    passed_controls &= 0xFFFF;
                sub_8002EE94(object, passed_controls);
                if ((controls & 0xFFFF) != 0)
                {
                    w_u16(object + 166, r_u16(object + 172));
                }
                else
                {
                    amount = r_s16(object + 166);
                    raw = r_u16(object + 166);
                    w_u16(object + 166, amount < 0 ? 0 : raw - 2);
                }
            }
        }
        if ((buttons & 0x1800) == 0)
        {
            steer = r_s16(object + 164);
            speed = r_s32(object + 140);
            raw = r_u16(object + 164);
            amount = control_product(steer, speed) / 32768;
            w_u16(object + 164, raw - (uint32)amount);
            if ((buttons & 0x400) == 0)
                return 0;
            result = 0u - 2 * r_u16(object + 172);
            w_u16(object + 166, result);
            return result;
        }
        if (r_s16(object + 24) <= 0)
        {
            if ((buttons & 0x08000000) != 0)
            {
                result = r_u32(object + 152) - 0x4000;
                w_u32(object + 152, result);
                return result;
            }
            if ((buttons & 0x10000000) == 0)
                return 0;
            result = r_u32(object + 152) + 0x4000;
            w_u32(object + 152, result);
            return result;
        }
        direction = r_s8(object + 178);
        if (direction > 0)
        {
            flags = r_u32(object);
            w_u32(object, flags & ~0x40000000);
        }
        else
        {
            if ((buttons & 0x18000000) != 0)
            {
                flags = r_u32(object) & ~0x40000000;
                if (direction < 0)
                {
                    if ((buttons & forward) != 0)
                    {
                        flags |= 0x40000000;
                    }
                    else
                    {
                        speed = r_s32(object + 128);
                        first = r_s16(object + 20);
                        amount = control_product(first, speed / 128);
                        speed = r_s32(object + 136);
                        second = r_s16(object + 32);
                        amount = (sint32)((uint32)amount + (uint32)control_product(second, speed / 128));
                        if (amount < -4997120)
                            flags |= 0x40000000;
                    }
                }
                w_u32(object, flags);
            }
            flipped = (r_u32(object) >> 30) & 1;
        }
        steer = r_s16(object + 164);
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
            w_u16(object + 164, steer);
            result = r_u32(object + 148) + (uint32)delta;
            w_u32(object + 148, result);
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
        w_u16(object + 164, steer);
        steer = (sint16)steer;
        if (((buttons & 0x800) != 0 && steer >= 0) || ((buttons & 0x800) == 0 && steer <= 0))
            return result;
        coefficient = r_s16(object + 170);
        speed = r_s32(object + 140);
        base_gain = r_s16(object + 168);
        factor = base_gain + control_product(speed, coefficient) / 4096;
        if (factor < 0)
            factor = 0;
        delta = control_product(control_product((sint32)(2 * flipped - 1), steer), factor) / 16;
        result = r_u32(object + 148) - (uint32)delta;
        w_u32(object + 148, result);
        return result;
    }
    if (type == 3)
    {
        value = (sint32)r_u8(input + 16) - 128;
        w_u16(object + 164, 5 * value);
        value = r_u8(input + 17);
        direction = r_s8(input + 21);
        controls = value >= 129;
        if (direction >= 0)
            controls |= 0x10000;
        if ((r_u32(object) & 0x08000000) != 0)
        {
            sub_8002C59C(object, controls);
        }
        else
        {
            direction = r_s8(object + 178);
            if (direction < 0 && value >= 17)
                w_u8(object + 178, 1);
            else if ((buttons & 0x100) != 0)
                w_u8(object + 178, 255);
            direction = r_s8(object + 178);
            amount = r_u16(object + 172);
            if (direction >= 0)
            {
                raw = r_u8(input + 18);
                value = r_u8(input + 17);
                if (raw < 241)
                {
                    value -= r_u8(input + 18);
                }
                else
                {
                    steer = r_s16(object + 164);
                    if (steer < 0)
                        steer = -steer;
                    if (steer < 170)
                        value -= r_u8(input + 18);
                }
                amount = control_product(value, amount) / 256;
            }
            else if ((buttons & 0x100) == 0)
            {
                amount = 0;
            }
            w_u16(object + 166, amount);
            sub_8002EE94(object, controls);
        }
    }
    else
    {
        value = (sint32)r_u8(input + 18) - 128;
        if (value >= 33 || value <= -33)
        {
            camera = r_u32(object + 224);
            raw = r_u16(camera + 142);
            w_u16(camera + 142, raw - (uint32)(value / 4));
        }
        value = (sint32)r_u8(input + 19) - 128;
        if (value >= 33 || value <= -33)
        {
            camera = r_u32(object + 224);
            delta = (sint32)(r_u32(camera + 148) + (uint32)(3051 * value / 128));
            amount = (sint32)(r_u32(object + 84) * 2);
            if (delta >= amount)
                amount = delta > 1310720 ? 1310720 : delta;
            w_u32(camera + 148, amount);
        }
        value = (sint32)r_u8(input + 16) - 128;
        w_u16(object + 164, value * (value < 0 ? -value : value) / 24);
        value = r_u8(input + 17);
        raw = 0;
        if (value <= 64)
            raw = r_u8(input + 21) >= 65;
        controls = (buttons & 0x01000100) | (raw << 16);
        if (value < 64)
            controls |= 1;
        if ((r_u32(object) & 0x08000000) != 0)
        {
            sub_8002C59C(object, controls);
        }
        else
        {
            direction = r_s8(object + 178) < 0 ? -1 : 1;
            if ((buttons & 0x100) != 0)
            {
                amount = r_u16(object + 172);
            }
            else
            {
                value = r_u8(input + 17);
                amount = r_u16(object + 172);
                amount = control_product(128 - value, amount) / 128;
            }
            w_u16(object + 166, control_product(direction, amount));
            if (r_s32(object + 140) < 474 && r_s16(object + 166) < -16)
            {
                direction = r_s8(object + 178);
                w_u8(object + 178, direction < 0 ? 1 : 255);
            }
            sub_8002EE94(object, controls);
        }
    }
    if (r_s16(object + 24) < 0)
    {
        first = r_u8(input + 16);
        second = r_u8(input + 20);
        raw = r_u32(object + 152);
        result = (uint32)(first - second) << 8;
        w_u32(object + 152, raw + result);
        return result;
    }
    raw = 0;
    if (type == 3)
        raw = r_u8(input + 18) >= 241;
    if (raw != 0 || (buttons & 0x400) != 0)
    {
        steer = r_s16(object + 164);
        amount = steer < 0 ? -steer : steer;
        if (amount < 170)
            w_u16(object + 166, 0u - 2 * r_u16(object + 172));
        steer = r_s16(object + 164);
        direction = r_s8(object + 178);
        raw = r_u32(object + 148);
        delta = steer * 2;
        result = direction < 0 ? raw - (uint32)delta : raw + (uint32)delta;
    }
    else
    {
        coefficient = r_s16(object + 170);
        speed = r_s32(object + 140);
        steer = r_s16(object + 164);
        base_gain = r_s16(object + 168);
        factor = base_gain + control_product(speed, coefficient) / 4096;
        if (factor < 0)
            factor = 0;
        direction = r_s8(object + 178);
        raw = r_u32(object + 148);
        if (direction < 0)
            factor = -factor;
        delta = control_product(steer, factor) / 16;
        result = raw + (uint32)delta;
    }
    w_u32(object + 148, result);
    return result;
}

static void control_transform_position(uint32 position, sint32 *output)
{
    uint32 values[3], high[3], low[3], i;
    for (i = 0u; i < 3u; ++i)
        values[i] = r_u32(position + 4u * i);
    for (i = 0u; i < 3u; ++i)
        xport_gte_write_data(9u + i, (uint32)((sint32)values[i] >> 15));
    xport_gte_execute(0x41E012u);
    for (i = 0u; i < 3u; ++i)
        high[i] = xport_gte_read_data(25u + i) << 3;
    for (i = 0u; i < 3u; ++i)
        xport_gte_write_data(9u + i, values[i] & 0x7FFFu);
    xport_gte_execute(0x498012u);
    for (i = 0u; i < 3u; ++i)
        low[i] = xport_gte_read_data(25u + i);
    for (i = 0u; i < 3u; ++i)
        output[i] = (sint32)(high[i] + low[i]);
}

uint32 sub_800432D0(uint32 position, uint32 destination)
{
    sint32 output[3];
    uint32 index;
    FUNCTION_MARKER(0x800432D0, "SLUS_005.10");
    control_transform_position(position, output);
    for (index = 0; index < 3; ++index)
        w_u32(destination + index * 4, output[index]);
    return destination;
}

uint32 sub_8002EA94(uint32 object, uint32 clear)
{
    uint32 matrix, i, node, next, candidate, nearest = 0u, selected = 0u;
    uint32 minimum = 0xFFFFFFFFu, result, distance, weapon, callback, first, second, third;
    sint32 selected_depth = 0, selected_span = 0, transformed[3];
    FUNCTION_MARKER(0x8002EA94u, "SLUS_005.10");
    matrix = r_u32(0x80065314u) != 0u && r_s16(object + 6u) == -1 ? 0x8006F6A0u : 0x8006F680u;
    first = r_u32(matrix);
    second = r_u32(matrix + 4u);
    xport_gte_write_control(0u, first);
    xport_gte_write_control(1u, second);
    first = r_u32(matrix + 8u);
    second = r_u32(matrix + 12u);
    third = r_u32(matrix + 16u);
    xport_gte_write_control(2u, first);
    xport_gte_write_control(3u, second);
    xport_gte_write_control(4u, third);
    first = r_u32(matrix + 20u);
    second = r_u32(matrix + 24u);
    xport_gte_write_control(5u, first);
    third = r_u32(matrix + 28u);
    xport_gte_write_control(6u, second);
    xport_gte_write_control(7u, third);
    node = r_u32(0x80065A18u);
    next = r_u32(node);
    while (next != 0u)
    {
        sint32 span, horizontal, depth;
        candidate = r_u32(node + 8u);
        if (candidate != object && r_u8(candidate + 4u) != 3u && (r_u32(candidate) & 0x4000u) != 0u && (r_s16(candidate + 6u) > 0 || r_s8(0x80065319u) == 3))
        {
            control_transform_position(candidate + 72u, transformed);
            span = transformed[1] >> 10;
            if (span < 0)
                span = (sint32)(0u - (uint32)span);
            horizontal = transformed[0] >> 10;
            if (horizontal < 0)
                horizontal = (sint32)(0u - (uint32)horizontal);
            if (span < horizontal)
                span = horizontal;
            depth = transformed[2] >> 10;
            if (span < depth && (selected == 0u || control_product(selected_depth, span) < control_product(depth, selected_span)))
            {
                selected = candidate;
                selected_span = span;
                selected_depth = depth;
            }
            else if (selected == 0u)
            {
                distance = sub_80016AAC(object + 36u, candidate + 72u);
                if (distance < minimum)
                {
                    minimum = distance;
                    nearest = candidate;
                }
            }
        }
        node = next;
        next = r_u32(next);
    }
    if (selected == 0u)
        selected = nearest;
    result = r_u32(object + 228u);
    if (selected != result && (selected != 0u || clear != 0u))
    {
        w_u32(object + 228u, selected);
        i = r_u8(object + 179u);
        w_u16(object + 188u, 0u);
        result = object + ((i + 9u) << 2);
        weapon = r_u32(result + 236u);
        if (weapon != 0u)
        {
            result = r_u32(weapon + 100u);
            callback = result;
            if (callback != 0u)
                result = v8_native_terrain_call3(callback, weapon, 10u, 0u);
        }
    }
    return result;
}

uint32 sub_800244C4(uint32 x, uint32 z)
{
    uint32 tree = r_u32(0x800659F0), quadrant, entry;
    FUNCTION_MARKER(0x800244C4, "SLUS_005.10");
    x <<= 5;
    z <<= 5;
    for (;;)
    {
        quadrant = (x >> 31) | ((sint32)z < 0 ? 2 : 0);
        entry = r_u16(tree + 2 + 2 * quadrant);
        if (entry == 0 || (entry & 0x8000) != 0)
            return entry;
        tree += entry * 10;
        x <<= 1;
        z <<= 1;
    }
}

uint32 sub_80024748(uint32 head, uint32 node)
{
    uint32 previous = 0u, current = head;
    sint32 cost = (sint32)r_u32(node + 20u);
    FUNCTION_MARKER(0x80024748u, "SLUS_005.10");
    while (current != 0u && (sint32)r_u32(current + 20u) < cost)
    {
        previous = current;
        current = r_u32(current);
    }
    w_u32(node, current);
    if (previous == 0u)
        return node;
    w_u32(previous, node);
    return head;
}

uint32 sub_80023394(uint32 list, uint32 mask, uint32 position)
{
    uint32 link = r_u32(list), next = r_u32(link), selected = 0u;
    uint32 minimum = 0xFFFFFFFFu, object, distance, flags;
    FUNCTION_MARKER(0x80023394u, "SLUS_005.10");
    while (next != 0u)
    {
        object = r_u32(link + 8u);
        link = next;
        if (r_s16(object + 6u) >= 32)
        {
            flags = r_u32(object);
            if ((flags & 0x4000u) != 0u && (flags & mask) != 0u)
            {
                distance = sub_80016AAC(position, object + 72u);
                if (distance < minimum)
                {
                    minimum = distance;
                    selected = object;
                }
            }
        }
        next = r_u32(next);
    }
    return selected;
}

static uint32 control_area_leaf(uint32 list, sint32 minimum, sint32 maximum, const sint32 *bounds)
{
    uint32 link = r_u32(list), next = r_u32(link), object;
    sint32 kind, x, z;
    FUNCTION_MARKER(0x80021978u, "SLUS_005.10");
    while (next != 0u)
    {
        object = r_u32(link + 8u);
        link = next;
        kind = r_s16(object + 6u);
        if (kind >= minimum && kind <= maximum)
        {
            x = (sint32)r_u32(object + 72u);
            if (bounds[0] < x && x < bounds[1])
            {
                z = (sint32)r_u32(object + 80u);
                if (bounds[2] < z && z < bounds[3])
                    return object;
            }
        }
        next = r_u32(next);
    }
    return 0u;
}

uint32 sub_80021A30(uint32 tree, sint32 minimum, sint32 maximum, const sint32 *bounds)
{
    uint32 kind = r_u32(tree), result, axis;
    sint32 split;
    FUNCTION_MARKER(0x80021A30u, "SLUS_005.10");
    if (kind == 0u)
        return control_area_leaf(tree + 4u, minimum, maximum, bounds);
    if (kind != 1u && kind != 2u)
        return 2u;
    axis = kind == 1u ? 0u : 2u;
    split = (sint32)r_u32(tree + 4u);
    if (bounds[axis] < split)
    {
        result = sub_80021A30(r_u32(tree + 8u), minimum, maximum, bounds);
        if (result != 0u)
            return result;
    }
    if (split < bounds[axis + 1u])
        return sub_80021A30(r_u32(tree + 12u), minimum, maximum, bounds);
    return 0u;
}

uint32 sub_80022E90(uint32 object)
{
    uint32 weapon, candidate, original, callback, index, delta, result, tree;
    sint32 bounds[4], minimum, maximum;
    FUNCTION_MARKER(0x80022E90, "SLUS_005.10");
    if (r_s8(0x80065319) != 0 || r_u8(object + 208) < 6)
        return 0;
    weapon = r_u32(object + 272 + 4 * r_u8(object + 179));
    if (weapon == 0 || r_s8(weapon + 8) != 4)
        return 0;
    bounds[0] = r_u32(object + 36) - 1024000;
    bounds[1] = r_u32(object + 36) + 1024000;
    tree = r_u32(0x80065A00);
    bounds[2] = r_u32(object + 44) - 1024000;
    minimum = r_s16(0x800659F4);
    bounds[3] = r_u32(object + 44) + 1024000;
    maximum = r_s16(0x80065AE0);
    candidate = sub_80021A30(tree, minimum, maximum, bounds);
    if (candidate == 0)
        return 0;
    original = r_u32(object + 228);
    for (index = 0; index < 3; ++index)
    {
        delta = r_u32(candidate + 36 + index * 4) - r_u32(original + 36 + index * 4);
        if ((sint32)delta < 0)
            delta = 0 - delta;
        if ((sint32)delta > 1023999)
            return 0;
    }
    w_u32(object + 228, candidate);
    callback = r_u32(weapon + 100);
    result = callback != 0 ? v8_native_terrain_call3(callback, weapon, 11, object) : 0;
    delta = sub_80017160() << 7;
    delta *= 2 - (uint32)r_s8(0x8006531A);
    w_u16(weapon + 6, result + ((sint32)delta >> 15));
    w_u32(object + 228, original);
    return 1;
}

uint32 sub_8002CF90(uint32 object, uint32 direction)
{
    uint32 step = direction + 3u, attempts = 0u, slot;
    sint32 remainder;
    FUNCTION_MARKER(0x8002CF90u, "SLUS_005.10");
    remainder = (sint32)(r_u8(object + 179u) + step) % 3;
    w_u8(object + 179u, (uint32)remainder);
    slot = r_u8(object + 179u);
    if (r_u32(object + 4u * (slot + 9u) + 236u) == 0u)
    {
        attempts = 1u;
        while (attempts < 3u)
        {
            remainder = (sint32)(r_u8(object + 179u) + step) % 3;
            w_u8(object + 179u, (uint32)remainder);
            slot = r_u8(object + 179u);
            ++attempts;
            if (r_u32(object + 4u * (slot + 9u) + 236u) != 0u)
            {
                --attempts;
                break;
            }
        }
    }
    return attempts < 2u;
}

void sub_8002479C(uint32 head)
{
    FUNCTION_MARKER(0x8002479Cu, "SLUS_005.10");
    while (head != 0u)
    {
        uint32 cell = r_u32(head + 8u) + 2u * r_u8(head + 16u) + 2u;
        w_u16(cell, r_u16(cell) & 0x9FFFu);
        head = r_u32(head);
    }
}

uint32 sub_80024CC0(uint32 node, sint16 target_x, sint16 target_z)
{
    uint32 size = 1u << (r_u8(node + 17u) & 31u);
    sint32 half = (sint32)(size + (size >> 31)) >> 1;
    uint32 dx = r_u16(node + 12u) + (uint32)half - (uint32)(sint32)target_x;
    uint32 dz = r_u16(node + 14u) + (uint32)half - (uint32)(sint32)target_z;
    FUNCTION_MARKER(0x80024CC0u, "SLUS_005.10");
    return SquareRoot0((sint32)(dx * dx + dz * dz)) << 7;
}

uint32 sub_800247DC(uint32 x, uint32 z)
{
    uint32 node = r_u32(0x80065AF0u), tree, quadrant, entry, mask;
    uint32 bits_x = x << 21, bits_z = z << 21, depth = 11u;
    FUNCTION_MARKER(0x800247DCu, "SLUS_005.10");
    if (node == 0u)
        return 0u;
    w_u32(0x80065AF0u, r_u32(node));
    tree = r_u32(0x800659F0u);
    for (;;)
    {
        --depth;
        quadrant = (bits_x >> 31) | ((sint32)bits_z < 0 ? 2u : 0u);
        entry = r_u16(tree + 2u + quadrant * 2u);
        if (entry == 0u)
            break;
        bits_x <<= 1;
        if ((entry & 0x8000u) != 0u)
            break;
        bits_z <<= 1;
        tree += entry * 10u;
    }
    mask = 0xFFFFFFFFu << (depth & 31u);
    w_u32(node + 8u, tree);
    w_u8(node + 16u, quadrant);
    w_u8(node + 17u, depth);
    w_u16(node + 12u, x & mask);
    w_u16(node + 14u, z & mask);
    return node;
}

uint32 sub_80024888(uint32 origin, uint32 x, uint32 z)
{
    uint32 node = r_u32(0x80065AF0u), tree, depth, bits_x, bits_z;
    uint32 quadrant, entry, mask;
    sint32 difference;
    FUNCTION_MARKER(0x80024888u, "SLUS_005.10");
    if (node == 0u)
        return 0u;
    w_u32(0x80065AF0u, r_u32(node));
    depth = r_u8(origin + 17u);
    tree = r_u32(origin + 8u);
    difference = (sint32)((r_u16(origin + 12u) ^ x) | (r_u16(origin + 14u) ^ z)) >> (depth & 31u);
    difference >>= 1;
    ++depth;
    while (difference != 0)
    {
        ++depth;
        entry = r_u16(tree);
        if (entry == 0u)
            return 0u;
        difference >>= 1;
        tree -= r_u16(tree) * 10u;
    }
    bits_x = x << ((32u - depth) & 31u);
    bits_z = z << ((32u - depth) & 31u);
    for (;;)
    {
        --depth;
        quadrant = (bits_x >> 31) | ((sint32)bits_z < 0 ? 2u : 0u);
        entry = r_u16(tree + 2u + quadrant * 2u);
        if (entry == 0u)
            break;
        bits_x <<= 1;
        if ((entry & 0x8000u) != 0u)
            break;
        bits_z <<= 1;
        tree += entry * 10u;
    }
    mask = 0xFFFFFFFFu << (depth & 31u);
    w_u32(node + 8u, tree);
    w_u8(node + 16u, quadrant);
    w_u8(node + 17u, depth);
    w_u16(node + 12u, x & mask);
    w_u16(node + 14u, z & mask);
    return node;
}

uint32 sub_80024998(uint32 origin)
{
    uint32 cell = r_u32(origin + 8u) + 2u * r_u8(origin + 16u) + 2u;
    uint32 flags = r_u16(cell), head = 0u, node, limit, next, offset;
    FUNCTION_MARKER(0x80024998u, "SLUS_005.10");
    if (flags == 0u)
        flags = 0xF00u;
    limit = r_u16(origin + 14u) + (1u << (r_u8(origin + 17u) & 31u));
    if ((flags & 0x100u) != 0u)
    {
        node = sub_80024888(origin, r_u16(origin + 12u) - 1u, r_u16(origin + 14u));
        while (node != 0u)
        {
            cell = r_u32(node + 8u) + 2u * r_u8(node + 16u) + 2u;
            if (r_u16(cell) != 0u)
            {
                w_u32(node, head);
                head = node;
            }
            next = r_u16(node + 14u) + (1u << (r_u8(node + 17u) & 31u));
            if ((sint32)next >= (sint32)limit)
                break;
            node = sub_80024888(node, r_u16(origin + 12u) - 1u, next);
        }
    }
    if ((flags & 0x200u) != 0u)
    {
        node = sub_80024888(origin, r_u16(origin + 12u) + (1u << (r_u8(origin + 17u) & 31u)), r_u16(origin + 14u));
        while (node != 0u)
        {
            cell = r_u32(node + 8u) + 2u * r_u8(node + 16u) + 2u;
            if (r_u16(cell) != 0u)
            {
                w_u32(node, head);
                head = node;
            }
            next = r_u16(node + 14u) + (1u << (r_u8(node + 17u) & 31u));
            if ((sint32)next >= (sint32)limit)
                break;
            node = sub_80024888(node, r_u16(node + 12u), next);
        }
    }
    limit = r_u16(origin + 12u) + (1u << (r_u8(origin + 17u) & 31u));
    if ((flags & 0x800u) != 0u)
    {
        node = sub_80024888(origin, r_u16(origin + 12u), r_u16(origin + 14u) - 1u);
        while (node != 0u)
        {
            cell = r_u32(node + 8u) + 2u * r_u8(node + 16u) + 2u;
            if (r_u16(cell) != 0u)
            {
                w_u32(node, head);
                head = node;
            }
            next = r_u16(node + 12u) + (1u << (r_u8(node + 17u) & 31u));
            if ((sint32)next >= (sint32)limit)
                break;
            node = sub_80024888(node, next, r_u16(origin + 14u) - 1u);
        }
    }
    if ((flags & 0x400u) != 0u)
    {
        node = sub_80024888(origin, r_u16(origin + 12u), r_u16(origin + 14u) + (1u << (r_u8(origin + 17u) & 31u)));
        while (node != 0u)
        {
            cell = r_u32(node + 8u) + 2u * r_u8(node + 16u) + 2u;
            if (r_u16(cell) != 0u)
            {
                w_u32(node, head);
                head = node;
            }
            next = r_u16(node + 12u) + (1u << (r_u8(node + 17u) & 31u));
            if ((sint32)next >= (sint32)limit)
                break;
            node = sub_80024888(node, next, r_u16(node + 14u));
        }
    }
    if ((flags & 0x1000u) != 0u)
    {
        offset = r_u32(origin + 8u) + 10u + 2u * r_u8(origin + 16u);
        node = sub_80024888(origin, r_u16(origin + 12u) + (uint32)(sint32)(sint8)r_u8(offset + 2u), r_u16(origin + 14u) + (uint32)(sint32)(sint8)r_u8(offset + 3u));
        cell = r_u32(node + 8u) + 2u * r_u8(node + 16u) + 2u;
        if (r_u16(cell) != 0u)
        {
            w_u32(node, head);
            head = node;
        }
    }
    return head;
}

uint32 sub_80015010(void)
{
    FUNCTION_MARKER(0x80015010u, "SLUS_005.10");
    return (uint32)GetRCnt(0xF2000002u) | ((uint32)r_u16(0x800102F2u) << 16);
}

uint32 sub_80024D54(uint32 source, uint32 target, uint32 range, uint32 flags)
{
    uint32 started, now, pool = 0x800738A0, destination, open, closed = 0;
    uint32 current, node, neighbors, cell, entry, previous, found, cost, improvement;
    uint32 count, path, cursor, parent, size, half, i, tile, base, other, exponent;
    uint32 first, second, match, heuristic, saved, node_cost;
    sint32 x, z;
    int expired;
    FUNCTION_MARKER(0x80024D54, "SLUS_005.10");
    w_u32(0x1F8003E8, range);
    w_u32(0x1F8003EC, flags);
    started = sub_80015010();
    w_u32(0x80065AF0, pool);
    for (i = 0; i < 1023; ++i)
    {
        w_u32(pool, pool + 28);
        pool += 28;
    }
    w_u32(pool, 0);
    x = r_s16(target + 2);
    z = r_s16(target + 10);
    destination = sub_800247DC(x, z);
    tile = r_u8(destination + 16);
    base = r_u32(destination + 8);
    if (r_u16(base + tile * 2 + 2) == 0)
    {
        node = sub_80024998(destination);
        if (node == 0)
            return 0;
        saved = r_u32(0x80065AF0);
        w_u32(0x80065AF0, destination);
        w_u32(destination, saved);
        destination = node;
    }
    x = r_s16(source + 2);
    z = r_s16(source + 10);
    open = sub_800247DC(x, z);
    tile = r_u8(open + 16);
    base = r_u32(open + 8);
    if (r_u16(base + tile * 2 + 2) == 0)
    {
        node = sub_80024998(open);
        if (node == 0)
            return 0;
        saved = r_u32(0x80065AF0);
        w_u32(0x80065AF0, open);
        w_u32(open, saved);
        open = node;
    }
    w_u32(open + 24, 0);
    x = r_s16(destination + 12);
    z = r_s16(destination + 14);
    heuristic = sub_80024CC0(pool, x, z);
    w_u32(open + 20, heuristic);
    w_u32(open, 0);
    w_u32(open + 4, 0);
    while (open != 0)
    {
        now = sub_80015010();
        range = r_u32(0x1F8003E8);
        expired = range < now - started;
        current = open;
        if (expired && r_u32(0x1F8003EC) != 0)
            break;
        open = r_u32(open);
        match = expired;
        if (!expired)
        {
            first = r_u32(current + 8);
            second = r_u32(destination + 8);
            match = first == second;
            if (match)
            {
                first = r_u8(current + 16);
                second = r_u8(destination + 16);
                match = first == second;
            }
        }
        if (match)
        {
            tile = r_u8(current + 16);
            base = r_u32(current + 8);
            cell = base + tile * 2 + 2;
            entry = r_u16(cell);
            w_u16(cell, entry & 0x9FFF);
            parent = r_u32(current + 4);
            count = 0;
            while (parent != 0)
            {
                parent = r_u32(parent + 4);
                ++count;
            }
            count -= count != 0;
            path = sub_800116F4((count + 2) * 4);
            cursor = path + count * 4;
            w_u16(cursor + 6, 0);
            w_u16(cursor + 4, 0);
            x = r_s16(target + 2);
            w_u16(cursor, x);
            z = r_s16(target + 10);
            w_u16(cursor + 2, z);
            while (count != 0)
            {
                --count;
                current = r_u32(current + 4);
                cursor = path + count * 4;
                exponent = r_u8(current + 17);
                first = r_u16(current + 12);
                size = 1u << (exponent & 31);
                half = (sint32)(size + (size >> 31)) >> 1;
                w_u16(cursor, first + half);
                exponent = r_u8(current + 17);
                first = r_u16(current + 14);
                size = 1u << (exponent & 31);
                half = (sint32)(size + (size >> 31)) >> 1;
                w_u16(cursor + 2, first + half);
            }
            sub_8002479C(open);
            sub_8002479C(closed);
            return path;
        }
        neighbors = sub_80024998(current);
        while (neighbors != 0)
        {
            node = neighbors;
            base = r_u32(node + 8);
            tile = r_u8(node + 16);
            neighbors = r_u32(neighbors);
            exponent = r_u8(node + 17);
            other = r_u32(node + 8);
            first = r_u8(base + tile * 2 + 2);
            second = r_u32(current + 24);
            tile = r_u8(node + 16);
            cost = second + (first << (exponent & 31));
            w_u32(node + 24, cost);
            cell = other + tile * 2 + 2;
            entry = r_u16(cell);
            previous = 0;
            if ((entry & 0x4000) != 0)
            {
                found = (entry & 0x2000) != 0 ? closed : open;
                first = r_u32(found + 8);
                match = other == first;
                if (match)
                    match = tile == r_u8(found + 16);
                while (!match)
                {
                    previous = found;
                    found = r_u32(found);
                    first = r_u32(node + 8);
                    second = r_u32(found + 8);
                    match = first == second;
                    if (match)
                    {
                        first = r_u8(node + 16);
                        second = r_u8(found + 16);
                        match = first == second;
                    }
                }
                saved = r_u32(0x80065AF0);
                w_u32(node, saved);
                first = r_u32(found + 24);
                second = r_u32(node + 24);
                w_u32(0x80065AF0, node);
                improvement = first - second;
                if ((sint32)improvement <= 0)
                    continue;
                if (previous != 0)
                    w_u32(previous, r_u32(found));
                else if ((entry & 0x2000) != 0)
                    closed = r_u32(found);
                else
                    open = r_u32(found);
                tile = r_u8(found + 16);
                base = r_u32(found + 8);
                w_u16(base + tile * 2 + 2, entry & 0xDFFF);
                node_cost = r_u32(node + 24);
                heuristic = r_u32(found + 20);
                w_u32(found + 4, current);
                w_u32(found + 24, node_cost);
                w_u32(found + 20, heuristic - improvement);
            }
            else
            {
                w_u16(cell, entry | 0x4000);
                x = r_s16(destination + 12);
                z = r_s16(destination + 14);
                heuristic = sub_80024CC0(node, x, z);
                node_cost = r_u32(node + 24);
                found = node;
                w_u32(found + 4, current);
                w_u32(found + 20, node_cost + heuristic);
            }
            open = sub_80024748(open, found);
        }
        w_u32(current, closed);
        closed = current;
        tile = r_u8(current + 16);
        base = r_u32(current + 8);
        cell = base + tile * 2 + 2;
        entry = r_u16(cell);
        w_u16(cell, entry | 0x6000);
    }
    sub_8002479C(open);
    sub_8002479C(closed);
    return 0;
}

uint32 sub_80042E78(uint32 state, uint32 path)
{
    uint32 previous = r_u32(state + 4);
    FUNCTION_MARKER(0x80042E78, "SLUS_005.10");
    if (previous != 0)
        sub_80045088(previous);
    w_u32(state + 4, path);
    w_u16(state + 2, 0);
    w_u16(state, path != 0);
    if (path != 0)
    {
        w_u32(state + 8, (uint32)r_s16(path) << 16);
        w_u32(state + 12, (uint32)r_s16(path + 2) << 16);
    }
    return (uint32)r_s16(state);
}

uint32 sub_80042EF0(uint32 state, uint32 source, uint32 target, uint32 range, uint32 flags)
{
    uint32 path, result;
    FUNCTION_MARKER(0x80042EF0, "SLUS_005.10");
    path = sub_80024D30(source, target, range, flags, 0x80042F1C);
    result = sub_80042E78(state, path);
    if (result == 0)
    {
        result = r_u32(target);
        w_u32(state + 8, result);
        result = r_u32(target + 8);
        w_u32(state + 12, result);
    }
    return result;
}

uint32 sub_80042F98(uint32 object, uint32 state, uint32 distance)
{
    uint32 delta, index, point, table, target, position;
    sint32 vector[3], angle;
    FUNCTION_MARKER(0x80042F98u, "SLUS_005.10");
    target = r_u32(state + 8u);
    position = r_u32(object + 36u);
    delta = target - position;
    if ((sint32)delta < 0)
        delta = 0u - delta;
    if ((sint32)delta < (sint32)distance)
    {
        target = r_u32(state + 12u);
        position = r_u32(object + 44u);
        delta = target - position;
        if ((sint32)delta < 0)
            delta = 0u - delta;
        if ((sint32)delta < (sint32)distance)
        {
            point = 0u;
            if (r_s16(state) > 0)
            {
                index = r_u16(state + 2u);
                table = r_u32(state + 4u);
                index += 1u;
                w_u16(state + 2u, index);
                index = (uint32)((sint32)(index << 16) >> 14);
                point = r_u32(table + index);
            }
            if (point != 0u)
            {
                w_u32(state + 8u, point << 16);
                w_u32(state + 12u, point & 0xFFFF0000u);
            }
            else
            {
                w_u16(state, 0xFFFFu);
            }
        }
    }
    target = r_u32(state + 8u);
    position = r_u32(object + 36u);
    vector[0] = (sint32)(target - position);
    vector[1] = 0;
    target = r_u32(state + 12u);
    position = r_u32(object + 44u);
    vector[2] = (sint32)(target - position);
    inverse_rotate_host_vector(object + 16u, vector, vector);
    angle = (sint32)((uint32)ratan2(vector[0], vector[2]) << 20) >> 20;
    return (uint32)angle;
}

uint32 sub_8002346C(uint32 object)
{
    uint32 selected, mask, random, count, weapon, primary, callback, firing, mode = 4u;
    uint32 delta, target, index;
    sint32 angle, steering, gain, speed, throttle, limit;
    FUNCTION_MARKER(0x8002346Cu, "SLUS_005.10");
    if (((r_u32(0x80065310u) - r_u8(object + 9u)) & 0x7Fu) == 0u && (r_s16(object + 192u) <= 0 || (r_u32(object) & 0x200000u) != 0u))
    {
        selected = 0u;
        if (r_u16(object + 232u) != 0u)
            selected = sub_8001FFD4(0x80065A18u, (uint32)r_s16(object + 232u));
        if (selected == 0u)
        {
            count = r_u16(r_u32(object + 236u) + 12u) + r_u16(r_u32(object + 240u) + 12u) + r_u16(r_u32(object + 244u) + 12u);
            if (count < r_u16(object + 12u))
            {
                selected = sub_80023394(0x80065A18u, 0x100000u, object + 36u);
                mask = 0x400000u;
                if (selected == 0u)
                    selected = sub_80023394(0x80065A18u, mask, object + 36u);
            }
            else if (r_u32(object + 276u) == 0u)
            {
                selected = sub_80023394(0x80065A18u, 0x7F000000u, object + 36u);
            }
            if (selected == 0u)
                selected = sub_80023394(0x80065A18u, 0x7F780000u, object + 36u);
            if (selected != 0u)
            {
                w_u16(object + 232u, r_u16(selected + 6u));
            }
            else
            {
                random = sub_80017160();
                count = sub_80020120(0x80065A50u, 0x7F780000u);
                selected = sub_80020190(0x80065A50u, 0x7F780000u, (uint32)((sint32)(random * count) >> 15));
            }
            if (selected == 0u)
                (void)sub_80015368(0x800656B0u);
        }
        (void)sub_80042EF0(object + 192u, object + 36u, selected + 72u, 141120u, 0u);
    }
    w_u8(object + 178u, 1u);
    angle = (sint16)sub_80042F98(object, object + 192u, (r_u32(object + 140u) << 5) + 65536u);
    steering = angle > -682 ? angle : -682;
    if (steering >= 682)
        steering = 682;
    w_u16(object + 164u, (uint32)steering);
    gain = (sint32)((uint32)r_s16(object + 168u) + (uint32)(control_product((sint32)r_u32(object + 140u), r_s16(object + 170u)) / 4096));
    if (gain <= 0)
        gain = 0;
    w_u32(object + 148u, r_u32(object + 148u) + (uint32)(control_product(steering, gain) / 16));
    if (angle < 0)
        angle = -angle;
    speed = (sint32)r_u32(object + 140u);
    throttle = r_s16(object + 166u);
    limit = r_u16(object + 172u);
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
    w_u16(object + 166u, (uint32)throttle);
    weapon = r_u32(object + 272u + 4u * r_u8(object + 179u));
    primary = r_u32(object + 268u);
    if (weapon != 0u && r_u16(weapon + 6u) == 0u && sub_80022E90(object) == 0u)
    {
        target = r_u32(object + 228u);
        for (index = 0u; index < 3u; ++index)
        {
            delta = r_u32(object + 36u + index * 4u) - r_u32(target + 36u + index * 4u);
            if ((sint32)delta < 0)
                delta = 0u - delta;
            if ((sint32)delta > 1228799)
                break;
        }
        if (index == 3u)
        {
            callback = r_u32(weapon + 100u);
            firing = callback != 0u ? v8_native_terrain_call3(callback, weapon, 12u, object) : 0u;
            sub_8002CE68(object, firing);
            if (firing == 0u || (sub_80017160() & 7u) == 0u)
                (void)sub_8002CF90(object, 1u);
            if ((sint8)r_u8(primary + 8u) != 0)
            {
                mode = 11u;
            }
            else if (firing == 0u)
            {
                callback = r_u32(primary + 100u);
                if (callback != 0u && v8_native_terrain_call3(callback, primary, 12u, object) != 0u)
                    mode = 11u;
            }
        }
    }
    callback = r_u32(primary + 100u);
    return callback != 0u ? v8_native_terrain_call3(callback, primary, mode, object) : 0u;
}

uint32 sub_80022D54(uint32 object)
{
    uint32 weapon, callback, mode = 11, result, x, z, flags;
    FUNCTION_MARKER(0x80022D54, "SLUS_005.10");
    x = r_u32(object + 36);
    z = r_u32(object + 44);
    if (sub_800244C4(x, z) != 0)
    {
        (void)sub_80042EF0(object + 192, object + 36, r_u32(object + 228) + 36, 141120, 0);
        flags = r_u32(object);
        w_u8(object + 8, 3);
        w_u32(object, flags & 0xFFFFFFDF);
    }
    weapon = r_u32(object + 268);
    w_u16(object + 164, 0);
    w_u16(object + 166, 60);
    if (r_s8(weapon + 8) == 0)
    {
        callback = r_u32(weapon + 100);
        result = callback != 0 ? v8_native_terrain_call3(callback, weapon, 12, object) : 0;
        if (result == 0)
            mode = 4;
    }
    callback = r_u32(weapon + 100);
    return callback != 0 ? v8_native_terrain_call3(callback, weapon, mode, object) : 0;
}

uint32 sub_8002305C(uint32 object)
{
    uint32 weapon, primary, callback, firing = 0u, mode = 4u, result;
    sint32 angle, steering, gain, throttle, limit, speed;
    int ready;
    uint32 phase, tick;
    sint32 coefficient, base_gain;
    FUNCTION_MARKER(0x8002305Cu, "SLUS_005.10");
    phase = r_u8(object + 9u);
    tick = r_u32(0x80065310u);
    if (((tick - phase) & 0x7Fu) == 0u && (r_s16(object + 192u) <= 0 || (r_u32(object) & 0x200000u) != 0u))
    {
        (void)sub_80042EF0(object + 192u, object + 36u, r_u32(object + 228u) + 36u, 141120u, 0u);
    }
    w_u8(object + 178u, 1u);
    angle = (sint16)sub_80042F98(object, object + 192u, (r_u32(object + 140u) << 5) + 65536u);
    steering = angle < -682 ? -682 : (angle > 682 ? 682 : angle);
    coefficient = r_s16(object + 170u);
    w_u16(object + 164u, (uint32)steering);
    speed = r_s32(object + 140u);
    base_gain = r_s16(object + 168u);
    gain = base_gain + control_product(speed, coefficient) / 4096;
    if (gain <= 0)
        gain = 0;
    w_u32(object + 148u, r_u32(object + 148u) + (uint32)(control_product(steering, gain) / 16));
    if (angle < 0)
        angle = -angle;
    if (angle >= 342)
    {
        speed = r_s32(object + 140u);
        if (speed >= 3052)
        {
            throttle = r_s16(object + 166u);
            limit = r_u16(object + 172u);
            throttle = (throttle < 0 ? throttle : 0) - 1;
            if (throttle < -limit)
                throttle = -limit;
            goto store_throttle;
        }
    }
    speed = r_s32(object + 140u);
    if (speed >= 6867)
    {
        limit = r_u16(object + 172u);
        throttle = r_s16(object + 166u) - 1;
        if (throttle < -limit)
            throttle = -limit;
    }
    else
    {
        throttle = r_s16(object + 166u);
        limit = r_u16(object + 172u);
        throttle = (throttle > 0 ? throttle : 0) + 1;
        if (throttle > limit)
            throttle = limit;
    }
store_throttle:
    w_u16(object + 166u, (uint32)throttle);
    weapon = r_u32(object + 272u + 4u * r_u8(object + 179u));
    ready = weapon != 0u && r_s16(weapon + 6u) == 0;
    if (ready && sub_80022E90(object) == 0u)
    {
        callback = r_u32(weapon + 100u);
        if (callback != 0u && v8_native_terrain_call3(callback, weapon, 12u, object) != 0u)
            firing = 1u;
    }
    sub_8002CE68(object, firing);
    primary = r_u32(object + 268u);
    if (r_s8(primary + 8u) != 0)
    {
        mode = 11u;
    }
    else if (firing == 0u)
    {
        callback = r_u32(primary + 100u);
        if (callback != 0u && v8_native_terrain_call3(callback, primary, 12u, object) != 0u)
            mode = 11u;
    }
    callback = r_u32(primary + 100u);
    result = callback != 0u ? v8_native_terrain_call3(callback, primary, mode, object) : 0u;
    if (ready)
    {
        if (firing == 0u)
            return sub_8002CF90(object, 1u);
        result = sub_80017160() & 7u;
        if (result == 0u)
            return sub_8002CF90(object, 1u);
    }
    return result;
}

uint32 sub_8002ED34(uint32 object, uint32 previous)
{
    uint32 node, next, candidate, distance, threshold;
    uint32 nearest = 0u, farther = 0u, nearest_distance = 0xFFFFFFFFu, farther_distance = 0xFFFFFFFFu;
    FUNCTION_MARKER(0x8002ED34u, "SLUS_005.10");
    threshold = previous != 0u ? sub_80016AAC(object + 36u, previous + 72u) : 0u;
    node = r_u32(0x80065A18u);
    next = r_u32(node);
    while (next != 0u)
    {
        candidate = r_u32(node + 8u);
        if (candidate != object && r_u8(candidate + 4u) != 3u && (r_u32(candidate) & 0x4000u) != 0u && (r_s16(candidate + 6u) > 0 || r_s8(0x80065319u) == 3))
        {
            distance = sub_80016AAC(object + 36u, candidate + 72u);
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
        next = r_u32(node);
    }
    return farther != 0u ? farther : nearest;
}
