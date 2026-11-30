#include "batch.h"

static uint32 begin_input_replay(uint32 gate)
{
    uint32 buffer;

    if (gate == 0)
        return 0;
    sub_80011BE4(0x80065968);
    sub_80011C58(r_u32(0x80065938));
    sub_8001714C(0xBB40E64D);
    buffer = r_u32(0x80065938);
    w_u32(0x8006591C, 1);
    w_u16(0x80065922, 0);
    w_u32(0x80065914, buffer + 8);
    return 1;
}

uint32 sub_80012584(void)
{
    uint32 buffer;

    FUNCTION_MARKER(0x80012584, "SLUS_005.10");
    sub_80011BE4(0x80065968);
    buffer = r_u32(0x80065938);
    if (buffer != 0)
        sub_80045088(buffer);
    buffer = sub_800116F4(0x400);
    w_u32(0x80065938, buffer);
    sub_80011BE4(buffer);
    buffer = r_u32(0x80065938);
    w_u32(0x8006591C, 2);
    w_u32(0x80065914, buffer + 8);
    sub_8001714C(0xBB40E64D);
    return 2;
}

uint32 sub_800125FC(void)
{
    FUNCTION_MARKER(0x800125FC, "SLUS_005.10");
    return begin_input_replay(r_u32(0x80065938));
}

uint32 sub_80012600(uint32 incoming_v0)
{
    FUNCTION_MARKER(0x80012600, "SLUS_005.10");
    return begin_input_replay(incoming_v0);
}
