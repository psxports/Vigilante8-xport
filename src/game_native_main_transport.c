#include "batch.h"
#include "game_diagnostics.h"
#include "psx.h"
#include "xport.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

uint32 sub_80011ADC(uint32 path);
void sub_80045088(uint32 address);
uint32 sub_8001FE50(uint32 list, uint32 object);
void v8_native_module_entry3(uint32 module, const char *filename, uint32 text, uint32 flags);
void v8_native_level_callback3(uint32 callback, uint32 object, uint32 mode, uint32 value);

uint32 sub_80022C54(uint32 object)
{
    uint32 node, next;
    FUNCTION_MARKER(0x80022C54, "SLUS_005.10");
    node = r_u32(0x80065A70u);
    next = r_u32(node);
    w_u32(next + 4u, 0x80065A70u);
    w_u32(0x80065A70u, next);
    w_u32(node + 8u, object);
    return node;
}

uint32 sub_8003FC94(uint32 object)
{
    uint32 descriptor;
    uint32 type;
    uint32 table;
    uint32 index;
    uint32 count = 0;
    FUNCTION_MARKER(0x8003FC94, "SLUS_005.10");
    descriptor = r_u32(object + 88);
    type = r_u16(object + 10);
    table = r_u32(descriptor);
    index = r_u16(table + 28 * type + 54);
    while (index != 0xFFFF)
    {
        uint32 entry = table + 28 * index;
        uint32 kind = r_u16(entry + 28);
        if ((kind >> 8) == 255 && kind != 0xFFFF)
        {
            index = r_u16(entry + 54);
            ++count;
        }
        else
        {
            index = r_u16(entry + 52);
        }
    }
    return count;
}

uint32 sub_8001EC48(uint32 object)
{
    uint32 child, result = 0u;
    FUNCTION_MARKER(0x8001EC48, "SLUS_005.10");
    child = r_u32(object + 56u);
    while (child != 0u)
    {
        uint32 child_result = sub_8001EC48(child);
        child = r_u32(child + 52u);
        result |= child_result;
    }
    if (result != 0u)
        w_u32(object, r_u32(object) | 0x800u);
    return result | (r_u32(object + 92u) != 0u);
}

uint32 sub_8001FE50(uint32 list, uint32 object)
{
    FUNCTION_MARKER(0x8001FE50u, "SLUS_005.10");
    uint32 node = r_u32(0x80065A70u), previous, tail;
    previous = r_u32(node);
    w_u32(previous + 4u, 0x80065A70u);
    w_u32(0x80065A70u, previous);
    w_u32(node + 8u, object);
    tail = r_u32(list + 8u);
    w_u32(list + 8u, node);
    w_u32(tail, node);
    w_u32(node + 4u, tail);
    w_u32(node, list + 4u);
    return node;
}

static uint32 sub_80019C0C(uint32 font, uint32 text, uint32 x, uint32 y, uint32 *ordering);

uint32 sub_80019D10(uint32 message, uint32 font, uint32 *ordering, uint32 ticks)
{
    sint32 lifetime, offset, remaining, x, y;
    uint32 position, first, second, intensity, elapsed, cursor;
    FUNCTION_MARKER(0x80019D10, "SLUS_005.10");
    lifetime = r_s16(message);
    if (lifetime == 0)
        return 0;
    intensity = lifetime * 2 < 128 ? lifetime * 2 : 128;
    offset = r_s16(message + 2);
    cursor = r_u16(message + 2);
    position = message + (uint32)(offset / 4) + 8;
    first = r_u8(position);
    second = r_u8(position + 1);
    w_u8(position, (cursor & 2) != 0 ? 95 : 0);
    w_u8(position + 1, 0);
    w_u8(font + 4, intensity);
    w_u8(font + 5, intensity);
    w_u8(font + 6, intensity);
    x = r_s16(message + 4);
    y = r_s16(message + 6);
    (void)sub_80019C0C(font, message + 8, x, y, ordering);
    w_u8(position, first);
    w_u8(position + 1, second);
    elapsed = r_u16(message + 2);
    lifetime = r_s16(message);
    remaining = (uint32)lifetime - ticks;
    w_u16(message + 2, elapsed + ticks);
    w_u16(message, remaining > 0 ? remaining : 0);
    return 1;
}

