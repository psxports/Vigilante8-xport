#include "batch.h"
#include "game_diagnostics.h"
#include "psx.h"
#include "xport.h"
#include "psx_gpu.h"
#include "game_asset_stream.h"
#include "xport_trace.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

void sub_8001714C(uint32 seed);
uint32 sub_80017160(void);

uint32 sub_8001719C(void)
{
    uint32 old_byte, old_state, state;
    FUNCTION_MARKER(0x8001719Cu, "SLUS_005.10");
    old_byte = r_u8(0x800568D8u);
    old_state = r_u32(0x800568D4u);
    w_u8(0x800568D8u, old_state);
    state = (old_state >> 1) + (old_byte << 31);
    state ^= old_state << 12;
    state ^= state >> 20;
    w_u32(0x800568D4u, state);
    return state;
}

uint32 sub_80101294(uint32 character)
{
    uint32 table, progress, shift, result;
    FUNCTION_MARKER(0x00001294u, "SHELL.DLL");
    table = r_u32(0x8006590Cu);
    progress = r_u8(0x80065950u + character);
    shift = r_u32(table + character * 8u + 4u) & 31u;
    result = progress >= 2u;
    result += (sint32)progress >= (sint32)(1u << shift);
    result += progress == (2u << shift) - 1u;
    return result;
}

uint32 sub_80101704(uint32 base, const uint8 *password)
{
    uint32 native_word_1;
    uint32 native_word_2;
    uint32 native_word_3;

    uint64 packed = 0, working;
    uint32 checksum, first, second, sum = 0, words[3];
    uint8 progress[12];
    sint32 index;
    FUNCTION_MARKER(0x00001704u, "SHELL.DLL");
    for (index = 13; index > 0; --index)
    {
        if (password[index] >= 26)
            return 0;
        packed = packed * 26 + password[index];
    }
    checksum = password[0];
    sub_8001714C(0x31415926u);
    while (checksum != 0)
    {
        (void)sub_80017160();
        --checksum;
    }
    first = sub_8001719C();
    second = sub_8001719C();
    packed ^= ((uint64)(first >> 3) << 32) | second;
    working = packed;
    for (index = 0; index < 13; ++index)
    {
        // Original wrappers select remainder and quotient from unsigned division
        sum += (uint32)(working % 26);
        working /= 26;
    }
    if (sum % 26 != password[0])
        return 0;
    for (index = 11; index >= 0; --index)
    {
        progress[index] = packed & 31;
        if (progress[index] == 0)
            return 0;
        packed >>= 5;
    }
    words[0] = (memcpy(&native_word_1, progress, sizeof(native_word_1)), native_word_1);
    words[1] = (memcpy(&native_word_2, progress + 4, sizeof(native_word_2)), native_word_2);
    words[2] = (memcpy(&native_word_3, progress + 8, sizeof(native_word_3)), native_word_3);
    for (index = 0; index < 3; ++index)
    {
        // Both halves of each original aligned USW write the whole word
        w_u32(0x80065950u + index * 4u, words[index]);
        w_u32(0x80065950u + index * 4u, words[index]);
    }
    return 1;
}

sint32 sub_80101958(uint32 base, const uint8 *password)
{
    uint8 encoded[14];
    uint32 seed = 123, table = base + 0x122BCu, next, index = 0;
    sint32 compared;
    FUNCTION_MARKER(0x00001958u, "SHELL.DLL");
    for (index = 0; index < 14; ++index)
    {
        seed = 43u * seed + 67u;
        if (password[index] < 26)
            encoded[index] = (password[index] + 65u) ^ seed;
        else
            encoded[index] = seed ^ 32u;
    }
    if (r_u8(table) == 0)
        return -1;
    index = 0;
    for (;;)
    {
        compared = memcmp(psx_addr(table, 14), encoded, 14);
        table += 14;
        if (compared == 0)
            return (sint32)index;
        next = r_u8(table);
        ++index;
        if (next == 0)
            return -1;
    }
}

uint32 sub_80018124(uint32 width, uint32 height, uint32 wa, uint32 ha, uint32 mw, uint32 mh);
uint32 sub_800183EC(uint32 allocation, uint32 incoming_v0);
uint32 sub_80019034(uint32 asset, uint32 flags);
uint32 sub_800190A8(uint32 font);
void v8_native_19A58(uint32 font, uint32 text, const PSX_RECT *rectangle, uint32 flags, uint32 incoming_s2, uint32 incoming_s3);
uint32 sub_8001A2AC(uint32 handle, uint32 x, uint32 y);
uint32 sub_800120D4(void);
uint32 sub_800126F0(void);
uint32 sub_8004445C(uint32 voice, uint32 table, uint32 sample);
uint32 v8_native_shell_D354(uint32 base, const char *path, uint32 mode, uint32 mask);

static uint32 v8_credits_rgb15(const uint8 *rgb)
{
    uint32 channel, value = 0, component;
    for (channel = 0; channel < 3; ++channel)
    {
        component = (rgb[channel] + 4u) >> 3;
        if (component > 31)
            component = 31;
        value |= component << (channel * 5);
    }
    return value;
}

static sint32 v8_credits_preview(const PSX_RECT pages[2], const uint32 handles[2], uint32 *input)
{
    enum
    {
        RGB_BYTES = 320 * 240 * 3,
        PIXELS = 320 * 240
    };

    uint8 *storage, *rgb[2];
    uint32 *pixels, incoming = 0, pending = 0, slot = 0, i, first, second;
    XportFmvFrame frame, held;
    PSX_RECT rectangle;
    sint32 result, have_frame = 0;
    storage = (uint8 *)malloc(2 * RGB_BYTES + PIXELS * 2);
    if (storage == NULL)
    {
        V8_DEBUG_FPRINTF(stderr, "Credits preview allocation failed\n");
        return 0;
    }
    rgb[0] = storage;
    rgb[1] = storage + RGB_BYTES;
    pixels = (uint32 *)(storage + 2 * RGB_BYTES);
    result = xport_fmv_open("DATA/VIDEO/CREDITS.STR");
    if (result <= 0)
    {
        V8_DEBUG_FPRINTF(stderr, "Credits preview open failed: %d\n", result);
        free(storage);
        return 0;
    }
    for (;;)
    {
        result = xport_fmv_next(rgb[incoming], RGB_BYTES, &frame);
        if (result == 0)
        {
            psx_native_poll_events();
            continue;
        }
        if (result != 1)
        {
            if (result < 0)
                V8_DEBUG_FPRINTF(stderr, "Credits preview frame failed: %d\n", result);
            break;
        }
        if (frame.width != 320 || frame.height != 240)
        {
            V8_DEBUG_FPRINTF(stderr, "Credits preview has unsupported geometry: %u x %u\n", frame.width, frame.height);
            break;
        }
        if (have_frame)
        {
            // The original advance validates its lookahead before returning a page
            if (frame.number < held.number)
                break;
            for (i = 0; i < PIXELS; i += 2)
            {
                first = v8_credits_rgb15(rgb[pending] + i * 3);
                second = v8_credits_rgb15(rgb[pending] + (i + 1) * 3);
                pixels[i / 2] = first | (second << 16);
            }
            slot = 1 - slot;
            rectangle = pages[slot];
            (void)LoadImagePSX(&rectangle, pixels);
            (void)sub_8001A2AC(handles[slot], 272, 96);
            (void)sub_800120D4();
            first = r_u32(0x80065930u);
            second = r_u32(0x80065934u);
            *input = first | second;
            if ((*input & 0xFFFF0000u) != 0)
                break;
        }
        held = frame;
        pending = incoming;
        incoming = 1 - incoming;
        have_frame = 1;
    }
    xport_fmv_close();
    free(storage);
    return 1;
}

uint32 sub_8010BFA4(uint32 base, uint32 incoming_input)
{
    uint32 resources, font, handles[2], input = incoming_input, first, second, value;
    PSX_RECT pages[2];
    FUNCTION_MARKER(0x0000BFA4u, "SHELL.DLL");
    resources = r_u32(base + 0x13388u);
    font = sub_80019034(resources + r_u32(resources + 4u), 1);
    w_u8(font + 4u, 50);
    w_u8(font + 5u, 115);
    w_u8(font + 6u, 100);
    v8_native_19A58(font, base + 0xF7Cu, (const PSX_RECT *)psx_addr(base + 0x994u, 8), 2, 1, 0);
    (void)sub_800190A8(font);
    do
    {
        handles[0] = sub_80018124(320, 240, 1, 1, 1, 1);
        handles[1] = sub_80018124(320, 240, 1, 1, 1, 1);
        pages[1].x = r_s16(handles[1]);
        pages[0].x = r_s16(handles[0]);
        pages[0].y = r_s16(handles[0] + 2u);
        pages[1].y = r_s16(handles[1] + 2u);
        pages[0].w = pages[1].w = 320;
        pages[0].h = pages[1].h = 240;
        if (!v8_credits_preview(pages, handles, &input))
        {
            sub_800126F0();
            first = r_u32(0x80065930u);
            second = r_u32(0x80065934u);
            input = first | second;
        }
        value = sub_800183EC(handles[0], 0);
        (void)sub_800183EC(handles[1], value);
    } while ((input & 0x58D00000u) == 0);
    (void)sub_8004445C(1, r_u32(base + 0x1338Cu), 0);
    if ((input & 0x08400000u) == 0)
        return 0;
    (void)v8_native_shell_D354(base, "Video\\Credits.str", 1, 0x08400000u);
    (void)sub_8004445C(1, r_u32(base + 0x1338Cu), 0);
    return 0xFFFFFFFFu;
}

uint32 sub_80019138(uint32 font, uint32 text);

uint32 sub_800197F4(uint32 font, uint32 text, uint32 rectangle, uint32 flags, uint32 incoming_t0, uint32 incoming_s1)
{
    uint32 x = incoming_t0, y = incoming_s1, mode, width, first, extent, image, height;
    sint32 delta;
    FUNCTION_MARKER(0x800197F4u, "SLUS_005.10");
    mode = flags & 3;
    if (mode == 0)
        x = r_s16(rectangle);
    else if (mode == 1)
    {
        width = sub_80019138(font, text);
        first = r_s16(rectangle);
        extent = r_s16(rectangle + 4u);
        x = first + extent - width;
    }
    else if (mode == 2)
    {
        width = sub_80019138(font, text);
        extent = r_s16(rectangle + 4u);
        first = r_s16(rectangle);
        x = first + ((extent - width) >> 1);
    }
    mode = flags & 12;
    if (mode == 0)
        y = r_s16(rectangle + 2u);
    else if (mode == 4)
    {
        first = r_s16(rectangle + 2u);
        image = r_u32(font);
        extent = r_s16(rectangle + 6u);
        height = r_u8(image + 6u);
        y = first + extent - height;
    }
    else if (mode == 8)
    {
        image = r_u32(font);
        extent = r_s16(rectangle + 6u);
        height = r_u8(image + 6u);
        first = r_s16(rectangle + 2u);
        delta = (sint32)extent - (sint32)height;
        y = first + (uint32)(delta / 2);
    }
    return sub_80019458(font, text, x, y);
}

