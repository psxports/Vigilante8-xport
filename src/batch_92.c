#include "batch.h"

uint32 sub_8002C3AC(uint32 object)
{
    uint32 result, effect, flags, asset, voice, table, volume;
    FUNCTION_MARKER(0x8002C3AC, "SLUS_005.10");
    result = r_u32(object) & 0x04000000;
    if (result != 0)
        return result;
    result = r_u16(object + 286);
    if (result != 0)
        return result;
    effect = sub_8001D470(156);
    flags = r_u32(effect);
    w_u32(effect + 100, 0x8002C210);
    w_u32(effect + 84, 0x10000);
    w_u32(effect + 44, 0);
    w_u32(effect + 40, 0);
    w_u32(effect + 36, 0);
    w_u32(effect, flags | 0xA4);
    asset = r_u32(0x800737D8);
    w_u16(effect + 150, 34);
    w_u16(effect + 130, 4);
    w_u16(effect + 12, 2);
    w_u32(effect + 132, 512);
    w_u32(effect + 152, asset);
    w_u32(effect + 136, 0xFFFFFA00);
    w_u32(effect + 140, 0);
    sub_8001D544(object, effect);
    sub_80020744(effect);
    sub_80020890(effect, 600);
    w_u32(object, r_u32(object) | 0x04000000);
    voice = sub_8004410C();
    table = r_u32(0x800658FC);
    volume = sub_800446DC(object + 36);
    sub_80044484(voice, table, 60, volume);
    return voice != 0 ? 0x800A2FF0 : volume;
}
