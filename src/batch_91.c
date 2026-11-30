#include "batch.h"

static sint32 corner_drag(uint32 velocity)
{
    sint32 drag = (sint32)(0 - velocity) / 4;
    if (drag > 2880)
        drag = 2880;
    if (drag < -2880)
        drag = -2880;
    return drag;
}

uint32 sub_8001787C(uint32 object, uint32 bounds)
{
    uint32 point[3], force[3] = {0, 11520, 0}, torque[3] = {0};
    uint32 corner, i, height, world_y, fy, x, y, z, product_y, product_z, result;
    sint32 penetration, fx, fz, velocity_y;
    sint16 normal[4];
    FUNCTION_MARKER(0x8001787C, "SLUS_005.10");
    for (corner = 0; corner < 8; ++corner)
    {
        point[0] = r_u32(bounds + ((corner & 1) != 0 ? 0 : 12));
        point[1] = r_u32(bounds + ((corner & 2) != 0 ? 4 : 16));
        point[2] = r_u32(bounds + ((corner & 4) != 0 ? 8 : 20));
        v8_native_transform_long(object + 16, 0, (const sint32 *)point, point);
        height = sub_8001D748(object, (const sint32 *)point, normal, NULL);
        world_y = point[1];
        penetration = world_y - height;
        if (penetration <= 0)
            continue;
        fx = corner_drag(r_u32(object + 128));
        fz = corner_drag(r_u32(object + 136));
        fy = 0 - (uint32)penetration;
        velocity_y = r_s32(object + 132);
        if (velocity_y > 0)
            fy -= velocity_y >> 3;
        x = r_u32(object + 36);
        y = r_u32(object + 40);
        z = r_u32(object + 44);
        xport_gte_write_control(0, (sint32)(point[0] - x) >> 4);
        xport_gte_write_control(2, (sint32)(world_y - y) >> 4);
        xport_gte_write_control(4, (sint32)(point[2] - z) >> 4);
        xport_gte_write_data(9, fx >> 3);
        xport_gte_write_data(10, (sint32)fy >> 3);
        xport_gte_write_data(11, fz >> 3);
        xport_gte_execute(0x178000C);
        force[0] += fx;
        force[1] += fy;
        force[2] += fz;
        for (i = 0; i < 3; ++i)
            torque[i] += xport_gte_read_data(25 + i) << 1;
    }
    inverse_rotate_host_vector(object + 16, (const sint32 *)torque, (sint32 *)torque);
    v8_native_173FC(object, (const sint32 *)force, (const sint32 *)torque);
    result = (sint32)(r_u32(object + 144) * 3968) >> 12;
    w_u32(object + 144, result);
    product_y = r_u32(object + 148) * 3968;
    product_z = r_u32(object + 152) * 3968;
    w_u32(object + 148, (sint32)product_y >> 12);
    result = (sint32)product_z >> 12;
    w_u32(object + 152, result);
    return result;
}