uint32 sub_80018F7C(uint32 overlay, uint32 *ordering)
{
    uint32 chain, previous, tail, tag;
    FUNCTION_MARKER(0x80018F7Cu, "SLUS_005.10");
    chain = r_u32(overlay + (r_u32(0x80065308) << 2));
    previous = *ordering;
    tail = r_u32(chain);
    *ordering = (chain + 4) & 0xFFFFFF;
    tag = ((uint32)r_u8(tail + 3) << 24) | previous;
    w_u32(tail, tag);
    return tag;
}

static sint32 hud_divide(sint32 value, sint32 denominator)
{
    if (denominator == 0)
        return value < 0 ? 1 : -1;
    if (value == (-2147483647 - 1) && denominator == -1)
        return value;
    return value / denominator;
}

static void hud_add_packet(uint32 *ordering, uint32 packet)
{
    AddPrim(ordering, psx_addr(packet, 4));
}

void sub_8002AD30(uint32 player, uint32 *ordering, sint32 x, sint32 y)
{
    uint32 node, next;
    FUNCTION_MARKER(0x8002AD30, "SLUS_005.10");
    node = r_u32(0x80065A18);
    next = r_u32(node);
    while (next != 0)
    {
        uint32 object = r_u32(node + 8);
        if (object != player && r_u8(object + 4) != 3 && (r_u32(object) & 0x4000) != 0)
        {
            sint32 dx, dz, distance, tx, ty, first, second;
            uint32 cursor, packet, color, target;
            dx = (sint32)(r_u32(object + 72) - r_u32(player + 36));
            cursor = (r_u32(0x800656C0) + 1) & 63;
            w_u32(0x800656C0, cursor);
            packet = 0x800A2BB8 + cursor * 16;
            dx /= 131072;
            dz = (sint32)(r_u32(object + 80) - r_u32(player + 44));
            dz /= 131072;
            distance = (sint32)((uint32)dx * (uint32)dx + (uint32)dz * (uint32)dz);
            if (distance >= 730)
            {
                sint32 scale = hud_divide(110592, SquareRoot0(distance));
                dx = (sint32)((uint32)dx * (uint32)scale) / 4096;
                dz = (sint32)((uint32)dz * (uint32)scale) / 4096;
            }
            target = r_u32(player + 228);
            color = 0x600000FF;
            if (target == object)
                color = 0x6000FF00;
            else if (r_s16(object + 6) < 0 && r_s8(0x80065319) == 4)
                color = 0x60808080;
            w_u32(packet + 4, color);
            first = r_s16(player + 16);
            second = r_s16(player + 28);
            tx = (sint32)((uint32)first * (uint32)dx + (uint32)second * (uint32)dz);
            w_u16(packet + 8, (uint32)x + (uint32)(tx / 4096));
            first = r_s16(player + 20);
            second = r_s16(player + 32);
            ty = (sint32)((uint32)first * (uint32)dx + (uint32)second * (uint32)dz);
            w_u16(packet + 10, (uint32)y - (uint32)(ty / 4096));
            hud_add_packet(ordering, packet);
        }
        node = next;
        next = r_u32(next);
    }
}

static uint32 sub_80018CB8(uint32 packet, uint32 sprite)
{
    uint32 result;
    FUNCTION_MARKER(0x80018CB8, "SLUS_005.10");
    w_u32(packet + 4, (r_u16(sprite + 8) & 0x9FF) | 0xE1000400);
    w_u16(packet + 22, r_u16(sprite + 10));
    w_u16(packet + 24, r_u16(sprite + 2));
    w_u16(packet + 26, r_u16(sprite + 4));
    result = r_u16(sprite + 6);
    w_u16(packet + 20, result);
    return result;
}

uint32 sub_800116F4(uint32 bytes);
uint32 sub_800118B4(uint32 allocation);

static uint32 sub_80019C0C(uint32 font, uint32 text, uint32 x, uint32 y, uint32 *ordering)
{
    uint32 allocation, tail, head;
    FUNCTION_MARKER(0x80019C0C, "SLUS_005.10");
    allocation = sub_80019458(font, text, x, y);
    tail = r_u32(allocation);
    head = *ordering;
    *ordering = (allocation + 4) & 0xFFFFFF;
    w_u32(tail, ((uint32)r_u8(tail + 3) << 24) | head);
    return sub_800118B4(allocation);
}

uint32 v8_native_terrain_call3(uint32 callback, uint32 object, uint32 mode, uint32 value);

static sint32 hud_ammo_argument(void *context, PsxFormatArgumentKind kind, PsxFormatArgument *argument)
{
    uint32 *state = context;
    if (state[1] != 0 || kind != PSX_FORMAT_SIGNED_WORD)
        return 0;
    state[1] = 1;
    argument->value = state[0];
    return 1;
}

