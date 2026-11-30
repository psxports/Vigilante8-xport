#include "batch.h"

uint32 sub_80017BA8(uint32 object, uint32 contact)
{
    uint32 impact, xy, z, depth, doubled, i;
    sint16 normal[3];
    sint32 impulse[3];
    sint64 scale;
    FUNCTION_MARKER(0x80017BA8, "SLUS_005.10");
    impact = sub_80017240(object + 128, contact + 32) >> 15;
    if ((sint32)impact >= 0)
        return impact;
    xy = r_u32(contact + 32);
    z = r_u32(contact + 36);
    normal[0] = xy;
    normal[1] = xy >> 16;
    normal[2] = z;
    v8_native_434F8(object + 16, normal);
    depth = r_u32(contact + 48);
    doubled = impact << 1;
    scale = (sint64)(sint32)(0 - depth) - (sint32)doubled;
    for (i = 0; i < 3; ++i)
        impulse[i] = ((sint64)normal[i] * scale) >> 12;
    return v8_native_17594(object, impulse, contact + 20);
}
