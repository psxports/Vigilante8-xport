#include <string.h>
#include <stdlib.h>

#include "game.h"
#include "game_diagnostics.h"
#include "psx.h"
#include "psx_spu.h"
#include "psx_gpu.h"
#include "xport.h"
#include "asset_stream.h"
#include "xport_trace.h"
#if defined(_WIN32) && defined(_DEBUG)
    #include <crtdbg.h>
#endif

/* use the SDK native standard GPU */
const uint32 xport_gpu_graph_type_address = 0u;

static const uint8 match_start_prompt[] = {0x50u, 0x72u, 0x65u, 0x73u, 0x73u, 0x20u, 0x01u, 0x20u, 0x20u, 0x80u, 0x82u, 0x01u, 0x80u, 0x80u, 0x80u, 0x20u, 0x74u, 0x6Fu, 0x20u, 0x73u, 0x74u, 0x61u, 0x72u, 0x74u, 0x2Eu, 0x2Eu, 0x2Eu, 0x00u};
static const uint8 demo_loading_text[] = {0x4Cu, 0x6Fu, 0x61u, 0x64u, 0x69u, 0x6Eu, 0x67u, 0x20u, 0x44u, 0x65u, 0x6Du, 0x6Fu, 0x20u, 0x4Cu, 0x65u, 0x76u, 0x65u, 0x6Cu, 0x00u};
static const uint8 empty_loading_text[] = {0x00u};
static const uint8 demo_caption[] = {0x44u, 0x45u, 0x4Du, 0x4Fu, 0x20u, 0x4Du, 0x4Fu, 0x44u, 0x45u, 0x00u};
static const PSX_RECT match_start_area = {0, 194, 218, 12};
static const PSX_RECT demo_caption_area = {0, 0, 320, 240};

static sint32 game_init(void);
static uint32 game_require_data(void);
static uint32 game_run(void);

static sint32 game_start(void)
{
    FUNCTION_MARKER(0x800116B4u, "SLUS_005.10");
    input_buttons.held = 0;
    input_buttons.pad[0] = 0;
    input_buttons.pad[1] = 0;
    memset(pad_rumble, 0, sizeof(pad_rumble));
    memset(&input_queue, 0, sizeof(input_queue));
    memset(pad_input, 0, sizeof(pad_input));
    memset(&campaign_progress, 0, sizeof(campaign_progress));
    game_clock.anim_tick = 0;
    game_clock.vblank_tick = 0u;
    game_clock.use_vblank_ticks = 1u;
    frame_callbacks.flip_prev = NULL;
    frame_callbacks.transition_prev = NULL;
    frame_callbacks.disp = NULL;
    frame_callbacks.ordering = NULL;
    memset(video_state.draw_env, 0, sizeof(video_state.draw_env));
    memset(video_state.disp_env, 0, sizeof(video_state.disp_env));
    video_ordering_reset();
    memset(&match_saved_settings, 0, sizeof(match_saved_settings));
    match_state.arena = 0;
    memset(&input_replay, 0, sizeof(input_replay));
    video_discard_deferred();
    asset_stream_reset();
    free(main_font);
    free(level_font);
    main_font = NULL;
    level_font = NULL;
    vram_destroy();
    memset(&camera_view, 0, sizeof(camera_view));
    memset(&background_packets, 0, sizeof(background_packets));
    scene_flash_color = 0u;
    memset(&background_tex, 0, sizeof(background_tex));
    memset(&fallback_tex, 0, sizeof(fallback_tex));
    memset(&tex_upload_state, 0, sizeof(tex_upload_state));
    level_tex_upload = NULL;
    hud_reset();
    memset(&shell_session, 0, sizeof(shell_session));
    memset(&audio_playback, 0, sizeof(audio_playback));
    audio_playback.media_format = 4;
    memset(&lighting, 0, sizeof(lighting));
    memset(&level_sun_dir, 0, sizeof(level_sun_dir));
    match_state.cheats = 0;
    match_state.campaign_stage = 0;
    match_result.objective = 0;
    match_result.ticks = 0;
    memset(match_result.score, 0, sizeof(match_result.score));
    match_result.event_count = 0;
    match_result.unlocked_car = 0;
    memset(&level_colors, 0, sizeof(level_colors));
    navigation_reset();
    terrain_reset();
    terrain_reset_surfaces();
    memset(&terrain_tex, 0, sizeof(terrain_tex));
    memset(&terrain_render, 0, sizeof(terrain_render));
    transition_reset();
    game_flow.special_effect_count = 0;
    memset(&game_flow.level_parameters, 0, sizeof(game_flow.level_parameters));
    memset(&game_flow.level_bounds, 0, sizeof(game_flow.level_bounds));
    memset(&game_flow.pickups, 0, sizeof(game_flow.pickups));
    return game_init();
}

