#include "batch.h"

uint32 sub_80020620(uint32 object, uint32 value)
{
    uint32 callback;
    FUNCTION_MARKER(0x80020620, "SLUS_005.10");
    callback = r_u32(0x80065A34);
    v8_native_terrain_call3(callback, object, 17, value);
    return v8_native_205F8(object);
}

uint32 sub_80031454(uint32 object, uint32 contact, uint32 effect_kind, uint32 sound)
{
    uint32 target, kind, numerator, divisor, factor, product, i, callback, voice, table;
    sint32 force[3], component, player, sample;
    FUNCTION_MARKER(0x80031454, "SLUS_005.10");
    if (contact != 0) {
        target = r_u32(contact);
        kind = r_u8(target + 4);
        if (kind == 3) return 0;
        if (kind == 2) {
            numerator = r_u16(object + 12) << 11;
            divisor = r_u16(target + 162);
            factor = divisor != 0 ? numerator / divisor : 0xFFFFFFFF;
            for (i = 0; i < 3; ++i) {
                product = r_u32(object + 136 + 4 * i) * factor;
                component = (sint32)product;
                if (component < -524288) component = -524288;
                else if (component > 524288) component = 524288;
                force[i] = component;
            }
            v8_native_176F8(target, force, object + 36);
            player = r_s16(target + 6);
            if (player < 0) sub_80012068(~(uint32)player, 255, 2, 128);
            if (r_u16(target + 286) != 0) sound = 0xFFFFFFFF;
        }
    }
    sample = (sint16)sound;
    if (sample >= 0) {
        voice = sub_8004410C();
        table = r_u32(0x800658FC);
        sub_8004483C(voice, table, sample, object + 36);
    }
    sub_8003FD24(object + 36, effect_kind & 65535);
    callback = r_u32(0x80065A34);
    v8_native_terrain_call3(callback, object, 17, 0);
    sub_800205F8(object);
    return 0xFFFFFFFF;
}

uint32 sub_80031BBC(uint32 object, uint32 mode, uint32 contact)
{
    uint32 first, second, third, velocity, timer, target, voice, table;
    sint32 delta[3], ground;
    MATRIX *matrix;
    FUNCTION_MARKER(0x80031BBC, "SLUS_005.10");
    if (mode == 0) {
        first = r_u32(object + 72);
        velocity = r_u32(object + 136);
        w_u32(object + 72, first + velocity);
        second = r_u32(object + 76);
        velocity = r_u32(object + 140);
        third = r_u32(object + 80);
        w_u32(object + 76, second + velocity);
        velocity = r_u32(object + 144);
        w_u32(object + 80, third + velocity);
        first = r_u32(object + 72);
        second = r_u32(object + 76);
        third = r_u32(object + 80);
        w_u32(object + 36, first);
        w_u32(object + 40, second);
        w_u32(object + 44, third);
        sub_800439B8(object + 16, 0, 0, 512);
        if ((r_u16(object + 148) & 31) == 0) {
            matrix = (MATRIX *)psx_addr(object + 16, sizeof(MATRIX));
            MatrixNormal(matrix, matrix);
        }
        timer = r_u16(object + 148) - 1;
        w_u16(object + 148, timer);
        if ((timer & 65535) == 0) {
            sub_800205F8(object);
            return 0xFFFFFFFF;
        }
        first = r_u32(object + 72);
        third = r_u32(object + 80);
        ground = sub_80025400(first, third);
        second = r_u32(object + 76);
        if ((sint32)second < ground) return 0;
        voice = sub_8004410C();
        table = r_u32(0x800658FC);
        sub_8004483C(voice, table, 54, object + 72);
        sub_8003FD24(object + 72, 12);
        sub_80020620(object, 1);
        return 0xFFFFFFFF;
    }
    if (mode != 3) return 0;
    if ((r_u32(object) & 0x10000) != 0) {
        target = r_u32(contact);
        if (r_u8(target + 4) == 2) {
            first = r_u32(object + 36);
            second = r_u32(target + 36);
            delta[0] = first - second;
            first = r_u32(object + 40);
            second = r_u32(target + 40);
            delta[1] = first - second;
            first = r_u32(object + 44);
            second = r_u32(target + 44);
            delta[2] = first - second;
            sub_8004366C(target + 16);
            sub_80043248(object + 136, object + 136);
            v8_native_43248(delta, object + 36);
            MulRotMatrix0PSX(object + 16, object + 16);
            sub_8001FE8C(0x80065A18, object);
            w_u32(object + 100, 0x80031AFC);
            w_u16(object + 148, 360);
            sub_8001D4F0(target, object);
            return 1;
        }
    }
    return sub_80031454(object, contact, 12, 54);
}
