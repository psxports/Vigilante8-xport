#include <string.h>
#include "batch.h"
#include "game_diagnostics.h"
#include "psx.h"
#include "xport.h"
#include <stdio.h>
#include <stdlib.h>

uint32 v8_native_terrain_call3(uint32 callback, uint32 object, uint32 mode, uint32 value);
uint32 sub_80022320(uint32 object, uint32 damage);
uint32 sub_8003FC94(uint32 object);
void sub_80045088(uint32 allocation);
uint32 sub_80044574(uint32 voice, uint32 volume, uint32 incoming_v0);
uint32 sub_80020890(uint32 object, uint32 ticks);
uint32 sub_8004410C(void);
uint32 sub_800447E8(uint32 voice, uint32 table, uint32 sample, uint32 position);
uint32 sub_80044080(uint32 enabled, uint32 volume, uint32 setting);

uint32 sub_8002002C(uint32 list, uint32 event, uint32 value, uint32 incoming_v0)
{
    uint32 node, next, object, callback, result = incoming_v0;
    FUNCTION_MARKER(0x8002002Cu, "SLUS_005.10");
    node = r_u32(list);
    next = r_u32(node);
    while (next != 0u)
    {
        object = r_u32(node + 8u);
        callback = r_u32(object + 100u);
        result = callback != 0u ? v8_native_terrain_call3(callback, object, event, value) : 0u;
        if (result != 0u)
            break;
        node = next;
        next = r_u32(next);
    }
    return result;
}

uint32 sub_800211A4(uint32 tree, uint32 event, uint32 value)
{
    uint32 kind, child, result;
    FUNCTION_MARKER(0x800211A4u, "SLUS_005.10");
    kind = r_u32(tree);
    if (kind == 0u)
        return sub_8002002C(tree + 4u, event, value, kind);
    if (kind >= 3u)
        return 0u;
    child = r_u32(tree + 8u);
    result = sub_800211A4(child, event, value);
    if (result != 0u)
        return 1u;
    child = r_u32(tree + 12u);
    return sub_800211A4(child, event, value) != 0u;
}

uint32 sub_80021924(uint32 event, uint32 value, uint32 incoming_v0)
{
    uint32 result, tree;
    FUNCTION_MARKER(0x80021924u, "SLUS_005.10");
    result = sub_8002002C(0x80065A18u, event, value, incoming_v0);
    if (result != 0u)
        return result;
    tree = r_u32(0x80065A00u);
    return sub_800211A4(tree, event, value);
}

uint32 sub_80024520(const PSX_RECT *rectangle, uint32 flags, uint32 tree, uint32 x, uint32 z, sint32 size)
{
    sint32 half = size >> 1;
    uint32 split_x = x + (uint32)half;
    uint32 split_z = z + (uint32)half;
    uint32 entry, result;
    FUNCTION_MARKER(0x80024520u, "SLUS_005.10");
    if (rectangle->y < (sint32)split_z)
    {
        if (rectangle->x < (sint32)split_x)
        {
            entry = r_u16(tree + 2u);
            if (entry == 0u || (entry & 0x8000u) != 0u)
                w_u16(tree + 2u, flags);
            else
                (void)sub_80024520(rectangle, flags, tree + entry * 10u, x, z, half);
        }
        if ((sint32)split_x < rectangle->x + rectangle->w)
        {
            entry = r_u16(tree + 4u);
            if (entry == 0u || (entry & 0x8000u) != 0u)
                w_u16(tree + 4u, flags);
            else
                (void)sub_80024520(rectangle, flags, tree + entry * 10u, split_x, z, half);
        }
    }
    result = (sint32)split_z < rectangle->y + rectangle->h;
    if (result != 0u)
    {
        if (rectangle->x < (sint32)split_x)
        {
            entry = r_u16(tree + 6u);
            if (entry == 0u || (entry & 0x8000u) != 0u)
                w_u16(tree + 6u, flags);
            else
                (void)sub_80024520(rectangle, flags, tree + entry * 10u, x, split_z, half);
        }
        result = (sint32)split_x < rectangle->x + rectangle->w;
        if (result != 0u)
        {
            entry = r_u16(tree + 8u);
            result = entry & 0x8000u;
            if (entry == 0u || result != 0u)
                w_u16(tree + 8u, flags);
            else
                result = sub_80024520(rectangle, flags, tree + entry * 10u, split_x, split_z, half);
        }
    }
    return result;
}

uint32 sub_80024718(const PSX_RECT *rectangle, uint32 flags)
{
    uint32 tree;
    FUNCTION_MARKER(0x80024718u, "SLUS_005.10");
    tree = r_u32(0x800659F0u);
    return sub_80024520(rectangle, flags, tree, 0u, 0u, 0x800);
}

uint32 sub_8002239C(uint32 object, uint32 collision)
{
    uint32 other;
    FUNCTION_MARKER(0x8002239Cu, "SLUS_005.10");
    other = r_u32(collision);
    if (r_u8(other + 4u) != 7u)
        return 0u;
    return sub_80022320(object, r_u16(other + 12u)) != 0u;
}

uint32 sub_801019D8(uint32 object, uint32 mode, uint32 value)
{
    uint32 result, x, z;
    PSX_RECT rectangle;
    FUNCTION_MARKER(0x000019D8u, "SKIRESRT.DLL");
    if (mode == 3u)
        result = sub_8002239C(object, value);
    else if (mode == 8u)
        result = sub_80022320(object, value);
    else
        return 0u;
    if (result == 0u)
        return 0u;
    x = r_u32(object + 72u);
    if ((sint32)x < 0)
        x += 0xFFFFu;
    rectangle.x = (sint16)((sint32)x >> 16);
    z = r_u32(object + 80u);
    if ((sint32)z < 0)
        z += 0xFFFFu;
    rectangle.y = (sint16)((sint32)z >> 16);
    rectangle.w = 1;
    rectangle.h = 1;
    (void)sub_80024718(&rectangle, 0u);
    return 0xFFFFFFFFu;
}

uint32 sub_80102094(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    uint32 result, right, position, target;
    FUNCTION_MARKER(0x00002094u, "SKIRESRT.DLL");
    if (mode == 3u)
        result = sub_8002239C(object, value);
    else if (mode == 8u)
        result = sub_80022320(object, value);
    else
        return 0u;
    if (result == 0u)
        return 0u;
    result = sub_8003FC94(object);
    if (result != 0u)
        return result;
    result = r_u32(module + 0x2154u) + 1u;
    w_u32(module + 0x2154u, result);
    if ((result & 1u) == 0u)
        return 0u;
    result = r_u32(0x80065B34u);
    right = r_u32(0x80065B38u);
    position = r_u32(object + 72u);
    result = ((result + right) >> 1u) < position;
    target = result != 0u ? 0x201u : 0x200u;
    return sub_80021924(9u, target, result);
}

static sint32 spline_divide(sint32 numerator, sint32 denominator)
{
    if (denominator == 0)
        return numerator < 0 ? 1 : -1;
    if ((uint32)numerator == 0x80000000u && denominator == -1)
        return numerator;
    return numerator / denominator;
}

uint32 sub_8003DC10(uint32 state)
{
    uint32 index, points, duration, previous, first, second, axis, value;
    sint32 factor, left[3], right[3], result;
    FUNCTION_MARKER(0x8003DC10u, "SLUS_005.10");
    index = r_u16(state + 52u);
    points = r_u32(state) + (index << 4);
    if (index != 0u)
    {
        duration = r_u32(points + 12u);
        if (index >= 2u)
        {
            previous = r_u32(points - 20u);
            duration -= previous;
        }
        factor = spline_divide(4096, (sint32)duration);
        for (axis = 0u; axis < 3u; ++axis)
        {
            first = r_u32(points + 16u + axis * 4u);
            second = r_u32(points - 16u + axis * 4u);
            left[axis] = (sint32)((first - second) * (uint32)factor) / 4096;
        }
    }
    else
    {
        left[0] = 0;
        left[1] = 0;
        left[2] = 0;
    }
    duration = r_u32(points + 28u);
    if (duration != 0u)
    {
        if (r_u16(state + 52u) != 0u)
        {
            previous = r_u32(points - 4u);
            duration -= previous;
        }
        factor = spline_divide(4096, (sint32)duration);
        for (axis = 0u; axis < 3u; ++axis)
        {
            first = r_u32(points + 32u + axis * 4u);
            second = r_u32(points + axis * 4u);
            right[axis] = (sint32)((first - second) * (uint32)factor) / 4096;
        }
    }
    else
    {
        right[0] = 0;
        right[1] = 0;
        right[2] = 0;
    }
    for (axis = 0u; axis < 3u; ++axis)
    {
        first = r_u32(points + axis * 4u);
        second = r_u32(points + 16u + axis * 4u);
        value = ((first - second) << 1) + (uint32)left[axis] + (uint32)right[axis];
        w_u32(state + 4u + axis * 4u, (sint32)value / 16);
    }
    for (axis = 0u; axis < 3u; ++axis)
    {
        first = r_u32(points + axis * 4u);
        second = r_u32(points + 16u + axis * 4u);
        value = second * 3u - first * 3u - ((uint32)left[axis] << 1) - (uint32)right[axis];
        w_u32(state + 16u + axis * 4u, (sint32)value / 16);
    }
    for (axis = 0u; axis < 3u; ++axis)
        w_u32(state + 28u + axis * 4u, left[axis] / 16);
    result = left[2] / 16;
    first = r_u32(points);
    second = r_u32(points + 4u);
    value = r_u32(points + 8u);
    w_u32(state + 40u, first);
    w_u32(state + 44u, second);
    w_u32(state + 48u, value);
    return (uint32)result;
}

uint32 sub_8003DFFC(uint32 output, uint32 state, uint32 ticks)
{
    uint32 elapsed, index, table, time, previous, first, second, third, axis;
    uint32 value, constant;
    sint32 fraction, squared, cubed;
    FUNCTION_MARKER(0x8003DFFCu, "SLUS_005.10");
    elapsed = r_u16(state + 54u);
    index = r_u16(state + 52u);
    table = r_u32(state);
    elapsed += ticks;
    w_u16(state + 54u, elapsed);
    time = r_u32(table + (index << 4) + 12u);
    elapsed &= 0xFFFFu;
    if ((sint32)time < (sint32)elapsed)
    {
        w_u16(state + 52u, index + 1u);
        time = r_u32(table + (((index + 1u) & 0xFFFFu) << 4) + 12u);
        if (time == 0u)
        {
            index = r_u16(state + 52u);
            first = r_u32(table + (index << 4));
            second = r_u32(table + (index << 4) + 4u);
            third = r_u32(table + (index << 4) + 8u);
            w_u32(output, first);
            w_u32(output + 4u, second);
            w_u32(output + 8u, third);
            return 0u;
        }
        (void)sub_8003DC10(state);
    }
    index = r_u16(state + 52u);
    previous = 0u;
    if (index != 0u)
    {
        table = r_u32(state);
        previous = r_u32(table + (index << 4) - 4u);
    }
    index = r_u16(state + 52u);
    table = r_u32(state);
    time = r_u32(table + (index << 4) + 12u);
    fraction = spline_divide((sint32)((elapsed - previous) << 12), (sint32)(time - previous));
    squared = (sint32)((uint32)fraction * (uint32)fraction) / 4096;
    cubed = (sint32)((uint32)squared * (uint32)fraction) / 4096;
    for (axis = 0u; axis < 3u; ++axis)
    {
        first = r_u32(state + 4u + axis * 4u);
        second = r_u32(state + 16u + axis * 4u);
        third = r_u32(state + 28u + axis * 4u);
        value = first * (uint32)cubed + second * (uint32)squared + third * (uint32)fraction;
        constant = r_u32(state + 40u + axis * 4u);
        w_u32(output + axis * 4u, (uint32)((sint32)value / 256) + constant);
    }
    return output;
}

