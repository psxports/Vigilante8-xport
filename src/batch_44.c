#include "batch.h"
#include "game_diagnostics.h"
#include <stdio.h>
#include <stdlib.h>

static void pause_heading_color(uint32 font)
{
    w_u8(font + 4, 128);
    w_u8(font + 5, 128);
    w_u8(font + 6, 0);
}

static void pause_choice_color(uint32 font, uint32 selected)
{
    uint32 color = r_u32(font + 4) & 0xFF000000;
    w_u32(font + 4, color | (selected != 0 ? 0x808080 : 0x404040));
}

static void pause_arrows(uint32 font, const PSX_RECT *rectangle)
{
    w_u8(font + 4, 0);
    w_u8(font + 5, 128);
    w_u8(font + 6, 0);
    v8_native_19A58(font, 0x800654A8, rectangle, 0, 0, 0);
    v8_native_19A58(font, 0x800654AC, rectangle, 1, 0, 0);
}

static sint32 pause_track_argument(void *context, PsxFormatArgumentKind kind, PsxFormatArgument *argument)
{
    uint32 *state = context;
    if (kind != PSX_FORMAT_SIGNED_WORD || state[1] != 0) {
        V8_DEBUG_FPRINTF(stderr, "Unsupported pause track format argument\n");
        abort();
    }
    state[1] = 1;
    argument->value = state[0];
    return 1;
}

static void pause_track_text(uint8 *text, uint32 number)
{
    static const uint8 expected[3] = {'%', 'i', 0};
    uint32 index, arguments[2];
    for (index = 0; index < 3; ++index)
        if (r_u8(0x80065498 + index) != expected[index]) {
            V8_DEBUG_FPRINTF(stderr, "Unsupported modified pause track format\n");
            abort();
        }
    for (index = 0; index < 3; ++index)
        if (r_u32(0x80065214 + index * 4) != 0) {
            V8_DEBUG_FPRINTF(stderr, "Unsupported modified pause format defaults\n");
            abort();
        }
    arguments[0] = number;
    arguments[1] = 0;
    (void)psx_format_arguments(xport_host_ref(text), xport_guest_ref(0x80065498),
        xport_guest_ref(0x80065214), pause_track_argument, arguments);
}