static void hud_ammo_text(uint32 destination, uint32 count)
{
    static const char expected[] = "%02i";
    uint32 i, arguments[2] = {count, 0};
    for (i = 0; i < sizeof(expected); ++i)
        if (r_u8(0x800656F0 + i) != (uint8)expected[i])
        {
            V8_DEBUG_FPRINTF(stderr, "Unsupported modified HUD format\n");
            abort();
        }
    for (i = 0; i < 3; ++i)
        if (r_u32(0x80065214 + i * 4) != 0)
        {
            V8_DEBUG_FPRINTF(stderr, "Unsupported modified HUD format defaults\n");
            abort();
        }
    (void)psx_format_arguments(xport_guest_ref(destination), xport_guest_ref(0x800656F0), xport_guest_ref(0x80065214), hud_ammo_argument, arguments);
}

uint32 sub_8002AF98(uint32 player, uint32 view, uint32 *ordering)
{
    const uint32 text = 0x801FFEB8;
    uint32 layout, index, selected, weapon, packet, i, value, callback, kind;
    uint32 font, cursor, stride, count = 0, offset = 0, timer, target, sprite;
    uint32 first, second, third, a, b, c, health, maximum, damage, width, head, tail, tag;
    sint32 x, y, bar;
    FUNCTION_MARKER(0x8002AF98, "SLUS_005.10");
    index = r_u32(0x80065308);
    layout = 0x8005E9E4 + view * 20;
    selected = r_u8(player + 179);
    weapon = r_u32(player + 272 + selected * 4);
    packet = 0x800A28AC + index * 116;
    for (i = 0; i < 4; ++i)
    {
        w_u16(packet + 8, r_u16(layout + i * 4));
        w_u16(packet + 10, r_u16(layout + i * 4 + 2));
        packet += 28;
    }
    if (weapon != 0)
    {
        hud_ammo_text(text, r_u16(weapon + 12));
        callback = r_u32(weapon + 100);
        kind = callback != 0 ? v8_native_terrain_call3(callback, weapon, 13, 0) : 0;
        index = r_u32(0x80065308);
        value = r_u16(0x80065BAE);
        packet = 0x800A2FB8 + index * 28;
        w_u8(packet + 21, (value >> 8) + (kind << 4));
        index = r_u32(0x80065308);
        value = r_u16(layout + 8);
        packet = 0x800A2FB8 + index * 28;
        w_u16(packet + 16, value + 2);
        w_u16(packet + 18, r_u16(layout + 10) + 12);
        hud_add_packet(ordering, packet);
        font = r_u32(0x80065B80);
        x = r_s16(layout + 8);
        y = r_s16(layout + 10);
        (void)sub_80019C0C(font, text, x + 52, y + 12, ordering);
    }
    for (i = 0; i < 3; ++i)
    {
        if (r_u32(player + 272 + i * 4) != 0)
        {
            selected = r_u8(player + 179);
            index = r_u32(0x80065308);
            packet = (i == selected ? 0x800A2A30 : 0x800A2AD8) + i * 56;
            if (index != 0)
                packet += 28;
            w_u16(packet + 16, r_u16(layout + 8) + 1 + i * 16);
            w_u16(packet + 18, r_u16(layout + 10) - 2);
            hud_add_packet(ordering, packet);
        }
    }
    cursor = player;
    stride = 0;
    do
    {
        timer = r_u16(cursor + 284);
        if (timer != 0)
        {
            index = r_u32(0x80065308);
            if ((sint32)view < 4)
            {
                value = r_u16(layout);
                offset += 24;
                packet = 0x800A2990 + stride + index * 28;
                w_u16(packet + 8, value - offset);
                value = r_u16(layout + 2);
                ++count;
            }
            else
            {
                packet = 0x800A2990 + stride + index * 28;
                w_u16(packet + 8, view == 4 ? 8 : 128);
                index = r_u32(0x80065308);
                offset += 24;
                value = 80 + count * 16;
                ++count;
                packet = 0x800A2990 + stride + index * 28;
            }
            w_u16(packet + 10, value);
            timer = r_u16(cursor + 284);
            if (timer >= 301 || (timer & 31) >= 21)
            {
                index = r_u32(0x80065308);
                hud_add_packet(ordering, 0x800A2988 + stride + index * 28);
            }
        }
        cursor += 2;
        stride += 56;
    } while ((sint32)cursor < (sint32)(player + 6));
    if (r_u16(player + 12) != 0)
    {
        if (r_u8(player + 208) == 12)
        {
            health = r_u16(player + 12);
            maximum = r_u16(player + 14);
            bar = hud_divide(health * 39, maximum) + 3;
        }
        else
        {
            first = r_u32(player + 236);
            second = r_u32(player + 240);
            third = r_u32(player + 244);
            a = r_u16(first + 12);
            b = r_u16(second + 12);
            c = r_u16(third + 12);
            health = r_u16(player + 12);
            bar = hud_divide((a + b + c) * 39, health * 3) + 3;
            if (bar >= 42)
                bar = 42;
        }
        if (bar >= 11 || (r_u32(0x80065310) & 31) < 20)
        {
            index = r_u32(0x80065308);
            value = r_u16(layout);
            packet = 0x800A2B80 + index * 28;
            w_u16(packet + 16, value + 4);
            value = r_u16(layout + 2);
            kind = r_u8(0x80065B84);
            w_u16(packet + 18, value - ((uint32)bar - 46));
            w_u8(packet + 21, kind - ((uint32)bar - 42));
            index = r_u32(0x80065308);
            packet = 0x800A2B80 + index * 28;
            w_u16(packet + 26, bar);
            hud_add_packet(ordering, packet);
        }
    }
    x = r_s16(layout + 4);
    y = r_s16(layout + 6);
    sub_8002AD30(player, ordering, x + 27, y + 27);
    target = r_u32(player + 228);
    if (target != 0)
    {
        sprite = r_u32(target + 124);
        if (sprite != 0)
        {
            damage = 0;
            if (r_u8(target + 4) == 2)
            {
                if (r_u16(target + 12) == 0)
                {
                    damage = 32;
                }
                else if (r_u8(target + 208) == 12)
                {
                    health = r_u16(target + 12);
                    maximum = r_u16(target + 14);
                    damage = 32 - (uint32)hud_divide(health * 32, maximum);
                }
                else
                {
                    first = r_u32(target + 236);
                    third = r_u32(target + 244);
                    a = r_u16(first + 12);
                    second = r_u32(target + 240);
                    c = r_u16(third + 12);
                    b = r_u16(second + 12);
                    health = r_u16(target + 12);
                    damage = 32 - (uint32)hud_divide((a + b + c) * 32, health * 3);
                }
            }
            index = r_u32(0x80065308);
            (void)sub_80018CB8(0x800A2828 + index * 60, sprite);
            index = r_u32(0x80065308);
            value = r_u16(layout + 12);
            packet = 0x800A2828 + index * 60;
            w_u16(packet + 16, value + 3);
            w_u16(packet + 18, r_u16(layout + 14) + 2);
            value = r_u16(layout + 14) + 18;
            w_u16(packet + 54, value);
            w_u16(packet + 38, value);
            value = r_u16(layout + 12);
            width = 32 - damage;
            w_u16(packet + 56, width);
            w_u16(packet + 40, damage);
            w_u16(packet + 52, value + 7);
            w_u16(packet + 36, value + 7 + width);
            hud_add_packet(ordering, packet);
        }
    }
    index = r_u32(0x80065308);
    head = *ordering;
    packet = 0x800A28A0 + index * 116;
    tail = r_u32(packet);
    *ordering = (packet + 4) & 0xFFFFFF;
    tag = ((uint32)r_u8(tail + 3) << 24) | head;
    w_u32(tail, tag);
    return tag;
}

