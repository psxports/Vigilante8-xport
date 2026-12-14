#include <stdio.h>
#include <stdlib.h>

#include "text.h"
#include "pause.h"
#include "game.h"
#include "hd.h"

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
static PSX_RECT pause_horizontal_dividers[2] = {
    {0, 119, 320, 2},
    {0, 359, 320, 2},
};

static void pause_heading_color(FONT *font)
{
    font->tint.r = 128;
    font->tint.g = 128;
    font->tint.b = 0;
}

static void pause_choice_color(FONT *font, uint32 sel)
{
    font->tint.rgbc = font->tint.rgbc & 0xFF000000 | (sel != 0 ? 0x808080 : 0x404040);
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
    XASSERT((kind == PSX_FORMAT_SIGNED_WORD) && (state[1] == 0));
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
    psx_format_arguments(xport_host_ref(text), xport_host_ref((void *)expected), xport_host_ref((void *)text_format_defaults), pause_track_argument, arguments);
}

static void pause_draw(FONT *font, const uint8 vals[3], uint32 selection, sint32 confirming, uint32 choice, sint32 disconnected, uint32 player)
{
    PSX_RECT left = {88, 106, 72, 15}, right = {160, 106, 72, 15};
    PSX_RECT question = {88, 103, 144, 0};
    uint8 track_text[8];
    const uint8 *title = confirming ? pause_text_confirmation : pause_text_title;
    if (disconnected)
    {
        pause_pad_notice[19] = player + 49;
        title = pause_pad_notice;
    }
    video_draw_solid_rect(&pause_panel, 0);
    video_draw_border(&pause_panel, 0xFFFFFF);
    video_draw_line(88, 102, 232, 102, 0x808080);
    pause_heading_color(font);
    font_draw_aligned(font, title, &pause_heading, 2, 0, 0);
    if (confirming)
    {
        question.h = pause_panel.h - 22;
        pause_choice_color(font, choice == 0);
        font_draw_aligned(font, game_text_yes, &question, 8, 0, 0);
        pause_choice_color(font, choice != 0);
        font_draw_aligned(font, game_text_no, &question, 9, 0, 0);
        return;
    }
    pause_choice_color(font, selection == 0);
    pause_track_text(track_text, vals[0] + 1);
    font_draw_aligned(font, pause_text_track, &left, 0, 0, 0);
    font_draw_aligned(font, track_text, &right, 2, 0, 0);
    pause_arrows(font, &right);
    if (video_state.split_layout != 0)
    {
        right.y += 16;
        left.y = right.y;
        pause_choice_color(font, selection == 1);
        font_draw_aligned(font, pause_text_split, &left, 0, 0, 0);
        font_draw_aligned(font, vals[1] != 0 ? pause_text_vertical : pause_text_horizontal, &right, 2, 0, 0);
        pause_arrows(font, &right);
    }
    right.y += 16;
    left.y = right.y;
    pause_choice_color(font, selection == 2 && vals[2] == 0);
    font_draw_aligned(font, pause_text_quit, &left, 0, 0, 0);
    pause_choice_color(font, selection == 2 && vals[2] != 0);
    font_draw_aligned(font, pause_text_resume, &right, 1, 0, 0);
}

