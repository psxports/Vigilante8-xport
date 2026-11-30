#include "batch.h"

static uint32 create_particle(uint32 resource, uint32 kind, uint32 guest_position, const sint32 *host_position)
{
    uint32 object, flags, x, y, z;
    object = sub_8001D470(156);
    flags = r_u32(object);
    w_u32(object, flags | 0xA4);
    x = host_position != NULL ? host_position[0] : r_u32(guest_position);
    y = host_position != NULL ? host_position[1] : r_u32(guest_position + 4);
    z = host_position != NULL ? host_position[2] : r_u32(guest_position + 8);
    w_u32(object + 72, x);
    w_u32(object + 76, y);
    w_u32(object + 80, z);
    w_u32(object + 100, 0x80040894);
    w_u32(object + 84, 65536);
    sub_8001D708(object);
    w_u16(object + 130, 4);
    w_u32(object + 132, 512);
    w_u32(object + 152, resource);
    w_u16(object + 150, kind);
    w_u32(object + 136, -1536);
    w_u32(object + 140, 0);
    return object;
}

uint32 sub_80040A80(uint32 resource, uint32 kind, uint32 position)
{
    FUNCTION_MARKER(0x80040A80, "SLUS_005.10");
    return create_particle(resource, kind, position, NULL);
}

uint32 v8_native_40A80_host(uint32 resource, uint32 kind, const sint32 *position)
{
    return create_particle(resource, kind, 0, position);
}
