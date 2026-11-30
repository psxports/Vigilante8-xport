#include "batch.h"

uint32 sub_80100540(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    uint32 changed;
    FUNCTION_MARKER(0x00000540, "OILFIELD.DLL");
    if (mode == 2)
    {
        uint32 child = sub_8010047C(module, object);
        uint32 voice;
        uint32 table;
        sub_80020890(child, 60);
        sub_80020890(object, 240);
        voice = sub_8004410C();
        table = r_u32(0x800658FC);
        sub_8004483C(voice, table, 59, child + 36);
        return 0;
    }
    if (mode == 1)
    {
        uint32 descriptor = sub_8001B038(object, 0x8000);
        uint32 child;
        w_u32(object + 112, descriptor);
        child = sub_8010047C(module, object);
        w_u32(object + 116, child);
        return 0;
    }
    if (mode == 3)
        changed = sub_8002239C(object, value);
    else if (mode == 8)
        changed = sub_80022320(object, value);
    else
        return 0;
    if (changed != 0)
    {
        uint32 child = r_u32(object + 116);
        if (child != 0)
        {
            sub_80020890(child, 0);
            sub_80020890(object, 240);
            w_u32(object + 116, 0);
        }
    }
    return 0;
}

uint32 sub_80100668(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    FUNCTION_MARKER(0x00000668, "OILFIELD.DLL");
    if (mode == 0)
    {
        uint16 timer = r_u16(object + 128) - 1;
        uint32 child;
        w_u16(object + 128, timer);
        if (timer == 0xFFFF)
        {
            child = sub_80040378(r_u32(object + 152));
            if (child != 0)
            {
                uint32 random = sub_80017160();
                uint32 flags = r_u32(child);
                uint32 phase = 0x800607B4 + (random & 0xFFF) * 4;
                sint32 sine;
                sint32 cosine;
                uint32 speed;
                uint32 base;
                w_u32(child, flags | 0x410);
                sine = r_s16(phase);
                speed = r_u32(object + 132);
                w_u32(child + 136, (sint32)(speed * (uint32)sine) / 4096);
                cosine = r_s16(phase + 2);
                speed = r_u32(object + 132);
                w_u32(child + 144, (sint32)(speed * (uint32)cosine) / 4096);
                random = sub_80017160();
                base = r_u32(object + 136);
                w_u32(child + 44, 0);
                w_u32(child + 40, 0);
                w_u32(child + 36, 0);
                w_u32(child + 100, 0x80040470);
                w_u32(child + 140, base + ((sint32)(random * base) >> 15));
                sub_8001D4F0(object, child);
            }
            w_u16(object + 128, r_u16(object + 130));
        }
        child = r_u32(object + 56);
        if (child == 0)
        {
            sub_800205F8(object);
            return 0xFFFFFFFF;
        }
        do
        {
            uint32 x = r_u32(child + 36);
            uint32 vx = r_u32(child + 136);
            uint32 y = r_u32(child + 40);
            uint32 vy = r_u32(child + 140);
            uint32 z = r_u32(child + 44);
            uint32 vz = r_u32(child + 144);
            w_u32(child + 36, x + vx);
            w_u32(child + 40, y + vy);
            w_u32(child + 44, z + vz);
            child = r_u32(child + 52);
        } while (child != 0);
    }
    else if (mode == 3)
    {
        uint32 other = r_u32(value);
        if (r_u8(other + 4) == 2)
        {
            sub_800176F8(other, module + 0x90, object + 72);
            sub_8002C3AC(other);
        }
    }
    else if (mode == 2)
    {
        w_u16(object + 128, 0xFFFF);
    }
    return 0;
}