uint32 sub_8003DFD8(uint32 state, uint32 incoming_v0)
{
    uint32 allocation;
    FUNCTION_MARKER(0x8003DFD8u, "SLUS_005.10");
    allocation = r_u32(state);
    sub_80045088(allocation);
    return incoming_v0;
}

uint32 sub_8003DFB0(uint32 state, uint32 points)
{
    FUNCTION_MARKER(0x8003DFB0u, "SLUS_005.10");
    w_u32(state, points);
    w_u16(state + 52u, 0u);
    w_u16(state + 54u, 0u);
    return sub_8003DC10(state);
}

uint32 sub_8003DBB0(uint32 camera, uint32 points)
{
    uint32 flags, active;
    FUNCTION_MARKER(0x8003DBB0u, "SLUS_005.10");
    flags = r_u32(camera);
    active = flags & 0x100000u;
    if (active != 0u)
        (void)sub_8003DFD8(camera + 156u, active);
    (void)sub_8003DFB0(camera + 156u, points);
    flags = r_u32(camera) | 0x180000u;
    w_u32(camera, flags);
    return flags;
}

uint32 sub_80101464_SKIRESRT(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    uint32 contact, vehicle, level, camera, sled, swap, choice, flags;
    uint32 x, y, z, previous, vehicle_y, path, voice, asset, samples;
    sint32 contact_kind, side;
    FUNCTION_MARKER(0x00001464u, "SKIRESRT.DLL");
    if (mode == 1u)
    {
        (void)sub_80101390(object);
    }
    else if (mode == 3u)
    {
        contact = r_u32(value + 12u);
        contact_kind = r_s16(contact + 6u);
        vehicle = r_u32(value);
        if (contact_kind != 0 || r_u8(vehicle + 4u) != 2u || r_s16(vehicle + 6u) >= 0)
            return sub_800223DC(object, mode, value);
        level = r_u32(0x800659FCu);
        if (r_u16(level + 162u) == 0u)
            return sub_800223DC(object, mode, value);
        side = r_s16(object + 66u);
        swap = r_u16(level + 160u);
        camera = r_u32(vehicle + 224u);
        choice = side == 0;
        if (swap != 0u)
            choice ^= 1u;
        sled = r_u32(level + 152u + (choice << 2));
        w_u32(sled + 128u, vehicle);
        flags = r_u32(vehicle);
        w_u32(vehicle + 100u, module + 0x1050u);
        w_u32(vehicle + 120u, sled);
        w_u32(vehicle, (flags | 0x01000020u) & 0xFFFFFFF7u);
        x = r_u32(sled + 36u);
        previous = r_u32(vehicle + 36u);
        vehicle_y = r_u32(vehicle + 40u);
        w_u32(vehicle + 128u, (x - previous) << 2);
        y = r_u32(sled + 40u);
        w_u32(vehicle + 132u, (y - (vehicle_y - 0x10000u)) << 2);
        z = r_u32(sled + 44u);
        previous = r_u32(vehicle + 44u);
        z = (z - previous) << 2;
        w_u32(vehicle + 136u, z);
        voice = (uint32)r_s8(vehicle + 5u);
        (void)sub_80044574(voice, 0u, z);
        (void)sub_80020890(vehicle, 32u);
        if (camera != 0u)
        {
            path = sub_800116F4(48u);
            x = r_u32(camera + 72u);
            y = r_u32(camera + 76u);
            z = r_u32(camera + 80u);
            w_u32(path, x);
            w_u32(path + 4u, y);
            w_u32(path + 8u, z);
            w_u32(path + 12u, 120u);
            x = r_u32(sled + 72u);
            w_u32(path + 16u, x);
            y = r_u32(sled + 76u);
            w_u32(path + 20u, y - 204800u);
            side = r_s16(object + 66u);
            z = r_u32(sled + 80u);
            w_u32(path + 24u, z + (side != 0 ? 0u - 409600u : 409600u));
            w_u32(path + 28u, 0u);
            (void)sub_8003DBB0(camera, path);
        }
        voice = sub_8004410C();
        asset = r_u32(object + 88u);
        samples = r_u32(asset + 8u);
        (void)sub_800447E8(voice, samples, 5u, vehicle + 36u);
    }
    return sub_800223DC(object, mode, value);
}

MATRIX *sub_8001B07C(MATRIX *destination, uint32 descriptor)
{
    VECTOR translation;
    FUNCTION_MARKER(0x8001B07Cu, "SLUS_005.10");
    (void)RotMatrixYXZ((SVECTOR *)psx_addr(descriptor + 16u, 6u), destination);
    translation.vx = r_s32(descriptor + 4u);
    translation.vy = r_s32(descriptor + 8u);
    translation.vz = r_s32(descriptor + 12u);
    (void)TransMatrix(destination, &translation);
    return destination;
}

enum
{
    V8_PROFILE_PAYLOAD_SIZE = 0x8C,
    V8_PROFILE_HEADER_SIZE = 16,
    V8_PROFILE_FILE_SIZE = V8_PROFILE_HEADER_SIZE + V8_PROFILE_PAYLOAD_SIZE
};

static uint32 v8_profile_crc(const uint8 *payload)
{
    uint32 crc = 0xFFFFFFFFu, index, bit;
    for (index = 0u; index < V8_PROFILE_PAYLOAD_SIZE; ++index)
    {
        crc ^= payload[index];
        for (bit = 0u; bit < 8u; ++bit)
            crc = (crc >> 1) ^ ((0u - (crc & 1u)) & 0xEDB88320u);
    }
    return ~crc;
}

static void v8_pack_profile(uint8 *payload)
{
    uint32 native_word_1;
    uint32 native_word_2;
    uint32 native_word_3;
    uint16 native_word_4;
    uint16 native_word_5;

    uint32 offset, volume, setting, mono, difficulty, screen_x, screen_y;
    for (offset = 0u; offset < 0x60u; offset += 4u)
        (native_word_1 = (uint32)(r_u32(0x80056774u + offset)), (void)memcpy(payload + offset, &native_word_1, sizeof(native_word_1)));
    volume = r_u16(0x80065C04u);
    setting = r_u16(0x80065BE8u);
    mono = r_u8(0x800658ACu);
    difficulty = r_u8(0x8006531Au);
    screen_x = r_u8(0x8006531Cu);
    screen_y = r_u8(0x8006531Du);
    for (offset = 0u; offset < 24u; offset += 4u)
        (native_word_2 = (uint32)(r_u32(0x800567D4u + offset)), (void)memcpy(payload + 0x60u + offset, &native_word_2, sizeof(native_word_2)));
    for (offset = 0u; offset < 12u; offset += 4u)
        (native_word_3 = (uint32)(r_u32(0x80065950u + offset)), (void)memcpy(payload + 0x78u + offset, &native_word_3, sizeof(native_word_3)));
    (native_word_4 = (uint16)volume, (void)memcpy(payload + 0x84u, &native_word_4, sizeof(native_word_4)));
    (native_word_5 = (uint16)setting, (void)memcpy(payload + 0x86u, &native_word_5, sizeof(native_word_5)));
    payload[0x88u] = mono == 0u;
    payload[0x89u] = (uint8)difficulty;
    payload[0x8Au] = (uint8)screen_x;
    payload[0x8Bu] = (uint8)screen_y;
}

static void v8_unpack_profile(const uint8 *payload)
{
    uint32 native_word_1;
    uint16 native_word_2;
    uint16 native_word_3;
    uint32 native_word_4;
    uint32 native_word_5;

    uint32 offset, enabled, volume, setting;
    for (offset = 0u; offset < 0x60u; offset += 4u)
        w_u32(0x80056774u + offset, (memcpy(&native_word_1, payload + offset, sizeof(native_word_1)), native_word_1));
    enabled = payload[0x88u];
    volume = (memcpy(&native_word_2, payload + 0x84u, sizeof(native_word_2)), native_word_2);
    setting = (memcpy(&native_word_3, payload + 0x86u, sizeof(native_word_3)), native_word_3);
    for (offset = 0u; offset < 24u; offset += 4u)
        w_u32(0x800567D4u + offset, (memcpy(&native_word_4, payload + 0x60u + offset, sizeof(native_word_4)), native_word_4));
    for (offset = 0u; offset < 12u; offset += 4u)
        w_u32(0x80065950u + offset, (memcpy(&native_word_5, payload + 0x78u + offset, sizeof(native_word_5)), native_word_5));
    (void)sub_80044080(enabled, volume, setting);
    w_u8(0x8006531Au, payload[0x89u]);
    w_u8(0x8006531Cu, payload[0x8Au]);
    w_u8(0x8006531Du, payload[0x8Bu]);
}

sint32 v8_save_profile(void)
{
    uint32 native_word_1;
    uint32 native_word_2;
    uint32 native_word_3;

    uint8 file[V8_PROFILE_FILE_SIZE];
    uint8 *payload = file + V8_PROFILE_HEADER_SIZE;
    v8_pack_profile(payload);
    file[0] = 'V';
    file[1] = '8';
    file[2] = 'S';
    file[3] = 'V';
    (native_word_1 = (uint32)(1u), (void)memcpy(file + 4u, &native_word_1, sizeof(native_word_1)));
    (native_word_2 = (uint32)(V8_PROFILE_PAYLOAD_SIZE), (void)memcpy(file + 8u, &native_word_2, sizeof(native_word_2)));
    (native_word_3 = (uint32)(v8_profile_crc(payload)), (void)memcpy(file + 12u, &native_word_3, sizeof(native_word_3)));
    return xport_save(file, V8_PROFILE_FILE_SIZE);
}

sint32 v8_load_profile(void)
{
    uint32 native_word_1;
    uint32 native_word_2;
    uint32 native_word_3;

    uint8 file[V8_PROFILE_FILE_SIZE];
    const uint8 *payload = file + V8_PROFILE_HEADER_SIZE;
    sint32 bytes = xport_load(file, V8_PROFILE_FILE_SIZE);
    if (bytes <= 0)
        return bytes;
    if (bytes != V8_PROFILE_FILE_SIZE || file[0] != 'V' || file[1] != '8' || file[2] != 'S' || file[3] != 'V' || (memcpy(&native_word_1, file + 4u, sizeof(native_word_1)), native_word_1) != 1u || (memcpy(&native_word_2, file + 8u, sizeof(native_word_2)), native_word_2) != V8_PROFILE_PAYLOAD_SIZE || (memcpy(&native_word_3, file + 12u, sizeof(native_word_3)), native_word_3) != v8_profile_crc(payload) || payload[0x88u] > 1u)
        return -1;
    v8_unpack_profile(payload);
    return bytes;
}

/* Host rectangle closure for the original immediate TILE operation */
void v8_native_1A0AC(const PSX_RECT *rectangle, uint32 color)
{
    TILE packet;
    packet.tag = 0x03000000u;
    packet.rgbc.code = 0x60u;
    packet.rgbc.r = (uint8)color;
    packet.rgbc.g = (uint8)(color >> 8u);
    packet.rgbc.b = (uint8)(color >> 16u);
    packet.p[0].x = rectangle->x;
    packet.p[0].y = rectangle->y;
    packet.w = rectangle->w;
    packet.h = rectangle->h;
    DrawPrim(&packet);
}

uint32 sub_80019034(uint32 asset, uint32 flags);
uint32 sub_800190A8(uint32 font);
void sub_80019E20(void);
uint32 sub_8001A2AC(uint32 handle, uint32 x, uint32 y);
void v8_native_19A58(uint32 font, uint32 text, const PSX_RECT *rectangle, uint32 flags, uint32 incoming_s2, uint32 incoming_s3);
uint32 sub_80101A30(uint32 base, uint32 count, uint32 text);

