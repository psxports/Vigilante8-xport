#include "batch.h"
#include <stdlib.h>

static uint32 sand_height_cell(uint32 x, uint32 z)
{
    uint32 block = r_u32(0x800911A0 + ((z >> 6) << 2) + ((x >> 6) << 7));
    return block + ((x & 63) << 7) + ((z & 63) << 1);
}

uint32 sub_80029C64(uint32 x, uint32 z)
{
    uint32 block;
    uint32 kind;
    FUNCTION_MARKER(0x80029C64, "SLUS_005.10");
    block = r_u32(0x800911A0 + ((z >> 6) << 2) + ((x >> 6) << 7));
    kind = r_u8(block + (z & 63) + ((x & 63) << 6) + 0x2000);
    return 0x8008F020 + (kind << 5);
}

uint32 sub_80029DA4(uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x80029DA4, "SLUS_005.10");
    return r_u16(sand_height_cell(x, z)) & 0x7FF;
}

uint32 sub_801000F4(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    uint32 target;
    FUNCTION_MARKER(0x000000F4, "SANDFACT.DLL");
    if (mode - 1 >= 17)
        return 0;
    target = r_u32(module + 0x48 + (mode - 1) * 4);
    switch (target - module) {
    case 0x150:
        {
            uint32 bounds = sub_8001FD9C(1);
            uint32 width = r_s16(bounds + 16);
            uint32 height = r_s16(bounds + 18);
            uint32 saved = sub_800116F4((width * height) << 1);
            sint32 maximum = 0;
            uint32 row = 0;
            sint32 limit = r_s16(bounds + 18);
            if (limit > 0) {
                do {
                    uint32 column = 0;
                    limit = r_s16(bounds + 16);
                    if (limit > 0) {
                        do {
                            uint32 left = r_s16(bounds + 12);
                            uint32 top = r_s16(bounds + 14);
                            uint32 material = sub_80029C64(left + column, top + row);
                            uint32 height_value = 0;
                            if (r_s16(material + 22) != 0) {
                                left = r_s16(bounds + 12);
                                top = r_s16(bounds + 14);
                                height_value = r_u16(sand_height_cell(left + column, top + row)) & 0x7FF;
                                if (maximum < (sint32)height_value)
                                    maximum = height_value;
                            }
                            width = r_s16(bounds + 16);
                            w_u16(saved + ((column + row * width) << 1), height_value);
                            limit = r_s16(bounds + 16);
                            ++column;
                        } while ((sint32)column < limit);
                    }
                    limit = r_s16(bounds + 18);
                    ++row;
                } while ((sint32)row < limit);
            }
            row = 0;
            limit = r_s16(bounds + 18);
            if (limit > 0) {
                do {
                    uint32 column = 0;
                    sint32 column_limit = r_s16(bounds + 16);
                    uint32 width_bits = r_u16(bounds + 16);
                    if (column_limit > 0) {
                        do {
                            width = (sint16)width_bits;
                            if (r_u16(saved + ((column + row * width) << 1)) != 0) {
                                uint32 left = r_s16(bounds + 12);
                                uint32 top = r_s16(bounds + 14);
                                uint32 cell = sand_height_cell(left + column, top + row);
                                uint32 old_height = r_u16(cell);
                                sint32 difference = maximum - (sint32)(old_height & 0x7FF);
                                uint32 adjusted = maximum - difference / 5;
                                w_u16(cell, adjusted | (old_height & 0xF800));
                            }
                            column_limit = r_s16(bounds + 16);
                            ++column;
                            width_bits = r_u16(bounds + 16);
                        } while ((sint32)column < column_limit);
                    }
                    limit = r_s16(bounds + 18);
                    ++row;
                } while ((sint32)row < limit);
            }
            w_u32(object + 128, saved);
            w_u32(object + 132, maximum);
            {
                uint32 source = sub_8001FFD4(0x80065A50, 256);
                uint32 active = sub_8003D080(0x7F000000, source, source);
                w_u32(0x80065A10, active != 0);
            }
        }
    case 0x3C4:
        {
            uint32 bounds = sub_8001FD9C(1);
            sint32 limit = r_s16(bounds + 18);
            uint32 saved = r_u32(object + 128);
            uint32 row = 0;
            if (limit > 0) {
                do {
                    uint32 column = 0;
                    sint32 column_limit = r_s16(bounds + 16);
                    uint32 width_bits = r_u16(bounds + 16);
                    if (column_limit > 0) {
                        do {
                            uint32 width = (sint16)width_bits;
                            uint32 height = r_u16(saved + ((column + row * width) << 1));
                            if (height != 0) {
                                uint32 left = r_s16(bounds + 12);
                                uint32 top = r_s16(bounds + 14);
                                uint32 cell = sand_height_cell(left + column, top + row);
                                uint32 current = r_u16(cell);
                                if (height < (current & 0x7FF))
                                    w_u16(cell, current - 1);
                            }
                            column_limit = r_s16(bounds + 16);
                            ++column;
                            width_bits = r_u16(bounds + 16);
                        } while ((sint32)column < column_limit);
                    }
                    limit = r_s16(bounds + 18);
                    ++row;
                } while ((sint32)row < limit);
            }
            {
                uint32 flags = r_u32(object);
                uint32 phase = r_u8(object + 8);
                w_u32(object, flags | 0x10000);
                w_u8(object + 8, phase - 1);
                if ((phase & 3) == 0)
                    sub_80023D00();
            }
            sub_80020890(object, 60);
            return 0;
        }
    case 0x4F0:
        {
            if (value != 0 && r_u8(object + 4) == 7) {
                uint32 controller = r_u32(0x800659FC);
                if ((r_u32(controller) & 0x10000) != 0) {
                    uint32 x = r_u32(object + 36);
                    uint32 z = r_u32(object + 44);
                    uint32 zone = sub_8001FD08(x, z);
                    uint32 material;
                    uint32 child;
                    uint32 random;
                    uint32 voice;
                    uint32 asset;
                    uint32 table;
                    uint32 flags;
                    sint32 maximum = 0;
                    uint32 row;
                    uint32 end;
                    uint32 changed = 0;
                    if (zone == 0)
                        return 0;
                    material = sub_800255F4(x, z);
                    if (r_s16(material + 22) == 0)
                        return 0;
                    child = sub_8001AC44(r_u32(0x800737E8), 146, 128, 8);
                    w_u8(child + 4, 1);
                    w_u32(child, 52);
                    random = sub_80017160();
                    w_u32(child + 72, x + ((sint32)(random << 16) >> 15) - 0x8000);
                    random = sub_80017160();
                    x = r_u32(child + 72);
                    z += ((sint32)(random << 16) >> 15) - 0x8000;
                    w_u32(child + 80, z);
                    w_u32(child + 76, sub_80025400(x, z));
                    w_u32(child + 100, 0x8003E80C);
                    sub_8002036C(child, 0xFFFF8000);
                    voice = sub_8004410C();
                    asset = r_u32(child + 88);
                    table = r_u32(asset + 8);
                    sub_8004483C(voice, table, 3, child + 72);
                    flags = r_u32(object);
                    w_u32(object, flags & 0xFFFEFFFF);
                    row = r_s16(zone + 14);
                    end = row + r_s16(zone + 18);
                    if (row < end) {
                        do {
                            uint32 column = r_s16(zone + 12);
                            end = column + r_s16(zone + 16);
                            if (column < end) {
                                do {
                                    uint32 left;
                                    uint32 width;
                                    sint32 height = sub_80029DA4(column, row);
                                    if (height < maximum)
                                        height = maximum;
                                    left = r_s16(zone + 12);
                                    width = r_s16(zone + 16);
                                    ++column;
                                    end = left + width;
                                    maximum = height;
                                } while (column < end);
                            }
                            {
                                uint32 top = r_s16(zone + 14);
                                uint32 height = r_s16(zone + 18);
                                ++row;
                                end = top + height;
                            }
                        } while (row < end);
                        row = r_s16(zone + 14);
                    }
                    end = row + r_s16(zone + 18);
                    if (row < end) {
                        do {
                            uint32 column = r_s16(zone + 12);
                            end = column + r_s16(zone + 16);
                            if (column < end) {
                                uint32 block_row = (row >> 6) << 2;
                                uint32 local_row = (row & 63) << 1;
                                do {
                                    uint32 material = sub_80029C64(column, row);
                                    if (r_s16(material + 22) != 0) {
                                        uint32 block = r_u32(0x800911A0 + block_row + ((column >> 6) << 7));
                                        uint32 cell = block + ((column & 63) << 7) + local_row;
                                        uint32 height = r_u16(cell);
                                        if (((height + 5) & 0x7FF) < (uint32)maximum) {
                                            changed = 1;
                                            w_u16(cell, height + 5);
                                        }
                                    }
                                    {
                                        uint32 left = r_s16(zone + 12);
                                        uint32 width = r_s16(zone + 16);
                                        ++column;
                                        end = left + width;
                                    }
                                } while (column < end);
                            }
                            {
                                uint32 top = r_s16(zone + 14);
                                uint32 height = r_s16(zone + 18);
                                ++row;
                                end = top + height;
                            }
                        } while (row < end);
                    }
                    if (changed == 0 && r_s16(zone + 10) == 0) {
                        uint32 next;
                        uint32 previous;
                        sub_80024718((const PSX_RECT *)psx_addr(zone + 12, sizeof(PSX_RECT)), 0x8F80);
                        next = r_u32(zone + 4);
                        previous = r_u32(zone);
                        w_u32(previous + 4, next);
                        w_u32(next, previous);
                        sub_80045088(zone);
                    }
                    return 0;
                }
            }
            if (r_u8(object + 4) == 0) {
                uint32 kind = r_u16(object + 6);
                if (kind - 114 < 2) {
                    uint32 zone = sub_8001FD9C(kind);
                    if (zone != 0)
                        sub_80024718((const PSX_RECT *)psx_addr(zone + 12, sizeof(PSX_RECT)), 0);
                }
            }
            sub_80022120(object);
            return 0;
        }
    case 0x810:
        return 136;
    case 0x818:
        sub_80045088(r_u32(object + 128));
        return 0;
    case 0x824:
        return 0;
    default:
        abort();
    }
}

