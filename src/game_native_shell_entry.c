#include "batch.h"
#include "game_diagnostics.h"
#include "psx.h"
#include "xport.h"
#include "xport_trace.h"
#include <stdio.h>
#include <stdlib.h>

void sub_8001D994(uint32, uint32, uint32, uint32);
uint32 sub_80011F0C(void);
uint32 sub_800126F0(void);
uint32 sub_80015FB4(void);
void sub_800165CC(uint32);
uint32 sub_80015F80(uint32);
uint32 sub_8001A8FC(uint32);
uint32 sub_80044360(uint32);
uint32 sub_8004445C(uint32, uint32, uint32);
uint32 sub_80016678(uint32);
uint32 sub_80011BE4(uint32);
uint32 sub_80011C58(uint32);
uint32 sub_80011834(void);
uint32 sub_8001AA38(uint32);
void sub_80045088(uint32);
void sub_80044394(uint32);
void sub_80044394(uint32 sound);

uint32 sub_80103544(uint32 module_base, uint32 character);
sint32 v8_load_profile(void);
uint32 v8_native_shell_D354(uint32 module_base, const char *text, uint32 mode, uint32 mask);
uint32 v8_shell_lzc(uint32 flags);

static sint32 shell_demo_argument(void *context, PsxFormatArgumentKind kind, PsxFormatArgument *argument)
{
    uint32 *state = context;
    if (state[1] != 0 || kind != PSX_FORMAT_SIGNED_WORD)
        return 0;
    state[1] = 1;
    argument->value = state[0];
    return 1;
}

static void shell_demo_name(char *destination, uint32 format, sint32 character)
{
    static const char expected[] = "Video\\Demo%c.str";
    uint32 index, arguments[2];
    for (index = 0; index < sizeof(expected); ++index)
        if (r_u8(format + index) != (uint8)expected[index])
        {
            V8_DEBUG_FPRINTF(stderr, "Unsupported modified Shell demo format\n");
            abort();
        }
    for (index = 0; index < 3; ++index)
        if (r_u32(0x80065214u + index * 4) != 0)
        {
            V8_DEBUG_FPRINTF(stderr, "Unsupported modified Shell format defaults\n");
            abort();
        }
    arguments[0] = character;
    arguments[1] = 0;
    (void)psx_format_arguments(xport_host_ref(destination), xport_guest_ref(format), xport_guest_ref(0x80065214u), shell_demo_argument, arguments);
}

static void v8_shell_video(uint32 module_base, uint32 path, uint32 mask)
{
    char text[260];
    uint32 index, character;
    for (index = 0; index < sizeof(text); ++index)
    {
        character = r_u8(path + index);
        text[index] = (char)character;
        if (character == 0)
        {
            (void)v8_native_shell_D354(module_base, text, 1u, mask);
            return;
        }
    }
    V8_DEBUG_FPRINTF(stderr, "Shell movie path is not terminated: %08X\n", path);
    abort();
}

