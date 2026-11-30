#define V8_LOAD_MODULE
#include "batch.h"
#undef V8_LOAD_MODULE
#include "game_diagnostics.h"
#include "psx.h"
sint32 sub_8003E80C(uint32 object, uint32 mode);
#include "xport.h"
#include "game_asset_stream.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

uint32 sub_80015F80(uint32 path);
uint32 v8_native_11ADC_host(const char *path);
uint32 allocate_callback_object(uint32 callback, uint32 asset, uint32 kind, uint32 flags);
uint32 sub_8001D470(uint32 bytes);
uint32 sub_800225D4(uint32 *header, uint32 *remaining);
uint32 sub_80019034(uint32 asset, uint32 size);
uint32 sub_800190A8(uint32 object);
void sub_80019960(uint32 object, uint32 text, uint32 x, uint32 y);
void sub_80045088(uint32 allocation);
uint32 v8_native_19370(uint32 object, uint8 *packet, uint32 character, uint32 x, uint32 y);
uint32 sub_8010DC18(uint32 base, uint32 asset, uint32 x, uint32 y, uint32 flags);
uint32 sub_800251FC(uint32 mode);
uint32 sub_8001178C(uint32 count, uint32 size);
uint32 sub_8002263C(uint32 bytes, uint32 prepare);
uint32 sub_80018124(uint32 width, uint32 height, uint32 wa, uint32 ha, uint32 mw, uint32 mh);
void sub_80017E0C(void);
uint32 sub_80015A00(void);
MATRIX *v8_native_16DA8(MATRIX *matrix);
void v8_native_set_light(uint32 light, uint32 vector, const uint16 *host_vector, uint32 color);
uint32 sub_80044C44(uint32 destination, uint32 source, uint32 bytes);
uint32 sub_8001BDDC(uint32 object, uint32 incoming_v0);
uint32 sub_8003E2C4(uint32 object, uint32 incoming_v0);
void sub_800204DC(uint32 object);
uint32 sub_8001DC1C(uint32 object);
uint32 sub_8001B49C(uint32 object, uint32 kind, uint32 incoming_s1);
uint32 sub_8001D708(uint32 object);
uint32 sub_8001FE50(uint32 list, uint32 object);
uint32 sub_80022C54(uint32 object);
uint32 sub_8001EC48(uint32 object);
uint32 sub_8003FC94(uint32 object);
uint32 sub_8003FC50(uint32 object);
uint32 sub_8002239C(uint32 object, uint32 collision);
uint32 sub_80022120(uint32 object);
uint32 sub_8003CD0C(uint32 object, uint32 mode);
uint32 sub_80031FA0(uint32 weapon, uint32 mode, uint32 value);
uint32 sub_8001FDE8(uint32 list);
uint32 sub_8001AC44(uint32 asset, uint32 kind, uint32 bytes, uint32 flags);
uint32 sub_8001D4F0(uint32 parent, uint32 child);
void sub_80044484(uint32 voice, uint32 table, uint32 sample, uint32 volume);
uint32 sub_800447E8(uint32 voice, uint32 table, uint32 sample, uint32 position);
uint32 sub_800441C8(uint32 voice, uint32 incoming_v0);
uint32 sub_8001BDA0(uint32 asset, uint32 index, uint32 incoming_s1);
void sub_8003E598(uint32 object, uint32 model);
uint32 v8_native_terrain_call3(uint32 callback, uint32 object, uint32 mode, uint32 value);
uint32 sub_800443C8(uint32 voice, uint32 table, uint32 sample, uint32 volume, uint32 incoming_v0);
uint32 sub_80025400(uint32 x, uint32 z);
uint32 sub_8002A3E8(uint32 object, uint32 mode, uint32 kind);
uint32 sub_8002A4E4(uint32 object, uint32 mode, uint32 kind);
sint16 *sub_80025800(sint32 x, sint32 z, sint16 *output);
uint32 sub_80017160(void);
uint32 sub_800116F4(uint32 bytes);
uint32 sub_80043CE0(uint32 track);
uint32 sub_8001859C(uint32 clut);
uint32 sub_8001A91C(uint32 object);
void inverse_transform_host_point(uint32 matrix, const sint32 *source, sint32 *destination);
void v8_native_inverse_transform(uint32 matrix, uint32 source, sint32 *destination);
uint32 sub_800446DC(uint32 position);
uint32 sub_80023D00(void);
uint32 sub_80016AAC(uint32 first, uint32 second);
void v8_native_transform_long(uint32 matrix, uint32 vector, const sint32 *host_input, uint32 *destination);
uint32 sub_8001D9C0(uint32 source, uint32 projection);
uint32 sub_8001D624(uint32 object);
uint32 sub_80020890(uint32 object, uint32 delay);
uint32 sub_80044574(uint32 channel, uint32 volume, uint32 incoming_v0);
uint32 sub_8002E2BC(uint32 object, uint32 reason, uint32 update);
void inverse_rotate_host_vector(uint32 matrix, const sint32 *source, sint32 *destination);
static uint32 ski_module;

uint32 v8_native_terrain_point_noop(uint32 target, uint32 event)
{
    if (ski_module == 0u || target != ski_module + 0x974u || event != 9u)
        return 0u;
    return r_u32(ski_module + 0x78u + event * 4u) == ski_module + 0x1020u;
}

uint32 sub_8001DB24(uint32 object, sint32 height)
{
    uint32 matrix;
    FUNCTION_MARKER(0x8001DB24u, "SLUS_005.10");
    matrix = sub_8001D624(object);
    return sub_8001D9C0(matrix, height);
}

static uint32 sub_801005E8(uint32 source, uint32 bytes)
{
    FUNCTION_MARKER(0x000005E8u, "LOAD.DLL");
    uint32 destination = sub_800116F4(bytes);
    w_u32(0x800659F0u, destination);
    (void)sub_80044C44(destination, source, bytes);
    w_u32(0x800659E8u, bytes);
    return 0x80060000u;
}

static uint32 sub_801058F4(uint32 source)
{
    FUNCTION_MARKER(0x000058F4, "LOAD.DLL");
    uint32 row, column, zone, destination, lower, upper, old;
    w_u32(0x80065B3C, 0x08000000);
    w_u32(0x80065B34, 0x08000000);
    w_u32(0x80065B40, 0);
    w_u32(0x80065B38, 0);
    for (row = 0; row < 32; ++row)
    {
        for (column = 0; column < 32; ++column)
        {
            zone = r_u16(source);
            zone = (zone >> 8) | ((zone & 255) << 8);
            destination = r_u32(0x8007A8A0 + zone * 4);
            source += 2;
            w_u32(0x800911A0 + row * 4 + column * 128, destination);
            if (zone != 0)
            {
                old = r_u32(0x80065B34);
                lower = column << 22;
                if ((sint32)old < (sint32)lower)
                    lower = old;
                old = r_u32(0x80065B38);
                upper = (column + 1) << 22;
                if ((sint32)upper < (sint32)old)
                    upper = old;
                w_u32(0x80065B34, lower);
                old = r_u32(0x80065B3C);
                lower = row << 22;
                w_u32(0x80065B38, upper);
                if ((sint32)old < (sint32)lower)
                    lower = old;
                old = r_u32(0x80065B40);
                upper = (row + 1) << 22;
                w_u32(0x80065B3C, lower);
                if ((sint32)upper < (sint32)old)
                    upper = old;
                w_u32(0x80065B40, upper);
            }
        }
    }
    return 0;
}

static uint32 sub_801057F0(uint32 source)
{
    FUNCTION_MARKER(0x000057F0, "LOAD.DLL");
    uint32 slot = 0, row, column, destination, height, packed, flags;
    while (slot < 64 && r_u32(0x8007A8A0 + slot * 4) != 0)
        ++slot;
    destination = sub_800116F4(0x3000);
    w_u32(0x8007A8A0 + slot * 4, destination);
    for (row = 0; row < 64; ++row)
    {
        for (column = 0; column < 64; ++column)
        {
            packed = r_u8(source + 2) >> 3;
            destination = r_u32(0x8007A8A0 + slot * 4);
            height = r_u16(source);
            height = ((height >> 8) | ((height & 255) << 8)) - 512;
            w_u16(destination + row * 128 + column * 2, height | (packed << 11));
            destination = r_u32(0x8007A8A0 + slot * 4);
            flags = r_u8(source + 3);
            source += 4;
            w_u8(destination + 0x2000 + row * 64 + column, flags);
        }
    }
    return 0;
}

uint32 sub_8003D918(uint32 owner, uint32 mode)
{
    uint32 object, flags;
    FUNCTION_MARKER(0x8003D918u, "SLUS_005.10");
    object = sub_8001D470(212u);
    flags = r_u32(object);
    w_u32(object + 100u, 0x8003D214u);
    w_u32(object + 128u, owner);
    w_u16(object + 138u, mode);
    w_u32(object, flags | 0x10000u);
    sub_8003D8C4(object);
    return object;
}

uint32 v8_native_load_insert_camera(uint32 camera)
{
    w_u32(camera, r_u32(camera) | 128u);
    return sub_8001FE50(0x80065A60u, camera);
}

uint32 sub_8003DA98(uint32 camera)
{
    SVECTOR angles;
    MATRIX rotation;
    uint32 owner, value, x, z, desired, terrain, yaw_offset, heading;
    FUNCTION_MARKER(0x8003DA98u, "SLUS_005.10");
    angles.vx = (sint16)r_u16(camera + 140u);
    owner = r_u32(camera + 128u);
    yaw_offset = r_u16(camera + 142u);
    heading = r_u16(owner + 66u);
    angles.vz = 0;
    angles.vy = (sint16)(heading + yaw_offset);
    (void)RotMatrixYXZ(&angles, &rotation);
    value = (uint32)(sint32)rotation.m[0][2] * r_u32(camera + 148u);
    owner = r_u32(camera + 128u);
    x = r_u32(owner + 36u) - (uint32)((sint32)value / 4096);
    w_u32(camera + 72u, x);
    value = (uint32)(sint32)rotation.m[2][2] * r_u32(camera + 148u);
    owner = r_u32(camera + 128u);
    z = r_u32(owner + 44u) - (uint32)((sint32)value / 4096);
    w_u32(camera + 80u, z);
    value = (uint32)(sint32)rotation.m[1][2] * r_u32(camera + 148u);
    owner = r_u32(camera + 128u);
    desired = r_u32(owner + 40u) - (uint32)((sint32)value / 4096);
    terrain = sub_80025400(r_u32(camera + 72u), z) - 0x8000u;
    if ((sint32)desired < (sint32)terrain)
        terrain = desired;
    w_u32(camera + 76u, terrain);
    return sub_8001D708(camera);
}

uint32 sub_8004410C(void);

uint32 sub_8002E604(uint32 object, uint32 value)
{
    uint32 index, part;
    FUNCTION_MARKER(0x8002E604u, "SLUS_005.10");
    w_u16(object + 14u, value);
    w_u16(object + 12u, value);
    for (index = 0u; index < 3u; ++index)
    {
        part = r_u32(object + 236u + index * 4u);
        w_u16(part + 12u, value);
    }
    return 0u;
}

static uint32 load_activate_object(uint32 object, uint32 incoming_s1)
{
    uint32 callback, result = 0u, model;
    (void)sub_8001D708(object);
    (void)sub_8001DC1C(object);
    callback = r_u32(object + 100u);
    if (callback != 0u)
        result = callback == 0x80030F34u ? sub_80030F34(object, 1u, 0u, incoming_s1) : v8_native_terrain_call3(callback, object, 1u, 0u);
    if ((sint32)result < 0)
        return 0u;
    if ((r_u32(object) & 8u) != 0u && r_u32(object + 112u) == 0u)
    {
        model = sub_8001BDA0(r_u32(0x800737D4u), 13u, incoming_s1);
        sub_8003E598(object, model);
    }
    return sub_800202F4(object);
}

static uint32 load_length(const sint32 *vector);
uint32 v8_native_vector_length_host(const sint32 *vector);

uint32 v8_native_find_object_node(uint32 list, sint32 identifier, uint32 excluded)
{
    uint32 node = r_u32(list), next = r_u32(node), object;
    while (next != 0u)
    {
        object = r_u32(node + 8u);
        if (object != excluded && (sint32)(sint16)r_u16(object + 6u) == identifier)
            return node;
        node = next;
        next = r_u32(node);
    }
    return 0u;
}

uint32 v8_native_find_object(uint32 list, sint32 identifier)
{
    uint32 node = v8_native_find_object_node(list, identifier, 0u);
    return node != 0u ? r_u32(node + 8u) : 0u;
}

uint32 sub_8001B0C4(uint32 object)
{
    uint32 asset = r_u32(object + 88);
    uint32 table, kind, index, descriptor, type, value, multiplier;
    FUNCTION_MARKER(0x8001B0C4, "SLUS_005.10");
    if (asset != 0)
    {
        kind = r_u16(object + 10);
        table = r_u32(asset);
        index = r_u16(table + kind * 28 + 54);
        while (index != 65535)
        {
            descriptor = table + index * 28;
            type = r_u16(descriptor + 28);
            if ((type & 0xF000) == 0xC000)
            {
                type = r_u16(descriptor + 28);
                if ((type & 0x800) != 0)
                    w_u32(object, r_u32(object) | 0x1000);
                type = r_u16(descriptor + 28);
                value = sub_8001B49C(asset, type & 0x7FF, object);
                w_u32(object + 104, value);
                value = r_u16(descriptor + 50);
                multiplier = r_u8(0x800659D3);
                if (value != 0)
                {
                    value <<= 16;
                }
                else
                {
                    sint32 factor = r_s16(0x800658E8);
                    value = r_u32(object + 84) * (uint32)factor;
                }
                value *= multiplier;
                w_u32(object + 108, (sint32)value / 256);
                return 1;
            }
            index = r_u16(descriptor + 52);
        }
    }
    w_u32(object + 104, 0);
    w_u32(object + 108, 0);
    return 0;
}

uint32 sub_80021C6C(uint32 source)
{
    uint32 object, first, second, flags, callback, asset, kind, child;
    uint32 x, y, z, rotation, rotation_last;
    FUNCTION_MARKER(0x80021C6C, "SLUS_005.10");
    callback = r_u32(source + 100);
    flags = r_u32(source);
    asset = r_u32(source + 88);
    kind = r_u16(source + 10);
    object = sub_80021B80(callback, asset, kind, (flags << 1) & 8);
    first = r_u16(source + 12);
    second = r_u16(source + 14);
    callback = r_u32(source + 100);
    flags = r_u32(object);
    w_u32(object + 100, callback);
    flags |= r_u32(source);
    w_u32(object, flags);
    w_u16(object + 6, r_u16(source + 6));
    w_u8(object + 8, r_u8(source + 8));
    x = r_u32(source + 72);
    y = r_u32(source + 76);
    z = r_u32(source + 80);
    w_u32(object + 72, x);
    w_u32(object + 76, y);
    w_u32(object + 80, z);
    // preserve both aligned accesses of the original ulw/usw pairs
    rotation = r_u32(source + 64);
    rotation = r_u32(source + 64);
    rotation_last = r_s16(source + 68);
    w_u32(object + 64, rotation);
    w_u32(object + 64, rotation);
    w_u16(object + 68, rotation_last);
    w_u8(object + 9, r_u8(source + 9));
    if (first != 0 || second != 0)
    {
        child = r_u32(object + 56);
        w_u16(object + 12, first);
        w_u16(object + 14, second);
        while (child != 0)
        {
            w_u16(child + 12, first);
            child = r_u32(child + 52);
        }
    }
    sub_8001DC1C(object);
    sub_8001B0C4(object);
    return object;
}

uint32 sub_80021DB0(uint32 position)
{
    uint32 current = r_u32(0x80065A50u), next = r_u32(current), object;
    uint32 best = 0xFFFFFFFFu, distance, result = 0u;
    FUNCTION_MARKER(0x80021DB0u, "SLUS_005.10");
    while (next != 0u)
    {
        object = r_u32(current + 8u);
        if ((uint32)(r_u16(object + 6u) - 1u) < 31u)
        {
            distance = sub_80016AAC(position, object + 72u);
            if (distance < best)
            {
                best = distance;
                result = object;
            }
        }
        current = next;
        next = r_u32(current);
    }
    return result;
}

uint32 sub_80021E5C(uint32 source, sint32 kind)
{
    uint32 object, value, offset;
    sint32 component;
    FUNCTION_MARKER(0x80021E5C, "SLUS_005.10");
    offset = (uint32)kind * 4;
    value = r_u32(0x8005EC34 + offset);
    w_u32(source + 100, value);
    value = r_u32(0x800737A0 + offset);
    w_u16(source + 10, 0);
    w_u32(source + 88, value);
    object = sub_80021C6C(source);
    if (r_s16(source + 6) > 0)
    {
        component = r_s16(object + 20) * 4577;
        w_u32(object + 128, component / 32);
        w_u32(object + 132, 0);
        component = r_s16(object + 32) * 4577;
        w_u32(object + 136, component / 32);
    }
    return object;
}

uint32 sub_80021F30(uint32 record)
{
    uint32 source, object, tag, flags;
    sint32 identifier, kind;
    FUNCTION_MARKER(0x80021F30, "SLUS_005.10");
    identifier = r_s16(record + 2);
    if (identifier != 0)
        source = sub_8001FFD4(0x80065A50, identifier);
    else
        source = sub_80021DB0(r_u32(0x80065AD4) + 36);
    if (source == 0)
        return 0;
    w_u16(source + 12, r_u16(record + 4));
    kind = r_s8(record);
    if (kind < 0)
        kind = r_s8(0x80065674 + ~(uint32)kind);
    object = sub_80021E5C(source, kind);
    tag = r_u8(record + 1);
    flags = r_u32(object);
    w_u32(object, flags | (tag << 24));
    return object;
}

uint32 sub_80021FD8(sint32 identifier)
{
    uint32 source, index;
    sint32 kind;
    FUNCTION_MARKER(0x80021FD8, "SLUS_005.10");
    source = sub_8001FFD4(0x80065A50, identifier);
    if (source == 0)
        return 0;
    index = identifier < 0 ? ~(uint32)identifier : (uint32)identifier + 1;
    kind = r_s8(0x80065674 + index);
    return sub_80021E5C(source, kind);
}

uint32 sub_8001B038(uint32 object, uint32 kind);
uint32 sub_8001B2FC(uint32 parent, uint32 descriptor, uint32 child);
uint32 sub_80015368(uint32 text);

uint32 sub_8003D1E8(uint32 kind)
{
    FUNCTION_MARKER(0x8003D1E8, "SLUS_005.10");
    return kind < 13 ? r_u32(0x8005ECB0 + kind * 4) : 0;
}

uint32 sub_8003D188(uint32 object, uint32 weapon)
{
    uint32 callback, descriptor;
    FUNCTION_MARKER(0x8003D188u, "SLUS_005.10");
    callback = r_u32(weapon + 100u);
    descriptor = callback != 0u ? v8_native_terrain_call3(callback, weapon, 14u, 0u) : 0u;
    return descriptor != 0u ? sub_8001B038(object, descriptor & 65535u) : 0u;
}

uint32 sub_8002CCE8(uint32 object, uint32 mask)
{
    uint32 index, table, child, callback, descriptor, slot, value, asset, kind;
    FUNCTION_MARKER(0x8002CCE8u, "SLUS_005.10");
    for (index = 0u; index < 7u; ++index)
    {
        if (((mask >> index) & 1u) == 0u)
            continue;
        table = 0x80010534u + index * 8u;
        if (index >= 6u)
        {
            descriptor = sub_8001B038(object, 0x801Fu);
            asset = r_u32(object + 88u);
            kind = r_u16(descriptor + 26u);
            child = sub_8001AC44(asset, kind, 128u, 8u);
            callback = sub_8003D1E8(r_u8(object + 208u));
        }
        else
        {
            asset = r_u32(0x800737DCu);
            kind = r_u16(table);
            child = sub_8001AC44(asset, kind, 128u, 8u);
            callback = r_u32(table + 4u);
        }
        w_u32(child + 100u, callback);
        callback = r_u32(child + 100u);
        w_u16(child + 6u, 0u);
        if (callback != 0u)
            (void)v8_native_terrain_call3(callback, child, 1u, 0u);
        descriptor = sub_8003D188(object, child);
        if (descriptor == 0u)
        {
            (void)sub_80015368(0x80010564u);
            continue;
        }
        (void)sub_8001B2FC(object, descriptor, child);
        slot = 8u;
        if (index != 0u)
        {
            slot = 0u;
            if (r_u32(object + 272u) != 0u)
            {
                while (slot < 4u)
                {
                    value = r_u32(object + 276u + slot * 4u);
                    ++slot;
                    if (value == 0u)
                        break;
                }
            }
            slot += 9u;
        }
        w_u32(object + 236u + slot * 4u, child);
    }
    return 0u;
}

static uint32 sub_80104550(uint32 record);
static uint32 sub_8010246C(uint32 terrain);

static uint32 sub_801051C8(void)
{
    FUNCTION_MARKER(0x000051C8u, "LOAD.DLL");
    uint32 group = 0u, count, object, index, record, terrain, terrain_index, base, result;
    sint32 record_count;
    count = r_u32(0x80065BC4u);
    while ((sint32)group < (sint32)count)
    {
        object = r_u32(r_u32(0x80065BD8u) + group * 4u);
        record_count = r_s16(object + 18u);
        index = 0u;
        while ((sint32)index < record_count)
        {
            record = r_u32(object + 28u + index * 4u);
            if (r_u32(record) == object)
            {
                terrain_index = r_u16(record + 10u);
                base = r_u32(0x80065BD4u);
                terrain = base + terrain_index * 52u;
                if (r_u16(terrain) != 0u)
                    (void)sub_80104550(record);
            }
            record_count = r_s16(object + 18u);
            ++index;
        }
        count = r_u32(0x80065BC4u);
        ++group;
    }
    index = 0u;
    count = r_u32(0x80065BC0u);
    result = count;
    while ((sint32)index < (sint32)count)
    {
        terrain = r_u32(0x80065BD4u) + index * 52u;
        if (r_u16(terrain) != 0u)
            (void)sub_8010246C(terrain);
        count = r_u32(0x80065BC0u);
        ++index;
        result = (uint32)((sint32)index < (sint32)count);
    }
    return result;
}

static void load_release_object(uint32 object)
{
    uint32 model = r_u32(object + 104u);
    if (model != 0u)
        (void)sub_8001BDDC(model, 0u);
    if ((r_u32(object) & 8u) != 0u)
        (void)sub_8003E2C4(r_u32(object + 112u), 0u);
    sub_800204DC(object);
}

static uint32 load_release_list(uint32 list)
{
    uint32 node, previous, next, tail, result;
    result = r_u32(list + 8u);
    while (result != list)
    {
        node = r_u32(list);
        sub_80020540(r_u32(node + 8u), result);
        previous = r_u32(node + 4u);
        next = r_u32(node);
        w_u32(next + 4u, previous);
        w_u32(previous, next);
        tail = r_u32(0x80065A78u);
        w_u32(0x80065A78u, node);
        w_u32(tail, node);
        w_u32(node + 4u, tail);
        w_u32(node, 0x80065A74u);
        w_u32(node + 8u, 0u);
        result = r_u32(list + 8u);
    }
    return result;
}

uint32 sub_80020658(uint32 list)
{
    FUNCTION_MARKER(0x80020658, "SLUS_005.10");
    return load_release_list(list);
}

static uint32 load_sign_bits(uint32 value)
{
    uint32 count = 0u, bits = (value & 0x80000000u) != 0u ? ~value : value;
    while (count < 32u && (bits & 0x80000000u) == 0u)
    {
        bits <<= 1u;
        ++count;
    }
    return count;
}

static sint32 load_divide(sint32 numerator, sint32 denominator)
{
    if (denominator == 0)
        return numerator < 0 ? 1 : -1;
    if ((uint32)numerator == 0x80000000u && denominator == -1)
        return numerator;
    return numerator / denominator;
}

static uint32 load_length(const sint32 *vector)
{
    return v8_native_vector_length_host(vector);
}

static uint32 load_road_lerp(uint32 first, uint32 second, uint32 fraction)
{
    sint64 value = (sint64)(sint32)first * (65536u - fraction) + (sint64)(sint32)second * fraction;
    return (uint32)__divdi3PSX((uint64)value, 65536u);
}

static void sub_801039BC(uint32 *points, uint32 endpoint, sint32 displacement)
{
    FUNCTION_MARKER(0x000039BCu, "LOAD.DLL");
    uint32 left[12], right[12], middle[3], lower = 0u, upper = 65536u;
    uint32 fraction = 32768u, origin;
    uint64 distance, threshold = (uint64)((sint64)displacement * displacement);
    sint32 dx, dz;
    do
    {
        middle[0] = load_road_lerp(points[3], points[6], fraction);
        middle[2] = load_road_lerp(points[5], points[8], fraction);
        memcpy(left, points, 3u * sizeof(uint32));
        memcpy(right + 9u, points + 9u, 3u * sizeof(uint32));
        left[3] = load_road_lerp(points[0], points[3], fraction);
        left[4] = 0u;
        left[5] = load_road_lerp(points[2], points[5], fraction);
        left[6] = load_road_lerp(left[3], middle[0], fraction);
        left[7] = 0u;
        left[8] = load_road_lerp(left[5], middle[2], fraction);
        right[6] = load_road_lerp(points[6], points[9], fraction);
        right[7] = 0u;
        right[8] = load_road_lerp(points[8], points[11], fraction);
        right[3] = load_road_lerp(middle[0], right[6], fraction);
        right[4] = 0u;
        right[5] = load_road_lerp(middle[2], right[8], fraction);
        right[0] = load_road_lerp(left[6], right[3], fraction);
        right[1] = load_road_lerp(points[1], points[10], fraction);
        right[2] = load_road_lerp(left[8], right[5], fraction);
        memcpy(left + 9u, right, 3u * sizeof(uint32));
        origin = endpoint == 0u ? 0u : 9u;
        dx = (sint32)(left[9] - points[origin]);
        dz = (sint32)(left[11] - points[origin + 2u]);
        distance = (uint64)((sint64)dx * dx) + (uint64)((sint64)dz * dz);
        if (endpoint != 0u ? (sint64)distance <= (sint64)threshold : (sint64)distance > (sint64)threshold)
            upper = fraction;
        else
            lower = fraction;
        fraction = (lower + upper) / 2u;
    } while ((sint32)(upper - lower) >= 2);
    memcpy(points, endpoint != 0u ? left : right, 12u * sizeof(uint32));
}