void v8_native_43408(uint32 matrix, uint32 vector, uint32 *destination);
uint32 v8_native_1BE5C_host_ordering(uint32 model, const MATRIX *matrix, uint32 *ordering);

static void hud_target_marker(uint32 position, uint32 radius, uint32 model, uint32 matrix, sint32 scale, uint32 *ordering)
{
    v8_native_2B610_host(position, radius, model, matrix, scale, ordering);
}

void sub_8002B7BC(uint32 player, uint32 matrix, uint32 *ordering)
{
    uint32 target, selected, special, weapon, model, position, radius, kind;
    sint32 scale;
    FUNCTION_MARKER(0x8002B7BCu, "SLUS_005.10");
    target = r_u32(player + 228u);
    if (target != 0u)
    {
        selected = r_u8(player + 179u);
        special = r_u16(target + 288u);
        weapon = r_u32(player + 272u + selected * 4u);
        if (special != 0u)
        {
            model = r_u32(0x80065B78u);
            scale = r_s16(player + 188u);
            radius = r_u32(target + 84u);
            position = target + 72u;
        }
        else
        {
            kind = weapon != 0u && (r_u32(weapon) & 0x4000u) != 0u;
            position = target + 36u;
            scale = r_s16(player + 188u);
            radius = r_u32(target + 84u);
            model = r_u32(0x80065B70u + kind * 4u);
        }
        hud_target_marker(position, radius, model, matrix, scale, ordering);
    }
    if (r_u16(player + 288u) != 0u)
    {
        radius = r_u32(player + 84u);
        model = r_u32(0x80065B7Cu);
        hud_target_marker(player + 72u, radius, model, matrix, 256, ordering);
    }
    hud_add_packet(ordering, 0x80065B60u + r_u32(0x80065308u) * 8u);
}