uint32 sub_8010C784(uint32 module_base)
{
    char video_name[64];
    uint32 first, second, asset, character, flags, previous_flags;
    uint32 selection, target, bit, stages, destination, result;
    sint32 index, state;

    FUNCTION_MARKER(0x0000C784u, "SHELL.DLL");
    w_u32(0x8006532Cu, 1u);
    sub_8001D994(320u, 240u, 160u, 120u);
    if (r_s8(0x80065318u) == 0)
    {
        for (index = 11; index >= 0; --index)
            w_u8(0x80065950u + (uint32)index, 1u);
        /* Preserve the PAD clear mode previously set by card startup */
        (void)ChangeClearPAD(0u);
        (void)sub_80011F0C();
        /* default to stereo before applying a saved audio preference */
        (void)sub_80044080(1u, r_u16(0x80065C04u), r_u16(0x80065BE8u));
        if (v8_load_profile() < 0)
            V8_DEBUG_FPRINTF(stderr, "V8: saved profile could not be loaded\n");
#ifdef AP_WEB
#if 0
        v8_shell_video(module_base, module_base + 0x1000u, 0x08400000u);
#endif
#else
        v8_shell_video(module_base, module_base + 0x1000u, 0x08400000u);
#endif
        first = r_u32(0x80065930u);
        second = r_u32(0x80065934u);
        if (((first | second) & 0x08000000u) != 0u)
            w_u8(0x80065318u, 3u);
        else
        {
            sub_8010238C(module_base);
            index = 0;
            first = r_u32(0x80065930u);
            second = r_u32(0x80065934u);
            if (((first | second) & 0x08400000u) == 0u)
            {
                do
                {
                    ++index;
                    sub_800126F0();
                    (void)VSync(0);
                    if (index >= 120)
                        break;
                    first = r_u32(0x80065930u);
                    second = r_u32(0x80065934u);
                } while (((first | second) & 0x08400000u) == 0u);
            }
            (void)sub_80015FB4();
            first = r_u32(0x80065930u);
            second = r_u32(0x80065934u);
            if (((first | second) & 0x08000000u) != 0u)
                w_u8(0x80065318u, 3u);
        }
    }
    state = r_s8(0x80065318u);
    if (state < 2)
    {
        sub_800165CC(0u);
        v8_shell_video(module_base, module_base + 0x1014u, 0x08400000u);
    }
    else if (state == 2)
    {
        sub_800165CC(0u);
        v8_shell_video(module_base, module_base + 0x1014u, 0xFFFFFFFFu);
        first = r_u32(0x80065930u);
        if (first != 0u || r_u32(0x80065934u) != 0u)
            w_u8(0x80065318u, 4u);
    }

    state = r_s8(0x80065318u);
    asset = sub_80015F80(module_base + 0x1024u);
    w_u32(module_base + 0x13388u, asset);
    asset = sub_80015F80(module_base + 0x1038u);
    asset = sub_8001A8FC(asset);
    w_u32(module_base + 0x13390u, asset);
    asset = sub_80044360(module_base + 0x104Cu);
    w_u32(module_base + 0x1338Cu, asset);
    if (state < 4)
    {
        sub_800165CC(0u);
        index = 0;
        while (sub_801024BC(module_base) == 0u)
        {
            shell_demo_name(video_name, module_base + 0x1060u, index + 0x31);
            (void)v8_native_shell_D354(module_base, video_name, 1u, 0xFFFFFFFFu);
            index = (index + 1) % 5;
        }
        asset = r_u32(module_base + 0x1338Cu);
        (void)sub_8004445C(1u, asset, 8u);
        (void)sub_80015FB4();
    }

    if (r_s8(0x80065318u) == 4 && r_s8(0x80065319u) == 0)
    {
        if (r_u32(0x80065328u) != 0u)
        {
            character = (uint32)r_s8(0x80065674u);
            previous_flags = r_u8(0x80065950u + character);
            state = r_s8(0x80065904u);
            result = v8_shell_lzc(previous_flags);
            if ((uint32)state == 31u - result)
            {
                character = (uint32)r_s8(0x80065674u);
                bit = (uint32)r_s8(0x80065904u) & 31u;
                flags = (previous_flags & ~(1u << bit)) | (2u << bit);
                w_u8(0x80065950u + character, flags);
                character = (uint32)r_s8(0x80065674u);
                asset = r_u32(0x8006590Cu);
                stages = r_u32(asset + (character << 3) + 4u);
                flags = r_u8(0x80065950u + character);
                if ((sint32)flags >= (sint32)(1u << (stages & 31u)))
                {
                    sub_800165CC(0u);
                    character = (uint32)r_s8(0x80065674u);
                    asset = r_u32(module_base + 0x11C68u + character * 20u + 4u);
                    v8_shell_video(module_base, asset, 0x08400000u);
                }
            }
            if (r_u32(0x80065924u) != 0u)
            {
                character = (uint32)r_s8(0x80065674u);
                bit = (uint32)r_s8(0x80065904u) & 31u;
                destination = 0x80065950u + character;
                flags = r_u8(destination);
                w_u8(destination, flags | (1u << bit));
            }
            character = (uint32)r_s8(0x80065674u);
            flags = r_u8(0x80065950u + character);
            if (flags != previous_flags)
            {
                asset = r_u32(0x8006590Cu);
                stages = r_u32(asset + (character << 3) + 4u);
                if (flags == (2u << (stages & 31u)) - 1u)
                    w_u8(0x80065319u, 0xFFu);
            }
        }
        if (r_s8(0x80065319u) == 0)
        {
            character = (uint32)r_s8(0x80065674u);
            result = sub_80103544(module_base, character);
            w_u8(0x800658F8u, result);
            (void)sub_80016678(1u);
            sub_8010C690(module_base);
            if ((r_u32(0x80065930u) & 0x08400000u) != 0u)
                goto cleanup;
        }
    }

    result = sub_801012F8(module_base);
    w_u32(module_base + 0x133B4u, result);
    (void)sub_80011BE4(0x80065968u);
    /* returning to menu stays inside this session and retains playback */
    (void)sub_80043CE0(0u);
menu:
    (void)sub_80011C58(0x80065968u);
    selection = sub_8010266C_SHELL(module_base);
    (void)sub_80016678(1u);
    if (selection >= 5u)
        goto menu_finish;
    target = r_u32(module_base + 0x1078u + (selection << 2));
    if (target == module_base + 0xCD04u)
        goto character_menu;
    if (target == module_base + 0xCD7Cu)
        goto single_menu;
    if (target == module_base + 0xCDFCu)
        goto versus_menu;
    if (target == module_base + 0xCE80u)
        goto cooperative_menu;
    if (target == module_base + 0xCF04u)
        goto options_menu;
    if (target == module_base + 0xCF14u)
        goto menu_finish;
    V8_DEBUG_FPRINTF(stderr, "Unsupported modified Shell table target: %08X\n", target);
    abort();

character_menu:
    asset = r_u32(module_base + 0x133B4u);
    w_u8(0x80065319u, 0u);
    result = sub_80104D24(module_base, asset | 0x1000u, 0u);
    w_u8(0x80065674u, result);
    w_u8(0x80065675u, 0xFFu);
    (void)sub_80016678(1u);
    if ((r_u32(0x80065930u) & 0x00900000u) != 0u)
        goto menu_finish;
    character = (uint32)r_s8(0x80065674u);
    result = sub_80103544(module_base, character);
    w_u8(0x800658F8u, result);
    (void)sub_80016678(1u);
    sub_8010C690(module_base);
    if ((r_u32(0x80065930u) & 0x00100000u) != 0u)
        goto character_menu;
    goto menu_finish;

single_menu:
    asset = r_u32(module_base + 0x133B4u);
    w_u8(0x80065319u, 1u);
    result = sub_80102BDC(module_base, asset);
    w_u8(0x800658F8u, result);
    (void)sub_80016678(1u);
    first = r_u32(0x80065930u);
    second = r_u32(0x80065934u);
    if (((first | second) & 0x00900000u) != 0u)
        goto menu_finish;
    asset = r_u32(module_base + 0x133B4u);
    result = sub_80104D24(module_base, asset, 1u);
    w_u8(0x80065674u, result);
    w_u8(0x80065675u, 0xFFu);
    (void)sub_80016678(1u);
    if ((r_u32(0x80065930u) & 0x00100000u) != 0u)
        goto single_menu;
    goto menu_finish;

versus_menu:
    asset = r_u32(module_base + 0x133B4u);
    w_u8(0x80065319u, 3u);
    result = sub_80102BDC(module_base, asset);
    w_u8(0x800658F8u, result);
    (void)sub_80016678(1u);
    first = r_u32(0x80065930u);
    second = r_u32(0x80065934u);
    if (((first | second) & 0x00900000u) != 0u)
        goto menu_finish;
    asset = r_u32(module_base + 0x133B4u);
    result = sub_80105660(module_base, asset);
    w_u16(0x80065674u, result);
    (void)sub_80016678(1u);
    first = r_u32(0x80065930u);
    second = r_u32(0x80065934u);
    if (((first | second) & 0x00100000u) != 0u)
        goto versus_menu;
    goto menu_finish;

cooperative_menu:
    asset = r_u32(module_base + 0x133B4u);
    w_u8(0x80065319u, 4u);
    result = sub_80102BDC(module_base, asset);
    w_u8(0x800658F8u, result);
    (void)sub_80016678(1u);
    first = r_u32(0x80065930u);
    second = r_u32(0x80065934u);
    if (((first | second) & 0x00900000u) != 0u)
        goto menu_finish;
    asset = r_u32(module_base + 0x133B4u);
    result = sub_801063E4(module_base, asset);
    w_u16(0x80065674u, result);
    (void)sub_80016678(1u);
    first = r_u32(0x80065930u);
    second = r_u32(0x80065934u);
    if (((first | second) & 0x00100000u) != 0u)
        goto cooperative_menu;
    goto menu_finish;

options_menu:
    sub_8010C1C4(module_base);
    (void)sub_80016678(1u);
menu_finish:
    (void)sub_80011834();
    first = r_u32(0x80065930u);
    second = r_u32(0x80065934u);
    if (((first | second) & 0x00900000u) != 0u)
        goto menu;
    if ((sint32)selection >= 0)
    {
        w_u32(0x8006597Cu, 0u);
        w_u32(0x80065978u, 0u);
    }
cleanup:
    sub_8001AA38(r_u32(module_base + 0x13390u));
    sub_80045088(r_u32(module_base + 0x13388u));
    sub_80044394(r_u32(module_base + 0x1338Cu));
    character = (uint32)r_s8(0x800658F8u);
    w_u32(0x8006532Cu, 0u);
    w_u8(0x80065318u, 4u);
    return r_u32(module_base + 0x11BA0u + character * 20u + 16u);
}