static uint32 sub_8010246C(uint32 terrain)
{
    FUNCTION_MARKER(0x0000246Cu, "LOAD.DLL");

    union
    {
        POLY_GT4 gt;
        POLY_FT4 ft;
        uint32 words[13];
        uint8 bytes[52];
    } template_packet = {0};

    uint32 split_packets[52], first, second, flags, stride, count, index;
    uint32 width, height, uv, top, right, x0, x1, xm, y0, y1, ym;
    uint32 part, word, packet, offset, color_offset, bottom_offset, result;
    uint16 field;
    uint8 *quadrant;
    first = (uint32)((sint32)r_u32(terrain + 40u) >> 8u);
    second = (uint32)((sint32)r_u32(terrain + 36u) >> 8u);
    result = (uint32)SquareRoot0((sint32)(first * first + second * second));
    flags = r_u16(terrain + 44u);
    w_u16(terrain + 48u, result - 128u);
    w_u32(terrain + 32u, 0u);
    w_u32(terrain + 24u, 0u);
    stride = (flags & 2u) != 0u ? 52u : 40u;
    first = sub_800116F4(r_u32(terrain + 20u) * stride);
    count = r_u32(terrain + 28u);
    w_u32(terrain + 12u, first);
    second = sub_800116F4(count * stride * 4u);
    w_u32(terrain + 16u, second);
    if (stride == 52u)
        setPolyGT4(&template_packet.gt);
    else
        setPolyFT4(&template_packet.ft);
    if ((r_u16(terrain + 44u) & 256u) != 0u)
        template_packet.bytes[7] |= 2u;
    field = r_u16(terrain + 10u);
    memcpy(template_packet.bytes + 14u, &field, sizeof(field));
    field = r_u16(terrain + 8u);
    color_offset = stride == 52u ? 24u : 20u;
    bottom_offset = stride == 52u ? 36u : 28u;
    memcpy(template_packet.bytes + color_offset + 2u, &field, sizeof(field));
    height = r_u16(terrain + 4u);
    uv = r_u16(terrain + 6u);
    width = r_u16(terrain + 2u);
    top = uv + ((height - 1u) << 8u);
    right = uv + width - 1u;
    field = (uint16)top;
    memcpy(template_packet.bytes + 12u, &field, sizeof(field));
    count = r_u32(terrain + 20u);
    field = (uint16)(right + ((height - 1u) << 8u));
    memcpy(template_packet.bytes + color_offset, &field, sizeof(field));
    field = (uint16)uv;
    memcpy(template_packet.bytes + bottom_offset, &field, sizeof(field));
    field = (uint16)right;
    memcpy(template_packet.bytes + stride - 4u, &field, sizeof(field));
    index = 0u;
    offset = 0u;
    while ((sint32)index < (sint32)count)
    {
        packet = r_u32(terrain + 12u) + offset;
        for (word = 0u; word < stride / 4u; ++word)
            w_u32(packet + word * 4u, template_packet.words[word]);
        count = r_u32(terrain + 20u);
        ++index;
        offset += stride;
    }
    x0 = template_packet.bytes[12];
    x1 = template_packet.bytes[color_offset];
    xm = (x0 + x1) / 2u;
    y0 = template_packet.bytes[13];
    y1 = template_packet.bytes[bottom_offset + 1u];
    ym = (y0 + y1) / 2u;
    for (part = 0u; part < 4u; ++part)
    {
        quadrant = (uint8 *)split_packets + part * stride;
        memcpy(quadrant, template_packet.bytes, stride);
        quadrant[bottom_offset] = (uint8)((part & 1u) != 0u ? xm : x0);
        quadrant[12] = quadrant[bottom_offset];
        quadrant[stride - 4u] = (uint8)((part & 1u) != 0u ? x1 : xm);
        quadrant[color_offset] = quadrant[stride - 4u];
        quadrant[color_offset + 1u] = (uint8)((part & 2u) != 0u ? ym : y0);
        quadrant[13] = quadrant[color_offset + 1u];
        quadrant[stride - 3u] = (uint8)((part & 2u) != 0u ? y1 : ym);
        quadrant[bottom_offset + 1u] = quadrant[stride - 3u];
    }
    count = r_u32(terrain + 28u);
    result = count;
    index = 0u;
    offset = 0u;
    while ((sint32)index < (sint32)count)
    {
        packet = (stride == 52u ? second : r_u32(terrain + 16u)) + offset;
        for (word = 0u; word < stride; ++word)
            w_u32(packet + word * 4u, split_packets[word]);
        for (part = 0u; part < 3u; ++part)
        {
            packet = (stride == 52u ? second : r_u32(terrain + 16u)) + offset + part * stride;
            w_u32(packet, (r_u32(packet) & 0xFF000000u) | ((packet + stride) & 0xFFFFFFu));
        }
        count = r_u32(terrain + 28u);
        ++index;
        result = (uint32)((sint32)index < (sint32)count);
        offset += stride * 4u;
    }
    return result;
}

static uint32 sub_80102B30(const uint32 *points)
{
    FUNCTION_MARKER(0x00002B30u, "LOAD.DLL");
    sint32 min_x = (sint32)points[0], max_x = min_x;
    sint32 min_z = (sint32)points[2], max_z = min_z;
    uint32 index, x, z;
    for (index = 1u; index < 3u; ++index)
    {
        if ((sint32)points[index * 3u] < min_x)
            min_x = (sint32)points[index * 3u];
        if ((sint32)points[index * 3u] > max_x)
            max_x = (sint32)points[index * 3u];
        if ((sint32)points[index * 3u + 2u] < min_z)
            min_z = (sint32)points[index * 3u + 2u];
        if ((sint32)points[index * 3u + 2u] > max_z)
            max_z = (sint32)points[index * 3u + 2u];
    }
    x = (uint32)max_x - (uint32)min_x;
    z = (uint32)max_z - (uint32)min_z;
    return (sint32)z < (sint32)x ? x : z;
}

static uint32 load_road_half(uint32 first, uint32 second)
{
    uint32 sum = first + second;
    sum += sum >> 31u;
    return (uint32)((sint32)sum >> 1u);
}

static uint32 load_road_truncate(uint32 value, uint32 shift)
{
    if ((sint32)value < 0)
        value += (1u << shift) - 1u;
    return (uint32)((sint32)value >> shift);
}

uint32 sub_80016988(uint32 vertex)
{
    uint32 x, y, z, sum;
    FUNCTION_MARKER(0x80016988, "SLUS_005.10");
    x = r_u16(vertex);
    y = r_u16(vertex + 2);
    z = r_u16(vertex + 4);
    xport_gte_write_data(9, x);
    xport_gte_write_data(10, y);
    xport_gte_write_data(11, z);
    xport_gte_execute(0xA00428);
    sum = xport_gte_read_data(25);
    sum += xport_gte_read_data(26);
    return sum + xport_gte_read_data(27);
}

static void road_derivative(const uint32 coefficient[2][3], uint32 parameter, uint32 square, uint32 *derivative)
{
    uint32 axis;
    for (axis = 0; axis < 2; ++axis)
    {
        uint32 value = load_road_truncate(3 * coefficient[axis][0] * square + 2 * coefficient[axis][1] * parameter, 12);
        derivative[axis] = load_road_truncate(value + coefficient[axis][2], 8);
    }
}

static uint32 road_vertex_color(uint32 x, uint32 z)
{
    uint32 ix = load_road_truncate(x, 16);
    uint32 iz = load_road_truncate(z, 16);
    uint32 tile = r_u32(0x800911A0 + (iz >> 6) * 4 + (ix >> 6) * 128);
    return (r_u16(tile + (iz & 63) * 2 + (ix & 63) * 128) >> 11) << 2;
}

static uint32 road_normal_color(const sint16 *normal)
{
    sint16 light[3];
    sint32 lighting;
    uint32 color;
    light[0] = r_s16(0x80065AB0);
    light[1] = r_s16(0x80065AB2);
    light[2] = r_s16(0x80065AB4);
    lighting = v8_native_16810(normal, light);
    if (lighting < 0)
        lighting = 0;
    color = (lighting >> 17) + 32;
    return color < 128 ? color : 128;
}

uint32 sub_80102BD4(const uint32 *points, uint32 terrain, uint32 flags)
{
    uint32 coefficient[2][3], axis, offset, parameter = 0, count = 0;
    uint32 square, derivative[2], length, mesh, cube, base[2], center[2], edge[2][2];
    uint32 sample, side, address, width, squared, radius = 0, height = 0;
    uint16 vertex[4];
    sint16 normal[3];
    SVECTOR direction;
    FUNCTION_MARKER(0x00002BD4, "LOAD.DLL");
    for (axis = 0; axis < 2; ++axis)
    {
        offset = axis * 2;
        coefficient[axis][0] = load_road_truncate(3 * points[offset + 3] - points[offset] - 3 * points[offset + 6] + points[offset + 9], 4);
        coefficient[axis][1] = load_road_truncate(3 * points[offset] - 6 * points[offset + 3] + 3 * points[offset + 6], 4);
        coefficient[axis][2] = load_road_truncate(3 * points[offset + 3] - 3 * points[offset], 4);
    }
    base[0] = points[0];
    base[1] = points[2];
    if ((flags & 1) != 0)
    {
        sub_80025800(points[0], points[1], normal);
        direction.vx = normal[0];
        direction.vy = normal[1];
        direction.vz = normal[2];
        direction.pad = 0;
        VectorNormalSS(&direction, &direction);
        normal[0] = direction.vx;
        normal[1] = direction.vy;
        normal[2] = direction.vz;
    }
    do
    {
        square = load_road_truncate(parameter * parameter, 12);
        road_derivative(coefficient, parameter, square, derivative);
        length = SquareRoot0(derivative[0] * derivative[0] + derivative[1] * derivative[1]);
        parameter += load_divide(r_u32(terrain + 40), length);
        ++count;
    } while ((sint32)parameter < 4096);
    w_u32(terrain + 20, r_u32(terrain + 20) + count * 2);
    mesh = sub_8010243C(count);
    w_u32(mesh + 12, load_road_half(points[0], points[9]));
    width = points[2];
    offset = points[11];
    center[0] = r_u32(mesh + 12);
    center[1] = load_road_half(width, offset);
    w_u32(mesh + 20, center[1]);
    w_u32(mesh + 16, sub_80025400(center[0], center[1]));
    w_u32(mesh + 8, terrain);
    parameter = 0;
    /* load-road-radius-seed: the original frame+70 value was uninitialized */
    for (sample = 0; (sint32)sample <= (sint32)count; ++sample)
    {
        square = load_road_truncate(parameter * parameter, 12);
        cube = load_road_truncate(square * parameter, 12);
        for (axis = 0; axis < 2; ++axis)
            center[axis] = load_road_truncate(coefficient[axis][0] * cube + coefficient[axis][1] * square + coefficient[axis][2] * parameter, 8) + base[axis];
        road_derivative(coefficient, parameter, square, derivative);
        length = SquareRoot0(derivative[0] * derivative[0] + derivative[1] * derivative[1]);
        width = r_u32(terrain + 36);
        offset = load_road_half(derivative[1] * width, 0);
        offset = load_divide(offset, length);
        edge[0][0] = center[0] - offset;
        edge[1][0] = center[0] + offset;
        offset = load_road_half(derivative[0] * width, 0);
        offset = load_divide(offset, length);
        edge[0][1] = center[1] + offset;
        edge[1][1] = center[1] - offset;
        if ((flags & 1) != 0)
        {
            uint64 interpolation = (uint64)((sint64)(sint32)(4096 - parameter) * (sint32)points[1]);
            interpolation += (uint64)((sint64)(sint32)parameter * (sint32)points[10]);
            if (sub_80106184(interpolation, interpolation >> 32, 0, 0) == 0)
                interpolation += 4095;
            height = interpolation >> 12;
        }
        for (side = 0; side < 2; ++side)
        {
            vertex[0] = (sint32)(edge[side][0] - r_u32(mesh + 12)) >> 8;
            if ((flags & 1) != 0)
            {
                vertex[1] = (sint32)(height - r_u32(mesh + 16)) >> 8;
                vertex[2] = (sint32)(edge[side][1] - r_u32(mesh + 20)) >> 8;
                vertex[3] = road_normal_color(normal);
            }
            else
            {
                uint32 ground = sub_80025400(edge[side][0], edge[side][1]);
                vertex[1] = (sint32)(ground - r_u32(mesh + 16)) >> 8;
                vertex[2] = (sint32)(edge[side][1] - r_u32(mesh + 20)) >> 8;
                vertex[3] = road_vertex_color(edge[side][0], edge[side][1]);
            }
            address = mesh + 32 + sample * 16 + side * 8;
            w_u32(address, vertex[0] | ((uint32)vertex[1] << 16));
            w_u32(address + 4, vertex[2] | ((uint32)vertex[3] << 16));
        }
        squared = sub_80016988(mesh + 32 + sample * 16);
        if ((sint32)squared < (sint32)radius)
            squared = radius;
        radius = sub_80016988(mesh + 40 + sample * 16);
        if ((sint32)radius < (sint32)squared)
            radius = squared;
        if (sample == count - 1)
            parameter = 4096;
        else
            parameter += load_divide(r_u32(terrain + 40), length);
    }
    w_u32(mesh + 24, SquareRoot0(radius) << 8);
    return mesh;
}

static uint32 sub_801036BC(const uint32 *points, uint32 terrain, uint32 flags)
{
    uint32 left[12], right[12], middle[3], axis;
    FUNCTION_MARKER(0x000036BCu, "LOAD.DLL");
    if ((sint32)sub_80102B30(points) <= 0xFFFFF)
    {
        uint32 mesh = sub_80102BD4(points, terrain, flags);
        uint32 tail = r_u32(0x80065BD0u);
        w_u32(0x80065BD0u, mesh);
        w_u32(tail, mesh);
        w_u32(mesh + 4u, tail);
        w_u32(mesh, 0x80065BCCu);
        return mesh;
    }
    memcpy(left, points, 3u * sizeof(uint32));
    memcpy(right + 9u, points + 9u, 3u * sizeof(uint32));
    for (axis = 0u; axis < 3u; ++axis)
    {
        middle[axis] = axis == 1u ? 0u : load_road_half(points[3u + axis], points[6u + axis]);
        left[3u + axis] = axis == 1u ? 0u : load_road_half(points[axis], points[3u + axis]);
        left[6u + axis] = axis == 1u ? 0u : load_road_half(left[3u + axis], middle[axis]);
        right[6u + axis] = axis == 1u ? 0u : load_road_half(points[6u + axis], points[9u + axis]);
        right[3u + axis] = axis == 1u ? 0u : load_road_half(right[6u + axis], middle[axis]);
        left[9u + axis] = axis == 1u ? load_road_half(points[1u], points[10u]) : load_road_half(left[6u + axis], right[3u + axis]);
        right[axis] = left[9u + axis];
    }
    (void)sub_801036BC(left, terrain, flags);
    return sub_801036BC(right, terrain, flags);
}

static uint32 sub_80104550(uint32 record)
{
    uint32 points[12], endpoint, junction, model, entry, link, angle, index;
    uint32 direction[3], candidate[3], best[3], product, maximum, adjacent, first, second;
    uint32 delta, cutoff, terrains, terrain_index, flags;
    sint32 sine, cosine, score, displacement, count, model_index;
    uint64 dot;
    FUNCTION_MARKER(0x00004550u, "LOAD.DLL");
    junction = r_u32(record);
    points[0] = r_u32(junction);
    junction = r_u32(record);
    points[1] = r_u32(junction + 4u);
    junction = r_u32(record);
    points[2] = r_u32(junction + 8u);
    junction = r_u32(record);
    delta = r_u32(record + 16u);
    points[3] = r_u32(junction) + delta;
    points[4] = 0u;
    junction = r_u32(record);
    delta = r_u32(record + 20u);
    points[5] = r_u32(junction + 8u) + delta;
    junction = r_u32(record + 4u);
    delta = r_u32(record + 24u);
    points[6] = r_u32(junction) + delta;
    points[7] = 0u;
    junction = r_u32(record + 4u);
    delta = r_u32(record + 28u);
    points[8] = r_u32(junction + 8u) + delta;
    junction = r_u32(record + 4u);
    points[9] = r_u32(junction);
    junction = r_u32(record + 4u);
    points[10] = r_u32(junction + 4u);
    junction = r_u32(record + 4u);
    points[11] = r_u32(junction + 8u);
    for (endpoint = 0u; endpoint < 2u; ++endpoint)
    {
        junction = r_u32(record + endpoint * 4u);
        if (r_u32(junction + 24u) != 0u)
        {
            model = r_u32(r_u32(junction + 12u));
            best[0] = r_u32(record + 16u + endpoint * 8u);
            best[1] = 0u;
            best[2] = r_u32(record + 20u + endpoint * 8u);
            memcpy(direction, best, sizeof(direction));
            model_index = r_s16(junction + 20u);
            angle = r_u16(junction + 22u);
            link = r_u16(model + (uint32)model_index * 28u + 54u);
            angle = (angle & 4095u) * 4u + 0x800607B4u;
            cosine = r_s16(angle + 2u);
            sine = r_s16(angle);
            maximum = 0u;
            while (link != 65535u)
            {
                entry = model + link * 28u;
                first = r_u32(entry + 32u);
                second = r_u32(entry + 40u);
                product = (uint32)cosine * first + (uint32)sine * second;
                if ((sint32)product < 0)
                    product += 4095u;
                candidate[0] = (uint32)((sint32)product >> 12u);
                candidate[1] = 0u;
                first = r_u32(entry + 32u);
                second = r_u32(entry + 40u);
                product = (0u - (uint32)sine) * first + (uint32)cosine * second;
                if ((sint32)product < 0)
                    product += 4095u;
                candidate[2] = (uint32)((sint32)product >> 12u);
                dot = 0u;
                for (index = 0u; index < 3u; ++index)
                    dot += (uint64)((sint64)(sint32)candidate[index] * (sint32)direction[index]);
                product = load_length((const sint32 *)candidate);
                if ((sint32)product < 0)
                    product += 4095u;
                product = (uint32)((sint32)product >> 12u) * load_length((const sint32 *)direction);
                score = (sint32)__divdi3PSX(dot, (uint64)(sint64)(sint32)product);
                if ((sint32)maximum < score)
                {
                    maximum = (uint32)score;
                    memcpy(best, candidate, sizeof(best));
                }
                link = r_u16(entry + 52u);
            }
            index = endpoint * 9u;
            points[index] = r_u32(junction) + best[0];
            points[index + 2u] = r_u32(junction + 8u) + best[2];
            points[index + 1u] = sub_80025400(points[index], points[index + 2u]);
        }
        else if ((r_u16(junction + 16u) & 1u) == 0u && (r_u16(record + 12u) & (2u << endpoint)) == 0u)
        {
            displacement = 0;
            count = r_s16(junction + 18u);
            if (count > 0)
            {
                cutoff = r_u16(record + 8u);
                terrains = r_u32(0x80065BD4u);
                for (index = 0u; (sint32)index < count; ++index)
                {
                    adjacent = r_u32(junction + 28u + index * 4u);
                    if (r_u16(adjacent + 8u) < cutoff)
                    {
                        terrain_index = r_u16(adjacent + 10u);
                        product = r_u32(terrains + terrain_index * 52u + 36u);
                        product += product >> 31u;
                        score = (sint32)product >> 1u;
                        if (score > displacement)
                            displacement = score;
                    }
                }
            }
            if (displacement != 0)
            {
                sub_801039BC(points, endpoint, displacement);
            }
        }
    }
    terrains = r_u32(0x80065BD4u);
    terrain_index = r_u16(record + 10u);
    flags = r_u16(record + 12u);
    return sub_801036BC(points, terrains + terrain_index * 52u, flags);
}

void v8_native_load_choose_target(uint32 player, uint32 force)
{
    (void)sub_8002EA94(player, force);
}

static sint32 load_dot(const sint16 *first, const sint16 *second)
{
    uint32 value = 0u, index;
    for (index = 0u; index < 3u; ++index)
        value += (uint32)((sint32)first[index] * second[index]);
    return (sint32)value;
}

static uint32 load_light_weight(uint32 light, const sint32 *vertex, const sint16 *normal)
{
    sint16 axis[3], normalized[3];
    sint32 delta[3], facing, cosine, factor, angular;
    uint32 index, distance, length, shift, denominator, maximum, outer, inner, weight;
    for (index = 0u; index < 3u; ++index)
        axis[index] = (sint16)r_u16(light + 0x12u + index * 6u);
    facing = load_dot(normal, axis);
    if (facing >= 0)
        return 0u;
    outer = r_u16(0x800607B4u + (r_u16(light + 0x8Eu) & 4095u) * 4u + 2u);
    inner = r_u16(0x800607B4u + (r_u16(light + 0x8Cu) & 4095u) * 4u + 2u);
    for (index = 0u; index < 3u; ++index)
        delta[index] = (sint32)((uint32)vertex[index] - r_u32(light + 0x48u + index * 4u));
    distance = load_length(delta);
    length = load_length(delta);
    if (length == 0u)
        memset(normalized, 0, sizeof(normalized));
    else
    {
        shift = load_sign_bits(length) - 1u;
        if ((sint32)shift > 12)
            shift = 12u;
        denominator = (uint32)((sint32)length >> ((12u - shift) & 31u));
        for (index = 0u; index < 3u; ++index)
            normalized[index] = (sint16)load_divide((sint32)((uint32)delta[index] << (shift & 31u)), (sint32)denominator);
    }
    cosine = load_dot(normalized, axis) / 4096;
    maximum = r_u32(light + 0x88u);
    if (distance >= maximum || (sint32)outer >= cosine)
        return 0u;
    factor = (sint32)(0u - (uint32)facing) / 4096;
    denominator = (maximum - r_u32(light + 0x84u)) >> 12u;
    weight = denominator == 0u ? 0xFFFFFFFFu : (maximum - distance) / denominator;
    if ((sint32)weight > 4096)
        weight = 4096u;
    factor = (sint32)((uint32)factor * weight) / 4096;
    angular = load_divide((sint32)((outer - (uint32)cosine) << 12u), (sint32)(outer - inner));
    if (angular > 4096)
        angular = 4096;
    factor = (sint32)((uint32)factor * (uint32)angular) / 4096;
    factor = (sint32)((uint32)factor * r_u16(light + 0x90u)) / 4096;
    return (uint32)factor & 65535u;
}

void v8_native_load_color(uint32 base, uint32 destination, uint32 primitive, uint32 vertex, uint32 normal)
{
    sint32 transformed_vertex[3];
    sint16 transformed_normal[3];
    uint32 index, rgb, current, next, light, weight, totals[3];
    xport_gte_write_data(0u, r_u32(vertex));
    xport_gte_write_data(1u, r_u32(vertex + 4u));
    xport_gte_execute(0x00480012u);
    for (index = 0u; index < 3u; ++index)
        transformed_vertex[index] = (sint32)xport_gte_read_data(25u + index);
    xport_gte_write_data(0u, r_u32(normal));
    xport_gte_write_data(1u, r_u32(normal + 4u));
    xport_gte_execute(0x00486012u);
    for (index = 0u; index < 3u; ++index)
        transformed_normal[index] = (sint16)xport_gte_read_data(9u + index);
    xport_gte_write_data(0u, (uint16)transformed_normal[0] | ((uint32)(uint16)transformed_normal[1] << 16u));
    xport_gte_write_data(1u, (uint16)transformed_normal[2]);
    xport_gte_write_data(6u, r_u32(primitive));
    xport_gte_execute(0x0308041Bu);
    rgb = xport_gte_read_data(22u);
    for (index = 0u; index < 3u; ++index)
        totals[index] = (rgb >> (index * 8u)) & 255u;
    current = r_u32(base + 0x7D90u);
    next = r_u32(current);
    while (next != 0u)
    {
        light = r_u32(current + 8u);
        weight = load_light_weight(light, transformed_vertex, transformed_normal);
        if (weight != 0u)
            for (index = 0u; index < 3u; ++index)
                totals[index] += (uint32)((sint32)(weight * r_u8(light + 0x80u + index)) / 4096);
        current = next;
        next = r_u32(current);
    }
    for (index = 0u; index < 3u; ++index)
        w_u8(destination + index, (sint32)totals[index] < 255 ? totals[index] : 255u);
}

void sub_8010131C(uint32 base, uint32 model, V8LoadColorCallback callback)
{
    uint32 primitive, packet, limit, vertex_base, normal_base, color;
    uint32 index = 0, old_primitive, kind, target, vertex, normal, destination, count;
    uint32 primitive_stride, packet_stride, primitive_skip, packet_skip;
    FUNCTION_MARKER(0x0000131C, "LOAD.DLL");
    primitive = r_u32(model + 24);
    limit = r_u32(model + 20);
    packet = r_u32(model + 28);
    while ((sint32)index < (sint32)limit)
    {
        old_primitive = primitive;
        kind = ((r_u8(primitive + 3) >> 2) & 15) - 4;
        if (kind < 8)
        {
            target = r_u32(base + 0x28 + kind * 4) - base;
            if (target == 0x145C)
            {
                primitive_skip = r_u16(primitive + 10);
                packet_skip = r_u16(primitive + 10);
                primitive += primitive_skip * 4;
                packet += packet_skip * 40;
            }
            else if (target == 0x13A4 || target == 0x13BC || target == 0x13D4 || target == 0x13EC || target == 0x1484)
            {
                count = 1;
                if (target == 0x13EC)
                {
                    color = r_u8(packet + 7);
                    w_u8(packet + 23, color);
                    w_u8(packet + 15, color);
                    count = 3;
                }
                else if (target == 0x1484)
                {
                    color = r_u8(packet + 7);
                    w_u8(packet + 31, color);
                    w_u8(packet + 19, color);
                    count = 3;
                }
                for (destination = 0; destination < count; ++destination)
                {
                    vertex = r_u16(primitive + 4 + destination * 2);
                    vertex_base = r_u32(model + 8);
                    normal = r_u16(primitive + 10 + destination * 2);
                    normal_base = r_u32(model + 16);
                    callback(base, packet + 4 + destination * (target == 0x1484 ? 12 : 8), primitive, vertex_base + vertex, normal_base + normal);
                }
            }
            else if (target != 0x1500)
            {
                V8_DEBUG_FPRINTF(stderr, "Unsupported modified Load131C packet dispatch %08X\n", target);
                abort();
            }
        }
        kind = r_u8(old_primitive + 3) & 60;
        packet_stride = r_u16(0x800568FC + kind + 2);
        primitive_stride = r_u16(0x800568FC + kind);
        limit = r_u32(model + 20);
        ++index;
        packet += packet_stride;
        primitive += primitive_stride;
    }
    destination = r_u32(model + 32);
    if (destination != 0)
    {
        vertex = r_u32(model + 28);
        (void)sub_80044C44(destination, vertex, packet - vertex);
    }
}