uint32 sub_80012A90(uint32 font, uint32 player)
{
    PSX_RECT left, right = {160, 0, 72, 15}, question, divider;
    SpuVoiceAttr voice = {0};
    uint16 pitches[24];
    uint8 values[3], limits[3], track_text[8];
    uint32 selection = 2, ticks, input, index, previous, environment, text;
    uint32 controller, input_address, choice, split, camera, clock, result;
    sint32 controller_status;

    FUNCTION_MARKER(0x80012A90, "SLUS_005.10");
    left.x = (sint16)(r_u16(0x80065488) + 8);
    values[0] = r_u8(0x80065BF4);
    values[1] = r_u8(0x80065314) - 1;
    limits[0] = r_u8(0x80065BFC);
    left.y = 0;
    left.w = 72;
    left.h = 15;
    values[2] = 1;
    limits[1] = 2;
    limits[2] = 2;
    (void)sub_80043BE4();
    for (index = 0; index < 24; ++index) {
        voice.voice = 1 << index;
        SpuGetVoiceAttr(&voice);
        pitches[index] = voice.pitch;
        SpuSetVoicePitch(index, 0);
    }
    ticks = 24;
    (void)sub_800128BC();
    environment = 0x8006F208 + (1 - r_u32(0x8006530C)) * 92;
    (void)PutDrawEnv((DRAWENV *)psx_addr(environment, sizeof(DRAWENV)));
    split = r_u32(0x80065314);
    w_u16(0x8006548E, split != 0 ? 76 : 60);
    sub_8001A0AC(0x80065488, 0);
    sub_80019F9C(0x80065488, 0xFFFFFF);
    sub_80019F44(88, 102, 232, 102, 0x808080);
    pause_heading_color(font);
    (void)sub_80019010(font, 1);
    sub_80019A58(font, 0x80065480, 0x80065490, 2, 0, 0);
    input_address = 0x80065930 + (player << 2);

redraw:
    right.y = (sint16)(r_u16(0x8006548A) + 24);
    left.y = right.y;
    pause_choice_color(font, (selection & 255) == 0);
    pause_track_text(track_text, values[0] + 1);
    v8_native_19A58(font, 0x8006549C, &left, 0, 0, 0);
    v8_native_1A0AC(&right, 0);
    v8_native_19A58_host(font, track_text, &right, 2, 0, 0);
    pause_arrows(font, &right);
    if (r_u32(0x80065314) != 0) {
        right.y = (sint16)(right.y + 16);
        left.y = right.y;
        pause_choice_color(font, (selection & 255) == 1);
        v8_native_19A58(font, 0x800654B0, &left, 0, 0, 0);
        v8_native_1A0AC(&right, 0);
        text = values[1] != 0 ? 0x800654B8 : 0x800654C0;
        v8_native_19A58(font, text, &right, 2, 0, 0);
        pause_arrows(font, &right);
    }
    right.y = (sint16)(right.y + 16);
    left.y = right.y;
    pause_choice_color(font, (selection & 255) == 2 && values[2] == 0);
    v8_native_19A58(font, 0x800654C8, &left, 0, 0, 0);
    pause_choice_color(font, (selection & 255) == 2 && values[2] != 0);
    v8_native_19A58(font, 0x800654D0, &right, 1, 0, 0);
    controller = 0x80065C28 + player * 24;
    for (;;) {
        (void)VSync(0);
        (void)sub_800120D4();
        controller_status = r_s16(controller);
        input = r_u32(input_address);
        if (controller_status < 2) {
            w_u8(0x8005687F, player + 49);
            pause_heading_color(font);
            sub_8001A0AC(0x80065490, 0);
            sub_80019A58(font, 0x8005686C, 0x80065490, 2, 0, 0);
            do {
                (void)sub_800120D4();
            } while (r_s16(controller) < 2);
            sub_8001A0AC(0x80065490, 0);
            sub_80019A58(font, 0x80065480, 0x80065490, 2, 0, 0);
            break;
        }
        previous = ticks++;
        if ((previous & 15) == 0 && sub_80043BB4() != 0) {
            pause_heading_color(font);
            do {
                sub_8001A0AC(0x80065490, 0);
                sub_80019A58(font, 0x800654D8, 0x80065490, 2, 0, 0);
                while (sub_80043BB4() != 0) {
                }
                sub_8001A0AC(0x80065490, 0);
                sub_80019A58(font, 0x800654E8, 0x80065490, 2, 0, 0);
            } while (sub_80043AEC() == 0);
            sub_8001A0AC(0x80065490, 0);
            text = r_u32(0x800658B0) == 1 ? 0x800654F8 : 0x80065480;
            sub_80019A58(font, text, 0x80065490, 2, 0, 0);
            limits[0] = r_u8(0x80065BFC);
            values[0] = 0;
            (void)sub_80043CE0(0);
            break;
        }
        if ((input & 0xF8400000) != 0)
            break;
    }
    if ((input & 0x08000000) != 0)
        goto finish;
    if ((input & 0x10000000) != 0 && (selection & 255) != 0) {
        split = r_u32(0x80065314);
        selection -= 1;
        if (split == 0)
            selection = 0;
    }
    if ((input & 0x40000000) != 0 && (selection & 255) < 2) {
        split = r_u32(0x80065314);
        selection += 1;
        if (split == 0)
            selection = 2;
    }
    index = selection & 255;
    if ((sint32)input < 0) {
        if (values[index] != 0)
            values[index] -= 1;
        else
            values[index] = limits[index] != 0 ? limits[index] - 1 : 0;
    }
    if ((input & 0x20000000) != 0)
        values[index] = values[index] < (sint32)limits[index] - 1 ? values[index] + 1 : 0;
    if (index == 0 && r_u32(0x800658B0) >= 2 && (input & 0xA0000000) != 0)
        (void)sub_80043CE0(values[0]);
    if ((input & 0x00400000) == 0 || (selection & 255) != 2)
        goto redraw;
    question.x = 88;
    question.y = 103;
    question.w = 144;
    question.h = (sint16)(r_s16(0x8006548E) - 22);
    choice = 1;
    if (values[2] != 0)
        goto finish;
    pause_heading_color(font);
    sub_8001A0AC(0x80065490, 0);
    v8_native_1A0AC(&question, 0);
    sub_80019A58(font, 0x80065500, 0x80065490, 2, 0, 0);
    do {
        pause_choice_color(font, choice == 0);
        v8_native_19A58(font, 0x80065464, &question, 8, 0, 0);
        pause_choice_color(font, choice != 0);
        v8_native_19A58(font, 0x80065468, &question, 9, 0, 0);
        do {
            (void)sub_800120D4();
            input = r_u32(input_address);
        } while ((input & 0xA8400000) == 0);
        if ((sint32)input < 0)
            choice = 0;
        if ((input & 0x20000000) != 0)
            choice = 1;
    } while ((input & 0x08400000) == 0);
    if (choice != 0 && (input & 0x08000000) == 0) {
        sub_8001A0AC(0x80065490, 0);
        v8_native_1A0AC(&question, 0);
        pause_heading_color(font);
        sub_80019A58(font, 0x80065480, 0x80065490, 2, 0, 0);
        goto redraw;
    }

finish:
    (void)sub_80019010(font, 35);
    if ((input & 0x08000000) != 0)
        values[2] = 1;
    if (values[2] != 0) {
        for (index = 0; index < 24; ++index)
            SpuSetVoicePitch(index, pitches[index]);
        (void)sub_80043C0C();
        if (r_u32(0x80065314) != 0) {
            split = values[1] + 1;
            w_u32(0x80065314, split);
            if (split == 1) {
                (void)ClearImage((PSX_RECT *)psx_addr(0x80065510, sizeof(PSX_RECT)), 0, 0, 0);
                (void)ClearImage((PSX_RECT *)psx_addr(0x80065518, sizeof(PSX_RECT)), 0, 0, 0);
            } else {
                divider.x = 159;
                divider.y = 0;
                divider.w = 2;
                divider.h = 480;
                (void)ClearImage(&divider, 0, 0, 0);
            }
            camera = r_u32(0x80065AD4);
            (void)sub_8003D898(r_u32(camera + 224));
            camera = r_u32(0x80065AD8);
            (void)sub_8003D898(r_u32(camera + 224));
        }
    }
    result = values[2] == 0;
    clock = r_u32(0x80065310);
    w_u32(0x8005FFB4, clock);
    return result;
}

uint32 sub_80043AEC(void)
{
    FUNCTION_MARKER(0x80043AEC, "SLUS_005.10");
    return v8_native_data_media_ready();
}
