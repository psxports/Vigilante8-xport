#include <string.h>
#include "psx.h"
#include "batch.h"
#include "xport_trace.h"
#include <stdio.h>
#include <stdlib.h>

uint32 sub_80011834(void);
uint32 sub_80015F80(uint32);
void sub_800165CC(uint32);
void sub_80019E7C(uint32);
void sub_80019E20(void);
uint32 sub_80019034(uint32, uint32);
uint32 sub_800190A8(uint32);
void sub_8001A0AC(uint32, uint32);
void v8_native_19A58(uint32, uint32, const PSX_RECT *, uint32, uint32, uint32);
uint32 sub_8001D3D8(void);
uint32 sub_8001D370(void);
uint32 sub_8001A994(uint32);
uint32 v8_native_1A2CC(const PSX_RECT *, uint32, uint32, uint32);
void v8_native_1A4F8(uint32, uint32);
uint32 sub_8001A584(uint32);
uint32 sub_8001A4AC(uint32, uint32);
uint32 sub_80021C20(uint32);
uint32 sub_8001BDA0(uint32, uint32, uint32);
void sub_8003E598(uint32, uint32);
uint32 sub_8001D708(uint32);
uint32 sub_8001DC1C(uint32);
uint32 sub_8001AC44(uint32, uint32, uint32, uint32);
uint32 sub_8004445C(uint32, uint32, uint32);
uint32 sub_80011A10(void);
uint32 render_object(uint32);
uint32 sub_800120D4(void);
uint32 sub_8001AF48(uint32, uint32);
uint32 sub_8001D490(uint32);
void sub_80045088(uint32);
uint32 sub_800119C0(uint32);
uint32 v8_native_1D9C0(const MATRIX *, uint32);
MATRIX *v8_native_16DA8(MATRIX *);
uint32 v8_native_1884C(uint8 *descriptor);
uint32 sub_80101A30(uint32 base, uint32 count, uint32 text);
void v8_native_shell_bitmap_draw(uint32 base, uint32 asset, uint32 source_rect, uint32 destination_rect, uint32 flags);
uint32 sub_8010DC18(uint32 base, uint32 asset, uint32 x, uint32 y, uint32 flags);

void sub_8004454C(uint32 voice, uint32 table, uint32 index);
uint32 sub_8002E2BC(uint32 object, uint32 reason, uint32 update);
uint32 v8_native_terrain_call3(uint32 callback, uint32 object, uint32 reason, uint32 value);

void sub_80104C88(uint32 x, uint32 y, uint32 width, uint32 filled, uint32 *background, uint32 *foreground)
{
    uint16 native_word_1;
    uint16 native_word_2;
    uint16 native_word_3;
    uint16 native_word_4;
    uint16 native_word_5;
    uint16 native_word_6;

    int split = (sint32)filled < (sint32)width;
    FUNCTION_MARKER(0x00004C88u, "SHELL.DLL");
    (native_word_1 = (uint16)x, (void)memcpy((uint8 *)foreground + 16u, &native_word_1, sizeof(native_word_1)));
    (native_word_2 = (uint16)y, (void)memcpy((uint8 *)foreground + 18u, &native_word_2, sizeof(native_word_2)));
    (native_word_3 = (uint16)(split ? filled : width), (void)memcpy((uint8 *)foreground + 24u, &native_word_3, sizeof(native_word_3)));
    DrawPrim(foreground);
    if (split)
    {
        (native_word_4 = (uint16)(x + filled), (void)memcpy((uint8 *)background + 16u, &native_word_4, sizeof(native_word_4)));
        (native_word_5 = (uint16)y, (void)memcpy((uint8 *)background + 18u, &native_word_5, sizeof(native_word_5)));
        (native_word_6 = (uint16)(width - filled), (void)memcpy((uint8 *)background + 24u, &native_word_6, sizeof(native_word_6)));
        DrawPrim(background);
    }
}

static void shell4_packet(uint32 base, uint32 *packet, uint32 image, uint32 *texture, uint32 x, uint32 y)
{
    (void)build_textured_sprite((uint8 *)packet, image, (uint8 *)texture, x, y);
}

static void shell4_copy3(uint32 destination, uint32 source)
{
    uint32 a = r_u32(source), b = r_u32(source + 4u), c = r_u32(source + 8u);
    w_u32(destination, a);
    w_u32(destination + 4u, b);
    w_u32(destination + 8u, c);
}