uint32 sub_801072EC(uint32 base, uint32 active, uint32 selected)
{
    uint32 resources, font, height, index, table, color, text;
    PSX_RECT row, cursor;
    FUNCTION_MARKER(0x000072ECu, "SHELL.DLL");
    resources = r_u32(base + 0x13388u);
    font = sub_80019034(resources + r_u32(resources + 8u), 1u);
    row.x = 32;
    row.y = 128;
    row.w = 0;
    height = r_u8(r_u32(font) + 6u) + 2u;
    row.h = (sint16)height;
    cursor.x = 16;
    cursor.y = (sint16)(128u + selected * height);
    cursor.w = 16;
    cursor.h = (sint16)height;
    sub_80019E20();
    table = base + 0x11EE4u;
    for (index = 0u; index < 8u; ++index)
    {
        color = r_u32(font + 4u) & 0xFF000000u;
        if (active != 0u)
            color |= 0x576044u;
        else if (index == selected)
            color |= 0x808080u;
        else
            color |= 0x607Cu;
        w_u32(font + 4u, color);
        text = r_u32(table);
        v8_native_19A58(font, text, &row, 8u, table, selected);
        row.y = (sint16)((uint16)row.y + (uint16)row.h);
        table += 4u;
    }
    if (active == 0u)
    {
        w_u8(font + 4u, 128u);
        w_u8(font + 5u, 128u);
        w_u8(font + 6u, 128u);
    }
    v8_native_19A58(font, base + 0x938u, &cursor, 8u, table, selected);
    return sub_800190A8(font);
}

void sub_80107470(uint32 base, uint32 count, uint32 text)
{
    uint32 resources, height, heading;
    PSX_RECT rectangle = {224, 420, 416, 60};
    FUNCTION_MARKER(0x00007470u, "SHELL.DLL");
    sub_80019E20();
    resources = r_u32(base + 0x13388u);
    height = r_u8(resources + r_u32(resources + 8u) + 6u);
    heading = r_u32(base + 0x1339Cu);
    (void)sub_8001A2AC(heading, 0u, 442u - (height >> 1u));
    v8_native_1A0AC(&rectangle, 0u);
    sub_80101A30(base, count, text);
}

uint32 sub_80107510(uint32 base, uint32 selected)
{
    FUNCTION_MARKER(0x00007510u, "SHELL.DLL");
    sub_80107470(base, 4u, base + 0x700u);
    return sub_801072EC(base, 0u, selected);
}

uint32 sub_8010754C(uint32 base, uint32 selected, uint32 count, uint32 text)
{
    FUNCTION_MARKER(0x0000754Cu, "SHELL.DLL");
    sub_80107470(base, count, text);
    return sub_801072EC(base, 1u, selected);
}

/* Replace only the card row with direct Save and Load actions */
static void v8_profile_options_rows(uint32 base, uint32 active, uint32 selected)
{
    uint32 resources = r_u32(base + 0x13388u), font, height, index, text, color;
    PSX_RECT row, cursor;
    font = sub_80019034(resources + r_u32(resources + 8u), 1u);
    height = r_u8(r_u32(font) + 6u) + 2u;
    row.x = 32;
    row.y = 128;
    row.w = 0;
    row.h = (sint16)height;
    cursor.x = 16;
    cursor.y = (sint16)(128u + selected * height);
    cursor.w = 16;
    cursor.h = (sint16)height;
    sub_80019E20();
    for (index = 0u; index < 9u; ++index)
    {
        color = r_u32(font + 4u) & 0xFF000000u;
        w_u32(font + 4u, color | (active != 0u ? 0x576044u : (index == selected ? 0x808080u : 0x607Cu)));
        if (index == 1u)
            text = base + 0xD6Cu;
        else if (index == 8u)
            text = base + 0xD74u;
        else
            text = r_u32(base + 0x11EE4u + index * 4u);
        v8_native_19A58(font, text, &row, 8u, 0u, selected);
        row.y = (sint16)((uint16)row.y + height);
    }
    if (active == 0u)
    {
        w_u8(font + 4u, 128u);
        w_u8(font + 5u, 128u);
        w_u8(font + 6u, 128u);
    }
    v8_native_19A58(font, base + 0x938u, &cursor, 8u, 0u, selected);
    (void)sub_800190A8(font);
}

uint32 sub_80011A10(void);
uint32 sub_800126F0(void);

/* Save actions need one new press and never enter card or slot selection */
static void v8_profile_option_action(uint32 base, uint32 load)
{
    uint32 first, input;
    sint32 result;
    for (;;)
    {
        (void)sub_80011A10();
        DrawOTag((uint32 *)psx_addr(r_u32(0x80065910u) + 0x3FFCu, 4u));
        (void)VSync(0);
        (void)DrawSync(0);
        sub_800126F0();
        first = r_u32(0x80065930u);
        input = first | r_u32(0x80065934u);
        if ((input & 0x00400000u) != 0u)
        {
            result = load != 0u ? v8_load_profile() : v8_save_profile();
            if (load != 0u && result > 0)
            {
                w_u32(base + 0x133B4, sub_801012F8(base));
                sub_8010A070();
            }
            if (result < 0)
                V8_DEBUG_FPRINTF(stderr, "V8: profile %s failed\n", load != 0u ? "load" : "save");
        }
        if ((input & 0x50900000u) != 0u)
            return;
    }
}

uint32 sub_80011834(void);
uint32 sub_80015F80(uint32 name);
uint32 sub_8001A640(uint32 asset, uint32 animation);
uint32 sub_80043CE0(uint32 mode);
void sub_800165CC(uint32 wait);
void sub_80019E7C(uint32 mode);
uint32 sub_8001D3D8(void);
uint32 sub_8001D370(void);
MATRIX *v8_native_16DA8(MATRIX *matrix);
uint32 v8_native_1D9C0(const MATRIX *matrix, uint32 distance);
uint32 sub_8010223C(uint32 base);
uint32 sub_8010DC18(uint32 base, uint32 asset, uint32 x, uint32 y, uint32 flags);
uint32 sub_8001A1E8(uint32 x, uint32 y, uint32 width, uint32 height);
uint32 sub_8001A994(uint32 object);
uint32 sub_800183EC(uint32 allocation, uint32 incoming_v0);
uint32 sub_8001AA38(uint32 object);

void sub_8010C1C4(uint32 base)
{
    uint32 asset, animation, table, image, clut, colors, color, gray, index;
    uint32 selected = 0, resources, height, rows[9], first, input, target;
    uint32 x, y, width, object;
    volatile uint32 bitmap_size;
    sint32 result;
    MATRIX matrix;
    VECTOR translation;
    PSX_RECT rectangle;
    FUNCTION_MARKER(0x0000C1C4, "SHELL.DLL");
    (void)sub_80011834();
    asset = sub_80015F80(base + 0xF98);
    animation = sub_80015F80(base + 0xFAC);
    object = sub_8001A640(asset, animation);
    w_u32(base + 0x13394, object);
    table = sub_80015F80(base + 0xFC0);
    image = table + r_u32(table + 4);
    w_u32(base + 0x13398, table);
    if ((r_u32(image + 4) & 8) != 0)
    {
        clut = image + 12;
        colors = image + 20;
        /* Keep the block-size read from the original TIM parse */
        bitmap_size = r_u32(image + 8);
        (void)bitmap_size;
    }
    else
    {
        clut = 0;
        colors = 0;
    }
    for (index = 0; (sint32)index < r_s16(clut + 4); ++index)
    {
        color = r_u16(colors + index * 2);
        gray = (29 * (color & 31) + 150 * ((color >> 5) & 31) + 29 * ((color >> 10) & 31)) / 256;
        w_u16(colors + index * 2, 1057 * gray);
    }
    for (;;)
    {
        /* keep the menu track across options transitions */
        /* (void)sub_80043CE0(0); */
        sub_800165CC(0);
        (void)SetDispMask(0);
        sub_80019E7C(1);
        sub_8010223C(base);
        (void)sub_8001D3D8();
        sub_8001D404(0, base + 0x628, 0xFFFFFF);
        sub_8001D404(1, base + 0xFD4, 0x404080);
        (void)v8_native_16DA8(&matrix);
        translation.vx = r_s32(base + 0x798);
        translation.vy = r_s32(base + 0x79C);
        translation.vz = r_s32(base + 0x7A0);
        (void)TransMatrix(&matrix, &translation);
        (void)v8_native_1D9C0(&matrix, 512);
        (void)sub_8001D370();
        sub_80019E20();
        table = r_u32(base + 0x13398);
        sub_8010DC18(base, table + r_u32(table + 80), 0, 0, 0);
        resources = r_u32(base + 0x13388);
        height = r_u8(resources + r_u32(resources + 8) + 6);
        object = sub_8001A1E8(0, 442 - (height >> 1), 224, height);
        resources = r_u32(base + 0x13388);
        asset = r_u32(resources + 8);
        w_u32(base + 0x1339C, object);
        height = r_u8(resources + asset + 6);
        w_u16(base + 0x122BA, 9 * (height + 2));
        for (index = 0; index < 9; ++index)
        {
            resources = r_u32(base + 0x13388);
            height = r_u8(resources + r_u32(resources + 8) + 6);
            x = r_s16(base + 0x122B4);
            y = r_s16(base + 0x122B6);
            width = r_s16(base + 0x122B8);
            rows[index] = sub_8001A1E8(x, y + index * (height + 2), width, height);
        }
        for (;;)
        {
            sub_80107470(base, 4, base + 0x700);
            v8_profile_options_rows(base, 0, selected);
            (void)sub_8001A994(r_u32(base + 0x13394));
            rectangle.x = 224;
            rectangle.y = 48;
            rectangle.w = 416;
            rectangle.h = 372;
            v8_native_1A0AC(&rectangle, 0);
            (void)SetDispMask(1);
            result = 0;
            if (selected == 8)
                v8_profile_option_action(base, 1);
            else
            {
                target = r_u32(base + 0xFE0 + selected * 4);
                switch (target - base)
                {
                    case 0xC4EC:
                        result = (sint32)sub_801076C0(base, 0, base + 0x1078);
                        break;
                    case 0xC4FC:
                        v8_profile_option_action(base, 0);
                        break;
                    case 0xC50C:
                        (void)sub_80108348(base, 0);
                        break;
                    case 0xC51C:
                        (void)sub_801088B4(base, 0, 0);
                        break;
                    case 0xC530:
                        (void)sub_801088B4(base, 0, 1);
                        break;
                    case 0xC544:
                        (void)sub_801097E0(base, 0);
                        break;
                    case 0xC554:
                        (void)sub_8010A0D4(base, 0);
                        break;
                    case 0xC564:
                        result = (sint32)sub_8010BFA4(base, base + 0xFE0);
                        /* credits owns its soundtrack until the player closes */
                        (void)sub_80043CE0(0);
                        break;
                    case 0xC574:
                        break;
                    default:
                        V8_DEBUG_FPRINTF(stderr, "V8: unresolved Shell options target %08X\n", target);
                        abort();
                }
            }
            if (result < 0)
            {
                (void)sub_800183EC(rows[8], 0);
                break;
            }
            first = r_u32(0x80065930);
            input = first | r_u32(0x80065934);
            sub_80019E20();
            resources = r_u32(base + 0x13388);
            height = r_u8(resources + r_u32(resources + 8) + 6);
            y = r_s16(base + 0x122B6);
            x = r_s16(base + 0x122B4);
            (void)sub_8001A2AC(rows[selected], x, y + selected * (height + 2));
            if ((input & 0x10000000) != 0 && selected > 0)
                --selected;
            if ((input & 0x40000000) != 0 && selected < 8)
                ++selected;
            if ((input & 0x900000) != 0)
            {
                for (index = 0; index < 9; ++index)
                    (void)sub_800183EC(rows[index], 0);
                (void)sub_800183EC(r_u32(base + 0x1339C), 0);
                (void)sub_8001AA38(r_u32(base + 0x13394));
                sub_80045088(r_u32(base + 0x13398));
                return;
            }
        }
    }
}

