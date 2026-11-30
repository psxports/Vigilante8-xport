#include "batch.h"
#include "game_diagnostics.h"
#include "psx.h"
#include <stdio.h>
#include <stdlib.h>

static uint32 native_level_module;
static uint32 native_level_image;

void v8_native_bind_level_image(const char *path, uint32 module)
{
    static const char *const names[] = {"airgrave.dll", "canynlnd.dll", "casnocty.dll", "hoovrdam.dll", "oilfield.dll", "sandfact.dll", "scrtbase.dll", "skiresrt.dll", "vallyfrm.dll", "wildwest.dll"};
    const char *name = path, *cursor;
    uint32 i, j;
    uint8 actual, expected;
    native_level_module = 0u;
    native_level_image = 0u;
    if (path == NULL || module == 0u)
        return;
    for (cursor = path; *cursor != '\0'; ++cursor)
        if (*cursor == '/' || *cursor == '\\')
            name = cursor + 1;
    for (i = 0u; i < sizeof(names) / sizeof(names[0]); ++i)
    {
        for (j = 0u;; ++j)
        {
            actual = (uint8)name[j];
            expected = (uint8)names[i][j];
            if (actual >= 'A' && actual <= 'Z')
                actual += 'a' - 'A';
            if (actual != expected)
                break;
            if (actual == 0u)
            {
                native_level_module = module;
                native_level_image = i + 1u;
                return;
            }
        }
    }
}

