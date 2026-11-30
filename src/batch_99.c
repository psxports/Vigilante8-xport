#include "batch.h"

uint32 sub_80034E70(uint32 object, uint32 mode)
{
    uint32 position, velocity, z;
    FUNCTION_MARKER(0x80034E70, "SLUS_005.10");
    if (mode == 0) {
        position = r_u32(object + 36);
        velocity = r_u32(object + 136);
        w_u32(object + 36, position + velocity);
        position = r_u32(object + 40);
        velocity = r_u32(object + 140);
        z = r_u32(object + 44);
        w_u32(object + 40, position + velocity);
        velocity = r_u32(object + 144);
        w_u32(object + 44, z + velocity);
    } else if (mode == 5) {
        sub_800205F8(object);
        return 0xFFFFFFFF;
    }
    return 0;
}

uint32 sub_80034EF8(uint32 object, uint32 mode)
{
    sint8 state;
    uint32 model, clock, timer, parent, voice, table;
    FUNCTION_MARKER(0x80034EF8, "SLUS_005.10");
    if (mode != 5) return 0;
    state = r_s8(object + 8);
    if (state == 0) {
        model = sub_8001AB98(r_u32(object + 88), 26);
        clock = r_u16(0x800659D0);
        w_u32(object + 96, model);
        w_u8(object + 8, 1);
        w_u16(object + 12, 10);
        w_u16(object + 70, clock);
        parent = sub_8001D5A0(object);
        sub_8003FEA8(parent + 36, 0x08800000);
    } else if (state == 1) {
        timer = r_u16(object + 12) - 1;
        w_u16(object + 12, timer);
        if ((timer & 65535) != 0) return 0;
        model = sub_8001AB98(r_u32(object + 88), 27);
        clock = r_u16(0x800659D0);
        w_u32(object + 96, model);
        w_u8(object + 8, 2);
        w_u16(object + 70, clock);
    } else if (state == 2) {
        parent = sub_8001D5A0(object);
        sub_8003FD24(parent + 36, 23);
        voice = sub_8004410C();
        table = r_u32(0x800658FC);
        sub_8004483C(voice, table, 54, parent + 36);
        sub_800205F8(parent);
        return 0xFFFFFFFF;
    }
    return 0;
}