void v8_native_2A25C(sint32 x, sint32 y, uint32 *ordering)
{
    (void)v8_native_2A25C_host(x, y, ordering);
}

void sub_80012710(void)
{
    uint32 previous, display;
    FUNCTION_MARKER(0x80012710, "SLUS_005.10");
    display = r_u32(0x800658DC);
    w_u32(0x8006546C, 1);
    (void)PutDispEnv((DISPENV *)psx_addr(display, sizeof(DISPENV)));
    DrawOTag((uint32 *)psx_addr(r_u32(0x800658E0), 4));
    previous = r_u32(0x800658E4);
    (void)VSyncCallbackPSX(previous);
    previous = r_u32(0x800658E4);
    if (previous != 0 && !v8_native_dispatch_bios_callback(previous))
    {
        V8_DEBUG_FPRINTF(stderr, "Unsupported frame previous VBlank callback %08X\n", previous);
        abort();
    }
}

static void frame_draw_complete(void)
{
    (void)sub_800127F4();
}

void sub_80012828(uint32 display, uint32 draw, uint32 *ordering, uint32 end)
{
    uint32 packet = draw + 28u, previous, submitted;
    FUNCTION_MARKER(0x80012828u, "SLUS_005.10");
    w_u32(0x80065470u, 0u);
    submitted = r_u32(0x80065470u);
    w_u32(0x800658DCu, display);
    w_u32(0x800658E0u, end);
    w_u32(0x8006546Cu, submitted);
    SetDrawEnv(psx_addr(packet, 64u), (DRAWENV *)psx_addr(draw, sizeof(DRAWENV)));
    previous = r_u32(end);
    w_u32(end, packet & 0xFFFFFFu);
    w_u32(packet, ((uint32)r_u8(draw + 31u) << 24u) | previous);
    (void)DrawSyncCallback(frame_draw_complete);
    DrawOTag(ordering);
}

uint32 sub_80019138(uint32 font, uint32 text);

uint32 sub_80019C64(uint32 font, uint32 text, uint32 rectangle, uint32 flags, uint32 *ordering, uint32 incoming_t0, uint32 incoming_s1)
{
    uint32 allocation, tail, previous, tag;
    FUNCTION_MARKER(0x80019C64u, "SLUS_005.10");
    allocation = sub_800197F4(font, text, rectangle, flags, incoming_t0, incoming_s1);
    tail = r_u32(allocation);
    previous = *ordering;
    *ordering = (allocation + 4u) & 0xFFFFFFu;
    tag = r_u8(tail + 3u);
    w_u32(tail, (tag << 24) | previous);
    return sub_800118B4(allocation);
}

uint32 sub_80022BA8(const char *message, uint32 text, uint32 flags)
{
    uint32 module, object, callback;
    FUNCTION_MARKER(0x80022BA8u, "SLUS_005.10");
    module = sub_80011ADC(0x80065690u);
    v8_native_module_entry3(module, message, text, flags);
    sub_80045088(module);
    object = r_u32(0x800659FCu);
    callback = r_u32(0x80065A34u);
    v8_native_level_callback3(callback, object, 1u, 0u);
    object = r_u32(0x800659FCu);
    if ((r_u32(object) & 0x80u) != 0u)
        return sub_8001FE50(0x80065A60u, object);
    return 0u;
}

uint32 xport_libsnd_sequence_call(uint32 target, uint32 argc, const uint32 *arguments)
{
    V8_DEBUG_FPRINTF(stderr, "TODO SDK libsnd sequence callback %08X argc=%u\n", target, argc);
    abort();
}

uint32 sub_800128BC(void)
{
    uint32 ready;
    FUNCTION_MARKER(0x800128BCu, "SLUS_005.10");
    while ((ready = r_u32(0x8006546Cu)) == 0u)
    {
        (void)xport_poll();
        (void)VSync(-1);
    }
    return ready;
}