static uint32 v8_text_width(uint32 font, uint32 text, const char *native_text)
{
    uint32 character, table, first, glyph, advance, total = 0;
    if (native_text != NULL)
        character = (uint8)*native_text++;
    else
        character = r_u8(text++);
    if (character < 32)
        return 0;
    table = r_u32(font);
    do
    {
        first = r_u8(table + 5u);
        glyph = table + (character - first) * 5u;
        advance = r_u8(glyph + 11u);
        if (native_text != NULL)
            character = (uint8)*native_text++;
        else
            character = r_u8(text++);
        total += advance;
    } while (character >= 32);
    return total;
}

uint32 sub_800191E0(uint32 font, uint32 text)
{
    FUNCTION_MARKER(0x800191E0u, "SLUS_005.10");
    return v8_text_width(font, text, NULL);
}

static uint32 v8_text_width_host(uint32 font, const char *text)
{
    uint32 address = xport_guest_buffer_address((void *)text, 1u);
    return v8_text_width(font, address, address != 0u ? NULL : text);
}

static uint32 build_font_packet_list(uint32 font, uint32 text, const uint8 *host_text, uint32 x, uint32 y)
{
    uint32 color, uv, image, clut, height, glyphs, length, allocation, tail, packet;
    uint32 start_x = x, start_y = y, character, first, count, code, glyph;
    uint32 low, high, value, target, old;
    sint32 glyph_offset;
    color = r_u32(font + 4);
    uv = r_u16(font + 14);
    image = r_u32(font);
    clut = r_u16(font + 18);
    glyphs = image + 8;
    height = r_u8(image + 6);
    length = host_text != NULL ? (uint32)strlen((const char *)host_text + text) : sub_80052544(text);
    allocation = sub_800116F4(length * 20 + 12);
    tail = allocation + 4;
    w_u8(tail + 3, 1);
    value = r_u16(font + 16);
    w_u32(tail + 4, ((value | 32) & 0x9FF) | 0xE1000400);
    character = (host_text != NULL ? host_text[text] : r_u8(text));
    ++text;
    packet = allocation + 12;
    while (character != 0)
    {
        image = r_u32(font);
        first = r_u8(image + 5);
        code = character;
        if (character >= first)
        {
            count = r_u8(image + 4);
            code = (character - first) & 255;
            if (code < count)
            {
                w_u32(packet + 4, color);
                w_u32(packet, 0x04000000);
                w_u16(packet + 14, clut);
                w_u16(packet + 18, height);
                glyph = glyphs + code * 5;
                high = r_u8(glyph + 1);
                low = r_u8(glyph);
                w_u16(packet + 12, uv + (low | (high << 8)));
                glyph_offset = (sint8)r_u8(glyph + 4);
                w_u16(packet + 10, y);
                w_u16(packet + 8, x + glyph_offset);
                value = r_u8(glyph + 2);
                w_u16(packet + 16, value);
                if (MargePrim(tail, packet) < 0)
                {
                    old = r_u32(tail);
                    w_u32(tail, (old & 0xFF000000) | (packet & 0xFFFFFF));
                    tail = packet;
                }
                value = r_u8(glyph + 3);
                packet += 20;
                x += value;
                goto next_character;
            }
        }
        if (code - 1 < 10)
        {
            target = r_u32(0x80010420 + (code - 1) * 4);
            switch (target)
            {
                case 0x80019678:
                    low = (host_text != NULL ? host_text[text] : r_u8(text));
                    high = (host_text != NULL ? host_text[text + 1] : r_u8(text + 1));
                    value = (host_text != NULL ? host_text[text + 2] : r_u8(text + 2));
                    text += 3;
                    color = (color & 0xFF000000) | low | (high << 8) | (value << 16);
                    break;
                case 0x800196A8:
                    value = (host_text != NULL ? host_text[text] : r_u8(text));
                    ++text;
                    x += value;
                    break;
                case 0x800196B8:
                    value = (host_text != NULL ? host_text[text] : r_u8(text));
                    ++text;
                    y += value;
                    break;
                case 0x800196C8:
                    w_u32(packet + 4, (color & 0x03FFFFFF) | 0x40000000);
                    w_u32(packet, 0x03000000);
                    w_u16(packet + 8, x);
                    value = (host_text != NULL ? host_text[text] : r_u8(text));
                    ++text;
                    w_u16(packet + 14, y);
                    w_u16(packet + 10, y);
                    w_u16(packet + 12, x + value);
                    if (MargePrim(tail, packet) < 0)
                    {
                        old = r_u32(tail);
                        w_u32(tail, (old & 0xFF000000) | (packet & 0xFFFFFF));
                        tail = packet;
                    }
                    packet += 16;
                    break;
                case 0x80019744:
                    value = (host_text != NULL ? v8_text_width(font, 0, (const char *)host_text + text) : sub_800191E0(font, text));
                    x -= value >> 1;
                    break;
                case 0x8001975C:
                    x -= (host_text != NULL ? v8_text_width(font, 0, (const char *)host_text + text) : sub_800191E0(font, text));
                    break;
                case 0x80019770:
                    value = (host_text != NULL ? host_text[text] : r_u8(text));
                    ++text;
                    x = start_x + value;
                    break;
                case 0x8001977C:
                    value = (host_text != NULL ? host_text[text] : r_u8(text));
                    ++text;
                    y = start_y + value;
                    break;
                case 0x80019790:
                    x = start_x + ((x - start_x + 64) & 0xFFFFFFC0);
                    break;
                case 0x80019658:
                    image = r_u32(font);
                    value = r_u8(image + 7);
                    x = start_x;
                    y += value;
                    break;
                case 0x800197A4:
                    break;
                default:
                    /* unknown-target execution is excluded by the recorded scope */
                    V8_DEBUG_FPRINTF(stderr, "Unresolved font19458 dispatch %08X\n", target);
                    abort();
            }
        }
    next_character:
        character = (host_text != NULL ? host_text[text] : r_u8(text));
        ++text;
    }
    w_u32(allocation, tail);
    return allocation;
}

uint32 sub_80019458(uint32 font, uint32 text, uint32 x, uint32 y)
{
    FUNCTION_MARKER(0x80019458, "SLUS_005.10");
    return build_font_packet_list(font, text, NULL, x, y);
}

uint32 v8_native_19458_host(uint32 font, const uint8 *text, uint32 x, uint32 y)
{
    return build_font_packet_list(font, 0, text, x, y);
}

uint32 sub_80011834(void);
uint32 sub_80015F80(uint32 path);
uint32 sub_8001A8FC(uint32 asset);
void sub_800165CC(uint32 mode);
void sub_80019E7C(uint32 mode);
void sub_80019E20(void);
void sub_80045088(uint32 allocation);
uint32 sub_8010223C(uint32 base);
uint32 sub_8010DC18(uint32 base, uint32 asset, uint32 x, uint32 y, uint32 flags);
uint32 sub_80101A30(uint32 base, uint32 count, uint32 text);
uint32 v8_native_1A24C(const PSX_RECT *rectangle);
uint32 v8_native_1A2CC(const PSX_RECT *rectangle, uint32 x, uint32 y, uint32 flags);
uint32 sub_8001A91C(uint32 object);
MATRIX *v8_native_16DA8(MATRIX *matrix);
uint32 sub_8001D3D8(void);
uint32 v8_native_1D9C0(const MATRIX *matrix, uint32 distance);
uint32 sub_8001D470(uint32 bytes);
uint32 sub_8001AC44(uint32 asset, uint32 index, uint32 bytes, uint32 flags);
uint32 sub_8001D708(uint32 object);
uint32 sub_8001D4F0(uint32 parent, uint32 child);
uint32 sub_8001DC1C(uint32 object);
uint32 sub_80044EFC(uint32 destination, uint32 value, uint32 bytes);
uint32 sub_80011A10(void);
uint32 sub_8001D370(void);
void v8_native_1A4F8(uint32 handle, uint32 flags);
uint32 render_object(uint32 object);
uint32 sub_8001A584(uint32 handle);
uint32 sub_800119C0(uint32 frame);
void sub_8004454C(uint32 voice, uint32 table, uint32 sample);
uint32 sub_8001A4AC(uint32 handle, uint32 incoming_v0);
uint32 sub_8001AF48(uint32 object, uint32 incoming_v0);
uint32 sub_8001AA38(uint32 asset);

// Registered packet addresses remain valid after the synchronous menu returns
static uint32 *v8_location_packet_storage(void)
{
    static uint32 packets[40];
    return packets;
}