uint32 sub_800159B4(uint32 path);
uint32 sub_80015A00(void);
uint32 sub_800225D4(uint32 *header, uint32 *remaining);
uint32 sub_8002263C(uint32 bytes, uint32 prepare);
void sub_80045088(uint32 address);
uint32 sub_8001AA38(uint32 object);
void sub_8001A0AC(uint32 rectangle, uint32 color);

uint32 sub_8010223C(uint32 base)
{
    FUNCTION_MARKER(0x0000223C, "SHELL.DLL");
    sub_8001A0AC(base + 0x43C, 0);
    return 0;
}

uint32 sub_80102264(uint32 base)
{
    FUNCTION_MARKER(0x00002264, "SHELL.DLL");
    uint32 header[2], remaining = 0, allocation, destination = 0x800737A0, tag;
    (void)sub_800159B4(base + 0x444);
    (void)sub_800225D4(header, &remaining);
    remaining = header[1];
    if (header[1] != 0)
    {
        do
        {
            allocation = sub_800225D4(header, &remaining);
            if (allocation != 0)
                sub_80045088(allocation);
            else
            {
                tag = ((header[0] >> 24) & 255) | ((header[0] >> 8) & 0xFF00) | ((header[0] & 0xFF00) << 8) | (header[0] << 24);
                if (tag == 0x584F4246)
                {
                    allocation = sub_8002263C(header[1], 0);
                    w_u32(destination, allocation);
                    destination += 4;
                }
            }
        } while (remaining != 0);
    }
    return sub_80015A00();
}

uint32 sub_80102334(uint32 base)
{
    FUNCTION_MARKER(0x00002334u, "SHELL.DLL");
    uint32 index, object;
    for (index = 0u; index < 14u; ++index)
    {
        object = r_u32(0x800737A0u + index * 4u);
        if (object != 0u)
            sub_8001AA38(object);
    }
    return 0u;
}

