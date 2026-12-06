#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "asset_stream.h"
#include "shell_resources.h"
#include "movie.h"
#include "game_diagnostics.h"
#include "psx.h"
#include "xport.h"
#include "xport_trace.h"

SHELL_SESSION shell_session;

FONT *shell_font_create(SHELL_FONT_ID id, uint32 mode)
{
    const SHELL_FONT_SOURCE *src;
    XASSERT((uint32)id < SHELL_FONT_COUNT);
    if ((uint32)id >= SHELL_FONT_COUNT)
        game_fatal("Invalid Shell font selection");
    src = &shell_session.fonts[id];
    return font_create_data(src->data, src->bytes, mode);
}

uint32 game_shell_locked_characters(void)
{
    uint32 result = 0u;
    uint32 flags;
    FUNCTION_MARKER(0x000012F8u, "SHELL.DLL");
    if (campaign_character_progress(0u) != 3u || campaign_character_progress(1u) != 3u)
        result |= 1u << 4;
    if (campaign_character_progress(2u) != 3u || campaign_character_progress(3u) != 3u)
        result |= 1u << 5;
    if (campaign_character_progress(6u) != 3u || campaign_character_progress(7u) != 3u)
        result |= 1u << 10;
    if (campaign_character_progress(8u) != 3u || campaign_character_progress(9u) != 3u)
        result |= 1u << 11;
    if (campaign_character_progress(4u) != 3u || campaign_character_progress(10u) != 3u)
        result |= 1u << 13;
    if (campaign_character_progress(5u) != 3u || campaign_character_progress(11u) != 3u)
        result |= 1u << 14;
    if ((result & 0x6000u) != 0u)
        result |= 0x1000u;
    flags = match_state.cheats;
    if ((flags & 0x40u) != 0u)
        result &= 0xFFFFF000u;
    if ((flags & 0x80u) != 0u)
        result &= 0xFFFFEFFFu;
    if ((flags & 0x100u) != 0u)
        result &= 0xFFFF9FFFu;
    if ((flags & 0x200u) != 0u)
        result = 0u;
    return result;
}

static void shell_fade_to_black(void)
{
    DR_MODE packet = {0};
    uint32 i;
    FUNCTION_MARKER(0x80015FB4, "SLUS_005.10");
    video_setup_bitmap_draw();
    SetDrawMode1(&packet, 1, 1, 0x40);
    DrawPrimNative(&packet, 8);
    i = 0;
    do
    {
        (void)VSync(0);
        video_draw_blended_rect(NULL, 0x101010);
        (void)DrawSync(2);
        i += 16;
    } while (i < 256);
}

