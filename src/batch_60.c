#include "batch.h"

uint32 sub_80020968(uint32 tree, uint32 incoming_v0)
{
    uint32 result;
    FUNCTION_MARKER(0x80020968, "SLUS_005.10");
    if (tree == 0)
        return incoming_v0;
    result = r_u32(tree);
    if (result == 0)
        result = sub_80020658(tree + 4);
    else {
        result = sub_80020968(r_u32(tree + 8), result);
        result = sub_80020968(r_u32(tree + 12), result);
    }
    sub_80045088(tree);
    return result;
}

uint32 sub_800222A8(uint32 object, uint32 mode)
{
    uint32 source, active;
    FUNCTION_MARKER(0x800222A8, "SLUS_005.10");
    if (mode == 1) {
        source = sub_8001FFD4(0x80065A50, 256);
        active = sub_8003D080(0x7F000000, source, source);
        w_u32(0x80065A10, active != 0);
    }
    else if (mode != 2)
        return 0;
    sub_80023D00();
    sub_80020890(object, 240);
    return 0;
}

uint32 sub_80022CB0(uint32 object, uint32 mode)
{
    FUNCTION_MARKER(0x80022CB0, "SLUS_005.10");
    if (mode != 1)
        return 0;
    w_u32(0x80065ADC, object);
    return 0xFFFFFFFF;
}

uint32 sub_8002471C(const PSX_RECT *rectangle, uint32 flags, uint32 tree)
{
    FUNCTION_MARKER(0x8002471C, "SLUS_005.10");
    return sub_80024520(rectangle, flags, tree, 0, 0, 2048);
}
