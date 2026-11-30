#include "batch.h"

uint32 sub_8002B98C(uint32 object, uint32 mode, uint32 value, uint32 incoming_sp)
{
    uint32 model, slot, part, detached, index, flags, effect, voice, table, contact;
    uint32 x, y, z, count;
    sint32 identifier;
    uint16 timer;
    FUNCTION_MARKER(0x8002B98C, "SLUS_005.10");
    if (mode == 0) {
        if ((r_u32(object) & 0x8000) != 0) {
            if (r_u8(object + 208) == 12)
                sub_80030C08(object);
            else
                sub_8002F998(object, incoming_sp - 0x30, 0x8002BA20);
            return 0;
        }
        model = r_u32(object + 92);
        sub_8001787C(object, model + 4);
        x = r_u32(object + 36);
        y = r_u32(object + 40);
        z = r_u32(object + 44);
        w_u32(object + 72, x);
        w_u32(object + 76, y);
        w_u32(object + 80, z);
        count = r_u16(object + 190);
        identifier = r_s16(object + 6);
        timer = count + 1;
        w_u16(object + 190, timer);
        if (identifier >= 0 && timer == 540) {
            voice = sub_8004410C();
            table = r_u32(0x800658FC);
            sub_800447E8(voice, table, 57, object + 36);
            sub_8003FD24(object + 36, 0);
            sub_800205F8(object);
            return 0xFFFFFFFF;
        }
        return 0;
    }
    if (mode == 2) {
        model = r_u32(object + 92);
        for (slot = 4; slot < 12; ++slot) {
            part = r_u32(object + 236 + slot * 4);
            if (part != 0) {
                detached = sub_8003FF28(part);
                if (slot >= 9 && r_u16(detached + 12) != 0 && r_s8(detached + 8) != 6)
                    w_u32(detached + 100, 0x8003CB64);
            }
        }
        for (slot = 12; slot != 0;) {
            --slot;
            w_u32(object + 236 + slot * 4, 0);
        }
        index = sub_8003FBC8(object);
        if (index != 0) {
            part = r_u32(object + 88);
            sub_8003F89C(object, part, index, 0);
        }
        flags = r_u32(object);
        w_u32(object + 92, model);
        w_u32(object, flags & 0xFFFF7FDF);
        part = r_u32(0x800737D8);
        effect = sub_80040A80(part, 18, 0x80065710);
        w_u32(effect, r_u32(effect) | 0x20000);
        sub_8001D544(object, effect);
        sub_80020744(effect);
        sub_800207C4(effect);
        sub_80020890(effect, 480);
        return 0;
    }
    if (mode == 3) {
        contact = sub_8001F5A0(object, value);
        sub_80017BA8(object, contact);
    }
    return 0;
}

uint32 sub_8002C018(uint32 object)
{
    uint32 child, result, asset, box, lower, upper, sum, difference, flags, voice, table, volume;
    FUNCTION_MARKER(0x8002C018, "SLUS_005.10");
    if ((r_u32(object) & 0x20000) != 0) {
        result = 0x80070000;
        child = r_u32(object + 56);
        while (child != 0) {
            result = r_u16(child + 10);
            if (result == 38) {
                asset = r_u32(child + 88);
                result = r_u32(0x800737DC);
                if (asset == result)
                    return sub_8001AC08(child);
            }
            child = r_u32(child + 52);
        }
        return result;
    }
    asset = r_u32(0x800737DC);
    box = r_u32(object + 92);
    child = sub_8001AC44(asset, 38, 128, 8);
    w_u32(child + 100, 0x8002BFB8);
    lower = r_u32(box + 4);
    upper = r_u32(box + 16);
    sum = lower + upper;
    w_u32(child + 36, (sint32)sum / 2);
    w_u32(child + 40, r_u32(box + 20));
    lower = r_u32(box + 12);
    upper = r_u32(box + 24);
    w_u16(child + 30, 0);
    w_u16(child + 28, 0);
    w_u16(child + 26, 0);
    w_u16(child + 22, 0);
    w_u16(child + 20, 0);
    w_u16(child + 18, 0);
    sum = lower + upper;
    w_u32(child + 44, (sint32)sum / 2);
    upper = r_u32(box + 16);
    lower = r_u32(box + 4);
    difference = upper - lower;
    w_u16(child + 16, (sint32)difference / 8);
    upper = r_u32(box + 20);
    lower = r_u32(box + 8);
    difference = upper - lower;
    w_u16(child + 24, (sint32)difference / 4);
    upper = r_u32(box + 24);
    lower = r_u32(box + 12);
    difference = upper - lower;
    w_u16(child + 32, (sint32)difference / 8);
    sub_8001D544(object, child);
    flags = r_u32(object) | 0x20000;
    w_u32(object, flags);
    if ((flags & 4) == 0)
        sub_800207C4(child);
    voice = sub_8004410C();
    table = r_u32(0x800658FC);
    volume = sub_800446DC(object + 36);
    sub_80044484(voice, table, 45, volume);
    return voice != 0 ? 0x800A2FF0 : volume;
}