uint32 sub_80102BDC(uint32 base, uint32 excluded)
{
    uint16 native_word_1;
    uint16 native_word_2;
    uint16 native_word_3;
    uint16 native_word_4;
    uint16 native_word_5;
    uint16 native_word_6;
    uint16 native_word_7;
    uint16 native_word_8;
    uint32 native_word_9;
    uint32 native_word_10;

    uint32 asset, backdrop, resources, font, heading, header, entries, child, flags, index;
    uint32 count = 0, locations[10], title_frame, map_frame, cursor = 0, group, globe, marker;
    uint32 selected = 0, state = 0, position = 0xFFFF7000u, object, first, second, third;
    uint32 input, value, frame, ordering, sound, table;
    sint32 item, step, distance;
    MATRIX matrix;
    VECTOR translation;
    PSX_RECT rectangle;
    uint8 *packet;
    uint32 *packets = v8_location_packet_storage();
    FUNCTION_MARKER(0x00002BDCu, "SHELL.DLL");
    (void)sub_80011834();
    asset = sub_8001A8FC(sub_80015F80(base + 0x684u));
    backdrop = sub_80015F80(base + 0x698u);
    for (index = 0; index < 10; ++index)
        if (index >= 2 || (excluded & (1u << (14u - index))) == 0)
            locations[count++] = index;
    sub_800165CC(0);
    (void)SetDispMask(0);
    sub_80019E7C(1);
    sub_8010223C(base);
    sub_80019E20();
    sub_8010DC18(base, backdrop, 0, 0, 0);
    sub_80045088(backdrop);
    resources = r_u32(base + 0x13388u);
    heading = sub_80019034(resources + r_u32(resources + 4u), 1);
    w_u8(heading + 4u, 124);
    w_u8(heading + 5u, 96);
    w_u8(heading + 6u, 0);
    v8_native_19A58(heading, base + 0x6A8u, (const PSX_RECT *)psx_addr(base + 0x11DD4u, 8), 0x444A, excluded, 0);
    (void)sub_800190A8(heading);
    sub_80101A30(base, 3, base + 0x6B8u);
    title_frame = v8_native_1A24C((const PSX_RECT *)psx_addr(base + 0x11DC4u, 8));
    first = r_u16(base + 0x11DD0u);
    second = r_s16(base + 0x11DD2u);
    map_frame = v8_native_1A2CC((const PSX_RECT *)psx_addr(base + 0x11DCCu, 8), (uint32)((sint16)first / 2), (uint32)((sint32)second / 2), 0);
    index = 0;
    header = r_u32(asset);
    value = r_u32(header + 16u);
    while ((sint32)index < (sint32)value)
    {
        entries = r_u32(header + 20u);
        child = r_u32(entries + index * 4u);
        flags = r_u32(child + 4u);
        w_u32(child + 4u, flags | 16u);
        header = r_u32(asset);
        value = r_u32(header + 16u);
        ++index;
    }
    (void)sub_8001A91C(asset);
    resources = r_u32(base + 0x13388u);
    font = sub_80019034(resources + r_u32(resources + 8u), 1);
    (void)v8_native_16DA8(&matrix);
    first = r_u32(base + 0x6D0u);
    second = r_u32(base + 0x6D4u);
    third = r_u32(base + 0x6D8u);
    translation.vx = first;
    translation.vy = second;
    translation.vz = third;
    (void)TransMatrix(&matrix, &translation);
    (void)sub_8001D3D8();
    sub_8001D404(1, base + 0x628u, 0xFFFFFFu);
    (void)v8_native_1D9C0(&matrix, 512);
    group = sub_8001D470(128);
    for (item = -3; item < (sint32)count + 3; ++item)
    {
        index = locations[((uint32)item + count) % count];
        object = sub_8001AC44(asset, r_u16(base + 0x11BA0u + index * 20u), 128, 0);
        w_u32(object + 72u, 0);
        w_u32(object + 76u, position);
        w_u32(object + 80u, 0xFFFF8000u);
        (void)sub_8001D708(object);
        (void)sub_8001D4F0(group, object);
        position += 12288u;
    }
    (void)sub_8001DC1C(group);
    memset(packets, 0, 40u * sizeof(*packets));
    if (!gpu_register_packet_range(packets, 40u * sizeof(*packets)))
    {
        V8_DEBUG_FPRINTF(stderr, "Location menu packet registration failed\n");
        abort();
    }
    for (index = 0; index < 4; ++index)
    {
        packet = (uint8 *)packets + index * 36u;
        packet[3] = 8;
        packet[7] = 0x3A;
        packet[4] = packet[5] = packet[6] = 255;
        packet[12] = packet[13] = packet[14] = 255;
        (native_word_1 = (uint16)(0), (void)memcpy(packet + 8, &native_word_1, sizeof(native_word_1)));
        (native_word_2 = (uint16)(0), (void)memcpy(packet + 24, &native_word_2, sizeof(native_word_2)));
        (native_word_3 = (uint16)(240), (void)memcpy(packet + 32, &native_word_3, sizeof(native_word_3)));
        (native_word_4 = (uint16)(240), (void)memcpy(packet + 16, &native_word_4, sizeof(native_word_4)));
        value = (index & 2) != 0 ? 0 : 320;
        (native_word_5 = (uint16)(value), (void)memcpy(packet + 18, &native_word_5, sizeof(native_word_5)));
        (native_word_6 = (uint16)(value), (void)memcpy(packet + 10, &native_word_6, sizeof(native_word_6)));
        value = (index & 2) != 0 ? 32 : 288;
        (native_word_7 = (uint16)(value), (void)memcpy(packet + 34, &native_word_7, sizeof(native_word_7)));
        (native_word_8 = (uint16)(value), (void)memcpy(packet + 26, &native_word_8, sizeof(native_word_8)));
    }
    packet = (uint8 *)packets + 144;
    packet[3] = 1;
    (native_word_9 = (uint32)(0xE1000640u), (void)memcpy(packet + 4, &native_word_9, sizeof(native_word_9)));
    packet[11] = 1;
    (native_word_10 = (uint32)(0xE1000640u), (void)memcpy(packet + 12, &native_word_10, sizeof(native_word_10)));
    globe = sub_8001AC44(asset, 10, 128, 0);
    first = r_u32(base + 0x6E0u);
    second = r_u32(base + 0x6E4u);
    third = r_u32(base + 0x6E8u);
    w_u32(globe + 72u, first);
    w_u32(globe + 76u, second);
    w_u32(globe + 80u, third);
    (void)sub_8001D708(globe);
    (void)sub_8001DC1C(globe);
    marker = sub_8001AC44(asset, 11, 128, 0);
    (void)sub_80044EFC(marker + 72u, 0, 12);
    (void)sub_8001D708(marker);
    (void)sub_8001DC1C(marker);
    w_u8(font + 4u, 0);
    w_u8(font + 5u, 128);
    w_u8(font + 6u, 0);
    v8_native_19A58(font, base + 0x6ECu, (const PSX_RECT *)psx_addr(base + 0x11DBCu, 8), 2, marker, group);
    v8_native_19A58(font, base + 0x6F0u, (const PSX_RECT *)psx_addr(base + 0x11DBCu, 8), 6, marker, group);
    w_u8(font + 4u, 128);
    w_u8(font + 5u, 128);
    w_u8(font + 6u, 128);
    do
    {
        (void)sub_80011A10();
        if (state == 0)
        {
            table = base + 0x11BA0u + locations[selected] * 20u;
            rectangle.x = r_u16(table + 12u) - 16;
            rectangle.y = r_u16(table + 14u) - 16;
            rectangle.w = rectangle.h = 32;
            cursor = v8_native_1A2CC(&rectangle, 16, 16, 0xFFFFFFFFu);
            sub_80019E20();
            first = r_s16(base + 0x11DC4u);
            second = r_s16(base + 0x11DC6u);
            state = 1;
            (void)sub_8001A2AC(title_frame, first, second);
            value = r_u32(base + 0x11BA4u + locations[selected] * 20u);
            v8_native_19A58(font, value, (const PSX_RECT *)psx_addr(base + 0x11DC4u, 8), 2, marker, group);
            value = r_u32(base + 0x11BA8u + locations[selected] * 20u);
            v8_native_19A58(font, value, (const PSX_RECT *)psx_addr(base + 0x11DC4u, 8), 6, marker, group);
            w_u16(marker + 66u, 0);
        }
        if (state == 1)
        {
            position = r_u32(group + 76u);
            distance = (sint32)((0u - selected) * 12288u - position);
            step = distance / 16;
            w_u32(group + 76u, position + (uint32)step);
            if (step == 0)
                ++state;
            (void)sub_8001D708(group);
            (void)sub_8001D370();
            v8_native_1A4F8(map_frame, 0);
            (void)render_object(globe);
            (void)render_object(group);
            frame = r_u32(0x80065308u);
            ordering = r_u32(0x80065910u);
            AddPrim(psx_addr(ordering, 4), (uint8 *)packets + frame * 36u);
            frame = r_u32(0x80065308u);
            ordering = r_u32(0x80065910u);
            AddPrim(psx_addr(ordering, 4), (uint8 *)packets + frame * 36u + 72u);
            frame = r_u32(0x80065308u);
            ordering = r_u32(0x80065910u);
            AddPrim(psx_addr(ordering, 4), (uint8 *)packets + 144u + frame * 8u);
            DrawOTag((uint32 *)psx_addr(r_u32(0x80065910u) + 0x3FFCu, 4));
            (void)VSync(0);
            (void)DrawSync(0);
            (void)sub_8001A584(map_frame);
            (void)sub_800119C0(r_u32(0x80065308u));
        }
        value = r_u16(marker + 66u);
        w_u16(marker + 66u, value + 64u);
        (void)sub_8001D708(marker);
        v8_native_1A4F8(cursor, 0);
        (void)render_object(marker);
        DrawOTag((uint32 *)psx_addr(r_u32(0x80065910u) + 0x3FFCu, 4));
        if (state == 2)
            (void)VSync(0);
        (void)DrawSync(0);
        (void)sub_8001A584(cursor);
        (void)sub_800120D4();
        (void)SetDispMask(1);
        first = r_u32(0x80065930u);
        second = r_u32(0x80065934u);
        input = first | second;
        if ((input & 0x58500000u) != 0)
        {
            sound = (input & 0x50000000u) != 0 ? 9 : 0;
            sub_8004454C(1, r_u32(base + 0x1338Cu), sound);
            state = 0;
            v8_native_1A4F8(cursor, 0);
            value = sub_8001A584(cursor);
            (void)sub_8001A4AC(cursor, value);
            if ((input & 0x40000000u) != 0)
            {
                if (++selected == count)
                {
                    position = r_u32(group + 76u);
                    selected = 0;
                    w_u32(group + 76u, position + count * 12288u);
                }
            }
            if ((input & 0x10000000u) != 0)
            {
                --selected;
                if ((sint32)selected < 0)
                {
                    position = r_u32(group + 76u);
                    selected = count - 1;
                    w_u32(group + 76u, position - count * 12288u);
                }
            }
        }
        (void)SetDispMask(1);
    } while ((input & 0x08500000u) == 0);
    sound = (input & 0x08400000u) != 0 ? 7 : 0;
    value = sub_8004445C(1, r_u32(base + 0x1338Cu), sound);
    value = sub_800183EC(title_frame, value);
    value = sub_8001A4AC(map_frame, value);
    value = sub_8001AF48(group, value);
    value = sub_8001AF48(globe, value);
    value = sub_8001AF48(marker, value);
    (void)sub_8001AA38(asset);
    (void)sub_800190A8(font);
    (void)sub_800119C0(r_u32(0x80065308u));
    return locations[selected];
}

void v8_native_shell_bitmap_draw_rect(uint32 base, uint32 asset, const PSX_RECT *source, const PSX_RECT *destination, uint32 flags);
uint32 sub_80021C20(uint32 index);
uint32 sub_8001BDA0(uint32 asset, uint32 index, uint32 incoming_s1);
void sub_8003E598(uint32 object, uint32 mesh);
uint32 sub_8001A994(uint32 object);
uint32 sub_8001D490(uint32 object);
uint32 v8_native_terrain_call3(uint32 callback, uint32 object, uint32 mode, uint32 value);

void sub_8010DC5C(uint32 base, uint32 asset, uint32 x, uint32 y, uint32 destination, uint32 flags)
{
    PSX_RECT source;
    FUNCTION_MARKER(0x0000DC5Cu, "SHELL.DLL");
    source.x = x;
    source.y = y;
    source.w = r_u16(asset);
    source.h = r_u16(asset + 2u);
    v8_native_shell_bitmap_draw_rect(base, asset + 4u, &source, (const PSX_RECT *)psx_addr(destination, 8), flags);
}

static uint32 v8_enemy_preview_model(uint32 slot, uint32 mesh_s1)
{
    uint32 character, object, flags, mesh, y;
    character = (uint32)r_s8(0x80065676u + slot) & 0xFFFFu;
    object = sub_80021C20(character);
    flags = r_u32(object);
    w_u32(object, flags | 8u);
    mesh = sub_8001BDA0(r_u32(0x800737D4u), 11, mesh_s1);
    sub_8003E598(object, mesh);
    (void)sub_8001DC1C(object);
    y = r_u32(object + 76u);
    w_u32(object + 80u, 0x04000000u);
    w_u32(object + 72u, 0x04000000u);
    w_u16(object + 66u, 1251);
    w_u32(object + 76u, y + 0x002FF800u);
    (void)sub_8001D708(object);
    return object;
}

