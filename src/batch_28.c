#include "batch.h"
#include <stdlib.h>

uint32 sub_8010266C(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    uint32 target;
    FUNCTION_MARKER(0x0000266C, "SCRTBASE.DLL");
    if (mode >= 9)
        return 0;
    target = r_u32(module + 0x188 + mode * 4);
    switch (target - module) {
    case 0x26B8:
        if ((r_u32(object) & 0x10000) != 0) {
            sub_8001787C(object, r_u32(object + 92) + 4);
        } else {
            sint32 height = sub_8001D748(object, psx_addr(object + 36, 12), NULL, NULL);
            sint32 error = (sint32)((uint32)height - r_u32(object + 40)) / 256;
            sint16 tilt = r_s16(object + 26);
            uint32 angular_x = r_u32(object + 144);
            uint32 angular_z;
            uint32 velocity_y;
            uint32 absolute = error;
            sint32 denominator;
            uint32 velocity_x;
            uint32 velocity_z;
            uint32 product;
            if (tilt > 0) angular_x += 512;
            else angular_x -= 512;
            tilt = r_s16(object + 22);
            w_u32(object + 144, angular_x);
            angular_z = r_u32(object + 152);
            if (tilt < 0) angular_z += 512;
            else angular_z -= 512;
            if (error < 0) absolute = 0 - absolute;
            product = (uint32)error * absolute;
            velocity_y = r_u32(object + 132) + 0x1C00;
            denominator = (sint32)product > 2048 ? (sint32)product : 2048;
            w_u32(object + 152, angular_z);
            w_u32(object + 132, velocity_y - 0x11800000 / denominator);
            sub_80017324(object);
            product = r_u32(object + 144) * 3968;
            w_u32(object + 144, (sint32)product >> 12);
            angular_x = r_u32(object + 148);
            angular_z = r_u32(object + 152);
            product = angular_x * 3968;
            w_u32(object + 148, (sint32)product >> 12);
            product = angular_z * 3968;
            w_u32(object + 152, (sint32)product >> 12);
            velocity_x = r_u32(object + 128);
            velocity_y = r_u32(object + 132);
            w_u32(object + 128, velocity_x - (sint32)velocity_x / 64);
            velocity_z = r_u32(object + 136);
            w_u32(object + 132, velocity_y - (sint32)velocity_y / 64);
            w_u32(object + 136, velocity_z - (sint32)velocity_z / 64);
        }
        return 0;
    case 0x2838:
        {
            uint32 other = r_u32(value);
            if (r_u8(other + 4) == 2) {
                uint32 numerator = r_u16(other + 162) << 8;
                uint32 denominator = r_u16(object + 162);
                uint32 ratio = denominator != 0 ? numerator / denominator : 0xFFFFFFFF;
                sint32 velocity[3];
                sint32 impulse[3];
                sint16 normal[3];
                sint32 impact;
                uint32 i;
                sub_8001F5A0(object, value);
                for (i = 0; i < 3; ++i) {
                    sint32 scaled = r_u32(other + 128 + i * 4) * ratio;
                    velocity[i] = r_u32(object + 128 + i * 4) - scaled / 256;
                }
                impact = v8_native_17240(velocity, value + 32) >> 13;
                if (impact < 0) {
                    sint32 scale;
                    uint32 xy = r_u32(value + 32);
                    uint32 z = r_u32(value + 36);
                    normal[0] = xy;
                    normal[1] = xy >> 16;
                    normal[2] = z;
                    v8_native_434F8(object + 16, normal);
                    scale = 0 - (r_u32(value + 48) * 2 + (uint32)impact);
                    for (i = 0; i < 3; ++i)
                        impulse[i] = ((sint64)normal[i] * scale) >> 12;
                    v8_native_17594(object, impulse, value + 20);
                }
                return 0;
            }
            sub_80017BA8(object, sub_8001F5A0(object, value));
            other = r_u32(value);
            if (r_u8(other + 4) != 7)
                return 0;
            value = r_u16(other + 12);
        }
        /* fall through to the original shared damage entry */
    case 0x2A8C:
        if ((r_u32(object) & 0x10000) == 0 && sub_80022320(object, value) != 0) {
            uint32 i;
            sint32 velocity[3];
            w_u32(object, r_u32(object) | 0x10000);
            for (i = 0; i < 4; ++i) {
                uint32 random = sub_80017160();
                uint32 mask;
                velocity[0] = ((sint32)(random * 3051) >> 15) - 1525;
                velocity[1] = -4577;
                random = sub_80017160();
                velocity[2] = ((sint32)(random * 3051) >> 15) - 1525;
                mask = r_u32(module + 0x2BBC + i * 4);
                sub_8003CEE0(mask, object + 72, velocity, velocity[2]);
            }
        }
        return 0;
    case 0x2B60:
        return 164;
    case 0x2B68:
        w_u32(object, r_u32(object) | 0x88);
        sub_8003E76C(object, object);
        w_u16(object + 156, 64);
        w_u16(object + 158, 64);
        w_u16(object + 160, 64);
        w_u16(object + 162, 4096);
        return 0;
    case 0x2B98:
        return 0;
    default:
        abort();
    }
}
