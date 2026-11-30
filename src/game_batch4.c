#include "batch.h"
#include "game_diagnostics.h"
#include "psx.h"
uint32 v8_native_object_callback3(uint32 callback, uint32 object, uint32 mode, uint32 value);
void v8_native_16E64(MATRIX *input);
uint32 v8_native_1BE5C(uint32 model, const MATRIX *matrix, uint32 ordering_table);

#include "xport_trace.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

uint32 sub_800118B4(uint32 payload);
uint32 sub_8001A994(uint32 object);
uint32 sub_80016678(uint32 mode);
uint32 sub_80016024(uint32 mode);
uint32 sub_800116F4(uint32 bytes);
uint32 sub_8001178C(uint32 count, uint32 bytes);
uint32 sub_80011834(void);
void sub_80017E0C(void);
uint32 sub_8001884C(uint32 reference);
uint32 sub_80044EFC(uint32 destination, uint32 value, uint32 count);
void sub_8004D524(uint32 x, uint32 y);
void sub_8004D544(uint32 projection);
uint32 sub_80011A10(void);
uint32 sub_80044C44(uint32 destination, uint32 source, uint32 count);
sint32 sub_8004F1E8(void);
uint32 xport_guest_call_known_registers_post_sdk(uint32 target, uint32 *registers, uint32 known_register_mask);
void xport_gte_complete_rtps(void);
uint32 sub_800187E4(uint32 image, uint32 destination, uint32 incoming_s1);
uint32 sub_80018D00(uint32 packet, uint32 image, uint32 output, uint32 x, uint32 y);
uint32 sub_80018C3C(uint32 packet, uint32 texture);
uint32 sub_8001B36C(uint32 object, uint32 index, uint32 incoming_s1);
uint32 sub_8001AB98(uint32 object, uint32 index);
uint64 sub_800171D4(uint32 first_vector, uint32 second_vector);
uint32 sub_80016A20(uint32 vector);
uint32 sub_80043C34(uint32 command, const uint8 *response);
sint32 sub_80049534(uint32 position);
uint32 sub_8001FCB4(uint32 object, uint32 time);
uint32 sub_8001F9CC(uint32 object, uint32 time);
uint32 sub_8001FC38(uint32 object, uint32 time);
uint32 sub_80044C44(uint32 destination, uint32 source, uint32 count);
void xport_mips_overflow_exception(uint32 pc);
uint32 sub_8001B36C(uint32 descriptors, uint32 index, uint32 incoming_s1);
uint32 sub_8001D708(uint32 object);
uint32 sub_80043864(uint32 left, uint32 right, uint32 destination);
uint32 sub_80016E64(uint32 matrix);
uint32 sub_8001BE5C(uint32 model, uint32 matrix, uint32 ordering_table);
void sub_8001DCC8(uint32 object, uint32 parent_matrix);
uint32 xport_guest_call_known_registers(uint32 target, uint32 *registers, uint32 known_register_mask);

uint32 sub_800118B4(uint32 payload)
{
    uint32 node, index, head, tail;
    FUNCTION_MARKER(0x800118B4u, "SLUS_005.10");
    node = sub_800116F4(12u);
    index = r_u32(0x80065308u);
    w_u32(node + 8u, payload);
    head = 0x8006ECA0u + index * 12u;
    tail = r_u32(head + 8u);
    w_u32(head + 8u, node);
    head += 4u;
    w_u32(tail, node);
    w_u32(node + 4u, tail);
    w_u32(node, head);
    return node;
}

uint32 sub_8001A994(uint32 object)
{
    uint32 root, count, index = 0u, offset = 12u, value;
    FUNCTION_MARKER(0x8001A994u, "SLUS_005.10");
    root = r_u32(object);
    if (root == 0u)
        return 0u;
    count = r_u32(root + 16u);
    if ((sint32)count <= 0)
        return count;
    do
    {
        (void)sub_8001884C(object + offset);
        root = r_u32(object);
        count = r_u32(root + 16u);
        index += 1u;
        value = (uint32)((sint32)index < (sint32)count);
        offset += 12u;
    } while (value != 0u);
    return value;
}

uint32 sub_80016678(uint32 mode)
{
    uint32 state, callback;
    FUNCTION_MARKER(0x80016678, "SLUS_005.10");
    sub_80017E0C();
    (void)sub_80011834();
    state = sub_80016024(mode);
    w_u32(0x800659C0, state);
    callback = VSyncCallbackPSX(0x80016364);
    state = r_u32(0x800659C0);
    w_u32(state + 0x5DD0, callback);
    w_u8(0x8006F27C, 1);
    w_u8(0x8006F220, 1);
    return 0x8006F208;
}