uint32 sub_80100870(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    uint32 changed;
    FUNCTION_MARKER(0x00000870, "OILFIELD.DLL");
    if (mode == 2)
    {
        uint32 child = sub_8001D470(156);
        uint32 a = r_u32(object + 16);
        uint32 b = r_u32(object + 20);
        uint32 c = r_u32(object + 24);
        uint32 d = r_u32(object + 28);
        uint32 x;
        uint32 z;
        uint32 height;
        uint32 flags;
        uint32 voice;
        uint32 table;
        w_u32(child + 16, a);
        w_u32(child + 20, b);
        w_u32(child + 24, c);
        w_u32(child + 28, d);
        a = r_u32(object + 32);
        b = r_u32(object + 36);
        c = r_u32(object + 40);
        d = r_u32(object + 44);
        w_u32(child + 32, a);
        w_u32(child + 36, b);
        w_u32(child + 40, c);
        w_u32(child + 44, d);
        x = r_u32(child + 36);
        z = r_u32(child + 44);
        height = sub_80025400(x, z);
        flags = r_u32(child);
        w_u32(child + 40, height);
        w_u32(child + 100, module + 0x668);
        w_u32(child + 84, 0x40000);
        w_u8(child + 4, 7);
        w_u16(child + 12, 10);
        w_u32(child + 92, module + 0xA8);
        w_u32(child + 152, module + 0x1148);
        w_u16(child + 130, 4);
        w_u32(child + 132, 512);
        w_u32(child, flags | 0x184);
        w_u32(child + 136, 0xFFFFFA00);
        w_u32(child + 140, 0);
        sub_800202F4(child);
        sub_80020890(child, 60);
        sub_80020890(object, 900);
        voice = sub_8004410C();
        table = r_u32(0x800658FC);
        sub_8004483C(voice, table, 59, child + 36);
        return 0;
    }
    if (mode == 3)
        changed = sub_8002239C(object, value);
    else if (mode == 8)
        changed = sub_80022320(object, value);
    else
        return 0;
    if (changed != 0 && (r_u32(object) & 1) == 0)
    {
        sub_80020890(object, 240);
        w_u32(object + 116, 0);
    }
    return 0;
}

uint32 sub_80100A30(uint32 object, uint32 mode, uint32 value)
{
    FUNCTION_MARKER(0x00000A30, "OILFIELD.DLL");
    if (mode == 0)
    {
        sint32 point[3];
        SVECTOR normal;
        sint32 ground;
        uint32 y;
        uint32 radius;
        point[0] = r_u32(object + 36);
        y = r_u32(object + 40);
        radius = r_u32(object + 84);
        point[1] = y + radius;
        point[2] = r_u32(object + 44);
        ground = sub_8001D748(object, point, &normal.vx, NULL);
        if (ground < (sint32)((uint32)point[1] + 2048))
        {
            sint32 nx = normal.vx;
            uint32 vx = r_u32(object + 128);
            sint32 ny = normal.vy;
            uint32 vy = r_u32(object + 132);
            sint32 nz = normal.vz;
            uint32 vz = r_u32(object + 136);
            sint32 impact = (sint32)(vx * (uint32)nx + vy * (uint32)ny + vz * (uint32)nz) / 2048;
            uint32 scale;
            sint32 spin_x;
            sint32 spin_z;
            if (impact < 0)
            {
                sint32 correction = (sint32)((uint32)impact * (uint32)nx) / 4096;
                w_u32(object + 128, vx - correction);
                correction = (sint32)((uint32)impact * (uint32)normal.vy) / 4096;
                vy = r_u32(object + 132);
                w_u32(object + 132, (sint32)(vy - correction) / 2);
                correction = (sint32)((uint32)impact * (uint32)normal.vz) / 4096;
                vz = r_u32(object + 136);
                scale = r_u32(object + 84);
                w_u32(object + 136, vz - correction);
                w_u32(object + 40, (uint32)ground - scale);
            }
            else
            {
                w_u32(object + 128, vx + nx * 90 / 4096);
                nz = normal.vz;
                vz = r_u32(object + 136);
                w_u32(object + 136, vz + nz * 90 / 4096);
            }
            vz = r_u32(object + 136);
            scale = r_u16(object + 148);
            spin_x = (sint32)((0 - vz) * scale) / 4096;
            vx = r_u32(object + 128);
            spin_z = (sint32)(vx * scale) / 4096;
            w_u16(object + 140, spin_x);
            w_u16(object + 144, spin_z);
        }
        else
        {
            w_u32(object + 132, r_u32(object + 132) + 90);
        }
        sub_800172B4(object + 16, object + 16, object + 140);
        {
            uint32 x = r_u32(object + 36);
            uint32 vx = r_u32(object + 128);
            uint32 y = r_u32(object + 40);
            uint32 vy = r_u32(object + 132);
            uint32 z = r_u32(object + 44);
            uint32 vz = r_u32(object + 136);
            uint32 phase = r_u8(object + 9);
            uint32 clock = r_u32(0x80065310);
            w_u32(object + 36, x + vx);
            w_u32(object + 40, y + vy);
            w_u32(object + 44, z + vz);
            if (((clock - phase) & 15) == 0)
                normalize_guest_matrix(object + 16, object + 16);
        }
    }
    else if (mode == 3)
    {
        uint32 other = r_u32(value);
        uint32 type = r_u8(other + 4);
        if (type == 7)
        {
            if (sub_80022320(object, r_u16(other + 12)) == 0)
                return 0;
        }
        else if (type == 2)
        {
            sint32 force[3];
            uint32 other_position = r_u32(other + 36);
            uint32 position = r_u32(object + 36);
            force[0] = (other_position - position) << 3;
            other_position = r_u32(other + 40);
            position = r_u32(object + 40);
            force[1] = (other_position - position) << 3;
            other_position = r_u32(other + 44);
            position = r_u32(object + 44);
            force[2] = (other_position - position) << 3;
            (void)force;
            sub_8003FC50(object);
        }
        else
        {
            sint32 nx;
            uint32 vx;
            sint32 ny;
            uint32 vy;
            sint32 nz;
            uint32 vz;
            sint32 impact;
            sub_8001F5A0(object, value);
            nx = r_s16(value + 32);
            vx = r_u32(object + 128);
            ny = r_s16(value + 34);
            vy = r_u32(object + 132);
            nz = r_s16(value + 36);
            vz = r_u32(object + 136);
            impact = (sint32)(vx * (uint32)nx + vy * (uint32)ny + vz * (uint32)nz) / 2048;
            if (impact < 0)
            {
                sint32 correction = (sint32)((uint32)impact * (uint32)nx) / 4096;
                w_u32(object + 128, vx - correction);
                ny = r_s16(value + 34);
                correction = (sint32)((uint32)impact * (uint32)ny) / 4096;
                vy = r_u32(object + 132);
                w_u32(object + 132, vy - correction);
                nz = r_s16(value + 36);
                correction = (sint32)((uint32)impact * (uint32)nz) / 4096;
                vz = r_u32(object + 136);
                w_u32(object + 136, vz - correction);
            }
            return 0;
        }
        sub_800205F8(object);
        return 0xFFFFFFFF;
    }
    return 0;
}