uint32 v8_native_1A2CC(const PSX_RECT *rectangle, uint32 x, uint32 y, uint32 color);
uint32 sub_80018124(uint32 width, uint32 height, uint32 wa, uint32 ha, uint32 mw, uint32 mh);
uint32 sub_8001AC44(uint32 object, uint32 index, uint32 flags, uint32 mode);
uint32 sub_8001DC1C(uint32 object);
uint32 sub_8001D708(uint32 object);
uint32 sub_8001FCB4(uint32 object, uint32 time);
void v8_native_1A4F8(uint32 handle, uint32 flags);
uint32 render_object(uint32 object);
uint32 sub_8001A584(uint32 handle);
uint32 sub_8001A4AC(uint32 handle, uint32 incoming_v0);
uint32 sub_8001AF48(uint32 object, uint32 incoming_v0);
void sub_8004454C(uint32 voice, uint32 table, uint32 sample);
uint32 sub_8004445C(uint32 voice, uint32 table, uint32 sample);
void sub_8001A0AC(uint32 rectangle, uint32 color);

uint32 sub_80108348(uint32 base, uint32 active)
{
    uint32 handle, saved, allocation, resources, font, first_object, second_object;
    uint32 x, y, z, desired, angle, tick, first, input, sound, value, result;
    sint32 step;
    FUNCTION_MARKER(0x00008348u, "SHELL.DLL");
    handle = v8_native_1A2CC((const PSX_RECT *)psx_addr(base + 0xA44u, 8u), 184u, 24u, 0u);
    saved = r_u8(0x8006531Au);
    allocation = sub_80018124(16u, 8u, 1u, 1u, 1u, 1u);
    resources = r_u32(base + 0x13388u);
    font = sub_80019034(resources + r_u32(resources + 4u), 1u);
    w_u8(font + 4u, 50u);
    w_u8(font + 5u, 115u);
    w_u8(font + 6u, 100u);
    v8_native_19A58(font, base + 0xA4Cu, (const PSX_RECT *)psx_addr(base + 0x994u, 8u), 2u, 0u, 0u);
    (void)sub_800190A8(font);
    first_object = sub_8001AC44(r_u32(base + 0x13394u), 0u, 128u, 0u);
    w_u16(r_u32(first_object + 48u) + 40u, 64u);
    x = r_u32(base + 0x81Cu);
    y = r_u32(base + 0x820u);
    z = r_u32(base + 0x824u);
    w_u32(first_object + 72u, x);
    w_u32(first_object + 76u, y);
    w_u32(first_object + 80u, z);
    (void)sub_8001DC1C(first_object);
    (void)sub_8001D708(first_object);
    second_object = sub_8001AC44(r_u32(base + 0x13394u), 1u, 128u, 8u);
    desired = ((uint32)r_s8(0x8006531Au) << 12u) / 3u;
    x = r_u32(base + 0x81Cu);
    y = r_u32(base + 0x820u);
    z = r_u32(base + 0x824u);
    w_u32(second_object + 72u, x);
    w_u32(second_object + 76u, y);
    w_u32(second_object + 80u, z);
    w_u16(second_object + 66u, (uint16)desired);
    (void)sub_8001DC1C(second_object);
    resources = r_u32(base + 0x13388u);
    font = sub_80019034(resources + r_u32(resources + 8u), 1u);
    for (;;)
    {
        value = r_u32(font + 4u) & 0xFF000000u;
        w_u32(font + 4u, value | (active != 0u ? 0x808080u : 0x404040u));
        sub_8001A0AC(base + 0x11FA8u, 0u);
        value = (uint32)r_s8(0x8006531Au);
        value = r_u32(base + 0x11FB0u + value * 4u);
        v8_native_19A58(font, value, (const PSX_RECT *)psx_addr(base + 0x11FA8u, 8u), 10u, 0u, 0u);
        if (active != 0u)
        {
            w_u8(font + 4u, 0u);
            w_u8(font + 5u, 128u);
            w_u8(font + 6u, 0u);
            v8_native_19A58(font, base + 0x7A8u, (const PSX_RECT *)psx_addr(base + 0x11FA8u, 8u), 8u, 0u, 0u);
            v8_native_19A58(font, base + 0x7ACu, (const PSX_RECT *)psx_addr(base + 0x11FA8u, 8u), 9u, 0u, 0u);
        }
        do
        {
            desired = ((uint32)r_s8(0x8006531Au) << 12u) / 3u;
            angle = r_u16(second_object + 66u);
            step = (sint16)((desired - angle) << 4u);
            w_u16(second_object + 66u, (uint16)(angle + (uint32)(step / 256)));
            (void)sub_80011A10();
            tick = r_u16(0x800659D0u);
            w_u16(0x800659D0u, (uint16)(tick + 1u));
            (void)sub_8001FCB4(second_object, (uint32)(sint32)(sint16)tick);
            (void)sub_8001D708(second_object);
            v8_native_1A4F8(handle, 0u);
            (void)render_object(second_object);
            (void)render_object(first_object);
            DrawOTag((uint32 *)psx_addr(r_u32(0x80065910u) + 0x3FFCu, 4u));
            (void)VSync(0);
            (void)DrawSync(0);
            (void)sub_8001A584(handle);
            sub_800126F0();
            first = r_u32(0x80065930u);
            input = first | r_u32(0x80065934u);
        } while ((input & (active != 0u ? 0xA8D00000u : 0x58D00000u)) == 0u);
        sub_80019E20();
        if (active != 0u)
        {
            sound = (input & 0x900000u) != 0u ? 13u : ((input & 0x8400000u) != 0u ? 8u : 9u);
            sub_8004454C(1u, r_u32(base + 0x1338Cu), sound);
            if ((sint32)input < 0)
                w_u8(0x8006531Au, (uint8)(r_u8(0x8006531Au) - 1u));
            if ((input & 0x20000000u) != 0u)
                w_u8(0x8006531Au, (uint8)(r_u8(0x8006531Au) + 1u));
            if ((input & 0x900000u) != 0u)
                w_u8(0x8006531Au, (uint8)saved);
            if ((input & 0x8500000u) != 0u)
            {
                active = 0u;
                sub_80107470(base, 4u, base + 0x700u);
                v8_profile_options_rows(base, 0u, 2u);
            }
            value = ((uint32)r_s8(0x8006531Au) + 3u) % 3u;
            w_u8(0x8006531Au, (uint8)value);
        }
        else
        {
            (void)sub_8004445C(1u, r_u32(base + 0x1338Cu), (input & 0x8500000u) != 0u ? 8u : 0u);
            if ((input & 0x50100000u) != 0u)
            {
                value = 0x08400000u;
                break;
            }
            if ((input & 0x8400000u) != 0u)
            {
                active = 1u;
                v8_profile_options_rows(base, 1u, 2u);
            }
        }
        if ((input & 0x800000u) != 0u)
        {
            value = 0x00800000u;
            break;
        }
    }
    result = sub_8001A4AC(handle, value);
    result = sub_8001AF48(first_object, result);
    (void)sub_8001AF48(second_object, result);
    result = sub_800190A8(font);
    return sub_800183EC(allocation, result);
}

void sub_8010A070(void)
{
    DISPENV environment;
    sint32 x, y;
    FUNCTION_MARKER(0x0000A070u, "SHELL.DLL");
    (void)SetDefDispEnv(&environment, 0, 0, 640, 480);
    x = r_s8(0x8006531Cu);
    y = r_s8(0x8006531Du);
    environment.screen.x = (sint16)x;
    environment.screen.y = (sint16)y;
    (void)PutDispEnv(&environment);
}

uint32 sub_8010A0D4(uint32 base, uint32 active)
{
    uint32 handle, object, resources, font, saved_x, saved_y, x, y, z;
    uint32 tick, first, input, angle_x, angle_y, raw, result;
    sint32 position;
    FUNCTION_MARKER(0x0000A0D4u, "SHELL.DLL");
    handle = v8_native_1A2CC((const PSX_RECT *)psx_addr(base + 0xCD8u, 8u), 184u, 0xFFFFFFECu, 0u);
    object = sub_8001AC44(r_u32(base + 0x13394u), 5u, 128u, 8u);
    resources = r_u32(base + 0x13388u);
    font = sub_80019034(resources + r_u32(resources + 4u), 1u);
    saved_x = r_u8(0x8006531Cu);
    saved_y = r_u8(0x8006531Du);
    x = r_u32(base + 0xCE0u);
    y = r_u32(base + 0xCE4u);
    z = r_u32(base + 0xCE8u);
    w_u32(object + 72u, x);
    w_u32(object + 76u, y);
    w_u32(object + 80u, z);
    (void)sub_8001DC1C(object);
    w_u8(font + 4u, 50u);
    w_u8(font + 5u, 115u);
    w_u8(font + 6u, 100u);
    v8_native_19A58(font, base + 0xCECu, (const PSX_RECT *)psx_addr(base + 0x994u, 8u), 2u, 0u, 0u);
    (void)sub_800190A8(font);
    for (;;)
    {
        (void)sub_80011A10();
        tick = r_u16(0x800659D0u);
        w_u16(0x800659D0u, (uint16)(tick + 1u));
        (void)sub_8001FCB4(object, (uint32)(sint32)(sint16)tick);
        angle_y = r_u16(object + 66u);
        angle_x = r_u16(object + 64u);
        w_u16(object + 66u, (uint16)(angle_y + 17u));
        w_u16(object + 64u, (uint16)(angle_x + 13u));
        (void)sub_8001D708(object);
        v8_native_1A4F8(handle, 0u);
        (void)render_object(object);
        DrawOTag((uint32 *)psx_addr(r_u32(0x80065910u) + 0x3FFCu, 4u));
        (void)VSync(0);
        (void)DrawSync(0);
        (void)sub_8001A584(handle);
        sub_800126F0();
        first = r_u32(0x80065930u);
        input = first | r_u32(0x80065934u);
        sub_80019E20();
        if (active != 0u)
        {
            if ((input & 0xF0000000u) != 0u)
                sub_8004454C(1u, r_u32(base + 0x1338Cu), 9u);
            if ((input & 0x1000u) != 0u)
            {
                position = r_s8(0x8006531Du);
                raw = r_u8(0x8006531Du);
                if (position > 0)
                    w_u8(0x8006531Du, (uint8)(raw - 1u));
            }
            if ((input & 0x4000u) != 0u)
            {
                position = r_s8(0x8006531Du);
                raw = r_u8(0x8006531Du);
                if (position < 16)
                    w_u8(0x8006531Du, (uint8)(raw + 1u));
            }
            if ((input & 0x8000u) != 0u)
            {
                position = r_s8(0x8006531Cu);
                raw = r_u8(0x8006531Cu);
                if (position >= -10)
                    w_u8(0x8006531Cu, (uint8)(raw - 1u));
            }
            if ((input & 0x2000u) != 0u)
            {
                position = r_s8(0x8006531Cu);
                raw = r_u8(0x8006531Cu);
                if (position < 16)
                    w_u8(0x8006531Cu, (uint8)(raw + 1u));
            }
            if ((input & 0x900000u) != 0u)
            {
                w_u8(0x8006531Cu, (uint8)saved_x);
                w_u8(0x8006531Du, (uint8)saved_y);
            }
            sub_8010A070();
            if ((input & 0x8D00000u) != 0u)
            {
                (void)sub_8004445C(1u, r_u32(base + 0x1338Cu), (input & 0x900000u) != 0u ? 13u : 8u);
                sub_8001A0AC(base + 0x121CCu, 0u);
                active = 0u;
                sub_80107470(base, 4u, base + 0x700u);
                v8_profile_options_rows(base, 0u, 6u);
            }
        }
        else
        {
            if ((input & 0x50100000u) != 0u)
                break;
            if ((input & 0x8400000u) != 0u)
            {
                resources = r_u32(base + 0x13388u);
                font = sub_80019034(resources + r_u32(resources + 8u), 1u);
                (void)sub_8004445C(1u, r_u32(base + 0x1338Cu), 8u);
                v8_native_19A58(font, base + 0xD00u, (const PSX_RECT *)psx_addr(base + 0x121CCu, 8u), 2u, 0u, 0u);
                (void)sub_800190A8(font);
                active = 1u;
                v8_profile_options_rows(base, 1u, 6u);
            }
        }
        if ((input & 0x800000u) != 0u)
            break;
    }
    result = sub_8004445C(1u, r_u32(base + 0x1338Cu), (input & 0x900000u) != 0u ? 8u : 0u);
    result = sub_8001A4AC(handle, result);
    return sub_8001AF48(object, result);
}