uint32 sub_80016024(uint32 mode)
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
    uint16 native_word_15;
    uint16 native_word_16;
    uint16 native_word_17;
    uint16 native_word_18;
    uint16 native_word_19;
    uint16 native_word_20;

    uint32 frame_words[54] = {0};
    uint32 state, x, y, buffer, cursor, value, edge_x, edge_y, page, index;
    sint32 screen_x, screen_y;
    uint8 *frame = (uint8 *)frame_words;
    FUNCTION_MARKER(0x80016024, "SLUS_005.10");
    SetDefDispEnv((DISPENV *)(frame + 24), 640, 0, 320, 240);
    screen_x = r_s8(0x8006531C);
    screen_y = r_s8(0x8006531D);
    (native_word_1 = (uint16)(screen_x), (void)memcpy(frame + 32, &native_word_1, sizeof(native_word_1)));
    (native_word_2 = (uint16)(screen_y), (void)memcpy(frame + 34, &native_word_2, sizeof(native_word_2)));
    if (mode != 0)
    {
        SetDefDrawEnv((DRAWENV *)(frame + 88), 640, 0, 320, 240);
        xport_store_u8(frame + 112, 1);
        (void)PutDrawEnvNative((DRAWENV *)(frame + 88));
        xport_store_u8(frame + 51, 9);
        xport_store_u8(frame + 55, 0x2D);
        for (x = 0; x < 320; x += 64)
        {
            page = (x >> 5) & 15;
            (native_word_3 = (uint16)((page | 0x100)), (void)memcpy(frame + 70, &native_word_3, sizeof(native_word_3)));
            xport_store_u8(frame + 60, 0);
            xport_store_u8(frame + 61, 0);
            xport_store_u8(frame + 68, 128);
            xport_store_u8(frame + 69, 0);
            xport_store_u8(frame + 76, 0);
            xport_store_u8(frame + 77, 255);
            xport_store_u8(frame + 84, 128);
            xport_store_u8(frame + 85, 255);
            (native_word_4 = (uint16)(x), (void)memcpy(frame + 56, &native_word_4, sizeof(native_word_4)));
            (native_word_5 = (uint16)(0), (void)memcpy(frame + 58, &native_word_5, sizeof(native_word_5)));
            (native_word_6 = (uint16)((x + 64)), (void)memcpy(frame + 64, &native_word_6, sizeof(native_word_6)));
            (native_word_7 = (uint16)(0), (void)memcpy(frame + 66, &native_word_7, sizeof(native_word_7)));
            (native_word_8 = (uint16)(x), (void)memcpy(frame + 72, &native_word_8, sizeof(native_word_8)));
            (native_word_9 = (uint16)(128), (void)memcpy(frame + 74, &native_word_9, sizeof(native_word_9)));
            (native_word_10 = (uint16)((x + 64)), (void)memcpy(frame + 80, &native_word_10, sizeof(native_word_10)));
            (native_word_11 = (uint16)(128), (void)memcpy(frame + 82, &native_word_11, sizeof(native_word_11)));
            DrawPrimNative(frame + 48, sizeof(POLY_FT4));
            xport_store_u8(frame + 77, 224);
            xport_store_u8(frame + 85, 224);
            (native_word_12 = (uint16)((page | 0x110)), (void)memcpy(frame + 70, &native_word_12, sizeof(native_word_12)));
            xport_store_u8(frame + 60, 0);
            xport_store_u8(frame + 61, 0);
            xport_store_u8(frame + 68, 128);
            xport_store_u8(frame + 69, 0);
            xport_store_u8(frame + 76, 0);
            xport_store_u8(frame + 84, 128);
            (native_word_13 = (uint16)(x), (void)memcpy(frame + 56, &native_word_13, sizeof(native_word_13)));
            (native_word_14 = (uint16)(128), (void)memcpy(frame + 58, &native_word_14, sizeof(native_word_14)));
            (native_word_15 = (uint16)((x + 64)), (void)memcpy(frame + 64, &native_word_15, sizeof(native_word_15)));
            (native_word_16 = (uint16)(128), (void)memcpy(frame + 66, &native_word_16, sizeof(native_word_16)));
            (native_word_17 = (uint16)(x), (void)memcpy(frame + 72, &native_word_17, sizeof(native_word_17)));
            (native_word_18 = (uint16)(240), (void)memcpy(frame + 74, &native_word_18, sizeof(native_word_18)));
            (native_word_19 = (uint16)((x + 64)), (void)memcpy(frame + 80, &native_word_19, sizeof(native_word_19)));
            (native_word_20 = (uint16)(240), (void)memcpy(frame + 82, &native_word_20, sizeof(native_word_20)));
            DrawPrimNative(frame + 48, sizeof(POLY_FT4));
        }
    }
    else
        MoveImage((PSX_RECT *)psx_addr(0x80065660, 8), 640, 0);
    state = sub_8001178C(1, 0x5DD4);
    cursor = state;
    for (buffer = 0; buffer < 2; ++buffer)
        for (y = 0; y < 240; y += 16)
            for (x = 0; x < 320; x += 16)
            {
                w_u8(cursor + 3, 9);
                w_u8(cursor + 7, 0x2C);
                value = (((x + 640) & 1023) >> 6) | 0x100;
                w_u16(cursor + 22, value);
                w_u8(cursor + 4, 128);
                w_u8(cursor + 5, 128);
                w_u8(cursor + 6, 128);
                w_u8(cursor + 12, (x & 63));
                w_u8(cursor + 13, y);
                edge_x = (x & 63) + (x == 304 ? 15 : 16);
                w_u8(cursor + 20, edge_x);
                w_u8(cursor + 21, y);
                w_u8(cursor + 28, (x & 63));
                edge_y = y + (y == 224 ? 15 : 16);
                w_u8(cursor + 29, edge_y);
                edge_x = (x & 63) + (x == 304 ? 15 : 16);
                w_u8(cursor + 36, edge_x);
                edge_y = y + (y == 224 ? 15 : 16);
                w_u8(cursor + 37, edge_y);
                w_u16(cursor + 8, x);
                w_u16(cursor + 10, y);
                w_u16(cursor + 16, (x + 16));
                w_u16(cursor + 18, y);
                w_u16(cursor + 24, x);
                w_u16(cursor + 26, (y + 16));
                w_u16(cursor + 32, (x + 16));
                w_u16(cursor + 34, (y + 16));
                cursor += 40;
            }
    sub_8004D524(160, 120);
    sub_8004D544(256);
    (void)PutDispEnv((DISPENV *)(frame + 24));
    index = r_u32(0x80065308);
    (void)PutDrawEnv((DRAWENV *)psx_addr(0x8006F208 + index * 92, sizeof(DRAWENV)));
    return state;
}