uint32 sub_80100854(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    uint32 target;
    FUNCTION_MARKER(0x00000854, "SANDFACT.DLL");
    if (mode >= 9)
        return 0;
    target = r_u32(module + 0xA0 + mode * 4);
    switch (target - module) {
    case 0x898:
        {
            uint32 child = r_u32(object + 56);
            uint32 matrix;
            uint32 asset;
            sint32 channel;
            uint32 table;
            uint32 phase;
            if (value != 0) {
                uint32 volume;
                matrix = sub_8001D624(child);
                volume = sub_800449BC(matrix + 20);
                channel = r_s8(object + 5);
                sub_80044574(channel, volume, volume);
            }
            if (r_s8(object + 8) != 0) {
                uint32 y = r_u32(child + 40);
                sint32 limit = r_s32(child + 76);
                y -= 915;
                w_u32(child + 40, y);
                if ((sint32)y >= limit)
                    return 0;
            } else {
                uint32 y = r_u32(child + 40) + 915;
                w_u32(child + 40, y);
                if ((sint32)y < -32767)
                    return 0;
            }
            matrix = sub_8001D624(child);
            asset = r_u32(object + 88);
            channel = r_s8(object + 5);
            table = r_u32(asset + 8);
            sub_800447E8(channel, table, 1, matrix + 20);
            w_u8(object + 5, 0);
            sub_80020778(object);
            phase = 1 - r_u8(object + 8);
            w_u8(object + 8, phase);
            if ((phase << 24) != 0)
                sub_80020890(object, 300);
            return 0;
        }
    case 0x968:
        {
            uint32 other = r_u32(value);
            uint32 type = r_u8(other + 4);
            if (type == 2) {
                uint32 child = r_u32(value + 12);
                uint32 current = r_u32(object + 56);
                if (child == current && r_s8(object + 8) == 0 && (r_u32(object) & 0x80) != 0) {
                    uint32 matrix = sub_8001D624(child);
                    uint32 asset = r_u32(object + 88);
                    sint32 channel = r_s8(object + 5);
                    uint32 table = r_u32(asset + 8);
                    sub_800447E8(channel, table, 1, matrix + 20);
                    w_u8(object + 5, 0);
                    sub_80020778(object);
                    w_u8(object + 8, 1);
                    sub_80020890(object, 30);
                    type = r_u8(other + 4);
                }
            }
            if (type != 7)
                return 0;
            value = r_u16(other + 12);
        }
    case 0xA0C:
        if (sub_80022320(object, value) != 0) {
            uint32 flags = r_u32(object) & 0x80;
            uint32 carrier = flags;
            sint32 channel;
            w_u8(object + 8, 0xFF);
            if (flags != 0)
                carrier = sub_80020778(object);
            channel = r_s8(object + 5);
            sub_800441C8(channel, carrier);
            w_u8(object + 5, 0);
        }
        if (r_s8(object + 8) != 0)
            return 0;
        {
            uint8 accumulated = r_u8(object + 9) + value;
            w_u8(object + 9, accumulated);
            if (accumulated < 50)
                return 0;
            w_u8(object + 9, 0);
        }
    case 0xA80:
        if (r_u32(object + 56) != 0 && (r_u32(object) & 0x80) == 0) {
            uint32 channel;
            uint32 child;
            uint32 matrix;
            uint32 asset;
            uint32 table;
            uint32 second;
            sub_80020744(object);
            channel = sub_8004410C();
            child = r_u32(object + 56);
            matrix = sub_8001D624(child);
            asset = r_u32(object + 88);
            table = r_u32(asset + 8);
            sub_800447E8(channel, table, 1, matrix + 20);
            second = sub_8004410C();
            asset = r_u32(object + 88);
            w_u8(object + 5, second);
            table = r_u32(asset + 8);
            sub_800443C8((sint8)second, table, 2, 0, second << 24);
        }
        return 0;
    case 0xB0C:
        sub_800441C8(r_s8(object + 5), target);
        return 0;
    case 0xB18:
        return 0;
    default:
        abort();
    }
}

