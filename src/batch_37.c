#include "batch.h"

void sub_80019F44(uint32 x0, uint32 y0, uint32 x1, uint32 y1, uint32 color)
{
    FUNCTION_MARKER(0x80019F44, "SLUS_005.10");
    v8_native_19F44(x0, y0, x1, y1, color);
}

static void draw_rectangle_border(uint32 rectangle, const PSX_RECT *host_rectangle, uint32 color)
{
    LINE_F4 packet;
    uint32 a;
    uint32 b;
    uint32 x;
    uint32 y;
    uint32 height;
    packet.tag = 0x06000000;
    packet.rgbc.code = 0x4C;
    packet.pad = 0x55555555;
    packet.rgbc.r = color;
    packet.rgbc.g = color >> 8;
    packet.rgbc.b = color >> 16;
    packet.p[0].x = host_rectangle != NULL ? (uint16)host_rectangle->x : r_u16(rectangle);
    packet.p[0].y = host_rectangle != NULL ? (uint16)host_rectangle->y : r_u16(rectangle + 2);
    a = host_rectangle != NULL ? (uint16)host_rectangle->x : r_u16(rectangle);
    b = host_rectangle != NULL ? (uint16)host_rectangle->w : r_u16(rectangle + 4);
    packet.p[1].x = a + b - 1;
    packet.p[1].y = host_rectangle != NULL ? (uint16)host_rectangle->y : r_u16(rectangle + 2);
    a = host_rectangle != NULL ? (uint16)host_rectangle->x : r_u16(rectangle);
    b = host_rectangle != NULL ? (uint16)host_rectangle->w : r_u16(rectangle + 4);
    packet.p[2].x = a + b - 1;
    a = host_rectangle != NULL ? (uint16)host_rectangle->y : r_u16(rectangle + 2);
    b = host_rectangle != NULL ? (uint16)host_rectangle->h : r_u16(rectangle + 6);
    packet.p[2].y = a + b - 1;
    packet.p[3].x = host_rectangle != NULL ? (uint16)host_rectangle->x : r_u16(rectangle);
    a = host_rectangle != NULL ? (uint16)host_rectangle->y : r_u16(rectangle + 2);
    b = host_rectangle != NULL ? (uint16)host_rectangle->h : r_u16(rectangle + 6);
    packet.p[3].y = a + b - 1;
    DrawPrim(&packet);
    x = host_rectangle != NULL ? host_rectangle->x : r_s16(rectangle);
    y = host_rectangle != NULL ? host_rectangle->y : r_s16(rectangle + 2);
    height = host_rectangle != NULL ? host_rectangle->h : r_s16(rectangle + 6);
    sub_80019F44(x, y, x, y + height - 1, color);
}

void sub_80019F9C(uint32 rectangle, uint32 color)
{
    FUNCTION_MARKER(0x80019F9C, "SLUS_005.10");
    draw_rectangle_border(rectangle, NULL, color);
}

void v8_native_19F9C(const PSX_RECT *rectangle, uint32 color)
{
    draw_rectangle_border(0, rectangle, color);
}

static void draw_shell_text_box(uint32 guest_rectangle, const PSX_RECT *host_rectangle, uint32 text, uint32 font)
{
    PSX_RECT rectangle;
    uint32 newline;
    if (host_rectangle != NULL) {
        rectangle = *host_rectangle;
    } else {
        uint32 first = r_u32(guest_rectangle);
        uint32 second = r_u32(guest_rectangle + 4);
        rectangle.x = first;
        rectangle.y = first >> 16;
        rectangle.w = second;
        rectangle.h = second >> 16;
    }
    sub_80019E20();
    v8_native_1A0AC(&rectangle, 0);
    v8_native_19F9C(&rectangle, 0xFFFFFF);
    rectangle.x = (uint16)rectangle.x + 1;
    rectangle.y = (uint16)rectangle.y + 1;
    rectangle.w = (uint16)rectangle.w - 2;
    rectangle.h = (uint16)rectangle.h - 2;
    v8_native_19F9C(&rectangle, 0xFFFFFF);
    rectangle.y = (uint16)rectangle.y + 7;
    for (;;) {
        newline = sub_8010EDB0(text, 10);
        if (newline == 0) break;
        w_u8(newline, 0);
        v8_native_19A58(font, text, &rectangle, 2, font, 10);
        {
            uint32 descriptor = r_u32(font);
            uint32 advance = r_u8(descriptor + 6);
            text = newline + 1;
            rectangle.y = (uint16)rectangle.y + advance;
        }
        w_u8(newline, 10);
    }
    v8_native_19A58(font, text, &rectangle, 2, font, 10);
}

void sub_80101C4C(uint32 rectangle, uint32 text, uint32 font)
{
    FUNCTION_MARKER(0x00001C4C, "SHELL.DLL");
    draw_shell_text_box(rectangle, NULL, text, font);
}

void v8_native_shell_1C4C(const PSX_RECT *rectangle, uint32 text, uint32 font)
{
    draw_shell_text_box(0, rectangle, text, font);
}

void sub_80101D6C(uint32 text, uint32 font, uint32 x, uint32 y)
{
    PSX_RECT rectangle;
    FUNCTION_MARKER(0x00001D6C, "SHELL.DLL");
    v8_native_shell_1B54(&rectangle, text, font);
    rectangle.x = x - rectangle.w / 2;
    rectangle.y = y - rectangle.h / 2;
    v8_native_shell_1C4C(&rectangle, text, font);
}