uint32 pause_menu_run(FONT *font, uint32 player)
{
    PSX_RECT divider;
    SpuVoiceAttr voice = {0};
    uint16 pitches[24];
    uint8 vals[3], limits[3];
    uint32 selection = 2, input = 0, idx, choice = 1, split, result, due, step;
    sint32 dirty = 1, confirming = 0, disconnected = 0, reset, paused = 0;
    HD_CLOCK clock;
    FUNCTION_MARKER(0x80012A90, "SLUS_005.10");
    vals[0] = audio_playback.music_track;
    vals[1] = (uint8)video_state.split_layout - 1;
    vals[2] = 1;
    limits[0] = audio_playback.music_track_count;
    limits[1] = limits[2] = 2;
    audio_pause_music();
    for (idx = 0; idx < 24; ++idx)
    {
        voice.voice = 1 << idx;
        SpuGetVoiceAttr(&voice);
        pitches[idx] = voice.pitch;
        SpuSetVoicePitch(idx, 0);
    }
    if (!hd_pause_begin())
    {
        XASSERT(0);
        vals[2] = 0;
        goto finish;
    }
    paused = 1;
    pause_panel.h = video_state.split_layout != 0 ? 76 : 60;
    font_set_mode(font, 1);
    hd_clock_reset(&clock, xport_frame(), 1);
    for (;;)
    {
        xport_poll();
        if (hd_pause_mode())
        {
            dirty = 1;
            hd_clock_reset(&clock, xport_frame(), 1);
        }
        due = hd_clock_due(&clock, xport_frame(), &reset);
        for (step = 0; step < due; ++step)
        {
            hd_clock_step(&clock);
            input_poll();
            input = input_buttons.pad[player];
            if (pad_input[player].type < 2)
            {
                dirty |= !disconnected;
                disconnected = 1;
                continue;
            }
            if (disconnected)
            {
                disconnected = 0;
                dirty = 1;
                continue;
            }
            if ((input & 0x08000000) != 0)
            {
                vals[2] = 1;
                goto finish;
            }
            if (confirming)
            {
                if ((sint32)input < 0)
                    choice = 0;
                if ((input & 0x20000000) != 0)
                    choice = 1;
                if ((input & 0x00400000) != 0)
                {
                    if (choice == 0)
                        goto finish;
                    confirming = 0;
                }
                dirty |= (input & 0xA0400000) != 0;
                continue;
            }
            if ((input & 0xF0400000) == 0)
                continue;
            dirty = 1;
            if ((input & 0x10000000) != 0 && selection != 0)
                selection = video_state.split_layout == 0 ? 0 : selection - 1;
            if ((input & 0x40000000) != 0 && selection < 2)
                selection = video_state.split_layout == 0 ? 2 : selection + 1;
            if ((sint32)input < 0)
                vals[selection] = vals[selection] != 0 ? vals[selection] - 1 : limits[selection] != 0 ? limits[selection] - 1 : 0;
            if ((input & 0x20000000) != 0)
                vals[selection] = vals[selection] < limits[selection] - 1 ? vals[selection] + 1 : 0;
            if (selection == 0 && audio_playback.media_format >= 2 && (input & 0xA0000000) != 0)
                audio_play_music(vals[0]);
            if ((input & 0x00400000) != 0 && selection == 2)
            {
                if (vals[2] != 0)
                    goto finish;
                confirming = 1;
                choice = 1;
            }
        }
        if (dirty)
        {
            if (!hd_pause_ui_begin(&video_state.draw_env[1 - video_state.scene_buffer_idx]))
            {
                XASSERT(0);
                vals[2] = 0;
                goto finish;
            }
            pause_draw(font, vals, selection, confirming, choice, disconnected, player);
            if (!hd_pause_ui_end())
            {
                XASSERT(0);
                vals[2] = 0;
                goto finish;
            }
            dirty = 0;
        }
        if (!hd_pause_present())
        {
            XASSERT(0);
            vals[2] = 0;
            goto finish;
        }
    }
finish:
    if (paused)
    {
        if (vals[2] == 0 && !hd_pause_transition_source())
            XASSERT(0);
        hd_pause_end();
    }
    font_set_mode(font, 35);
    if (vals[2] != 0)
    {
        for (idx = 0; idx < 24; ++idx)
        {
            SpuSetVoicePitch(idx, pitches[idx]);
        }
        audio_resume_music();
        if (video_state.split_layout != 0)
        {
            split = vals[1] + 1;
            video_state.split_layout = split;
            if (split == 1)
            {
                ClearImage(&pause_horizontal_dividers[0], 0, 0, 0);
                ClearImage(&pause_horizontal_dividers[1], 0, 0, 0);
            }
            else
            {
                divider.x = 159;
                divider.y = 0;
                divider.w = 2;
                divider.h = 480;
                ClearImage(&divider, 0, 0, 0);
            }
            follow_camera_set_viewport(level_objects.player[PLAYER_SLOT_0]->camera);
            follow_camera_set_viewport(level_objects.player[PLAYER_SLOT_1]->camera);
        }
    }
    result = vals[2] == 0;
    game_clock.vblank_tick = game_clock.sim_tick;
    return result;
}
