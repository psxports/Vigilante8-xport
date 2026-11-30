#include "batch.h"

static sint32 casino_clamp(sint32 value, sint32 low, sint32 high)
{
    return value < low ? low : (value > high ? high : value);
}

static sint32 casino_angle12(uint32 angle)
{
    return (sint32)(angle << 20) >> 20;
}

static int casino_outside_bounds(uint32 object)
{
    sint32 velocity = r_s32(object + 128);
    uint32 bounds;
    sint32 position;
    sint32 low;
    if (velocity < 0) {
        bounds = r_u32(object + 164);
        position = r_s16(object + 74);
        low = r_s16(bounds);
        if (position < low)
            return 1;
    } else {
        sint32 extent;
        bounds = r_u32(object + 164);
        low = r_s16(bounds);
        extent = r_s16(bounds + 4);
        position = r_s16(object + 74);
        if (low + extent < position)
            return 1;
    }
    velocity = r_s32(object + 136);
    if (velocity < 0) {
        bounds = r_u32(object + 164);
        position = r_s16(object + 82);
        low = r_s16(bounds + 2);
        return position < low;
    } else {
        sint32 extent;
        bounds = r_u32(object + 164);
        low = r_s16(bounds + 2);
        extent = r_s16(bounds + 6);
        position = r_s16(object + 82);
        return low + extent < position;
    }
}

void sub_80042F5C(uint32 state)
{
    uint32 path;
    FUNCTION_MARKER(0x80042F5C, "SLUS_005.10");
    path = r_u32(state + 4);
    if (path != 0) {
        sub_80045088(path);
        w_u32(state + 4, 0);
    }
}

