#include "batch.h"

uint32 sub_8002BDD0(uint32 object, uint32 mode, uint32 value, uint32 incoming_sp)
{
    uint32 volume;
    sint32 voice;
    FUNCTION_MARKER(0x8002BDD0, "SLUS_005.10");
    if (mode == 0)
    {
        if (r_u8(object + 208) == 12)
            sub_80030C08(object);
        else
            sub_8002F998(object, incoming_sp - 0x18, 0x8002BE3C);
        volume = sub_800446DC(object + 36);
        voice = r_s8(object + 5);
        sub_80044574((uint32)voice, volume, volume);
    }
    else if (mode == 2)
        sub_8002BD84(object);
    else if (mode == 3)
        return sub_8002D82C(object, value);
    return 0;
}

uint32 sub_8002BE84(uint32 object)
{
    uint8 message[64];
    uint32 voice, bank, name, player, effect, descriptor;
    sint32 channel, kind;
    FUNCTION_MARKER(0x8002BE84, "SLUS_005.10");
    sub_80020890(object, 300);
    voice = r_u8(object + 211);
    w_u32(object + 100, 0x8002BDD0);
    w_u16(object + 12, 0);
    w_u16(object + 166, 0);
    w_u8(object + 178, 0);
    sub_800441C8(voice, 0x8002BDD0);
    channel = r_s8(object + 5);
    if (channel == 0)
    {
        voice = sub_8004410C();
        w_u8(object + 5, voice);
        channel = (sint8)(uint8)voice;
    }
    bank = r_u32(0x800658FC);
    sub_8004483C((uint32)channel, bank, 34, object + 36);
    kind = r_s16(object + 6);
    if (kind > 0 || r_s8(0x80065319) == 3)
    {
        name = sub_8002B940(object);
        v8_format_result_buffer(message, sizeof(message), 0, 0x8001051C, &name, 1);
        kind = r_s16(object + 6);
        player = kind > 0 ? 0 : (uint32)(kind + 3);
        sub_800129E8(player, (const char *)message);
    }
    effect = sub_800407B4(r_u32(0x800737D8), 6, 0x80065710);
    w_u32(effect, r_u32(effect) | 0x20000);
    descriptor = sub_8001B038(object, 0x8101);
    sub_8001B2FC(object, descriptor, effect);
    sub_80020744(effect);
    return sub_800207C4(effect);
}

uint32 sub_800407B4(uint32 asset, uint32 kind, uint32 position)
{
    uint32 object, x, y, z, rotation, last_angle;
    FUNCTION_MARKER(0x800407B4, "SLUS_005.10");
    object = sub_8001D470(156);
    w_u32(object, r_u32(object) | 0xA4);
    x = r_u32(position);
    y = r_u32(position + 4);
    z = r_u32(position + 8);
    w_u32(object + 72, x);
    w_u32(object + 76, y);
    w_u32(object + 80, z);
    w_u32(object + 100, 0x80040540);
    w_u32(object + 84, 0x10000);
    sub_8001D708(object);
    w_u16(object + 130, 7);
    w_u32(object + 152, asset);
    w_u16(object + 150, kind);
    x = r_u32(0x80065898);
    y = r_u32(0x8006589C);
    z = r_u32(0x800658A0);
    w_u32(object + 132, x);
    w_u32(object + 136, y);
    w_u32(object + 140, z);
    rotation = r_u32(0x800658A4);
    last_angle = r_u16(0x800658A8);
    w_u32(object + 144, rotation);
    w_u16(object + 148, last_angle);
    return object;
}
