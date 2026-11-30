#include "batch.h"

uint32 sub_80030A88(uint32 object, uint32 input)
{
    sint16 kind;
    sint32 analog, other, absolute, steering;
    uint32 flags, raw, result, direction;
    FUNCTION_MARKER(0x80030A88, "SLUS_005.10");
    kind = r_s16(input);
    flags = r_u32(input + 8);
    if (kind == 3) {
        analog = r_u8(input + 16) - 128;
        w_u16(object + 164, analog * 5);
        analog = r_u8(input + 17);
        other = r_u8(input + 18);
        result = (analog - other) / 2;
        w_u16(object + 166, result);
        return result;
    }
    if (kind < 4) {
        if (kind != 2) return 2;
        direction = (flags >> 8) & 1;
        result = (flags & 512) != 0 ? (direction - 1) << 7 : direction << 7;
        w_u16(object + 166, result);
        if ((flags & 2048) != 0) {
            steering = r_s16(object + 164);
            raw = r_u16(object + 164);
            if (steering >= -681) {
                result = raw - 16;
                w_u16(object + 164, result);
                return result;
            }
        }
        if ((flags & 4096) != 0) {
            steering = r_s16(object + 164);
            raw = r_u16(object + 164);
            if (steering < 682) {
                result = raw + 16;
                w_u16(object + 164, result);
                return result;
            }
        }
        steering = r_s16(object + 164);
        raw = r_u16(object + 164);
        result = raw - steering / 16;
        w_u16(object + 164, result);
        return result;
    }
    if (kind >= 6) return 0;
    analog = r_u8(input + 16) - 128;
    absolute = analog < 0 ? -analog : analog;
    w_u16(object + 164, absolute * analog / 24);
    result = 128;
    if ((flags & 256) == 0) {
        analog = r_u8(input + 17);
        result = 128 - analog;
    }
    w_u16(object + 166, result);
    return result;
}

uint32 sub_80030F34(uint32 object, uint32 mode, uint32 update, uint32 incoming_s1)
{
    uint32 surface, input, first, second, third, timer, count, previous, player;
    uint32 channel, channel_address, volume, pitch, flags, index, created, child, node;
    uint32 health, value, address, offset;
    sint32 speed;
    char message[64];
    FUNCTION_MARKER(0x80030F34, "SLUS_005.10");
    if (mode == 1) {
        flags = r_u32(object);
        w_u8(object + 208, 12);
        w_u32(object, flags | 0x4088);
        sub_8003E76C(object, incoming_s1);
        flags = r_u8(object + 3);
        sub_8002CCE8(object, flags | 1);
        value = r_u16(object);
        w_u32(object, value);
        return 0;
    }
    if (mode == 0) {
        if (r_s16(object + 6) < 0) {
            first = r_u32(object + 36);
            second = r_u32(object + 44);
            surface = sub_800255F4(first, second);
            value = ~(uint32)r_s16(object + 6);
            input = 0x80065C28 + value * 24;
            if (r_s16(surface + 22) == 7) {
                first = r_u32(object + 128);
                second = r_u32(object + 132);
                third = r_u32(object + 136);
                w_u32(object + 128, 0 - first);
                w_u32(object + 132, 0 - second);
                w_u32(object + 136, 0 - third);
            }
            sub_80030A88(object, input);
            sub_8002D494(object, input);
            timer = r_u8(object + 182);
            if (timer != 0) {
                --timer;
                w_u8(object + 182, timer);
                if ((timer & 255) == 0 && r_u8(object + 185) != 0) {
                    if (r_s16(object + 6) < 0) {
                        count = r_u8(object + 185);
                        v8_native_vehicle_message(message, count);
                        player = 0;
                        if (r_u32(0x80065314) != 0) player = 0 - (uint32)r_s16(object + 6);
                        sub_800129E8(player, message);
                        sub_8002D44C(object);
                    }
                    previous = r_u8(object + 186);
                    count = r_u8(object + 185);
                    w_u8(object + 182, 30);
                    w_u8(object + 185, 0);
                    w_u8(object + 186, previous + count);
                }
            }
            if (update != 0) {
                channel = r_s8(object + 5);
                channel_address = 0x1F801BF0 + (channel << 4);
                volume = sub_800446DC(object + 36);
                w_u32(channel_address, volume);
                speed = r_s32(object + 140) / 8;
                pitch = 768;
                if (speed >= 768) pitch = speed <= 1536 ? speed : 1536;
                w_u16(channel_address + 4, pitch);
            }
        }
        if (update != 0) {
            flags = r_u32(object);
            value = flags & 0xFFFE7FFF;
            if ((flags & 0x10000) != 0) value |= 0x8000;
            w_u32(object, value);
        }
        sub_80030C08(object);
        return 0;
    }
    if (mode == 3) {
        sub_8002D82C(object, update);
        return 0;
    }
    if (mode != 7) return 0;
    index = update & 65535;
    created = sub_8001AC44(object, index, 292, 0);
    w_u16(created + 6, 0);
    w_u8(created + 4, 2);
    health = r_u16(0x8005EC2C);
    w_u16(created + 12, health);
    w_u16(created + 14, health);
    value = sub_8001B270(created, created);
    w_u32(created + 124, value);
    w_u32(created + 100, 0x80030F34);
    child = sub_8001D470(128);
    w_u32(created + 248, child);
    node = sub_8001AFFC(object, index, 0x8100);
    if (node != 0) sub_8001B2FC(created, node, child);
    else {
        w_u32(child + 76, 0xFFFFAAAB);
        sub_8001D708(child);
        sub_8001D4F0(created, child);
    }
    value = r_masked_u32(0x8005EC24, 15);
    value = r_masked_u32(0x8005EC24, 15);
    third = r_s16(0x8005EC28);
    address = created + 159;
    offset = address & 3;
    w_masked_u32(address & ~3, value >> (8 * (3 - offset)), (1 << (offset + 1)) - 1);
    address = created + 156;
    offset = address & 3;
    w_masked_u32(address & ~3, value << (8 * offset), (15 << offset) & 15);
    w_u16(created + 160, third);
    health = r_u16(0x8005EC2A);
    w_u32(created + 216, 20480);
    w_u16(created + 162, health);
    return created;
}