uint32 sub_80100C88(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    uint32 target;
    FUNCTION_MARKER(0x00000C88, "CASNOCTY.DLL");
    if (mode >= 7)
        return 0;
    target = r_u32(module + 0xC0 + mode * 4);
    switch (target - module) {
    case 0xCCC:
        {
            uint32 x = r_u32(object + 72);
            uint32 vx = r_u32(object + 128);
            uint32 y;
            uint32 vy;
            uint32 z;
            uint32 vz;
            uint32 state;
            w_u32(object + 72, x + vx);
            y = r_u32(object + 76);
            vy = r_u32(object + 132);
            z = r_u32(object + 80);
            w_u32(object + 76, y + vy);
            vz = r_u32(object + 136);
            w_u32(object + 80, z + vz);
            state = (sint8)(r_u8(object + 8) + 1);
            if (state >= 7)
                goto animate;
            target = r_u32(module + 0xE0 + state * 4);
            switch (target - module) {
            case 0xD44:
                {
                    uint32 random = sub_80017160();
                    uint32 other = sub_8001FFD4(0x80065A50, (random * 8 >> 15) - 32);
                    uint32 path;
                    w_u32(object + 140, other);
                    path = sub_80024D30(object + 36, other + 72, 70560, 0, module + 0xD80);
                    sub_80042E78(object + 148, path);
                    w_u8(object + 8, 1);
                }
                /* fall through to path following */
            case 0xD94:
                {
                    uint32 phase = r_u8(object + 9);
                    uint32 frame = r_u32(0x80065310);
                    uint32 heading;
                    sint32 turn;
                    uint32 yaw;
                    if (((frame - phase) & 255) == 0) {
                        uint32 other = r_u32(object + 140);
                        uint32 path = sub_80024D30(object + 36, other + 72, 70560, 0, module + 0xDCC);
                        sub_80042E78(object + 148, path);
                    }
                    if (r_s16(object + 148) == 0) {
                        uint32 first = r_u32(object + 140);
                        uint32 second = r_u32(object + 140);
                        uint32 coordinate = r_u32(first + 72);
                        w_u32(object + 156, coordinate);
                        coordinate = r_u32(second + 80);
                        w_u32(object + 160, coordinate);
                    }
                    heading = sub_80042F98(object, object + 148, 0x40000);
                    if (r_s16(object + 148) < 0)
                        w_u8(object + 8, 2);
                    yaw = r_u16(object + 168);
                    turn = casino_clamp(casino_angle12(heading - yaw), -8, 8);
                    yaw = r_u16(object + 168);
                    turn = (sint16)(yaw + turn);
                    w_u16(object + 168, turn);
                    yaw = r_u16(object + 66);
                    w_u16(object + 66, yaw + (uint32)(turn / 64));
                }
                /* fall through to cruising */
            case 0xE98:
                {
                    sint32 component;
                    uint32 velocity;
                    sint32 error;
                    sint32 adjustment;
                    sint32 desired;
                    uint32 coordinate;
                    uint32 ground;
                    if (r_s8(object + 8) < 0 && casino_outside_bounds(object)) {
                        uint32 yaw = r_u16(object + 66);
                        uint32 vx0 = r_u32(object + 128);
                        uint32 vz0 = r_u32(object + 136);
                        w_u16(object + 66, yaw + 16);
                        w_u32(object + 128, 0 - vx0);
                        w_u32(object + 136, 0 - vz0);
                    }
                    sub_8001D708(object);
                    component = r_s16(object + 20);
                    velocity = r_u32(object + 128);
                    desired = component * 3051 / 4096;
                    error = (uint32)desired - velocity;
                    adjustment = casino_clamp(error / 16, -64, 64);
                    component = r_s16(object + 32);
                    velocity = r_u32(object + 128);
                    w_u32(object + 128, velocity + adjustment);
                    velocity = r_u32(object + 136);
                    desired = component * 3051 / 4096;
                    error = (uint32)desired - velocity;
                    adjustment = casino_clamp(error / 16, -64, 64);
                    x = r_u32(object + 72);
                    velocity = r_u32(object + 136);
                    z = r_u32(object + 80);
                    w_u32(object + 136, velocity + adjustment);
                    ground = sub_80025400(x, z);
                    coordinate = r_u32(object + 76);
                    error = ground - (coordinate + 409600);
                    desired = error / 16;
                    if (desired < -762)
                        desired = -762;
                    velocity = r_u32(object + 132);
                    error = (uint32)desired - velocity;
                    adjustment = casino_clamp(error, -64, 64);
                    velocity = r_u32(object + 132);
                    w_u32(object + 132, velocity + adjustment);
                }
                break;
            case 0x1100:
                {
                    uint32 ground;
                    uint32 other;
                    uint32 coordinate;
                    uint32 yaw;
                    uint32 other_yaw;
                    sint32 turn;
                    sint32 error;
                    sint32 height;
                    uint32 velocity;
                    uint32 previous;
                    sint32 adjustment;
                    sint32 desired;
                    x = r_u32(object + 72);
                    z = r_u32(object + 80);
                    ground = sub_80025400(x, z);
                    other = r_u32(object + 140);
                    coordinate = r_u32(object + 76);
                    yaw = r_u16(object + 66);
                    other_yaw = r_u16(other + 66);
                    turn = r_s16(object + 168);
                    height = ground - (coordinate + 20480);
                    error = (uint32)casino_angle12(other_yaw - yaw) - (uint32)turn;
                    adjustment = casino_clamp(error, -8, 8);
                    yaw = r_u16(object + 168);
                    turn = (sint16)(yaw + adjustment);
                    w_u16(object + 168, turn);
                    velocity = r_u32(object + 128);
                    yaw = r_u16(object + 66);
                    previous = 0 - velocity;
                    w_u16(object + 66, yaw + (uint32)(turn / 64));
                    adjustment = casino_clamp((sint32)previous / 16, -64, 64);
                    previous = r_u32(object + 136);
                    velocity = r_u32(object + 128);
                    previous = 0 - previous;
                    w_u32(object + 128, velocity + adjustment);
                    adjustment = casino_clamp((sint32)previous / 16, -64, 64);
                    velocity = r_u32(object + 136);
                    w_u32(object + 136, velocity + adjustment);
                    desired = height / 16;
                    if (desired > 762)
                        desired = 762;
                    velocity = r_u32(object + 132);
                    error = (uint32)desired - velocity;
                    adjustment = casino_clamp(error, -64, 64);
                    velocity = r_u32(object + 132);
                    w_u32(object + 132, velocity + adjustment);
                    sub_8001D708(object);
                    if (height < 409 && r_s16(object + 168) < 64) {
                        uint32 voice;
                        uint32 table;
                        w_u8(object + 8, 3);
                        w_u16(object + 170, 900);
                        voice = sub_8004410C();
                        table = r_u32(0x800658FC);
                        sub_8004483C(voice, table, 20, object + 72);
                    }
                }
                break;
            case 0x12D0:
                {
                    sint16 timer = r_u16(object + 170) - 1;
                    w_u16(object + 170, timer);
                    if (timer == -1) {
                        w_u16(object + 170, 0);
                        w_u8(object + 8, 0);
                    }
                }
                break;
            case 0x12FC:
                {
                    sint32 pitch;
                    uint32 raw;
                    sint32 component;
                    uint32 velocity;
                    sint32 desired;
                    sint32 error;
                    sint32 adjustment;
                    uint32 ground;
                    uint32 coordinate;
                    if (casino_outside_bounds(object)) {
                        w_u32(object + 136, 0);
                        w_u32(object + 128, 0);
                    }
                    pitch = r_s16(object + 64);
                    raw = r_u16(object + 64);
                    if (pitch >= -511)
                        w_u16(object + 64, raw - 4);
                    sub_8001D708(object);
                    component = r_s16(object + 20);
                    velocity = r_u32(object + 128);
                    desired = component * 3051 / 4096;
                    error = (uint32)desired - velocity;
                    adjustment = casino_clamp(error / 16, -64, 64);
                    component = r_s16(object + 26);
                    velocity = r_u32(object + 128);
                    w_u32(object + 128, velocity + adjustment);
                    velocity = r_u32(object + 132);
                    desired = component * 3051 / 4096;
                    error = (uint32)desired - velocity;
                    adjustment = casino_clamp(error / 16, -64, 64);
                    component = r_s16(object + 32);
                    velocity = r_u32(object + 132);
                    w_u32(object + 132, velocity + adjustment);
                    velocity = r_u32(object + 136);
                    desired = component * 3051 / 4096;
                    error = (uint32)desired - velocity;
                    adjustment = casino_clamp(error / 16, -64, 64);
                    x = r_u32(object + 72);
                    velocity = r_u32(object + 136);
                    z = r_u32(object + 80);
                    w_u32(object + 136, velocity + adjustment);
                    ground = sub_80025400(x, z);
                    coordinate = r_u32(object + 76);
                    if ((sint32)ground < (sint32)coordinate && (r_u32(object) & 0x8000) == 0) {
                        sub_8003FC50(object);
                        w_u8(object + 8, 5);
                    }
                }
                break;
            case 0x158C:
                if ((r_u32(object) & 0x8000) == 0) {
                    sint32 voice = r_s8(object + 5);
                    sub_800441C8(voice, 0);
                    w_u8(object + 5, 0);
                    sub_800205F8(object);
                }
                break;
            case 0x15B8:
                break;
            default:
                abort();
            }
        }
animate:
        if (value != 0) {
            uint32 node = r_u32(object + 56);
            uint32 spin = value << 8;
            uint32 volume;
            sint32 voice;
            while (node != 0) {
                sint32 kind = r_s16(node + 6);
                if (kind == 0) {
                    uint32 yaw = r_u16(node + 68);
                    w_u16(node + 68, yaw + spin);
                    sub_8001D708(node);
                } else if (kind == 1) {
                    sint32 state = r_s8(object + 8);
                    sint32 pitch = r_s16(node + 64);
                    uint32 raw = r_u16(node + 64);
                    if (state == 3) {
                        if (pitch < 853) {
                            w_u16(node + 64, raw + 32);
                            sub_8001D708(node);
                        }
                    } else if (pitch != 0) {
                        w_u16(node + 64, raw - 32);
                        sub_8001D708(node);
                    }
                }
                node = r_u32(node + 52);
            }
            volume = sub_800449BC(object + 72);
            voice = r_s8(object + 5);
            sub_80044574(voice, volume, volume);
        }
        return 0;
    case 0x1674:
        {
            uint32 flags = r_u32(object);
            w_u32(object, flags & 0xFFFFFFDF);
        }
        return 0;
    case 0x1688:
        {
            uint32 other = r_u32(value);
            uint32 kind = r_u8(other + 4);
            sint32 state;
            if (kind == 2 && r_s16(other + 6) < 0) {
                state = r_s8(object + 8);
                if (state != 3)
                    goto collision_state;
                {
                    uint32 heading = sub_80016C88(other + 16);
                    uint32 yaw = r_u16(object + 66);
                    sint32 difference = (sint32)((heading - yaw) << 20) >> 16;
                    if (difference < 0)
                        difference = -difference;
                    if (difference < 4096) {
                        uint32 camera = r_u32(other + 224);
                        uint32 flags;
                        uint32 source;
                        uint32 destination;
                        uint32 velocity_z;
                        sint32 voice;
                        uint32 table;
                        w_u32(object + 144, other);
                        flags = r_u32(other);
                        w_u32(other + 100, module + 0x6D4);
                        w_u32(other + 120, object);
                        w_u32(other, (flags | 0x1000020) & 0xFFFFFFF7);
                        source = r_u32(object + 72);
                        destination = r_u32(other + 36);
                        w_u32(other + 128, (source - destination) << 2);
                        source = r_u32(object + 76);
                        destination = r_u32(other + 40);
                        w_u32(other + 132, (source - destination) << 2);
                        source = r_u32(object + 80);
                        destination = r_u32(other + 44);
                        velocity_z = (source - destination) << 2;
                        w_u32(other + 136, velocity_z);
                        voice = r_s8(other + 5);
                        w_u16(other + 164, 0);
                        sub_80044574(voice, 0, velocity_z);
                        sub_80020890(other, 32);
                        if (camera != 0) {
                            uint32 points = sub_800116F4(48);
                            uint32 x = r_u32(camera + 72);
                            uint32 y = r_u32(camera + 76);
                            uint32 z = r_u32(camera + 80);
                            sint32 component;
                            uint32 coordinate;
                            w_u32(points, x);
                            w_u32(points + 4, y);
                            w_u32(points + 8, z);
                            w_u32(points + 12, 120);
                            component = r_s16(object + 20);
                            coordinate = r_u32(object + 36);
                            w_u32(points + 16, coordinate - (uint32)(component * 100));
                            coordinate = r_u32(object + 40);
                            w_u32(points + 20, coordinate - 204800);
                            component = r_s16(object + 32);
                            coordinate = r_u32(object + 44);
                            w_u32(points + 24, coordinate - (uint32)(component * 100));
                            w_u32(points + 28, 0);
                            sub_8003DBB0(camera, points);
                            w_u32(camera + 148, 1024000);
                            w_u16(object + 170, 0);
                            w_u8(object + 8, 0);
                        }
                        source = sub_8004410C();
                        destination = r_u32(object + 88);
                        table = r_u32(destination + 8);
                        sub_8004483C(source, table, 0, object + 72);
                        return 0;
                    }
                }
            }
            state = r_s8(object + 8);
collision_state:
            if (state < 4) {
                kind = r_u8(other + 4);
                if (kind == 7) {
                    uint32 damage = r_u16(other + 12);
                    if (sub_80022320(object, damage) != 0) {
                        w_u8(object + 8, 4);
                        sub_80100BD0(module, object, 0x8000);
                        sub_80100BD0(module, object, 0x8001);
                    }
                } else if (kind != 3) {
                    sint32 nx;
                    sint32 ny;
                    sint32 nz;
                    uint32 vx;
                    uint32 vy;
                    uint32 vz;
                    uint32 dot;
                    sint32 impact;
                    sint32 product;
                    uint32 voice;
                    uint32 table;
                    sub_8001F5A0(object, value);
                    nx = r_s16(value + 32);
                    vx = r_u32(object + 128);
                    ny = r_s16(value + 34);
                    vy = r_u32(object + 132);
                    nz = r_s16(value + 36);
                    vz = r_u32(object + 136);
                    dot = vx * (uint32)nx + vy * (uint32)ny + vz * (uint32)nz;
                    impact = (sint32)dot / 2048;
                    if (impact >= 0)
                        return 0;
                    product = (uint32)impact * (uint32)nx;
                    w_u32(object + 128, vx - (uint32)(product / 4096));
                    ny = r_s16(value + 34);
                    product = (uint32)impact * (uint32)ny;
                    vy = r_u32(object + 132);
                    w_u32(object + 132, vy - (uint32)(product / 4096));
                    nz = r_s16(value + 36);
                    product = (uint32)impact * (uint32)nz;
                    vz = r_u32(object + 136);
                    w_u32(object + 136, vz - (uint32)(product / 4096));
                    voice = sub_8004410C();
                    table = r_u32(0x800658FC);
                    sub_8004483C(voice, table, 7, object + 72);
                }
            } else if (state < 5) {
                kind = r_u8(other + 4);
                if (kind == 0 && (r_u32(object) & 0x8000) == 0) {
                    sub_8003FC50(object);
                    w_u8(object + 8, 5);
                }
            }
        }
        return 0;
    case 0x1A14:
        return 172;
    case 0x1A1C:
        {
            uint32 bounds;
            uint32 voice;
            uint32 asset;
            uint32 table;
            w_u32(object, 132);
            bounds = sub_8001FD9C(0);
            w_u32(object + 164, bounds + 12);
            voice = sub_8004410C();
            asset = r_u32(object + 88);
            w_u8(object + 5, voice);
            table = r_u32(asset + 8);
            sub_800443C8((sint8)voice, table, 4, 0, voice << 24);
        }
        return 0;
    case 0x1A60:
        {
            sint32 voice;
            sub_80042F5C(object + 148);
            voice = r_s8(object + 5);
            /* the stop result and its input v0 carrier are unobserved */
            sub_800441C8(voice, 0);
        }
        return 0;
    case 0x1A74:
        return 0;
    default:
        abort();
    }
}
