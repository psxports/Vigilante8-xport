#include "xport.h"
#include "batch.h"
#include "game_diagnostics.h"
#include <stdlib.h>

uint32 sub_8003CB64(uint32 object, uint32 mode, uint32 contact)
{
    uint32 result, matrix[8], words[4], asset, reference_asset, ammo;
    uint32 kind, target, spawned, random, group, word;
    FUNCTION_MARKER(0x8003CB64, "SLUS_005.10");
    result = sub_8003EAB0(object, mode, contact);
    if ((sint32)result >= 0) return result;
    for (word = 0; word < 8; ++word)
        matrix[word] = r_u32(object + 16 + word * 4);
    asset = r_u32(object + 88);
    reference_asset = r_u32(0x800737DC);
    ammo = r_u16(object + 12);
    if (asset == reference_asset) {
        kind = r_u16(object + 10);
        if (kind >= 18) return result;
        target = r_u32(0x80010B10 + kind * 4);
        switch (target) {
        case 0x8003CC14: kind = 4; break;
        case 0x8003CC1C: kind = 2; break;
        case 0x8003CC24: kind = 6; break;
        case 0x8003CC2C: kind = 9; break;
        case 0x8003CC34: kind = 8; break;
        case 0x8003CC40: return result;
        default:
            V8_DEBUG_FPRINTF(stderr, "Unsupported respawn3CB64 table target %08X\n", target);
            abort();
        }
    } else {
        kind = 14;
    }
    asset = r_u32(0x80065BB8);
    spawned = sub_80021B80(0x8003C61C, asset, kind, 0);
    w_u16(spawned + 12, ammo);
    for (group = 0; group < 2; ++group) {
        for (word = 0; word < 4; ++word)
            words[word] = matrix[group * 4 + word];
        for (word = 0; word < 4; ++word)
            w_u32(spawned + 16 + group * 16 + word * 4, words[word]);
    }
    words[0] = matrix[5];
    words[1] = matrix[6];
    words[2] = matrix[7];
    w_u32(spawned + 72, words[0]);
    w_u32(spawned + 76, words[1]);
    w_u32(spawned + 80, words[2]);
    random = sub_80017160();
    w_u8(spawned + 9, random);
    w_u32(spawned + 100, 0x8003C61C);
    sub_8002036C(spawned, 0x8003C61C);
    sub_8001B0C4(spawned);
    sub_80020890(spawned, 600);
    return result;
}
