#include "batch.h"

uint32 sub_8001276C(uint32 display, uint32 draw, uint32 ordering)
{
    uint32 packet, previous, tag;

    FUNCTION_MARKER(0x8001276C, "SLUS_005.10");
    packet = draw + 28;
    SetDrawEnv((DR_ENV *)psx_addr(packet, sizeof(DR_ENV)),
        (DRAWENV *)psx_addr(draw, sizeof(DRAWENV)));
    previous = r_u32(ordering);
    w_u32(ordering, packet & 0xFFFFFF);
    tag = r_u8(draw + 31);
    w_u32(packet, (tag << 24) | previous);
    w_u32(0x800658DC, display);
    w_u32(0x800658E0, ordering);
    w_u32(0x8006546C, 0);
    previous = VSyncCallbackPSX(0x80012710);
    w_u32(0x800658E4, previous);
    return previous;
}

uint32 sub_800127F4(void)
{
    uint32 previous;

    FUNCTION_MARKER(0x800127F4, "SLUS_005.10");
    w_u32(0x80065470, 1);
    (void)DrawSyncCallback(NULL);
    previous = VSyncCallbackPSX(0x80012710);
    w_u32(0x800658E4, previous);
    return previous;
}

uint32 sub_800129AC(const char *text, uint32 player, uint32 x, uint32 y)
{
    FUNCTION_MARKER(0x800129AC, "SLUS_005.10");
    return sub_80019CBC(0x8006EEF0 + player * 264, text, x, y);
}

uint32 sub_80015164(uint32 high_resolution)
{
    PSX_RECT rectangle = {0, 0, 320, 240};
    DISPENV display;
    DRAWENV draw;
    uint32 font;

    FUNCTION_MARKER(0x80015164, "SLUS_005.10");
    sub_80017FD4(0);
    if (high_resolution != 0) {
        rectangle.w = 640;
        rectangle.h = 480;
    }
    font = sub_80015948(0x80065624);
    font = sub_80019034(font, 0);
    w_u32(0x80065988, font);
    (void)SetDefDispEnv(&display, 0, 0, rectangle.w, rectangle.h);
    (void)SetDefDrawEnv(&draw, 0, 0, rectangle.w, rectangle.h);
    draw.dfe = 1;
    draw.tpage = 32;
    (void)PutDrawEnv(&draw);
    (void)PutDispEnv(&display);
    v8_native_1A0AC(&rectangle, 0);
    w_u32(0x80065998, rectangle.h - 32);
    (void)SetDispMask(1);
    w_u32(0x80065990, 32);
    w_u32(0x8006598C, 32);
    w_u32(0x80065994, 0);
    return 32;
}

uint32 sub_80015288(uint32 text)
{
    uint32 font, x, y, maximum, width, descriptor, next_descriptor;
    uint32 height, next_height, next_y, limit;

    FUNCTION_MARKER(0x80015288, "SLUS_005.10");
    font = r_u32(0x80065988);
    x = r_u32(0x8006598C);
    y = r_u32(0x80065990);
    sub_80019960(font, text, x, y);
    font = r_u32(0x80065988);
    maximum = r_u32(0x80065994);
    width = sub_80019138(font, text);
    if ((sint32)width < (sint32)maximum)
        width = maximum;
    font = r_u32(0x80065988);
    y = r_u32(0x80065990);
    descriptor = r_u32(font);
    w_u32(0x80065994, width);
    height = r_u8(descriptor + 6);
    next_descriptor = r_u32(font);
    y += height;
    w_u32(0x80065990, y);
    next_height = r_u8(next_descriptor + 6);
    limit = r_u32(0x80065998);
    next_y = y + next_height;
    if ((sint32)limit < (sint32)next_y) {
        x = r_u32(0x8006598C);
        w_u32(0x80065990, 32);
        w_u32(0x80065994, 0);
        x += 8 + width;
        w_u32(0x8006598C, x);
        return x;
    }
    return 0;
}

uint32 sub_80015368(uint32 text)
{
    FUNCTION_MARKER(0x80015368, "SLUS_005.10");
    (void)sub_80015164(0);
    (void)sub_80015288(text);
    for (;;) {
    }
}
