#include "batch.h"

uint32 sub_80022A1C(void)
{
    uint32 object, result, node, next, current, previous;
    sint32 index;
    FUNCTION_MARKER(0x80022A1C, "SLUS_005.10");
    sub_8001AF48(r_u32(0x80065ADC), 0);
    object = r_u32(0x800659FC);
    if (object != 0) {
        result = sub_800203FC(object);
        sub_80045088(result);
    }
    object = r_u32(0x800659F0);
    if (object != 0)
        sub_80045088(object);
    sub_80020658(0x80065A50);
    result = sub_80020658(0x80065A18);
    sub_80020968(r_u32(0x80065A00), result);
    result = r_u32(0x80065AC8);
    w_u32(0x80065A00, 0);
    while (result != 0x80065AC0) {
        node = r_u32(0x80065AC0);
        sub_80020540(r_u32(node + 8), node);
        result = r_u32(0x80065AC8);
    }
    while (r_u32(0x80065AA8) != 0x80065AA0) {
        node = r_u32(0x80065AA0);
        next = r_u32(node);
        w_u32(next + 4, 0x80065AA0);
        w_u32(0x80065AA0, next);
        sub_80045088(node);
    }
    object = r_u32(0x80065A38);
    if (object != 0)
        sub_80045088(object);
    current = r_u32(0x800737E4);
    previous = r_u32(0x800737E0);
    if (current == previous)
        w_u32(0x800737E4, 0);
    node = 0x800737A0;
    index = 0;
    do {
        object = r_u32(node);
        if (object != 0)
            sub_8001AA38(object);
        ++index;
        node += 4;
    } while (index < 64);
    return sub_8001884C(0x80065A28);
}