void load_draw_text(uint32 font, const uint8 *text, uint32 x, uint32 y);

/* Typed host-text closure of the original width calculation */
static uint32 v8_host_text_width(uint32 object, const uint8 *text)
{
    uint32 character = *text++, total = 0u, glyph = 0u, font, first;
    while (character != 0u)
    {
        if (character < 32u)
            text += r_u8(0x800568DCu + character);
        else
        {
            font = r_u32(object);
            first = r_u8(font + 5u);
            glyph = font + (character - first) * 5u + 8u;
            total += r_u8(glyph + 3u);
        }
        character = *text++;
    }
    if (glyph != 0u)
    {
        total -= r_u8(glyph + 3u);
        total += (uint32)r_s8(glyph + 4u);
        total += r_u8(glyph + 2u);
    }
    return total;
}

/* Flags10 assign both coordinates before rendering a local formatted string */
static void v8_host_center_text(uint32 font, const char *text, const PSX_RECT *rectangle)
{
    uint32 width, x, y, first, second, image, height, delta, adjusted;
    width = v8_host_text_width(font, (const uint8 *)text);
    second = (uint32)(sint32)rectangle->w;
    first = (uint32)(sint32)rectangle->x;
    x = first + ((second - width) >> 1u);
    image = r_u32(font);
    second = (uint32)(sint32)rectangle->h;
    height = r_u8(image + 6u);
    first = (uint32)(sint32)rectangle->y;
    delta = second - height;
    adjusted = delta + (delta >> 31u);
    y = first + ((adjusted >> 1u) | (adjusted & 0x80000000u));
    load_draw_text(font, (const uint8 *)text, x, y);
}

uint32 sub_800120D4(void);
uint32 sub_800441C8(uint32 voice, uint32 incoming_v0);

uint32 sub_801097E0(uint32 base, uint32 active)
{
    uint32 handle, object, resources, font, child, selected = 0u, initialized = 0u;
    uint32 saved_music, saved_effects, saved_mono, asset, mono, music, effects;
    uint32 x, y, z, positions[9], first, input, value, result, carrier, angle;
    sint32 kind, coefficient, volume, product_y, product_z, step, change;
    char text[32];
    FUNCTION_MARKER(0x000097E0u, "SHELL.DLL");
    handle = v8_native_1A2CC((const PSX_RECT *)psx_addr(base + 0xC9Cu, 8u), 184u, 128u, 0u);
    object = sub_8001AC44(r_u32(base + 0x13394u), 60u, 128u, 0u);
    resources = r_u32(base + 0x13388u);
    saved_music = r_u16(0x80065C04u);
    saved_mono = r_u8(0x800658ACu);
    asset = r_u32(resources + 4u);
    saved_effects = r_u16(0x80065BE8u);
    font = sub_80019034(resources + asset, 1u);
    w_u8(font + 4u, 50u);
    w_u8(font + 5u, 115u);
    w_u8(font + 6u, 100u);
    v8_native_19A58(font, base + 0xCA4u, (const PSX_RECT *)psx_addr(base + 0x994u, 8u), 2u, 0u, 0u);
    (void)sub_800190A8(font);
    resources = r_u32(base + 0x13388u);
    font = sub_80019034(resources + r_u32(resources + 8u), 1u);
    child = r_u32(object + 56u);
    while (child != 0u)
    {
        kind = r_s16(child + 6u);
        XASSERT(kind >= 0);
        if (kind < 3)
        {
            x = r_u32(child + 72u);
            y = r_u32(child + 76u);
            z = r_u32(child + 80u);
            positions[(uint32)kind * 3u] = x;
            positions[(uint32)kind * 3u + 1u] = y;
            positions[(uint32)kind * 3u + 2u] = z;
            initialized |= 1u << (uint32)kind;
        }
        child = r_u32(child + 52u);
    }
    (void)initialized;
    x = r_u32(base + 0xCB4u);
    y = r_u32(base + 0xCB8u);
    z = r_u32(base + 0xCBCu);
    w_u32(object + 72u, x);
    w_u32(object + 76u, y);
    w_u32(object + 80u, z);
    (void)sub_8001DC1C(object);
    w_u16(object + 64u, 170u);
    for (;;)
    {
        sub_80019E20();
        w_u8(font + 4u, 128u);
        w_u8(font + 5u, 128u);
        w_u8(font + 6u, 128u);
        (void)VSync(0);
        sub_8001A0AC(base + 0x121B4u, 0u);
        if (active != 0u)
        {
            if (selected < 2u)
            {
                volume = r_s16(selected == 0u ? 0x80065C04u : 0x80065BE8u);
                (void)snprintf(text, sizeof(text), "%i", (int)((100 * volume + 8192) / 16384));
            }
            else
            {
                mono = r_u8(0x800658ACu);
                (void)snprintf(text, sizeof(text), "%s", (const char *)psx_addr(base + (mono != 0u ? 0xCC8u : 0xCD0u), mono != 0u ? 5u : 7u));
            }
            value = r_u32(base + 0x121A8u + selected * 4u);
            v8_native_19A58(font, value, (const PSX_RECT *)psx_addr(base + 0x121BCu, 8u), 10u, 0u, 0u);
            v8_host_center_text(font, text, (const PSX_RECT *)psx_addr(base + 0x121C4u, 8u));
            w_u8(font + 4u, 0u);
            w_u8(font + 5u, 128u);
            w_u8(font + 6u, 0u);
            v8_native_19A58(font, base + 0x7A8u, (const PSX_RECT *)psx_addr(base + 0x121BCu, 8u), 8u, 0u, 0u);
            v8_native_19A58(font, base + 0x7ACu, (const PSX_RECT *)psx_addr(base + 0x121BCu, 8u), 9u, 0u, 0u);
            v8_native_19A58(font, base + 0x6ECu, (const PSX_RECT *)psx_addr(base + 0x121C4u, 8u), 2u, 0u, 0u);
            v8_native_19A58(font, base + 0x6F0u, (const PSX_RECT *)psx_addr(base + 0x121C4u, 8u), 6u, 0u, 0u);
        }
        for (;;)
        {
            (void)sub_80011A10();
            child = r_u32(object + 56u);
            while (child != 0u)
            {
                w_u16(r_u32(child + 48u) + 40u, 0xFFFCu);
                kind = r_s16(child + 6u);
                if (kind == 0 || kind == 1)
                {
                    XASSERT((initialized & (1u << (uint32)kind)) != 0u);
                    coefficient = r_s16(child + 26u);
                    volume = r_s16(kind == 0 ? 0x80065C04u : 0x80065BE8u);
                    product_y = coefficient * volume;
                    product_z = r_s16(child + 32u) * volume;
                    y = positions[(uint32)kind * 3u + 1u];
                    w_u32(child + 76u, y + (uint32)(product_y / 4096));
                    z = positions[(uint32)kind * 3u + 2u];
                    w_u32(child + 80u, z + (uint32)(product_z / 4096));
                }
                else if (kind == 2)
                    w_u16(child + 64u, r_u8(0x800658ACu) != 0u ? (uint16)-682 : 682u);
                (void)sub_8001D708(child);
                child = r_u32(child + 52u);
            }
            angle = r_u16(object + 66u);
            volume = r_s16(object + 66u);
            if (active != 0u)
            {
                step = (sint16)((0u - angle) << 4u);
                value = (uint32)volume + (uint32)(step / 256);
            }
            else
                value = (uint32)volume + 17u;
            w_u16(object + 66u, (uint16)value);
            (void)sub_8001D708(object);
            v8_native_1A4F8(handle, 0u);
            (void)render_object(object);
            DrawOTag((uint32 *)psx_addr(r_u32(0x80065910u) + 0x3FFCu, 4u));
            (void)VSync(0);
            (void)DrawSync(0);
            (void)sub_8001A584(handle);
            (void)sub_800120D4();
            first = r_u32(0x80065930u);
            input = first | r_u32(0x80065934u);
            if ((input & 0x50000000u) != 0u || (active != 0u && selected < 2u && (input & 0x5000u) != 0u) || (input & 0xA8D00000u) != 0u)
                break;
        }
        if (active != 0u)
        {
            if (selected < 2u)
            {
                volume = r_s16(selected == 0u ? 0x80065C04u : 0x80065BE8u);
                change = (sint32)((input >> 12u) & 1u);
                if ((input & 0x4000u) != 0u)
                    --change;
                volume += change * 256;
                if (volume < 0)
                    volume = 0;
                if (volume > 16383)
                    volume = 16383;
                w_u16(selected == 0u ? 0x80065C04u : 0x80065BE8u, (uint16)volume);
                if (selected == 1u)
                {
                    value = (uint32)r_s16(0x80065BE8u);
                    (void)sub_80044574(2u, (value << 16u) + value, value);
                }
            }
            else if ((input & 0x50000000u) != 0u)
                w_u8(0x800658ACu, (input & 0x10000000u) != 0u);
            music = r_u16(0x80065C04u);
            mono = r_u8(0x800658ACu);
            effects = r_u16(0x80065BE8u);
            (void)sub_80044080(mono == 0u, music, effects);
            if ((sint32)input < 0)
                --selected;
            selected += (input & 0x20000000u) != 0u ? 4u : 3u;
            selected %= 3u;
            if ((input & 0x8500000u) != 0u)
            {
                active = 0u;
                sub_80107470(base, 4u, base + 0x700u);
                v8_profile_options_rows(base, 0u, 5u);
            }
            if ((input & 0xA8D00000u) != 0u || (selected >= 2u && (input & 0x50000000u) != 0u))
            {
                value = (input & 0x900000u) != 0u ? 13u : ((input & 0x8400000u) != 0u ? 8u : 0u);
                result = sub_8004445C(1u, r_u32(base + 0x1338Cu), value);
                (void)sub_800441C8(2u, result);
            }
        }
        else
        {
            (void)sub_8004445C(1u, r_u32(base + 0x1338Cu), (input & 0x8500000u) != 0u ? 8u : 0u);
            if ((input & 0x50100000u) != 0u)
                break;
            if ((input & 0x8400000u) != 0u)
            {
                active = 1u;
                v8_profile_options_rows(base, 1u, 5u);
            }
        }
        carrier = 0x80060000u;
        if ((input & 0x900000u) != 0u)
        {
            w_u8(0x800658ACu, (uint8)saved_mono);
            w_u16(0x80065C04u, (uint16)saved_music);
            w_u16(0x80065BE8u, (uint16)saved_effects);
            carrier = sub_80044080(saved_mono == 0u, saved_music, saved_effects);
        }
        if (active != 0u && selected == 1u && (input & 0xA8400000u) != 0u)
            (void)sub_8004445C(2u, r_u32(base + 0x1338Cu), 15u);
        else if (active == 0u || selected != 1u)
            (void)sub_800441C8(2u, active == 0u ? carrier : 0x800000u);
        if ((input & 0x800000u) != 0u)
            break;
    }
    result = sub_800190A8(font);
    result = sub_8001A4AC(handle, result);
    return sub_8001AF48(object, result);
}