uint32 sub_80016364(void)
{
    uint32 index, state, cursor, value, first, second, brightness, callback, result;
    sint32 x, y;
    uint8 shade;
    SVECTOR rotation = {0};
    MATRIX matrix = {0};
    FUNCTION_MARKER(0x80016364, "SLUS_005.10");
    index = r_u32(0x80065308);
    state = r_u32(0x800659C0);
    cursor = state + index * 12000;
    state = r_u32(0x800659C0);
    rotation.vx = (sint16)r_u16(state + 0x5DC0);
    value = r_u32(state + 0x5DC0);
    rotation.vy = (sint16)(value << 1);
    value = r_u32(state + 0x5DC4);
    brightness = 128 - value;
    if ((sint32)brightness <= 0)
        brightness = 0;
    shade = brightness;
    index = r_u32(0x80065308);
    (void)PutDrawEnv((DRAWENV *)psx_addr(0x8006F208 + index * 92, sizeof(DRAWENV)));
    index = r_u32(0x80065308);
    (void)PutDispEnv((DISPENV *)psx_addr(0x8006F5A0 + index * 20, sizeof(DISPENV)));
    (void)RotMatrixYXZ(&rotation, &matrix);
    SetRotMatrix(&matrix);
    state = r_u32(0x800659C0);
    value = r_u32(state + 0x5DC4);
    xport_gte_write_control(5, 0 - value);
    xport_gte_write_control(6, 0 - value);
    xport_gte_write_control(7, (value << 2) + 256);
    (void)sub_80011A10();
    for (y = -120; y < 120; y += 16)
        for (x = -160; x < 160; x += 16)
        {
            xport_gte_write_data(0, ((uint32)y << 16) | (uint16)x);
            xport_gte_write_data(1, 0);
            xport_gte_write_data(2, ((uint32)y << 16) | (uint16)(x + 16));
            xport_gte_write_data(3, 0);
            xport_gte_write_data(4, ((uint32)(y + 16) << 16) | (uint16)x);
            xport_gte_write_data(5, 0);
            xport_gte_execute(0x00280030);
            w_u8(cursor + 4, shade);
            w_u8(cursor + 5, shade);
            w_u8(cursor + 6, shade);
            w_u32(cursor + 8, xport_gte_read_data(12));
            w_u32(cursor + 16, xport_gte_read_data(13));
            w_u32(cursor + 24, xport_gte_read_data(14));
            xport_gte_write_data(0, ((uint32)(y + 16) << 16) | (uint16)(x + 16));
            xport_gte_write_data(1, 0);
            xport_gte_execute(0x00180001);
            w_u32(cursor + 32, xport_gte_read_data(14));
            first = r_u32(0x80065910);
            second = r_u32(first);
            w_u32(first, cursor & 0xFFFFFF);
            value = r_u8(cursor + 3);
            w_u32(cursor, (value << 24) | second);
            cursor += 40;
        }
    first = r_u32(0x80065910);
    DrawOTag((uint32 *)psx_addr(first, 4));
    state = r_u32(0x800659C0);
    value = r_u32(state + 0x5DC4);
    first = r_u32(state + 0x5DC0);
    callback = r_u32(state + 0x5DD0);
    value += 1;
    first += 34;
    w_u32(state + 0x5DC4, value);
    result = (sint32)value >= 128;
    w_u32(state + 0x5DC0, first);
    w_u32(state + 0x5DCC, result);
    if (callback != 0)
    {
        if (!v8_native_dispatch_bios_callback(callback))
        {
            V8_DEBUG_FPRINTF(stderr, "Untranslated V8 callback at 800165AC: target=%08X\n", callback);
            abort();
        }
    }
    return result;
}

uint32 sub_80043C34(uint32 command, const uint8 *response)
{
    CdlLOC position;
    uint32 result = 1u, flags, threshold;
    FUNCTION_MARKER(0x80043C34u, "SLUS_005.10");
    if ((command & 0xFFu) == 1u)
    {
        flags = xport_load_u8(response + 4u);
        result = flags & 0x80u;
        if (result == 0u)
        {
            position.minute = xport_load_u8(response + 3u);
            flags = xport_load_u8(response + 4u);
            position.sector = 0u;
            position.second = (uint8)flags;
            result = (uint32)CdPosToInt(&position);
            threshold = r_u32(0x80065BE4u);
            if ((sint32)threshold < (sint32)result)
            {
                flags = r_u8(0x80065BE3u);
                if (flags != 0u)
                {
                    (void)CdControl(9u, NULL, NULL);
                    return v8_native_cd_ready_register(0u);
                }
                result = (uint32)CdControl(3u, (uint8 *)psx_addr(0x80065BE0u, 4u), NULL);
            }
        }
    }
    return result;
}