static void sub_80101574(uint32 base, uint32 object, const MATRIX *parent, V8LoadColorCallback callback)
{
    FUNCTION_MARKER(0x00001574u, "LOAD.DLL");
    MATRIX composed;
    uint32 model, flags, child;
    do
    {
        (void)CompMatrixLV((MATRIX *)parent, (MATRIX *)psx_addr(object + 16u, sizeof(MATRIX)), &composed);
        SetRotMatrix(&composed);
        SetTransMatrix(&composed);
        model = r_u32(object + 48u);
        if (model != 0u && (r_u16(model) & 1u) != 0u)
        {
            sub_8010131C(base, model, callback);
            model = r_u32(object + 48u);
            flags = r_u16(model);
            w_u16(model, (flags & 0xFFFEu) | 4u);
        }
        model = r_u32(object + 104u);
        if (model != 0u && (r_u16(model) & 1u) != 0u)
        {
            sub_8010131C(base, model, callback);
            model = r_u32(object + 104u);
            flags = r_u16(model);
            w_u16(model, (flags & 0xFFFEu) | 4u);
        }
        child = r_u32(object + 56u);
        if (child != 0u)
            sub_80101574(base, child, &composed, callback);
        object = r_u32(object + 52u);
    } while (object != 0u);
}

uint32 sub_801001EC(uint32 tree, uint32 node)
{
    FUNCTION_MARKER(0x000001ECu, "LOAD.DLL");
    uint32 kind = r_u32(tree), object, previous, threshold, coordinate;
    if (kind == 0u)
    {
        previous = r_u32(tree + 12u);
        w_u32(tree + 12u, node);
        w_u32(previous, node);
        w_u32(node + 4u, previous);
        w_u32(node, tree + 8u);
        return tree + 8u;
    }
    else if (kind == 1u || kind == 2u)
    {
        object = r_u32(node + 8u);
        coordinate = r_u32(object + (kind == 1u ? 72u : 80u));
        threshold = r_u32(tree + 4u);
        tree = r_u32(tree + ((sint32)threshold < (sint32)coordinate ? 12u : 8u));
        return sub_801001EC(tree, node);
    }
    return 2u;
}

static void load_set_light(uint32 light, const uint16 *vector, uint32 color)
{
    v8_native_set_light(light, 0, vector, color);
}

static uint32 sub_80105550(uint32 base, uint32 source)
{
    FUNCTION_MARKER(0x00005550u, "LOAD.DLL");
    uint32 group, corner, pointer, value, record, destination, x, y, flags;
    uint32 table, uv, page, context, bitmap, mode, index, raw_x, raw_y, raw_flags;
    sint32 bitmap_y;
    for (group = 0u; group < 8u; ++group)
    {
        for (corner = 0u; corner < 4u; ++corner)
        {
            pointer = base + 0x6DBCu + group * 8u + corner * 2u;
            value = r_u8(pointer) != 0u ? r_u8(0x80065B30u) - 1u : 0u;
            w_u8(pointer, value);
            value = r_u8(pointer + 1u) != 0u ? r_u8(0x80065B30u) - 1u : 0u;
            w_u8(pointer + 1u, value);
        }
    }
    for (record = 0u; record < 256u; ++record, source += 40u)
    {
        destination = 0x8008F020u + record * 32u;
        raw_flags = r_u16(source + 6u);
        raw_x = r_u16(source + 2u);
        raw_y = r_u16(source + 4u);
        flags = (raw_flags >> 8u) | ((raw_flags & 255u) << 8u);
        x = (raw_x >> 8u) | ((raw_x & 255u) << 8u);
        y = (raw_y >> 8u) | ((raw_y & 255u) << 8u);
        table = base + 0x6DBCu + (flags & 7u) * 8u;
        for (corner = 0u; corner < 4u; ++corner)
        {
            value = r_u8(table + corner * 2u) + (x & 127u);
            uv = (r_u8(table + corner * 2u + 1u) + y) << 8u;
            uv |= value;
            value = r_u16(0x80065B4Eu);
            w_u16(destination + corner * 4u, value + uv);
        }
        page = 0u;
        if ((r_u16(source) & 0x1000u) == 0u)
        {
            context = r_u32(0x80065AFCu);
            bitmap = r_u32(context + 12u);
            mode = r_u32(context);
            value = (uint32)r_s16(bitmap);
            bitmap_y = r_s16(bitmap + 2u);
            value += (x >> 7u) << ((mode & 3u) + 5u);
            page = GetTPage((sint32)mode, 0, (sint32)value, bitmap_y);
        }
        w_u16(destination + 14u, page);
        w_u16(destination + 10u, page);
        w_u16(destination + 6u, page);
        w_u16(destination + 2u, page);
        w_u16(destination + 30u, (flags >> 3u) & 1u);
        for (index = 0u; index < 7u; ++index)
        {
            value = r_u16(source + 8u + index * 2u);
            value = (value >> 8u) | ((value & 255u) << 8u);
            w_u16(destination + 16u + index * 2u, value);
        }
    }
    return 0u;
}

static void sub_800189AC(uint32 source, sint32 count, uint16 *output, uint32 blend)
{
    FUNCTION_MARKER(0x800189ACu, "SLUS_005.10");
    sint32 index;
    uint32 color, rgb, channel, packed, shaded;
    for (index = 0; index < count; ++index)
    {
        color = r_u16(source + (uint32)index * 2u);
        if (color == 0u)
        {
            output[index] = 0u;
            continue;
        }
        rgb = 0u;
        for (channel = 0u; channel < 3u; ++channel)
            rgb |= ((((color >> (channel * 5u)) & 31u) * 255u) / 31u) << (channel * 8u);
        xport_gte_write_data(6u, rgb);
        xport_gte_write_data(8u, blend);
        xport_gte_execute(0x00780010u);
        shaded = xport_gte_read_data(22u);
        packed = color & 0x8000u;
        for (channel = 0u; channel < 3u; ++channel)
            packed |= (((((shaded >> (channel * 8u)) & 255u) * 31u) + 128u) / 255u) << (channel * 5u);
        output[index] = (uint16)packed;
    }
}

static uint32 sub_8010542C(uint32 image, uint32 incoming_s1)
{
    FUNCTION_MARKER(0x0000542Cu, "LOAD.DLL");
    uint32 palette, allocation, index, context, pixels, words[2], value, red, green, blue;
    sint32 width;
    PSX_RECT rectangle;
    uint16 colors[256u * 17u] = {0};
    (void)sub_800187E4(image, 0x80065B48u, incoming_s1);
    palette = r_u32(0x8006F62Cu);
    width = r_s16(palette + 4u);
    w_u32(0x80065AFCu, 0x8006F628u);
    allocation = sub_80018124((uint32)width, 17u, 16u, 1u, (uint32)width, 1u);
    words[0] = r_u32(allocation);
    words[1] = r_u32(allocation + 4u);
    memcpy(&rectangle, words, sizeof(rectangle));
    value = GetClut(rectangle.x, rectangle.y);
    red = r_u8(0x80065B2Cu);
    green = r_u8(0x80065B2Du);
    blue = r_u8(0x80065B2Eu);
    w_u16(0x80065B04u, value);
    SetFarColor(red, green, blue);
    if (rectangle.w > 0 && rectangle.h > 0 && (uint32)rectangle.w * (uint32)rectangle.h > 256u * 17u)
        abort();
    for (index = 0u; index < 16u; ++index)
    {
        context = r_u32(0x80065AFCu);
        palette = r_u32(context + 4u);
        width = r_s16(palette + 4u);
        pixels = r_u32(context + 8u);
        if (width > 256)
            abort();
        sub_800189AC(pixels, width, colors, index * index * 16u);
        (void)LoadImagePSX(&rectangle, (uint32 *)colors);
        rectangle.y = (sint16)((uint16)rectangle.y + 1u);
    }
    return (uint32)LoadImagePSX(&rectangle, (uint32 *)colors);
}

static uint32 sub_80105318(uint32 source)
{
    FUNCTION_MARKER(0x00005318u, "LOAD.DLL");
    uint32 first[3], second[3], low, high, last, component, value, result;
    value = r_u32(source);
    w_u32(0x80065B58u, value);
    value = r_u32(source + 4u);
    first[0] = r_u8(0x80065B58u);
    w_u32(0x80065B00u, value);
    value = r_u32(source + 8u);
    second[0] = r_u8(0x80065B00u);
    w_u32(0x80065B2Cu, value);
    value = r_u32(source + 12u);
    w_u32(0x80065B54u, value);
    value = r_u32(source + 16u);
    low = r_u8(0x80065B54u);
    w_u32(0x80065B08u, value);
    value = r_u32(source + 20u);
    w_u32(0x80065B10u, value);
    last = r_u32(source + 24u);
    first[1] = r_u8(0x80065B59u);
    first[2] = r_u8(0x80065B5Au);
    second[1] = r_u8(0x80065B01u);
    second[2] = r_u8(0x80065B02u);
    high = r_u8(0x80065B08u);
    w_u8(0x80065B2Fu, 48u);
    for (component = 0u; component < 3u; ++component)
        w_u8(0x800910C4u + component, first[component]);
    for (component = 0u; component < 3u; ++component)
        w_u8(0x800910DCu + component, second[component]);
    for (component = 0u; component < 3u; ++component)
        w_u8(0x800910F4u + component, first[component]);
    for (component = 0u; component < 3u; ++component)
        w_u8(0x8009110Cu + component, second[component]);
    w_u32(0x80065AF8u, last);
    w_u16(0x8005E994u, (high - low) << 4u);
    high = r_u8(0x80065B09u);
    low = r_u8(0x80065B55u);
    first[0] = r_u8(0x80065B0Au);
    second[0] = r_u8(0x80065B56u);
    result = (high - low) << 4u;
    w_u16(0x8005E99Au, result);
    w_u16(0x8005E9A0u, (first[0] - second[0]) << 4u);
    return result;
}

static sint32 load_fixed_multiply(sint32 left, uint32 right)
{
    uint32 product = (uint32)left * right;
    return (sint32)product / 4096;
}

static uint32 sub_80100470(uint32 source, uint32 bytes)
{
    FUNCTION_MARKER(0x00000470u, "LOAD.DLL");
    uint32 angle0, angle1, scale, table0, table1, first, second;
    sint32 cosine, value;
    first = r_u16(source);
    second = r_u16(source + 2u);
    angle0 = (first >> 8u) | ((first & 255u) << 8u);
    angle1 = (second >> 8u) | ((second & 255u) << 8u);
    scale = 4096u;
    if ((sint32)bytes >= 13)
    {
        first = r_u16(source + 12u);
        scale = (first >> 8u) | ((first & 255u) << 8u);
    }
    table0 = 0x800607B4u + (angle0 & 4095u) * 4u;
    table1 = 0x800607B4u + (angle1 & 4095u) * 4u;
    cosine = (sint16)r_u16(table0 + 2u);
    value = load_fixed_multiply((sint16)r_u16(table1), (uint32)cosine);
    w_u16(0x80065AB0u, (uint32)load_fixed_multiply(value, scale));
    value = -(sint32)(sint16)r_u16(table0);
    w_u16(0x80065AB2u, (uint32)load_fixed_multiply(value, scale));
    value = load_fixed_multiply((sint16)r_u16(table1 + 2u), (uint32)cosine);
    value = load_fixed_multiply(value, scale);
    w_u16(0x80065AB4u, (uint32)value);
    return (uint32)value;
}

static uint32 sub_801003A0(uint32 source, uint32 bytes)
{
    char buffer[256];
    FUNCTION_MARKER(0x000003A0u, "LOAD.DLL");
    if ((sint8)r_u8(0x80065319u) == 0)
        return 0u;
    if (bytes >= sizeof(buffer))
    {
        V8_DEBUG_FPRINTF(stderr, "Unsupported Load TEXT extent %u\n", bytes);
        abort();
    }
    if (bytes != 0u && !xport_guest_copy(xport_host_ref(buffer), xport_guest_ref(source), bytes))
    {
        V8_DEBUG_FPRINTF(stderr, "Load TEXT copy failed at %08X\n", source);
        abort();
    }
    buffer[bytes] = '\0';
    return sub_800129AC(buffer, 0u, 16u, 144u);
}

static uint32 sub_80100408(uint32 bytes)
{
    FUNCTION_MARKER(0x00000408u, "LOAD.DLL");
    uint32 index = 18u, object;
    while (r_u32(0x800737A0u + index * 4u) != 0u)
        ++index;
    object = sub_8002263C(bytes, 1u);
    w_u32(0x800737A0u + index * 4u, object);
    return object;
}

uint32 load_read_be16(uint32 *cursor)
{
    uint32 high = r_u8((*cursor)++);
    return (high << 8u) | r_u8((*cursor)++);
}

static uint32 sub_801002AC(uint32 cursor, uint32 bytes)
{
    FUNCTION_MARKER(0x000002ACu, "LOAD.DLL");
    uint32 mode, object_count, index_count, index, value;
    sint32 count;
    mode = load_read_be16(&cursor);
    object_count = load_read_be16(&cursor);
    index_count = load_read_be16(&cursor);
    (void)load_read_be16(&cursor);
    (void)load_read_be16(&cursor);
    count = (sint32)(bytes - 10u) / 2;
    for (index = 0u; (sint32)index < count; ++index)
        w_u16(0x800658E8u + index * 2u, load_read_be16(&cursor));
    value = (uint32)(sint32)(sint16)r_u16(0x800658EEu) << 1u;
    value = (uint32)((sint32)value >> (r_u8(0x8006531Au) & 31u));
    w_u16(0x800658EEu, value);
    (void)sub_800251FC(mode);
    return sub_80041D40(object_count, index_count);
}

static uint32 sub_80019234(uint32 object, uint32 input, uint8 *output, uint32 width, uint32 capacity)
{
    uint8 *last_space = NULL, *end = output + capacity;
    uint32 resume = 0u, advance = 0u, lines = 1u, character, font, index;
    FUNCTION_MARKER(0x80019234u, "SLUS_005.10");
    for (;;)
    {
        character = r_u8(input++);
        if (character == 0u)
        {
            if (output == end)
                goto overflow;
            *output = 0u;
            return lines;
        }
        if (character == 1u)
        {
            if (output == end)
                goto overflow;
            *output++ = 1u;
            for (index = 0u; index < 3u; ++index)
            {
                character = r_u8(input++);
                if (output == end)
                    goto overflow;
                *output++ = (uint8)character;
            }
            continue;
        }
        if (character == 10u)
        {
            advance = 0u;
            ++lines;
        }
        else
        {
            if (character == 32u)
            {
                last_space = output;
                resume = input;
            }
            font = r_u32(object);
            advance += r_u8(font + (character - r_u8(font + 5u)) * 5u + 11u);
            if ((sint32)width < (sint32)advance)
            {
                --input;
                if (last_space != NULL)
                {
                    output = last_space;
                    input = resume;
                }
                character = r_u8(input);
                advance = 0u;
                ++lines;
                while (character == 32u)
                    character = r_u8(++input);
                character = 10u;
            }
        }
        if (output == end)
            goto overflow;
        *output++ = (uint8)character;
    }
overflow:
    V8_DEBUG_FPRINTF(stderr, "Wrapped terrain text exceeds %u bytes\n", capacity);
    abort();
}

void load_draw_text(uint32 object, const uint8 *text, uint32 x, uint32 y)
{
    uint32 start = x, character, packet[8];
    while ((character = *text++) != 0u)
    {
        if (character == 10u)
        {
            x = start;
            y += r_u8(r_u32(object) + 7u);
        }
        else if (character == 1u)
        {
            w_u8(object + 4u, *text++);
            w_u8(object + 5u, *text++);
            w_u8(object + 6u, *text++);
        }
        else
        {
            (void)DrawSync(0);
            x = v8_native_19370(object, (uint8 *)packet, character, x, y);
            (void)DrawPrim(packet);
        }
    }
}

uint32 sub_80022320(uint32 object, uint32 damage)
{
    uint32 health;
    FUNCTION_MARKER(0x80022320u, "SLUS_005.10");
    if ((r_u32(object) & 0x8000u) != 0u)
        return 0u;
    health = r_u16(object + 12u);
    if (health >= damage)
    {
        w_u16(object + 12u, health - damage);
        return 0u;
    }
    w_u16(object + 12u, r_u16(object + 14u));
    if (sub_8003FC50(object) == 0u)
        return 0u;
    (void)v8_native_terrain_call3(r_u32(0x80065A34u), object, 17u, 0u);
    return 1u;
}

uint32 sub_800223DC(uint32 object, uint32 mode, uint32 value)
{
    uint32 result = 0u, health, total;
    FUNCTION_MARKER(0x800223DCu, "SLUS_005.10");
    if (mode == 3u)
        result = sub_8002239C(object, value);
    else if (mode == 8u)
        result = sub_80022320(object, value);
    else if (mode == 1u)
    {
        result = sub_8003FC94(object);
        health = r_u16(object + 12u);
        total = r_u32(0x800659F8u);
        w_u32(0x800659F8u, total + health * result);
        return 0u;
    }
    if (result != 0u)
    {
        health = r_u16(object + 14u);
        total = r_u32(0x80065A0Cu);
        w_u32(0x80065A0Cu, total + health);
    }
    return 0u;
}

uint32 sub_8003CE24(uint32 flags, uint32 incoming_v1)
{
    uint32 attempts = 2 - r_s8(0x8006531A);
    uint32 index = incoming_v1;
    FUNCTION_MARKER(0x8003CE24, "SLUS_005.10");
    if (attempts == 0xFFFFFFFF)
        return index;
    for (;;)
    {
        index = (sub_80017160() * 12) >> 15;
        if (r_s16(0x8005EC84 + index * 2) < 0)
            continue;
        if ((flags & (1 << ((index + 19) & 31))) == 0)
            continue;
        if (index == 11)
            return index;
        --attempts;
        if ((flags & 0x40000000) == 0 || attempts == 0xFFFFFFFF)
            return index;
    }
}

uint32 sub_800202F4(uint32 object)
{
    FUNCTION_MARKER(0x800202F4u, "SLUS_005.10");
    if ((r_u32(object) & 4u) != 0u)
        (void)sub_8001FE50(0x80065A80u, object);
    if ((r_u32(object) & 0x80u) != 0u)
        (void)sub_8001FE50(0x80065A60u, object);
    return sub_8001FE50(0x80065A18u, object);
}

void sub_8003E730(uint32 object, uint32 incoming_s1)
{
    uint32 model;
    FUNCTION_MARKER(0x8003E730u, "SLUS_005.10");
    model = sub_8001BDA0(r_u32(0x800737D4u), 13u, incoming_s1);
    sub_8003E598(object, model);
}

uint32 sub_8002036C(uint32 object, uint32 incoming_s1)
{
    uint32 callback, result;
    FUNCTION_MARKER(0x8002036Cu, "SLUS_005.10");
    (void)sub_8001D708(object);
    (void)sub_8001DC1C(object);
    callback = r_u32(object + 100u);
    result = callback == 0x80030F34u ? sub_80030F34(object, 1u, 0u, incoming_s1) : callback != 0u ? v8_native_terrain_call3(callback, object, 1u, 0u) : 0u;
    if ((sint32)result < 0)
        return 0u;
    if ((r_u32(object) & 8u) != 0u && r_u32(object + 112u) == 0u)
        sub_8003E730(object, incoming_s1);
    return sub_800202F4(object);
}

uint32 sub_8003CF90(uint32 mask, uint32 source, uint32 incoming_v1)
{
    uint32 index, flags, special = 0u, object;
    FUNCTION_MARKER(0x8003CF90u, "SLUS_005.10");
    if (source == 0u)
        return 0u;
    mask &= r_u32(source);
    if (mask == 0u)
        return 0u;
    index = sub_8003CE24(mask, incoming_v1);
    if (index == 3u)
        w_u32(0x800659ECu, r_u32(0x800659ECu) + 1u);
    if ((sint32)index >= 5)
    {
        flags = r_u32(source);
        if ((flags & 0x40000000u) != 0u)
            special = (flags & 0x3F000000u) != 0u;
    }
    w_u8(source + 8u, (uint8)special);
    w_u16(source + 10u, special != 0u ? 13u : r_u16(0x8005EC84u + index * 2u));
    object = sub_80021C6C(source);
    w_u16(object + 10u, r_u16(0x8005EC84u + index * 2u));
    return object;
}

uint32 sub_8003D080(uint32 mask, uint32 source, uint32 incoming_v1)
{
    uint32 object;
    FUNCTION_MARKER(0x8003D080u, "SLUS_005.10");
    object = sub_8003CF90(mask, source, incoming_v1);
    if (object != 0u)
    {
        w_u32(source, r_u32(source) | 0x8000u);
        (void)sub_8002036C(object, source);
    }
    return object;
}

uint32 sub_80101390(uint32 object)
{
    uint32 node, level, position, next, previous, entry;
    sint32 z;
    FUNCTION_MARKER(0x00001390u, "SKIRESRT.DLL");
    node = sub_80022C54(object);
    level = r_u32(0x800659FCu);
    position = r_u32(level + 128u);
    next = r_u32(position);
    if (next != 0u)
    {
        z = r_s32(object + 80u);
        do
        {
            entry = r_u32(position + 8u);
            if (r_s32(entry + 80u) >= z)
                break;
            position = next;
            next = r_u32(position);
        } while (next != 0u);
    }
    previous = r_u32(position + 4u);
    w_u32(previous, node);
    w_u32(position + 4u, node);
    w_u32(node, position);
    w_u32(node + 4u, previous);
    return previous;
}

static sint32 load_sound_divide(sint32 numerator, sint32 denominator)
{
    if (denominator == 0)
        return numerator < 0 ? 1 : -1;
    if ((uint32)numerator == 0x80000000u && denominator == -1)
        return numerator;
    return numerator / denominator;
}

static uint32 load_sound_length(const sint32 *vector)
{
    uint64 pair = 0;
    uint32 i;
    for (i = 0; i < 3; ++i)
        pair += (uint64)((sint64)vector[i] * vector[i]);
    return sub_800170C8(pair, pair >> 32);
}

uint32 v8_native_vector_length_host(const sint32 *vector)
{
    return load_sound_length(vector);
}

uint32 sub_8003D988(uint32 object, uint32 x, uint32 y, uint32 z)
{
    sint32 dx, dy, dz, horizontal, vertical, angle;
    uint32 first, second, shift, square;
    FUNCTION_MARKER(0x8003D988, "SLUS_005.10");
    dx = x - r_u32(object + 72);
    dy = y - r_u32(object + 76);
    dz = z - r_u32(object + 80);
    w_u16(object + 66, ratan2(dx, dz));
    xport_gte_write_data(30, dx);
    first = xport_gte_read_data(31);
    xport_gte_write_data(30, dz);
    second = xport_gte_read_data(31);
    if (first < second)
        second = first;
    if (second < 18)
    {
        shift = 18 - second;
        dx >>= shift;
        dy >>= shift;
        dz >>= shift;
    }
    square = (uint32)dx * (uint32)dx + (uint32)dz * (uint32)dz;
    horizontal = SquareRoot0PSX(square, 0x80060494);
    vertical = 0 - (uint32)dy;
    angle = ratan2(vertical, horizontal);
    w_u16(object + 64, angle);
    return angle;
}

uint32 sub_8003DFFC(uint32 output, uint32 state, uint32 ticks);
uint32 sub_8003DFD8(uint32 state, uint32 incoming_v0);

uint32 sub_8003D214(uint32 object, uint32 mode, uint32 ticks)
{
    uint32 flags, owner, i, range_word, old_range, heading, position, coordinate, angle;
    uint32 x, y, z;
    sint32 offset[3], step, limit, range, half, height, previous_height, velocity;
    sint64 ratio = 0;
    SVECTOR direction;
    FUNCTION_MARKER(0x8003D214u, "SLUS_005.10");
    if (mode != 0u)
    {
        if (mode == 2u)
            w_u32(object, r_u32(object) & 0xFFEBFFFFu);
        return 0u;
    }
    flags = r_u32(object);
    if ((flags & 0x100000u) != 0u)
    {
        if (sub_8003DFFC(object + 72u, object + 156u, ticks) == 0u)
        {
            (void)sub_8003DFD8(object + 156u, 0u);
            w_u32(object, r_u32(object) & ~0x100000u);
        }
        goto update_camera_orientation;
    }
    if ((flags & 0x40000u) != 0u)
    {
        for (i = 0u; i < 3u; ++i)
        {
            velocity = r_s16(object + 132u + 2u * i);
            position = r_u32(object + 72u + 4u * i);
            w_u32(object + 72u + 4u * i, position + (uint32)velocity);
        }
    }
    else
    {
        heading = r_u16(object + 142u);
        old_range = r_u32(object + 152u);
        direction.vx = (sint16)r_u16(0x800607B4u + 4u * (heading & 4095u));
        direction.vy = (sint16)(0u - r_u16(0x800607B4u + 4u * (r_u16(object + 140u) & 4095u)));
        direction.vz = (sint16)r_u16(0x800607B6u + 4u * (r_u16(object + 142u) & 4095u));
        direction.pad = 0;
        flags = r_u32(object);
        if ((flags & 0x20000u) != 0u)
        {
            range_word = r_u32(object + 148u) + 2288u;
            if ((sint32)range_word >= 1433600)
                range_word = 1433600u;
            heading = r_u16(object + 142u);
            w_u32(object + 148u, range_word);
            w_u16(object + 142u, heading + 8u);
        }
        else
            ApplyMatrixSV((MATRIX *)psx_addr(r_u32(object + 128u) + 16u, sizeof(MATRIX)), &direction, &direction);
        for (i = 0u; i < 3u; ++i)
        {
            sint32 component = i == 0u ? direction.vx : i == 1u ? direction.vy : direction.vz;
            uint32 displacement;
            range_word = r_u32(object + 148u);
            displacement = (uint32)(((sint64)component * (sint32)range_word) >> 12);
            owner = r_u32(object + 128u);
            coordinate = r_u32(owner + 36u + 4u * i);
            position = r_u32(object + 72u + 4u * i);
            offset[i] = (sint32)(coordinate - displacement - position);
        }
        range = (sint32)load_sound_length(offset);
        half = (sint32)old_range / 2;
        if (half < 0)
            half = -half;
        if (range > half)
            ratio = (sint64)__divdi3PSX((uint64)(sint64)(range - half) << 12, (uint64)(sint64)range);
        if (ratio >= 257 && (r_u32(object) & 0x80000u) == 0u)
        {
            for (i = 0u; i < 3u; ++i)
                w_u32(object + 72u + 4u * i, r_u32(object + 72u + 4u * i) + (uint32)(((sint64)offset[i] * ratio) >> 12));
        }
        else
        {
            if (ratio < 257)
            {
                flags = r_u32(object);
                if ((flags & 0x80000u) != 0u)
                    w_u32(object, flags & ~0x80000u);
            }
            for (i = 0u; i < 3u; ++i)
            {
                step = offset[i] / (i == 1u ? 16 : 8);
                limit = (sint16)r_u16(object + 146u);
                if (step < -limit)
                    step = -limit;
                else if (step > limit)
                    step = limit;
                w_u32(object + 72u + 4u * i, r_u32(object + 72u + 4u * i) + (uint32)step);
            }
        }
    }
update_camera_orientation:
    owner = r_u32(object + 128u);
    x = r_u32(owner + 72u);
    z = r_u32(owner + 80u);
    height = (sint32)sub_80025400(x, z);
    previous_height = r_s32(owner + 76u);
    if (previous_height < height)
    {
        x = r_u32(object + 72u);
        z = r_u32(object + 80u);
        previous_height = r_s32(object + 76u);
        height = (sint32)(sub_80025400(x, z) - 0x8000u);
        if (previous_height < height)
            height = previous_height;
        w_u32(object + 76u, (uint32)height);
    }
    owner = r_u32(object + 128u);
    x = r_u32(owner + 36u);
    y = r_u32(owner + 40u);
    z = r_u32(owner + 44u);
    (void)sub_8003D988(object, x, y, z);
    angle = r_u16(object + 64u);
    heading = r_u16(object + 144u);
    w_u16(object + 64u, angle + heading);
    (void)sub_8001D708(object);
    return 0u;
}

