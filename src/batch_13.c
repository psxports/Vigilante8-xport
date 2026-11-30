#include "batch.h"
#include <string.h>

static uint32 decode_texture_rectangles(uint32 texture, uint32 rectangle,
    uint32 palette, sint16 *host_rectangle, sint16 *host_palette)
{
    uint32 result = r_u16(texture + 8);
    uint32 page = result;
    uint32 depth = (page >> 7) & 3;
    if (rectangle != 0 || host_rectangle != NULL) {
        uint32 u = r_u8(texture + 6);
        uint32 shift = (2 - (page >> 7)) & 31;
        uint32 value = ((page & 15) << 6) + (u >> shift);
        uint32 uv;
        if (host_rectangle != NULL) host_rectangle[0] = value;
        else w_u16(rectangle, value);
        page = r_u16(texture + 8);
        uv = r_u16(texture + 6);
        value = ((page & 16) << 4) + (uv >> 8);
        if (host_rectangle != NULL) host_rectangle[1] = value;
        else w_u16(rectangle + 2, value);
        value = r_u16(texture + 2) >> ((2 - depth) & 31);
        if (host_rectangle != NULL) host_rectangle[2] = value;
        else w_u16(rectangle + 4, value);
        result = r_u16(texture + 4);
        if (host_rectangle != NULL) host_rectangle[3] = result;
        else w_u16(rectangle + 6, result);
    }
    if (palette != 0 || host_palette != NULL) {
        uint32 value = (r_u16(texture + 10) & 63) << 4;
        if (host_palette != NULL) host_palette[0] = value;
        else w_u16(palette, value);
        value = r_u16(texture + 10) >> 6;
        if (host_palette != NULL) host_palette[1] = value;
        else w_u16(palette + 2, value);
        value = depth != 0 ? 256 : 16;
        if (host_palette != NULL) host_palette[2] = value;
        else w_u16(palette + 4, value);
        result = 1;
        if (host_palette != NULL) host_palette[3] = 1;
        else w_u16(palette + 6, 1);
    }
    return result;
}

uint32 sub_800188EC(uint32 texture, uint32 rectangle, uint32 palette)
{
    FUNCTION_MARKER(0x800188EC, "SLUS_005.10");
    return decode_texture_rectangles(texture, rectangle, palette, NULL, NULL);
}

uint32 v8_native_188EC(uint32 texture, sint16 *rectangle, sint16 *palette)
{
    FUNCTION_MARKER(0x800188EC, "SLUS_005.10");
    return decode_texture_rectangles(texture, 0, 0, rectangle, palette);
}

uint32 sub_80100190(sint32 index)
{
    uint32 records;
    sint16 rectangle[4];
    sint32 row;
    uint32 stride;
    uint32 remainder;
    uint32 base_x;
    uint32 base_y;
    uint32 source;
    uint32 i;
    /* original occurrences
     * HOOVRDAM.DLL:0x00000190
     * VALLYFRM.DLL:0x000000E8
     */
    records = sub_8001178C(32, 32);
    v8_native_188EC(0x80065B48, rectangle, NULL);
    row = index / 16;
    stride = r_u16(0x80065B30);
    remainder = (uint32)index - ((uint32)row << 4);
    base_x = remainder * stride + (uint32)rectangle[0] * 2;
    base_y = (uint32)row * stride + rectangle[1];
    source = 0x8008F030 + ((uint32)index << 5);
    for (i = 0; i < 32; ++i) {
        uint32 target = records + i * 32;
        uint32 size = r_u16(0x80065B30);
        uint32 x = base_x + (((i / 4) * 2 + (i & 1)) * size) / 2;
        uint32 y = base_y + ((i & 2) * size) / 4;
        uint32 uv = (x & 127) + (y << 8);
        uint32 page;
        uint32 edge;
        uint32 a;
        uint32 b;
        uint32 c;
        sint32 d;
        w_u16(target + 8, uv);
        page = ((y & 256) >> 4) | (((sint32)(x + (x >> 31)) >> 7) & 15) | 128 | ((y & 512) << 2);
        w_u16(target + 14, page);
        w_u16(target + 10, page);
        w_u16(target + 6, page);
        w_u16(target + 2, page);
        edge = (size >> 1) - 1;
        w_u16(target, uv + (edge << 8));
        w_u16(target + 4, uv + (edge << 8) + edge);
        w_u16(target + 12, uv + 65535 + (size >> 1));
        a = r_u32(source);
        b = r_u32(source + 4);
        c = r_u32(source + 8);
        d = r_s16(source + 12);
        w_u32(target + 16, a);
        w_u32(target + 20, b);
        w_u32(target + 24, c);
        w_u16(target + 28, d);
    }
    return records;
}