void sub_801042D4(uint32 base, uint32 resource, uint32 excluded, uint32 count, uint32 rectangles)
{
    uint32 index, scan, candidate, first, second, flags, font, preview, object, value;
    uint32 captures[4], position = 0, slot, row, active, label, callback, input, mesh_s1;
    sint32 direction, changed;
    MATRIX matrix;
    VECTOR translation;
    FUNCTION_MARKER(0x000042D4u, "SHELL.DLL");
    XASSERT(count > 0 && count <= 4);
    for (index = 0; index < 6; ++index)
    {
        w_u8(0x8006567Cu + index, index < count);
        if (index < count)
        {
            do
            {
                do
                {
                    candidate = (sub_80017160() * 12u) >> 15;
                } while ((excluded & (1u << candidate)) != 0);
                for (scan = 0; scan < index; ++scan)
                    if (r_s8(0x80065676u + scan) == (sint32)candidate)
                        break;
            } while (scan < index);
            w_u8(0x80065676u + index, candidate);
        }
        else
            w_u8(0x80065676u + index, 255);
    }
    flags = r_u32(0x80065908u);
    if ((flags & 32u) != 0)
        excluded = 0;
    sub_8010DC18(base, resource, 0, 0, 0);
    sub_80101A30(base, 4, base + 0x774u);
    (void)sub_8001D370();
    (void)v8_native_16DA8(&matrix);
    translation.vx = r_u32(base + 0x798u);
    translation.vy = r_u32(base + 0x79Cu);
    translation.vz = r_u32(base + 0x7A0u);
    (void)TransMatrix(&matrix, &translation);
    preview = v8_native_1A2CC((const PSX_RECT *)psx_addr(rectangles, 8), 112, 0xFFFFFFF3u, 0xFFFFFFFFu);
    value = r_u32(base + 0x13388u);
    font = sub_80019034(value + r_u32(value + 8u), 1);
    (void)sub_8001A4AC(preview, font);
    w_u8(font + 4u, 128);
    w_u8(font + 5u, 128);
    w_u8(font + 6u, 128);
    for (index = 0; index < count; ++index)
    {
        row = rectangles + index * 8u;
        first = r_u16(row + 2u);
        second = r_u16(row + 6u);
        w_u16(base + 0x11E06u, first + second);
        preview = v8_native_1A2CC((const PSX_RECT *)psx_addr(row, 8), 112, 0xFFFFFFF3u, 0xFFFFFFFFu);
        captures[index] = v8_native_1A24C((const PSX_RECT *)psx_addr(base + 0x11E04u, 8));
        sub_80019E20();
        active = r_s8(0x8006567Cu + index);
        label = r_u32(base + 0x11E0Cu + active * 4u);
        v8_native_19A58(font, label, (const PSX_RECT *)psx_addr(base + 0x11E04u, 8), 10, 0, 0);
        object = v8_enemy_preview_model(index, row);
        (void)v8_native_1D9C0(&matrix, 256);
        v8_native_1A4F8(preview, 0);
        (void)sub_80011A10();
        (void)render_object(object);
        DrawOTag((uint32 *)psx_addr(r_u32(0x80065910u) + 0x3FFCu, 4));
        (void)DrawSync(0);
        value = sub_8001A584(preview);
        (void)sub_8001A4AC(preview, value);
        (void)sub_8001A994(r_u32(object + 88u));
        (void)sub_8001D490(object);
    }
    mesh_s1 = rectangles + count * 8u;
    do
    {
        slot = position / 2u;
        row = rectangles + slot * 8u;
        first = r_u16(row + 2u);
        second = r_u16(row + 6u);
        w_u16(base + 0x11E06u, first + second);
        (void)sub_80011A10();
        sub_80019E20();
        sub_8010DC5C(base, resource, 0, 0, row, 0);
        preview = v8_native_1A2CC((const PSX_RECT *)psx_addr(row, 8), 112, 0xFFFFFFF3u, 0xFFFFFFFFu);
        object = v8_enemy_preview_model(slot, mesh_s1);
        (void)v8_native_1D9C0(&matrix, 256);
        (void)sub_8001D370();
        for (;;)
        {
            sub_80019E20();
            first = r_s16(base + 0x11E04u);
            second = r_s16(base + 0x11E06u);
            (void)sub_8001A2AC(captures[slot], first, second);
            w_u8(font + 4u, 128);
            w_u8(font + 5u, 128);
            w_u8(font + 6u, 128);
            active = r_s8(0x8006567Cu + slot);
            label = r_u32(base + 0x11E0Cu + active * 4u);
            v8_native_19A58(font, label, (const PSX_RECT *)psx_addr(base + 0x11E04u, 8), 10, 0, 0);
            w_u8(font + 4u, 124);
            w_u8(font + 5u, 95);
            w_u8(font + 6u, 22);
            if ((position & 1u) != 0)
            {
                v8_native_19A58(font, base + 0x7A8u, (const PSX_RECT *)psx_addr(base + 0x11E04u, 8), 8, 0, 0);
                v8_native_19A58(font, base + 0x7ACu, (const PSX_RECT *)psx_addr(base + 0x11E04u, 8), 9, 0, 0);
            }
            do
            {
                (void)sub_80011A10();
                v8_native_1A4F8(preview, 0);
                if ((position & 1u) == 0)
                {
                    v8_native_19A58(font, base + 0x7A8u, (const PSX_RECT *)psx_addr(base + 0x11E1Cu, 8), 8, 0, 0);
                    v8_native_19A58(font, base + 0x7ACu, (const PSX_RECT *)psx_addr(base + 0x11E1Cu, 8), 9, 0, 0);
                }
                (void)v8_native_1D9C0(&matrix, 256);
                if (r_s8(0x8006567Cu + slot) != 0)
                    (void)render_object(object);
                DrawOTag((uint32 *)psx_addr(r_u32(0x80065910u) + 0x3FFCu, 4));
                (void)RotMatrixY(16, (MATRIX *)psx_addr(object + 16u, sizeof(MATRIX)));
                callback = r_u32(object + 100u);
                if (callback != 0)
                    (void)v8_native_terrain_call3(callback, object, 0, 0);
                w_u32(object + 44u, 0x04000000u);
                w_u32(object + 36u, 0x04000000u);
                (void)VSync(0);
                (void)DrawSync(0);
                (void)sub_8001A584(preview);
                (void)SetDispMask(1);
                (void)sub_800120D4();
                first = r_u32(0x80065930u);
                second = r_u32(0x80065934u);
                input = first | second;
            } while ((input & 0xF8D00000u) == 0);
            mesh_s1 = input;
            (void)sub_8004445C(1, r_u32(base + 0x1338Cu), (input & 0x08400000u) != 0 ? 8 : 0);
            direction = (sint32)((input >> 29) & 1u) - (sint32)(input >> 31);
            if ((position & 1u) != 0)
            {
                changed = r_s8(0x8006567Cu + slot) + direction + 4;
                w_u8(0x8006567Cu + slot, changed % 4);
            }
            else if (direction != 0)
            {
                do
                {
                    changed = r_s8(0x80065676u + slot) + direction + 12;
                    changed %= 12;
                    w_u8(0x80065676u + slot, changed);
                } while ((excluded & (1u << ((uint32)changed & 31u))) != 0);
                break;
            }
            position = (position + ((input >> 30) & 1u) + 2u * count - ((input & 0x10000000u) != 0 ? 1u : 0u)) % (2u * count);
            if (position / 2u != slot || (input & 0x08D00000u) != 0)
                break;
        }
        v8_native_1A4F8(preview, 0);
        (void)v8_native_1D9C0(&matrix, 256);
        (void)sub_80011A10();
        if (r_s8(0x8006567Cu + slot) != 0)
            (void)render_object(object);
        DrawOTag((uint32 *)psx_addr(r_u32(0x80065910u) + 0x3FFCu, 4));
        (void)DrawSync(0);
        (void)sub_8001A584(preview);
        (void)sub_8001A994(r_u32(object + 88u));
        value = sub_8001D490(object);
        (void)sub_8001A4AC(preview, value);
        sub_80019E20();
        w_u8(font + 4u, 128);
        w_u8(font + 5u, 128);
        w_u8(font + 6u, 128);
        first = r_s16(base + 0x11E04u);
        second = r_s16(base + 0x11E06u);
        (void)sub_8001A2AC(captures[slot], first, second);
        active = r_s8(0x8006567Cu + slot);
        label = r_u32(base + 0x11E0Cu + active * 4u);
        v8_native_19A58(font, label, (const PSX_RECT *)psx_addr(base + 0x11E04u, 8), 10, 0, 0);
        if ((input & 0x08400000u) != 0)
        {
            for (scan = 0; scan < count; ++scan)
                if (r_s8(0x8006567Cu + scan) != 0)
                    break;
            if (scan == count)
            {
                if (r_s8(0x80065319u) == 1 && (r_u32(0x80065908u) & 4u) != 0)
                    w_u8(0x80065319u, 2);
                else
                {
                    value = r_u32(base + 0x1338Cu);
                    input = 0;
                    mesh_s1 = 0;
                    (void)sub_8004445C(1, value, 11);
                }
            }
        }
    } while ((input & 0x08D00000u) == 0);
    value = 0;
    for (index = 0; index < count; ++index)
        value = sub_800183EC(captures[index], value);
    (void)sub_800190A8(font);
}

void v8_native_shell_bitmap_draw(uint32 base, uint32 asset, uint32 source, uint32 destination, uint32 flags);
uint32 v8_native_1884C(uint8 *texture);
uint32 sub_80102264(uint32 base);
uint32 sub_80102334(uint32 base);
void sub_8001A0AC(uint32 rectangle, uint32 color);

void sub_8010DBF0(uint32 base, uint32 asset, uint32 flags)
{
    FUNCTION_MARKER(0x0000DBF0u, "SHELL.DLL");
    v8_native_shell_bitmap_draw(base, asset, base + 0x108Cu, base + 0x108Cu, flags);
}