uint32 sub_80018D00(uint32 packet, uint32 image, uint32 output, uint32 x, uint32 y)
{
    FUNCTION_MARKER(0x80018D00u, "SLUS_005.10");
    uint32 result;
    (void)sub_800187E4(image, output, output);
    result = sub_80018C3C(packet, output);
    w_u16(packet + 16u, x);
    w_u16(packet + 18u, y);
    return result;
}

uint32 sub_80018C3C(uint32 packet, uint32 texture)
{
    FUNCTION_MARKER(0x80018C3Cu, "SLUS_005.10");
    uint32 value;
    w_u8(packet + 3u, 1u);
    value = r_u16(texture + 8u);
    w_u8(packet + 11u, 4u);
    w_u8(packet + 15u, 101u);
    w_u32(packet + 4u, (value & 0x9FFu) | 0xE1000400u);
    value = r_u16(texture + 10u);
    w_u16(packet + 22u, value);
    value = r_u16(texture + 2u);
    w_u16(packet + 24u, value);
    value = r_u16(texture + 4u);
    w_u16(packet + 26u, value);
    value = r_u16(texture + 6u);
    w_u16(packet + 20u, value);
    return (uint32)MargePrim(packet, packet + 8u);
}

uint32 sub_8001B36C(uint32 object, uint32 index, uint32 incoming_s1)
{
    FUNCTION_MARKER(0x8001B36Cu, "SLUS_005.10");
    uint32 entry = object + 12u * (index & 0xFFFFu) + 12u, base, table, image;
    if (r_u16(entry) == 0u)
    {
        base = r_u32(object);
        table = r_u32(base + 20u);
        image = r_u32(table + 4u * (index & 0xFFFFu));
        (void)sub_800187E4(image, entry, incoming_s1);
    }
    return entry;
}

uint32 sub_8001AB98(uint32 object, uint32 index)
{
    FUNCTION_MARKER(0x8001AB98u, "SLUS_005.10");
    uint32 base = r_u32(object + 4u), offset;
    if (base == 0u)
        return 0u;
    offset = r_u32(base + 4u * (index & 0xFFFFu) + 4u);
    if (offset == 0u)
        return 0u;
    return base + offset;
}

static uint32 v8_native_count_sign_bits(uint32 value)
{
    uint32 count = 0u;
    uint32 bits = (value & 0x80000000u) != 0u ? ~value : value;
    while (count < 32u && (bits & 0x80000000u) == 0u)
    {
        bits <<= 1;
        ++count;
    }
    return count;
}

uint32 sub_80016A20(uint32 vector)
{
    uint64 pair;
    FUNCTION_MARKER(0x80016A20, "SLUS_005.10");
    pair = sub_800171D4(vector, vector);
    return sub_800170C8(pair, pair >> 32);
}

uint64 sub_800171D4(uint32 first_vector, uint32 second_vector)
{
    sint32 left, right;
    uint64 first, second, third;
    FUNCTION_MARKER(0x800171D4u, "SLUS_005.10");
    left = (sint32)r_u32(first_vector);
    right = (sint32)r_u32(second_vector);
    first = (uint64)((sint64)left * (sint64)right);
    left = (sint32)r_u32(first_vector + 4u);
    right = (sint32)r_u32(second_vector + 4u);
    second = (uint64)((sint64)left * (sint64)right);
    left = (sint32)r_u32(first_vector + 8u);
    right = (sint32)r_u32(second_vector + 8u);
    third = (uint64)((sint64)left * (sint64)right);
    return first + second + third;
}