static void load_transform_input(uint32 matrix, uint32 position, const sint32 *host_input, sint32 *output)
{
    v8_native_transform_long(matrix, position, host_input, (uint32 *)output);
}

static void load_sound_transform(uint32 matrix, uint32 position, sint32 *output)
{
    load_transform_input(matrix, position, NULL, output);
}

static sint32 load_sound_attenuation(uint32 length)
{
    sint32 denominator = (sint32)(length + 0x200000u) / 4096;
    sint32 numerator = (sint32)((uint32)(sint32)(sint16)r_u16(0x80065BE8u) << 9);
    return load_sound_divide(numerator, denominator);
}

static sint32 sub_800445B8(const sint32 *vector)
{
    FUNCTION_MARKER(0x800445B8, "SLUS_005.10");
    return (sint16)load_sound_attenuation(load_sound_length(vector));
}

static uint32 sub_80044600(const sint32 *vector)
{
    FUNCTION_MARKER(0x80044600, "SLUS_005.10");
    uint32 length = load_sound_length(vector);
    sint32 volume = load_sound_attenuation(length), shift, pan = 0, left, right;
    xport_gte_write_data(30u, length);
    shift = (sint32)(xport_gte_read_data(31u) - 1u);
    if (shift > 12)
        shift = 12;
    if (length != 0u)
        pan = load_sound_divide((sint32)((uint32)vector[0] << ((uint32)shift & 31u)), (sint32)length >> ((12u - (uint32)shift) & 31u));
    left = (sint32)((4096u - (uint32)pan) * (uint32)volume) / 8192;
    right = (sint32)(((uint32)pan + 4096u) * (uint32)volume) / 8192;
    return (uint32)left | ((uint32)right << 16);
}

static uint32 load_positional_volume(uint32 position, const sint32 *host_input)
{
    sint32 first[3], second[3], left, right, limit;
    uint32 mono;
    load_transform_input(0x8006F680u, position, host_input, first);
    if (r_u32(0x80065314u) == 0u)
    {
        if (r_u8(0x800658ACu) == 0u)
            return sub_80044600(first);
        left = sub_800445B8(first);
        return ((uint32)left << 16) + (uint32)left;
    }
    load_transform_input(0x8006F6A0u, position, host_input, second);
    mono = r_u8(0x800658AC);
    left = sub_800445B8(first);
    right = sub_800445B8(second);
    if (mono != 0)
    {
        limit = (sint16)r_u16(0x80065BE8u);
        if (left + right < limit)
            limit = left + right;
        return ((uint32)limit << 16) + (uint32)limit;
    }
    return ((uint32)left << 16) | (uint32)right;
}

uint32 sub_800446DC(uint32 position)
{
    FUNCTION_MARKER(0x800446DC, "SLUS_005.10");
    return load_positional_volume(position, NULL);
}

void play_positional_sound_host(uint32 voice, uint32 table, uint32 sample, const sint32 *position)
{
    uint32 volume;
    volume = load_positional_volume(0, position);
    sub_80044484(voice, table, sample, volume);
}

static sint32 sub_80044890(const sint32 *vector)
{
    sint32 delta, gain, product;
    FUNCTION_MARKER(0x80044890, "SLUS_005.10");
    delta = 0x200000 - load_sound_length(vector);
    if (delta < 0)
        return 0;
    gain = r_s16(0x80065BE8);
    product = (uint32)(delta >> 12) * (uint32)gain;
    if (product < 0)
        product += 511;
    return (sint32)((uint32)product << 7) >> 16;
}

static uint32 sub_800448EC(const sint32 *vector)
{
    sint32 length, delta, gain, volume, pan, left, right;
    FUNCTION_MARKER(0x800448EC, "SLUS_005.10");
    length = load_sound_length(vector);
    if (length > 0x1FFFFF)
        return 0;
    delta = (sint32)(0x200000 - (uint32)length) / 4096;
    gain = r_s16(0x80065BE8);
    volume = (sint32)((uint32)delta * (uint32)gain) / 512;
    pan = length != 0 ? load_sound_divide((sint32)((uint32)vector[0] << 12), length) : 0;
    left = (sint32)((4096 - (uint32)pan) * (uint32)volume) / 8192;
    right = (sint32)(((uint32)pan + 4096) * (uint32)volume) / 8192;
    return (uint32)left | ((uint32)right << 16);
}

uint32 sub_800449BC(uint32 position)
{
    sint32 first[3], second[3], left, right, limit;
    FUNCTION_MARKER(0x800449BCu, "SLUS_005.10");
    load_sound_transform(0x8006F680u, position, first);
    if (r_u32(0x80065314u) == 0u)
    {
        if (r_u8(0x800658ACu) == 0u)
            return sub_800448EC(first);
        left = sub_80044890(first);
        return ((uint32)left << 16) + (uint32)left;
    }
    load_sound_transform(0x8006F6A0u, position, second);
    if (r_u8(0x800658ACu) != 0u)
    {
        left = sub_80044890(first);
        right = sub_80044890(second);
        limit = (sint16)r_u16(0x80065BE8u);
        if (left + right < limit)
            limit = left + right;
        return ((uint32)limit << 16) + (uint32)limit;
    }
    left = sub_80044890(first);
    right = sub_80044890(second);
    return ((uint32)left << 16) | (uint32)right;
}

uint32 sub_8001FF58(uint32 list, uint32 kind, uint32 excluded)
{
    uint32 node, next, object;
    FUNCTION_MARKER(0x8001FF58, "SLUS_005.10");
    node = r_u32(list);
    next = r_u32(node);
    while (next != 0u)
    {
        object = r_u32(node + 8u);
        if (object != excluded && (uint32)(sint32)(sint16)r_u16(object + 6u) == kind)
            return node;
        node = next;
        next = r_u32(node);
    }
    return 0u;
}

uint32 sub_8001FFD4(uint32 list, uint32 kind)
{
    uint32 node;
    FUNCTION_MARKER(0x8001FFD4, "SLUS_005.10");
    node = sub_8001FF58(list, kind, 0u);
    return node != 0u ? r_u32(node + 8u) : 0u;
}

uint32 sub_8001D5A0(uint32 object)
{
    FUNCTION_MARKER(0x8001D5A0u, "SLUS_005.10");
    uint32 parent = r_u32(object + 60u);
    while (parent != 0u && r_u32(parent + 56u) != object)
    {
        object = r_u32(object + 60u);
        parent = r_u32(object + 60u);
    }
    return parent;
}

uint32 sub_8001D624(uint32 object)
{
    FUNCTION_MARKER(0x8001D624u, "SLUS_005.10");
    uint32 matrix = object + 16u, parent;
    while ((parent = sub_8001D5A0(object)) != 0u)
    {
        CompMatrixLV((MATRIX *)psx_addr(parent + 16u, sizeof(MATRIX)), (MATRIX *)psx_addr(matrix, sizeof(MATRIX)), (MATRIX *)psx_addr(0x8006F640u, sizeof(MATRIX)));
        object = parent;
        matrix = 0x8006F640u;
    }
    return matrix;
}

uint32 sub_8004410C(void)
{
    uint32 tick = r_u32(0x8005FFB4u), mask = r_u32(0x80065C00u), index;
    FUNCTION_MARKER(0x8004410Cu, "SLUS_005.10");
    for (index = 0u; index < 24u; ++index)
    {
        if ((mask & 1u) == 0u && r_u16(0x1F801C0Cu + index * 16u) == 0u && ((tick - r_u8(0x800A2FF0u + index)) & 255u) >= 2u)
            return index + 1u;
        mask = (uint32)((sint32)mask >> 1);
    }
    return 0u;
}

void sub_8004483C(uint32 voice, uint32 table, uint32 sample, uint32 position)
{
    uint32 volume;
    FUNCTION_MARKER(0x8004483Cu, "SLUS_005.10");
    volume = sub_800446DC(position);
    sub_80044484(voice, table, sample, volume);
}

uint32 sub_8003C538(uint32 object, uint32 value);
uint32 sub_80020744(uint32 object);
uint32 sub_800207C4(uint32 object);

uint32 sub_8003302C(uint32 object, uint32 mode, uint32 value)
{
    uint32 target, projectile, vehicle, descriptor, voice, health;
    FUNCTION_MARKER(0x8003302C, "SLUS_005.10");
    if (mode >= 15)
        return 0;
    target = r_u32(0x80010640 + mode * 4);
    switch (target)
    {
        case 0x8003306C:
            (void)sub_8003C538(object, value);
            return 0;
        case 0x8003325C:
            target = r_u32(object);
            w_u16(object + 12, 12);
            w_u8(object + 8, 2);
            w_u32(object, target | 0x4000);
            return 0;
        case 0x80033080:
            return 2;
        case 0x80033224:
            return 0x8012;
        case 0x80033278:
            return 0;
        case 0x8003322C:
            return sub_80016AAC(value + 72, r_u32(value + 228) + 72) - 1024001 <= 0x2EDFFE;
        case 0x80033088:
            projectile = sub_80032E48(object, value, 21);
            if ((r_u32(0x80065908) & 0x400) != 0)
                health = r_u16(value + 284) != 0 ? 300 : 150;
            else
                health = r_u16(value + 284) != 0 ? 120 : 60;
            w_u16(projectile + 12, health);
            voice = sub_8004410C();
            (void)sub_800447E8(voice, r_u32(0x800658FC), 46, projectile + 72);
            return 90;
        case 0x800330FC:
            value &= 0xFFF;
            if (value == 0x444)
            {
                if (r_u16(object + 12) < 2)
                    return 0xFFFFFFFF;
                projectile = sub_8001AC44(r_u32(object + 88), 19, 128, 8);
                w_u32(projectile + 100, 0x80032C60);
                vehicle = sub_8001D5A0(object);
                w_u32(projectile + 120, vehicle);
                w_u16(projectile + 6, 120);
                descriptor = sub_8001B038(object, 0x8001);
                (void)sub_8001B2FC(object, descriptor, projectile);
                (void)sub_80020744(projectile);
                (void)sub_800207C4(projectile);
                w_u16(object + 12, r_u16(object + 12) - 2);
                return 240;
            }
            if (value != 0x442)
                return 0;
            health = r_u16(object + 12);
            if (health < 2)
                return 0xFFFFFFFF;
            w_u16(object + 12, health - 1);
            vehicle = sub_8001D5A0(object);
            projectile = sub_80032E48(object, vehicle, 32);
            target = r_u32(projectile);
            w_u32(projectile + 132, vehicle);
            w_u32(projectile, target | 0x1010000);
            w_u32(vehicle, r_u32(vehicle) | 0x800000);
            voice = sub_8004410C();
            (void)sub_800447E8(voice, r_u32(0x800658FC), 59, projectile + 72);
            return 120;
        default:
            V8_DEBUG_FPRINTF(stderr, "Unsupported weapon3302C table target %08X\n", target);
            abort();
    }
}

uint32 sub_8002CB7C(uint32 weapon);

uint32 sub_80034920(uint32 object, uint32 mode, uint32 value)
{
    uint32 target, projectile, vehicle, count, flags;
    sint32 remaining;
    FUNCTION_MARKER(0x80034920, "SLUS_005.10");
    if (mode >= 15)
        return 0;
    target = r_u32(0x800106C0 + mode * 4);
    switch (target)
    {
        case 0x80034958:
            (void)sub_8003C538(object, value);
            return 0;
        case 0x80034B2C:
            flags = r_u32(object);
            w_u16(object + 12, 10);
            w_u8(object + 8, 4);
            w_u32(object, flags | 0x4000);
            return 0;
        case 0x8003496C:
            return 4;
        case 0x80034AF4:
            return 0x8014;
        case 0x80034B48:
            return 0;
        case 0x80034AFC:
            return sub_80016AAC(value + 72, r_u32(value + 228) + 72) + 0xFFE0BFFF <= 0x1F3FFE;
        case 0x80034974:
            (void)sub_800346CC(object, value, 16, 8, r_u16(value + 284) != 0 ? 150 : 75);
            count = r_u16(object + 12) - 1;
            w_u16(object + 12, count);
            count &= 0xFFFF;
            break;
        case 0x800349C0:
            value &= 0xFFF;
            if (value != 0x222 && value != 0x224)
                return 0;
            if (r_u16(object + 12) < 2)
                return 0xFFFFFFFF;
            vehicle = sub_8001D5A0(object);
            if (value == 0x222)
            {
                projectile = sub_800346CC(object, vehicle, 36, 28, 37);
                flags = r_u32(projectile);
                w_u8(projectile + 8, 1);
                w_u32(projectile, flags | 0x1000000);
                count = r_u16(object + 12) - 2;
                w_u16(object + 12, count);
                count &= 0xFFFF;
            }
            else
            {
                count = r_u16(object + 12);
                if (count > 5)
                    count = 5;
                projectile = sub_800346CC(object, vehicle, 37, 35, count * 75);
                flags = r_u32(projectile);
                w_u8(projectile + 8, 2);
                w_u32(projectile, flags | 0x1000020);
                remaining = r_u16(object + 12) - 5;
                count = remaining > 0 ? remaining : 0;
                w_u16(object + 12, count);
            }
            break;
        default:
            V8_DEBUG_FPRINTF(stderr, "Unsupported weapon34920 table target %08X\n", target);
            abort();
    }
    if (count == 0)
        (void)sub_8002CB7C(object);
    return 120;
}

uint32 sub_80031300(uint32 owner, uint32 weapon, uint32 kind, uint32 bytes, uint32 effect);
uint32 sub_8002CB7C(uint32 weapon);

uint32 sub_800336FC(uint32 object, uint32 mode, uint32 value)
{
    uint32 target, parent, vehicle, projectile, matrix, position, voice, i, j;
    uint32 component, origin, health, yaw_word, pitch_word;
    sint32 delta[3], yaw, pitch, range, quotient, gravity, original_pitch, original_yaw;
    sint32 current_yaw, current_pitch, velocity, axis;
    uint64 squared;
    FUNCTION_MARKER(0x800336FC, "SLUS_005.10");
    if (mode >= 15)
        return 0;
    target = r_u32(0x80010680 + mode * 4);
    switch (target)
    {
        case 0x80033754:
            if (sub_8003C538(object, value) == 0)
                return 0;
            if (r_u32(value + 228) == 0)
                return 0;
            parent = r_u32(object + 56);
            matrix = sub_8001D624(object);
            position = r_u32(value + 228);
            origin = r_u32(matrix + 20);
            component = r_u32(position + 72);
            delta[0] = (sint32)(component - origin);
            for (j = 1; j < 3; ++j)
            {
                component = r_u32(position + 72 + j * 4);
                origin = r_u32(matrix + 20 + j * 4);
                delta[j] = (sint32)(component - origin);
            }
            inverse_rotate_host_vector(matrix, delta, delta);
            yaw = (sint32)((uint32)ratan2(delta[0], delta[2]) << 20) >> 20;
            squared = (uint64)((sint64)delta[0] * delta[0]) + (uint64)((sint64)delta[2] * delta[2]);
            range = (sint32)sub_800170C8((uint32)squared, (uint32)(squared >> 32));
            quotient = (sint32)(uint32)__divdi3PSX((uint64)((sint64)24576 * delta[1]), (uint64)(sint64)range);
            gravity = (sint32)((uint32)range * 56) / 49152;
            pitch = (sint32)((0 - (uint32)ratan2((sint32)((uint32)quotient - (uint32)gravity), 24576)) << 20) >> 20;
            if (pitch > 256)
                pitch = 256;
            if (pitch < -128)
                pitch = -128;
            current_yaw = r_s16(parent + 66);
            yaw_word = r_u16(parent + 66);
            current_pitch = r_s16(parent + 64);
            w_u16(parent + 66, yaw_word + (uint32)((yaw - current_yaw) / 4));
            pitch_word = r_u16(parent + 64);
            w_u16(parent + 64, pitch_word + (uint32)((pitch - current_pitch) / 4));
            (void)sub_8001D708(parent);
            return 0;
        case 0x80033C28:
            target = r_u32(object);
            w_u16(object + 12, 12);
            w_u8(object + 8, 3);
            w_u32(object, target | 0x4000);
            return 0;
        case 0x80033928:
            return 3;
        case 0x80033BE8:
            return 0x8013;
        case 0x80033C44:
            return 0;
        case 0x80033BF0:
            if ((sint32)sub_80016AAC(value + 72, r_u32(value + 228) + 72) > 4095999)
                return 0;
            return (sint32)r_u32(value + 140) < 4577;
        case 0x80033930:
            voice = sub_8004410C();
            matrix = sub_8001D624(object);
            sub_8004483C(voice, r_u32(0x800658FC), 43, matrix + 20);
            return 0;
        case 0x80033960:
            (void)sub_8003351C(object, value, 6, r_u16(value + 284) != 0 ? 150 : 75);
            return 60;
        case 0x8003398C:
            value &= 0xFFF;
            if (value != 0x242 && value != 0x244)
                return 0;
            health = r_u16(object + 12);
            if (health < 2)
                return 0xFFFFFFFF;
            if (value == 0x242)
            {
                w_u16(object + 12, health - 1);
                vehicle = sub_8001D5A0(object);
                projectile = sub_8003351C(object, vehicle, 35, 40);
                target = r_u32(projectile);
                w_u8(projectile + 8, 1);
                w_u32(projectile, target | 0x1000000);
                return 120;
            }
            vehicle = sub_8001D5A0(object);
            parent = r_u32(object + 56);
            original_pitch = r_s16(parent + 64);
            original_yaw = r_s16(parent + 66);
            projectile = sub_8003351C(object, vehicle, 6, 75);
            w_u32(projectile, r_u32(projectile) | 0x1000000);
            health = r_u16(object + 12);
            for (i = 1; i < 6 && health != 0; ++i)
            {
                w_u16(parent + 64, (uint32)original_pitch + (uint32)((sint32)(192 * sub_80017160()) >> 15) - 96);
                w_u16(parent + 66, (uint32)original_yaw + (uint32)((sint32)(192 * sub_80017160()) >> 15) - 96);
                (void)sub_8001D708(parent);
                projectile = sub_80031300(vehicle, parent, 6, 152, 0);
                w_u32(projectile, 0x1800094);
                w_u16(projectile + 12, 75);
                w_u32(projectile + 100, 0x80033290);
                (void)sub_800202F4(projectile);
                w_u16(projectile + 148, 60);
                for (j = 0; j < 3; ++j)
                {
                    velocity = r_s32(vehicle + 128 + j * 4);
                    axis = r_s16(projectile + 20 + j * 6);
                    w_u32(projectile + 136 + j * 4, (uint32)(velocity / 128) + (uint32)(6 * axis));
                }
                health = (r_u16(object + 12) - 1) & 0xFFFF;
                w_u16(object + 12, health);
            }
            w_u16(parent + 64, (uint32)original_pitch);
            w_u16(parent + 66, (uint32)original_yaw);
            (void)sub_8001D708(parent);
            if (r_u16(object + 12) == 0)
                (void)sub_8002CB7C(object);
            return 120;
        default:
            V8_DEBUG_FPRINTF(stderr, "Unsupported weapon336FC table target %08X\n", target);
            abort();
    }
}

static MATRIX *compose_object_matrix(uint32 guest_destination, MATRIX *destination, uint32 object, uint32 descriptor, uint32 *post_a3)
{
    uint32 parent;
    parent = sub_8001D624(object);
    if (destination == NULL)
        destination = (MATRIX *)psx_addr(guest_destination, sizeof(MATRIX));
    sub_8001B07C(destination, descriptor);
    if (post_a3 != NULL)
        *post_a3 = (uint32)(uint16)destination->m[1][2] << 16;
    return CompMatrixLV((MATRIX *)psx_addr(parent, sizeof(MATRIX)), destination, destination);
}

uint32 sub_8001D68C(uint32 destination, uint32 object, uint32 descriptor)
{
    FUNCTION_MARKER(0x8001D68C, "SLUS_005.10");
    compose_object_matrix(destination, NULL, object, descriptor, NULL);
    return destination;
}

MATRIX *v8_native_1D68C(MATRIX *destination, uint32 object, uint32 descriptor)
{
    FUNCTION_MARKER(0x8001D68C, "SLUS_005.10");
    return compose_object_matrix(0, destination, object, descriptor, NULL);
}

MATRIX *v8_native_1D68C_carrier(MATRIX *destination, uint32 object, uint32 descriptor, uint32 *post_a3)
{
    return compose_object_matrix(0, destination, object, descriptor, post_a3);
}

uint32 sub_800207C4(uint32 object)
{
    FUNCTION_MARKER(0x800207C4u, "SLUS_005.10");
    w_u32(object, r_u32(object) | 4u);
    return sub_8001FE50(0x80065A80u, object);
}

uint32 sub_800447E8(uint32 voice, uint32 table, uint32 sample, uint32 position)
{
    uint32 volume;
    FUNCTION_MARKER(0x800447E8u, "SLUS_005.10");
    volume = sub_800446DC(position);
    return sub_800443C8(voice, table, sample, volume, volume);
}

uint32 v8_native_447E8(uint32 voice, uint32 table, uint32 sample, const sint32 *point)
{
    uint32 volume = load_positional_volume(0, point);
    return sub_800443C8(voice, table, sample, volume, volume);
}

uint32 sub_80031300(uint32 owner, uint32 weapon, uint32 kind, uint32 bytes, uint32 effect)
{
    uint32 descriptor, projectile, matrix, words[4], i, group, owner_kind;
    FUNCTION_MARKER(0x80031300u, "SLUS_005.10");
    descriptor = sub_8001B038(weapon, 0x8000u);
    projectile = (kind & 0x8000u) != 0u ? sub_8001D470(bytes) : sub_8001AC44(r_u32(weapon + 88u), kind & 0xFFFFu, bytes, 8u);
    w_u32(projectile + 128u, owner);
    w_u32(projectile, 0x800000u);
    owner_kind = r_u16(owner + 6u);
    w_u8(projectile + 4u, 7u);
    w_u16(projectile + 6u, owner_kind);
    if (descriptor != 0u)
        (void)sub_8001D68C(projectile + 16u, weapon, descriptor);
    else
    {
        matrix = sub_8001D624(weapon);
        for (group = 0u; group < 2u; ++group)
        {
            for (i = 0u; i < 4u; ++i)
                words[i] = r_u32(matrix + group * 16u + i * 4u);
            for (i = 0u; i < 4u; ++i)
                w_u32(projectile + 16u + group * 16u + i * 4u, words[i]);
        }
    }
    for (i = 0u; i < 3u; ++i)
        words[i] = r_u32(projectile + 36u + i * 4u);
    for (i = 0u; i < 3u; ++i)
        w_u32(projectile + 72u + i * 4u, words[i]);
    if (effect != 0u)
        (void)sub_8001B2FC(weapon, descriptor, effect);
    return projectile;
}

static uint32 create_particle_effect(uint32 position, uint32 kind, const sint32 *host_position)
{
    uint32 effect, child, coordinates[3], i;
    effect = sub_8001AC44(r_u32(0x800737D8u), kind & 0xFFFFu, 128u, 8u);
    w_u8(effect + 4u, 1u);
    w_u32(effect, 52u);
    for (i = 0u; i < 3u; ++i)
        coordinates[i] = host_position != NULL ? host_position[i] : r_u32(position + 4u * i);
    for (i = 0u; i < 3u; ++i)
        w_u32(effect + 72u + 4u * i, coordinates[i]);
    child = r_u32(effect + 56u);
    w_u32(effect + 100u, 0x8003E80Cu);
    while (child != 0u)
    {
        w_u32(child + 100u, 0x8003E7B4u);
        child = r_u32(child + 52u);
    }
    (void)sub_8002036C(effect, effect);
    return effect;
}

uint32 sub_8003FD24(uint32 position, uint32 kind)
{
    FUNCTION_MARKER(0x8003FD24, "SLUS_005.10");
    return create_particle_effect(position, kind, NULL);
}

uint32 v8_native_3FD24(const sint32 *position, uint32 kind)
{
    FUNCTION_MARKER(0x8003FD24, "SLUS_005.10");
    return create_particle_effect(0, kind, position);
}

uint32 sub_8001FF0C(uint32 list, uint32 object)
{
    uint32 node = r_u32(list), next = r_u32(node);
    FUNCTION_MARKER(0x8001FF0Cu, "SLUS_005.10");
    while (next != 0u)
    {
        if (r_u32(node + 8u) == object)
            return node;
        node = next;
        next = r_u32(node);
    }
    return 0u;
}

uint32 sub_800210A4(uint32 tree, uint32 object)
{
    uint32 kind, result;
    FUNCTION_MARKER(0x800210A4, "SLUS_005.10");
    for (;;)
    {
        kind = r_u32(tree);
        if (kind == 0)
            return sub_8001FF0C(tree + 4, object);
        if (kind >= 3)
            return 0;
        result = sub_800210A4(r_u32(tree + 8), object);
        if (result != 0)
            return result;
        tree = r_u32(tree + 12);
    }
}

uint32 sub_8002179C(uint32 object)
{
    uint32 node;
    FUNCTION_MARKER(0x8002179C, "SLUS_005.10");
    node = sub_8001FF0C(0x80065A18, object);
    return node != 0 ? node : sub_800210A4(r_u32(0x80065A00), object);
}

static uint32 free_chain_with_carrier(uint32 object, uint32 carrier);

static uint32 free_object_core(uint32 object, uint32 incoming_v0)
{
    uint32 resource = r_u32(object + 104);
    uint32 carrier;
    if (resource != 0)
        sub_8001BDDC(resource, incoming_v0);
    carrier = r_u32(object) & 8;
    if (carrier != 0)
        carrier = sub_8003E2C4(r_u32(object + 112), carrier);
    return free_chain_with_carrier(object, carrier);
}