uint32 sub_80105660(uint32 base, uint32 excluded)
{
    uint16 native_word_1;
    uint16 native_word_2;
    uint16 native_word_3;
    uint16 native_word_4;
    uint16 native_word_5;

    uint32 selected[2] = {0, 6}, state[2] = {0, 0}, objects[2], captures[4];
    sint32 bars[2][3] = {{0, 0, 0}, {0, 0, 0}};
    uint32 background[8], foreground[8], texture_a[4], texture_b[4];
    uint32 mode_packet[2] = {0x01000000u, 0}, sprite[5] = {0x04000000u, 0x67000000u, 0, 0, 0};
    uint32 resource, resources, font, heading, initial_preview, common, preview, allocation;
    uint32 player, index, row, value, first, second, third, x, y, offset, callback, object;
    uint32 input, color, result, ticks, deadline;
    sint32 delta, increment;
    MATRIX matrix;
    VECTOR translation;
    uint8 *sprite_bytes = (uint8 *)sprite;
    FUNCTION_MARKER(0x00005660u, "SHELL.DLL");
    (void)sub_80011834();
    resource = sub_80015F80(base + 0x858u);
    (void)sub_80102264(base);
    sub_800165CC(0);
    (void)SetDispMask(0);
    sub_80019E7C(1);
    sub_80019E20();
    offset = r_u32(resource + 0x44u);
    sub_8010DBF0(base, resource + offset, 0);
    resources = r_u32(base + 0x13388u);
    heading = sub_80019034(resources + r_u32(resources + 4u), 1);
    w_u8(heading + 4u, 124);
    w_u8(heading + 5u, 96);
    w_u8(heading + 6u, 0);
    v8_native_19A58(heading, base + 0x86Cu, (const PSX_RECT *)psx_addr(base + 0x11E74u, 8), 0x4442, 0, 0);
    v8_native_19A58(heading, base + 0x874u, (const PSX_RECT *)psx_addr(base + 0x11E74u, 8), 0x4446, 0, 0);
    w_u8(heading + 4u, 124);
    w_u8(heading + 5u, 96);
    w_u8(heading + 6u, 0);
    (void)sub_800190A8(heading);
    sub_80101A30(base, 4, base + 0x7D4u);
    initial_preview = v8_native_1A2CC((const PSX_RECT *)psx_addr(base + 0x11E54u, 8), 160, 0, 0);
    common = sub_8001AC44(r_u32(0x800737D4u), 10, 128, 0);
    value = r_u32(common + 48u);
    w_u16(value + 40u, 64);
    w_u16(common + 64u, 0xFC00u);
    w_u32(common + 72u, 0x04000000u);
    w_u32(common + 76u, 0x002FF800u);
    w_u32(common + 80u, 0x04000000u);
    (void)sub_8001DC1C(common);
    (void)sub_8001D708(common);
    offset = r_u32(resource + 0x38u);
    (void)build_textured_sprite((uint8 *)background, resource + offset, (uint8 *)texture_a, 94, 170);
    DrawPrim(background);
    (native_word_1 = (uint16)(414), (void)memcpy((uint8 *)background + 16, &native_word_1, sizeof(native_word_1)));
    DrawPrim(background);
    (void)v8_native_1884C((uint8 *)texture_a);
    offset = r_u32(resource + 0x3Cu);
    (void)build_textured_sprite((uint8 *)background, resource + offset, (uint8 *)texture_a, 0, 0);
    offset = r_u32(resource + 0x40u);
    (void)build_textured_sprite((uint8 *)foreground, resource + offset, (uint8 *)texture_b, 0, 0);
    (void)DrawSync(0);
    w_u8(0x800659D2u, 128);
    for (index = 0; index < 4; ++index)
    {
        row = base + (index < 2 ? 0x11E44u + index * 8u : 0x11E64u + (index - 2u) * 8u);
        captures[index] = v8_native_1A24C((const PSX_RECT *)psx_addr(row, 8));
    }
    resources = r_u32(base + 0x13388u);
    font = sub_80019034(resources + r_u32(resources + 8u), 1);
    (void)sub_8001A4AC(initial_preview, font);
    (void)sub_8001D3D8();
    (void)v8_native_16DA8(&matrix);
    for (;;)
    {
        ticks = r_u32(0x8005FFB4u);
        (void)sub_800120D4();
        for (player = 0; player < 2; ++player)
        {
            (void)sub_80011A10();
            if (state[player] == 0)
            {
                row = base + 0x11E64u + player * 8u;
                first = r_s16(row + 4u);
                second = r_s16(row + 6u);
                allocation = sub_80018124(first, second, 64, 256, 256, 256);
                sub_80019E20();
                first = r_s16(row);
                second = r_s16(row + 2u);
                (void)sub_8001A2AC(captures[player + 2u], first, second);
                x = r_s16(allocation);
                offset = r_u32(resource + selected[player] * 4u + 4u);
                y = r_s16(allocation + 2u);
                sub_8010DC18(base, resource + offset, x, y, 2);
                y = r_u16(allocation + 2u);
                x = r_u16(allocation);
                mode_packet[1] = ((y & 0x100u) >> 4) | ((x & 0x3FFu) >> 6) | 0x120u | ((y & 0x200u) << 2) | 0xE1000600u;
                DrawPrim(mode_packet);
                value = r_u8(allocation);
                sprite_bytes[12] = value & 63u;
                value = r_u8(allocation + 2u);
                sprite_bytes[13] = value;
                value = r_u16(row);
                (native_word_2 = (uint16)(value), (void)memcpy(sprite_bytes + 8, &native_word_2, sizeof(native_word_2)));
                value = r_u16(row + 2u);
                (native_word_3 = (uint16)(value), (void)memcpy(sprite_bytes + 10, &native_word_3, sizeof(native_word_3)));
                value = r_u16(row + 4u);
                (native_word_4 = (uint16)(value), (void)memcpy(sprite_bytes + 16, &native_word_4, sizeof(native_word_4)));
                value = r_s16(row + 6u);
                (native_word_5 = (uint16)(value), (void)memcpy(sprite_bytes + 18, &native_word_5, sizeof(native_word_5)));
                DrawPrim(sprite);
                result = DrawSync(0);
                (void)sub_800183EC(allocation, result);
                row = base + 0x11E44u + player * 8u;
                first = r_s16(row);
                second = r_s16(row + 2u);
                (void)sub_8001A2AC(captures[player], first, second);
                value = r_u32(base + 0x11C68u + selected[player] * 20u);
                v8_native_19A58(font, value, (const PSX_RECT *)psx_addr(row, 8), 10, 0, 0);
                color = r_u32(base + 0x11E7Cu + player * 4u);
                row = base + 0x11E34u + player * 8u;
                sub_8001A0AC(row, color);
                value = r_u32(base + 0x11C70u + selected[player] * 20u);
                v8_native_19A58(font, value, (const PSX_RECT *)psx_addr(row, 8), 2, 0, 0);
                color = r_u32(font + 4u);
                value = r_u32(base + 0x11E84u + player * 4u);
                w_u32(font + 4u, (color & 0xFF000000u) | value);
                v8_native_19A58(font, base + 0x7A8u, (const PSX_RECT *)psx_addr(row, 8), 0, 0, 0);
                v8_native_19A58(font, base + 0x7ACu, (const PSX_RECT *)psx_addr(row, 8), 1, 0, 0);
                w_u8(font + 4u, 128);
                w_u8(font + 5u, 128);
                w_u8(font + 6u, 128);
                preview = v8_native_1A2CC((const PSX_RECT *)psx_addr(base + 0x11E54u, 8), 0, 0, 0);
                objects[player] = sub_80021C20(selected[player] & 0xFFFFu);
                object = objects[player];
                if ((sint32)selected[player] < 12)
                {
                    value = r_u32(object);
                    w_u32(object, value | 8u);
                    value = sub_8001BDA0(r_u32(0x800737D4u), 11, preview);
                    sub_8003E598(objects[player], value);
                }
                first = r_u32(base + 0x810u);
                second = r_u32(base + 0x814u);
                third = r_u32(base + 0x818u);
                w_u32(objects[player] + 72u, first);
                w_u32(objects[player] + 76u, second);
                w_u32(objects[player] + 80u, third);
                (void)sub_8001D708(objects[player]);
                (void)sub_8001DC1C(objects[player]);
                (void)sub_8001A4AC(preview, 0);
                sub_8004454C(player + 1u, r_u32(base + 0x1338Cu), 4);
                ++state[player];
            }
            else if (state[player] == 1 || state[player] == 2)
            {
                if (state[player] == 1)
                {
                    w_u16(0x80065A30u, (((320u - (player << 8)) & 0x3FFu) >> 6) | 0x110u);
                    color = r_u32(base + 0x11E7Cu + player * 4u);
                    preview = v8_native_1A2CC((const PSX_RECT *)psx_addr(base + 0x11E54u + player * 8u, 8), 160, 0xFFFFFFE4u, color);
                    v8_native_1A4F8(preview, 0);
                    sub_8001D404(0, base + 0x628u, 0xFFFFFFu);
                    translation.vx = r_u32(base + 0x87Cu);
                    translation.vy = r_u32(base + 0x880u);
                    translation.vz = r_u32(base + 0x884u);
                    (void)TransMatrix(&matrix, &translation);
                    (void)v8_native_1D9C0(&matrix, 512);
                    (void)sub_8001D370();
                    (void)RotMatrixY(32, (MATRIX *)psx_addr(objects[player] + 16u, sizeof(MATRIX)));
                    object = objects[player];
                    callback = r_u32(object + 100u);
                    if (callback != 0)
                    {
                        (void)v8_native_terrain_call3(callback, object, 0, 0);
                        object = objects[player];
                        callback = r_u32(object + 100u);
                    }
                    if (callback != 0)
                        (void)v8_native_terrain_call3(callback, object, 0, 0);
                    object = objects[player];
                    if ((r_u32(object) & 0x01100000u) == 0x00100000u)
                    {
                        value = r_u16(object + 162u);
                        index = value < 0x1401u ? 3 : (value < 0x2001u ? 1 : 2);
                        sub_8004454C(player + 1u, r_u32(base + 0x1338Cu), index);
                        object = objects[player];
                        value = r_u32(object);
                        w_u32(object, value | 0x01000000u);
                    }
                    object = objects[player];
                    w_u32(object + 44u, 0x04000000u);
                    w_u32(object + 36u, 0x04000000u);
                    (void)render_object(objects[player]);
                    (void)render_object(common);
                    DrawOTag((uint32 *)psx_addr(r_u32(0x80065910u) + 0x3FFCu, 4));
                    (void)DrawSync(0);
                    result = sub_8001A584(preview);
                    (void)sub_8001A4AC(preview, result);
                }
                sub_80019E20();
                for (index = 0; index < 3; ++index)
                {
                    value = r_u8(0x8005EA80u + selected[player] * 36u + index);
                    delta = (sint32)(value - (uint32)bars[player][index]);
                    increment = delta < -1 ? -1 : (delta > 1 ? 1 : delta);
                    bars[player][index] = (sint32)((uint32)bars[player][index] + (uint32)increment);
                    sub_80104C88(player != 0 ? 448 : 128, 176u + index * 28u, 98, (uint32)bars[player][index] * 5u, background, foreground);
                }
            }
            input = r_u32(0x80065930u + player * 4u);
            if ((input & 0xA8D00000u) != 0 || (r_u32(0x80065930u) & 0x00900000u) != 0)
            {
                (void)sub_8004445C(player + 1u, r_u32(base + 0x1338Cu), 0);
                if (state[player] != 2)
                {
                    input = r_u32(0x80065930u + player * 4u);
                    if ((input & 0x08400000u) != 0 && selected[1u - player] == selected[player] && (r_u32(0x80065908u) & 32u) == 0)
                    {
                        (void)sub_8004445C(player + 1u, r_u32(base + 0x1338Cu), 11);
                        continue;
                    }
                    if (selected[player] != selected[1u - player])
                        (void)sub_8001A994(r_u32(objects[player] + 88u));
                    (void)sub_8001D490(objects[player]);
                }
                input = r_u32(0x80065930u + player * 4u);
                if ((input & 0x08400000u) != 0)
                {
                    if (state[player] != 2)
                    {
                        resources = r_u32(base + 0x1338Cu);
                        value = r_u8(base + 0x11C74u + selected[player] * 20u);
                        (void)sub_8004445C(player + 3u, resources, value);
                        if (state[1u - player] != 2)
                        {
                            color = r_u32(base + 0x11E7Cu + player * 4u);
                            row = base + 0x11E34u + player * 8u;
                            sub_8001A0AC(row, color);
                            v8_native_19A58(font, base + 0x11B78u, (const PSX_RECT *)psx_addr(row, 8), 2, 0, 0);
                        }
                        state[player] = 2;
                    }
                }
                else
                {
                    state[player] = 0;
                    do
                    {
                        input = r_u32(0x80065930u + player * 4u);
                        selected[player] = (selected[player] + ((input >> 29) & 1u) + ((input & 0x80000000u) != 0 ? 12u : 13u)) % 13u;
                    } while ((excluded & (1u << selected[player])) != 0);
                }
            }
            (void)SetDispMask(1);
        }
        sub_80019E20();
        deadline = ticks + 2u;
        if ((sint32)r_u32(0x8005FFB4u) < (sint32)deadline)
            do
            {
                (void)VSync(0);
            } while ((sint32)r_u32(0x8005FFB4u) < (sint32)deadline);
        if (state[0] == 2 && state[1] == 2)
            break;
        first = r_u32(0x80065930u);
        second = r_u32(0x80065934u);
        if (((first | second) & 0x00900000u) != 0)
            break;
    }
    first = r_u32(0x80065930u);
    second = r_u32(0x80065934u);
    if (((first | second) & 0x00900000u) != 0)
        (void)sub_8004445C(1, r_u32(base + 0x1338Cu), 8);
    for (index = 0; index < 6; ++index)
        w_u8(0x80065676u + index, 255);
    result = 0;
    for (index = 0; index < 4; ++index)
        result = sub_800183EC(captures[index], result);
    (void)sub_8001AF48(common, result);
    (void)sub_800190A8(font);
    sub_80102334(base);
    (void)sub_800119C0(r_u32(0x80065308u));
    sub_80045088(resource);
    return selected[0] | (selected[1] << 8);
}

