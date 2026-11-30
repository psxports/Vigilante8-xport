#include "batch.h"

uint32 sub_8010EDB0(uint32 text, sint8 character)
{
    FUNCTION_MARKER(0x0000EDB0, "SHELL.DLL");
    if (text == 0) return 0;
    for (;;) {
        sint32 current = r_s8(text);
        if (current == character) return text;
        ++text;
        if (current == 0) return 0;
    }
}

static void measure_shell_text(uint32 rectangle, PSX_RECT *host_rectangle, uint32 text, uint32 font)
{
    sint32 maximum = 0;
    uint32 lines = 1;
    uint32 newline;
    sint32 width;
    uint32 descriptor;
    uint32 height;
    for (;;) {
        newline = sub_8010EDB0(text, 10);
        if (newline == 0) break;
        w_u8(newline, 0);
        width = sub_80019138(font, text);
        if (width < maximum) width = maximum;
        maximum = width;
        w_u8(newline, 10);
        ++lines;
        text = newline + 1;
    }
    width = sub_80019138(font, text);
    if (width < maximum) width = maximum;
    if (host_rectangle != NULL)
        host_rectangle->w = (uint32)width + 16;
    else
        w_u16(rectangle + 4, (uint32)width + 16);
    descriptor = r_u32(font);
    height = r_u8(descriptor + 6);
    if (host_rectangle != NULL)
        host_rectangle->h = lines * height + 16;
    else
        w_u16(rectangle + 6, lines * height + 16);
}

uint32 sub_80101B54(uint32 rectangle, uint32 text, uint32 font)
{
    FUNCTION_MARKER(0x00001B54, "SHELL.DLL");
    measure_shell_text(rectangle, NULL, text, font);
    return rectangle;
}

void v8_native_shell_1B54(PSX_RECT *rectangle, uint32 text, uint32 font)
{
    measure_shell_text(0, rectangle, text, font);
}