static uint32 free_object_with_carrier(uint32 object, uint32 carrier)
{
    FUNCTION_MARKER(0x80020540, "SLUS_005.10");
    return free_object_core(object, carrier);
}

void sub_80020540(uint32 object, uint32 incoming_v0)
{
    FUNCTION_MARKER(0x80020540, "SLUS_005.10");
    free_object_core(object, incoming_v0);
}

static uint32 free_node_core(uint32 node, uint32 carrier)
{
    uint32 previous, next, object, tail;
    if (node == 0)
        return carrier;
    previous = r_u32(node + 4);
    next = r_u32(node);
    object = r_u32(node + 8);
    w_u32(next + 4, previous);
    w_u32(previous, next);
    tail = r_u32(0x80065A78);
    w_u32(0x80065A78, node);
    w_u32(tail, node);
    w_u32(node + 4, tail);
    w_u32(node, 0x80065A74);
    w_u32(node + 8, 0);
    return free_object_with_carrier(object, 0x80065A74);
}

static uint32 free_node_with_carrier(uint32 node, uint32 carrier)
{
    FUNCTION_MARKER(0x800205A0, "SLUS_005.10");
    return free_node_core(node, carrier);
}

void sub_800205A0(uint32 node)
{
    FUNCTION_MARKER(0x800205A0, "SLUS_005.10");
    free_node_core(node, 0);
}

static uint32 free_registered_object(uint32 object)
{
    uint32 node = sub_8002179C(object);
    return free_node_with_carrier(node, node);
}

void sub_800205F8(uint32 object)
{
    FUNCTION_MARKER(0x800205F8, "SLUS_005.10");
    free_registered_object(object);
}

uint32 v8_native_205F8(uint32 object)
{
    FUNCTION_MARKER(0x800205F8, "SLUS_005.10");
    return free_registered_object(object);
}

uint32 sub_80031634(uint32 object, uint32 mode, uint32 value)
{
    uint32 target, effect, voice, sample, kind, count;
    uint32 x, y, z, dx, dy, dz;
    sint32 ground;
    FUNCTION_MARKER(0x80031634, "SLUS_005.10");
    if (mode == 0)
    {
        x = r_u32(object + 72);
        z = r_u32(object + 80);
        ground = sub_80025400(x, z);
        if (ground >= r_s32(object + 76))
        {
            x = r_u32(object + 72);
            dx = r_u32(object + 136);
            w_u32(object + 72, x + dx);
            y = r_u32(object + 76);
            dy = r_u32(object + 140);
            z = r_u32(object + 80);
            w_u32(object + 76, y + dy);
            dz = r_u32(object + 144);
            w_u32(object + 80, z + dz);
            x = r_u32(object + 72);
            y = r_u32(object + 76);
            z = r_u32(object + 80);
            w_u32(object + 36, x);
            w_u32(object + 40, y);
            w_u32(object + 44, z);
            count = (r_u16(object + 148) - 1) & 0xFFFF;
            w_u16(object + 148, count);
            if (count != 0)
                return 0;
        }
        else
        {
            effect = sub_8003FD24(object + 72, 1);
            w_u16(effect + 68, sub_80017160());
            (void)sub_8001D708(effect);
            voice = sub_8004410C();
            sample = (sub_80017160() & 3) == 0 ? 64 : 61;
            sub_8004483C(voice, r_u32(0x800658FC), sample, object + 72);
        }
    }
    else if (mode == 3)
    {
        target = r_u32(value);
        if (r_u8(target + 4) == 3)
            return 0;
        effect = sub_8003FD24(object + 72, 1);
        w_u32(effect, r_u32(effect) | 0x400);
        w_u16(effect + 68, sub_80017160());
        (void)sub_8001D708(effect);
        if (r_u8(target + 4) != 2 || r_u16(target + 286) == 0)
        {
            voice = sub_8004410C();
            sample = 64;
            if ((sub_80017160() & 3) != 0)
            {
                sample = 62;
                if (r_u8(target + 4) != 2)
                {
                    kind = r_u16(target + 6);
                    if (kind - 96 < 32)
                        sample = 62;
                    else if (kind - 64 < 32 || kind - 129 < 31)
                        sample = 63;
                    else
                        sample = 61;
                }
            }
            sub_8004483C(voice, r_u32(0x800658FC), sample, object + 72);
        }
    }
    else
    {
        return 0;
    }
    sub_800205F8(object);
    return 0xFFFFFFFF;
}

uint32 sub_80031864(uint32 object, uint32 mode, uint32 value)
{
    uint32 target;
    sint32 interval;
    uint8 countdown;
    FUNCTION_MARKER(0x80031864, "SLUS_005.10");
    if (mode >= 15)
        return 0;
    target = r_u32(0x800105C0 + (mode << 2));
    switch (target)
    {
        case 0x800318AC:
            mode = 0;
            break;
        case 0x800318C0:
            mode = 11;
            break;
        case 0x80031A44:
            mode = 14;
            break;
        case 0x80031A4C:
            mode = 12;
            break;
        case 0x80031AA8:
            mode = 4;
            break;
        case 0x80031AD4:
            mode = 1;
            break;
        case 0x80031ADC:
            return 0;
        default:
            V8_DEBUG_FPRINTF(stderr, "Unresolved weapon callback31864 jump target %08X\n", target);
            abort();
    }
    if (mode == 0)
    {
        (void)sub_8003C538(object, value);
        return 0;
    }
    if (mode == 1)
    {
        w_u16(object + 12, 1280);
        return 0;
    }
    if (mode == 4)
    {
        interval = r_u16(object + 12) - 64;
        w_u16(object + 12, interval > 1280 ? interval : 1280);
        w_u8(object + 5, 0);
        w_u8(object + 8, 0);
        return 0;
    }
    if (mode == 14)
        return 0x8010;
    if (mode == 12)
    {
        sint32 transformed[3], angle;
        uint32 position = r_u32(value + 228) + 36;
        v8_native_inverse_transform(value + 16, position, transformed);
        angle = (sint32)((uint32)ratan2(transformed[0], transformed[2]) << 20) >> 20;
        if (angle < 0)
            angle = -angle;
        return angle < 113 && transformed[2] <= 511999 ? 1 : 0;
    }
    if (mode == 11)
    {
        uint32 effect, projectile, i, voice, previous_interval, next_interval;
        sint32 velocity, axis;
        countdown = r_u8(object + 8) - 1;
        w_u8(object + 8, countdown);
        if ((sint8)countdown != -1)
            return 0;
        effect = sub_8001AC44(r_u32(0x800737D8), 3, 128, 8);
        projectile = sub_80031300(value, object, 4, 152, effect);
        w_u32(projectile, 640);
        w_u16(projectile + 12, r_u16(value + 284) != 0 ? 14 : 7);
        w_u32(projectile + 100, 0x80031634);
        for (i = 0; i < 3; ++i)
        {
            velocity = r_s32(value + 128 + 4 * i);
            axis = r_s16(projectile + 20 + 6 * i);
            w_u32(projectile + 136 + 4 * i, (uint32)(velocity / 128) + ((uint32)axis << 2));
        }
        w_u16(projectile + 148, 45);
        (void)sub_800202F4(projectile);
        w_u32(effect + 100, 0x8003E80C);
        if ((r_u32(value) & 4) == 0)
            (void)sub_800207C4(effect);
        voice = r_s8(object + 5);
        if (voice == 0)
        {
            voice = sub_8004410C();
            w_u8(object + 5, voice);
            voice = (sint8)voice;
        }
        (void)sub_800447E8(voice, r_u32(0x800658FC), 36, projectile + 72);
        previous_interval = r_u16(object + 12);
        next_interval = r_u16(object + 12);
        w_u8(object + 8, previous_interval >> 8);
        w_u16(object + 12, next_interval + 32);
        return 0;
    }
    return 0;
}

static uint32 sub_801005E0(uint32 object, uint32 position)
{
    uint32 level, first, second, node, next, key, fraction, base, delta, i;
    sint32 start[3], end[3], midpoint[3], angle, extent;
    FUNCTION_MARKER(0x000005E0, "SKIRESRT.DLL");
    w_u16(object + 70, position);
    if ((position & 0x7FFF) < 0x7000)
    {
        uint32 parameter = (sint16)position;
        if ((sint16)position < 0)
            parameter = 0 - parameter - 0x1000;
        level = r_u32(0x800659FC);
        node = r_u32(level + 128);
        next = r_u32(node);
        while (next != 0 && r_u32(next + 12) < parameter)
        {
            node = next;
            next = r_u32(node);
        }
        base = r_u32(node + 12);
        first = r_u32(node + 8);
        delta = r_u32(next + 12);
        angle = r_s16(first + 66);
        second = r_u32(next + 8);
        fraction = delta - base;
        fraction = fraction != 0 ? ((parameter - base) << 8) / fraction : 0xFFFFFFFF;
        if (angle < 0)
            angle = -angle;
        key = angle > 1024 ? 0x8001 : 0x8000;
        if ((sint16)position >= 0)
            key ^= 1;
        key = sub_8001B038(first, key);
        load_sound_transform(first + 16, key + 4, start);
        angle = r_s16(second + 66);
        if (angle < 0)
            angle = -angle;
        key = angle > 1024 ? 0x8001 : 0x8000;
        if ((sint16)position >= 0)
            key ^= 1;
        key = sub_8001B038(second, key);
        load_sound_transform(second + 16, key + 4, end);
        for (i = 0; i < 3; ++i)
        {
            uint32 product = ((uint32)end[i] - start[i]) * fraction;
            w_u32(object + 72 + i * 4, (uint32)start[i] + (sint32)product / 256);
        }
    }
    else
    {
        uint32 first_x, second_x, product;
        level = r_u32(0x800659FC);
        node = r_u32(level + ((position & 0xFFFF) > 0xEFFF ? 128 : 136));
        first = r_u32(node + 8);
        key = sub_8001B038(first, 0x8000);
        next = sub_8001B038(first, 0x8001);
        second_x = r_u32(next + 4);
        first_x = r_u32(key + 4);
        extent = (sint32)(second_x - first_x);
        midpoint[0] = (sint32)(first_x + second_x) / 2;
        for (i = 1; i < 3; ++i)
        {
            uint32 a = r_u32(key + 4 + i * 4);
            uint32 b = r_u32(next + 4 + i * 4);
            midpoint[i] = (sint32)(a + b) / 2;
        }
        load_transform_input(first + 16, 0, midpoint, midpoint);
        angle = -(sint16)position;
        angle /= 2;
        if ((position & 0xFFFF) <= 0xEFFF)
            angle += 2048;
        w_u16(object + 66, angle);
        key = 0x800607B4 + ((uint32)angle & 0xFFF) * 4;
        product = (uint32)r_s16(key + 2) * extent;
        w_u32(object + 72, (uint32)midpoint[0] + (sint32)product / 8192);
        key = 0x800607B4 + (r_u16(object + 66) & 0xFFF) * 4;
        w_u32(object + 76, midpoint[1]);
        product = (uint32)r_s16(key) * extent;
        w_u32(object + 80, (uint32)midpoint[2] - (sint32)product / 8192);
    }
    return sub_8001D708(object);
}

static uint32 sub_80100424(uint32 packet)
{
    uint32 axis, first_bits, second_bits, end;
    sint32 first, second, a, b, delta, first_x, second_x, first_y, second_y;
    FUNCTION_MARKER(0x00000424, "SKIRESRT.DLL");
    for (axis = 0; axis < 2; ++axis)
    {
        sint32 limit = axis == 0 ? 1024 : 512;
        first_bits = r_u16(packet + 8 + axis * 2);
        first = r_s16(packet + 8 + axis * 2);
        second = r_s16(packet + 12 + axis * 2);
        for (;;)
        {
            second_bits = r_u16(packet + 12 + axis * 2);
            delta = first - second;
            if (delta < 0)
                delta = -delta;
            if (delta < limit)
                break;
            a = (sint16)first_bits;
            b = (sint16)second_bits;
            end = (a < 0 ? -a : a) > (b < 0 ? -b : b) ? 8 : 12;
            if (axis == 0)
            {
                first_y = r_s16(packet + 10);
                second_y = r_s16(packet + 14);
                w_u16(packet + end, (a + b) / 2);
            }
            else
            {
                first_x = r_s16(packet + 8);
                second_x = r_s16(packet + 12);
                first_y = r_s16(packet + 10);
                second_y = r_s16(packet + 14);
                w_u16(packet + end, (first_x + second_x) / 2);
            }
            w_u16(packet + end + 2, (first_y + second_y) / 2);
            first_bits = r_u16(packet + 8 + axis * 2);
            first = r_s16(packet + 8 + axis * 2);
            second = r_s16(packet + 12 + axis * 2);
        }
    }
    return 1;
}

static sint32 sub_8010038C(uint32 destination, const sint32 *a, const sint32 *b)
{
    uint32 axis;
    sint32 quotient = 0;
    FUNCTION_MARKER(0x0000038C, "SKIRESRT.DLL");
    for (axis = 0; axis < 2; ++axis)
    {
        uint32 center = xport_gte_read_screen_offset(axis) >> 16;
        sint32 product = (sint32)(((uint32)b[axis] - a[axis]) * (128 - (uint32)a[2]));
        sint32 denominator = (sint32)((uint32)b[2] - a[2]);
        quotient = load_sound_divide(product, denominator);
        w_u16(destination + axis * 2, center + (((uint32)a[axis] + quotient) << 1));
    }
    return quotient;
}

static void load_ski_cables(uint32 object)
{
    uint32 node = r_u32(object + 128), frame = r_u32(0x80065308);
    uint32 next = r_u32(node);
    uint32 packet = r_u32(object + 140 + frame * 4), following = packet + 24;
    sint32 previous[2][3], current[2][3];
    uint32 have_previous = 0;
    while (next != 0)
    {
        uint32 point = r_u32(node + 8), vertex[2], side, axis;
        sint32 angle = r_s16(point + 66);
        MATRIX composed;
        if (angle < 0)
            angle = -angle;
        vertex[0] = sub_8001B038(point, angle <= 1024 ? 0xFFFF8000 : 0xFFFF8001);
        angle = r_s16(point + 66);
        if (angle < 0)
            angle = -angle;
        vertex[1] = sub_8001B038(point, angle <= 1024 ? 0xFFFF8001 : 0xFFFF8000);
        CompMatrixLV((MATRIX *)psx_addr(0x8006F680, sizeof(MATRIX)), (MATRIX *)psx_addr(point + 16, sizeof(MATRIX)), &composed);
        SetRotMatrix(&composed);
        for (axis = 0; axis < 3; ++axis)
            xport_gte_write_control(5 + axis, composed.t[axis] >> 8);
        for (side = 0; side < 2; ++side)
        {
            uint32 x = r_s32(vertex[side] + 4) >> 8;
            uint32 y = r_s32(vertex[side] + 8) >> 8;
            uint32 z = r_s32(vertex[side] + 12) >> 8;
            xport_gte_write_data(0, (x & 65535) + (y << 16));
            xport_gte_write_data(1, z);
            if (side != 0)
                for (axis = 0; axis < 3; ++axis)
                    current[0][axis] = xport_gte_read_data(9 + axis);
            xport_gte_execute(0x00180001);
        }
        for (axis = 0; axis < 3; ++axis)
            current[1][axis] = xport_gte_read_data(9 + axis);
        if (node != r_u32(object + 128))
        {
            if (have_previous == 0)
            {
                V8_DEBUG_FPRINTF(stderr, "Unsupported Ski974 initial previous frame\n");
                abort();
            }
            for (side = 0; side < 2; ++side)
            {
                sint32 za = previous[side][2], zb = current[side][2];
                if (za > 128 || zb > 128)
                {
                    uint32 ot, tag;
                    w_u32(following - 12, xport_gte_read_data(13 + side));
                    if (za < 128 || zb < 128)
                        sub_8010038C(packet + (za < 128 ? 8 : 12), previous[side], current[side]);
                    sub_80100424(packet);
                    ot = r_u32(0x80065910) + ((uint32)((za > zb ? za : zb) >> 3) << 2);
                    tag = r_u32(ot);
                    w_u32(ot, packet & 0xFFFFFF);
                    w_u32(packet, tag | 0x03000000);
                }
                following += 16;
                packet += 16;
            }
        }
        w_u32(following - 16, xport_gte_read_data(13));
        w_u32(following, xport_gte_read_data(14));
        memcpy(previous, current, sizeof(previous));
        have_previous = 1;
        node = next;
        next = r_u32(next);
    }
}

uint32 sub_8001DB54(uint32 position, uint32 bound);
uint32 sub_8002C99C(uint32 object, uint32 slot);
uint32 sub_8001FE8C(uint32 list, uint32 object);
uint32 sub_8003C288(uint32 object, uint32 descriptor);
uint32 sub_8002CA94(uint32 object, uint32 slot);
uint32 sub_80016A20(uint32 vector);
uint32 sub_800244C4(uint32 x, uint32 z);
uint32 sub_8001D564(uint32 object);
uint32 sub_8001AF48(uint32 object, uint32 incoming_v0);

uint32 sub_8004042C(uint32 object, uint32 mode)
{
    uint32 result;
    FUNCTION_MARKER(0x8004042Cu, "SLUS_005.10");
    if (mode != 5u)
        return 0u;
    result = sub_8001D564(object);
    sub_8001AF48(object, result);
    return 0xFFFFFFFFu;
}

uint32 sub_8003C288(uint32 object, uint32 descriptor)
{
    sint32 delta[3], absolute[3], maximum, object_kind, weapon_kind;
    uint32 i, coordinate[3], parent, weapon, callback, count, voice, matrix, phase, tick, target;
    FUNCTION_MARKER(0x8003C288u, "SLUS_005.10");
    for (i = 0u; i < 3u; ++i)
    {
        target = r_u32(descriptor + 4u + i * 4u);
        coordinate[i] = r_u32(object + 72u + i * 4u);
        delta[i] = (sint32)(target - coordinate[i]);
    }
    if ((sint8)r_u8(object + 8u) >= 0)
    {
        for (i = 0u; i < 3u; ++i)
            absolute[i] = delta[i] < 0 ? (sint32)(0u - (uint32)delta[i]) : delta[i];
        maximum = absolute[1] < absolute[0] ? absolute[0] : absolute[1];
        if (absolute[2] >= maximum)
            maximum = absolute[2];
        if (maximum < 2049)
            return 1u;
    }
    w_u32(object + 72u, r_u32(object + 72u) + (uint32)(delta[0] / 32) + (uint32)(delta[2] / 8));
    w_u32(object + 76u, r_u32(object + 76u) + (uint32)(delta[1] / 16));
    w_u32(object + 80u, r_u32(object + 80u) + (uint32)(delta[2] / 32) - (uint32)(delta[0] / 8));
    for (i = 0u; i < 3u; ++i)
        coordinate[i] = r_u32(object + 72u + i * 4u);
    for (i = 0u; i < 3u; ++i)
        w_u32(object + 36u + i * 4u, coordinate[i]);
    if (r_s8(object + 8u) >= 0)
        return 0u;
    phase = r_u8(object + 9u);
    tick = r_u32(0x80065310u);
    if (((tick - phase) & 3u) != 0u)
        return 0u;
    parent = sub_8001D5A0(object);
    for (i = 0u; i < 3u; ++i)
    {
        weapon = r_u32(parent + 272u + i * 4u);
        object_kind = r_s8(object + 8u);
        weapon_kind = r_s8(weapon + 8u);
        if (weapon_kind != -object_kind)
            continue;
        callback = r_u32(weapon + 100u);
        if (callback != 0u && v8_native_terrain_call3(callback, weapon, 15u, object) != 0u)
            continue;
        weapon = r_u32(parent + 272u + i * 4u);
        count = r_u16(weapon + 12u);
        if (count < 99u)
            w_u16(weapon + 12u, count + 1u);
    }
    count = (r_u16(object + 12u) - 1u) & 0xFFFFu;
    w_u16(object + 12u, count);
    if (count != 0u)
        return 0u;
    voice = sub_8004410C();
    matrix = sub_8001D624(object);
    sub_8004483C(voice, r_u32(0x800658FCu), 40u, matrix + 20u);
    sub_8001D564(object);
    sub_800204DC(object);
    return 0xFFFFFFFFu;
}

uint32 sub_80020778(uint32 object)
{
    uint32 flags;
    FUNCTION_MARKER(0x80020778, "SLUS_005.10");
    flags = r_u32(object);
    if ((flags & 0x80) == 0)
        return 0;
    w_u32(object, flags & ~0x80u);
    return sub_8001FE8C(0x80065A60, object);
}

uint32 sub_8003C538(uint32 object, uint32 value)
{
    uint32 voice, matrix, descriptor, coordinate[3], i, flags;
    FUNCTION_MARKER(0x8003C538u, "SLUS_005.10");
    if ((r_u32(object) & 0x10000u) == 0u)
        return 1u;
    if (value <= 0x80000000u && sub_8003C288(object, r_u32(object + 128u)) == 0u)
        return 0u;
    voice = sub_8004410C();
    matrix = sub_8001D624(object);
    sub_8004483C(voice, r_u32(0x800658FCu), 44u, matrix + 20u);
    flags = r_u32(object);
    descriptor = r_u32(object + 128u);
    w_u32(object, flags & ~0x10000u);
    for (i = 0u; i < 3u; ++i)
        coordinate[i] = r_u32(descriptor + 4u + i * 4u);
    for (i = 0u; i < 3u; ++i)
        w_u32(object + 72u + i * 4u, coordinate[i]);
    for (i = 0u; i < 3u; ++i)
        coordinate[i] = r_u32(object + 72u + i * 4u);
    for (i = 0u; i < 3u; ++i)
        w_u32(object + 36u + i * 4u, coordinate[i]);
    sub_80020778(object);
    return 0u;
}

uint32 sub_8002CB7C(uint32 weapon)
{
    uint32 object, slot;
    FUNCTION_MARKER(0x8002CB7Cu, "SLUS_005.10");
    object = sub_8001D5A0(weapon);
    if (object == 0u)
        return 0u;
    for (slot = 0u; slot < 3u; ++slot)
        if (r_u32(object + 272u + slot * 4u) == weapon)
            return sub_8002CA94(object, slot);
    return 0u;
}

sint16 *sub_80016B08(const sint32 *vector, sint16 *normal)
{
    sint32 length, shift, divisor, dividend, quotient;
    uint32 i;
    FUNCTION_MARKER(0x80016B08u, "SLUS_005.10");
    length = (sint32)load_sound_length(vector);
    if (length == 0)
    {
        normal[2] = normal[1] = normal[0] = 0;
        return normal;
    }
    xport_gte_write_data(30u, (uint32)length);
    shift = (sint32)xport_gte_read_data(31u) - 1;
    if (shift > 12)
        shift = 12;
    divisor = length >> ((12u - (uint32)shift) & 31u);
    for (i = 0u; i < 3u; ++i)
    {
        dividend = (sint32)((uint32)vector[i] << ((uint32)shift & 31u));
        if (divisor == 0)
            quotient = dividend < 0 ? 1 : -1;
        else if (dividend == (sint32)0x80000000u && divisor == -1)
            quotient = dividend;
        else
            quotient = dividend / divisor;
        normal[i] = (sint16)quotient;
    }
    return normal;
}

sint16 *sub_80016BD8(sint16 *normal, uint32 first, uint32 second)
{
    sint32 vector[3];
    uint32 i, first_word, second_word;
    FUNCTION_MARKER(0x80016BD8, "SLUS_005.10");
    for (i = 0; i < 3; ++i)
    {
        second_word = r_u32(second + i * 4);
        first_word = r_u32(first + i * 4);
        vector[i] = (sint32)(second_word - first_word);
    }
    return sub_80016B08(vector, normal);
}

uint32 sub_8003565C(uint32 weapon, uint32 mode, uint32 value)
{
    uint32 target, projectile, count, used, random, vehicle, other, i, position_x, position_z, sum = 0;
    sint32 local[3], angle, speed, velocity;
    sint16 normal[3];
    FUNCTION_MARKER(0x8003565C, "SLUS_005.10");
    if (mode >= 15)
        return 0;
    target = r_u32(0x80010700 + mode * 4);
    switch (target)
    {
        case 0x800356A4:
            sub_8003C538(weapon, value);
            return 0;
        case 0x800356B4:
            return 5;
        case 0x8003598C:
            return 0x8015;
        case 0x80035994:
            w_u16(weapon + 12, 6);
            w_u8(weapon + 8, 5);
            return 0;
        case 0x800356BC:
            sub_800354E0(weapon, value, 15, 0x80034CEC);
            count = (r_u16(weapon + 12) - 1) & 0xFFFF;
            w_u16(weapon + 12, count);
            if (count == 0)
                sub_8002CB7C(weapon);
            return 60;
        case 0x800356FC:
            used = value & 0xFFF;
            if (used != 306 && used != 308)
                return 0;
            if (r_u16(weapon + 12) < 2)
                return 0xFFFFFFFF;
            vehicle = sub_8001D5A0(weapon);
            projectile = sub_800354E0(weapon, vehicle, used == 306 ? 28 : 24, used == 306 ? 0x8003502C : 0x800352AC);
            count = sub_80016A20(r_u32(projectile + 92) + 16);
            target = r_u32(projectile);
            w_u32(projectile + 84, count);
            w_u8(projectile + 4, 3);
            w_u32(projectile, target | 0x1000000);
            if (used == 308)
            {
                used = r_u16(weapon + 12);
                if (used >= 6)
                    used = 6;
                w_u16(projectile + 12, used);
            }
            else
                used = 2;
            count = (r_u16(weapon + 12) - used) & 0xFFFF;
            w_u16(weapon + 12, count);
            if (count == 0)
                sub_8002CB7C(weapon);
            return 120;
        case 0x80035830:
            vehicle = value;
            random = sub_80017160();
            if ((random & 0x3FF) == 0)
                return 1;
            if ((random & 0xFF) == 0)
            {
                position_x = r_u32(vehicle + 36);
                position_z = r_u32(vehicle + 44);
                if ((sub_800244C4(position_x, position_z) & 0xFF) == 128)
                    return 1;
            }
            if ((random & 15) != 0)
                return 0;
            other = r_u32(vehicle + 228);
            v8_native_inverse_transform(vehicle + 16, other + 36, local);
            if (local[2] >= 0 || local[2] <= -614400)
                return 0;
            angle = (sint32)((uint32)ratan2(local[0], local[2]) << 20) >> 20;
            if (angle < 0)
                angle = -angle;
            if (angle < 1707)
                return 0;
            sub_80016BD8(normal, other + 36, vehicle + 36);
            for (i = 0; i < 3; ++i)
            {
                velocity = r_s32(other + 128 + i * 4);
                sum += (uint32)(velocity / 128) * (uint32)normal[i];
            }
            speed = ((sint32)sum / 4096) * 60;
            return -local[2] < speed;
        case 0x800359A4:
            return 0;
        default:
            V8_DEBUG_FPRINTF(stderr, "Unsupported weapon3565C table target %08X\n", target);
            abort();
    }
}