sint32 v8_native_try_level_callback(uint32 callback, uint32 object, uint32 mode, uint32 value, uint32 *result)
{
    uint32 module = native_level_module;
    if (module == 0u || r_u32(0x80065A38u) != module)
        return 0;
    if (result == NULL)
        abort();
    switch (native_level_image)
    {
        case 1u:
            switch (callback - module)
            {
                case 0xECu:
                    *result = sub_801000EC(object, mode, value);
                    return 1;
                case 0x228u:
                    *result = sub_80100228(module, object, mode, value);
                    return 1;
                case 0x59Cu:
                    *result = sub_8010059C(object, mode, value);
                    return 1;
                case 0x68Cu:
                    *result = sub_8010068C(module, object, mode, value);
                    return 1;
                case 0xC18u:
                    *result = sub_80100C18(object, mode);
                    return 1;
                case 0xC70u:
                    *result = sub_80100C70(module, object, mode, value);
                    return 1;
                case 0x14D0u:
                    *result = sub_801014D0(module, object, mode, value);
                    return 1;
                default:
                    return 0;
            }
        case 2u:
            switch (callback - module)
            {
                case 0x7Cu:
                    *result = sub_8010007C(module, object, mode, value);
                    return 1;
                case 0x244u:
                    *result = sub_80100244(module, object, mode, value);
                    return 1;
                case 0x940u:
                    *result = sub_80100940(module, object, mode, value);
                    return 1;
                case 0xBE8u:
                    *result = sub_80100BE8(object, mode, value);
                    return 1;
                case 0xC50u:
                    *result = sub_80100C50(object, mode);
                    return 1;
                case 0xCBCu:
                    *result = sub_80100CBC(module, object, mode, value);
                    return 1;
                case 0x1274u:
                    *result = sub_80101274(0u, object, mode);
                    return 1;
                default:
                    return 0;
            }
        case 3u:
            switch (callback - module)
            {
                case 0x13Cu:
                    *result = sub_80101274(1u, object, mode);
                    return 1;
                case 0x168u:
                    *result = sub_80100168(object, mode);
                    return 1;
                case 0x20Cu:
                    *result = sub_8010020C(object, mode, value);
                    return 1;
                case 0x2BCu:
                    *result = sub_801002BC(module, object, mode, value);
                    return 1;
                case 0x4E8u:
                    *result = sub_801004E8(module, object, mode, value);
                    return 1;
                case 0x6D4u:
                    *result = sub_801006D4(object, mode);
                    return 1;
                case 0xA9Cu:
                    *result = sub_80100A9C(object, mode);
                    return 1;
                case 0xC88u:
                    *result = sub_80100C88(module, object, mode, value);
                    return 1;
                case 0x1A90u:
                    *result = sub_80101A90(0u, object, mode);
                    return 1;
                case 0x1CA8u:
                    *result = sub_80101CA8(0u, object, mode);
                    return 1;
                case 0x1D00u:
                    *result = sub_80101D00(module, object, mode, value);
                    return 1;
                case 0x1FE0u:
                    *result = sub_80101FE0(module, object, mode, value);
                    return 1;
                default:
                    return 0;
            }
        case 4u:
            switch (callback - module)
            {
                case 0x36Cu:
                    *result = sub_80101CA8(1u, object, mode);
                    return 1;
                case 0x3C4u:
                    *result = sub_801003C4(object, mode, value);
                    return 1;
                case 0x6CCu:
                    *result = sub_801006CC(object, mode, value);
                    return 1;
                case 0xA18u:
                    *result = sub_80101A90(1u, object, mode);
                    return 1;
                case 0xC30u:
                    *result = sub_80100C30(module, object, mode, value);
                    return 1;
                case 0x1118u:
                    *result = sub_80101118(object, mode, value);
                    return 1;
                case 0x11B0u:
                    *result = sub_801011B0(object, mode, value);
                    return 1;
                case 0x135Cu:
                    *result = sub_8010135C(object, mode, value);
                    return 1;
                case 0x13E0u:
                    *result = sub_801013E0(object, mode, value);
                    return 1;
                case 0x1464u:
                    *result = sub_80101464(module, object, mode, value);
                    return 1;
                case 0x1580u:
                    *result = sub_80101580(module, object, mode);
                    return 1;
                case 0x1734u:
                    *result = sub_80101734(module, object, mode, value);
                    return 1;
                case 0x1A98u:
                    *result = sub_80101A98(object, mode, value);
                    return 1;
                case 0x1B5Cu:
                    *result = sub_80101274(2u, object, mode);
                    return 1;
                default:
                    return 0;
            }
        case 5u:
            switch (callback - module)
            {
                case 0xE4u:
                    *result = sub_801000E4(module, object, mode, value);
                    return 1;
                case 0x1CCu:
                    *result = sub_801001CC(object, mode, value);
                    return 1;
                case 0x2B0u:
                    *result = sub_801002B0(module, object, mode, value);
                    return 1;
                case 0x540u:
                    *result = sub_80100540(module, object, mode, value);
                    return 1;
                case 0x668u:
                    *result = sub_80100668(module, object, mode, value);
                    return 1;
                case 0x870u:
                    *result = sub_80100870(module, object, mode, value);
                    return 1;
                case 0xA30u:
                    *result = sub_80100A30(object, mode, value);
                    return 1;
                case 0xE78u:
                    *result = sub_80100E78(module, object, mode, value);
                    return 1;
                case 0x1028u:
                    *result = sub_80101028(object, mode, value);
                    return 1;
                default:
                    return 0;
            }
        case 6u:
            switch (callback - module)
            {
                case 0xF4u:
                    *result = sub_801000F4(module, object, mode, value);
                    return 1;
                case 0x854u:
                    *result = sub_80100854(module, object, mode, value);
                    return 1;
                case 0xB34u:
                    *result = sub_80100B34(module, object, mode, value);
                    return 1;
                case 0xC6Cu:
                    *result = sub_80100C6C(object, mode);
                    return 1;
                case 0xE54u:
                    *result = sub_80100E54(module, object, mode, value);
                    return 1;
                case 0x10C4u:
                    *result = sub_801010C4(object, mode, value);
                    return 1;
                default:
                    return 0;
            }
        case 7u:
            switch (callback - module)
            {
                case 0x200u:
                    *result = sub_80100200(module, object, mode, value);
                    return 1;
                case 0x4A8u:
                    *result = sub_801004A8(module, object, mode, value);
                    return 1;
                case 0x6F4u:
                    *result = sub_801006F4(object, mode, value);
                    return 1;
                case 0x76Cu:
                    *result = sub_8010076C(module, object, mode, value);
                    return 1;
                case 0x970u:
                    *result = sub_80100970(module, object, mode, value);
                    return 1;
                case 0xCA0u:
                    *result = sub_80100CA0(object, mode, value);
                    return 1;
                case 0x100Cu:
                    *result = sub_8010100C(object, mode);
                    return 1;
                case 0x10F4u:
                    *result = sub_801010F4(module, object, mode, value);
                    return 1;
                case 0x1904u:
                    *result = sub_80101904(module, object, mode, value);
                    return 1;
                case 0x1ACCu:
                    *result = sub_80101ACC(object, mode, value);
                    return 1;
                case 0x1C58u:
                    *result = sub_80101C58(module, object, mode, value);
                    return 1;
                case 0x25ECu:
                    *result = sub_801025EC(object, mode, value);
                    return 1;
                case 0x266Cu:
                    *result = sub_8010266C(module, object, mode, value);
                    return 1;
                default:
                    return 0;
            }
        case 8u:
            switch (callback - module)
            {
                case 0x1050u:
                    *result = sub_80101050(object, mode);
                    return 1;
                case 0x1A94u:
                    *result = sub_80101A94(module, object, mode, value);
                    return 1;
                default:
                    return 0;
            }
        case 9u:
            switch (callback - module)
            {
                case 0x2C4u:
                    *result = sub_801002C4(object, mode);
                    return 1;
                case 0x31Cu:
                    *result = sub_8010031C(module, object, mode, value);
                    return 1;
                case 0x5E8u:
                    *result = sub_801005E8(object, mode, value);
                    return 1;
                case 0x964u:
                    *result = sub_80100964(module, object, mode, value);
                    return 1;
                case 0xC1Cu:
                    *result = sub_80100C1C(module, object, mode, value);
                    return 1;
                case 0xE70u:
                    *result = sub_80100E70(object, mode);
                    return 1;
                case 0xEB4u:
                    *result = sub_80100EB4(module, object, mode, value);
                    return 1;
                case 0x1220u:
                    *result = sub_80101220(module, object, mode, value);
                    return 1;
                default:
                    return 0;
            }
        case 10u:
            switch (callback - module)
            {
                case 0x234u:
                    *result = sub_80100234(module, object, mode, value);
                    return 1;
                case 0x35Cu:
                    *result = sub_8010035C(object, mode, value);
                    return 1;
                case 0x3ECu:
                    *result = sub_801003EC(object, mode, value);
                    return 1;
                case 0x4A0u:
                    *result = sub_80101274(3u, object, mode);
                    return 1;
                case 0x4CCu:
                    *result = sub_801004CC(object, mode, value);
                    return 1;
                case 0x5E4u:
                    *result = sub_801005E4(object, mode, value);
                    return 1;
                case 0x950u:
                    *result = sub_80100950(object, mode);
                    return 1;
                case 0x9A8u:
                    *result = sub_801009A8(module, object, mode, value);
                    return 1;
                case 0xFA4u:
                    *result = sub_80100FA4(module, object, mode, value);
                    return 1;
                case 0x10A8u:
                    *result = sub_801010A8(module, object, mode, value);
                    return 1;
                case 0x129Cu:
                    *result = sub_8010129C(module, object, mode, value);
                    return 1;
                case 0x178Cu:
                    *result = sub_8010178C(module, object, mode, value);
                    return 1;
                default:
                    return 0;
            }
        default:
            return 0;
    }
}

uint32 v8_native_terrain_call3(uint32 callback, uint32 object, uint32 mode, uint32 value);

uint32 v8_native_module_entry0(uint32 module)
{
    uint32 target = r_u32(module + 4u);
    if (target == module + 0xC784u)
        return sub_8010C784(module);
    V8_DEBUG_FPRINTF(stderr, "Unsupported V8 native module entry %08X at module %08X\n", target, module);
    abort();
}

void v8_native_module_entry3(uint32 module, const char *filename, uint32 text, uint32 flags)
{
    uint32 target = r_u32(module + 4u);
    if (target == module + 0x167Cu)
    {
        sub_8010167C(module, filename, text, flags);
        return;
    }
    V8_DEBUG_FPRINTF(stderr, "TODO V8 native module entry3 %08X at module %08X offset %08X\n", target, module, target - module);
    abort();
}

void v8_native_level_callback3(uint32 callback, uint32 object, uint32 mode, uint32 value)
{
    (void)v8_native_terrain_call3(callback, object, mode, value);
}