uint32 sub_80100B34(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    FUNCTION_MARKER(0x00000B34, "SANDFACT.DLL");
    if (mode == 0) {
        uint32 volume = sub_800449BC(object + 72);
        sint32 channel;
        if (volume != 0) {
            channel = r_s8(object + 5);
            sub_80044574(channel, volume, volume);
        } else {
            uint32 carrier;
            sub_80020778(object);
            carrier = sub_80020890(object, 120);
            channel = r_s8(object + 5);
            sub_800441C8(channel, carrier);
            w_u8(object + 5, 0);
        }
        return 0;
    }
    if (mode == 1) {
        sub_80020890(object, r_u8(object + 9) + 120);
        return 0;
    }
    if (mode == 2) {
        uint32 volume = sub_800449BC(object + 72);
        if (volume != 0) {
            uint32 channel;
            uint32 asset;
            uint32 table;
            if (r_s8(object + 5) != 0)
                sub_80015368(module + 0xD0);
            channel = sub_8004410C();
            asset = r_u32(object + 88);
            w_u8(object + 5, channel);
            table = r_u32(asset + 8);
            sub_800443C8((sint8)channel, table, 0, volume, channel << 24);
            sub_80020744(object);
        } else {
            sub_80020890(object, 120);
        }
        return 0;
    }
    return sub_800223DC(object, mode, value);
}