uint32 sub_80020744(uint32 object)
{
    FUNCTION_MARKER(0x80020744u, "SLUS_005.10");
    w_u32(object, r_u32(object) | 0x80u);
    return sub_8001FE50(0x80065A60u, object);
}

uint32 sub_8002CBE8(uint32 object, uint32 weapon)
{
    uint32 slot = 0u, selected, result, raw_type;
    sint32 existing_type, incoming_type, health;
    FUNCTION_MARKER(0x8002CBE8u, "SLUS_005.10");
    w_u16(weapon + 6u, 0u);
    sub_8001D4F0(object, weapon);
    if (r_u32(object + 272u) != 0u)
    {
        while (slot < 3u)
        {
            existing_type = r_s8(r_u32(object + 272u + slot * 4u) + 8u);
            incoming_type = r_s8(weapon + 8u);
            raw_type = r_u8(weapon + 8u);
            if (existing_type == incoming_type)
            {
                result = 0u - raw_type;
                w_u8(weapon + 8u, result);
                return result;
            }
            ++slot;
            if (r_u32(object + 272u + slot * 4u) == 0u)
                break;
        }
    }
    if (slot == 3u)
    {
        health = r_s16(object + 6u);
        selected = r_u8(object + 179u);
        if (health > 0 && r_s8(r_u32(object + 272u + selected * 4u) + 8u) == 6)
            selected = selected != 0u ? selected - 1u : 2u;
        sub_8002C99C(object, selected);
        slot = selected;
    }
    result = object + 4u * (slot + 9u);
    w_u32(result + 236u, weapon);
    return result;
}

uint32 sub_8003EE88(uint32 object, uint32 mode, uint32 ticks)
{
    uint32 distance, factor, channel[3], progress, step;
    sint32 product, color;
    uint32 i;
    FUNCTION_MARKER(0x8003EE88u, "SLUS_005.10");
    if (mode != 0u || ticks == 0u)
        return 0u;
    distance = r_u32(object + 44u) - 128u;
    if ((sint32)distance < 0)
        distance = 0u - distance;
    factor = 128u - distance;
    for (i = 3u; i != 0u; --i)
    {
        product = (sint32)(factor * r_u8(object + 35u + i));
        color = (sint32)((uint32)r_u8(0x80065983u + i) + (uint32)(product / 128));
        channel[i - 1u] = color < 255 ? (uint32)color : 255u;
    }
    w_u32(0x80065984u, (channel[2] << 16) | (channel[1] << 8) | channel[0]);
    step = r_u8(object + 39u);
    progress = r_u32(object + 44u);
    progress += step * ticks;
    w_u32(object + 44u, progress);
    if ((sint32)progress < 256)
        return 0u;
    sub_800205F8(object);
    return 0xFFFFFFFFu;
}

static uint32 create_color_effect(uint32 position, const sint32 *host_position, uint32 color)
{
    uint32 effect;
    if (r_u32(0x80065314u) != 0u)
        return 0u;
    if ((host_position != NULL ? v8_native_1DB54_host(host_position, 0) : sub_8001DB54(position, 0)) == 0)
        return 0;
    effect = sub_8001D470(128u);
    w_u32(effect, 160u);
    w_u32(effect + 44u, 128u);
    w_u32(effect + 36u, color);
    w_u32(effect + 100u, 0x8003EE88u);
    sub_800202F4(effect);
    return effect;
}

uint32 sub_8003FEA8(uint32 position, uint32 color)
{
    FUNCTION_MARKER(0x8003FEA8, "SLUS_005.10");
    return create_color_effect(position, NULL, color);
}

uint32 v8_native_3FEA8_host(const sint32 *position, uint32 color)
{
    return create_color_effect(0, position, color);
}

uint32 sub_8003C61C(uint32 object, uint32 mode, uint32 value)
{
    uint32 vehicle, asset, kind, target, callback = 0, key = 0, weapon, descriptor, respawn;
    uint32 voice, sample, i, flags;
    uint32 pickup_health, descriptor_rotation, pickup_position, vehicle_position;
    sint32 special, descriptor_angle;
    sint32 model = -1, current, capacity, grant, remaining;
    FUNCTION_MARKER(0x8003C61C, "SLUS_005.10");
    if (mode == 0)
    {
        w_u16(object + 66, r_u16(object + 66) + 68);
        if (value != 0)
            sub_8001D708(object);
        return 0;
    }
    if (mode == 1)
    {
        asset = r_u32(object + 88);
        flags = r_u32(object);
        capacity = (sint32)r_u32(object + 108);
        w_u32(0x80065BB8, asset);
        w_u8(object + 4, 3);
        w_u32(object, (flags | 0x380) & ~8);
        if (capacity == 0)
            w_u32(object + 108, 2048000);
        if (r_u16(object + 10) == 13)
            w_u16(object + 10, r_u16(0x8005EC84 + sub_8003CE24(r_u32(object), 13) * 2));
        return 0;
    }
    if (mode == 2)
    {
        if (r_u8(object + 4) == 3)
        {
            sub_8003FD24(object + 72, 23);
            sub_800205F8(object);
        }
        else
            w_u32(object, r_u32(object) & ~0x8000);
        return 0xFFFFFFFF;
    }
    if (mode != 3)
        return 0;
    vehicle = r_u32(value);
    kind = r_u8(vehicle + 4);
    if (kind != 2)
        return kind == 7;
    special = r_s8(object + 8);
    asset = r_u32(0x800737DC);
    kind = special != 0 && r_s16(vehicle + 6) > 0 ? 14 : r_u16(object + 10);
    if (kind >= 15)
        return 0;
    target = r_u32(0x80010AD0 + kind * 4);
    switch (target)
    {
        case 0x8003C6FC:
            if (r_u8(vehicle + 208) == 12)
            {
                current = r_u16(vehicle + 12);
                capacity = r_u16(vehicle + 14);
                current += 375;
                w_u16(vehicle + 12, current < capacity ? current : capacity);
            }
            else
            {
                remaining = 500;
                for (i = 0; i < 2; ++i)
                {
                    descriptor = r_u32(vehicle + 236 + i * 4);
                    capacity = r_u16(vehicle + 12);
                    current = r_u16(descriptor + 12);
                    capacity -= current;
                    grant = capacity < remaining ? capacity : remaining;
                    w_u16(descriptor + 12, current + grant);
                    remaining -= grant;
                }
                descriptor = r_u32(vehicle + 244);
                current = r_u16(descriptor + 12) + remaining;
                capacity = r_u16(vehicle + 12);
                w_u16(descriptor + 12, current < capacity ? current : capacity);
            }
            sample = 39;
            break;
        case 0x8003C7CC:
            w_u16(vehicle + 284, 900);
            sample = 38;
            break;
        case 0x8003C7D8:
            w_u16(vehicle + 288, 900);
            sample = 38;
            break;
        case 0x8003C7E4:
            w_u16(vehicle + 286, 900);
            sample = 38;
            break;
        case 0x8003C86C:
            callback = 0x8003302C;
            model = 17;
            key = 0x8012;
            goto equip;
        case 0x8003C880:
            callback = 0x80031FA0;
            model = 0;
            key = 0x8011;
            goto equip;
        case 0x8003C894:
            callback = 0x800336FC;
            model = 7;
            key = 0x8013;
            goto equip;
        case 0x8003C8A8:
            callback = 0x80034920;
            model = 10;
            key = 0x8014;
            goto equip;
        case 0x8003C8BC:
            callback = 0x8003565C;
            model = 13;
            key = 0x8015;
            goto equip;
        case 0x8003C8D0:
            descriptor = sub_8001B038(vehicle, 0x801F);
            key = 0x801F;
            kind = r_u8(vehicle + 208);
            asset = r_u32(vehicle + 88);
            callback = sub_8003D1E8(kind);
            model = descriptor != 0 && callback != 0 ? r_s16(descriptor + 26) : -1;
            goto equip;
        case 0x8003CB3C:
            return 0;
        default:
            /* TODO Translate an unknown changed jump-table destination */
            V8_DEBUG_FPRINTF(stderr, "Missing pickup jump target %08X\n", target);
            abort();
            return 0;
    }
    voice = sub_8004410C();
    sub_8004483C(voice, r_u32(0x800658FC), sample, object + 36);
    if (r_s16(vehicle + 6) == -1)
        sub_8003FEA8(vehicle + 36, 0x08404040);
    sub_800205F8(object);
    respawn = sub_8001FFD4(0x80065A50, r_s16(object + 6));
    if (respawn != 0)
    {
        sub_80020890(respawn, 600);
        w_u32(0x80065AAC, r_u32(0x80065AAC) - 1);
    }
    return 0xFFFFFFFE;
equip:
    if (model >= 0)
    {
        voice = sub_8004410C();
        sub_8004483C(voice, r_u32(0x800658FC), 37, object + 36);
        if (r_s16(vehicle + 6) == -1)
            sub_8003FEA8(vehicle + 36, 0x08404040);
        weapon = sub_8001AC44(asset, model, 132, 8);
        w_u32(weapon, 0x10000);
        w_u32(weapon + 100, callback);
        if (callback != 0)
            v8_native_terrain_call3(callback, weapon, 1, 0);
        w_u16(weapon + 14, r_u16(weapon + 12));
        pickup_health = r_u16(object + 12);
        if (pickup_health != 0)
            w_u16(weapon + 12, pickup_health);
        descriptor = sub_8001B038(vehicle, key);
        w_u32(weapon + 128, descriptor);
        descriptor_rotation = r_u32(descriptor + 16);
        descriptor_angle = r_s16(descriptor + 20);
        w_u32(weapon + 64, descriptor_rotation);
        w_u16(weapon + 68, descriptor_angle);
        for (i = 0; i < 3; ++i)
        {
            pickup_position = r_u32(object + 72 + i * 4);
            vehicle_position = r_u32(vehicle + 72 + i * 4);
            w_u32(weapon + 72 + i * 4, pickup_position - vehicle_position);
        }
        sub_8001D708(weapon);
        sub_80020744(weapon);
        sub_8002CBE8(vehicle, weapon);
    }
    sub_800205F8(object);
    respawn = sub_8001FFD4(0x80065A50, r_s16(object + 6));
    if (respawn != 0)
    {
        sub_80020890(respawn, 600);
        w_u32(0x80065A10, r_u32(0x80065A10) - 1);
    }
    return 0xFFFFFFFE;
}

static uint32 sub_801016AC(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    uint32 target, result, child, x, y, z, velocity, velocity_y, velocity_z;
    FUNCTION_MARKER(0x000016AC, "SKIRESRT.DLL");
    if (mode >= 9)
        return 0;
    target = r_u32(module + 0x118 + mode * 4) - module;
    if (target == 0x19B4)
        return 0;
    if (target == 0x194C)
    {
        result = r_u8(object + 9) & 7;
        child = r_u32(object) | 128;
        velocity = r_u32(object + 84);
        w_u8(object + 8, result);
        w_u32(object, child);
        w_u32(object + 84, (sint32)velocity > 0x40000 ? velocity : 0x40000);
        result = sub_8004410C();
        child = r_u32(object + 88);
        w_u8(object + 5, result);
        (void)sub_80044484((sint8)result, r_u32(child + 8), 3, 0);
        return 0;
    }
    if (target == 0x16F8)
    {
        result = r_u8(object + 8) - 1;
        w_u8(object + 8, result);
        if ((sint8)result == -1)
        {
            MATRIX local;
            SVECTOR angles;
            uint32 parent = r_u32(object + 56), descriptor, speed, particle, j;
            sint32 product;
            speed = (sub_80017160() >> 7) + 4096;
            descriptor = sub_8001B038(parent, 0x8000);
            (void)sub_8001B07C(&local, descriptor);
            CompMatrixLV((MATRIX *)psx_addr(parent + 16, sizeof(MATRIX)), &local, &local);
            particle = sub_8001AC44(r_u32(0x800737D8), 32, 160, 8);
            w_u32(particle, r_u32(particle) | 0x410);
            for (j = 0; j < 3; ++j)
            {
                product = local.m[j][2] * (sint32)speed;
                w_u32(particle + 136 + j * 4, product / 4096);
            }
            angles.vx = 0;
            angles.vy = 0;
            angles.vz = sub_80017160();
            RotMatrixYXZ(&angles, (MATRIX *)psx_addr(particle + 16, sizeof(MATRIX)));
            x = local.t[0];
            y = local.t[1];
            z = local.t[2];
            w_u32(particle + 36, x);
            w_u32(particle + 40, y);
            w_u32(particle + 44, z);
            w_u32(particle + 100, 0x8004042C);
            (void)sub_8001D4F0(object, particle);
            w_u8(object + 8, 8);
        }
        child = r_u32(r_u32(object + 56) + 52);
        while (child != 0)
        {
            x = r_u32(child + 36);
            velocity = r_u32(child + 136);
            y = r_u32(child + 40);
            velocity_y = r_u32(child + 140);
            z = r_u32(child + 44);
            velocity_z = r_u32(child + 144);
            w_u32(child + 36, x + velocity);
            w_u32(child + 40, y + velocity_y);
            w_u32(child + 44, z + velocity_z);
            velocity_z = r_u32(child + 144);
            w_u32(child + 136, velocity - (uint32)((sint32)velocity / 64));
            y = r_u32(child + 140);
            w_u32(child + 144, velocity_z - (uint32)((sint32)velocity_z / 64));
            w_u32(child + 140, y + 56);
            child = r_u32(child + 52);
        }
        if (value == 0)
            return 0;
        result = sub_800449BC(object + 36);
        sub_80044574(r_s8(object + 5), result, result);
        return 0;
    }
    if (target == 0x1908 || target == 0x191C)
    {
        if (target == 0x1908)
        {
            result = sub_8002239C(object, value);
        }
        else
            result = sub_80022320(object, value);
        if (result == 0)
            return 0;
        result = sub_80020778(object);
        child = r_s8(object + 5);
        (void)sub_800441C8(child, result);
        w_u8(object + 5, 0);
        return 0;
    }
    if (target == 0x19A8)
    {
        child = r_s8(object + 5);
        (void)sub_800441C8(child, module + target);
        return 0;
    }
    V8_DEBUG_FPRINTF(stderr, "Unsupported SkiResrt16AC dispatch offset=%08X mode=%u\n", target, mode);
    abort();
}

static uint32 sub_80101284(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    uint32 target, result;
    FUNCTION_MARKER(0x00001284, "SKIRESRT.DLL");
    if (mode - 1 >= 8)
        return 0;
    target = r_u32(module + 0xD0 + (mode - 1) * 4) - module;
    if (target == 0x137C)
        return 0;
    if (target == 0x1344)
        return 132;
    if (target == 0x1330)
    {
        w_u32(object, r_u32(object) & ~32);
        return 0;
    }
    if (target == 0x134C)
    {
        uint32 flags, occupied;
        result = r_u32(0x800659FC);
        flags = r_u32(object);
        occupied = r_u32(result + 152) != 0;
        w_u32(object, flags | 0x108);
        w_u32(result + 152 + occupied * 4, object);
        w_u16(object + 66, occupied << 11);
        return 0;
    }
    if (target == 0x131C)
    {
        (void)sub_80022320(object, value);
        return 0;
    }
    if (target == 0x12BC)
    {
        uint32 kind, replacement;
        result = r_u32(value);
        kind = r_u8(result + 4);
        if (kind == 3)
        {
            replacement = r_u32(object + 128);
            if (replacement != 0)
            {
                w_u32(value, replacement);
                target = r_u32(result + 100);
                if (target != 0)
                    (void)v8_native_terrain_call3(target, result, 3, value);
                return 1;
            }
        }
        (void)sub_8002239C(object, value);
        return 0;
    }
    V8_DEBUG_FPRINTF(stderr, "Unsupported SkiResrt1284 dispatch offset=%08X mode=%u\n", target, mode);
    abort();
}

static uint32 sub_80100974(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    uint32 target, result;
    FUNCTION_MARKER(0x00000974, "SKIRESRT.DLL");
    if (mode >= 18)
        return 0;
    target = r_u32(module + 0x78 + mode * 4);
    if (target == module + 0xB2C)
    {
        load_ski_cables(object);
        return 0;
    }
    if (target == module + 0x1020)
        return 0;
    if (target == module + 0xE5C)
    {
        (void)sub_80022120(object);
        return 0;
    }
    if (target == module + 0x1000)
    {
        sub_80045088(r_u32(object + 140));
        sub_80045088(r_u32(object + 144));
        (void)sub_8001FDE8(object + 128);
        return 0;
    }
    if (target == module + 0x9D0)
    {
        uint32 countdown = r_u16(object + 162), phase, sled, table, i, changed = value;
        uint32 second_volume;
        if (countdown != 0)
        {
            countdown = (countdown - 1) & 0xFFFF;
            w_u16(object + 162, countdown);
            if (countdown != 0)
                return 0;
            result = sub_8004410C();
            sled = r_u32(object + 152);
            w_u8(object + 5, result);
            table = r_u32(r_u32(sled + 88) + 8);
            (void)sub_800443C8((sint8)result, table, 0, 0, result << 24);
            return 0;
        }
        phase = r_u16(object + 160) + 32;
        w_u16(object + 160, phase);
        if ((phase & 0x7FFF) == 0)
        {
            for (i = 0; i < 2; ++i)
            {
                sled = r_u32(object + 152 + 4 * i);
                w_u16(sled + 10, r_u16(sled + 10) | 0x2C);
                (void)sub_8001BDDC(r_u32(sled + 48), sled);
                sled = r_u32(object + 152 + 4 * i);
                table = r_u32(sled + 88);
                w_u16(sled + 10, 0x2C);
                result = sub_8001BDA0(table, 0x2C, i);
                w_u32(r_u32(object + 152 + 4 * i) + 48, result);
            }
            result = r_s8(object + 5);
            w_u16(object + 162, 1200);
            sub_800441C8(result, 1200);
            w_u8(object + 5, 0);
            changed = 1;
        }
        if (changed != 0)
        {
            sub_801005E0(r_u32(object + 152), r_s16(object + 160));
            sub_801005E0(r_u32(object + 156), (sint16)(r_u16(object + 160) + 0x8000));
            result = sub_800446DC(r_u32(object + 152) + 72);
            second_volume = sub_800446DC(r_u32(object + 156) + 72);
            result += second_volume;
            sub_80044574(r_s8(object + 5), result, second_volume);
        }
        return 0;
    }
    if (target == module + 0xE6C)
    {
        uint32 head = r_u32(object + 128), tail = r_u32(object + 136);
        uint32 first = r_u32(head + 8), last = r_u32(tail + 8);
        uint32 origin = r_u32(first + 80), end = r_u32(last + 80);
        uint32 next = r_u32(head), count = 0, i, packet, sled, flags;
        sint32 span = (sint32)(end - origin) / 256;
        while (next != 0)
        {
            uint32 point = r_u32(head + 8);
            uint32 delta = r_u32(point + 80) - origin;
            w_u32(head + 12, load_sound_divide((sint32)(delta * 112), span));
            head = next;
            next = r_u32(head);
            ++count;
        }
        count <<= 1;
        packet = sub_8001178C(16, count);
        w_u32(object + 140, packet);
        packet = sub_8001178C(16, count);
        w_u32(object + 144, packet);
        for (i = 0; (sint32)i < (sint32)count; ++i)
        {
            packet = r_u32(object + 140) + i * 16;
            w_u8(packet + 3, 3);
            packet = r_u32(object + 140) + i * 16;
            w_u8(packet + 7, 0x40);
            packet = r_u32(object + 144) + i * 16;
            w_u8(packet + 3, 3);
            packet = r_u32(object + 144) + i * 16;
            w_u8(packet + 7, 0x40);
        }
        sled = r_u32(object + 152);
        flags = r_u32(object);
        w_u16(object + 162, 1200);
        w_u32(object, flags | 0x80);
        sub_801005E0(sled, 0);
        sub_801005E0(r_u32(object + 156), 0xFFFF8000);
        result = sub_8001FFD4(0x80065A50, 256);
        result = sub_8003D080(0x7F000000, result, result);
        w_u32(0x80065A10, result != 0);
        (void)sub_80023D00();
        (void)sub_80020890(object, 240);
        return 0;
    }
    if (target == module + 0xFC0)
    {
        (void)sub_80023D00();
        (void)sub_80020890(object, 240);
        return 0;
    }
    if (target == module + 0xFDC)
    {
        result = sub_8001D470(164);
        w_u32(result + 128, result + 132);
        w_u32(result + 132, 0);
        w_u32(result + 136, result + 128);
        return result;
    }
    V8_DEBUG_FPRINTF(stderr, "Unsupported SkiResrt callback974 branch %08X mode %u object %08X value %08X\n", target - module, mode, object, value);
    abort();
}

static uint32 sub_8010016C(uint32 object, uint32 mode, uint32 value)
{
    uint32 child, index, asset, kind, model, random, allocation;
    uint32 x, y, z, old_x, old_y, old_z, dx, dy, dz;
    sint16 coefficient_x, coefficient_y, coefficient_z;
    FUNCTION_MARKER(0x0000016C, "SKIRESRT.DLL");
    if (mode == 1)
    {
        if (r_s8(0x80065319) >= 3)
        {
            sub_80045088(object);
            return 0xFFFFFFFF;
        }
        w_u32(object, r_u32(object) | 0xA0);
        for (index = 0; index < 64; ++index)
        {
            asset = r_u32(object + 88);
            kind = r_u16(object + 10);
            child = sub_8001AC44(asset, kind, 128, 0);
            w_u32(child, r_u32(child) | 0x410);
            random = sub_80017160() << 17;
            w_u32(child + 72, (sint32)random >> 13);
            random = sub_80017160() << 17;
            w_u32(child + 76, (sint32)random >> 13);
            random = sub_80017160() << 17;
            w_u32(child + 80, (sint32)random >> 13);
            random = sub_80017160();
            model = r_u32(child + 48);
            w_u16(child + 68, random);
            w_u16(model + 40, 64);
            sub_8001D708(child);
            sub_8001D4F0(object, child);
        }
        return 0;
    }
    if (mode == 7)
    {
        allocation = sub_8001D470(128);
        w_u32(allocation + 88, object);
        w_u16(allocation + 10, value);
        return allocation;
    }
    if (mode != 0 || value == 0)
        return 0;
    child = r_u32(object + 56);
    coefficient_x = r_s16(0x8006F6E4);
    x = r_u32(0x8006F6F4);
    coefficient_y = r_s16(0x8006F6EA);
    y = r_u32(0x8006F6F8);
    coefficient_z = r_s16(0x8006F6F0);
    z = r_u32(0x8006F6FC);
    old_x = r_u32(object + 36);
    old_y = r_u32(object + 40);
    old_z = r_u32(object + 44);
    x += (uint32)coefficient_x << 6;
    y += (uint32)coefficient_y << 6;
    z += (uint32)coefficient_z << 6;
    w_u32(object + 36, x);
    dx = old_x - x;
    dy = old_y - y + value * 762;
    dz = old_z - z;
    w_u32(object + 40, y);
    w_u32(object + 44, z);
    while (child != 0)
    {
        x = r_u32(child + 36);
        y = r_u32(child + 40);
        z = r_u32(child + 44);
        x = ((x + dx + 0x20000) & 0x3FFFF) - 0x20000;
        y = ((y + dy + 0x20000) & 0x3FFFF) - 0x20000;
        z = ((z + dz + 0x20000) & 0x3FFFF) - 0x20000;
        w_u32(child + 36, x);
        w_u32(child + 40, y);
        w_u32(child + 44, z);
        child = r_u32(child + 52);
    }
    return 0;
}

static uint32 sub_80101424(uint32 object, uint32 mode)
{
    FUNCTION_MARKER(0x00001424, "SKIRESRT.DLL");
    if (mode == 1)
    {
        sub_80101390(object);
        w_u32(object + 100, 0x800223DC);
    }
    return 0;
}

static uint32 sub_80101EFC(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    uint32 controller, asset, kind, child, flags, attribute, x, y, z, product;
    sint32 denominator, speed;
    FUNCTION_MARKER(0x00001EFC, "SKIRESRT.DLL");
    if (mode == 1)
    {
        w_u32(object, r_u32(object) | 0x22);
        return 0;
    }
    if (mode != 9 || value != (uint32)r_s16(object + 6))
        return 0;
    controller = r_u32(0x800659FC);
    if (r_s32(controller + 148) >= 24)
        return 0;
    asset = r_u32(object + 88);
    kind = r_u16(object + 10);
    child = sub_8001AC44(asset, kind, 152, 0);
    sub_8001DC1C(child);
    product = r_u32(child + 84) * 2364;
    w_u32(child + 84, (sint32)product / 4096);
    w_u16(child + 6, 1000);
    w_u8(child + 9, sub_80017160());
    flags = r_u32(child) | 0x180;
    attribute = r_u16(object + 14);
    w_u16(child + 12, attribute);
    w_u32(child, flags);
    x = r_u32(object + 72);
    y = r_u32(object + 76);
    z = r_u32(object + 80);
    w_u32(child + 72, x);
    w_u32(child + 76, y);
    w_u32(child + 80, z);
    product = r_u32(child + 84);
    w_u32(child + 100, module + 0x1A94);
    w_u32(child + 132, 0xFFFFF415);
    product *= 12867;
    denominator = (sint32)product / 4096;
    speed = denominator == 0 ? -1 : 0x1000000 / denominator;
    w_u16(child + 148, speed);
    sub_8001D708(child);
    sub_800202F4(child);
    controller = r_u32(0x800659FC);
    w_u32(controller + 148, r_u32(controller + 148) + 1);
    return 0;
}