uint32 sub_801063E4(uint32 base, uint32 excluded)
{
    uint16 native_word_1;
    uint16 native_word_2;
    uint16 native_word_3;
    uint16 native_word_4;
    uint16 native_word_5;

    uint32 selected[2] = {0, 6}, state[2] = {0, 0}, objects[2], captures[4];
    sint32 bars[2][3] = {{0, 0, 0}, {0, 0, 0}};
    uint32 background[8], foreground[8], texture_a[4], texture_b[4];
    uint32 mode_packet[2] = {0x01000000u, 0}, sprite[5] = {0x04000000u, 0x67000000u, 0, 0, 0};
    uint32 resource, resources, font, heading, initial_preview, common, preview, allocation;
    uint32 player, index, row, value, first, second, third, x, y, offset, callback, object;
    uint32 input, color, result, ticks, deadline;
    sint32 delta, increment;
    MATRIX matrix;
    VECTOR translation;
    uint8 *sprite_bytes = (uint8 *)sprite;
    FUNCTION_MARKER(0x000063E4u, "SHELL.DLL");
    (void)sub_80011834();
    resource = sub_80015F80(base + 0x858u);
    (void)sub_80102264(base);
    sub_800165CC(0);
    (void)SetDispMask(0);
    for (;;)
    {
        (void)sub_8001A994(r_u32(0x800737D4u));
        state[1] = 0;
        state[0] = 0;
        sub_80019E7C(1);
        sub_80019E20();
        offset = r_u32(resource + 0x48u);
        sub_8010DBF0(base, resource + offset, 0);
        resources = r_u32(base + 0x13388u);
        heading = sub_80019034(resources + r_u32(resources + 4u), 1);
        w_u8(heading + 4u, 124);
        w_u8(heading + 5u, 96);
        w_u8(heading + 6u, 0);
        v8_native_19A58(heading, base + 0x88Cu, (const PSX_RECT *)psx_addr(base + 0x11ECCu, 8), 0x444A, 0, 0);
        (void)sub_800190A8(heading);
        sub_80101A30(base, 4, base + 0x7D4u);
        initial_preview = v8_native_1A2CC((const PSX_RECT *)psx_addr(base + 0x11EACu, 8), 160, 0, 0);
        common = sub_8001AC44(r_u32(0x800737D4u), 10, 128, 0);
        value = r_u32(common + 48u);
        w_u16(value + 40u, 64);
        w_u16(common + 64u, 0xFC00u);
        w_u32(common + 72u, 0x04000000u);
        w_u32(common + 76u, 0x002FF800u);
        w_u32(common + 80u, 0x04000000u);
        (void)sub_8001DC1C(common);
        (void)sub_8001D708(common);
        for (index = 0; index < 4; ++index)
        {
            row = base + (index < 2 ? 0x11E9Cu + index * 8u : 0x11EBCu + (index - 2u) * 8u);
            captures[index] = v8_native_1A24C((const PSX_RECT *)psx_addr(row, 8));
        }
        offset = r_u32(resource + 0x38u);
        (void)build_textured_sprite((uint8 *)background, resource + offset, (uint8 *)texture_a, 188, 68);
        DrawPrim(background);
        (native_word_1 = (uint16)(280), (void)memcpy((uint8 *)background + 18, &native_word_1, sizeof(native_word_1)));
        DrawPrim(background);
        (void)v8_native_1884C((uint8 *)texture_a);
        offset = r_u32(resource + 0x3Cu);
        (void)build_textured_sprite((uint8 *)background, resource + offset, (uint8 *)texture_a, 0, 0);
        offset = r_u32(resource + 0x40u);
        (void)build_textured_sprite((uint8 *)foreground, resource + offset, (uint8 *)texture_b, 0, 0);
        (void)DrawSync(0);
        resources = r_u32(base + 0x13388u);
        offset = r_u32(resources + 8u);
        w_u8(0x800659D2u, 128);
        font = sub_80019034(resources + offset, 1);
        (void)sub_8001A4AC(initial_preview, font);
        (void)sub_8001D3D8();
        (void)v8_native_16DA8(&matrix);
        for (;;)
        {
            ticks = r_u32(0x8005FFB4u);
            (void)sub_800120D4();
            for (player = 0; player < 2; ++player)
            {
                (void)sub_80011A10();
                if (state[player] == 0)
                {
                    row = base + 0x11EBCu + player * 8u;
                    first = r_s16(row + 4u);
                    second = r_s16(row + 6u);
                    allocation = sub_80018124(first, second, 64, 256, 256, 256);
                    sub_80019E20();
                    first = r_s16(row);
                    second = r_s16(row + 2u);
                    (void)sub_8001A2AC(captures[player + 2u], first, second);
                    x = r_s16(allocation);
                    offset = r_u32(resource + selected[player] * 4u + 4u);
                    y = r_s16(allocation + 2u);
                    sub_8010DC18(base, resource + offset, x, y, 2);
                    y = r_u16(allocation + 2u);
                    x = r_u16(allocation);
                    mode_packet[1] = ((y & 0x100u) >> 4) | ((x & 0x3FFu) >> 6) | 0x120u | ((y & 0x200u) << 2) | 0xE1000600u;
                    DrawPrim(mode_packet);
                    value = r_u8(allocation);
                    sprite_bytes[12] = value & 63u;
                    value = r_u8(allocation + 2u);
                    sprite_bytes[13] = value;
                    value = r_u16(row);
                    (native_word_2 = (uint16)(value), (void)memcpy(sprite_bytes + 8, &native_word_2, sizeof(native_word_2)));
                    value = r_u16(row + 2u);
                    (native_word_3 = (uint16)(value), (void)memcpy(sprite_bytes + 10, &native_word_3, sizeof(native_word_3)));
                    value = r_u16(row + 4u);
                    (native_word_4 = (uint16)(value), (void)memcpy(sprite_bytes + 16, &native_word_4, sizeof(native_word_4)));
                    value = r_s16(row + 6u);
                    (native_word_5 = (uint16)(value), (void)memcpy(sprite_bytes + 18, &native_word_5, sizeof(native_word_5)));
                    DrawPrim(sprite);
                    result = DrawSync(0);
                    (void)sub_800183EC(allocation, result);
                    sub_80019E20();
                    row = base + 0x11E9Cu + player * 8u;
                    first = r_s16(row);
                    second = r_s16(row + 2u);
                    (void)sub_8001A2AC(captures[player], first, second);
                    value = r_u32(base + 0x11C68u + selected[player] * 20u);
                    v8_native_19A58(font, value, (const PSX_RECT *)psx_addr(row, 8), 10, 0, 0);
                    color = r_u32(base + 0x11ED4u + player * 4u);
                    row = base + 0x11E8Cu + player * 8u;
                    sub_8001A0AC(row, color);
                    value = r_u32(base + 0x11C70u + selected[player] * 20u);
                    v8_native_19A58(font, value, (const PSX_RECT *)psx_addr(row, 8), 2, 0, 0);
                    color = r_u32(font + 4u);
                    value = r_u32(base + 0x11EDCu + player * 4u);
                    w_u32(font + 4u, (color & 0xFF000000u) | value);
                    v8_native_19A58(font, base + 0x7A8u, (const PSX_RECT *)psx_addr(row, 8), 0, 0, 0);
                    v8_native_19A58(font, base + 0x7ACu, (const PSX_RECT *)psx_addr(row, 8), 1, 0, 0);
                    w_u8(font + 4u, 128);
                    w_u8(font + 5u, 128);
                    w_u8(font + 6u, 128);
                    preview = v8_native_1A2CC((const PSX_RECT *)psx_addr(base + 0x11EACu, 8), 0, 0, 0);
                    objects[player] = sub_80021C20(selected[player] & 0xFFFFu);
                    object = objects[player];
                    if ((sint32)selected[player] < 12)
                    {
                        value = r_u32(object);
                        w_u32(object, value | 8u);
                        value = sub_8001BDA0(r_u32(0x800737D4u), 11, allocation);
                        sub_8003E598(objects[player], value);
                    }
                    first = r_u32(base + 0x810u);
                    second = r_u32(base + 0x814u);
                    third = r_u32(base + 0x818u);
                    w_u32(objects[player] + 72u, first);
                    w_u32(objects[player] + 76u, second);
                    w_u32(objects[player] + 80u, third);
                    (void)sub_8001D708(objects[player]);
                    (void)sub_8001DC1C(objects[player]);
                    (void)sub_8001A4AC(preview, 0);
                    sub_8004454C(player + 1u, r_u32(base + 0x1338Cu), 4);
                    ++state[player];
                }
                else if (state[player] == 1 || state[player] == 2)
                {
                    if (state[player] == 1)
                    {
                        value = r_u16(base + 0x11EB0u);
                        w_u16(0x80065A30u, (((320u - (player << 8)) & 0x3FFu) >> 6) | 0x110u);
                        color = r_u32(base + 0x11ED4u + player * 4u);
                        preview = v8_native_1A2CC((const PSX_RECT *)psx_addr(base + 0x11EACu + player * 8u, 8), (sint16)value / 2, 0xFFFFFFE4u, color);
                        v8_native_1A4F8(preview, 0);
                        sub_8001D404(0, base + 0x628u, 0xFFFFFFu);
                        translation.vx = r_u32(base + 0x87Cu);
                        translation.vy = r_u32(base + 0x880u);
                        translation.vz = r_u32(base + 0x884u);
                        (void)TransMatrix(&matrix, &translation);
                        (void)v8_native_1D9C0(&matrix, 512);
                        (void)sub_8001D370();
                        (void)RotMatrixY(32, (MATRIX *)psx_addr(objects[player] + 16u, sizeof(MATRIX)));
                        object = objects[player];
                        callback = r_u32(object + 100u);
                        if (callback != 0)
                        {
                            (void)v8_native_terrain_call3(callback, object, 0, 0);
                            object = objects[player];
                            callback = r_u32(object + 100u);
                        }
                        if (callback != 0)
                            (void)v8_native_terrain_call3(callback, object, 0, 0);
                        object = objects[player];
                        if ((r_u32(object) & 0x01100000u) == 0x00100000u)
                        {
                            value = r_u16(object + 162u);
                            index = value < 0x1401u ? 3 : (value < 0x2001u ? 1 : 2);
                            sub_8004454C(player + 1u, r_u32(base + 0x1338Cu), index);
                            object = objects[player];
                            value = r_u32(object);
                            w_u32(object, value | 0x01000000u);
                        }
                        object = objects[player];
                        w_u32(object + 44u, 0x04000000u);
                        w_u32(object + 36u, 0x04000000u);
                        (void)render_object(objects[player]);
                        (void)render_object(common);
                        DrawOTag((uint32 *)psx_addr(r_u32(0x80065910u) + 0x3FFCu, 4));
                        (void)DrawSync(0);
                        result = sub_8001A584(preview);
                        (void)sub_8001A4AC(preview, result);
                    }
                    sub_80019E20();
                    for (index = 0; index < 3; ++index)
                    {
                        value = r_u8(0x8005EA80u + selected[player] * 36u + index);
                        delta = (sint32)(value - (uint32)bars[player][index]);
                        increment = delta < -1 ? -1 : (delta > 1 ? 1 : delta);
                        bars[player][index] = (sint32)((uint32)bars[player][index] + (uint32)increment);
                        sub_80104C88(222, (player != 0 ? 286u : 74u) + index * 28u, 98, (uint32)bars[player][index] * 5u, background, foreground);
                    }
                }
                input = r_u32(0x80065930u + player * 4u);
                if ((input & 0xA8D00000u) != 0 || (r_u32(0x80065930u) & 0x00900000u) != 0)
                {
                    (void)sub_8004445C(player + 1u, r_u32(base + 0x1338Cu), 0);
                    if (state[player] != 2)
                    {
                        input = r_u32(0x80065930u + player * 4u);
                        if ((input & 0x08400000u) != 0 && selected[1u - player] == selected[player] && (r_u32(0x80065908u) & 32u) == 0)
                        {
                            (void)sub_8004445C(player + 1u, r_u32(base + 0x1338Cu), 11);
                            continue;
                        }
                        if (selected[player] != selected[1u - player] || state[1u - player] == 2)
                            (void)sub_8001A994(r_u32(objects[player] + 88u));
                        (void)sub_8001D490(objects[player]);
                    }
                    input = r_u32(0x80065930u + player * 4u);
                    if ((input & 0x08400000u) != 0)
                    {
                        if (state[player] != 2)
                        {
                            resources = r_u32(base + 0x1338Cu);
                            value = r_u8(base + 0x11C74u + selected[player] * 20u);
                            (void)sub_8004445C(player + 3u, resources, value);
                            if (state[1u - player] != 2)
                            {
                                color = r_u32(base + 0x11ED4u + player * 4u);
                                row = base + 0x11E8Cu + player * 8u;
                                sub_8001A0AC(row, color);
                                v8_native_19A58(font, base + 0x11B78u, (const PSX_RECT *)psx_addr(row, 8), 2, 0, 0);
                            }
                            state[player] = 2;
                        }
                    }
                    else
                    {
                        state[player] = 0;
                        do
                        {
                            input = r_u32(0x80065930u + player * 4u);
                            selected[player] = (selected[player] + ((input >> 29) & 1u) + ((input & 0x80000000u) != 0 ? 12u : 13u)) % 13u;
                        } while ((excluded & (1u << selected[player])) != 0);
                    }
                }
                (void)SetDispMask(1);
            }
            sub_80019E20();
            deadline = ticks + 2u;
            if ((sint32)r_u32(0x8005FFB4u) < (sint32)deadline)
                do
                {
                    (void)VSync(0);
                } while ((sint32)r_u32(0x8005FFB4u) < (sint32)deadline);
            if (state[0] == 2 && state[1] == 2)
                break;
            first = r_u32(0x80065930u);
            second = r_u32(0x80065934u);
            if (((first | second) & 0x00900000u) != 0)
                break;
        }
        color = r_u32(base + 0x11ED4u);
        sub_8001A0AC(base + 0x11E8Cu, color);
        v8_native_19A58(font, base + 0x89Cu, (const PSX_RECT *)psx_addr(base + 0x11E8Cu, 8), 2, 0, 0);
        color = r_u32(base + 0x11ED8u);
        sub_8001A0AC(base + 0x11E94u, color);
        v8_native_19A58(font, base + 0x8A8u, (const PSX_RECT *)psx_addr(base + 0x11E94u, 8), 2, 0, 0);
        result = v8_native_1884C((uint8 *)texture_a);
        result = v8_native_1884C((uint8 *)texture_b);
        for (index = 0; index < 4; ++index)
            result = sub_800183EC(captures[index], result);
        (void)sub_8001AF48(common, result);
        (void)sub_800190A8(font);
        first = r_u32(0x80065930u);
        second = r_u32(0x80065934u);
        if (((first | second) & 0x08400000u) == 0)
        {
            (void)sub_8004445C(1, r_u32(base + 0x1338Cu), 0);
            break;
        }
        sub_80019E20();
        color = r_u32(base + 0x11ED4u);
        sub_8001A0AC(base + 0x8B4u, color);
        color = r_u32(base + 0x11ED8u);
        sub_8001A0AC(base + 0x8BCu, color);
        resources = r_u32(base + 0x13388u);
        heading = sub_80019034(resources + r_u32(resources + 4u), 1);
        w_u8(heading + 4u, 124);
        w_u8(heading + 5u, 96);
        w_u8(heading + 6u, 0);
        offset = r_u32(resource + 0x48u);
        v8_native_shell_bitmap_draw(base, resource + offset, base + 0x43Cu, base + 0x11ECCu, 0);
        v8_native_19A58(heading, base + 0x828u, (const PSX_RECT *)psx_addr(base + 0x11ECCu, 8), 0x444A, 0, 0);
        (void)sub_800190A8(heading);
        (void)sub_8001A994(r_u32(0x800737D4u));
        offset = r_u32(resource + 0x4Cu);
        sub_801042D4(base, resource + offset, (1u << selected[0]) | (1u << selected[1]), 3, base + 0x8C4u);
        first = r_u32(0x80065930u);
        second = r_u32(0x80065934u);
        if (((first | second) & 0x00100000u) == 0)
            break;
    }
    sub_80102334(base);
    (void)sub_800119C0(r_u32(0x80065308u));
    sub_80045088(resource);
    return selected[0] | (selected[1] << 8);
}