uint32 sub_80100C6C(uint32 object, uint32 mode)
{
    FUNCTION_MARKER(0x00000C6C, "SANDFACT.DLL");
    if (mode == 0) {
        sint32 vx = r_s32(object + 128);
        uint32 x = r_u32(object + 36);
        sint32 vy = r_s32(object + 132);
        uint32 y;
        sint32 vz;
        uint32 z;
        w_u32(object + 36, x + vx / 128);
        y = r_u32(object + 40);
        vz = r_s32(object + 136);
        w_u32(object + 40, y + vy / 128);
        z = r_u32(object + 44);
        w_u32(object + 44, z + vz / 128);
    } else if (mode == 2) {
        uint32 flags = r_u32(object);
        if ((flags & 2) != 0) {
            sint32 nx;
            sint32 ny;
            sint32 nz;
            uint32 attachment;
            uint32 voice;
            uint32 asset;
            uint32 table;
            w_u32(object, flags & 0xFEFFFFFD);
            sub_8001D708(object);
            nx = r_s16(object + 20);
            ny = r_s16(object + 26);
            w_u32(object + 128, nx * 18310 / 32);
            w_u32(object + 132, ny * 18310 / 32);
            nz = r_s16(object + 32);
            w_u32(object + 136, nz * 18310 / 32);
            attachment = r_u32(object + 224);
            if (attachment != 0)
                sub_80020890(attachment, 60);
            sub_80020890(object, 30);
            voice = sub_8004410C();
            asset = r_u32(0x800737E8);
            table = r_u32(asset + 8);
            sub_800447E8(voice, table, 4, object + 36);
        } else {
            w_u32(object, flags & 0xFFFFFFDF);
            sub_80031294(object);
        }
    }
    return 0;
}

