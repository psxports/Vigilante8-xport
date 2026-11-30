#include "batch.h"

static uint32 v8_renderer_handler_add(uint32 left, uint32 right, uint32 instruction)
{
    uint32 result = left + right;
    if ((~(left ^ right) & (left ^ result) & 0x80000000) != 0)
        xport_mips_overflow_exception(instruction);
    return result;
}

static void v8_renderer_handler_vector(uint32 source, uint32 index)
{
    xport_gte_write_data(index * 2, r_u32(source));
    xport_gte_write_data(index * 2 + 1, r_u32(source + 4));
}

uint32 sub_8001CDE0(uint32 handler, uint32 vertex_base, uint32 normal_base,
                    uint32 primitive, uint32 packet, uint32 color, uint32 normal_offset,
                    uint32 ordering_base, uint32 ordering_shift, uint32 *host_ordering)
{
    uint32 kind, lit = 0, bypass = 0, color_add = 0, normal_add = 0;
    uint32 first, second, third, packed, a, b, c, slot, work, limit, required, budget;
    uint32 *native_work, *next, *native_slot;
    uintptr begin, end;
    sint32 winding = 1;
    FUNCTION_MARKER(0x8001CDE0, "SLUS_005.10");
    switch (handler)
    {
    case 0x8001CDE0:
        kind = 0; lit = 1; color_add = 0x8001CDF0; normal_add = 0x8001CDF8;
        break;
    case 0x8001CE10:
        kind = 0;
        break;
    case 0x8001CE24:
        kind = 0; bypass = 1;
        break;
    case 0x8001CF14:
        kind = 2; lit = 1; color_add = 0x8001CF24; normal_add = 0x8001CF30;
        break;
    case 0x8001CF68:
        kind = 2;
        break;
    case 0x8001D080:
        kind = 1; lit = 1; color_add = 0x8001D090; normal_add = 0x8001D098;
        break;
    case 0x8001D0B0:
        kind = 1;
        break;
    case 0x8001D0C4:
        kind = 1; bypass = 1;
        break;
    case 0x8001D1DC:
        kind = 3; lit = 1; color_add = 0x8001D1EC; normal_add = 0x8001D1F8;
        break;
    case 0x8001D230:
        kind = 3;
        break;
    default:
        abort();
    }
    if (!bypass)
    {
        xport_gte_execute(0x1400006);
        winding = (sint32)xport_gte_read_data(24);
    }
    if (lit)
        color = v8_renderer_handler_add(color, 0x10000000, color_add);
    if (winding <= 0)
        return 0;
    if (lit)
    {
        xport_gte_write_data(6, color);
        if (kind & 2)
        {
            packed = r_u32(primitive + 12);
            first = v8_renderer_handler_add(normal_offset, normal_base, normal_add);
            second = v8_renderer_handler_add(packed & 0xFFFF, normal_base,
                                             kind == 2 ? 0x8001CF3C : 0x8001D204);
            third = v8_renderer_handler_add(packed >> 16, normal_base,
                                            kind == 2 ? 0x8001CF40 : 0x8001D208);
            v8_renderer_handler_vector(first, 0);
            v8_renderer_handler_vector(second, 1);
            v8_renderer_handler_vector(third, 2);
            xport_gte_execute(0x118043F);
        }
        else
        {
            first = v8_renderer_handler_add(normal_offset, normal_base, normal_add);
            v8_renderer_handler_vector(first, 0);
            xport_gte_execute(0x108041B);
        }
    }
    else if (kind & 2)
    {
        xport_gte_write_data(20, r_u32(packet + 4));
        xport_gte_write_data(21, r_u32(packet + (kind == 2 ? 12 : 16)));
        xport_gte_write_data(22, r_u32(packet + (kind == 2 ? 20 : 28)));
    }
    else
        xport_gte_write_data(22, r_u32(packet + 4));

    w_u32(0x1F8000A8, 0x1F800018);
    w_u32(0x1F8000AC, 0x1F800030);
    w_u32(0x1F8000B0, 0x1F800048);
    first = r_u16(primitive + 4);
    second = r_u16(primitive + 6);
    third = r_u16(primitive + 8);
    first += vertex_base;
    second += vertex_base;
    third += vertex_base;
    a = r_u32(first);
    b = r_u32(first + 4);
    w_u32(0x1F800018, a);
    w_u32(0x1F80001C, b);
    a = r_u32(second);
    b = r_u32(second + 4);
    w_u32(0x1F800030, a);
    w_u32(0x1F800034, b);
    a = r_u32(third);
    b = r_u32(third + 4);
    w_u32(0x1F800048, a);
    w_u32(0x1F80004C, b);
    if (kind & 1)
    {
        a = r_u16(packet + 12);
        b = r_u16(packet + (kind == 1 ? 20 : 24));
        c = r_u16(packet + (kind == 1 ? 28 : 36));
        w_u16(0x1F800020, a);
        w_u16(0x1F800038, b);
        w_u16(0x1F800050, c);
    }
    if (kind & 2)
    {
        w_u32(0x1F800024, xport_gte_read_data(20));
        w_u32(0x1F80003C, xport_gte_read_data(21));
        w_u32(0x1F800054, xport_gte_read_data(22));
    }
    w_u32(0x1F800010, xport_gte_read_data(22));
    w_u32(0x1F800028, xport_gte_read_data(12));
    w_u32(0x1F800040, xport_gte_read_data(13));
    w_u32(0x1F800058, xport_gte_read_data(14));
    w_u32(0x1F80002C, xport_gte_read_data(17));
    w_u32(0x1F800044, xport_gte_read_data(18));
    w_u32(0x1F80005C, xport_gte_read_data(19));
    xport_gte_execute(0x158002D);
    if (kind & 1)
    {
        a = r_u16(packet + 14);
        b = r_u16(packet + (kind == 1 ? 22 : 26));
        w_u16(0x1F80000C, a);
        w_u16(0x1F80000E, b);
    }
    a = xport_gte_read_data(7) >> (ordering_shift & 31);
    a <<= 2;
    slot = v8_renderer_handler_add(a, ordering_base,
                                  kind == 0 ? 0x8001CEBC : kind == 1 ? 0x8001D184 :
                                  kind == 2 ? 0x8001D028 : 0x8001D318);
    w_u32(0x1F800014, slot);
    w_u32(0x1F800004, 320);
    w_u32(0x1F800008, 240);
    w_u32(0x1F800000, 2);
    work = r_u32(0x8005E93C);
    limit = r_u32(0x8005E940);
    budget = kind == 0 ? 0x280 : kind == 1 ? 0x400 : kind == 2 ? 0x380 : 0x500;
    required = v8_renderer_handler_add(work, budget,
                                      kind == 0 ? 0x8001CEEC : kind == 1 ? 0x8001D1B4 :
                                      kind == 2 ? 0x8001D058 : 0x8001D348);
    if ((sint32)limit < (sint32)required)
        return 1;
    native_work = (uint32 *)psx_addr(work, budget);
    native_slot = host_ordering != NULL ? host_ordering + (slot >> 2) : NULL;
    switch (kind)
    {
    case 0:
        next = RCpolyF3(native_work, 0x1F800000, native_slot);
        break;
    case 1:
        next = RCpolyFT3(native_work, 0x1F800000, native_slot);
        break;
    case 2:
        next = RCpolyG3(native_work, 0x1F800000, native_slot);
        break;
    default:
        next = RCpolyGT3(native_work, 0x1F800000, native_slot);
        break;
    }
    begin = (uintptr)native_work;
    end = (uintptr)next;
    if (end < begin || end - begin > budget || ((end - begin) & 3) != 0)
        abort();
    w_u32(0x8005E93C, work + (uint32)(end - begin));
    return 1;
}