uint32 load_read_be16(uint32 *cursor);

uint32 sub_8010063C(uint32 source)
{
    uint32 cursor = source, rectangle, value, origin, previous;
    FUNCTION_MARKER(0x0000063Cu, "LOAD.DLL");
    rectangle = sub_800116F4(20);
    value = load_read_be16(&cursor);
    w_u16(rectangle + 12u, value);
    value = load_read_be16(&cursor);
    w_u16(rectangle + 14u, value);
    value = load_read_be16(&cursor);
    origin = r_u16(rectangle + 12u);
    w_u16(rectangle + 16u, value - origin + 1u);
    value = load_read_be16(&cursor);
    origin = r_u16(rectangle + 14u);
    w_u16(rectangle + 18u, value - origin + 1u);
    (void)load_read_be16(&cursor);
    value = load_read_be16(&cursor);
    w_u16(rectangle + 8u, value);
    value = load_read_be16(&cursor);
    w_u16(rectangle + 10u, value);
    previous = r_u32(0x80065AA8u);
    w_u32(0x80065AA8u, rectangle);
    w_u32(previous, rectangle);
    w_u32(rectangle + 4u, previous);
    w_u32(rectangle, 0x80065AA4u);
    return 0x80065AA4u;
}

uint32 sub_80100594(uint32 source, uint32 incoming_s1)
{
    FUNCTION_MARKER(0x00000594, "LOAD.DLL");
    (void)sub_800187E4(source, 0x80065A28, incoming_s1);
    w_u8(0x800659D2, 128);
    return 128;
}

// The original game offset remains the single stream position owner
static uint8 *v8_asset_data;
static uint32 v8_asset_bytes;

// The caller owns the returned host bytes
uint8 *v8_asset_file_read(const char *filename, uint32 *bytes)
{
    char path[260];
    size_t length, actual, index;
    uint8 *data;
    uint32 character;
    if (filename == NULL || bytes == NULL)
        return NULL;
    for (index = 0; filename[index] != 0; ++index)
    {
        if (index + 1u >= sizeof(path))
            return NULL;
        character = (uint8)filename[index];
        if (character >= 'a' && character <= 'z')
            character -= 'a' - 'A';
        path[index] = (char)character;
    }
    path[index] = 0;
    if (!xport_cd_file_size_native(path, "DATA", &length) || length > 0xFFFFFFFFu)
        return NULL;
    data = (uint8 *)malloc(length != 0 ? length : 1);
    if (data == NULL)
        return NULL;
    if (!xport_cd_file_read_native(path, "DATA", data, length, &actual) || actual != length)
    {
        free(data);
        return NULL;
    }
    *bytes = (uint32)length;
    return data;
}

uint32 sub_80045134(uint32 address, uint32 bytes);
void sub_80045088(uint32 address);

uint32 v8_asset_load_file(const char *filename)
{
    uint32 bytes, allocation;
    uint8 *data = v8_asset_file_read(filename, &bytes);
    if (data == NULL)
        return 0;
    if (bytes > 0xFFFFF800u)
    {
        free(data);
        return 0;
    }
    allocation = sub_800116F4((bytes + 2047u) & 0xFFFFF800u);
    if (allocation == 0)
    {
        free(data);
        return 0;
    }
    if (bytes != 0 && !xport_guest_copy(xport_guest_ref(allocation), xport_host_ref(data), bytes))
    {
        free(data);
        sub_80045088(allocation);
        return 0;
    }
    free(data);
    return sub_80045134(allocation, bytes);
}

static sint32 v8_asset_guest_path(uint32 filename, char *path, uint32 capacity)
{
    uint32 index, character;
    for (index = 0; index < capacity; ++index)
    {
        character = r_u8(filename + index);
        path[index] = (char)character;
        if (character == 0)
            return 1;
    }
    return 0;
}

uint32 v8_asset_load_file_guest(uint32 filename)
{
    char path[260];
    if (!v8_asset_guest_path(filename, path, sizeof(path)))
        return 0;
    return v8_asset_load_file(path);
}

sint32 v8_asset_stream_open_guest(uint32 filename)
{
    char path[260];
    if (!v8_asset_guest_path(filename, path, sizeof(path)))
        return 0;
    return v8_asset_stream_open(path);
}

sint32 v8_asset_stream_open(const char *filename)
{
    uint32 bytes;
    uint8 *data;
    if (v8_asset_data != NULL)
        return 0;
    data = v8_asset_file_read(filename, &bytes);
    if (data == NULL)
        return 0;
    v8_asset_data = data;
    v8_asset_bytes = bytes;
    w_u32(0x800659B0u, 0);
    return 1;
}

sint32 v8_asset_stream_active(void)
{
    return v8_asset_data != NULL;
}

sint32 v8_asset_stream_read_host(void *destination, uint32 bytes)
{
    uint32 position;
    if (v8_asset_data == NULL || (destination == NULL && bytes != 0))
        return 0;
    position = r_u32(0x800659B0u);
    if (position > v8_asset_bytes || bytes > v8_asset_bytes - position)
        return 0;
    if (bytes != 0)
        memcpy(destination, v8_asset_data + position, bytes);
    w_u32(0x800659B0u, position + bytes);
    return 1;
}

sint32 v8_asset_stream_read_guest(uint32 destination, uint32 bytes)
{
    uint32 position;
    if (v8_asset_data == NULL)
        return 0;
    position = r_u32(0x800659B0u);
    if (position > v8_asset_bytes || bytes > v8_asset_bytes - position)
        return 0;
    if (bytes != 0 && !xport_guest_copy(xport_guest_ref(destination), xport_host_ref(v8_asset_data + position), bytes))
        return 0;
    w_u32(0x800659B0u, position + bytes);
    return 1;
}

sint32 v8_asset_stream_seek(uint32 position, uint32 relative)
{
    if (v8_asset_data == NULL)
        return 0;
    if (relative != 0)
        position += r_u32(0x800659B0u);
    if (position > v8_asset_bytes)
        return 0;
    w_u32(0x800659B0u, position);
    return 1;
}

