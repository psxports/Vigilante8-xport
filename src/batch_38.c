#include "batch.h"

static uint32 create_dialog_font(uint32 module)
{
    uint32 asset = r_u32(module + 0x13388);
    uint32 offset = r_u32(asset + 12);
    return sub_80019034(asset + offset, 1);
}

static sint32 dialog_width_quotient(sint32 width, sint32 count)
{
    if (count == 0) return width < 0 ? 1 : -1;
    return width / count;
}

uint32 sub_80101E10(uint32 module, uint32 text, uint32 font, uint32 x, uint32 y, uint32 flags, uint32 incoming_s4, uint32 incoming_s7)
{
    uint32 count = incoming_s4;
    uint32 labels = incoming_s7;
    uint32 selector = flags & 7;
    uint32 provided_font = font;
    uint32 selected;
    uint32 saved;
    uint32 descriptor;
    uint32 font_height;
    uint32 expanded_height;
    uint32 input;
    sint32 width;
    PSX_RECT rectangle;
    FUNCTION_MARKER(0x00001E10, "SHELL.DLL");
    if (selector == 0) {
        labels = module + 0x3FC;
        count = 1;
    } else if (selector == 1) {
        labels = module + 0x400;
        count = 2;
    } else if (selector == 2) {
        labels = module + 0x40C;
        count = 2;
    }
    selected = count - 1;
    if (font == 0) font = create_dialog_font(module);
    v8_native_shell_1B54(&rectangle, text, font);
    descriptor = r_u32(font);
    font_height = r_u8(descriptor + 6);
    x -= rectangle.w / 2;
    rectangle.x = x;
    expanded_height = (uint16)rectangle.h + font_height + 4;
    y -= (sint16)expanded_height / 2;
    rectangle.h = expanded_height;
    rectangle.y = y;
    if (provided_font == 0) sub_800190A8(font);
    if ((flags & 8) == 0) saved = v8_native_1A24C(&rectangle);
    if (provided_font == 0) font = create_dialog_font(module);
    v8_native_shell_1C4C(&rectangle, text, font);
    width = dialog_width_quotient(rectangle.w, (sint32)count);
    descriptor = r_u32(font);
    {
        uint32 previous_y = (uint16)rectangle.y;
        uint32 previous_height;
        font_height = r_u8(descriptor + 6);
        previous_height = (uint16)rectangle.h;
        rectangle.h = 0;
        rectangle.y = previous_y - 8 + previous_height - font_height;
        rectangle.w = width;
    }
    for (;;) {
        uint32 label = labels;
        uint32 index;
        for (index = 0; (sint32)index < (sint32)count; ++index) {
            uint32 color;
            uint32 length;
            rectangle.x = x + (uint32)(sint32)rectangle.w * index;
            color = r_u32(font + 4) & 0xFF000000;
            color |= index == selected ? 0x808080 : 0x404040;
            w_u32(font + 4, color);
            v8_native_19A58(font, label, &rectangle, 2, font, selected);
            length = sub_80052544(label);
            label += length + 1;
        }
        do {
            uint32 first;
            uint32 second;
            sub_800126F0();
            first = r_u32(0x80065930);
            second = r_u32(0x80065934);
            input = first | second;
        } while ((input & 0xA8500000) == 0);
        sub_8004445C(1, r_u32(module + 0x1338C), 0);
        if (selected != 0 && (sint32)input < 0) --selected;
        if ((sint32)selected < (sint32)(count - 1) && (input & 0x20000000) != 0)
            ++selected;
        if ((input & 0x08500000) != 0) break;
    }
    w_u32(0x80065934, 0);
    w_u32(0x80065930, 0);
    if (provided_font == 0) sub_800190A8(font);
    if ((flags & 8) == 0) {
        uint32 result = sub_8001A2AC(saved, x, y);
        sub_800183EC(saved, result);
    }
    return selected;
}