uint32 sub_80108830(uint32 table, sint32 minimum, sint32 center, sint32 maximum)
{
    uint32 sample, numerator, output;
    sint32 lower_span = (sint32)((uint32)center - (uint32)minimum);
    sint32 upper_span = (sint32)((uint32)maximum - (uint32)center), quotient;
    FUNCTION_MARKER(0x00008830u, "SHELL.DLL");
    for (sample = 0u; sample < 256u; ++sample)
    {
        if ((sint32)sample < center)
        {
            numerator = (sample - (uint32)minimum) << 7u;
            quotient = spline_divide((sint32)numerator, lower_span);
            output = quotient > 0 ? (uint32)quotient : 0u;
        }
        else
        {
            numerator = sample - (uint32)center;
            numerator = (numerator << 7u) - numerator;
            quotient = spline_divide((sint32)numerator, upper_span);
            output = quotient < 127 ? (uint32)quotient - 128u : 0xFFFFFFFFu;
        }
        w_u8(table + sample, (uint8)output);
    }
    return (sint32)sample < center;
}

uint32 sub_80011F8C(uint32 player);
uint32 sub_8001B038(uint32 object, uint32 kind);
uint32 sub_8001B2FC(uint32 parent, uint32 descriptor, uint32 child);
uint32 sub_8001D564(uint32 object);
void v8_native_19F44(uint32 x0, uint32 y0, uint32 x1, uint32 y1, uint32 color);

uint32 sub_801088B4(uint32 base, uint32 active, uint32 player)
{
    uint32 handle, indicator, resources, font, title_font, controller = 0u, marker = 0u;
    uint32 type = 0xFFFFFFFFu, detected, dual = 0u, state, raw, owner, type_entry;
    uint32 selected = 0u, mask, map_low = 0u, map_high = 0u, axis_map = 0u;
    uint32 value, first, input, options, text, x, y, z, flags, child, shift, tick;
    uint32 calibrating = 0u, minimum = 0u, maximum = 0u, axis_address, sample;
    uint32 target, angle, result, up, down, directions, commit, exit_v0;
    sint32 binding, kind, axis, step;
    uint64 packed, bits;
    PSX_RECT heading = {224, 48, 416, 56}, range;
    FUNCTION_MARKER(0x000088B4u, "SHELL.DLL");
    handle = v8_native_1A2CC((const PSX_RECT *)psx_addr(base + 0xC38u, 8u), 184u, 128u, 0u);
    indicator = sub_8001AC44(r_u32(base + 0x13394u), 86u, 128u, 8u);
    resources = r_u32(base + 0x13388u);
    font = sub_80019034(resources + r_u32(resources + 8u), 1u);
    state = 0x80065940u + player * 8u;
    flags = r_u32(indicator);
    raw = 0x80066458u + player * 34u;
    owner = 0x80065930u + player * 4u;
    value = r_u32(indicator + 48u);
    w_u32(indicator, flags | 0x410u);
    w_u16(value + 40u, 0xFFF8u);
    for (;;)
    {
        detected = sub_80011F8C(player);
        if (detected != type || (r_u8(state + 2u) == 2u) != dual)
        {
            resources = r_u32(base + 0x13388u);
            title_font = sub_80019034(resources + r_u32(resources + 4u), 1u);
            w_u8(title_font + 4u, 50u);
            w_u8(title_font + 5u, 115u);
            w_u8(title_font + 6u, 100u);
            w_u8(font + 4u, 50u);
            w_u8(font + 5u, 115u);
            w_u8(font + 6u, 100u);
            sub_80019E20();
            v8_native_1A0AC(&heading, 0u);
            type = sub_80011F8C(player);
            type_entry = base + 0x120A4u + type * 20u;
            value = r_u32(type_entry);
            v8_native_19A58(title_font, value, &heading, 2u, 0u, 0u);
            (void)sub_800190A8(title_font);
            dual = r_u8(state + 2u) == 2u;
            if (dual != 0u)
                v8_native_19A58(font, base + 0xC40u, &heading, 6u, 0u, 0u);
            if (controller != 0u)
                (void)sub_8001AF48(controller, 0x80110000u);
            value = r_u32(base + 0x13394u);
            controller = sub_8001AC44(value, r_u8(type_entry + 12u), 128u, 0u);
            x = r_u32(base + 0x810u);
            y = r_u32(base + 0x814u);
            z = r_u32(base + 0x818u);
            w_u32(controller + 72u, x);
            w_u32(controller + 76u, y);
            w_u32(controller + 80u, z);
            w_u16(controller + 64u, 341u);
            (void)sub_8001DC1C(controller);
            mask = r_u32(type_entry + 16u);
            value = mask & 0xFFFFF7FFu;
            w_u32(type_entry + 16u, value);
            if (dual != 0u)
                w_u32(type_entry + 16u, value | 0x800u);
            mask = r_u32(type_entry + 16u);
            selected = 0u;
            if (mask != 0u)
                while ((mask & (1u << selected)) == 0u)
                    ++selected;
            calibrating = 0u;
            value = 0x80056774u + player * 48u + type * 8u;
            map_low = r_u32(value);
            map_high = r_u32(value + 4u);
            axis_map = r_u16(0x800567D4u + player * 12u + type * 2u);
        }
        type_entry = base + 0x120A4u + type * 20u;
        if (selected < 16u)
        {
            packed = ((uint64)map_high << 32u) | map_low;
            binding = (sint32)((packed >> (selected * 4u)) & 15u);
        }
        else
            binding = (sint32)((axis_map >> (((selected - 16u) * 4u) & 31u)) & 15u);
        sub_8001A0AC(base + 0x12124u, 0u);
        if (active != 0u)
        {
            w_u8(font + 4u, 128u);
            w_u8(font + 5u, 128u);
            w_u8(font + 6u, 128u);
            if (selected == 11u)
            {
                options = base + 0x1211Cu;
                value = (uint32)binding & 1u;
            }
            else
            {
                options = r_u32(type_entry + (selected >= 16u ? 8u : 4u));
                value = (uint32)binding;
            }
            text = r_u32(options + value * 4u);
            v8_native_19A58(font, text, (const PSX_RECT *)psx_addr(base + 0x12134u, 8u), 10u, 0u, 0u);
            if (selected - 4u < 4u)
            {
                value = r_u32(font + 4u);
                flags = r_u32(base + 0x12198u + (selected - 4u) * 4u);
                w_u32(font + 4u, (value & 0xFF000000u) | flags);
            }
            if (selected >= 16u || (r_u32(type_entry + 16u) & (1u << selected)) != 0u)
                text = r_u32(base + 0x1213Cu + (selected + (selected >= 16u && type == 3u ? 4u : 0u)) * 4u);
            else
                text = base + 0x11FBCu;
            v8_native_19A58(font, text, (const PSX_RECT *)psx_addr(base + 0x1212Cu, 8u), 10u, 0u, 0u);
            if (selected >= 16u && dual == 0u)
            {
                w_u8(font + 4u, 64u);
                w_u8(font + 5u, 64u);
                w_u8(font + 6u, 64u);
                text = base + (calibrating != 0u ? 0xC50u : 0xC60u);
                v8_native_19A58(font, text, (const PSX_RECT *)psx_addr(base + 0x12134u, 8u), 6u, 0u, 0u);
            }
            w_u8(font + 5u, 128u);
            w_u8(font + 4u, 0u);
            w_u8(font + 6u, 0u);
            if (type != 3u || selected < 16u)
            {
                v8_native_19A58(font, base + 0x7A8u, (const PSX_RECT *)psx_addr(base + 0x12134u, 8u), 8u, 0u, 0u);
                v8_native_19A58(font, base + 0x7ACu, (const PSX_RECT *)psx_addr(base + 0x12134u, 8u), 9u, 0u, 0u);
            }
            v8_native_19A58(font, base + 0x6ECu, (const PSX_RECT *)psx_addr(base + 0x1212Cu, 8u), 2u, 0u, 0u);
            v8_native_19A58(font, base + 0x6F0u, (const PSX_RECT *)psx_addr(base + 0x1212Cu, 8u), 6u, 0u, 0u);
            marker = sub_8001B038(controller, (selected + 0x8000u) & 0xFFFFu);
            (void)sub_8001B2FC(controller, marker, indicator);
            w_u16(indicator + 64u, 0u);
            w_u16(indicator + 66u, 0u);
            w_u16(indicator + 68u, 0u);
        }
        axis_address = raw + selected - 12u;
        for (;;)
        {
            child = r_u32(controller + 56u);
            while (child != 0u)
            {
                if (type == 3u)
                {
                    kind = r_s16(child + 6u);
                    if (kind == 0)
                        w_u16(child + 68u, (uint16)((r_u8(raw + 4u) - 128u) << 4u));
                    else
                    {
                        axis = -(sint32)r_u8(raw + 4u + (uint32)kind);
                        w_u16(child + 64u, (uint16)(682 * axis / 256));
                    }
                }
                else if (type >= 4u)
                {
                    kind = r_s16(child + 6u);
                    if (kind < 2)
                    {
                        axis = (sint32)r_u8(raw + 4u + (uint32)kind * 2u) - 128;
                        kind = r_s16(child + 6u);
                        w_u16(child + 68u, (uint16)(682 * axis / 256));
                        axis = (sint32)r_u8(raw + 5u + (uint32)kind * 2u) - 128;
                        w_u16(child + 64u, (uint16)(682 * axis / 256));
                    }
                }
                (void)sub_8001D708(child);
                child = r_u32(child + 52u);
            }
            (void)sub_80011A10();
            v8_native_1A4F8(handle, 0u);
            if (active != 0u && marker != 0u)
            {
                target = r_u16(marker + 18u);
                angle = r_u16(controller + 66u);
                step = (sint16)((target - angle) << 4u);
                value = angle + (uint32)(step / 256);
            }
            else
                value = r_u16(controller + 66u) + 17u;
            w_u16(controller + 66u, (uint16)value);
            (void)sub_8001D708(controller);
            tick = r_u16(0x800659D0u);
            w_u16(0x800659D0u, (uint16)(tick + 1u));
            (void)sub_8001FCB4(indicator, (uint32)(sint32)(sint16)tick);
            if (active != 0u && calibrating != 0u && selected >= 16u)
            {
                range.x = (sint16)(minimum + 64u);
                range.y = 222;
                range.w = (sint16)(maximum - minimum);
                range.h = 16;
                sample = r_u8(axis_address);
                sub_8001A0AC(base + 0xC6Cu, 0xFFFFFFu);
                sub_8001A0AC(base + 0xC74u, 0u);
                v8_native_1A0AC(&range, 0x8000u);
                v8_native_19F44(sample + 64u, 222u, sample + 64u, 238u, 0xFF00u);
            }
            (void)render_object(controller);
            DrawOTag((uint32 *)psx_addr(r_u32(0x80065910u) + 0x3FFCu, 4u));
            (void)VSync(0);
            (void)DrawSync(0);
            (void)sub_8001A584(handle);
            (void)sub_800120D4();
            if (active != 0u && selected >= 16u && dual == 0u)
            {
                if (calibrating == 0u)
                {
                    value = r_u32(owner);
                    if ((value & 0x200000u) != 0u)
                    {
                        sample = r_u8(raw + selected - 12u);
                        calibrating = 1u;
                        minimum = sample;
                        maximum = sample;
                        break;
                    }
                }
                else
                {
                    sample = r_u8(axis_address);
                    value = r_u32(owner);
                    w_u32(owner, 0u);
                    if (sample < minimum)
                        minimum = sample;
                    if (maximum < sample)
                        maximum = sample;
                    if ((value & 0x08000000u) != 0u)
                    {
                        target = type == 3u && selected >= 17u ? (minimum + maximum) / 2u : sample;
                        (void)sub_80108830(0x80064C58u + (player << 10u) + (selected << 8u), (sint32)minimum, (sint32)target, (sint32)maximum);
                        calibrating = 0u;
                        break;
                    }
                }
            }
            if (sub_80011F8C(player) != type || (r_u8(state + 2u) == 2u) != dual)
                break;
            first = r_u32(0x80065930u);
            input = first | r_u32(0x80065934u);
            if ((input & 0x50900000u) != 0u)
                break;
            if ((r_u32(owner) & 0xA8400000u) != 0u)
                break;
        }
        if (r_u32(indicator + 60u) != 0u)
            (void)sub_8001D564(indicator);
        first = r_u32(0x80065930u);
        input = first | r_u32(0x80065934u);
        value = (input & 0x900000u) != 0u ? 13u : ((input & 0x8500000u) != 0u ? 8u : 0u);
        (void)sub_8004445C(1u, r_u32(base + 0x1338Cu), value);
        sub_80019E20();
        if (active != 0u)
        {
            if (type != 3u || selected < 16u)
            {
                if ((sint32)r_u32(owner) < 0)
                {
                    binding = (sint32)((uint32)binding - 1u);
                    if (binding < 0)
                    {
                        do
                        {
                            options = r_u32(type_entry + (selected >= 16u ? 8u : 4u));
                            binding = (sint32)((uint32)binding + 1u);
                        } while (r_u32(options + (uint32)binding * 4u + 4u) != 0u);
                    }
                }
                if ((r_u32(owner) & 0x20000000u) != 0u)
                {
                    options = r_u32(type_entry + (selected >= 16u ? 8u : 4u));
                    binding = (sint32)((uint32)binding + 1u);
                    if (r_u32(options + (uint32)binding * 4u) == 0u)
                        binding = 0;
                }
                if (selected < 16u)
                {
                    shift = selected * 4u;
                    packed = ((uint64)map_high << 32u) | map_low;
                    bits = (uint64)(sint64)binding << shift;
                    packed = (packed & ~((uint64)15u << shift)) | bits;
                    map_low = (uint32)packed;
                    map_high = (uint32)(packed >> 32u);
                }
                else
                {
                    shift = ((selected - 16u) * 4u) & 31u;
                    axis_map = (uint16)((axis_map & ~(15u << shift)) | ((uint32)binding << shift));
                }
            }
            value = r_u32(owner);
            up = value & 0x10000000u;
            down = value & 0x40000000u;
            directions = value & 0x50000000u;
            do
            {
                if (up != 0u)
                    --selected;
                if (down != 0u)
                    ++selected;
                mask = r_u32(type_entry + 16u);
                selected &= 31u;
            } while (mask != 0u && (mask & (1u << selected)) == 0u && directions != 0u);
            commit = 0u;
            if ((r_u32(owner) & 0x8400000u) != 0u)
            {
                value = 0x80056774u + player * 48u + type * 8u;
                w_u32(value, map_low);
                w_u32(value + 4u, map_high);
                w_u16(0x800567D4u + player * 12u + type * 2u, (uint16)axis_map);
                commit = (r_u32(owner) & 0x8400000u) != 0u;
            }
            if (commit == 0u)
            {
                first = r_u32(0x80065930u);
                input = first | r_u32(0x80065934u);
                commit = (input & 0x100000u) != 0u;
            }
            if (commit != 0u)
            {
                type = 0xFFFFFFFFu;
                active = 0u;
                sub_80107470(base, 4u, base + 0x700u);
                v8_profile_options_rows(base, 0u, player + 3u);
            }
        }
        else
        {
            first = r_u32(0x80065930u);
            input = first | r_u32(0x80065934u);
            if ((input & 0x50100000u) != 0u)
            {
                exit_v0 = 0x08400000u;
                break;
            }
            if ((input & 0x8400000u) != 0u)
            {
                active = 1u;
                v8_profile_options_rows(base, 1u, player + 3u);
            }
        }
        first = r_u32(0x80065930u);
        input = first | r_u32(0x80065934u);
        if ((input & 0x800000u) != 0u)
        {
            exit_v0 = 0x00800000u;
            break;
        }
    }
    result = sub_8001A4AC(handle, exit_v0);
    result = sub_8001AF48(controller, result);
    (void)sub_8001AF48(indicator, result);
    return sub_800190A8(font);
}

