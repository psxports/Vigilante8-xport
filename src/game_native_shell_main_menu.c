#include <string.h>
#include "game_diagnostics.h"
#include "psx.h"
#include "batch.h"
#include "xport_trace.h"
#include <stdio.h>
#include <stdlib.h>

void sub_800165CC(uint32);
uint32 sub_80011834(void);
void sub_80019E7C(uint32);
uint32 sub_8001D3D8(void);
uint32 sub_8001D370(void);
uint32 sub_8001A1E8(uint32, uint32, uint32, uint32);
uint32 sub_8001A2AC(uint32, uint32, uint32);
uint32 sub_80043CE0(uint32);
uint32 sub_80019034(uint32, uint32);
uint32 sub_800190A8(uint32);
uint32 sub_8001AC44(uint32, uint32, uint32, uint32);
uint32 sub_80044EFC(uint32, uint32, uint32);
uint32 sub_8001D708(uint32);
uint32 sub_8001DC1C(uint32);
void sub_80019E20(void);
void sub_8001A0AC(uint32, uint32);
uint32 sub_80011A10(void);
void v8_native_1A4F8(uint32, uint32);
uint32 render_object(uint32);
uint32 sub_8001A584(uint32);
uint32 sub_80017160(void);
uint32 sub_800126F0(void);
uint32 sub_8001A4AC(uint32, uint32);
uint32 sub_8004445C(uint32, uint32, uint32);
uint32 sub_8001AF48(uint32, uint32);
uint32 sub_8001A994(uint32);
uint32 sub_800183EC(uint32, uint32);
uint32 v8_native_1D9C0(const MATRIX *, uint32);
uint32 v8_native_1A24C(const PSX_RECT *);
uint32 v8_native_1A2CC(const PSX_RECT *, uint32, uint32, uint32);
void v8_native_19A58(uint32, uint32, const PSX_RECT *, uint32, uint32, uint32);
void v8_native_shell_bitmap_draw(uint32, uint32, uint32, uint32, uint32);

/* The original light setter performs ordered halfword loads and stores */
void v8_native_set_light(uint32 light, uint32 vector, const uint16 *host_vector, uint32 color)
{
    uint32 destination = 0x8006F720u + light * 6u;
    uint32 index, value;
    for (index = 0; index < 3; ++index)
    {
        value = host_vector != NULL ? host_vector[index] : r_u16(vector + index * 2);
        w_u16(destination + index * 2, value);
    }
    destination = 0x8006F760u + light * 2u;
    w_u16(destination, (color & 255u) << 4u);
    w_u16(destination + 6u, (color >> 4u) & 0xFF0u);
    w_u16(destination + 12u, (color >> 12u) & 0xFF0u);
}

void sub_8001D404(uint32 light, uint32 vector, uint32 color)
{
    FUNCTION_MARKER(0x8001D404u, "SLUS_005.10");
    v8_native_set_light(light, vector, NULL, color);
}

uint32 sub_80101A30(uint32 base, uint32 count, uint32 text)
{
    FUNCTION_MARKER(0x00001A30, "SHELL.DLL");
    uint32 resources, font, index = 0, odd = 1, length, divisor, x;
    PSX_RECT rectangle;
    resources = r_u32(base + 0x13388);
    font = sub_80019034(resources + r_u32(resources + 8), 1);
    sub_8001A0AC(base + 0x3EC, 0x00326478);
    sub_8001A0AC(base + 0x3F4, 0);
    w_u8(font + 4, 64);
    w_u8(font + 5, 64);
    w_u8(font + 6, 64);
    divisor = count << 1;
    while ((sint32)index < (sint32)count)
    {
        x = (uint32)(608 / (sint32)divisor) * odd;
        ++index;
        rectangle.w = 0;
        rectangle.h = 0;
        odd += 2;
        rectangle.y = 442;
        rectangle.x = (sint16)x;
        v8_native_19A58(font, text, &rectangle, 10, index, divisor);
        length = sub_80052544(text);
        text += length + 1;
    }
    return sub_800190A8(font);
}