void v8_asset_stream_close(void)
{
    free(v8_asset_data);
    v8_asset_data = NULL;
    v8_asset_bytes = 0;
}

uint32 sub_80015BE4(void)
{
    FUNCTION_MARKER(0x80015BE4u, "SLUS_005.10");
    return r_u32(0x800659B0u);
}

uint32 sub_8001FDE8(uint32 list)
{
    uint32 result, node, previous, next, tail;
    FUNCTION_MARKER(0x8001FDE8u, "SLUS_005.10");
    result = r_u32(list + 8u);
    while (result != list)
    {
        node = r_u32(list);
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

uint32 v8_native_find_object(uint32 list, sint32 identifier);
uint32 sub_80021FD8(sint32 identifier);
uint32 sub_8002036C(uint32 object, uint32 incoming_s1);

uint32 sub_80023B40(void)
{
    uint32 lane, object, flags, choice, selected, product;
    FUNCTION_MARKER(0x80023B40u, "SLUS_005.10");
    for (lane = 0u; lane < 4u; ++lane)
    {
        if (r_s8(0x80065676u + lane) < 0)
            continue;
        if (r_s8(0x80065A04u + lane) == 0)
            continue;
        if (v8_native_find_object(0x80065A18u, (sint32)lane + 1) != 0u)
            continue;
        object = sub_80021FD8((sint32)lane + 1);
        if (object == 0u)
            continue;
        flags = r_u32(object);
        w_u8(object + 8u, 1u);
        w_u32(object, flags & 0xFFFFFFu);
        selected = 0u;
        while (selected < 3u)
        {
            choice = (sub_80017160() << 2u) >> 15u;
            flags = r_u32(object);
            choice = r_u32(0x8005E964u + (choice << 2u));
            if ((flags & choice) != 0u)
                continue;
            w_u32(object, flags | choice);
            ++selected;
        }
        if (r_s8(0x8006531Au) == 0)
            (void)sub_8002E604(object, r_u16(object + 12u) >> 1u);
        (void)sub_8002036C(object, selected);
        product = (uint32)(sint32)r_s16(object + 20u) * 4577u;
        w_u32(object + 128u, (uint32)((sint32)product / 32));
        w_u32(object + 132u, 0u);
        product = (uint32)(sint32)r_s16(object + 32u) * 4577u;
        w_u32(object + 136u, (uint32)((sint32)product / 32));
        w_u8(0x80065A04u + lane, r_u8(0x80065A04u + lane) - 1u);
    }
    return 0u;
}

uint32 sub_8004410C(void);

uint32 sub_8002D44C(uint32 object)
{
    uint32 voice, resources, character, table, sample;
    FUNCTION_MARKER(0x8002D44Cu, "SLUS_005.10");
    voice = sub_8004410C();
    resources = r_u32(object + 88u);
    character = r_u8(object + 208u);
    table = r_u32(resources + 8u);
    sample = r_u8(0x8005EC74u + character);
    return sub_8004445C(voice, table, sample);
}

uint32 sub_80019CBC(uint32 record, const char *text, uint32 x, uint32 y)
{
    size_t bytes;
    FUNCTION_MARKER(0x80019CBCu, "SLUS_005.10");
    bytes = strlen(text) + 1u;
    strcpy((char *)psx_addr(record + 8u, bytes), text);
    w_u16(record + 2u, 0u);
    w_u16(record, 512u);
    w_u16(record + 4u, x);
    w_u16(record + 6u, y);
    return 512u;
}

uint32 sub_800129E8(uint32 player, const char *message)
{
    uint32 width, viewport, record, y;
    sint32 x;
    FUNCTION_MARKER(0x800129E8u, "SLUS_005.10");
    width = v8_text_width_host(r_u32(0x8006592Cu), message);
    viewport = player != 0u ? r_u32(0x800659DCu) : 320u;
    x = (sint32)(viewport - width) / 2;
    record = 0x8006EEF0u + player * 264u;
    if (player != 0u)
        y = (uint32)(r_s32(0x800659E0u) / 2);
    else
        y = r_u32(0x80065314u) == 2u ? 152u : 120u;
    return sub_80019CBC(record, message, (uint32)x, y);
}

uint32 sub_8001FF58(uint32 list, uint32 kind, uint32 excluded);
uint32 sub_8001FFD4(uint32 list, uint32 kind);
void sub_800205A0(uint32 node);
void sub_800205F8(uint32 object);
uint32 sub_8003D080(uint32 mask, uint32 source, uint32 incoming_v1);

uint32 sub_8003CEE0(uint32 mask, uint32 position, const sint32 *velocity, uint32 incoming_v1)
{
    uint32 index, asset, model, object, x, y, z;
    FUNCTION_MARKER(0x8003CEE0, "SLUS_005.10");
    index = sub_8003CE24(mask, incoming_v1);
    asset = r_u32(0x80065BB8);
    model = r_u16(0x8005EC84 + index * 2);
    object = sub_8001AC44(asset, model, 148, 0);
    w_u32(object + 100, 0x8003CD0C);
    x = r_u32(position);
    y = r_u32(position + 4);
    z = r_u32(position + 8);
    w_u32(object + 72, x);
    w_u32(object + 76, y);
    w_u32(object + 80, z);
    x = velocity[0];
    y = velocity[1];
    z = velocity[2];
    w_u32(object + 136, x);
    w_u32(object + 140, y);
    w_u32(object + 144, z);
    w_u8(object + 135, 2);
    (void)sub_8002036C(object, position);
    return object;
}

uint32 sub_80022120(uint32 object)
{
    uint32 node, source, flags, kind, random, product;
    sint32 identifier, velocity[3];
    FUNCTION_MARKER(0x80022120, "SLUS_005.10");
    kind = r_u8(object + 4);
    if (kind != 0)
        return kind;
    identifier = r_s16(object + 6);
    node = sub_8001FF58(0x80065A50, identifier, 0);
    if (node != 0)
    {
        source = r_u32(node + 8);
        flags = r_u32(source);
        if ((flags & 2) != 0)
        {
            w_u32(source, (flags & ~2) | 0x200);
            source = r_u32(node + 8);
            return sub_8003D080(0x7F780000, source, flags);
        }
        if ((flags & 0x200) != 0)
            return flags & 0x200;
        sub_800205A0(node);
        w_u16(object + 6, 0);
    }
    source = sub_8001FFD4(0x80065A18, identifier);
    if (source != 0 && r_u8(source + 4) == 3)
        sub_800205F8(source);
    if (r_u16(object + 12) < 121)
        return 1;
    random = sub_80017160() & 3;
    if (random != 0)
        return random;
    random = sub_80017160();
    product = random << 1;
    product = (product + random) << 6;
    product = (product - random) << 2;
    product = (product - random) << 2;
    product -= random;
    velocity[0] = ((sint32)product >> 15) - 1525;
    velocity[1] = -4577;
    random = sub_80017160();
    product = random << 1;
    product = (product + random) << 6;
    product = (product - random) << 2;
    product = (product - random) << 2;
    product -= random;
    velocity[2] = ((sint32)product >> 15) - 1525;
    return sub_8003CEE0(0x7F780000, object + 72, velocity, velocity[2]);
}

uint32 sub_80025400(uint32 x, uint32 z);
uint32 sub_80020890(uint32 object, uint32 ticks);

uint32 sub_8003CD0C(uint32 object, uint32 mode)
{
    uint32 x, y, z, velocity, height, remaining;
    FUNCTION_MARKER(0x8003CD0C, "SLUS_005.10");
    if (mode == 1)
    {
        w_u8(object + 4, 3);
        w_u32(object, 128);
        return 0;
    }
    if (mode != 0)
        return 0;
    x = r_u32(object + 36);
    velocity = r_u32(object + 136);
    w_u32(object + 36, x + velocity);
    y = r_u32(object + 40);
    velocity = r_u32(object + 140);
    z = r_u32(object + 44);
    w_u32(object + 40, y + velocity);
    velocity = r_u32(object + 144);
    w_u32(object + 44, z + velocity);
    x = r_u32(object + 36);
    velocity = r_u32(object + 140);
    z = r_u32(object + 44);
    w_u32(object + 140, velocity + 90);
    height = sub_80025400(x, z);
    y = r_u32(object + 40);
    if ((sint32)height >= (sint32)y)
        return 0;
    velocity = r_u32(object + 140);
    remaining = r_u8(object + 135);
    w_u32(object + 40, height);
    velocity = 0 - velocity;
    velocity = (sint32)velocity / 2;
    remaining = (remaining - 1) & 0xFF;
    w_u8(object + 135, remaining);
    w_u32(object + 140, velocity);
    if (remaining == 0)
    {
        (void)sub_80020890(object, 600);
        w_u32(object + 100, 0x8003C61C);
        x = r_u32(object + 36);
        y = r_u32(object + 40);
        z = r_u32(object + 44);
        w_u32(object + 72, x);
        w_u32(object + 76, y);
        w_u32(object + 80, z);
    }
    return 0;
}

uint32 sub_80031300(uint32 owner, uint32 weapon, uint32 kind, uint32 bytes, uint32 effect);
uint32 sub_8003FD24(uint32 position, uint32 kind);
uint32 sub_800202F4(uint32 object);
uint32 sub_800447E8(uint32 voice, uint32 table, uint32 sample, uint32 position);
uint32 v8_native_17594(uint32 object, const sint32 *impulse, uint32 point);

uint32 sub_80031DFC(uint32 weapon, uint32 owner, sint16 kind)
{
    uint32 projectile, effect, flags, words[4], group, i, velocity, voice, samples;
    uint32 position;
    FUNCTION_MARKER(0x80031DFC, "SLUS_005.10");
    projectile = sub_80031300(owner, weapon, kind, 152, 0);
    position = projectile + 72;
    effect = sub_8003FD24(position, 2);
    flags = r_u32(effect);
    w_u32(effect, flags & ~16);
    for (group = 0; group < 2; ++group)
    {
        for (i = 0; i < 4; ++i)
            words[i] = r_u32(projectile + 16 + group * 16 + i * 4);
        for (i = 0; i < 4; ++i)
            w_u32(effect + 16 + group * 16 + i * 4, words[i]);
    }
    w_u32(projectile, 0x800084);
    flags = r_u16(owner + 284);
    w_u16(projectile + 12, flags != 0 ? 160 : 80);
    w_u32(projectile + 100, 0x80031BBC);
    (void)sub_800202F4(projectile);
    velocity = r_u32(owner + 128);
    velocity = (sint32)velocity / 128;
    velocity += r_s16(projectile + 20) * 4;
    w_u32(projectile + 136, velocity);
    velocity = r_u32(owner + 132);
    velocity = (sint32)velocity / 128;
    velocity += r_s16(projectile + 26) * 4;
    w_u32(projectile + 140, velocity);
    velocity = r_u32(owner + 136);
    velocity = (sint32)velocity / 128;
    velocity += r_s16(projectile + 32) * 4;
    w_u32(projectile + 144, velocity);
    w_u16(projectile + 148, 240);
    voice = sub_8004410C();
    samples = r_u32(0x800658FC);
    (void)sub_800447E8(voice, samples, 47, position);
    (void)v8_native_17594(owner, (const sint32 *)psx_addr(0x8006576C, 12), weapon + 72);
    return projectile;
}