uint32 sub_80104D24(uint32 base, uint32 excluded, uint32 confirm)
{
    uint32 native_word_1;
    uint32 native_word_2;
    uint32 native_word_3;

    uint32 resource, entry = 0u, font, heading, vehicle, model, overlay, row, input, index, value, result, lookup_s1;
    uint32 packet_a[8], packet_b[8], texture_a[4], texture_b[4];
    sint32 bars[3] = {0, 0, 0};
    MATRIX matrix;
    FUNCTION_MARKER(0x00004D24u, "SHELL.DLL");
    (void)sub_80011834();
    resource = sub_80015F80(base + 0x7B0u);
    (void)sub_80102264(base);
    sub_800165CC(0u);
    SetDispMask(0);
    sub_80019E7C(0u);
    sub_8001A0AC(base + 0x43Cu, 0u);
    shell4_packet(base, packet_a, resource + r_u32(resource + 0x38u), texture_a, 374u, 100u);
    DrawPrim(packet_a);
    (void)v8_native_1884C((uint8 *)texture_a);
    shell4_packet(base, packet_a, resource + r_u32(resource + 0x3Cu), texture_a, 0u, 0u);
    shell4_packet(base, packet_b, resource + r_u32(resource + 0x40u), texture_b, entry, 0u);
    w_u16(0x80065A30u, 256u);
    w_u8(0x800659D2u, 128u);
restart:
    sub_80019E20();
    value = r_u32(base + 0x13388u);
    font = sub_80019034(value + r_u32(value + 4u), 1u);
    lookup_s1 = font;
    w_u8(font + 4u, 124u);
    w_u8(font + 5u, 96u);
    w_u8(font + 6u, 0u);
    sub_8001A0AC(base + 0x11E2Cu, 0u);
    v8_native_19A58(font, base + 0x7C4u, (const PSX_RECT *)psx_addr(base + 0x11E2Cu, 8u), 10u, font, 0u);
    (void)sub_800190A8(font);
    sub_80101A30(base, 4u, base + 0x7D4u);
    (void)sub_8001D3D8();
    sub_8001D404(0u, base + 0x628u, 0xFFFFFFu);
    (void)v8_native_16DA8(&matrix);
    {
        uint32 tx = r_u32(base + 0x798u), ty = r_u32(base + 0x79Cu), tz = r_u32(base + 0x7A0u);
        (native_word_1 = (uint32)(tx), (void)memcpy((uint8 *)&matrix + 20u, &native_word_1, sizeof(native_word_1)));
        (native_word_2 = (uint32)(ty), (void)memcpy((uint8 *)&matrix + 24u, &native_word_2, sizeof(native_word_2)));
        (native_word_3 = (uint32)(tz), (void)memcpy((uint8 *)&matrix + 28u, &native_word_3, sizeof(native_word_3)));
    }
    (void)v8_native_1D9C0(&matrix, 512u);
    (void)sub_8001D370();
select_entry:
    (void)sub_8001A994(r_u32(0x800737D4u));
    heading = v8_native_1A2CC((const PSX_RECT *)psx_addr(base + 0x7F8u, 8u), 184u, 0xFFFFFFECu, 0u);
    v8_native_1A4F8(heading, 0u);
    index = entry == 12u ? 72u : ((sint32)entry < 6 ? 68u : 64u);
    index = r_u32(resource + index + 4u);
    value = r_u32(heading + 20u);
    v8_native_shell_bitmap_draw(base, resource + index, value, value, 0u);
    sub_80101A30(base, 4u, base + 0x7D4u);
    row = base + 0x11C68u + entry * 20u;
    {
        uint32 item = r_u8(row + 13u);
        if (item != 255u)
        {
            uint32 destination = r_u32(heading + 20u);
            uint32 dx = r_u8(row + 14u), dy = r_u8(row + 15u);
            uint32 asset_offset = r_u32(resource + item * 4u + 4u);
            uint32 rect_x = (uint32)(sint32)(sint16)r_u16(destination);
            uint32 rect_y = (uint32)(sint32)(sint16)r_u16(destination + 2u);
            sub_8010DC18(base, resource + asset_offset, rect_x + dx, rect_y + dy, 0u);
        }
    }
    DrawSync(0);
    VSync(0);
    result = sub_8001A584(heading);
    (void)sub_8001A4AC(heading, result);
    heading = v8_native_1A2CC((const PSX_RECT *)psx_addr(base + 0x800u, 8u), 184u, 0xFFFFFFECu, 0u);
    value = r_u32(base + 0x13388u);
    overlay = sub_80019034(value + r_u32(value + 8u), 1u);
    sub_80019E20();
    sub_8001A0AC(base + 0x11E24u, 0u);
    w_u8(overlay + 4u, 128u);
    w_u8(overlay + 5u, 128u);
    w_u8(overlay + 6u, 128u);
    v8_native_19A58(overlay, r_u32(row + 8u), (const PSX_RECT *)psx_addr(base + 0x11E24u, 8u), 2u, overlay, heading);
    v8_native_19A58(overlay, r_u32(row), (const PSX_RECT *)psx_addr(base + 0x808u, 8u), 2u, overlay, heading);
    w_u8(overlay + 4u, 124u);
    w_u8(overlay + 5u, 99u);
    w_u8(overlay + 6u, 22u);
    v8_native_19A58(overlay, base + 0x7A8u, (const PSX_RECT *)psx_addr(base + 0x11E24u, 8u), 0u, overlay, heading);
    v8_native_19A58(overlay, base + 0x7ACu, (const PSX_RECT *)psx_addr(base + 0x11E24u, 8u), 1u, overlay, heading);
    vehicle = sub_80021C20(entry & 65535u);
    if ((sint32)entry < 12)
    {
        w_u32(vehicle, r_u32(vehicle) | 8u);
        value = sub_8001BDA0(r_u32(0x800737D4u), 11u, lookup_s1);
        sub_8003E598(vehicle, value);
    }
    shell4_copy3(vehicle + 72u, base + 0x810u);
    (void)sub_8001D708(vehicle);
    (void)sub_8001DC1C(vehicle);
    model = sub_8001AC44(r_u32(0x800737D4u), 10u, 128u, 0u);
    w_u16(r_u32(model + 48u) + 40u, 64u);
    w_u16(model + 64u, 0xFC00u);
    shell4_copy3(model + 72u, base + 0x81Cu);
    (void)sub_8001DC1C(model);
    (void)sub_8001D708(model);
    sub_8004454C(1u, r_u32(base + 0x1338Cu), 4u);
frame:
    (void)sub_80011A10();
    (void)RotMatrixY(16, (MATRIX *)psx_addr(vehicle + 16u, sizeof(MATRIX)));
    value = r_u32(vehicle + 100u);
    if (value != 0u)
        (void)v8_native_terrain_call3(value, vehicle, 0u, 0u);
    if ((r_u32(vehicle) & 0x01100000u) == 0x00100000u)
    {
        value = r_u16(vehicle + 162u);
        index = value <= 5120u ? 3u : (value <= 8192u ? 1u : 2u);
        sub_8004454C(1u, r_u32(base + 0x1338Cu), index);
        w_u32(vehicle, r_u32(vehicle) | 0x01000000u);
    }
    w_u32(vehicle + 44u, 0x04000000u);
    w_u32(vehicle + 36u, 0x04000000u);
    sub_80019E20();
    for (index = 0u; index < 3u; ++index)
    {
        sint32 delta = (sint32)((r_u8(0x8005EA60u + entry * 36u + index + 32u) << 1u) - (uint32)bars[index]);
        uint32 next = (uint32)bars[index] + (uint32)(delta < -1 ? -1 : (delta > 1 ? 1 : delta));
        uint32 half = (uint32)((sint32)next / 2);
        bars[index] = (sint32)next;
        sub_80104C88(408u, 106u + 28u * index, 98u, half * 5u, packet_a, packet_b);
    }
    lookup_s1 = 3u;
    v8_native_1A4F8(heading, 0u);
    (void)render_object(vehicle);
    (void)render_object(model);
    DrawOTag((uint32 *)psx_addr(r_u32(0x80065910u) + 0x3FFCu, 4u));
    VSync(0);
    DrawSync(0);
    result = sub_8001A584(heading);
    (void)sub_800120D4();
    SetDispMask(1);
    input = r_u32(0x80065930u);
    if ((input & 0xA8D00000u) == 0u)
        goto frame;
    if (confirm != 0u && (input & 0x08400000u) != 0u)
    {
        value = r_u32(vehicle + 216u);
        w_u32(vehicle + 72u, 0x04000000u);
        w_u32(vehicle + 76u, 0x002FF800u - value);
        w_u32(vehicle + 80u, 0x04000000u);
        w_u16(vehicle + 66u, 1251u);
        (void)sub_8001D708(vehicle);
        (void)sub_80011A10();
        v8_native_1A4F8(heading, 0u);
        (void)render_object(vehicle);
        (void)render_object(model);
        DrawOTag((uint32 *)psx_addr(r_u32(0x80065910u) + 0x3FFCu, 4u));
        DrawSync(0);
        result = sub_8001A584(heading);
    }
    (void)sub_8001AF48(model, result);
    (void)sub_8001A994(r_u32(vehicle + 88u));
    sub_8001D490(vehicle);
    result = sub_800190A8(overlay);
    (void)sub_8001A4AC(heading, result);
    input = r_u32(0x80065930u);
    do
    {
        entry = (entry + ((input >> 29u) & 1u) + ((input & 0x80000000u) != 0u ? 12u : 13u)) % 13u;
    } while ((excluded & (1u << (entry & 31u))) != 0u);
    input = r_u32(0x80065930u);
    if ((input & 0x08D00000u) == 0u)
        goto select_entry;
    index = (input & 0x08400000u) != 0u ? r_u8(base + 0x11C68u + entry * 20u + 12u) : 0u;
    (void)sub_8004445C(2u, r_u32(base + 0x1338Cu), index);
    if (confirm != 0u && (r_u32(0x80065930u) & 0x08400000u) != 0u)
    {
        sub_80019E20();
        value = r_u32(base + 0x13388u);
        font = sub_80019034(value + r_u32(value + 4u), 1u);
        w_u8(font + 4u, 124u);
        w_u8(font + 5u, 96u);
        w_u8(font + 6u, 0u);
        sub_8001A0AC(base + 0x11E2Cu, 0u);
        v8_native_19A58(font, base + 0x828u, (const PSX_RECT *)psx_addr(base + 0x11E2Cu, 8u), 10u, font, 0u);
        (void)sub_800190A8(font);
        value = r_u32(resource + 0x50u);
        sub_801042D4(base, resource + value, 1u << entry, 4u, base + 0x838u);
        if ((r_u32(0x80065930u) & 0x00100000u) != 0u)
            goto restart;
    }
    sub_80045088(resource);
    sub_80102334(base);
    (void)sub_800119C0(r_u32(0x80065308u));
    return entry;
}