const char *game_shell_run(void)
{
    char video_name[64];
    RESOURCE_DATA cursor_data;
    uint32 pad_bits0, pad_bits1, asset, character, flags, prev_flags;
    uint32 selection, bit, stages, result;
    sint32 idx, state;
    uint32 resource_offsets[4], font_idx;

    FUNCTION_MARKER(0x0000C784u, "SHELL.DLL");
    memset(&shell_session, 0, sizeof(shell_session));
    game_flow.shell_active = 1u;
    camera_set_viewport(320u, 240u, 160u, 120u);
    if ((sint8)game_flow.phase == 0)
    {
        for (idx = 11; idx >= 0; --idx)
            campaign_progress.stage_bits[(uint32)idx] = (uint8)(1u);
        /* Preserve the PAD clear mode previously set by card startup */
        (void)ChangeClearPAD(0u);
        (void)input_init();
        /* default to stereo before applying a saved audio preference */
        (void)audio_set_settings(1u, audio_settings.music_volume, audio_settings.effects_volume);
        if (profile_load() < 0)
            GAME_DEBUG_FPRINTF(stderr, "V8: saved profile could not be loaded\n");
#ifdef AP_WEB
    #if 0
        game_movie_play("VIDEO\\ACTLOGO.STR", 1u, 0x08400000u);
    #endif
#else
        game_movie_play("VIDEO\\ACTLOGO.STR", 1u, 0x08400000u);
#endif
        pad_bits0 = input_buttons.pad[0];
        pad_bits1 = input_buttons.pad[1];
        if (((pad_bits0 | pad_bits1) & 0x08000000u) != 0u)
            game_flow.phase = 3u;
        else
        {
            shell_show_logo();
            idx = 0;
            pad_bits0 = input_buttons.pad[0];
            pad_bits1 = input_buttons.pad[1];
            if (((pad_bits0 | pad_bits1) & 0x08400000u) == 0u)
            {
                do
                {
                    ++idx;
                    input_poll();
                    (void)VSync(0);
                    if (idx >= 120)
                        break;
                    pad_bits0 = input_buttons.pad[0];
                    pad_bits1 = input_buttons.pad[1];
                } while (((pad_bits0 | pad_bits1) & 0x08400000u) == 0u);
            }
            shell_fade_to_black();
            pad_bits0 = input_buttons.pad[0];
            pad_bits1 = input_buttons.pad[1];
            if (((pad_bits0 | pad_bits1) & 0x08000000u) != 0u)
                game_flow.phase = 3u;
        }
    }
    state = (sint8)game_flow.phase;
    if (state < 2)
    {
        transition_stop(0u);
        game_movie_play("VIDEO\\INTRO.STR", 1u, 0x08400000u);
    }
    else if (state == 2)
    {
        transition_stop(0u);
        game_movie_play("VIDEO\\INTRO.STR", 1u, 0xFFFFFFFFu);
        pad_bits0 = input_buttons.pad[0];
        if (pad_bits0 != 0u || input_buttons.pad[1] != 0u)
            game_flow.phase = 4u;
    }

    state = (sint8)game_flow.phase;
    shell_session.resource_data = asset_read_file("Shell\\Resource.tbl", &shell_session.resource_bytes);
    if (shell_session.resource_data == NULL || shell_session.resource_bytes < 4u + sizeof(resource_offsets))
        game_fatal("Invalid Shell resource table");
    memcpy(resource_offsets, shell_session.resource_data + 4u, sizeof(resource_offsets));
    for (font_idx = 0u; font_idx < SHELL_FONT_COUNT; ++font_idx)
    {
        SHELL_FONT_SOURCE *src = &shell_session.fonts[font_idx];
        uint32 offset = resource_offsets[font_idx];
        if (offset > shell_session.resource_bytes || shell_session.resource_bytes - offset < 8u)
            game_fatal("Invalid Shell font source");
        src->data = shell_session.resource_data + offset;
        src->bytes = shell_session.resource_bytes - offset;
        src->glyph_height = src->data[6];
    }
    if (resource_offsets[3] > shell_session.resource_bytes)
        game_fatal("Invalid Shell background offset");
    shell_session.background = shell_session.resource_data + resource_offsets[3];
    shell_session.background_bytes = shell_session.resource_bytes - resource_offsets[3];
    cursor_data.data = asset_read_file("Shell\\Cursor.bin", &cursor_data.bytes);
    if (cursor_data.data == NULL)
        game_fatal("Shell\\Cursor.bin");
    shell_session.cursor_model = resource_create_bin(cursor_data);
    shell_session.sound_bank = audio_load_bank("Shell\\Sounds.SND");
    if (state < 4)
    {
        transition_stop(0u);
        idx = 0;
        while (shell_show_start_prompt() == 0u)
        {
            (void)snprintf(video_name, sizeof(video_name), "Video\\Demo%c.str", idx + 0x31);
            (void)game_movie_play(video_name, 1u, 0xFFFFFFFFu);
            idx = (idx + 1) % 5;
        }
        (void)audio_start_effect(1u, shell_session.sound_bank, 8u);
        shell_fade_to_black();
    }

    if ((sint8)game_flow.phase == 4 && (sint8)match_state.mode == 0)
    {
        if (match_result.win != 0u)
        {
            character = ((sint8)match_state.cars[0]);
            prev_flags = campaign_progress.stage_bits[character];
            state = (sint8)match_state.campaign_stage;
            result = shell_lzc(prev_flags);
            if ((uint32)state == 31u - result)
            {
                character = ((sint8)match_state.cars[0]);
                bit = ((sint8)match_state.campaign_stage) & 31u;
                flags = (prev_flags & ~(1u << bit)) | (2u << bit);
                campaign_progress.stage_bits[character] = (uint8)(flags);
                character = ((sint8)match_state.cars[0]);
                stages = campaign_character(character)->stage_count;
                flags = campaign_progress.stage_bits[character];
                if ((sint32)flags >= (sint32)(1u << (stages & 31u)))
                {
                    transition_stop(0u);
                    character = ((sint8)match_state.cars[0]);
                    XASSERT(character < SHELL_CHARACTER_COUNT);
                    (void)game_movie_play(shell_characters[character].movie, 1u, 0x08400000u);
                }
            }
            if (match_result.objective != 0u)
            {
                character = ((sint8)match_state.cars[0]);
                bit = ((sint8)match_state.campaign_stage) & 31u;
                flags = campaign_progress.stage_bits[character];
                campaign_progress.stage_bits[character] = (uint8)(flags | (1u << bit));
            }
            character = ((sint8)match_state.cars[0]);
            flags = campaign_progress.stage_bits[character];
            if (flags != prev_flags)
            {
                stages = campaign_character(character)->stage_count;
                if (flags == (2u << (stages & 31u)) - 1u)
                    match_state.mode = (uint8)(0xFFu);
            }
        }
        if ((sint8)match_state.mode == 0)
        {
            character = ((sint8)match_state.cars[0]);
            result = shell_select_quest(character);
            match_state.arena = (uint8)(result);
            (void)transition_start(1u);
            campaign_prepare_results();
            if ((input_buttons.pad[0] & 0x08400000u) != 0u)
                goto cleanup;
        }
    }

    result = game_shell_locked_characters();
    shell_session.locked_characters = result;
    (void)match_capture_settings(&match_saved_settings);
    /* returning to menu stays inside this session and retains playback */
    (void)audio_play_music(0u);
menu:
    (void)match_restore_settings(&match_saved_settings);
    selection = shell_select_mode();
    (void)transition_start(1u);
    if (selection >= 5u)
        goto menu_finish;
    switch (selection)
    {
        case SHELL_MENU_QUEST:
            goto character_menu;
        case SHELL_MENU_ARCADE:
            goto single_menu;
        case SHELL_MENU_VERSUS:
            goto versus_menu;
        case SHELL_MENU_COOPERATIVE:
            goto cooperative_menu;
        case SHELL_MENU_OPTIONS:
            goto options_menu;
        default:
            goto menu_finish;
    }

character_menu:
    asset = shell_session.locked_characters;
    match_state.mode = (uint8)(0u);
    result = shell_select_car(asset | 0x1000u, 0u);
    match_state.cars[0] = (uint8)(result);
    match_state.cars[1] = (uint8)(0xFFu);
    (void)transition_start(1u);
    if ((input_buttons.pad[0] & 0x00900000u) != 0u)
        goto menu_finish;
    character = ((sint8)match_state.cars[0]);
    result = shell_select_quest(character);
    match_state.arena = (uint8)(result);
    (void)transition_start(1u);
    campaign_prepare_results();
    if ((input_buttons.pad[0] & 0x00100000u) != 0u)
        goto character_menu;
    goto menu_finish;

single_menu:
    asset = shell_session.locked_characters;
    match_state.mode = (uint8)(1u);
    result = shell_select_location(asset);
    match_state.arena = (uint8)(result);
    (void)transition_start(1u);
    pad_bits0 = input_buttons.pad[0];
    pad_bits1 = input_buttons.pad[1];
    if (((pad_bits0 | pad_bits1) & 0x00900000u) != 0u)
        goto menu_finish;
    asset = shell_session.locked_characters;
    result = shell_select_car(asset, 1u);
    match_state.cars[0] = (uint8)(result);
    match_state.cars[1] = (uint8)(0xFFu);
    (void)transition_start(1u);
    if ((input_buttons.pad[0] & 0x00100000u) != 0u)
        goto single_menu;
    goto menu_finish;

versus_menu:
    asset = shell_session.locked_characters;
    match_state.mode = (uint8)(3u);
    result = shell_select_location(asset);
    match_state.arena = (uint8)(result);
    (void)transition_start(1u);
    pad_bits0 = input_buttons.pad[0];
    pad_bits1 = input_buttons.pad[1];
    if (((pad_bits0 | pad_bits1) & 0x00900000u) != 0u)
        goto menu_finish;
    asset = shell_session.locked_characters;
    result = shell_select_dual_cars(asset);
    match_state.cars[0] = (uint8)result;
    match_state.cars[1] = (uint8)(result >> 8);
    (void)transition_start(1u);
    pad_bits0 = input_buttons.pad[0];
    pad_bits1 = input_buttons.pad[1];
    if (((pad_bits0 | pad_bits1) & 0x00100000u) != 0u)
        goto versus_menu;
    goto menu_finish;

cooperative_menu:
    asset = shell_session.locked_characters;
    match_state.mode = (uint8)(4u);
    result = shell_select_location(asset);
    match_state.arena = (uint8)(result);
    (void)transition_start(1u);
    pad_bits0 = input_buttons.pad[0];
    pad_bits1 = input_buttons.pad[1];
    if (((pad_bits0 | pad_bits1) & 0x00900000u) != 0u)
        goto menu_finish;
    asset = shell_session.locked_characters;
    result = shell_select_cooperative_cars(asset);
    match_state.cars[0] = (uint8)result;
    match_state.cars[1] = (uint8)(result >> 8);
    (void)transition_start(1u);
    pad_bits0 = input_buttons.pad[0];
    pad_bits1 = input_buttons.pad[1];
    if (((pad_bits0 | pad_bits1) & 0x00100000u) != 0u)
        goto cooperative_menu;
    goto menu_finish;

options_menu:
    shell_show_options();
    (void)transition_start(1u);
menu_finish:
    pad_bits0 = input_buttons.pad[0];
    pad_bits1 = input_buttons.pad[1];
    if (((pad_bits0 | pad_bits1) & 0x00900000u) != 0u)
        goto menu;
    if ((sint32)selection >= 0)
    {
        match_result.score[1] = 0u;
        match_result.score[0] = 0u;
    }
cleanup:
    resource_destroy(shell_session.cursor_model);
    free(shell_session.resource_data);
    tex_forget_src();
    audio_bank_destroy(shell_session.sound_bank);
    memset(&shell_session, 0, sizeof(shell_session));
    character = ((sint8)match_state.arena);
    game_flow.shell_active = 0u;
    game_flow.phase = 4u;
    return shell_location(character)->path;
}
