#include <stdio.h>
#include <stdlib.h>

#include "game_text.h"
#include "pause_menu.h"
#include "game.h"
#include "game_diagnostics.h"

static const uint8 pause_text_title[] = "PAUSED";
static const uint8 pause_text_track[] = "CD Track";
static const uint8 pause_text_left_arrow[] = "<";
static const uint8 pause_text_right_arrow[] = ">";
static const uint8 pause_text_split[] = "Split";
static const uint8 pause_text_vertical[] = "Vert";
static const uint8 pause_text_horizontal[] = "Horiz";
static const uint8 pause_text_quit[] = "Quit";
static const uint8 pause_text_resume[] = "Resume";
static const uint8 pause_text_confirmation[] = "ARE YOU SURE?";
static uint8 pause_pad_notice[] = "REPLACE CONTROLLER x";
static PSX_RECT pause_panel = {80, 82, 160, 76};
static const PSX_RECT pause_heading = {81, 86, 158, 15};
static PSX_RECT pause_horizontal_dividers[2] = {{0, 119, 320, 2}, {0, 359, 320, 2}};

static void pause_heading_color(FONT *font)
{
    font->tint.r = 128;
    font->tint.g = 128;
    font->tint.b = 0;
}

static void pause_choice_color(FONT *font, uint32 sel)
{
    uint32 color = font->tint.rgbc & 0xFF000000;
    font->tint.rgbc = color | (sel != 0 ? 0x808080 : 0x404040);
}

static void pause_arrows(FONT *font, const PSX_RECT *rect)
{
    font->tint.r = 0;
    font->tint.g = 128;
    font->tint.b = 0;
    font_draw_aligned(font, pause_text_left_arrow, rect, 0, 0, 0);
    font_draw_aligned(font, pause_text_right_arrow, rect, 1, 0, 0);
}

static sint32 pause_track_argument(void *context, PsxFormatArgumentKind kind, PsxFormatArgument *argument)
{
    uint32 *state = context;
    if (kind != PSX_FORMAT_SIGNED_WORD || state[1] != 0)
    {
        GAME_DEBUG_FPRINTF(stderr, "Unsupported pause track format argument\n");
        abort();
    }
    state[1] = 1;
    argument->value = state[0];
    return 1;
}

static void pause_track_text(uint8 *text, uint32 number)
{
    static const uint8 expected[3] = {'%', 'i', 0};
    uint32 arguments[2];
    arguments[0] = number;
    arguments[1] = 0;
    (void)psx_format_arguments(xport_host_ref(text), xport_host_ref((void *)expected), xport_host_ref((void *)text_format_defaults), pause_track_argument, arguments);
}