sint32 audio_bind_disc_toc(void);

void xport_main(void)
{
#if defined(_WIN32) && defined(_DEBUG)
    if (getenv("V8_NO_CRITICAL_DIALOGS"))
    {
        _CrtSetReportMode(_CRT_ERROR, _CRTDBG_MODE_FILE);
        _CrtSetReportFile(_CRT_ERROR, _CRTDBG_FILE_STDERR);
        _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
        _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
        _set_abort_behavior(0u, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
    }
#endif
    psx_root_counter_bind_clock(NULL, NULL);
    if (!audio_bind_disc_toc())
        return;
    spu_mmio_initialize();
    xport_memory_bind_mmio(0x1F801C00u, 512u, spu_mmio_read, spu_mmio_write, NULL);
    game_bind_events();
    game_start();
}

static sint32 game_init(void)
{
    uint32 counter;
    sint32 event;

    FUNCTION_MARKER(0x80015098, "SLUS_005.10");
    game_require_data();
    ResetGraph(0);
    SetGraphDebug(0);
    InitGeom();
    counter = GetRCnt(0xF2000002);
    random_seed(counter);
    SetRCnt(0xF2000002, 0xFFFF, 0x1000);
    xport_bios_enter_critical();
    event = OpenEvent(0xF2000002, 2, 0x1000, game_timer_overflow);
    EnableEvent(event);
    xport_bios_exit_critical();
    game_run();
    return 0;
}

static uint32 game_require_data(void)
{
    static const char *required[] = {"QUEST.BIN"};
    size_t bytes;
    uint32 idx;
    FUNCTION_MARKER(0x80015E8Cu, "SLUS_005.10");
    for (idx = 0; idx < sizeof(required) / sizeof(required[0]); ++idx)
        if (!xport_cd_file_size_native(required[idx], "DATA", &bytes) || bytes == 0)
        {
            GAME_DEBUG_FPRINTF(stderr, "V8: required DATA asset is missing: %s\n", required[idx]);
            abort();
        }
    return 1;
}

static uint32 game_run(void)
{
    static TILE split_divider_tiles[2][2];
    static sint32 split_dividers_registered;
    char filename[64];
    const char *sel_level;
    const char *speech_filename;
    PSX_RECT clear_rect;
    DRAWENV *draw_env;
    uint32 restart_flag = 0u, quit_countdown;
    FOLLOW_CAMERA *camera0, *camera1, *sel_camera;
    uint32 accumulated_flags;
    TILE *tile;
    uint32 *ordering = &video_state.overlay_ordering;
    const uint8 *string;
    FONT_OVERLAY *overlay;
    uint32 mask, idx;
    VEHICLE *vehicle0, *vehicle1, *sel, *other;
    OBJECT *target;
    uint32 sel_view, view0, view1;
    uint32 ticks, i, flags0, flags1, val, value2, a, b, c;
    sint32 height, offset_x, offset_y;
    FUNCTION_MARKER(0x80013CACu, "SLUS_005.10");
    if (!split_dividers_registered)
    {
        if (!gpu_register_packet_range(split_divider_tiles, sizeof(split_divider_tiles)) || !gpu_register_packet_range(&video_state.overlay_ordering, sizeof(video_state.overlay_ordering)) || !gpu_register_packet_range(video_state.draw_env, sizeof(video_state.draw_env)) || !gpu_register_packet_range(&background_packets, sizeof(background_packets)))
        {
            GAME_DEBUG_FPRINTF(stderr, "V8: cannot register main GPU packets\n");
            abort();
        }
        split_dividers_registered = 1;
    }
    for (idx = 0u; idx < 2u; ++idx)
    {
        tile = &split_divider_tiles[idx][0];
        *tile = (TILE){0};
        setTile(tile);
        setXY0(tile, idx == 0u ? 0 : 159, idx == 0u ? 119 : 0);
        setWH(tile, idx == 0u ? 320 : 2, idx == 0u ? 2 : 240);
        split_divider_tiles[idx][1] = *tile;
    }
    SetDefDrawEnv(&video_state.draw_env[0], 0, 0, 320, 240);
    SetDefDrawEnv(&video_state.draw_env[1], 0, 240, 320, 240);
    SetDefDrawEnv(&video_state.draw_env[2], 0, 0, 320, 119);
    SetDefDrawEnv(&video_state.draw_env[3], 0, 240, 320, 119);
    SetDefDrawEnv(&video_state.draw_env[4], 0, 121, 320, 119);
    SetDefDrawEnv(&video_state.draw_env[5], 0, 361, 320, 119);
    SetDefDrawEnv(&video_state.draw_env[6], 0, 0, 159, 240);
    SetDefDrawEnv(&video_state.draw_env[7], 0, 240, 159, 240);
    SetDefDrawEnv(&video_state.draw_env[8], 161, 0, 159, 240);
    SetDefDrawEnv(&video_state.draw_env[9], 161, 240, 159, 240);
    SetDefDispEnv(&video_state.disp_env[0], 0, 240, 320, 240);
    SetDefDispEnv(&video_state.disp_env[1], 0, 0, 320, 240);
    video_discard_deferred();
    audio_init();
    scene_initialize_flash();
restart:
    overlay = NULL;
    quit_countdown = 120u;
    campaign_load();
    scene_init(64u);
    if (restart_flag == 0u)
    {
        sel_level = game_shell_run();
        if (sel_level == NULL)
            sel_level = "";
        strcpy(filename, sel_level);
        if ((uint8)filename[0] == 0u)
            return 0u;
    }
    offset_x = game_options.scr_x;
    offset_y = game_options.scr_y;
    restart_flag = 0u;
    video_state.disp_env[1].screen.x = (sint16)offset_x;
    video_state.disp_env[0].screen.x = (sint16)offset_x;
    video_state.disp_env[1].screen.y = (sint16)offset_y;
    video_state.disp_env[0].screen.y = (sint16)offset_y;
    flare_initialize();
    mask = 0xE000u;
    for (idx = 0u; idx < 8u; ++idx)
        if (idx < 2u || (sint8)match_state.opponent_flags[idx - 2u] != 0)
            mask |= 1u << ((((sint8)match_state.cars[idx])) & 31u);
    level_prepare_resources(mask);
    audio_playback.main_bank = audio_load_bank("Sounds\\Main.SND");
    uint32 main_font_bytes = 0u;
    uint8 *main_font_data = asset_read_file("Misc\\Game.FNT", &main_font_bytes);
    if (main_font_data == NULL)
        (void)game_fatal("Misc\\Game.FNT");
    transition_stop(0u);
    vram_initialize_playfield(1u);
    FONT *main_font_instance = font_create_data(main_font_data, main_font_bytes, 35u);
    free(main_font_data);
    tex_forget_src();
    main_font = main_font_instance;
    (void)hud_load_assets();
    if ((sint8)match_state.mode == 5)
        random_seed(0xBB40E64Du);
    val = match_state.mode;
    hud_messages[2].lifetime = 0;
    hud_messages[1].lifetime = 0;
    hud_messages[0].lifetime = 0;
    value2 = (val - 3u < 2u) ? 2u : 0u;
    video_state.split_layout = value2;
    video_state.lod_scale = value2 != 0u ? 0xABu : 0xFFu;
    view0 = 1u;
    view1 = 1u;
    if (val == 0u)
    {
        const CAMPAIGN_STAGE *stage;
        b = (((sint8)match_state.cars[0]));
        c = (((sint8)match_state.campaign_stage));
        stage = campaign_stage(b, c);
        string = stage->briefing;
        a = (uint16)stage->objective_id_min;
        b = (uint16)stage->objective_id_max;
        campaign_target_range.min = a;
        campaign_target_range.max = b;
        value2 = stage->loading_variant;
    }
    else
    {
        string = input_replay.mode != 0u ? demo_loading_text : empty_loading_text;
        value2 = 0u;
    }
    level_enter(filename, string, value2);
    campaign_release();
    game_clock.sim_tick = 0u;
    object_animate_list(0u);
    if ((sint8)match_state.mode == 0)
    {
        video_draw_solid_rect(&match_start_area, 0u);
        font_draw(main_font, match_start_prompt, 16u, 192u);
        do
        {
            input_poll();
        } while ((input_buttons.pad[0] & 0x40u) == 0u);
    }
    vehicle0 = level_objects.player[PLAYER_SLOT_0];
    vehicle1 = level_objects.player[PLAYER_SLOT_1];
    camera1 = 0u;
    camera0 = vehicle0->camera;
    if (vehicle1 != 0u)
        camera1 = vehicle1->camera;
    clear_rect.x = 0;
    clear_rect.y = 0;
    clear_rect.w = 320;
    clear_rect.h = 480;
    ClearImage(&clear_rect, 0u, 0u, 0u);
    game_clock.vblank_tick = 1u;
    match_result.ticks = 0u;
    game_clock.frame_count = 0u;
next_frame:
    game_clock.frame_count += 1u;
    flags0 = 0u;
    flags1 = 0u;
    accumulated_flags = 0u;
    ticks = 2u;
    if (input_replay.mode == 0u)
        ticks = game_clock.use_vblank_ticks != 0u ? game_clock.vblank_tick - game_clock.sim_tick : 1u;
    for (i = 0u; i < ticks; ++i)
    {
        input_poll();
        val = game_clock.sim_tick + 1u;
        game_clock.sim_tick = val;
        game_clock.anim_tick = ((uint16)val);
        object_run_updates(i == ticks - 1u ? ticks : 0u);
        object_run_scheduled(game_clock.sim_tick);
        col_update();
        if ((pad_input[0].buttons & 0x800000u) != 0u)
            view0 = 3u - view0;
        if (level_objects.player[PLAYER_SLOT_1] != 0u && (pad_input[1].buttons & 0x800000u) != 0u)
            view1 = 3u - view1;
        flags0 |= input_buttons.pad[0];
        flags1 = accumulated_flags | input_buttons.pad[1];
        accumulated_flags = flags1;
    }
    object_animate_list((uint16)game_clock.sim_tick);
    vehicle0 = level_objects.player[PLAYER_SLOT_0];
    val = video_state.scene_buffer_idx;
    a = vehicle0->rigid.object.health;
    video_state.scene_buffer_idx = 1u - val;
    if (a == 0u)
        view0 = 0u;
    else if (view0 == 2u && (vehicle0->rigid.object.flags & 0x1000000u) != 0u)
        view0 = 1u;
    vehicle1 = level_objects.player[PLAYER_SLOT_1];
    if (vehicle1 != 0u)
    {
        if (vehicle1->rigid.object.health == 0u)
            view1 = 0u;
        else if (view1 == 2u && (vehicle1->rigid.object.flags & 0x1000000u) != 0u)
            view1 = 1u;
    }
    val = video_state.split_layout;
    if (val != 0u)
    {
        if (val == 1u)
            camera_set_viewport(320u, 120u, 160u, 60u);
        else
            camera_set_viewport(160u, 240u, 80u, 120u);
        video_select_buffer(0u);
        vehicle1 = level_objects.player[PLAYER_SLOT_1];
        val = vehicle1->rigid.object.flags;
        if ((val & 0x1000000u) == 0u)
            vehicle1->rigid.object.flags = val & ~2u;
        target = &camera0->object;
        if (view0 == 2u)
        {
            vehicle0 = level_objects.player[PLAYER_SLOT_0];
            target = vehicle0->nodes[VEHICLE_NODE_WEAPON_MOUNT];
            vehicle0->rigid.object.flags = vehicle0->rigid.object.flags | 2u;
        }
        height = (sint16)camera0->mode;
        camera_set_object(target, height);
        memcpy(&camera_view.saved_view[0], &camera_view.view, sizeof(camera_view.view));
        scene_draw();
        ClearOTagR(ordering, 1);
        if (hud_message_draw(&hud_messages[0], main_font, ordering, ticks) != 0u || overlay != 0u)
        {
            if (overlay != 0u)
                font_overlay_attach(overlay, ordering);
            tile = &split_divider_tiles[video_state.split_layout - 1u][video_state.scene_buffer_idx];
            AddPrim(ordering, tile);
            draw_env = &video_state.draw_env[1u - video_state.scene_buffer_idx];
            SetDrawEnv(&draw_env->dr_env, draw_env);
            AddPrim(ordering, &draw_env->dr_env);
        }
        else if (match_result.ticks != 0u && hud_messages[0].lifetime == 0 && hud_messages[1].lifetime == 0 && hud_messages[2].lifetime == 0)
        {
            if (audio_playback.media_format == 4u)
            {
                speech_filename = match_result.win != 0u || (sint8)match_state.mode == 3 ? "Sounds\\Victory.xa" : "Sounds\\Defeat.xa";
                idx = (sint8)match_state.mode == 3 ? (level_objects.player[PLAYER_SLOT_0]->rigid.object.health == 0u) : 0u;
                audio_play_speech(speech_filename, ((sint8)match_state.cars[idx]));
            }
            overlay = results_build_overlay(main_font);
        }
        if (view1 != 0u)
            hud_draw(level_objects.player[PLAYER_SLOT_1], (video_state.split_layout << 1) | 1u, ordering);
        hud_draw_target_markers(level_objects.player[PLAYER_SLOT_1], &camera_view.saved_view[1], ordering);
        hud_message_draw(&hud_messages[2], main_font, ordering, ticks);
        DrawSync(0);
        draw_env = &video_state.draw_env[((video_state.split_layout << 2) - (video_state.scene_buffer_idx - 1u))];
        flare_flush(draw_env->clip.x, draw_env->clip.y, ordering);
        frame_submit(&video_state.disp_env[video_state.scene_buffer_idx], &video_state.draw_env[4u * video_state.split_layout + video_state.scene_buffer_idx - 2u], ordering, video_state.ordering + 4095u);
        video_select_buffer(1u);
        vehicle0 = level_objects.player[PLAYER_SLOT_0];
        val = vehicle0->rigid.object.flags;
        if ((val & 0x1000000u) == 0u)
            vehicle0->rigid.object.flags = val & ~2u;
        target = &camera1->object;
        if (view1 == 2u)
        {
            vehicle1 = level_objects.player[PLAYER_SLOT_1];
            target = vehicle1->nodes[VEHICLE_NODE_WEAPON_MOUNT];
            vehicle1->rigid.object.flags = vehicle1->rigid.object.flags | 2u;
        }
        height = (sint16)camera1->mode;
        camera_set_object(target, height);
        memcpy(&camera_view.saved_view[1], &camera_view.view, sizeof(camera_view.view));
        scene_draw();
        ClearOTagR(ordering, 1);
        if (view0 != 0u)
            hud_draw(level_objects.player[PLAYER_SLOT_0], 2u * video_state.split_layout, ordering);
        hud_draw_target_markers(level_objects.player[PLAYER_SLOT_0], &camera_view.saved_view[0], ordering);
        hud_message_draw(&hud_messages[1], main_font, ordering, ticks);
        frame_wait_for_flip();
        DrawSync(0);
        draw_env = &video_state.draw_env[(4u * video_state.split_layout + video_state.scene_buffer_idx - 2u)];
        flare_flush(draw_env->clip.x, draw_env->clip.y, ordering);
        DrawOTag(ordering);
        DrawSync(0);
        if ((sint16)(uint16)pad_input[0].type < 2)
            flags0 |= 0x8000000u;
        if ((sint16)(uint16)pad_input[1].type < 2)
            accumulated_flags = accumulated_flags | 0x8000000u;
        PutDrawEnv(&video_state.draw_env[4u * video_state.split_layout + video_state.scene_buffer_idx]);
        DrawOTag(video_state.ordering + 4095u);
    }
    else
    {
        val = (((sint8)match_state.mode));
        if ((sint32)val < 3 || (vehicle0 = level_objects.player[PLAYER_SLOT_0], vehicle0->rigid.object.health != 0u))
        {
            other = level_objects.player[PLAYER_SLOT_1];
            sel = level_objects.player[PLAYER_SLOT_0];
            sel_view = view0;
        }
        else
        {
            other = vehicle0;
            sel = level_objects.player[PLAYER_SLOT_1];
            sel_view = view1;
        }
        if (other != 0u)
        {
            val = other->rigid.object.flags;
            if ((val & 0x1000000u) == 0u)
                other->rigid.object.flags = val & ~2u;
        }
        if (sel_view == 2u)
        {
            target = sel->nodes[VEHICLE_NODE_WEAPON_MOUNT];
            sel_camera = sel->camera;
            sel->rigid.object.flags = sel->rigid.object.flags | 2u;
            height = (sint16)sel_camera->mode;
        }
        else
        {
            val = sel->rigid.object.flags;
            if ((val & 0x1000000u) == 0u)
                sel->rigid.object.flags = val & ~2u;
            sel_camera = sel->camera;
            target = &sel_camera->object;
            height = (sint16)sel_camera->mode;
        }
        camera_set_object(target, height);
        video_select_buffer(video_state.scene_buffer_idx);
        camera_set_viewport(320u, 240u, 160u, 120u);
        scene_draw();
        if (sel_view == 2u && (sel->rigid.object.flags & 0x20000000u) == 0u)
            hud_draw_indicator(sel);
        ClearOTagR(ordering, 1);
        scene_link_flash(ordering);
        if (sel_view != 0u)
            hud_draw(sel, 2u - sel_view, ordering);
        hud_draw_target_markers(sel, &camera_view.view, ordering);
        if (input_replay.mode != 0u)
        {
            if ((game_clock.sim_tick & 0x3Fu) < 0x28u)
            {
                main_font->tint.r = 0x80u;
                main_font->tint.g = 0x80u;
                main_font->tint.b = 0u;
                font_attach_aligned(main_font, demo_caption, &demo_caption_area, 10u, ordering, 0, 0);
            }
        }
        else
            hud_message_draw(&hud_messages[0], main_font, ordering, ticks);
        if (overlay != 0u)
            font_overlay_attach(overlay, ordering);
        else if (match_result.ticks != 0u && hud_messages[0].lifetime == 0)
        {
            if (audio_playback.media_format == 4u)
            {
                speech_filename = match_result.win != 0u ? "Sounds\\Victory.xa" : "Sounds\\Defeat.xa";
                audio_play_speech(speech_filename, ((sint8)match_state.cars[0]));
            }
            if ((sint8)match_state.mode == 0)
            {
                val = campaign_target_threshold_met();
                match_result.objective = val ^ ((sint8)match_state.cars[0] < 6);
            }
            overlay = results_build_overlay(main_font);
        }
        frame_wait_for_flip();
        DrawSync(0);
        draw_env = &video_state.draw_env[1u - video_state.ot_buffer_idx];
        flare_flush(0, draw_env->clip.y, ordering);
        if ((sint16)(uint16)pad_input[0].type < 2)
            flags0 |= 0x8000000u;
        frame_submit(&video_state.disp_env[video_state.scene_buffer_idx], &video_state.draw_env[video_state.ot_buffer_idx], ordering, video_state.ordering + 4095u);
    }
    if (overlay != 0u)
    {
        val = match_result.ticks + ticks;
        match_result.ticks = val;
        if ((sint32)val >= 301)
        {
            if ((sint8)match_state.mode == 0)
            {
                if ((flags0 & 0x8400000u) != 0u || (match_result.win == 0u && (sint32)val >= 1201))
                    goto cleanup;
            }
            else
            {
                value2 = flags0 | accumulated_flags;
                if ((value2 & 0x8600000u) != 0u || (sint32)val >= 1201)
                {
                    restart_flag = value2 & 0x200000u;
                    goto cleanup;
                }
            }
        }
    }
    val = flags0 | accumulated_flags;
    if ((val & 0x100u) != 0u)
    {
        if ((val & 0x800u) != 0u)
        {
            value2 = quit_countdown - ticks;
            quit_countdown = value2;
            if ((sint32)value2 < 0)
                goto quit;
        }
        else
            quit_countdown = 120u;
        goto next_frame;
    }
    if ((val & 0x8000000u) == 0u)
        goto next_frame;
    if (input_replay.mode != 0u || pause_menu_run(main_font, ((flags0 >> 27) ^ 1u) & 1u) != 0u)
        goto quit;
    goto next_frame;
quit:
    game_flow.phase = 3u;
cleanup:
    if (overlay != 0u)
        font_overlay_destroy(overlay);
    if (input_replay.mode != 0u)
    {
        replay_stop();
        input_poll();
        val = 3u;
        if (input_buttons.pad[0] == 0u && input_buttons.pad[1] == 0u)
            val = 2u;
        game_flow.phase = (uint8)val;
        match_restore_settings(&match_saved_settings);
        replay_release();
    }
    frame_wait_for_flip();
    flare_discard();
    audio_stop_voices();
    audio_bank_destroy(audio_playback.main_bank);
    level_release();
    object_free_active_tree(&camera0->object);
    if (camera1 != NULL)
        object_free_active_tree(&camera1->object);
    level_objects.player[PLAYER_SLOT_1] = NULL;
    level_objects.player[PLAYER_SLOT_0] = NULL;
    hud_release_assets();
    scene_release_storage();
    game_prepare_media();
    font_destroy(main_font);
    video_release_deferred(0u);
    video_release_deferred(1u);
    transition_start(0u);
    goto restart;
}