uint32 sub_80100E54(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    FUNCTION_MARKER(0x00000E54, "SANDFACT.DLL");
    if (mode == 3) {
        uint32 contact = r_u32(value + 4);
        uint32 other;
        if (r_u16(contact) == 1 && r_u16(contact + 2) != 0 &&
            (other = r_u32(value), r_u8(other + 4) == 2)) {
            uint32 attachment = r_u32(other + 224);
            uint32 descriptor = sub_8001B038(object, 0x8000);
            uint32 voice = sub_8004410C();
            uint32 asset = r_u32(object + 88);
            uint32 table = r_u32(asset + 8);
            uint32 carrier;
            uint32 flags;
            sint32 point[3];
            uint32 transformed[3];
            MATRIX matrix = {0};
            uint32 first;
            uint32 second;
            uint32 address;
            uint32 offset;
            uint32 packed;
            sint32 angle;
            carrier = sub_800447E8(voice, table, 5, other + 36);
            voice = r_s8(other + 5);
            sub_80044574(voice, 0, carrier);
            flags = r_u32(other);
            w_u32(other + 100, module + 0xC6C);
            w_u32(other + 128, 0);
            w_u32(other, flags | 0x3000022);
            w_u32(other + 132, 0x1C980);
            w_u32(other + 136, 0);
            if (attachment != 0) {
                flags = r_u32(attachment);
                w_u16(attachment + 132, 0);
                w_u32(attachment, flags | 0xC0000);
                w_u16(attachment + 134, 0xFE37);
                w_u16(attachment + 136, 0xF415);
            }
            first = r_u32(contact + 4);
            second = r_u32(contact + 16);
            point[0] = (sint32)(first + second) / 2;
            point[1] = r_u32(contact + 20);
            first = r_u32(contact + 12);
            second = r_u32(contact + 24);
            point[2] = (sint32)(first + second) / 2;
            v8_native_transform_long(object + 16, 0, point, transformed);
            first = r_u32(other + 36);
            w_u32(other + 128, (transformed[0] - first) << 1);
            first = r_u32(other + 40);
            w_u32(other + 132, (transformed[1] - first) << 1);
            first = r_u32(other + 44);
            w_u32(other + 136, (transformed[2] - first) << 1);
            v8_native_1D68C(&matrix, object, descriptor);
            first = matrix.t[0];
            second = matrix.t[1];
            carrier = matrix.t[2];
            w_u32(other + 72, first);
            w_u32(other + 76, second);
            w_u32(other + 80, carrier);
            address = descriptor + 19;
            offset = address & 3;
            packed = r_u32(address & ~3) << (8 * (3 - offset));
            address = descriptor + 16;
            offset = address & 3;
            packed = (packed & (offset == 0 ? 0 : 0xFFFFFFFF << (8 * (4 - offset)))) |
                (r_u32(address & ~3) >> (8 * offset));
            angle = r_s16(descriptor + 20);
            address = other + 67;
            offset = address & 3;
            w_masked_u32(address & ~3, packed >> (8 * (3 - offset)), (1 << (offset + 1)) - 1);
            address = other + 64;
            offset = address & 3;
            w_masked_u32(address & ~3, packed << (8 * offset), (15 << offset) & 15);
            w_u16(other + 68, angle);
            sub_80020890(other, 64);
            return 0;
        }
        other = r_u32(value);
        if (r_u8(other + 4) != 7)
            return 0;
        value = r_u16(other + 12);
    } else if (mode != 8) {
        return 0;
    }
    sub_80022320(object, value);
    return 0;
}

uint32 sub_801010C4(uint32 object, uint32 mode, uint32 value)
{
    FUNCTION_MARKER(0x000010C4, "SANDFACT.DLL");
    return mode == 3 ? sub_8002239C(object, value) : 0;
}