uint32 sub_80100E78(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    uint32 changed;
    FUNCTION_MARKER(0x00000E78, "OILFIELD.DLL");
    if (mode == 1)
    {
        uint32 node = r_u32(object + 56);
        w_u32(object + 128, r_u16(node + 10));
        return 0;
    }
    if (mode == 6)
        return 132;
    if (mode == 3)
        changed = sub_8002239C(object, value);
    else if (mode == 8)
        changed = sub_80022320(object, value);
    else
        return 0;
    if (changed != 0)
    {
        uint32 asset = r_u32(object + 88);
        uint16 kind = r_u16(object + 128);
        uint32 child = sub_8001AC44(asset, kind, 152, 8);
        uint32 owner = r_u32(object + 88);
        uint32 index = r_u32(object + 128);
        uint32 table = r_u32(owner);
        uint32 radius;
        uint16 health;
        uint32 flags;
        sint32 denominator;
        uint32 spin;
        sub_8001D68C(child + 16, object, table + index * 28 + 28);
        sub_8001DC1C(child);
        radius = r_u32(child + 84);
        w_u32(child + 84, (sint32)(radius * 3072) / 4096);
        w_u16(child + 6, 1000);
        health = r_u16(object + 14);
        radius = r_u32(child + 84);
        w_u32(child + 100, module + 0xA30);
        w_u32(child + 132, 0xFFFFF415);
        flags = r_u32(child);
        w_u16(child + 12, health);
        w_u32(child, flags | 0x88);
        denominator = (sint32)(radius * 12867) / 4096;
        spin = denominator != 0 ? 16777216 / denominator : 0xFFFFFFFF;
        w_u16(child + 148, spin);
        sub_8003E76C(child, object);
        sub_800202F4(child);
        w_u32(object + 100, 0x800223DC);
        return 0x800223DC;
    }
    return 0;
}

uint32 sub_80101028(uint32 object, uint32 mode, uint32 value)
{
    uint32 changed;
    FUNCTION_MARKER(0x00001028, "OILFIELD.DLL");
    if (mode == 3)
        changed = sub_8002239C(object, value);
    else if (mode == 8)
        changed = sub_80022320(object, value);
    else
        return 0;
    if (changed != 0)
    {
        PSX_RECT rectangle;
        uint32 node;
        uint32 next;
        rectangle.x = r_s32(object + 72) / 65536;
        rectangle.y = r_s32(object + 80) / 65536;
        rectangle.w = 1;
        rectangle.h = 1;
        sub_80024718(&rectangle, 0x8F80);
        node = r_u32(0x80065A50);
        next = r_u32(node);
        while (next != 0)
        {
            uint32 candidate = r_u32(node + 8);
            sint32 identity = r_s16(object + 6);
            sint32 candidate_identity = r_s16(candidate + 6);
            if (candidate_identity == identity)
                w_u32(candidate, r_u32(candidate) & 0xFFFFFFFD);
            node = next;
            next = r_u32(next);
        }
    }
    return 0;
}