static sint32 hoover_divide_nonzero(sint32 value, sint32 divisor)
{
    if (value == (-2147483647 - 1) && divisor == -1)
        return value;
    return value / divisor;
}

uint32 sub_801003C4(uint32 object, uint32 mode, uint32 value)
{
    FUNCTION_MARKER(0x000003C4, "HOOVRDAM.DLL");
    if (mode == 1) {
        uint32 flags;
        uint32 i;
        if (r_s8(0x80065319) >= 3) {
            sub_80045088(object);
            return 0xFFFFFFFF;
        }
        flags = r_u32(object);
        w_u32(object, flags | 0xA0);
        for (i = 0; i < 64; ++i) {
            uint32 asset = r_u32(object + 88);
            uint32 kind = r_u16(object + 10);
            uint32 child = sub_8001AC44(asset, kind, 128, 0);
            uint32 random;
            uint32 model;
            flags = r_u32(child);
            w_u32(child, flags | 0x410);
            random = sub_80017160();
            w_u32(child + 72, (sint32)(random << 17) >> 13);
            random = sub_80017160();
            w_u32(child + 76, (sint32)(random << 17) >> 13);
            random = sub_80017160();
            model = r_u32(child + 48);
            w_u32(child + 80, (sint32)(random << 17) >> 13);
            w_u16(model + 40, 64);
            sub_8001D708(child);
            sub_8001D4F0(object, child);
        }
        return 0;
    }
    if (mode == 7) {
        uint32 result = sub_8001D470(128);
        w_u32(result + 88, object);
        w_u16(result + 10, value);
        return result;
    }
    if (mode == 0 && value != 0) {
        sint32 component = r_s16(0x8006F6E4);
        uint32 camera_x = r_u32(0x8006F6F4);
        uint32 x = r_u32(object + 36);
        uint32 camera_y;
        uint32 camera_z;
        uint32 y;
        uint32 z;
        uint32 dx;
        uint32 dy;
        uint32 dz;
        sint32 vector[3];
        SVECTOR angles;
        MATRIX matrix;
        uint32 node;
        camera_x += (uint32)component << 6;
        dx = x - camera_x + value * 1525;
        vector[0] = hoover_divide_nonzero(dx, value);
        camera_y = r_u32(0x8006F6F8);
        component = r_s16(0x8006F6EA);
        y = r_u32(object + 40);
        camera_y += (uint32)component << 6;
        dy = y - camera_y + value * 7629;
        vector[1] = hoover_divide_nonzero(dy, value);
        camera_z = r_u32(0x8006F6FC);
        component = r_s16(0x8006F6F0);
        z = r_u32(object + 44);
        camera_z += (uint32)component << 6;
        dz = z - camera_z;
        vector[2] = hoover_divide_nonzero(dz, value);
        v8_native_43358(0x8006F680, vector, vector);
        w_u32(object + 36, camera_x);
        w_u32(object + 40, camera_y);
        w_u32(object + 44, camera_z);
        angles.vx = ratan2(vector[2], vector[1]);
        angles.vy = 0;
        angles.vz = 0 - (uint32)ratan2(vector[0], vector[1]);
        RotMatrixYXZ(&angles, &matrix);
        node = r_u32(object + 56);
        while (node != 0) {
            uint32 words[4];
            uint32 nx;
            uint32 ny;
            uint32 nz;
            memcpy(words, matrix.m, 16);
            w_u32(node + 16, words[0]);
            w_u32(node + 20, words[1]);
            w_u32(node + 24, words[2]);
            w_u32(node + 28, words[3]);
            w_u16(node + 32, matrix.m[2][2]);
            nx = r_u32(node + 36);
            ny = r_u32(node + 40);
            nz = r_u32(node + 44);
            w_u32(node + 36, ((nx + dx + 0x20000) & 0x3FFFF) - 0x20000);
            w_u32(node + 40, ((ny + dy + 0x20000) & 0x3FFFF) - 0x20000);
            w_u32(node + 44, ((nz + dz + 0x20000) & 0x3FFFF) - 0x20000);
            node = r_u32(node + 52);
        }
    }
    return 0;
}