uint32 v8_native_terrain_call3(uint32 callback, uint32 object, uint32 mode, uint32 value)
{
    uint32 level_result;
    switch (callback)
    {
        case 0x800222A8u:
            return sub_800222A8(object, mode);
        case 0x80022CB0u:
            return sub_80022CB0(object, mode);
        case 0x8002A40Cu:
            return sub_8002A40C(object, mode, value);
        case 0x8002A430u:
            return sub_8002A430(object, mode, value);
        case 0x8002A454u:
            return sub_8002A454(object, mode, value);
        case 0x8002A478u:
            return sub_8002A478(object, mode, value);
        case 0x8002A49Cu:
            return sub_8002A49C(object, mode, value);
        case 0x8002A4C0u:
            return sub_8002A4C0(object, mode, value);
        case 0x8002A508u:
            return sub_8002A508(object, mode, value);
        case 0x8002A52Cu:
            return sub_8002A52C(object, mode, value);
        case 0x8002A550u:
            return sub_8002A550(object, mode, value);
        case 0x8002A574u:
            return sub_8002A574(object, mode, value);
        case 0x8003277Cu:
            return sub_8003277C(object, mode, value);
        case 0x8003502Cu:
            return sub_8003502C(object, mode, value);
        case 0x800352ACu:
            return sub_800352AC(object, mode, value);
        case 0x80035CF8u:
            return sub_80035CF8(object, mode, value);
        case 0x8003607Cu:
            return sub_8003607C(object, mode, value);
        case 0x80036910u:
            return sub_80036910(object, mode, value);
        case 0x80036D48u:
            return sub_80036D48(object, mode, value);
        case 0x8003733Cu:
            return v8_native_homing_particle_callback(object, mode, value);
        case 0x800378D0u:
            return sub_800378D0(object, mode, value);
        case 0x80037D34u:
            return sub_80037D34(object, mode, value);
        case 0x8003880Cu:
            return sub_8003880C(object, mode, value);
        case 0x80038FC0u:
            return sub_80038FC0(object, mode, value);
        case 0x80039D14u:
            return sub_80039D14(object, mode, value);
        case 0x8003A084u:
            if (mode != 0u)
                return sub_8003A084(object, mode, value, 0u);
            break;
        case 0x8003A56Cu:
            return sub_8003A56C(object, mode, value);
        case 0x8003AB64u:
            return sub_8003AB64(object, mode, value);
        case 0x8003B3C8u:
            return sub_8003B3C8(object, mode, value);
        case 0x8003BEA8u:
            return sub_8003BEA8(object, mode, value);
        case 0x8003E8A0u:
            return sub_8003E8A0(object, mode, value);
        case 0x800403C0u:
            return sub_800403C0(object, mode);
        default:
            break;
    }
    if (v8_native_try_level_callback(callback, object, mode, value, &level_result))
        return level_result;
    /* these branches never observe the extra native carrier */
    if (callback == 0x8002B98Cu && mode != 0u)
        return sub_8002B98C(object, mode, value, 0u);
    if (callback == 0x8002BDD0u && mode != 0u)
        return sub_8002BDD0(object, mode, value, 0u);
    if (callback == 0x80030F34u && mode != 1u)
        return sub_80030F34(object, mode, value, 0u);
    if (callback == 0x8003E80Cu)
        return (uint32)sub_8003E80C(object, mode);
    if (callback == 0x8003EAB0u)
        return sub_8003EAB0(object, mode, value);
    if (callback == 0x8002BFB8u)
        return sub_8002BFB8(object, mode);
    if (callback == 0x8002C210u)
        return sub_8002C210(object, mode);
    if (callback == 0x80031AFCu)
        return sub_80031AFC(object, mode);
    if (callback == 0x80031BBCu)
        return sub_80031BBC(object, mode, value);
    if (callback == 0x800321C0u)
        return sub_800321C0(object, mode, value);
    if (callback == 0x80032AA4u)
        return sub_80032AA4(object, mode, value);
    if (callback == 0x80032C60u)
        return sub_80032C60(object, mode);
    if (callback == 0x80033290u)
        return sub_80033290(object, mode, value);
    if (callback == 0x80033C74u)
        return sub_80033C74(object, mode);
    if (callback == 0x8003403Cu)
        return sub_8003403C(object, mode, value);
    if (callback == 0x80034CECu)
        return sub_80034CEC(object, mode, value);
    if (callback == 0x80034E70u)
        return sub_80034E70(object, mode);
    if (callback == 0x80034EF8u)
        return sub_80034EF8(object, mode);
    if (callback == 0x800359C0u)
        return sub_800359C0(object, mode, value);
    if (callback == 0x800363E0u)
        return sub_800363E0(object, mode, value);
    if (callback == 0x80036AD8u)
        return sub_80036AD8(object, mode, value);
    if (callback == 0x800372B0u)
        return sub_800372B0(object, mode);
    if (callback == 0x80037B94u)
        return sub_80037B94(object, mode, value);
    if (callback == 0x800380C8u)
        return sub_800380C8(object, mode);
    if (callback == 0x8003828Cu)
        return sub_8003828C(object, mode);
    if (callback == 0x80038324u)
        return sub_80038324(object, mode, value);
    if (callback == 0x8003846Cu)
        return sub_8003846C(object, mode);
    if (callback == 0x80038A0Cu)
        return sub_80038A0C(object, mode, value);
    if (callback == 0x80038CF8u)
        return sub_80038CF8(object, mode);
    if (callback == 0x80038D18u)
        return sub_80038D18(object, mode, value);
    if (callback == 0x80039274u)
        return sub_80039274(object, mode);
    if (callback == 0x8003935Cu)
        return sub_8003935C(object, mode, value);
    if (callback == 0x80039458u)
        return sub_80039458(object, mode, value);
    if (callback == 0x8003959Cu)
        return sub_8003959C(object, mode, value);
    if (callback == 0x8003A9DCu)
        return sub_8003A9DC(object, mode, value);
    if (callback == 0x8003B138u)
        return sub_8003B138(object, mode, value);
    if (callback == 0x8003B1E0u)
        return sub_8003B1E0(object, mode, value);
    if (callback == 0x8003B8D4u)
        return sub_8003B8D4(object, mode, value);
    if (callback == 0x8003BDE0u)
        return sub_8003BDE0(object, mode);
    if (callback == 0x8003CB64u)
        return sub_8003CB64(object, mode, value);
    if (callback == 0x8003E7B4u)
        return sub_8003E7B4(object, mode, value);
    if (callback == 0x8003E868u)
        return sub_8003E868(object, mode);
    if (callback == 0x8003ED38u)
        return sub_8003ED38(object, mode);
    if (callback == 0x8003EFC8u)
        return sub_8003EFC8(object, mode, value);
    if (callback == 0x8003F45Cu)
        return sub_8003F45C(object, mode);
    if (callback == 0x8003FA78u)
        return sub_8003FA78(object, mode);
    if (callback == 0x8004007Cu)
        return sub_8004007C(object, mode);
    if (callback == 0x80040470u)
        return sub_80040470(object, mode);
    if (callback == 0x800404C4u)
        return sub_800404C4(object, mode);
    if (callback == 0x80040540u)
        return sub_80040540(object, mode, value);
    if (callback == 0x80040894u)
        return sub_80040894(object, mode);
    if (callback == 0x80040B38u)
        return sub_80040B38(object, mode);
    if (callback == 0x8003302Cu)
        return sub_8003302C(object, mode, value);
    if (callback == 0x8002A4E4u)
        return sub_8002A4E4(object, mode, value);
    if (callback == 0x80034920u)
        return sub_80034920(object, mode, value);
    if (callback == 0x800336FCu)
        return sub_800336FC(object, mode, value);
    if (callback == 0x8003565Cu)
        return sub_8003565C(object, mode, value);
    if (callback == 0x8003EE88u)
        return sub_8003EE88(object, mode, value);
    if (callback == 0x8004042Cu)
        return sub_8004042C(object, mode);
    if (callback == 0x80031864u)
        return sub_80031864(object, mode, value);
    if (callback == 0x8002A3E8u)
        return sub_8002A3E8(object, mode, value);
    if (callback == 0x80031634u)
        return sub_80031634(object, mode, value);
    if (callback == 0x8003D214u)
        return sub_8003D214(object, mode, value);
    if (callback == 0x8002E2BCu)
        return sub_8002E2BC(object, mode, value);
    if (callback == 0x800223DCu)
        return sub_800223DC(object, mode, value);
    if (callback == 0x8003C61Cu)
        return sub_8003C61C(object, mode, value);
    if (callback == 0x8003CD0C)
        return sub_8003CD0C(object, mode);
    if (callback == 0x80031FA0)
        return sub_80031FA0(object, mode, value);
    if (ski_module != 0u && callback == ski_module + 0x19D8u)
        return sub_801019D8(object, mode, value);
    if (ski_module != 0 && callback == ski_module + 0x16AC)
        return sub_801016AC(ski_module, object, mode, value);
    if (ski_module != 0u && callback == ski_module + 0x1EFCu)
        return sub_80101EFC(ski_module, object, mode, value);
    if (ski_module != 0u && callback == ski_module + 0x16Cu)
        return sub_8010016C(object, mode, value);
    if (ski_module != 0 && callback == ski_module + 0x1284)
        return sub_80101284(ski_module, object, mode, value);
    if (ski_module != 0u && callback == ski_module + 0x2094u)
        return sub_80102094(ski_module, object, mode, value);
    if (ski_module != 0u && callback == ski_module + 0x1424u)
        return sub_80101424(object, mode);
    if (ski_module != 0u && callback == ski_module + 0x1464u)
        return sub_80101464_SKIRESRT(ski_module, object, mode, value);
    if (ski_module != 0 && callback == ski_module + 0x974)
        return sub_80100974(ski_module, object, mode, value);
    V8_DEBUG_FPRINTF(stderr, "TODO native terrain callback %08X mode %u\n", callback, mode);
    abort();
}

uint32 sub_80011A38(uint32 table, const char *name)
{
    uint32 candidate;
    size_t remaining, available, amount;
    const char *query, *text;
    FUNCTION_MARKER(0x80011A38, "SLUS_005.10");
    while (r_u32(table) != 0)
    {
        candidate = r_u32(table);
        query = name;
        remaining = strlen(name) + 1;
        for (;;)
        {
            text = (const char *)psx_addr_available(candidate, &available);
            if (text == NULL || available == 0)
                abort();
            amount = available < remaining ? available : remaining;
            if (strncmp(text, query, amount) != 0)
                break;
            if (amount == remaining)
                return r_u32(table + 4);
            candidate += (uint32)amount;
            query += amount;
            remaining -= amount;
        }
        table += 8;
    }
    return 0;
}

uint32 sub_80011AA8(uint32 slot, const char *name)
{
    FUNCTION_MARKER(0x80011AA8, "SLUS_005.10");
    return sub_80011A38(r_u32(0x8001006C + (slot << 2)), name);
}

static void load_185CC(uint32 image, uint32 parsed[5])
{
    uint32 flags = r_u32(image + 4u);
    parsed[0] = flags;
    if ((flags & 8u) != 0u)
    {
        parsed[1] = image + 12u;
        parsed[2] = image + 20u;
        image += r_u32(image + 8u);
    }
    else
    {
        parsed[2] = 0u;
        parsed[1] = 0u;
    }
    parsed[3] = image + 12u;
    parsed[4] = image + 20u;
}

void v8_native_19F44(uint32 x0, uint32 y0, uint32 x1, uint32 y1, uint32 color)
{
    uint16 native_word_1;
    uint16 native_word_2;
    uint16 native_word_3;
    uint16 native_word_4;

    uint32 packet[4];
    uint8 *bytes = (uint8 *)packet;
    bytes[3] = 3u;
    bytes[7] = 64u;
    (native_word_1 = (uint16)x0, (void)memcpy(bytes + 8u, &native_word_1, sizeof(native_word_1)));
    (native_word_2 = (uint16)y0, (void)memcpy(bytes + 10u, &native_word_2, sizeof(native_word_2)));
    (native_word_3 = (uint16)x1, (void)memcpy(bytes + 12u, &native_word_3, sizeof(native_word_3)));
    (native_word_4 = (uint16)y1, (void)memcpy(bytes + 14u, &native_word_4, sizeof(native_word_4)));
    bytes[4] = (uint8)color;
    bytes[5] = (uint8)(color >> 8u);
    bytes[6] = (uint8)(color >> 16u);
    (void)DrawPrim(packet);
}

static uint32 load_read_be32(uint32 *cursor)
{
    uint32 high = load_read_be16(cursor);
    return (high << 16u) | load_read_be16(cursor);
}

static uint32 sub_80100D1C(uint32 object, uint32 source, uint32 bytes)
{
    FUNCTION_MARKER(0x00000D1Cu, "LOAD.DLL");
    uint32 cursor = source, first = load_read_be32(&cursor), second, factor, result = 5u;
    second = (sint32)bytes >= 5 ? load_read_be32(&cursor) : first;
    if (r_u8(object + 4u) == 5u)
    {
        result = (uint32)(sint32)(sint16)r_u16(object + 6u);
        if ((sint32)result >= 0)
        {
            factor = (uint32)((sint32)(sint8)r_u8(0x8006531Au) + 2);
            result = first * factor;
            first = (uint32)((sint32)result / 4);
            if ((sint32)result < 0)
                result += 3u;
            second = (uint32)((sint32)(second * factor) / 4);
        }
    }
    w_u16(object + 12u, first);
    w_u16(object + 14u, second);
    object = r_u32(object + 56u);
    while (object != 0u)
    {
        result = r_u16(object + 12u);
        if (result == 0u)
            w_u16(object + 12u, first);
        object = r_u32(object + 52u);
    }
    return result;
}

static uint32 sub_80100E20(uint32 object, uint32 source)
{
    FUNCTION_MARKER(0x00000E20u, "LOAD.DLL");
    uint32 cursor = source, value;
    value = load_read_be32(&cursor);
    w_u32(object + 128u, value);
    value = load_read_be32(&cursor);
    w_u32(object + 132u, value);
    value = load_read_be32(&cursor);
    w_u32(object + 136u, value);
    value = load_read_be16(&cursor);
    w_u16(object + 140u, value);
    value = load_read_be16(&cursor);
    w_u16(object + 142u, value);
    value = load_read_be16(&cursor);
    w_u16(object + 144u, value);
    return value;
}

static uint32 sub_801006F0(uint32 base, uint32 source, uint32 bytes)
{
    uint32 cursor = source, identity, type, identifier, flags, x, y, z;
    uint32 rotation0, rotation1, rotation2, asset_index, variant, strength;
    uint32 callback, target, asset, object, child, value, node, next, previous;
    uint32 name_length, name_carrier;
    char name[64];
    FUNCTION_MARKER(0x000006F0, "LOAD.DLL");
    identity = r_u8(cursor++);
    type = r_u8(cursor++);
    identifier = load_read_be16(&cursor);
    flags = load_read_be32(&cursor) & 0xFFF867FE;
    x = load_read_be32(&cursor);
    y = load_read_be32(&cursor) - 0x100000;
    z = load_read_be32(&cursor);
    rotation0 = load_read_be16(&cursor);
    rotation1 = load_read_be16(&cursor);
    rotation2 = load_read_be16(&cursor);
    asset_index = (sint16)load_read_be16(&cursor) + 18;
    variant = load_read_be16(&cursor);
    strength = load_read_be32(&cursor);
    if (bytes < 34 || bytes - 34 >= sizeof(name))
    {
        V8_DEBUG_FPRINTF(stderr, "Unsupported Load6F0 HEAD name extent bytes=%u\n", bytes);
        abort();
    }
    name_length = bytes - 34;
    if (name_length != 0 && !xport_guest_copy(xport_host_ref(name), xport_guest_ref(cursor), name_length))
    {
        V8_DEBUG_FPRINTF(stderr, "Load6F0 HEAD name copy failed at %08X\n", cursor);
        abort();
    }
    name[name_length] = 0;
    name_carrier = (uint32)(uintptr)name;
    if ((uintptr)name_carrier != (uintptr)name)
    {
        V8_DEBUG_FPRINTF(stderr, "Unsupported Load6F0 HEAD name pointer width\n");
        abort();
    }
    callback = sub_80011AA8(0, name);
    if (callback == 0)
        callback = sub_80011A38(r_u32(r_u32(0x80065A38) + 4), name);
    if (callback == 0)
        callback = 0x800223DC;
    if ((flags & 4) != 0)
    {
        value = sub_80017160();
        asset = r_u32(0x800737A0 + asset_index * 4);
        value *= r_u32(r_u32(asset + 4));
        w_u16(0x800659D0, (sint32)value >> 15);
    }
    if (type >= 7)
        return 0;
    target = r_u32(base + 8 + type * 4) - base;
    if (target == 0xCEC)
        return base + target;
    if (target == 0x8AC || target == 0xA08)
    {
        asset = r_u32(0x800737A0 + asset_index * 4);
        object = allocate_callback_object(callback, asset, variant & 0xFFFF, (flags << 1) & 8);
    }
    else if (target == 0xAD4)
    {
        object = sub_8001D470(128);
        w_u32(object + 100, callback);
        asset = r_u32(0x800737A0 + asset_index * 4);
        w_u16(object + 10, variant);
        w_u32(object, flags);
        w_u8(object + 4, type);
        w_u16(object + 6, identifier);
        w_u8(object + 8, identity);
        w_u32(object + 88, asset);
    }
    else if (target == 0xC70)
        object = sub_8001D470(148);
    else
    {
        V8_DEBUG_FPRINTF(stderr, "Unsupported Load6F0 dispatch offset=%08X\n", target);
        abort();
    }
    if (target != 0xAD4)
    {
        w_u32(object, flags);
        w_u8(object + 4, type);
        w_u16(object + 6, identifier);
        w_u8(object + 8, identity);
    }
    w_u32(object + 72, x);
    w_u32(object + 76, y);
    w_u32(object + 80, z);
    w_u32(object + 64, rotation0 | (rotation1 << 16));
    w_u16(object + 68, rotation2);
    if (target == 0xC70)
    {
        w_u8(object + 9, sub_80017160());
        (void)sub_8001D708(object);
        (void)sub_8001FE50(base + 0x7D90, object);
        return object;
    }
    value = strength;
    if (target == 0xAD4 && r_s16(object + 6) >= 0)
    {
        value *= r_s8(0x8006531A) + 2;
        if ((sint32)value < 0)
            value += 3;
        value >>= 2;
    }
    if (target == 0xA08)
        child = r_u32(object + 56);
    w_u16(object + 14, value);
    w_u16(object + 12, value);
    if (target == 0xA08)
    {
        while (child != 0)
        {
            w_u16(child + 14, strength);
            w_u16(child + 12, strength);
            child = r_u32(child + 52);
        }
    }
    w_u8(object + 9, sub_80017160());
    if (target != 0xAD4)
        w_u32(object + 100, callback);
    if (target == 0xAD4)
    {
        (void)sub_8001D708(object);
        node = r_u32(0x80065A50);
        next = r_u32(node);
        while (next != 0)
        {
            child = r_u32(node + 8);
            if (r_s16(child + 6) >= (sint16)identifier)
                break;
            node = next;
            next = r_u32(node);
        }
        value = 0;
        if (next != 0)
        {
            child = r_u32(node + 8);
            value = r_s16(child + 6) == (sint16)identifier;
        }
        if (value != 0)
        {
            while (r_u32(child + 52) != 0)
                child = r_u32(child + 52);
            w_u32(child + 52, object);
            w_u32(object + 60, child);
        }
        else
        {
            value = sub_80022C54(object);
            previous = r_u32(node + 4);
            w_u32(previous, value);
            w_u32(node + 4, value);
            w_u32(value, node);
            w_u32(value + 4, previous);
        }
        return object;
    }
    if (target == 0xA08)
    {
        value = sub_8002036C(object, name_carrier);
        if (value == 0)
            return 0;
        (void)sub_8001B0C4(object);
        return object;
    }
    (void)sub_8001D708(object);
    (void)sub_8001DC1C(object);
    callback = r_u32(object + 100);
    value = callback != 0 ? v8_native_terrain_call3(callback, object, 1, 0) : 0;
    if ((sint32)value < 0)
        return 0;
    (void)sub_8001B0C4(object);
    if ((r_u32(object) & 8) != 0 && r_u32(object + 112) == 0)
    {
        sub_8003E730(object, name_carrier);
    }
    if ((r_u32(object) & 4) != 0)
        (void)sub_8001FE50(0x80065A80, object);
    if ((r_u32(object) & 128) != 0)
        (void)sub_8001FE50(0x80065A60, object);
    (void)sub_8001EC48(object);
    (void)sub_8001FE50(base + 0x7DA0, object);
    return object;
}

static void sub_80100E98(uint32 base, uint32 bytes)
{
    FUNCTION_MARKER(0x00000E98u, "LOAD.DLL");
    uint32 remaining = bytes, header[2], object = 0u, chunk, tag;
    if (remaining == 0u)
        return;
    do
    {
        chunk = sub_800225D4(header, &remaining);
        tag = (header[0] >> 24u) | ((header[0] >> 8u) & 0xFF00u) | ((header[0] & 0xFF00u) << 8u) | (header[0] << 24u);
        if (tag == 0x48454144u)
            object = sub_801006F0(base, chunk, header[1]);
        else if (tag == 0x5354524Eu && object != 0u)
            sub_80100D1C(object, chunk, header[1]);
        else if (tag == 0x4C474854u && object != 0u)
            sub_80100E20(object, chunk);
        sub_80045088(chunk);
    } while (remaining != 0u);
}

static uint32 sub_80100148(uint32 *cursor)
{
    FUNCTION_MARKER(0x00000148u, "LOAD.DLL");
    uint32 kind = load_read_be16(cursor), node, value;
    if (kind == 0u)
    {
        node = sub_800116F4(16u);
        w_u32(node + 4u, node + 8u);
        w_u32(node, 0u);
        w_u32(node + 8u, 0u);
        w_u32(node + 12u, node + 4u);
        return node;
    }
    if (kind >= 3u)
        return 0u;
    node = sub_800116F4(16u);
    w_u32(node, kind);
    value = load_read_be32(cursor);
    w_u32(node + 4u, value);
    value = sub_80100148(cursor);
    w_u32(node + 8u, value);
    value = sub_80100148(cursor);
    w_u32(node + 12u, value);
    return node;
}

static uint32 sub_801005C0(uint32 source)
{
    uint32 tree;
    FUNCTION_MARKER(0x000005C0u, "LOAD.DLL");
    tree = sub_80100148(&source);
    w_u32(0x80065A00u, tree);
    return tree;
}

static uint32 sub_80105060(uint32 source, uint32 bytes)
{
    FUNCTION_MARKER(0x00005060u, "LOAD.DLL");
    uint32 cursor = source, segment = sub_800116F4(32u), value, junction, index, table;
    if (bytes == 22u)
    {
        value = r_u8(cursor++);
        w_u16(segment + 10u, value);
        value = r_u8(cursor++);
        w_u16(segment + 8u, value);
        w_u16(segment + 12u, 0u);
    }
    else
    {
        value = load_read_be16(&cursor);
        w_u16(segment + 10u, value);
        value = load_read_be16(&cursor);
        w_u16(segment + 8u, value);
        value = load_read_be16(&cursor);
        w_u16(segment + 12u, value);
    }
    value = load_read_be16(&cursor);
    w_u32(segment, r_u32(r_u32(0x80065BD8u) + value * 4u));
    value = load_read_be16(&cursor);
    w_u32(segment + 4u, r_u32(r_u32(0x80065BD8u) + value * 4u));
    value = load_read_be32(&cursor);
    w_u32(segment + 16u, value);
    value = load_read_be32(&cursor);
    w_u32(segment + 20u, value);
    value = load_read_be32(&cursor);
    w_u32(segment + 24u, value);
    value = load_read_be32(&cursor);
    junction = r_u32(segment);
    w_u32(segment + 28u, value);
    index = 0u;
    while (r_u32(junction + 28u + index * 4u) != 0u)
        ++index;
    table = r_u32(segment) + index * 4u;
    w_u32(table + 28u, segment);
    junction = r_u32(segment + 4u);
    index = 0u;
    while (r_u32(junction + 28u + index * 4u) != 0u)
        ++index;
    table = r_u32(segment + 4u) + index * 4u;
    w_u32(table + 28u, segment);
    return table;
}

static void sub_80104C68(uint32 base, uint32 destination, uint32 primitive, uint32 vertex, uint32 normal)
{
    FUNCTION_MARKER(0x00004C68u, "LOAD.DLL");
    sint32 position[3];
    uint32 x, z, zone, value;
    (void)v8_native_43224(vertex, position);
    x = (uint32)(position[0] / 65536);
    z = (uint32)(position[2] / 65536);
    zone = r_u32(0x800911A0u + (z >> 6u) * 4u + (x >> 6u) * 128u);
    value = (r_u16(zone + (z & 63u) * 2u + (x & 63u) * 128u) >> 11u) << 2u;
    w_u8(destination + 2u, value);
    w_u8(destination + 1u, value);
    w_u8(destination, value);
}

static uint32 sub_80104D1C(uint32 base, uint32 source, uint32 bytes)
{
    FUNCTION_MARKER(0x00004D1Cu, "LOAD.DLL");
    uint32 cursor = source, x, z, kind, count, junction, index, value, model, input, output, shift, table;
    uint32 angle, sine, cosine, first, second, height, source_x, source_z, model_index;
    MATRIX identity;
    x = load_read_be32(&cursor);
    z = load_read_be32(&cursor);
    kind = r_u8(cursor++);
    count = r_u8(cursor++);
    junction = sub_800116F4(count * 4u + 28u);
    w_u16(junction + 16u, kind);
    w_u32(junction, x);
    w_u32(junction + 8u, z);
    w_u16(junction + 18u, count);
    if ((kind & 2u) != 0u)
    {
        value = load_read_be32(&cursor);
        w_u32(junction + 4u, value - 0x100000u);
        bytes -= 4u;
    }
    else
        w_u32(junction + 4u, sub_80025400(x, z));
    for (index = 0u; index < count; ++index)
        w_u32(junction + 28u + index * 4u, 0u);
    if ((sint32)bytes >= 11)
    {
        (void)v8_native_16DA8(&identity);
        SetRotMatrix(&identity);
        value = r_u32(junction + 4u);
        xport_gte_write_control(5u, x);
        xport_gte_write_control(6u, value);
        xport_gte_write_control(7u, z);
        value = load_read_be16(&cursor);
        w_u32(junction + 12u, r_u32(0x800737A0u + (value + 18u) * 4u));
        value = load_read_be16(&cursor);
        w_u16(junction + 20u, value);
        value = load_read_be16(&cursor);
        model = r_u32(junction + 12u);
        model_index = r_u16(junction + 20u);
        w_u16(junction + 22u, value);
        model = sub_8001BDA0(model, model_index, junction);
        w_u32(junction + 24u, model);
        w_u16(model + 40u, 16u);
        model = r_u32(junction + 24u);
        shift = 16u - r_u16(model + 38u);
        count = r_u32(model + 4u);
        input = r_u32(model + 8u);
        output = sub_800116F4(count * 8u);
        w_u32(r_u32(junction + 24u) + 8u, output);
        index = 0u;
        while ((sint32)index < (sint32)r_u32(r_u32(junction + 24u) + 4u))
        {
            angle = r_u16(junction + 22u) & 4095u;
            source_x = (uint32)r_s16(input);
            cosine = (uint32)r_s16(0x800607B6u + angle * 4u);
            first = cosine * source_x;
            sine = (uint32)r_s16(0x800607B4u + angle * 4u);
            source_z = (uint32)r_s16(input + 4u);
            second = sine * source_z;
            w_u16(output, (uint32)((sint32)(first + second) / 4096));
            angle = r_u16(junction + 22u) & 4095u;
            sine = (uint32)r_s16(0x800607B4u + angle * 4u);
            source_x = (uint32)r_s16(input);
            first = (0u - sine) * source_x;
            cosine = (uint32)r_s16(0x800607B6u + angle * 4u);
            source_z = (uint32)r_s16(input + 4u);
            second = cosine * source_z;
            value = (uint32)((sint32)(first + second) / 4096);
            first = (uint32)(sint32)(sint16)r_u16(output);
            w_u16(output + 4u, value);
            x = r_u32(junction);
            z = r_u32(junction + 8u);
            value = (uint32)(sint32)(sint16)value;
            height = sub_80025400(x + (first << (shift & 31u)), z + (value << (shift & 31u)));
            height -= r_u32(junction + 4u);
            w_u16(output + 2u, (uint32)((sint32)height >> (shift & 31u)));
            input += 8u;
            output += 8u;
            ++index;
        }
        sub_8010131C(base, r_u32(junction + 24u), sub_80104C68);
        model = r_u32(junction + 24u);
        w_u16(model, (r_u16(model) & 0xFFFEu) | 4u);
    }
    else
        w_u32(junction + 24u, 0u);
    table = r_u32(0x80065BD8u);
    index = 0u;
    while (r_u32(table + index * 4u) != 0u)
        ++index;
    table = r_u32(0x80065BD8u) + index * 4u;
    w_u32(table, junction);
    return table;
}