uint32 sub_80018C14(uint8 *packet, uint32 flags)
{
    uint32 native_word_1;
    uint32 native_word_2;

    uint32 value;
    FUNCTION_MARKER(0x80018C14u, "SLUS_005.10");
    value = (memcpy(&native_word_1, packet + 4u, sizeof(native_word_1)), native_word_1);
    packet[15] = (uint8)((flags & 3u) ^ 0x65u);
    (native_word_2 = (uint32)((value & 0xFFFFFF9Fu) | (flags & 0x60u)), (void)memcpy(packet + 4u, &native_word_2, sizeof(native_word_2)));
    return 0xFFFFFF9Fu;
}

void sub_80107584(uint32 x0, uint32 y0, uint32 x1, uint32 y1)
{
    PSX_RECT rectangle;
    uint32 value;
    FUNCTION_MARKER(0x00007584u, "SHELL.DLL");
    if ((sint32)x0 < (sint32)x1)
    {
        value = x1 - x0 + 1u;
        rectangle.x = (sint16)x0;
    }
    else
    {
        value = x0 - x1 + 1u;
        rectangle.x = (sint16)x1;
    }
    rectangle.w = (sint16)value;
    rectangle.y = (sint16)y0;
    if ((sint32)y1 < (sint32)y0)
        rectangle.y = (sint16)(y0 - 1u);
    rectangle.h = 2;
    v8_native_1A0AC(&rectangle, 0xC0F9u);
    if ((sint32)y0 < (sint32)y1)
    {
        value = y1 - y0 + 1u;
        rectangle.y = (sint16)y0;
    }
    else
    {
        value = y0 - y1 + 1u;
        rectangle.y = (sint16)y1;
    }
    rectangle.h = (sint16)value;
    rectangle.x = (sint16)x1;
    if ((sint32)x0 < (sint32)x1)
        rectangle.x = (sint16)(x1 - 1u);
    rectangle.w = 2;
    v8_native_1A0AC(&rectangle, 0xC0F9u);
}

void sub_80107668(uint32 rectangle)
{
    uint32 x, y, width, height;
    FUNCTION_MARKER(0x00007668u, "SHELL.DLL");
    x = (uint32)r_s16(rectangle);
    y = (uint32)r_s16(rectangle + 2u);
    width = (uint32)r_s16(rectangle + 4u);
    height = (uint32)r_s16(rectangle + 6u);
    sub_80107584(x, y, x + width, y + height);
    x = (uint32)r_s16(rectangle);
    width = (uint32)r_s16(rectangle + 4u);
    y = (uint32)r_s16(rectangle + 2u);
    height = (uint32)r_s16(rectangle + 6u);
    sub_80107584(x + width, y + height, x, y);
}

/* Preserve caller-visible GTE state around the shared SDK service */
uint32 v8_shell_lzc(uint32 flags)
{
    xport_gte_write_data(30u, flags);
    (void)xport_gte_read_data(31u);
    return (uint32)Lzc((sint32)flags);
}

uint32 v8_native_1884C(uint8 *texture);
uint32 sub_8001859C(uint32 clut);
uint32 v8_native_1A24C(const PSX_RECT *rectangle);
uint32 v8_native_shell_D354(uint32 base, const char *path, uint32 mode, uint32 mask);

static void v8_status_movie(uint32 base, uint32 path, uint32 mask)
{
    uint32 length = 0u;
    while (r_u8(path + length) != 0u)
        ++length;
    (void)v8_native_shell_D354(base, (const char *)psx_addr(path, length + 1u), 1u, mask);
}