uint32 sub_80044D9C(uint32 destination, uint32 source, uint32 count)
{
    uint32 original = destination, value, word1, word2, word3, offset, address, checked_result;
    int branch;
    FUNCTION_MARKER(0x80044D9Cu, "SLUS_005.10");
    if ((sint32)source >= (sint32)destination)
        return sub_80044C44(destination, source, count);
    branch = count == 0u;
    checked_result = destination + count;
    if ((((destination ^ checked_result) & (count ^ checked_result)) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x80044DACu);
    destination = checked_result;
    if (branch)
        return original;
    checked_result = source + count;
    if ((((source ^ checked_result) & (count ^ checked_result)) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x80044DB0u);
    source = checked_result;
    while ((source & 3u) != 0u)
    {
        offset = destination & 3u;
        value = r_u8(source - 1u);
        checked_result = source + 0xFFFFFFFFu;
        if ((((source ^ checked_result) & (0xFFFFFFFFu ^ checked_result)) & 0x80000000u) != 0u)
            xport_mips_overflow_exception(0x80044DC4u);
        source = checked_result;
        w_u8(destination - 1u, value);
        checked_result = count + 0xFFFFFFFFu;
        if ((((count ^ checked_result) & (0xFFFFFFFFu ^ checked_result)) & 0x80000000u) != 0u)
            xport_mips_overflow_exception(0x80044DCCu);
        count = checked_result;
        branch = count != 0u;
        checked_result = destination + 0xFFFFFFFFu;
        if ((((destination ^ checked_result) & (0xFFFFFFFFu ^ checked_result)) & 0x80000000u) != 0u)
            xport_mips_overflow_exception(0x80044DD4u);
        destination = checked_result;
        if (!branch)
            return original;
    }
    offset = destination & 3u;
    count -= 16u;
    if (offset == 0u)
    {
        while ((sint32)count >= 0)
        {
            value = r_u32(source - 4u);
            word1 = r_u32(source - 8u);
            word2 = r_u32(source - 12u);
            word3 = r_u32(source - 16u);
            w_u32(destination - 4u, value);
            w_u32(destination - 8u, word1);
            w_u32(destination - 12u, word2);
            w_u32(destination - 16u, word3);
            checked_result = source + 0xFFFFFFF0u;
            if ((((source ^ checked_result) & (0xFFFFFFF0u ^ checked_result)) & 0x80000000u) != 0u)
                xport_mips_overflow_exception(0x80044E10u);
            source = checked_result;
            checked_result = count + 0xFFFFFFF0u;
            if ((((count ^ checked_result) & (0xFFFFFFF0u ^ checked_result)) & 0x80000000u) != 0u)
                xport_mips_overflow_exception(0x80044E14u);
            count = checked_result;
            branch = (sint32)count >= 0;
            checked_result = destination + 0xFFFFFFF0u;
            if ((((destination ^ checked_result) & (0xFFFFFFF0u ^ checked_result)) & 0x80000000u) != 0u)
                xport_mips_overflow_exception(0x80044E1Cu);
            destination = checked_result;
            if (!branch)
                break;
        }
        count += 12u;
        while ((sint32)count >= 0)
        {
            value = r_u32(source - 4u);
            checked_result = source + 0xFFFFFFFCu;
            if ((((source ^ checked_result) & (0xFFFFFFFCu ^ checked_result)) & 0x80000000u) != 0u)
                xport_mips_overflow_exception(0x80044E30u);
            source = checked_result;
            w_u32(destination - 4u, value);
            checked_result = count + 0xFFFFFFFCu;
            if ((((count ^ checked_result) & (0xFFFFFFFCu ^ checked_result)) & 0x80000000u) != 0u)
                xport_mips_overflow_exception(0x80044E38u);
            count = checked_result;
            branch = (sint32)count >= 0;
            checked_result = destination + 0xFFFFFFFCu;
            if ((((destination ^ checked_result) & (0xFFFFFFFCu ^ checked_result)) & 0x80000000u) != 0u)
                xport_mips_overflow_exception(0x80044E40u);
            destination = checked_result;
            if (!branch)
                break;
        }
        count += 4u;
        branch = (sint32)count <= 0;
        checked_result = source - count;
        if ((((source ^ count) & (source ^ checked_result)) & 0x80000000u) != 0u)
            xport_mips_overflow_exception(0x80044E4Cu);
        source = checked_result;
        if (branch)
            return original;
        offset = source & 3u;
        value = r_masked_u32(source & ~3u, (15u << offset) & 15u) >> (8u * offset);
        checked_result = destination - count;
        if ((((destination ^ count) & (destination ^ checked_result)) & 0x80000000u) != 0u)
            xport_mips_overflow_exception(0x80044E54u);
        destination = checked_result;
        offset = destination & 3u;
        w_masked_u32(destination & ~3u, value << (8u * offset), (15u << offset) & 15u);
        return original;
    }
    while ((sint32)count >= 0)
    {
        value = r_u32(source - 4u);
        word1 = r_u32(source - 8u);
        word2 = r_u32(source - 12u);
        word3 = r_u32(source - 16u);
        address = destination - 4u;
        offset = address & 3u;
        w_masked_u32(address & ~3u, value << (8u * offset), (15u << offset) & 15u);
        address = destination - 1u;
        offset = address & 3u;
        w_masked_u32(address & ~3u, value >> (8u * (3u - offset)), (1u << (offset + 1u)) - 1u);
        address = destination - 8u;
        offset = address & 3u;
        w_masked_u32(address & ~3u, word1 << (8u * offset), (15u << offset) & 15u);
        address = destination - 5u;
        offset = address & 3u;
        w_masked_u32(address & ~3u, word1 >> (8u * (3u - offset)), (1u << (offset + 1u)) - 1u);
        address = destination - 12u;
        offset = address & 3u;
        w_masked_u32(address & ~3u, word2 << (8u * offset), (15u << offset) & 15u);
        address = destination - 9u;
        offset = address & 3u;
        w_masked_u32(address & ~3u, word2 >> (8u * (3u - offset)), (1u << (offset + 1u)) - 1u);
        address = destination - 16u;
        offset = address & 3u;
        w_masked_u32(address & ~3u, word3 << (8u * offset), (15u << offset) & 15u);
        address = destination - 13u;
        offset = address & 3u;
        w_masked_u32(address & ~3u, word3 >> (8u * (3u - offset)), (1u << (offset + 1u)) - 1u);
        checked_result = source + 0xFFFFFFF0u;
        if ((((source ^ checked_result) & (0xFFFFFFF0u ^ checked_result)) & 0x80000000u) != 0u)
            xport_mips_overflow_exception(0x80044E98u);
        source = checked_result;
        checked_result = count + 0xFFFFFFF0u;
        if ((((count ^ checked_result) & (0xFFFFFFF0u ^ checked_result)) & 0x80000000u) != 0u)
            xport_mips_overflow_exception(0x80044E9Cu);
        count = checked_result;
        branch = (sint32)count >= 0;
        checked_result = destination + 0xFFFFFFF0u;
        if ((((destination ^ checked_result) & (0xFFFFFFF0u ^ checked_result)) & 0x80000000u) != 0u)
            xport_mips_overflow_exception(0x80044EA4u);
        destination = checked_result;
        if (!branch)
            break;
    }
    count += 12u;
    while ((sint32)count >= 0)
    {
        value = r_u32(source - 4u);
        checked_result = source + 0xFFFFFFFCu;
        if ((((source ^ checked_result) & (0xFFFFFFFCu ^ checked_result)) & 0x80000000u) != 0u)
            xport_mips_overflow_exception(0x80044EB8u);
        source = checked_result;
        address = destination - 4u;
        offset = address & 3u;
        w_masked_u32(address & ~3u, value << (8u * offset), (15u << offset) & 15u);
        address = destination - 1u;
        offset = address & 3u;
        w_masked_u32(address & ~3u, value >> (8u * (3u - offset)), (1u << (offset + 1u)) - 1u);
        checked_result = count + 0xFFFFFFFCu;
        if ((((count ^ checked_result) & (0xFFFFFFFCu ^ checked_result)) & 0x80000000u) != 0u)
            xport_mips_overflow_exception(0x80044EC4u);
        count = checked_result;
        branch = (sint32)count >= 0;
        checked_result = destination + 0xFFFFFFFCu;
        if ((((destination ^ checked_result) & (0xFFFFFFFCu ^ checked_result)) & 0x80000000u) != 0u)
            xport_mips_overflow_exception(0x80044ECCu);
        destination = checked_result;
        if (!branch)
            break;
    }
    count += 4u;
    while (count != 0u)
    {
        value = (uint32)(sint32)(sint8)r_u8(source - 1u);
        checked_result = source + 0xFFFFFFFFu;
        if ((((source ^ checked_result) & (0xFFFFFFFFu ^ checked_result)) & 0x80000000u) != 0u)
            xport_mips_overflow_exception(0x80044EE0u);
        source = checked_result;
        w_u8(destination - 1u, value);
        checked_result = count + 0xFFFFFFFFu;
        if ((((count ^ checked_result) & (0xFFFFFFFFu ^ checked_result)) & 0x80000000u) != 0u)
            xport_mips_overflow_exception(0x80044EE8u);
        count = checked_result;
        branch = count != 0u;
        checked_result = destination + 0xFFFFFFFFu;
        if ((((destination ^ checked_result) & (0xFFFFFFFFu ^ checked_result)) & 0x80000000u) != 0u)
            xport_mips_overflow_exception(0x80044EF0u);
        destination = checked_result;
        if (!branch)
            break;
    }
    return original;
}

uint32 sub_8001FCB4(uint32 object, uint32 time)
{
    uint32 result, child;
    uint32 masked_time = time & 0xFFFFu;
    FUNCTION_MARKER(0x8001FCB4u, "SLUS_005.10");
    result = sub_8001F9CC(object, masked_time);
    if ((sint32)result >= 0)
    {
        child = r_u32(object + 56u);
        if (child != 0u)
            result = sub_8001FC38(child, masked_time);
    }
    return result;
}

uint32 sub_8001F9CC(uint32 object, uint32 time)
{
    uint32 record, flags, stream, auxiliary = 0u, modified = 0u, target, value, other, third, word, offset, address;
    uint32 callback_result;
    FUNCTION_MARKER(0x8001F9CCu, "SLUS_005.10");
    record = r_u32(object + 96u);
    if (record == 0u)
        return 0u;
    value = r_u16(object + 70u);
    other = r_u16(record);
    if (((time - value) & 0xFFFFu) < other)
        return 0u;
    do
    {
        record = r_u32(object + 96u);
        flags = (uint32)(sint32)(sint16)r_u16(record + 2u);
        stream = record + 4u;
        if ((sint32)flags < 0)
        {
            value = r_u16(object + 70u);
            other = r_u16(record);
            record = r_u32(object + 96u);
            target = r_u32(object + 100u);
            value += other;
            record += flags;
            w_u16(object + 70u, value);
            w_u32(object + 96u, record);
            if (target != 0u)
            {
                if (target == 0x8003733Cu)
                    callback_result = sub_8003733C(object, 5u, 0u, stream);
                else if (target == 0x80030F34u)
                    callback_result = sub_80030F34(object, 5u, 0u, stream);
                else if (target == 0x8003A084u)
                    callback_result = sub_8003A084(object, 5u, 0u, object);
                else if (target == 0x8002B98Cu)
                    callback_result = sub_8002B98C(object, 5u, 0u, 0u);
                else if (target == 0x8002BDD0u)
                    callback_result = sub_8002BDD0(object, 5u, 0u, 0u);
                else
                    callback_result = v8_native_terrain_call3(target, object, 5u, 0u);
                value = callback_result;
            }
            else
                value = 0u;
            if ((sint32)value < 0)
                return 0xFFFFFFFFu;
        }
        else
        {
            if ((flags & 1u) != 0u)
            {
                address = record + 7u;
                offset = address & 3u;
                word = r_u32(address & ~3u) << (8u * (3u - offset));
                address = record + 4u;
                offset = address & 3u;
                word = (word & (offset == 0u ? 0u : 0xFFFFFFFFu << (8u * (4u - offset)))) | (r_u32(address & ~3u) >> (8u * offset));
                other = (uint32)(sint32)(sint16)r_u16(record + 8u);
                address = object + 67u;
                offset = address & 3u;
                w_masked_u32(address & ~3u, word >> (8u * (3u - offset)), (1u << (offset + 1u)) - 1u);
                address = object + 64u;
                offset = address & 3u;
                w_masked_u32(address & ~3u, word << (8u * offset), (15u << offset) & 15u);
                w_u16(object + 68u, other);
                stream = record + 12u;
                modified = 1u;
            }
            if ((flags & 2u) != 0u)
            {
                value = r_u32(stream);
                other = r_u32(stream + 4u);
                third = r_u32(stream + 8u);
                w_u32(object + 72u, value);
                w_u32(object + 76u, other);
                w_u32(object + 80u, third);
                stream += 12u;
                modified = 1u;
            }
            if ((flags & 8u) != 0u)
            {
                other = (uint32)(sint32)(sint16)r_u16(stream + 0u);
                value = r_u32(object + 72u);
                w_u32(object + 72u, value + other);
                other = (uint32)(sint32)(sint16)r_u16(stream + 2u);
                value = r_u32(object + 76u);
                w_u32(object + 76u, value + other);
                other = (uint32)(sint32)(sint16)r_u16(stream + 4u);
                value = r_u32(object + 80u);
                modified = 1u;
                stream += 8u;
                w_u32(object + 80u, value + other);
            }
            if ((flags & 16u) != 0u)
            {
                do
                {
                    value = r_u32(object + 88u);
                    record = r_u32(object + 48u);
                    other = r_u16(stream + 2u);
                    third = r_u16(record + 42u);
                    word = r_u16(stream);
                    value = sub_8001B36C(value, (third + other) & 0xFFFFu, stream);
                    record = r_u32(object + 48u);
                    stream += 4u;
                    w_u32(record + 44u + ((word & 0x7FFFu) << 2), value);
                } while ((word & 0x8000u) == 0u);
            }
            if ((flags & 32u) != 0u)
            {
                auxiliary = stream;
                stream += 8u;
                modified = 1u;
            }
            value = stream + 4u;
            if ((flags & 64u) != 0u)
            {
                record = r_u32(object + 48u);
                w_u32(record + 8u, value);
                value = r_u32(stream);
                stream += (value << 3) + 4u;
            }
            w_u32(object + 96u, stream);
        }
        record = r_u32(object + 96u);
        value = r_u16(object + 70u);
        other = r_u16(record);
    } while (((time - value) & 0xFFFFu) >= other);
    if (modified != 0u)
    {
        (void)sub_8001D708(object);
        if (auxiliary != 0u)
        {
            (void)sub_80043864(object + 16u, auxiliary, object + 16u);
            value = r_u16(auxiliary);
            w_u16(object + 34u, value);
        }
    }
    return 0u;
}

void sub_8001DCC8(uint32 object, uint32 parent_matrix)
{
    FUNCTION_MARKER(0x8001DCC8, "SLUS_005.10");
    render_node_tree(object, (const MATRIX *)psx_addr(parent_matrix, sizeof(MATRIX)));
}

void render_node_tree(uint32 object, const MATRIX *parent_matrix)
{
    uint32 native_word_1;
    uint32 native_word_2;
    uint32 native_word_3;
    uint32 native_word_4;
    uint16 native_word_5;
    uint32 native_word_6;
    uint32 native_word_7;
    uint32 native_word_8;
    uint32 native_word_9;
    uint32 native_word_10;
    uint32 native_word_11;
    uint32 native_word_12;
    uint32 native_word_13;
    uint32 native_word_14;
    uint32 native_word_15;
    uint16 native_word_16;

    MATRIX composed, alternate_matrix = {0};
    uint8 *primary_bytes = (uint8 *)&composed;
    uint8 *alternate_bytes = (uint8 *)&alternate_matrix;
    MATRIX *matrix = &composed;
    uint32 result, flags, value, first, second, third, fourth, child, model;
    do
    {
        (void)CompMatrixLV((MATRIX *)parent_matrix, (MATRIX *)psx_addr(object + 16u, 32u), &composed);
        flags = r_u32(object);
        result = flags & 0x400u;
        if ((flags & 16u) != 0u)
        {
            if (result != 0u)
            {
                first = r_u32(object + 16u);
                second = r_u32(object + 20u);
                third = r_u32(object + 24u);
                fourth = r_u32(object + 28u);
                (native_word_1 = (uint32)(first), (void)memcpy(alternate_bytes + 0u, &native_word_1, sizeof(native_word_1)));
                (native_word_2 = (uint32)(second), (void)memcpy(alternate_bytes + 4u, &native_word_2, sizeof(native_word_2)));
                (native_word_3 = (uint32)(third), (void)memcpy(alternate_bytes + 8u, &native_word_3, sizeof(native_word_3)));
                (native_word_4 = (uint32)(fourth), (void)memcpy(alternate_bytes + 12u, &native_word_4, sizeof(native_word_4)));
                value = (uint32)(sint32)(sint16)r_u16(object + 32u);
                (native_word_5 = (uint16)(value), (void)memcpy(alternate_bytes + 16u, &native_word_5, sizeof(native_word_5)));
                first = (memcpy(&native_word_6, primary_bytes + 20u, sizeof(native_word_6)), native_word_6);
                second = (memcpy(&native_word_7, primary_bytes + 24u, sizeof(native_word_7)), native_word_7);
                third = (memcpy(&native_word_8, primary_bytes + 28u, sizeof(native_word_8)), native_word_8);
                (native_word_9 = (uint32)(first), (void)memcpy(alternate_bytes + 20u, &native_word_9, sizeof(native_word_9)));
                (native_word_10 = (uint32)(second), (void)memcpy(alternate_bytes + 24u, &native_word_10, sizeof(native_word_10)));
                (native_word_11 = (uint32)(third), (void)memcpy(alternate_bytes + 28u, &native_word_11, sizeof(native_word_11)));
                matrix = &alternate_matrix;
            }
            else
            {
                value = (uint32)(sint32)(sint16)r_u16(object + 34u);
                if (value != 0u)
                    v8_native_16E64(matrix);
                else
                {
                    first = r_u32(0x8006F660u + 0u);
                    second = r_u32(0x8006F660u + 4u);
                    third = r_u32(0x8006F660u + 8u);
                    (native_word_12 = (uint32)(first), (void)memcpy(primary_bytes + 0u, &native_word_12, sizeof(native_word_12)));
                    (native_word_13 = (uint32)(second), (void)memcpy(primary_bytes + 4u, &native_word_13, sizeof(native_word_13)));
                    (native_word_14 = (uint32)(third), (void)memcpy(primary_bytes + 8u, &native_word_14, sizeof(native_word_14)));
                    fourth = r_u32(0x8006F66Cu);
                    value = (uint32)(sint32)(sint16)r_u16(0x8006F670u);
                    (native_word_15 = (uint32)(fourth), (void)memcpy(primary_bytes + 12u, &native_word_15, sizeof(native_word_15)));
                    (native_word_16 = (uint16)(value), (void)memcpy(primary_bytes + 16u, &native_word_16, sizeof(native_word_16)));
                }
            }
        }
        model = r_u32(object + 48u);
        if (model != 0u)
        {
            value = r_u32(0x80065910u);
            (void)v8_native_1BE5C(model, matrix, value);
        }
        child = r_u32(object + 56u);
        if (child != 0u)
            render_node_tree(child, &composed);
        object = r_u32(object + 52u);
        matrix = &composed;
    } while (object != 0u);
}


uint32 build_native_sprite_packet(uint8 *packet, const uint8 *texture)
{
    uint16 native_word_1;
    uint32 native_word_2;
    uint16 native_word_3;
    uint16 native_word_4;
    uint16 native_word_5;
    uint16 native_word_6;
    uint16 native_word_7;
    uint16 native_word_8;
    uint16 native_word_9;
    uint16 native_word_10;

    uint32 value;
    packet[3] = 1u;
    value = (memcpy(&native_word_1, texture + 8u, sizeof(native_word_1)), native_word_1);
    packet[11] = 4u;
    packet[15] = 101u;
    (native_word_2 = (uint32)((value & 0x9FFu) | 0xE1000400u), (void)memcpy(packet + 4u, &native_word_2, sizeof(native_word_2)));
    value = (memcpy(&native_word_3, texture + 10u, sizeof(native_word_3)), native_word_3);
    (native_word_4 = (uint16)value, (void)memcpy(packet + 22u, &native_word_4, sizeof(native_word_4)));
    value = (memcpy(&native_word_5, texture + 2u, sizeof(native_word_5)), native_word_5);
    (native_word_6 = (uint16)value, (void)memcpy(packet + 24u, &native_word_6, sizeof(native_word_6)));
    value = (memcpy(&native_word_7, texture + 4u, sizeof(native_word_7)), native_word_7);
    (native_word_8 = (uint16)value, (void)memcpy(packet + 26u, &native_word_8, sizeof(native_word_8)));
    value = (memcpy(&native_word_9, texture + 6u, sizeof(native_word_9)), native_word_9);
    (native_word_10 = (uint16)value, (void)memcpy(packet + 20u, &native_word_10, sizeof(native_word_10)));
    return MargePrimNative((uint32 *)packet, (uint32 *)(packet + 8u));
}

uint32 build_textured_sprite(uint8 *packet, uint32 image, uint8 *output, uint32 x, uint32 y)
{
    uint16 native_word_1;
    uint16 native_word_2;

    uint32 result;
    load_texture_descriptor(image, output, NULL);
    result = build_native_sprite_packet(packet, output);
    (native_word_1 = (uint16)x, (void)memcpy(packet + 16u, &native_word_1, sizeof(native_word_1)));
    (native_word_2 = (uint16)y, (void)memcpy(packet + 18u, &native_word_2, sizeof(native_word_2)));
    return result;
}