static uint32 sub_80104A94(uint32 source, uint32 bytes)
{
    FUNCTION_MARKER(0x00004A94u, "LOAD.DLL");
    uint32 record = r_u32(0x80065BD4u), cursor = source, value, allocation, index, palette, pixels;
    uint32 words[2], red, green, blue;
    sint32 first, second, width;
    PSX_RECT rectangle;
    uint16 colors[256] = {0};
    while (r_u32(record + 36u) != 0u)
        record += 52u;
    value = load_read_be32(&cursor);
    w_u32(record + 36u, value);
    value = load_read_be32(&cursor);
    w_u32(record + 40u, value);
    value = load_read_be16(&cursor);
    w_u32(record + 28u, value);
    value = load_read_be16(&cursor);
    first = r_s32(record + 36u);
    w_u16(record + 44u, value);
    w_u32(record + 20u, 0u);
    w_u32(record + 12u, 0u);
    w_u32(record + 16u, 0u);
    first /= 256;
    second = r_s32(record + 40u) / 256;
    value = (uint32)((sint32)((uint32)first * (uint32)second) / 128);
    first = r_s32(record + 28u);
    w_u16(record + 46u, value);
    if (first < 16)
        w_u32(record + 28u, 32u);
    if ((sint32)bytes < 13)
        return 1u;
    (void)sub_800187E4(cursor, record, record);
    (void)sub_8001859C(r_u16(record + 10u));
    palette = r_u32(0x8006F62Cu);
    width = r_s16(palette + 4u);
    allocation = sub_80018124((uint32)width, 17u, 16u, 1u, (uint32)width, 1u);
    words[0] = r_u32(allocation);
    words[1] = r_u32(allocation + 4u);
    memcpy(&rectangle, words, sizeof(rectangle));
    rectangle.h = 1;
    value = GetClut(rectangle.x, rectangle.y);
    w_u16(record + 10u, value);
    red = r_u8(0x80065B2Cu);
    green = r_u8(0x80065B2Du);
    blue = r_u8(0x80065B2Eu);
    SetFarColor(red, green, blue);
    if (rectangle.w > 256)
        abort();
    for (index = 0u; index < 16u; ++index)
    {
        pixels = r_u32(0x8006F630u);
        sub_800189AC(pixels, rectangle.w, colors, index * 256u);
        (void)LoadImagePSX(&rectangle, (uint32 *)colors);
        rectangle.y = (sint16)((uint16)rectangle.y + 1u);
    }
    return (uint32)LoadImagePSX(&rectangle, (uint32 *)colors);
}

static uint32 sub_80105A18(uint32 source)
{
    FUNCTION_MARKER(0x00005A18, "LOAD.DLL");
    uint32 parsed[5], rectangle, value, index, packet, copy[3], quad, uv_packet;
    uint32 uv, extent, y, height;
    const uint32 texture = 0x80065B18;
    (void)sub_800187E4(source, texture, source);
    load_185CC(source, parsed);
    rectangle = parsed[3];
    y = (uint32)r_s16(rectangle + 2);
    height = (uint32)r_s16(rectangle + 6);
    value = (y - height) << 4;
    w_u16(0x8005E9C6, value);
    w_u16(0x8005E9BE, value);
    w_u16(0x8005E9B6, value);
    value = (uint32)r_s16(rectangle + 2) << 4;
    w_u16(0x8005E9DE, value);
    w_u16(0x8005E9D6, value);
    w_u16(0x8005E9CE, value);
    for (index = 0; index < 2; ++index)
    {
        packet = 0x80091020 + index * 80;
        w_u8(packet + 3, 9);
        w_u8(packet + 7, 44);
        w_u8(packet + 43, 9);
        w_u8(packet + 47, 44);
        value = r_u8(packet + 7);
        w_u8(packet + 7, value | 1);
        value = r_u8(packet + 47);
        w_u8(packet + 47, value | 1);
        value = r_u16(texture + 10);
        w_u16(packet + 54, value);
        w_u16(packet + 14, value);
        value = r_u16(texture + 8);
        w_u16(packet + 62, value);
        w_u16(packet + 22, value);
        for (quad = 0; quad < 2; ++quad)
        {
            uv_packet = packet + quad * 40;
            value = r_u8(texture + 6);
            w_u8(uv_packet + 12, value);
            value = r_u16(texture + 6);
            w_u8(uv_packet + 13, value >> 8);
            uv = r_u8(texture + 6);
            extent = r_u8(texture + 2);
            w_u8(uv_packet + 20, extent + uv + 255);
            value = r_u16(texture + 6);
            w_u8(uv_packet + 21, value >> 8);
            value = r_u8(texture + 6);
            w_u8(uv_packet + 28, value);
            uv = r_u16(texture + 6);
            extent = r_u8(texture + 4);
            w_u8(uv_packet + 29, extent + (uv >> 8) + 255);
            uv = r_u8(texture + 6);
            extent = r_u8(texture + 2);
            w_u8(uv_packet + 36, extent + uv + 255);
            uv = r_u16(texture + 6);
            extent = r_u8(texture + 4);
            w_u8(uv_packet + 37, extent + (uv >> 8) + 255);
        }
    }
    if (r_u16(0x80065A28) == 0)
    {
        value = r_u8(texture + 4);
        copy[0] = r_u32(texture);
        copy[1] = r_u32(texture + 4);
        w_u32(0x80065A28, copy[0]);
        w_u32(0x80065A2C, copy[1]);
        copy[2] = r_u32(texture + 8);
        w_u32(0x80065A30, copy[2]);
        w_u8(0x800659D2, value);
    }
    return DrawSync(0);
}

uint32 sub_80019010(uint32 object, uint32 mode);

void sub_8010167C(uint32 base, const char *filename, uint32 text, uint32 flags)
{
    uint16 native_word_1;
    uint16 native_word_2;
    uint16 native_word_3;
    uint32 native_word_4;
    uint16 native_word_5;
    uint16 native_word_6;

    uint32 resource, parsed[5], list, module, callback, tim_s1;
    char path[64], *separator;
    const char *name;
    size_t filename_length;
    uint32 extension;
    uint8 terminator;
    DISPENV display;
    DRAWENV draw;
    uint32 progress[4];
    uint32 header[2], remaining = 0u, total, chunk, tag, font, lines, value;
    uint8 wrapped[256];
    uint16 light_vector[3];
    MATRIX level_matrix;
    uint32 player_context = 0x80065AB0u;
    sint32 difficulty;
    uint8 *tile = (uint8 *)progress;
    FUNCTION_MARKER(0x0000167Cu, "LOAD.DLL");
    resource = sub_80015F80(base + 0x48u);
    w_u32(0x80065328u, 0u);
    list = base + 0x7DA0u;
    w_u32(list, list + 4u);
    w_u32(list + 4u, 0u);
    w_u32(list + 8u, list);
    list = base + 0x7D90u;
    w_u32(list, list + 4u);
    w_u32(list + 4u, 0u);
    w_u32(list + 8u, list);
    (void)SetDefDispEnv(&display, 0, 0, 320, 240);
    (void)SetDefDrawEnv(&draw, 0, 0, 320, 240);
    display.screen.x = r_s8(0x8006531Cu);
    display.screen.y = r_s8(0x8006531Du);
    (void)PutDrawEnv(&draw);
    (void)PutDispEnv(&display);
    tile[3] = 3u;
    tile[7] = 96u;
    tile[4] = 255u;
    (native_word_1 = (uint16)(194u), (void)memcpy(tile + 10u, &native_word_1, sizeof(native_word_1)));
    tile[5] = 0u;
    tile[6] = 0u;
    (native_word_2 = (uint16)(0u), (void)memcpy(tile + 8u, &native_word_2, sizeof(native_word_2)));
    (native_word_3 = (uint16)(12u), (void)memcpy(tile + 14u, &native_word_3, sizeof(native_word_3)));
    load_185CC(resource + r_u32(resource + 12u), parsed);
    w_u16(parsed[3], 221u);
    w_u16(parsed[3] + 2u, 182u);
    (void)LoadImagePSX((PSX_RECT *)psx_addr(parsed[3], sizeof(PSX_RECT)), (uint32 *)psx_addr(parsed[4], 4u));
    v8_native_19F44(0u, 185u, 219u, 185u, 0x525252u);
    v8_native_19F44(0u, 186u, 219u, 186u, 0x2988u);
    v8_native_19F44(0u, 213u, 226u, 213u, 0x2988u);
    v8_native_19F44(0u, 214u, 227u, 214u, 0x525252u);
    w_u32(0x80065310u, 0u);
    if (filename == NULL)
    {
        V8_DEBUG_FPRINTF(stderr, "Missing terrain filename\n");
        abort();
    }
    filename_length = strlen(filename);
    if (filename_length >= sizeof(path))
    {
        V8_DEBUG_FPRINTF(stderr, "Terrain filename exceeds %u bytes\n", (uint32)sizeof(path));
        abort();
    }
    strcpy(path, filename);
    separator = strrchr(path, '.');
    if (separator == NULL || (size_t)(separator - path) > sizeof(path) - 5)
    {
        V8_DEBUG_FPRINTF(stderr, "Terrain filename has no bounded DLL suffix: %s\n", filename);
        abort();
    }
    extension = r_u32(base + 0x58u);
    terminator = r_u8(base + 0x5Cu);
    if (terminator != 0)
    {
        V8_DEBUG_FPRINTF(stderr, "Terrain DLL suffix is not terminated\n");
        abort();
    }
    (native_word_4 = (uint32)(extension), (void)memcpy(separator, &native_word_4, sizeof(native_word_4)));
    separator[4] = (char)terminator;
    module = v8_native_11ADC_host(path);
    w_u32(0x80065A38u, module);
    separator = strrchr(filename, '\\');
    name = separator != NULL ? separator + 1u : filename;
    strcpy(path, name);
    separator = strrchr(path, '.');
    if (separator == NULL)
        separator = path + strlen(path);
    *separator = '\0';
    ski_module = strcmp(path, "SkiResrt") == 0 ? module : 0;
    tim_s1 = 0x80065A34;
    callback = sub_80011AA8(0u, path);
    if (callback == 0u)
    {
        callback = sub_80011A38(r_u32(module + 4u), path);
        if (callback == 0u)
            callback = 0x800222A8u;
    }
    w_u32(0x80065A34u, callback);
    module = allocate_callback_object(callback, 0u, 0u, 0u);
    callback = r_u32(0x80065A34u);
    w_u32(0x800659FCu, module);
    w_u32(module + 0x64u, callback);
    if (!v8_asset_stream_open(filename))
    {
        V8_DEBUG_FPRINTF(stderr, "Missing terrain stream %s\n", filename);
        abort();
    }
    (void)sub_800225D4(header, &remaining);
    total = header[1];
    remaining = total;
    if (total != 0u)
    {
        do
        {
            chunk = sub_800225D4(header, &remaining);
            (native_word_5 = (uint16)(load_divide((sint32)((total - remaining) * 218u), (sint32)total)), (void)memcpy(tile + 12u, &native_word_5, sizeof(native_word_5)));
            (void)DrawPrim(progress);
            if (chunk != 0u)
                (void)DrawSync(0);
            tag = (header[0] >> 24u) | ((header[0] >> 8u) & 0xFF00u) | ((header[0] & 0xFF00u) << 8u) | (header[0] << 24u);
            if (chunk == 0u && tag == 0x4F424A20u)
            {
                sub_80100E98(base, header[1]);
                continue;
            }
            if (chunk == 0u && tag == 0x584F4246u)
            {
                sub_80100408(header[1]);
                continue;
            }
            if (chunk != 0u)
            {
                if (tag == 0x52454354u)
                {
                    (void)sub_8010063C(chunk);
                    sub_80045088(chunk);
                    continue;
                }
                if (tag == 0x58454E56u)
                {
                    (void)sub_80100594(chunk, tim_s1);
                    sub_80045088(chunk);
                    continue;
                }
                if (tag == 0x42535020u)
                {
                    (void)sub_801005C0(chunk);
                    sub_80045088(chunk);
                    continue;
                }
                if (tag == 0x52534547u)
                {
                    sub_80105060(chunk, header[1]);
                    sub_80045088(chunk);
                    continue;
                }
                if (tag == 0x4A554E43u)
                {
                    sub_80104D1C(base, chunk, header[1]);
                    sub_80045088(chunk);
                    continue;
                }
                if (tag == 0x504C5458u)
                {
                    for (value = 0u; value < 16u; ++value)
                    {
                        font = r_u32(0x800737A0u + value * 4u);
                        if (font != 0u)
                            (void)sub_8001A91C(font);
                    }
                    tim_s1 = 16;
                    sub_80045088(chunk);
                    continue;
                }
                if (tag == 0x58525450u)
                {
                    sub_80104A94(chunk, header[1]);
                    sub_80045088(chunk);
                    continue;
                }
                if (tag == 0x5842474Du)
                {
                    sub_80105A18(chunk);
                    sub_80045088(chunk);
                    continue;
                }
                if (tag == 0x41494D50u)
                {
                    sub_801005E8(chunk, header[1]);
                    sub_80045088(chunk);
                    continue;
                }
                if (tag == 0x5A4D4150u)
                {
                    sub_801058F4(chunk);
                    sub_80045088(chunk);
                    continue;
                }
                if (tag == 0x5A4F4E45u)
                {
                    sub_801057F0(chunk);
                    sub_80045088(chunk);
                    continue;
                }
                if (tag == 0x54494E46u)
                {
                    sub_80105550(base, chunk);
                    sub_80045088(chunk);
                    continue;
                }
                if (tag == 0x58424D50u)
                {
                    sub_8010542C(chunk, tim_s1);
                    sub_80045088(chunk);
                    continue;
                }
                if (tag == 0x434F4C53u)
                {
                    sub_80105318(chunk);
                    sub_80045088(chunk);
                    continue;
                }
                if (tag == 0x53554E41u)
                {
                    sub_80100470(chunk, header[1]);
                    sub_80045088(chunk);
                    continue;
                }
                if (tag == 0x54455854u)
                {
                    sub_801003A0(chunk, header[1]);
                    sub_80045088(chunk);
                    continue;
                }
                if (tag == 0x48454144u)
                {
                    sub_801002AC(chunk, header[1]);
                    sub_80045088(chunk);
                    continue;
                }
                if (tag == 0x584C5343u)
                {
                    if (r_u8(chunk + 3u) == flags)
                    {
                        font = sub_80019034(resource + r_u32(resource + 8u), 67u);
                        w_u8(font + 4u, 64u);
                        w_u8(font + 5u, 64u);
                        w_u8(font + 6u, 64u);
                        sub_8010DC18(base, chunk + 4u, 0u, 10u, 0u);
                        value = r_u32(base + 0x6D94u + (uint32)r_s8(0x800658F8u) * 4u);
                        sub_80019960(font, value, 19u, 14u);
                        (void)sub_80019010(font, 34u);
                        w_u8(font + 4u, 128u);
                        w_u8(font + 5u, 128u);
                        w_u8(font + 6u, 128u);
                        value = r_u32(base + 0x6D94u + (uint32)r_s8(0x800658F8u) * 4u);
                        sub_80019960(font, value, 16u, 11u);
                        (void)sub_800190A8(font);
                        font = sub_80019034(resource + r_u32(resource + 4u), 1u);
                        w_u8(font + 4u, 96u);
                        w_u8(font + 5u, 96u);
                        w_u8(font + 6u, 40u);
                        lines = sub_80019234(font, text, wrapped, 288u, sizeof(wrapped));
                        value = 64u - lines * r_u8(r_u32(font) + 7u);
                        value = (uint32)((sint32)value / 2) + 115u;
                        load_draw_text(font, wrapped, 16u, value);
                        (void)sub_800190A8(font);
                        sub_80045088(resource);
                    }
                    sub_80045088(chunk);
                    continue;
                }
            }
            if (chunk != 0u)
                sub_80045088(chunk);
        } while (remaining != 0u);
    }
    (void)sub_80015A00();
    sub_80017E0C();
    light_vector[0] = (r_s16(0x80065AB0u) * 6144) >> 12;
    light_vector[1] = (r_s16(0x80065AB2u) * 6144) >> 12;
    light_vector[2] = (r_s16(0x80065AB4u) * 6144) >> 12;
    value = r_u32(0x80065B08u);
    w_u16(0x800659D0u, 0u);
    load_set_light(0u, light_vector, value);
    sub_8001D404(1u, base + 0xE8u, r_u32(0x80065AF8u));
    value = r_u32(0x80065B10u);
    light_vector[0] = 0u - r_u16(0x80065AB0u);
    light_vector[2] = 0u - r_u16(0x80065AB4u);
    light_vector[1] = r_u16(0x80065AB2u);
    load_set_light(2u, light_vector, value);
    (void)v8_native_16DA8(&level_matrix);
    SetColorMatrix((MATRIX *)psx_addr(0x8006F760u, sizeof(MATRIX)));
    SetLightMatrix((MATRIX *)psx_addr(0x8006F720u, sizeof(MATRIX)));
    SetBackColor(64, 64, 64);
    {
        uint32 list = base + 0x7DA0u, node = r_u32(list), count = 0u, pending, next;
        if (r_u32(node) != 0u)
        {
            do
            {
                node = r_u32(node);
                ++count;
            } while (r_u32(node) != 0u);
        }
        pending = count;
        tile[4] = 0u;
        tile[5] = 255u;
        tile[6] = 0u;
        while (r_u32(list + 8u) != list)
        {
            player_context = list;
            node = r_u32(list);
            next = r_u32(node);
            w_u32(next + 4u, list);
            w_u32(list, next);
            sub_80101574(base, r_u32(node + 8u), &level_matrix, v8_native_load_color);
            sub_801001EC(r_u32(0x80065A00u), node);
            --pending;
            (native_word_6 = (uint16)load_divide((sint32)((count - pending) * 218u), (sint32)count), (void)memcpy(tile + 12u, &native_word_6, sizeof(native_word_6)));
            (void)DrawPrim(progress);
        }
    }
    (void)load_release_list(base + 0x7D90u);
    sub_801051C8();
    if (r_s8(0x80065319u) == 0)
    {
        uint32 stage, record, count = 0u, index = 0u, object, word, half, table, character, stage_index;
        sint32 kind;
        table = r_u32(0x8006590Cu);
        character = r_s8(0x80065674u);
        stage_index = r_s8(0x80065904u);
        stage = r_u32(table + character * 8u + 8u) + stage_index * 16u;
        record = r_u32(stage + 8u);
        player_context = record;
        w_u8(0x80065ACCu, 0u);
        do
        {
            table = r_u32(0x8006590Cu);
            character = r_s8(0x80065674u);
            stage_index = r_s8(0x80065904u);
            stage = r_u32(table + character * 8u + 8u) + stage_index * 16u;
            if ((sint32)index >= (sint32)r_u16(stage + 6u))
                break;
            kind = r_s8(record);
            if (kind == -1)
            {
                if (r_u32(0x80065AD4u) == 0u)
                {
                    object = sub_80021F30(record);
                    w_u32(0x80065AD4u, object);
                    w_u16(object + 6u, kind);
                    (void)sub_8002036C(object, record);
                }
            }
            else if (((uint32)kind & 128u) != 0u)
            {
                word = r_u32(record);
                half = r_u16(record + 4u);
                w_u32(0x80065ACCu, word);
                w_u16(0x80065AD0u, half);
            }
            else
            {
                object = sub_80021F30(record);
                if (object != 0u)
                {
                    w_u8(object + 8u, 4u);
                    difficulty = r_s8(0x8006531Au);
                    ++count;
                    w_u16(object + 6u, count);
                    if (difficulty == 0)
                        sub_8002E604(object, r_u16(object + 12u) >> 1u);
                    (void)sub_8002036C(object, record);
                }
            }
            ++index;
            record += 6u;
            player_context = record;
        } while ((sint32)count < 6);
    }
    if (r_u32(0x80065AD4u) == 0u)
    {
        value = sub_80021FD8(-1);
        w_u32(0x80065AD4u, value);
        (void)sub_8002036C(value, player_context);
    }
    if (r_s8(0x80065319u) >= 3 && r_u32(0x80065AD8u) == 0u)
    {
        value = sub_80021FD8(-2);
        w_u32(0x80065AD8u, value);
        (void)sub_8002036C(value, player_context);
    }
    value = sub_8004410C();
    w_u8(r_u32(0x80065AD4u) + 5u, value);
    (void)sub_800443C8(value, r_u32(r_u32(0x800737E0u) + 8u), 0u, 0u, value << 24u);
    value = sub_80017160();
    value *= r_u8(0x80065BFCu);
    (void)sub_80043CE0((sint32)value >> 15);
    v8_native_load_choose_target(r_u32(0x80065AD4u), 1u);
    value = sub_8003D918(r_u32(0x80065AD4u), 256u);
    w_u32(r_u32(0x80065AD4u) + 224u, value);
    (void)v8_native_load_insert_camera(value);
    sub_8003DA98(r_u32(r_u32(0x80065AD4u) + 224u));
    difficulty = r_s8(0x8006531Au);
    if (difficulty < 2)
    {
        value = r_u16(r_u32(0x80065AD4u) + 12u);
        if (difficulty == 0)
            value <<= 1u;
        else
            value = (value * 3u) >> 1;
        sub_8002E604(r_u32(0x80065AD4u), value);
    }
    if (r_u32(0x80065AD8u) != 0u)
    {
        uint32 first, second;
        v8_native_load_choose_target(r_u32(0x80065AD8u), 1u);
        value = sub_8003D918(r_u32(0x80065AD8u), 256u);
        w_u32(r_u32(0x80065AD8u) + 224u, value);
        (void)v8_native_load_insert_camera(value);
        sub_8003DA98(r_u32(r_u32(0x80065AD8u) + 224u));
        first = r_u32(0x80065AD4u);
        second = r_u32(0x80065AD8u);
        w_u32(first + 228u, second);
        w_u32(second + 228u, first);
        value = sub_8004410C();
        w_u8(r_u32(0x80065AD8u) + 5u, value);
        (void)sub_800443C8(value, r_u32(r_u32(0x800737E4u) + 8u), 0u, 0u, value << 24u);
        if (r_s8(0x8006531Au) < 2)
        {
            second = r_u32(0x80065AD8u);
            value = r_u16(second + 12u) << 1u;
            sub_8002E604(second, value);
        }
    }
    w_u8(0x80065980u, 0u);
}

uint32 sub_8001D564(uint32 object);
uint32 sub_8001FE8C(uint32 list, uint32 object);
uint32 v8_native_terrain_call3(uint32 callback, uint32 object, uint32 mode, uint32 value);

sint32 sub_8003E80C(uint32 object, uint32 mode)
{
    FUNCTION_MARKER(0x8003E80C, "SLUS_005.10");
    if (mode != 5)
        return 0;
    if (r_u32(object + 60) != 0)
        sub_800204DC(sub_8001D564(object));
    else
        sub_800205F8(object);
    return -1;
}

uint32 v8_native_object_callback3(uint32 callback, uint32 object, uint32 mode, uint32 value)
{
    if (callback == 0x8003E80Cu)
        return (uint32)sub_8003E80C(object, mode);
    return v8_native_terrain_call3(callback, object, mode, value);
}

uint32 sub_800203FC(uint32 object)
{
    uint32 callback = r_u32(object + 100);
    FUNCTION_MARKER(0x800203FC, "SLUS_005.10");
    if (callback != 0)
        (void)v8_native_object_callback3(callback, object, 4, 0);
    if ((r_u32(object) & 0x80) != 0)
        (void)sub_8001FE8C(0x80065A60, object);
    if ((r_u32(object) & 4) != 0)
        (void)sub_8001FE8C(0x80065A80, object);
    if ((r_u32(object) & 1) != 0)
        (void)sub_8001FE8C(0x80065AC0, object);
    return object;
}

static uint32 free_chain_core(uint32 object, uint32 carrier)
{
    while (object != 0)
    {
        uint32 current = object;
        carrier = sub_800203FC(object);
        carrier = sub_8001BDDC(r_u32(object + 48), carrier);
        carrier = free_chain_with_carrier(r_u32(object + 56), carrier);
        object = r_u32(object + 52);
        sub_80045088(current);
    }
    return carrier;
}

static uint32 free_chain_with_carrier(uint32 object, uint32 carrier)
{
    FUNCTION_MARKER(0x800204DC, "SLUS_005.10");
    return free_chain_core(object, carrier);
}

void sub_800204DC(uint32 object)
{
    FUNCTION_MARKER(0x800204DC, "SLUS_005.10");
    free_chain_core(object, 0);
}

uint32 sub_800170C8(uint32 low, uint32 high)
{
    uint32 scale, shift, upper_shift, normalized;
    FUNCTION_MARKER(0x800170C8u, "SLUS_005.10");
    xport_gte_write_data(30u, high);
    scale = (uint32)((sint32)(35u - xport_gte_read_data(31u)) >> 1);
    shift = scale << 1;
    upper_shift = shift << 26;
    if ((sint32)upper_shift < 0)
    {
        normalized = (uint32)((sint32)high >> (shift & 31u));
    }
    else
    {
        normalized = low >> (shift & 31u);
        if (upper_shift != 0u)
            normalized |= high << ((0u - shift) & 31u);
    }
    return SquareRoot0PSX(normalized, 0x80060494) << (scale & 31u);
}