uint32 sub_801076C0(uint32 base, uint32 mode, uint32 repeat_seed)
{
    uint16 native_word_1;
    uint16 native_word_2;
    uint16 native_word_3;
    uint16 native_word_4;
    uint16 native_word_5;
    uint16 native_word_6;
    uint16 native_word_7;
    uint16 native_word_8;
    uint16 native_word_9;
    uint16 native_word_10;
    uint16 native_word_11;
    uint16 native_word_12;
    uint16 native_word_13;
    uint16 native_word_14;

    uint32 icons[15][7], textures[15][3], frames[4][7], frame_textures[4][3];
    uint32 resources, font, caption_font, table, image, index, value, first, input;
    uint32 x, y, position, locks, progress, badge, palette, saved = 0u, attempts = 0u;
    uint32 repeat = repeat_seed, cursor = 0u, mask, movie;
    sint32 selected = 0, next, code;
    uint8 password[14] = {0u};
    char letter[2];
    PSX_RECT rectangle;
    FUNCTION_MARKER(0x000076C0u, "SHELL.DLL");
    resources = r_u32(base + 0x13388u);
    font = sub_80019034(resources + r_u32(resources + 4u), 1u);
    w_u8(font + 4u, 50u);
    w_u8(font + 5u, 115u);
    w_u8(font + 6u, 100u);
    v8_native_19A58(font, base + 0x988u, (const PSX_RECT *)psx_addr(base + 0x994u, 8u), 2u, 0u, 0u);
    (void)sub_800190A8(font);
    for (index = 0u; index < 15u; ++index)
    {
        table = r_u32(base + 0x13398u);
        x = (uint32)r_s16(base + 0x11F04u + index * 4u);
        y = (uint32)r_s16(base + 0x11F06u + index * 4u);
        image = table + r_u32(table + index * 4u + 4u);
        (void)build_textured_sprite((uint8 *)icons[index], image, (uint8 *)textures[index], x + 4u, y + 4u);
        if (index >= 2u)
        {
            (void)sub_8001859C((memcpy(&native_word_1, (uint8 *)textures[index] + 10u, sizeof(native_word_1)), native_word_1));
            (native_word_2 = (uint16)(0u), (void)memcpy((uint8 *)textures[index] + 10u, &native_word_2, sizeof(native_word_2)));
        }
    }
    table = r_u32(base + 0x13398u);
    (void)build_textured_sprite((uint8 *)frames[0], table + r_u32(table + 64u), (uint8 *)frame_textures[0], 0u, 0u);
    (void)sub_80018C14((uint8 *)frames[0], 34u);
    table = r_u32(base + 0x13398u);
    (void)build_textured_sprite((uint8 *)frames[1], table + r_u32(table + 68u), (uint8 *)frame_textures[1], 0u, 0u);
    (void)sub_80018C14((uint8 *)frames[1], 34u);
    table = r_u32(base + 0x13398u);
    (void)build_textured_sprite((uint8 *)frames[3], table + r_u32(table + 72u), (uint8 *)frame_textures[3], 0u, 0u);
    table = r_u32(base + 0x13398u);
    (void)build_textured_sprite((uint8 *)frames[2], table + r_u32(table + 76u), (uint8 *)frame_textures[2], 0u, 0u);
    sub_80107584(312u, 104u, 345u, 116u);
    sub_80107584(312u, 189u, 345u, 177u);
    sub_80107584(551u, 104u, 518u, 116u);
    sub_80107584(551u, 189u, 518u, 177u);
    sub_80107584(312u, 244u, 345u, 256u);
    sub_80107584(312u, 329u, 345u, 317u);
    sub_80107584(551u, 244u, 518u, 256u);
    sub_80107584(551u, 329u, 518u, 317u);
    sub_80107668(base + 0x99Cu);
    sub_80107668(base + 0x9A4u);
    sub_8001A0AC(base + 0x9ACu, 0xC0F9u);
    sub_8001A0AC(base + 0x9B4u, 0xC0F9u);
    sub_8001A0AC(base + 0x9BCu, 0xC0F9u);
    sub_8001A0AC(base + 0x9C4u, 0xC0F9u);
    if ((r_u32(base + 0x133B4u) & 0x1000u) == 0u)
    {
        sub_8001A0AC(base + 0x9CCu, 0xC0F9u);
        sub_8001A0AC(base + 0x9D4u, 0xC0F9u);
    }
    for (index = 0u; index < 13u; ++index)
    {
        progress = sub_80101294(index);
        badge = progress == 3u ? 3u : 2u;
        x = r_u16(base + 0x11F04u + index * 4u);
        locks = r_u32(base + 0x133B4u);
        (native_word_3 = (uint16)x, (void)memcpy((uint8 *)frames[badge] + 16u, &native_word_3, sizeof(native_word_3)));
        y = r_u16(base + 0x11F06u + index * 4u);
        (native_word_4 = (uint16)y, (void)memcpy((uint8 *)frames[badge] + 18u, &native_word_4, sizeof(native_word_4)));
        if ((locks & (1u << index)) == 0u)
        {
            palette = index == 12u || (sint32)progress >= 2 ? 1u : 0u;
            value = (memcpy(&native_word_5, (uint8 *)textures[palette] + 10u, sizeof(native_word_5)), native_word_5);
            (native_word_6 = (uint16)value, (void)memcpy((uint8 *)icons[index] + 22u, &native_word_6, sizeof(native_word_6)));
            DrawPrim(icons[index]);
        }
        if (index != 12u || (r_u32(base + 0x133B4u) & 0x1000u) == 0u)
            DrawPrim(frames[badge]);
    }
    if ((r_u32(base + 0x133B4u) & 0x2000u) == 0u)
    {
        value = (memcpy(&native_word_7, (uint8 *)textures[1] + 10u, sizeof(native_word_7)), native_word_7);
        (native_word_8 = (uint16)value, (void)memcpy((uint8 *)icons[13] + 22u, &native_word_8, sizeof(native_word_8)));
        DrawPrim(icons[13]);
    }
    if ((r_u32(base + 0x133B4u) & 0x4000u) == 0u)
    {
        value = (memcpy(&native_word_9, (uint8 *)textures[1] + 10u, sizeof(native_word_9)), native_word_9);
        (native_word_10 = (uint16)value, (void)memcpy((uint8 *)icons[13] + 22u, &native_word_10, sizeof(native_word_10)));
        DrawPrim(icons[14]);
    }
    for (;;)
    {
        resources = r_u32(base + 0x13388u);
        font = sub_80019034(resources + r_u32(resources + 8u), 1u);
        resources = r_u32(base + 0x13388u);
        caption_font = sub_80019034(resources + r_u32(resources + 12u), 1u);
        if (mode == 2u)
        {
            rectangle.y = 360;
            rectangle.w = 20;
            rectangle.h = 64;
            for (index = 0u; index < 14u; ++index)
            {
                value = password[index];
                letter[0] = value < 26u ? (char)(value + 65u) : '_';
                letter[1] = 0;
                rectangle.x = (sint16)(236u + index * 28u);
                value = r_u32(font + 4u) & 0xFF000000u;
                w_u32(font + 4u, value | (index == cursor ? 0x808080u : 0x404040u));
                v8_host_center_text(font, letter, &rectangle);
            }
            rectangle.x = (sint16)(236u + cursor * 28u);
            w_u8(font + 4u, 0u);
            w_u8(font + 5u, 128u);
            w_u8(font + 6u, 0u);
            v8_native_19A58(font, base + 0x6ECu, &rectangle, 2u, 0u, 0u);
            v8_native_19A58(font, base + 0x6F0u, &rectangle, 6u, 0u, 0u);
        }
        else if (mode == 1u)
        {
            badge = selected < 13 ? 1u : 0u;
            position = base + 0x11F04u + (uint32)selected * 4u;
            x = r_u16(position) - 12u;
            rectangle.x = (sint16)x;
            (native_word_11 = (uint16)x, (void)memcpy((uint8 *)frames[badge] + 16u, &native_word_11, sizeof(native_word_11)));
            y = r_u16(position + 2u) - 12u;
            rectangle.y = (sint16)y;
            value = (memcpy(&native_word_12, (uint8 *)frames[badge] + 24u, sizeof(native_word_12)), native_word_12);
            (native_word_13 = (uint16)y, (void)memcpy((uint8 *)frames[badge] + 18u, &native_word_13, sizeof(native_word_13)));
            rectangle.w = (sint16)value;
            rectangle.h = (sint16)(memcpy(&native_word_14, (uint8 *)frames[badge] + 26u, sizeof(native_word_14)), native_word_14);
            saved = v8_native_1A24C(&rectangle);
            DrawPrim(frames[badge]);
            w_u8(font + 4u, 128u);
            w_u8(font + 5u, 128u);
            w_u8(font + 6u, 128u);
            mask = 1u << ((uint32)selected & 31u);
            if ((r_u32(base + 0x133B4u) & mask) != 0u)
                value = base + 0x11B94u;
            else if (selected < 13)
                value = r_u32(base + 0x11C68u + (uint32)selected * 20u);
            else
                value = r_u32(base + 0x11BA4u + (14u - (uint32)selected) * 20u);
            v8_native_19A58(font, value, (const PSX_RECT *)psx_addr(base + 0x11F94u, 8u), 2u, 0u, 0u);
            if ((r_u32(base + 0x133B4u) & mask) == 0u)
            {
                value = selected < 12 ? sub_80101294((uint32)selected) : 0u;
                value = r_u32(base + 0x11F7Cu + value * 4u);
                v8_native_19A58(caption_font, value, (const PSX_RECT *)psx_addr(base + 0x11F94u, 8u), 6u, 0u, 0u);
            }
        }
        for (;;)
        {
            (void)VSync(0);
            sub_800126F0();
            first = r_u32(0x80065930u);
            input = first | r_u32(0x80065934u);
            if (mode == 2u)
            {
                value = input & 0xF000u;
                if (value != 0u)
                {
                    if (repeat != 0u)
                    {
                        --repeat;
                        if (repeat == 0u)
                        {
                            input |= value << 16u;
                            repeat = 9u;
                            break;
                        }
                    }
                }
                else
                    repeat = 0u;
                if ((input & 0xF8500000u) != 0u)
                {
                    repeat = 30u;
                    break;
                }
            }
            else if (mode == 1u)
            {
                if ((input & 0x8700000u) != 0u)
                    break;
                if ((input & 0xF0000000u) != 0u)
                {
                    value = v8_shell_lzc(input >> 1u);
                    next = r_s8(base + 0x11F40u + (value - 1u) * 15u + (uint32)selected);
                    if (next >= 0)
                    {
                        if (next == 12 && (r_u32(base + 0x133B4u) & 0x1000u) != 0u)
                            selected = (sint32)(27u - (uint32)selected);
                        else
                            selected = next;
                        break;
                    }
                }
            }
            else if ((input & 0x58500000u) != 0u)
                break;
            if ((input & 0x800000u) != 0u)
                break;
        }
        (void)sub_8004445C(1u, r_u32(base + 0x1338Cu), (input & 0x8D00000u) != 0u ? 8u : 0u);
        (void)sub_800190A8(font);
        (void)sub_800190A8(caption_font);
        if (mode == 2u)
        {
            sub_8001A0AC(base + 0x11F8Cu, 0u);
            if ((input & 0x8400000u) != 0u)
            {
                code = sub_80101958(base, password);
                if (code >= 0)
                {
                    value = r_u32(0x80065908u);
                    w_u32(0x80065908u, value | (1u << ((uint32)code & 31u)));
                    if (code == 1)
                        w_u32(0x80065334u, 5760u);
                    value = sub_801012F8(base);
                    table = r_u32(base + 0x1338Cu);
                    w_u32(base + 0x133B4u, value);
                    (void)sub_8004445C(1u, table, 16u);
                    break;
                }
                if (sub_80101704(base, password) != 0u)
                {
                    value = sub_801012F8(base);
                    w_u32(base + 0x133B4u, value);
                    break;
                }
                --attempts;
                (void)sub_8004445C(1u, r_u32(base + 0x1338Cu), 11u);
                if (attempts == 0u)
                {
                    for (index = 14u; index != 0u; --index)
                        password[index - 1u] = 26u;
                    attempts = 3u;
                }
            }
            if ((sint32)input < 0)
                cursor = (cursor + 13u) % 14u;
            if ((input & 0x20000000u) != 0u)
                cursor = (cursor + 1u) % 14u;
            if ((input & 0x10000000u) != 0u)
                password[cursor] = (uint8)((password[cursor] + 26u) % 27u);
            if ((input & 0x40000000u) != 0u)
                password[cursor] = (uint8)((password[cursor] + 1u) % 27u);
            if ((input & 0x100000u) != 0u)
            {
                sub_80107470(base, 4u, base + 0x9DCu);
                mode = 1u;
            }
            continue;
        }
        if (mode == 1u)
        {
            sub_8001A0AC(base + 0x11F8Cu, 0u);
            value = sub_8001A2AC(saved, (uint32)(sint32)rectangle.x, (uint32)(sint32)rectangle.y);
            (void)sub_800183EC(saved, value);
            if ((input & 0x8400000u) != 0u)
            {
                if ((r_u32(0x80065908u) & 0x10u) != 0u)
                {
                    for (index = 0u; index < 12u; ++index)
                    {
                        value = r_u8(base + 0x11F9Cu + index);
                        movie = r_u32(base + 0x11C6Cu + value * 20u);
                        v8_status_movie(base, movie, 0x840u);
                        first = r_u32(0x80065930u);
                        if (((first | r_u32(0x80065934u)) & 0x08000000u) != 0u)
                            break;
                    }
                    return 0xFFFFFFFFu;
                }
                if (selected < 12 && (sint32)sub_80101294((uint32)selected) >= 2)
                {
                    movie = r_u32(base + 0x11C6Cu + (uint32)selected * 20u);
                    v8_status_movie(base, movie, 0x8400000u);
                    return 0xFFFFFFFFu;
                }
                (void)sub_8004445C(1u, r_u32(base + 0x1338Cu), 11u);
            }
            if ((input & 0x200000u) != 0u)
            {
                mode = 2u;
                attempts = 3u;
                for (index = 14u; index != 0u; --index)
                    password[index - 1u] = 26u;
                sub_80107470(base, 3u, base + 0x9FCu);
            }
            if ((input & 0x100000u) != 0u)
            {
                mode = 0u;
                sub_80107470(base, 4u, base + 0x700u);
                v8_profile_options_rows(base, 0u, 0u);
            }
            if ((input & 0x800000u) != 0u)
                break;
            continue;
        }
        if ((input & 0x50900000u) != 0u)
            break;
        if ((input & 0x8400000u) != 0u)
        {
            mode = 1u;
            sub_80107470(base, 4u, base + 0x9DCu);
            v8_profile_options_rows(base, 1u, 0u);
        }
    }
    for (index = 0u; index < 15u; ++index)
        (void)v8_native_1884C((uint8 *)textures[index]);
    (void)v8_native_1884C((uint8 *)frame_textures[0]);
    (void)v8_native_1884C((uint8 *)frame_textures[1]);
    (void)v8_native_1884C((uint8 *)frame_textures[3]);
    (void)v8_native_1884C((uint8 *)frame_textures[2]);
    return 0u;
}