uint32 sub_8010266C_SHELL(uint32 base)
{
    uint32 native_word_1;
    uint32 native_word_2;
    uint32 native_word_3;
    uint32 native_word_4;
    uint32 native_word_5;
    uint32 native_word_6;
    uint32 native_word_7;
    uint32 native_word_8;
    uint32 native_word_9;
    uint32 native_word_10;
    uint32 native_word_11;

    uint32 resources, header, center, line0, line1, font, object, last = 0xFFFFFFFF;
    uint32 current = 0, minimum = 0, maximum = 2, index, sprite, input, target, result;
    uint32 a, b, c, first_input, second_input;
    sint32 network_mode;
    MATRIX matrix;
    PSX_RECT rectangle = {90, 296, 320, 124}, cursor = {26, 0, 64, 64};
    FUNCTION_MARKER(0x0000266C, "SHELL.DLL");
    resources = r_u32(base + 0x13388);
    header = resources + r_u32(resources + 8);
    center = 442 - (r_u8(header + 6) >> 1);
    sub_800165CC(0);
    (void)sub_80011834();
    SetDispMask(0);
    (void)sub_80019E7C(0);
    /* Preserve the grouped source loads of the original matrix copy */
    a = r_u32(0x800568B4);
    b = r_u32(0x800568B8);
    c = r_u32(0x800568BC);
    (native_word_1 = (uint32)(a), (void)memcpy((uint8 *)&matrix, &native_word_1, sizeof(native_word_1)));
    (native_word_2 = (uint32)(b), (void)memcpy((uint8 *)&matrix + 4, &native_word_2, sizeof(native_word_2)));
    (native_word_3 = (uint32)(c), (void)memcpy((uint8 *)&matrix + 8, &native_word_3, sizeof(native_word_3)));
    a = r_u32(0x800568C0);
    b = r_u32(0x800568C4);
    c = r_u32(0x800568C8);
    (native_word_4 = (uint32)(a), (void)memcpy((uint8 *)&matrix + 12, &native_word_4, sizeof(native_word_4)));
    (native_word_5 = (uint32)(b), (void)memcpy((uint8 *)&matrix + 16, &native_word_5, sizeof(native_word_5)));
    (native_word_6 = (uint32)(c), (void)memcpy((uint8 *)&matrix + 20, &native_word_6, sizeof(native_word_6)));
    a = r_u32(0x800568CC);
    b = r_u32(0x800568D0);
    (native_word_7 = (uint32)(a), (void)memcpy((uint8 *)&matrix + 24, &native_word_7, sizeof(native_word_7)));
    (native_word_8 = (uint32)(b), (void)memcpy((uint8 *)&matrix + 28, &native_word_8, sizeof(native_word_8)));
    a = r_u32(base + 0x618);
    b = r_u32(base + 0x61C);
    c = r_u32(base + 0x620);
    (native_word_9 = (uint32)(a), (void)memcpy((uint8 *)&matrix + 20, &native_word_9, sizeof(native_word_9)));
    (native_word_10 = (uint32)(b), (void)memcpy((uint8 *)&matrix + 24, &native_word_10, sizeof(native_word_10)));
    (native_word_11 = (uint32)(c), (void)memcpy((uint8 *)&matrix + 28, &native_word_11, sizeof(native_word_11)));
    (void)sub_8001D3D8();
    sub_8001D404(1, base + 0x628, 0xFFFFFF);
    (void)v8_native_1D9C0(&matrix, 512);
    (void)sub_8001D370();
    resources = r_u32(base + 0x13388);
    v8_native_shell_bitmap_draw(base, resources + r_u32(resources + 16), base + 0x108C, base + 0x108C, 0);
    resources = r_u32(base + 0x13388);
    header = resources + r_u32(resources + 8);
    line0 = sub_8001A1E8(0, center, 640, r_u8(header + 6));
    line1 = v8_native_1A24C(&rectangle);
    /* the shell session starts this track once before its menu loop */
    /* (void)sub_80043CE0(0); */
    resources = r_u32(base + 0x13388);
    font = sub_80019034(resources + r_u32(resources + 4), 1);
    object = sub_8001AC44(r_u32(base + 0x13390), 0, 128, 0);
    (void)sub_80044EFC(object + 72, 0, 12);
    (void)sub_8001D708(object);
    (void)sub_8001DC1C(object);
    for (;;)
    {
        sub_80019E20();
        (void)VSync(0);
        if (last != minimum)
        {
            (void)sub_8001A2AC(line0, 0, center);
            last = minimum;
            if (minimum != 0)
                sub_80101A30(base, r_s8(0x80065319) < 0 ? 3 : 4, base + 0x630);
            else
                sub_80101A30(base, r_s8(0x80065319) < 0 ? 2 : 3, base + 0x650);
            (void)sub_8001A2AC(line1, 90, 296);
        }
        rectangle.y = 296;
        rectangle.h = r_u8(r_u32(font) + 7) + 2;
        for (index = minimum; (sint32)index <= (sint32)maximum; ++index)
        {
            if (index == current)
            {
                w_u8(font + 4, 128);
                w_u8(font + 5, 128);
                w_u8(font + 6, 128);
            }
            else
            {
                w_u8(font + 4, 124);
                w_u8(font + 5, 96);
                w_u8(font + 6, 0);
            }
            v8_native_19A58(font, r_u32(base + 0x11DA0 + index * 4), &rectangle, 0x4440, current, minimum);
            rectangle.y += rectangle.h;
        }
        SetDispMask(1);
        cursor.y = 280 + (r_u8(r_u32(font) + 7) + 2) * (current - minimum);
        sprite = v8_native_1A2CC(&cursor, 32, 32, 0xFFFFFFFF);
        for (;;)
        {
            (void)sub_80011A10();
            w_u16(object + 66, r_u16(object + 66) + 64);
            (void)sub_8001D708(object);
            v8_native_1A4F8(sprite, 0);
            (void)render_object(object);
            DrawOTag((uint32 *)psx_addr(r_u32(0x80065910) + 0x3FFC, 4));
            (void)VSync(0);
            (void)DrawSync(0);
            (void)sub_8001A584(sprite);
            (void)sub_80017160();
            sub_800126F0();
            first_input = r_u32(0x80065930);
            second_input = r_u32(0x80065934);
            input = first_input | second_input;
            if ((input & 0x00200000) != 0)
            {
                network_mode = r_s8(0x80065319);
                if (network_mode >= 0)
                {
                    (void)sub_8001A4AC(sprite, network_mode);
                    current = 0xFFFFFFFF;
                    result = sub_8004445C(1, r_u32(base + 0x1338C), 8);
                    goto cleanup;
                }
            }
            if ((input & 0x58500000) != 0)
                break;
        }
        v8_native_1A4F8(sprite, 0);
        result = sub_8001A584(sprite);
        result = (uint32)DrawSync(0);
        (void)sub_8001A4AC(sprite, result);
        (void)sub_8004445C(1, r_u32(base + 0x1338C), (input & 0x08400000) != 0 ? 8 : 0);
        if ((input & 0x10000000) != 0 && (sint32)minimum < (sint32)current)
            --current;
        if ((input & 0x40000000) != 0 && (sint32)current < (sint32)maximum)
            ++current;
        if (minimum != 0 && (input & 0x00100000) != 0)
        {
            current = 0;
            minimum = 0;
            maximum = 2;
        }
        if ((input & 0x08400000) == 0 || current >= 7)
            continue;
        target = r_u32(base + 0x668 + current * 4);
        result = target;
        if (target == base + 0x2B38)
        {
            minimum = 3;
            current = 3;
            maximum = 4;
            continue;
        }
        if (target == base + 0x2B48)
        {
            minimum = 5;
            current = 5;
            maximum = 6;
            continue;
        }
        if (target == base + 0x2B58)
            current = 4;
        else if (target == base + 0x2B60)
            current = 0;
        else if (target == base + 0x2B68)
            current = 1;
        else if (target == base + 0x2B70)
            current = 2;
        else if (target == base + 0x2B78)
            current = 3;
        else
        {
            V8_DEBUG_FPRINTF(stderr, "Unsupported Shell266C dispatch target %08X\n", target);
            abort();
        }
        break;
    }
cleanup:
    (void)sub_8001AF48(object, result);
    (void)sub_8001A994(r_u32(base + 0x13390));
    result = sub_800190A8(font);
    (void)sub_800183EC(line1, result);
    return current;
}