uint32 pause_menu_run(FONT *font, uint32 player)
{
    PSX_RECT left, right = {160, 0, 72, 15}, question, divider;
    SpuVoiceAttr voice = {0};
    uint16 pitches[24];
    uint8 vals[3], limits[3], track_text[8];
    uint32 selection = 2, input, idx;
    const uint8 *text;
    DRAWENV *environment;
    const PAD_INPUT *pad;
    uint32 choice, split, clock, result;
    sint32 pad_status;

    FUNCTION_MARKER(0x80012A90, "SLUS_005.10");
    left.x = (sint16)((uint16)pause_panel.x + 8);
    vals[0] = audio_playback.music_track;
    vals[1] = (uint8)video_state.split_layout - 1;
    limits[0] = audio_playback.music_track_count;
    left.y = 0;
    left.w = 72;
    left.h = 15;
    vals[2] = 1;
    limits[1] = 2;
    limits[2] = 2;
    (void)audio_pause_music();
    for (idx = 0; idx < 24; ++idx)
    {
        voice.voice = 1 << idx;
        SpuGetVoiceAttr(&voice);
        pitches[idx] = voice.pitch;
        SpuSetVoicePitch(idx, 0);
    }
    (void)frame_wait_for_flip();
    environment = &video_state.draw_env[1u - video_state.scene_buffer_idx];
    (void)PutDrawEnv(environment);
    split = video_state.split_layout;
    pause_panel.h = split != 0 ? 76 : 60;
    video_draw_solid_rect(&pause_panel, 0);
    video_draw_border(&pause_panel, 0xFFFFFF);
    video_draw_line(88, 102, 232, 102, 0x808080);
    pause_heading_color(font);
    (void)font_set_mode(font, 1);
    font_draw_aligned(font, pause_text_title, &pause_heading, 2, 0, 0);

redraw:
    right.y = (sint16)((uint16)pause_panel.y + 24);
    left.y = right.y;
    pause_choice_color(font, (selection & 255) == 0);
    pause_track_text(track_text, vals[0] + 1);
    font_draw_aligned(font, pause_text_track, &left, 0, 0, 0);
    video_draw_solid_rect(&right, 0);
    font_draw_aligned(font, track_text, &right, 2, 0, 0);
    pause_arrows(font, &right);
    if (video_state.split_layout != 0)
    {
        right.y = (sint16)(right.y + 16);
        left.y = right.y;
        pause_choice_color(font, (selection & 255) == 1);
        font_draw_aligned(font, pause_text_split, &left, 0, 0, 0);
        video_draw_solid_rect(&right, 0);
        text = vals[1] != 0 ? pause_text_vertical : pause_text_horizontal;
        font_draw_aligned(font, text, &right, 2, 0, 0);
        pause_arrows(font, &right);
    }
    right.y = (sint16)(right.y + 16);
    left.y = right.y;
    pause_choice_color(font, (selection & 255) == 2 && vals[2] == 0);
    font_draw_aligned(font, pause_text_quit, &left, 0, 0, 0);
    pause_choice_color(font, (selection & 255) == 2 && vals[2] != 0);
    font_draw_aligned(font, pause_text_resume, &right, 1, 0, 0);
    pad = &pad_input[player];
    for (;;)
    {
        (void)VSync(0);
        (void)input_poll();
        pad_status = pad->type;
        input = input_buttons.pad[player];
        if (pad_status < 2)
        {
            pause_pad_notice[19] = player + 49;
            pause_heading_color(font);
            video_draw_solid_rect(&pause_heading, 0);
            font_draw_aligned(font, pause_pad_notice, &pause_heading, 2, 0, 0);
            do
            {
                (void)input_poll();
            } while (pad->type < 2);
            video_draw_solid_rect(&pause_heading, 0);
            font_draw_aligned(font, pause_text_title, &pause_heading, 2, 0, 0);
            break;
        }

        if ((input & 0xF8400000) != 0)
            break;
    }
    if ((input & 0x08000000) != 0)
        goto finish;
    if ((input & 0x10000000) != 0 && (selection & 255) != 0)
    {
        split = video_state.split_layout;
        selection -= 1;
        if (split == 0)
            selection = 0;
    }
    if ((input & 0x40000000) != 0 && (selection & 255) < 2)
    {
        split = video_state.split_layout;
        selection += 1;
        if (split == 0)
            selection = 2;
    }
    idx = selection & 255;
    if ((sint32)input < 0)
    {
        if (vals[idx] != 0)
            vals[idx] -= 1;
        else
            vals[idx] = limits[idx] != 0 ? limits[idx] - 1 : 0;
    }
    if ((input & 0x20000000) != 0)
        vals[idx] = vals[idx] < limits[idx] - 1 ? vals[idx] + 1 : 0;
    if (idx == 0 && audio_playback.media_format >= 2 && (input & 0xA0000000) != 0)
        (void)audio_play_music(vals[0]);
    if ((input & 0x00400000) == 0 || (selection & 255) != 2)
        goto redraw;
    question.x = 88;
    question.y = 103;
    question.w = 144;
    question.h = (sint16)(pause_panel.h - 22);
    choice = 1;
    if (vals[2] != 0)
        goto finish;
    pause_heading_color(font);
    video_draw_solid_rect(&pause_heading, 0);
    video_draw_solid_rect(&question, 0);
    font_draw_aligned(font, pause_text_confirmation, &pause_heading, 2, 0, 0);
    do
    {
        pause_choice_color(font, choice == 0);
        font_draw_aligned(font, game_text_yes, &question, 8, 0, 0);
        pause_choice_color(font, choice != 0);
        font_draw_aligned(font, game_text_no, &question, 9, 0, 0);
        do
        {
            (void)input_poll();
            input = input_buttons.pad[player];
        } while ((input & 0xA8400000) == 0);
        if ((sint32)input < 0)
            choice = 0;
        if ((input & 0x20000000) != 0)
            choice = 1;
    } while ((input & 0x08400000) == 0);
    if (choice != 0 && (input & 0x08000000) == 0)
    {
        video_draw_solid_rect(&pause_heading, 0);
        video_draw_solid_rect(&question, 0);
        pause_heading_color(font);
        font_draw_aligned(font, pause_text_title, &pause_heading, 2, 0, 0);
        goto redraw;
    }

finish:
    (void)font_set_mode(font, 35);
    if ((input & 0x08000000) != 0)
        vals[2] = 1;
    if (vals[2] != 0)
    {
        for (idx = 0; idx < 24; ++idx)
            SpuSetVoicePitch(idx, pitches[idx]);
        (void)audio_resume_music();
        if (video_state.split_layout != 0)
        {
            split = vals[1] + 1;
            video_state.split_layout = split;
            if (split == 1)
            {
                (void)ClearImage(&pause_horizontal_dividers[0], 0, 0, 0);
                (void)ClearImage(&pause_horizontal_dividers[1], 0, 0, 0);
            }
            else
            {
                divider.x = 159;
                divider.y = 0;
                divider.w = 2;
                divider.h = 480;
                (void)ClearImage(&divider, 0, 0, 0);
            }
            (void)follow_camera_set_viewport(level_objects.player[PLAYER_SLOT_0]->camera);
            (void)follow_camera_set_viewport(level_objects.player[PLAYER_SLOT_1]->camera);
        }
    }
    result = vals[2] == 0;
    clock = game_clock.sim_tick;
    game_clock.vblank_tick = clock;
    return result;
}
