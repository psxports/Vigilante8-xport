#include "batch.h"

static uint32 create_particle_group(uint32 resource, uint32 kind, uint32 guest_matrix, const MATRIX *host_matrix, uint32 spread, sint32 count)
{
    uint32 parent, child, flags, x, y, z, random, range, product;
    sint32 index, half;
    sint32 velocity[3];
    parent = sub_8001D470(156);
    flags = r_u32(parent);
    w_u32(parent, flags | 0xA0);
    x = host_matrix != NULL ? host_matrix->t[0] : r_u32(guest_matrix + 20);
    y = host_matrix != NULL ? host_matrix->t[1] : r_u32(guest_matrix + 24);
    z = host_matrix != NULL ? host_matrix->t[2] : r_u32(guest_matrix + 28);
    w_u32(parent + 72, x);
    w_u32(parent + 76, y);
    w_u32(parent + 80, z);
    w_u32(parent + 100, 0x80040B38);
    w_u32(parent + 84, 65536);
    sub_8001D708(parent);
    SetRotMatrix(host_matrix != NULL ? (MATRIX *)host_matrix : (MATRIX *)psx_addr(guest_matrix, 20));
    for (index = 0; index < count; ++index) {
        child = sub_8001AC44(resource, kind & 0xFFFF, 160, 0);
        random = sub_80017160();
        range = r_u32(spread);
        product = (random << 1) * range;
        velocity[0] = ((sint32)product >> 15) - range;
        random = sub_80017160();
        range = r_u32(spread + 4);
        product = (random << 1) * range;
        velocity[1] = ((sint32)product >> 15) - range;
        random = sub_80017160();
        range = r_u32(spread + 8);
        half = (sint32)range / 2;
        product = random * half;
        velocity[2] = ((sint32)product >> 15) + range;
        v8_native_43248(velocity, child + 136);
        w_u16(child + 128, sub_80017160() & 31);
        w_u16(child + 130, sub_80017160() & 31);
        w_u16(child + 132, sub_80017160() & 31);
        sub_80044EFC(child + 72, 0, 12);
        random = sub_80017160();
        w_u32(child + 148, ((random * 15) >> 15) + 15);
        sub_8001D4F0(parent, child);
    }
    return parent;
}

uint32 sub_80040C40(uint32 resource, uint32 kind, uint32 matrix, uint32 spread, sint32 count)
{
    FUNCTION_MARKER(0x80040C40, "SLUS_005.10");
    return create_particle_group(resource, kind, matrix, NULL, spread, count);
}

uint32 v8_native_40C40_host(uint32 resource, uint32 kind, const MATRIX *matrix, uint32 spread, sint32 count)
{
    return create_particle_group(resource, kind, 0, matrix, spread, count);
}
