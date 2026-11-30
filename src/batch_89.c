#include "batch.h"

uint32 sub_80020AD0(uint32 list)
{
    uint32 current, next, object, model, offset, allocation;
    FUNCTION_MARKER(0x80020AD0, "SLUS_005.10");
    current = r_u32(list);
    next = r_u32(current);
    while (next != 0) {
        object = r_u32(current + 8);
        model = r_u32(object + 48);
        if (model != 0 && r_u32(model + 28) != 0 && r_u32(model + 32) != 0) {
            offset = (1 - r_u32(0x80065308)) << 2;
            allocation = r_u32(model + offset + 28);
            sub_80045088(allocation);
            offset = (1 - r_u32(0x80065308)) << 2;
            model = r_u32(object + 48);
            w_u32(model + offset + 28, 0);
            model = r_u32(object + 104);
            if (model != 0 && r_u32(model + 28) != 0 && r_u32(model + 32) != 0) {
                allocation = r_u32(model + offset + 28);
                sub_80045088(allocation);
                offset = (1 - r_u32(0x80065308)) << 2;
                model = r_u32(object + 104);
                w_u32(model + offset + 28, 0);
            }
            return 1;
        }
        current = next;
        next = r_u32(next);
    }
    return 0;
}

static uint32 release_tree_packets(uint32 tree, uint32 guest_bounds, const uint32 *host_bounds)
{
    uint32 kind, split, upper, lower, offset, first;
    kind = r_u32(tree);
    if (kind == 0)
        return sub_80020AD0(tree + 4);
    if (kind != 1 && kind != 2)
        return 2;
    split = r_u32(tree + 4);
    if (kind == 1) {
        upper = host_bounds != NULL ? host_bounds[1] : r_u32(guest_bounds + 4);
        lower = host_bounds != NULL ? host_bounds[0] : r_u32(guest_bounds);
    } else {
        upper = host_bounds != NULL ? host_bounds[3] : r_u32(guest_bounds + 12);
        lower = host_bounds != NULL ? host_bounds[2] : r_u32(guest_bounds + 8);
    }
    offset = (sint32)(lower - split) < (sint32)(split - upper) ? 8 : 12;
    first = r_u32(tree + offset);
    if (release_tree_packets(first, guest_bounds, host_bounds) != 0)
        return 1;
    return release_tree_packets(r_u32(tree + 20 - offset), guest_bounds, host_bounds) != 0;
}

uint32 sub_80020BEC(uint32 tree, uint32 bounds)
{
    FUNCTION_MARKER(0x80020BEC, "SLUS_005.10");
    return release_tree_packets(tree, bounds, NULL);
}

uint32 sub_80020D3C(void)
{
    MATRIX saved_rotation;
    SVECTOR left = {0}, right = {0};
    uint32 width, distance, base_x, base_z, bounds[4];
    sint32 minimum, maximum;
    FUNCTION_MARKER(0x80020D3C, "SLUS_005.10");
    if (r_u32(0x80065A00) == 0)
        return 0;
    ReadRotMatrix(&saved_rotation);
    width = r_u32(0x800659DC);
    distance = r_u16(0x800659D8);
    left.vx = (sint32)(0 - width) / 2;
    left.vz = distance;
    right.vx = (sint32)width / 2;
    right.vz = distance;
    VectorNormalSS(&left, &left);
    VectorNormalSS(&right, &right);
    SetRotMatrix(psx_addr(0x8006F6E0, 20));
    v8_native_4316C_host(&left, &left);
    v8_native_4316C_host(&right, &right);
    SetRotMatrix(&saved_rotation);
    minimum = left.vx < right.vx ? left.vx : right.vx;
    maximum = left.vx > right.vx ? left.vx : right.vx;
    base_x = r_u32(0x8006F6F4);
    bounds[0] = base_x + ((uint32)(minimum < 0 ? minimum : 0) << 10);
    bounds[1] = base_x + ((uint32)(maximum > 0 ? maximum : 0) << 10);
    minimum = left.vz < right.vz ? left.vz : right.vz;
    maximum = left.vz > right.vz ? left.vz : right.vz;
    base_z = r_u32(0x8006F6FC);
    bounds[2] = base_z + ((uint32)(minimum < 0 ? minimum : 0) << 10);
    bounds[3] = base_z + ((uint32)(maximum > 0 ? maximum : 0) << 10);
    if (release_tree_packets(r_u32(0x80065A00), 0, bounds) != 0)
        return 1;
    return sub_80020AD0(0x80065A18) != 0;
}
